/*!
@file PhysicsBody.cpp
@brief PhysXの体(動かない・物理で動く・コードで動かす)と、世界への問い合わせ　実体
*/

#include "stdafx.h"
#include <unordered_map>

namespace basecross {

	namespace {
		//自分の部品のアクターに付ける名前(ポインタを比べて、userDataを読んでよいか調べる)
		const char* const kActorName = "BaseCrossPhysics";

		//世界ごと(プログラムで1つ)の取りまとめ
		struct Registry {
			std::vector<PhysicsBody*> bodies;
			std::vector<PhysicsCharacter*> characters;
			//溜めた通知
			std::vector<PhysicsEvent> events;
			//外したアクターの持ち主(次のfetchResultsの通知で使う)
			std::unordered_map<const physx::PxActor*, PhysicsHandle> graveyard;
		};

		Registry& Reg() {
			static Registry reg;
			return reg;
		}

		//--------------------------------------------------------------------------------------
		//	世界に登録する、通知を受け取る役
		//--------------------------------------------------------------------------------------
		class EventCallback : public physx::PxSimulationEventCallback {
		public:
			void onConstraintBreak(physx::PxConstraintInfo*, physx::PxU32)override {}
			void onWake(physx::PxActor**, physx::PxU32)override {}
			void onSleep(physx::PxActor**, physx::PxU32)override {}
			void onAdvance(const physx::PxRigidBody* const*, const physx::PxTransform*, const physx::PxU32)override {}

			void onContact(const physx::PxContactPairHeader& header,
				const physx::PxContactPair* pairs, physx::PxU32 nbPairs)override {
				PhysicsHandle h0, h1;
				bool r0 = (header.flags & physx::PxContactPairHeaderFlag::eREMOVED_ACTOR_0) ? true : false;
				bool r1 = (header.flags & physx::PxContactPairHeaderFlag::eREMOVED_ACTOR_1) ? true : false;
				if (!Physics::ResolveHandle(header.actors[0], r0, h0) || !Physics::ResolveHandle(header.actors[1], r1, h1)) {
					//新しい部品の体どうしの組だけを扱う
					return;
				}
				for (physx::PxU32 i = 0; i < nbPairs; i++) {
					const physx::PxContactPair& cp = pairs[i];
					PhysicsEvent::Kind kind;
					if (cp.events & physx::PxPairFlag::eNOTIFY_TOUCH_FOUND) {
						kind = PhysicsEvent::ContactEnter;
					}
					else if (cp.events & physx::PxPairFlag::eNOTIFY_TOUCH_PERSISTS) {
						kind = PhysicsEvent::ContactStay;
					}
					else if (cp.events & physx::PxPairFlag::eNOTIFY_TOUCH_LOST) {
						kind = PhysicsEvent::ContactExit;
					}
					else {
						continue;
					}
					Vec3 point(0.0f);
					Vec3 normal(0.0f);
					float impulse = 0.0f;
					bool shapeRemoved = (cp.flags & (physx::PxContactPairFlag::eREMOVED_SHAPE_0
						| physx::PxContactPairFlag::eREMOVED_SHAPE_1)) ? true : false;
					if (kind != PhysicsEvent::ContactExit && !shapeRemoved) {
						physx::PxContactPairPoint pts[16];
						physx::PxU32 n = cp.extractContacts(pts, 16);
						if (n > 0) {
							//PhysXの面の向きは、2つ目の形から1つ目の形へ向かう。1つ目の側から見ると「相手から自分へ」
							//接触点が複数あるときは、点は平均、面の向きは平均して長さ1にそろえ、力は足し合わせる
							physx::PxVec3 sumPos(0.0f);
							physx::PxVec3 sumNormal(0.0f);
							for (physx::PxU32 k = 0; k < n; k++) {
								sumPos += pts[k].position;
								sumNormal += pts[k].normal;
								impulse += pts[k].impulse.magnitude();
							}
							sumPos *= 1.0f / (float)n;
							if (sumNormal.magnitudeSquared() > 1e-12f) {
								sumNormal.normalize();
							}
							point = bsmUtil::ToVec3(sumPos);
							normal = bsmUtil::ToVec3(sumNormal);
						}
					}
					Physics::PushPair(kind, h0, h1, header.actors[0], header.actors[1], point, normal, impulse);
				}
			}

			void onTrigger(physx::PxTriggerPair* pairs, physx::PxU32 count)override {
				for (physx::PxU32 i = 0; i < count; i++) {
					const physx::PxTriggerPair& tp = pairs[i];
					PhysicsHandle h0, h1;
					bool r0 = (tp.flags & physx::PxTriggerPairFlag::eREMOVED_SHAPE_TRIGGER) ? true : false;
					bool r1 = (tp.flags & physx::PxTriggerPairFlag::eREMOVED_SHAPE_OTHER) ? true : false;
					if (!Physics::ResolveHandle(tp.triggerActor, r0, h0) || !Physics::ResolveHandle(tp.otherActor, r1, h1)) {
						continue;
					}
					PhysicsEvent::Kind kind;
					if (tp.status & physx::PxPairFlag::eNOTIFY_TOUCH_FOUND) {
						kind = PhysicsEvent::TriggerEnter;
					}
					else if (tp.status & physx::PxPairFlag::eNOTIFY_TOUCH_LOST) {
						kind = PhysicsEvent::TriggerExit;
					}
					else {
						continue;
					}
					Physics::PushPair(kind, h0, h1, tp.triggerActor, tp.otherActor, Vec3(0.0f), Vec3(0.0f), 0.0f);
				}
			}
		};

		EventCallback& Callback() {
			static EventCallback cb;
			return cb;
		}

		//--------------------------------------------------------------------------------------
		//	線・球で調べるときの絞り込み。ほかのステージの体と、無視する物を外す
		//--------------------------------------------------------------------------------------
		class QueryFilter : public physx::PxQueryFilterCallback {
		public:
			Stage* m_stage;
			const GameObject* m_ignore;
			QueryFilter(Stage* stage, const GameObject* ignore) :
				m_stage(stage),
				m_ignore(ignore)
			{
			}
			physx::PxQueryHitType::Enum preFilter(const physx::PxFilterData&, const physx::PxShape*,
				const physx::PxRigidActor* actor, physx::PxHitFlags&)override {
				PhysicsHandle h;
				if (Physics::ResolveHandle(actor, false, h)) {
					if (h.stage != m_stage) {
						return physx::PxQueryHitType::eNONE;
					}
					if (m_ignore && h.object.lock().get() == m_ignore) {
						return physx::PxQueryHitType::eNONE;
					}
				}
				return physx::PxQueryHitType::eBLOCK;
			}
			physx::PxQueryHitType::Enum postFilter(const physx::PxFilterData&, const physx::PxQueryHit&,
				const physx::PxShape*, const physx::PxRigidActor*)override {
				return physx::PxQueryHitType::eBLOCK;
			}
		};

		Stage* ActiveStagePtr() {
			auto stage = BaseScene::Get()->GetActiveStage(false);
			return stage.get();
		}

		std::shared_ptr<GameObject> ObjectOf(const physx::PxRigidActor* actor) {
			PhysicsHandle h;
			if (Physics::ResolveHandle(actor, false, h)) {
				return h.object.lock();
			}
			return nullptr;
		}
	}

	//--------------------------------------------------------------------------------------
	///	Physics(世界への問い合わせと、内部の取りまとめ)
	//--------------------------------------------------------------------------------------
	const char* Physics::ActorName() {
		return kActorName;
	}

	physx::PxSimulationEventCallback* Physics::GetEventCallback() {
		return &Callback();
	}

	physx::PxFilterFlags Physics::FilterShader(
		physx::PxFilterObjectAttributes attributes0, physx::PxFilterData filterData0,
		physx::PxFilterObjectAttributes attributes1, physx::PxFilterData filterData1,
		physx::PxPairFlags& pairFlags, const void* constantBlock, physx::PxU32 constantBlockSize) {
		bool marked0 = (filterData0.word0 == FilterMark);
		bool marked1 = (filterData1.word0 == FilterMark);
		if (!marked0 && !marked1) {
			//印の無い形どうしは、今までのフィルタと同じ結果にする
			return physx::PxDefaultSimulationFilterShader(attributes0, filterData0, attributes1, filterData1,
				pairFlags, constantBlock, constantBlockSize);
		}
		if (physx::PxFilterObjectIsTrigger(attributes0) || physx::PxFilterObjectIsTrigger(attributes1)) {
			pairFlags = physx::PxPairFlag::eTRIGGER_DEFAULT;
			return physx::PxFilterFlags();
		}
		pairFlags = physx::PxPairFlag::eCONTACT_DEFAULT;
		bool chara0 = marked0 && (filterData0.word1 & FilterCharacter);
		bool chara1 = marked1 && (filterData1.word1 & FilterCharacter);
		if (!chara0 && !chara1) {
			//接触の入る・続く・出ると、接触点を出す。キャラクターの形の組は、キャラクター側のヒットの通知で出す
			pairFlags |= physx::PxPairFlag::eNOTIFY_TOUCH_FOUND
				| physx::PxPairFlag::eNOTIFY_TOUCH_PERSISTS
				| physx::PxPairFlag::eNOTIFY_TOUCH_LOST
				| physx::PxPairFlag::eNOTIFY_CONTACT_POINTS;
		}
		return physx::PxFilterFlags();
	}

	//アクターから持ち主を得る。外したあと(removed)は、覚えておいた物から探す
	bool Physics::ResolveHandle(const physx::PxActor* actor, bool removed, PhysicsHandle& out) {
		if (!actor) {
			return false;
		}
		if (removed) {
			auto& grave = Reg().graveyard;
			auto it = grave.find(actor);
			if (it == grave.end()) {
				return false;
			}
			out = it->second;
			return true;
		}
		if (actor->getName() == kActorName && actor->userData) {
			out = *static_cast<const PhysicsHandle*>(actor->userData);
			return true;
		}
		return false;
	}

	//通知を2つ(自分側・相手側)溜める
	void Physics::PushPair(PhysicsEvent::Kind kind, const PhysicsHandle& h0, const PhysicsHandle& h1,
		const void* key0, const void* key1,
		const Vec3& point, const Vec3& normal, float impulse) {
		if (h0.stage != h1.stage) {
			//ステージをまたぐ組には配らない
			return;
		}
		PhysicsEvent ev;
		ev.kind = kind;
		ev.stage = h0.stage;
		ev.self = h0.object;
		ev.other = h1.object;
		ev.selfKey = key0;
		ev.otherKey = key1;
		ev.point = point;
		ev.normal = normal;
		ev.impulse = impulse;
		PushEvent(ev);
		ev.self = h1.object;
		ev.other = h0.object;
		ev.selfKey = key1;
		ev.otherKey = key0;
		ev.normal = Vec3(-normal.x, -normal.y, -normal.z);
		PushEvent(ev);
	}

	void Physics::Register(PhysicsBody* body) {
		Reg().bodies.push_back(body);
	}

	void Physics::Unregister(PhysicsBody* body) {
		auto& v = Reg().bodies;
		v.erase(std::remove(v.begin(), v.end(), body), v.end());
	}

	void Physics::Register(PhysicsCharacter* chara) {
		Reg().characters.push_back(chara);
	}

	void Physics::Unregister(PhysicsCharacter* chara) {
		auto& v = Reg().characters;
		v.erase(std::remove(v.begin(), v.end(), chara), v.end());
	}

	void Physics::RememberReleasedActor(const physx::PxActor* actor, const PhysicsHandle& handle) {
		Reg().graveyard[actor] = handle;
	}

	void Physics::PushEvent(const PhysicsEvent& ev) {
		auto& events = Reg().events;
		if (ev.kind == PhysicsEvent::ContactStay) {
			//1フレームに何回進めても、続く通知は組ごとに1回にする
			for (auto& e : events) {
				if (e.kind == PhysicsEvent::ContactStay && e.selfKey == ev.selfKey && e.otherKey == ev.otherKey) {
					e = ev;
					return;
				}
			}
		}
		events.push_back(ev);
	}

	void Physics::ReleaseStage(Stage* stage) {
		auto& reg = Reg();
		//外している間に配列が変わっても大丈夫なよう、写しを使う
		auto bodies = reg.bodies;
		for (auto* b : bodies) {
			if (b->m_handle.stage == stage) {
				b->ReleaseActor();
				b->m_destroyed = true;
			}
		}
		auto chars = reg.characters;
		for (auto* c : chars) {
			if (c->GetStagePtr() == stage) {
				c->ReleaseController();
			}
		}
	}

	void Physics::ReleaseAll() {
		auto& reg = Reg();
		//コントローラー → 体の順に外す(管理役と世界は、BaseSceneが続けて解放する)
		auto chars = reg.characters;
		for (auto* c : chars) {
			c->ReleaseController();
		}
		auto bodies = reg.bodies;
		for (auto* b : bodies) {
			b->ReleaseActor();
			b->m_destroyed = true;
		}
		reg.events.clear();
		reg.graveyard.clear();
	}

	void Physics::StepStage(Stage* stage, double elapsedTime, double& accumulator, const Vec3& gravity) {
		auto pBaseScene = BaseScene::Get();
		physx::PxScene* scene = pBaseScene->GetPxScene();
		if (!scene) {
			return;
		}
		auto& reg = Reg();
		//まだ作っていない体を作る(作った後に生まれた物は、次のフレームで)
		{
			auto bodies = reg.bodies;
			for (auto* b : bodies) {
				if (b->m_handle.stage == stage && !b->m_built && !b->m_destroyed) {
					b->Build();
				}
			}
		}
		physx::PxVec3 g = bsmUtil::ToPxVec3(gravity);
		if ((scene->getGravity() - g).magnitudeSquared() > 0.0f) {
			scene->setGravity(g);
		}
		//一定の間隔で進める。1フレームで最大3回。余った時間は持ち越す(持ち越しは1回分まで)
		const double dt = (double)FixedTimeStep;
		accumulator += elapsedTime;
		int steps = 0;
		while (accumulator >= dt && steps < MaxSubSteps) {
			accumulator -= dt;
			steps++;
		}
		if (accumulator > dt) {
			accumulator = dt;
		}
		if (steps > 0) {
			auto bodies = reg.bodies;
			for (auto* b : bodies) {
				if (b->m_handle.stage == stage && b->m_built) {
					b->PrepareStep();
				}
			}
			for (int i = 1; i <= steps; i++) {
				float t = (float)i / (float)steps;
				for (auto* b : bodies) {
					if (b->m_handle.stage == stage && b->m_built) {
						b->SetKinematicStep(t);
					}
				}
				scene->simulate(FixedTimeStep);
				scene->fetchResults(true);
			}
			for (auto* b : bodies) {
				if (b->m_handle.stage == stage && b->m_built) {
					b->AfterStep();
				}
			}
			//外したアクターの持ち主は、このfetchResultsまでで用済み
			reg.graveyard.clear();
		}
		//溜めた通知を配る(PhysXのコールバックの外なので、中でDestroyしてもよい)
		auto events = std::move(reg.events);
		reg.events.clear();
		for (auto& ev : events) {
			if (ev.stage != stage || stage->IsDestroyFlg()) {
				continue;
			}
			auto self = ev.self.lock();
			auto other = ev.other.lock();
			if (!self || !other) {
				//消えた相手には配らない
				continue;
			}
			switch (ev.kind) {
			case PhysicsEvent::ContactEnter:
			case PhysicsEvent::ContactStay:
			case PhysicsEvent::ContactExit:
			{
				PhysicsContact contact;
				contact.other = other;
				contact.point = ev.point;
				contact.normal = ev.normal;
				contact.impulse = ev.impulse;
				if (ev.kind == PhysicsEvent::ContactEnter) {
					self->OnContactEnter(contact);
				}
				else if (ev.kind == PhysicsEvent::ContactStay) {
					self->OnContactStay(contact);
				}
				else {
					self->OnContactExit(contact);
				}
			}
			break;
			case PhysicsEvent::TriggerEnter:
			case PhysicsEvent::TriggerExit:
			{
				PhysicsTrigger trigger;
				trigger.other = other;
				if (ev.kind == PhysicsEvent::TriggerEnter) {
					self->OnTriggerEnter(trigger);
				}
				else {
					self->OnTriggerExit(trigger);
				}
			}
			break;
			}
		}
	}

	bool Physics::Raycast(const Vec3& origin, const Vec3& direction, float maxDistance,
		PhysicsHit& hit, const std::shared_ptr<GameObject>& ignore) {
		physx::PxScene* scene = BaseScene::Get()->GetPxScene();
		physx::PxVec3 dir = bsmUtil::ToPxVec3(direction);
		if (!scene || dir.magnitudeSquared() < 1e-12f || maxDistance <= 0.0f) {
			return false;
		}
		dir.normalize();
		QueryFilter filter(ActiveStagePtr(), ignore.get());
		physx::PxQueryFilterData fd;
		fd.flags = physx::PxQueryFlag::eSTATIC | physx::PxQueryFlag::eDYNAMIC | physx::PxQueryFlag::ePREFILTER;
		physx::PxRaycastBuffer buf;
		if (!scene->raycast(bsmUtil::ToPxVec3(origin), dir, maxDistance, buf,
			physx::PxHitFlag::eDEFAULT, fd, &filter) || !buf.hasBlock) {
			return false;
		}
		const physx::PxRaycastHit& b = buf.block;
		hit.object = ObjectOf(b.actor);
		hit.point = bsmUtil::ToVec3(b.position);
		hit.normal = bsmUtil::ToVec3(b.normal);
		hit.distance = b.distance;
		hit.startedOverlapping = false;
		return true;
	}

	bool Physics::SphereCast(const Vec3& origin, float radius, const Vec3& direction, float maxDistance,
		PhysicsHit& hit, const std::shared_ptr<GameObject>& ignore) {
		physx::PxScene* scene = BaseScene::Get()->GetPxScene();
		physx::PxVec3 dir = bsmUtil::ToPxVec3(direction);
		if (!scene || dir.magnitudeSquared() < 1e-12f || maxDistance <= 0.0f || radius <= 0.0f) {
			return false;
		}
		dir.normalize();
		QueryFilter filter(ActiveStagePtr(), ignore.get());
		physx::PxQueryFilterData fd;
		fd.flags = physx::PxQueryFlag::eSTATIC | physx::PxQueryFlag::eDYNAMIC | physx::PxQueryFlag::ePREFILTER;
		physx::PxSweepBuffer buf;
		physx::PxSphereGeometry geom(radius);
		physx::PxTransform pose(bsmUtil::ToPxVec3(origin));
		//始めから重なっているときの面の向きも得る(eMTD)
		if (!scene->sweep(geom, pose, dir, maxDistance, buf,
			physx::PxHitFlag::eDEFAULT | physx::PxHitFlag::eMTD, fd, &filter) || !buf.hasBlock) {
			return false;
		}
		const physx::PxSweepHit& b = buf.block;
		hit.object = ObjectOf(b.actor);
		hit.point = bsmUtil::ToVec3(b.position);
		hit.normal = bsmUtil::ToVec3(b.normal);
		if (b.hadInitialOverlap()) {
			//始めから重なっている。距離は0にそろえる
			hit.distance = 0.0f;
			hit.startedOverlapping = true;
		}
		else {
			hit.distance = b.distance;
			hit.startedOverlapping = false;
		}
		return true;
	}

	//BaseSceneへ、フィルタと通知を受け取る役を登録する(起動前の静的な初期化で行う。BasicLibだけのサンプルは、この部品を持たないので今までどおり)
	namespace {
		struct PhysicsHookRegister {
			PhysicsHookRegister() {
				BaseScene::SetPxHooks(Physics::FilterShader, Physics::GetEventCallback(), &Physics::ReleaseAll);
			}
		};
		PhysicsHookRegister g_physicsHookRegister;
	}

	//--------------------------------------------------------------------------------------
	///	 PhysicsBody
	//--------------------------------------------------------------------------------------
	PhysicsBody::PhysicsBody(const std::shared_ptr<GameObject>& GameObjectPtr, PhysicsBodyType type) :
		Component(GameObjectPtr),
		m_type(type),
		m_shapeType(PhysicsShapeType::Box),
		m_sizeSpecified(false),
		m_boxSize(1.0f),
		m_radius(0.5f),
		m_cylinderHeight(1.0f),
		m_centerOffset(0.0f),
		m_staticFriction(0.5f),
		m_dynamicFriction(0.5f),
		m_restitution(0.0f),
		m_isTrigger(false),
		m_mass(0.0f),
		m_actor(nullptr),
		m_dynamic(nullptr),
		m_shape(nullptr),
		m_material(nullptr),
		m_built(false),
		m_destroyed(false),
		m_syncPos(0.0f),
		m_syncRot()
	{
		m_freezeRot[0] = m_freezeRot[1] = m_freezeRot[2] = false;
	}

	PhysicsBody::~PhysicsBody() {
		ReleaseActor();
		Physics::Unregister(this);
	}

	void PhysicsBody::OnCreate() {
		auto ptrGameObject = GetGameObject();
		m_handle.object = ptrGameObject;
		m_handle.stage = ptrGameObject->GetStage(false).get();
		Physics::Register(this);
	}

	void PhysicsBody::OnUpdate(double elapsedTime) {
		//アクターは、物理を進めるときにまとめて作る(Stage::UpdatePhysics)
	}

	void PhysicsBody::OnDestroy() {
		ReleaseActor();
		m_destroyed = true;
	}

	void PhysicsBody::Build() {
		if (m_built || m_destroyed) {
			return;
		}
		auto pBaseScene = BaseScene::Get();
		physx::PxPhysics* ptrPxPhysics = pBaseScene->GetPxPhysics();
		physx::PxScene* ptrScene = pBaseScene->GetPxScene();
		if (!ptrPxPhysics || !ptrScene) {
			return;
		}
		auto ptrGameObject = GetGameObject();
		auto ptrTrans = ptrGameObject->GetComponent<Transform>();
		auto& param = ptrTrans->GetTransParam();
		auto pose = bsmUtil::ToPxTransform(param.position, param.quaternion);
		pose.q.normalize();
		//大きさ。指定が無ければTransformのスケールから
		Vec3 sc((std::max)(std::fabs(param.scale.x), 0.001f), (std::max)(std::fabs(param.scale.y), 0.001f),
			(std::max)(std::fabs(param.scale.z), 0.001f));
		Vec3 boxSize = m_boxSize;
		float radius = m_radius;
		float cylHeight = m_cylinderHeight;
		if (!m_sizeSpecified) {
			boxSize = sc;
			radius = sc.x * 0.5f;
			cylHeight = (std::max)(sc.y - sc.x, 0.001f);
		}
		physx::PxTransform localPose(bsmUtil::ToPxVec3(m_centerOffset));
		physx::PxBoxGeometry boxGeom(boxSize.x * 0.5f, boxSize.y * 0.5f, boxSize.z * 0.5f);
		physx::PxSphereGeometry sphereGeom(radius);
		physx::PxCapsuleGeometry capsuleGeom(radius, cylHeight * 0.5f);
		const physx::PxGeometry* geom = &boxGeom;
		if (m_shapeType == PhysicsShapeType::Sphere) {
			geom = &sphereGeom;
		}
		else if (m_shapeType == PhysicsShapeType::Capsule) {
			geom = &capsuleGeom;
			//PhysXのカプセルはX軸向き。縦(Y軸)に起こす
			localPose.q = physx::PxQuat(physx::PxHalfPi, physx::PxVec3(0.0f, 0.0f, 1.0f));
		}
		//材質は部品が持ち、外すときに解放する
		m_material = ptrPxPhysics->createMaterial(m_staticFriction, m_dynamicFriction, m_restitution);
		physx::PxShape* shape = ptrPxPhysics->createShape(*geom, *m_material, true);
		shape->setLocalPose(localPose);
		physx::PxFilterData fd;
		fd.word0 = Physics::FilterMark;
		shape->setSimulationFilterData(fd);
		if (m_isTrigger) {
			shape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, false);
			shape->setFlag(physx::PxShapeFlag::eSCENE_QUERY_SHAPE, false);
			shape->setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, true);
		}
		if (m_type == PhysicsBodyType::Static) {
			m_actor = ptrPxPhysics->createRigidStatic(pose);
		}
		else {
			m_dynamic = ptrPxPhysics->createRigidDynamic(pose);
			m_actor = m_dynamic;
			if (m_type == PhysicsBodyType::Kinematic) {
				m_dynamic->setRigidBodyFlag(physx::PxRigidBodyFlag::eKINEMATIC, true);
			}
		}
		m_actor->attachShape(*shape);
		if (m_dynamic && !m_isTrigger) {
			if (m_mass > 0.0f) {
				physx::PxRigidBodyExt::setMassAndUpdateInertia(*m_dynamic, m_mass);
			}
			else {
				physx::PxRigidBodyExt::updateMassAndInertia(*m_dynamic, 10.0f);
			}
		}
		if (m_type == PhysicsBodyType::Dynamic) {
			physx::PxRigidDynamicLockFlags lock;
			if (m_freezeRot[0]) {
				lock |= physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_X;
			}
			if (m_freezeRot[1]) {
				lock |= physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y;
			}
			if (m_freezeRot[2]) {
				lock |= physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z;
			}
			m_dynamic->setRigidDynamicLockFlags(lock);
		}
		m_actor->setName(kActorName);
		m_actor->userData = &m_handle;
		ptrScene->addActor(*m_actor);
		m_shape = shape;
		//アクターが形を持つので、こちらの参照は手放す
		shape->release();
		m_syncPos = param.position;
		m_syncRot = param.quaternion;
		m_built = true;
	}

	void PhysicsBody::ReleaseActor() {
		if (m_actor) {
			Physics::RememberReleasedActor(m_actor, m_handle);
			m_actor->release();
			m_actor = nullptr;
			m_dynamic = nullptr;
			m_shape = nullptr;
		}
		if (m_material) {
			m_material->release();
			m_material = nullptr;
		}
		m_built = false;
	}

	void PhysicsBody::Invalidate() {
		//作った後に形などを変えたときは、作り直す(速さは0に戻る)
		if (m_built) {
			ReleaseActor();
		}
	}

	void PhysicsBody::PrepareStep() {
		auto ptrTrans = GetGameObject()->GetComponent<Transform>();
		auto& param = ptrTrans->GetTransParam();
		if (m_type == PhysicsBodyType::Dynamic) {
			//Transformを書き換えた(動かした・戻した)ときは、アクターを合わせる
			if (param.position != m_syncPos || param.quaternion != m_syncRot) {
				auto pose = bsmUtil::ToPxTransform(param.position, param.quaternion);
				pose.q.normalize();
				m_dynamic->setGlobalPose(pose);
				m_syncPos = param.position;
				m_syncRot = param.quaternion;
			}
		}
		else if (m_type == PhysicsBodyType::Kinematic) {
			m_kineFrom = m_dynamic->getGlobalPose();
			m_kineTo = bsmUtil::ToPxTransform(param.position, param.quaternion);
			m_kineTo.q.normalize();
		}
	}

	void PhysicsBody::SetKinematicStep(float t) {
		if (m_type != PhysicsBodyType::Kinematic || !m_dynamic) {
			return;
		}
		//進める回数に合わせて、今の位置から目標へ少しずつ動かす
		physx::PxTransform p;
		p.p = m_kineFrom.p + (m_kineTo.p - m_kineFrom.p) * t;
		p.q = physx::PxSlerp(t, m_kineFrom.q, m_kineTo.q);
		m_dynamic->setKinematicTarget(p);
	}

	void PhysicsBody::AfterStep() {
		if (m_type != PhysicsBodyType::Dynamic || !m_dynamic) {
			return;
		}
		auto ptrTrans = GetGameObject()->GetComponent<Transform>();
		auto& param = ptrTrans->GetTransParam();
		physx::PxTransform pose = m_dynamic->getGlobalPose();
		param.position = bsmUtil::ToVec3(pose.p);
		param.quaternion = bsmUtil::ToQuat(pose.q);
		m_syncPos = param.position;
		m_syncRot = param.quaternion;
	}

	void PhysicsBody::SetShapeBox(const Vec3& size) {
		m_shapeType = PhysicsShapeType::Box;
		m_boxSize = size;
		m_sizeSpecified = true;
		Invalidate();
	}

	void PhysicsBody::SetShapeSphere(float radius) {
		m_shapeType = PhysicsShapeType::Sphere;
		m_radius = radius;
		m_sizeSpecified = true;
		Invalidate();
	}

	void PhysicsBody::SetShapeCapsule(float radius, float cylinderHeight) {
		m_shapeType = PhysicsShapeType::Capsule;
		m_radius = radius;
		m_cylinderHeight = cylinderHeight;
		m_sizeSpecified = true;
		Invalidate();
	}

	void PhysicsBody::SetShapeType(PhysicsShapeType shapeType) {
		m_shapeType = shapeType;
		m_sizeSpecified = false;
		Invalidate();
	}

	void PhysicsBody::SetCenterOffset(const Vec3& offset) {
		m_centerOffset = offset;
		Invalidate();
	}

	void PhysicsBody::SetFriction(float staticFriction, float dynamicFriction) {
		m_staticFriction = staticFriction;
		m_dynamicFriction = dynamicFriction;
		if (m_material) {
			m_material->setStaticFriction(staticFriction);
			m_material->setDynamicFriction(dynamicFriction);
		}
	}

	void PhysicsBody::SetRestitution(float restitution) {
		m_restitution = restitution;
		if (m_material) {
			m_material->setRestitution(restitution);
		}
	}

	void PhysicsBody::SetTrigger(bool b) {
		m_isTrigger = b;
		Invalidate();
	}

	void PhysicsBody::SetMass(float mass) {
		m_mass = mass;
		Invalidate();
	}

	float PhysicsBody::GetMass() {
		GetActor();
		if (m_dynamic && m_type == PhysicsBodyType::Dynamic) {
			return m_dynamic->getMass();
		}
		return 0.0f;
	}

	void PhysicsBody::SetFreezeRotation(bool x, bool y, bool z) {
		m_freezeRot[0] = x;
		m_freezeRot[1] = y;
		m_freezeRot[2] = z;
		if (m_dynamic && m_type == PhysicsBodyType::Dynamic) {
			physx::PxRigidDynamicLockFlags lock;
			if (x) {
				lock |= physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_X;
			}
			if (y) {
				lock |= physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y;
			}
			if (z) {
				lock |= physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z;
			}
			m_dynamic->setRigidDynamicLockFlags(lock);
		}
	}

	Vec3 PhysicsBody::GetVelocity() {
		GetActor();
		if (m_dynamic && m_type == PhysicsBodyType::Dynamic) {
			return bsmUtil::ToVec3(m_dynamic->getLinearVelocity());
		}
		return Vec3(0.0f);
	}

	void PhysicsBody::SetVelocity(const Vec3& velocity) {
		GetActor();
		if (m_dynamic && m_type == PhysicsBodyType::Dynamic) {
			m_dynamic->setLinearVelocity(bsmUtil::ToPxVec3(velocity));
		}
	}

	Vec3 PhysicsBody::GetAngularVelocity() {
		GetActor();
		if (m_dynamic && m_type == PhysicsBodyType::Dynamic) {
			return bsmUtil::ToVec3(m_dynamic->getAngularVelocity());
		}
		return Vec3(0.0f);
	}

	void PhysicsBody::SetAngularVelocity(const Vec3& velocity) {
		GetActor();
		if (m_dynamic && m_type == PhysicsBodyType::Dynamic) {
			m_dynamic->setAngularVelocity(bsmUtil::ToPxVec3(velocity));
		}
	}

	void PhysicsBody::AddForce(const Vec3& force) {
		GetActor();
		if (m_dynamic && m_type == PhysicsBodyType::Dynamic) {
			m_dynamic->addForce(bsmUtil::ToPxVec3(force), physx::PxForceMode::eFORCE);
		}
	}

	void PhysicsBody::AddImpulse(const Vec3& impulse) {
		GetActor();
		if (m_dynamic && m_type == PhysicsBodyType::Dynamic) {
			m_dynamic->addForce(bsmUtil::ToPxVec3(impulse), physx::PxForceMode::eIMPULSE);
		}
	}

	physx::PxRigidActor* PhysicsBody::GetActor() {
		if (!m_built && !m_destroyed) {
			Build();
		}
		return m_actor;
	}

}
// end namespace basecross
