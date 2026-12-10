/*!
@file PhysicsCharacter.cpp
@brief PhysXのキャラクター(歩く人)の部品　実体
*/

#include "stdafx.h"

namespace basecross {

	PhysicsCharacter::PhysicsCharacter(const std::shared_ptr<GameObject>& GameObjectPtr) :
		Component(GameObjectPtr),
		m_sizeSpecified(false),
		m_diameter(1.0f),
		m_height(1.0f),
		m_centerOffset(0.0f),
		m_stepOffset(0.3f),
		m_slopeLimit(45.0f),
		m_skinWidth(0.03f),
		m_pushPower(100.0f),
		m_controller(nullptr),
		m_material(nullptr),
		m_built(false),
		m_destroyed(false),
		m_syncPos(0.0f),
		m_forceSync(false),
		m_grounded(false),
		m_ceiling(false),
		m_side(false),
		m_elapsed(0.0f)
	{
	}

	PhysicsCharacter::~PhysicsCharacter() {
		ReleaseController();
		Physics::Unregister(this);
	}

	void PhysicsCharacter::OnCreate() {
		auto ptrGameObject = GetGameObject();
		m_handle.object = ptrGameObject;
		m_handle.stage = ptrGameObject->GetStage(false).get();
		Physics::Register(this);
	}

	void PhysicsCharacter::OnDestroy() {
		ReleaseController();
	}

	void PhysicsCharacter::SetCapsule(float diameter, float cylinderHeight) {
		m_diameter = diameter;
		m_height = cylinderHeight;
		m_sizeSpecified = true;
		if (m_controller) {
			auto capsule = static_cast<physx::PxCapsuleController*>(m_controller);
			capsule->setRadius(diameter * 0.5f);
			capsule->setHeight(cylinderHeight);
		}
	}

	void PhysicsCharacter::SetCenterOffset(const Vec3& offset) {
		m_centerOffset = offset;
		//次のMoveで、Transformの位置から中心を置き直す
		m_forceSync = true;
	}

	void PhysicsCharacter::SetStepOffset(float stepOffset) {
		m_stepOffset = stepOffset;
		if (m_controller) {
			m_controller->setStepOffset(stepOffset);
		}
	}

	void PhysicsCharacter::SetSlopeLimit(float degree) {
		m_slopeLimit = degree;
		if (m_controller) {
			m_controller->setSlopeLimit(std::cos(degree * 3.14159265f / 180.0f));
		}
	}

	void PhysicsCharacter::SetSkinWidth(float skinWidth) {
		m_skinWidth = skinWidth;
		if (m_controller) {
			m_controller->setContactOffset(skinWidth);
		}
	}

	void PhysicsCharacter::SetPushPower(float power) {
		m_pushPower = power;
	}

	void PhysicsCharacter::Build() {
		if (m_built || m_destroyed) {
			return;
		}
		auto pBaseScene = BaseScene::Get();
		physx::PxPhysics* ptrPxPhysics = pBaseScene->GetPxPhysics();
		physx::PxControllerManager* manager = pBaseScene->GetPxControllerManager();
		if (!ptrPxPhysics || !manager) {
			return;
		}
		auto ptrGameObject = GetGameObject();
		auto ptrTrans = ptrGameObject->GetComponent<Transform>();
		auto& param = ptrTrans->GetTransParam();
		float diameter = m_diameter;
		float cylHeight = m_height;
		if (!m_sizeSpecified) {
			diameter = (std::max)(std::fabs(param.scale.x), 0.002f);
			cylHeight = (std::max)(std::fabs(param.scale.y) - diameter, 0.001f);
		}
		m_material = ptrPxPhysics->createMaterial(0.5f, 0.5f, 0.0f);
		physx::PxCapsuleControllerDesc desc;
		desc.radius = diameter * 0.5f;
		desc.height = cylHeight;
		desc.climbingMode = physx::PxCapsuleClimbingMode::eCONSTRAINED;
		desc.stepOffset = m_stepOffset;
		desc.slopeLimit = std::cos(m_slopeLimit * 3.14159265f / 180.0f);
		desc.contactOffset = m_skinWidth;
		desc.nonWalkableMode = physx::PxControllerNonWalkableMode::ePREVENT_CLIMBING_AND_FORCE_SLIDING;
		desc.material = m_material;
		desc.reportCallback = this;
		Vec3 center = param.position + m_centerOffset;
		desc.position = physx::PxExtendedVec3(center.x, center.y, center.z);
		m_controller = manager->createController(desc);
		if (!m_controller) {
			m_material->release();
			m_material = nullptr;
			return;
		}
		//コントローラーの中のアクターに、持ち主と印を付ける(トリガーの通知に出るため)
		physx::PxRigidDynamic* actor = m_controller->getActor();
		if (actor) {
			actor->setName(Physics::ActorName());
			actor->userData = &m_handle;
			physx::PxShape* shape = nullptr;
			if (actor->getShapes(&shape, 1) > 0 && shape) {
				physx::PxFilterData fd;
				fd.word0 = Physics::FilterMark;
				fd.word1 = Physics::FilterCharacter;
				shape->setSimulationFilterData(fd);
			}
		}
		m_syncPos = param.position;
		m_forceSync = false;
		m_built = true;
	}

	void PhysicsCharacter::ReleaseController() {
		if (m_controller) {
			physx::PxRigidDynamic* actor = m_controller->getActor();
			if (actor) {
				Physics::RememberReleasedActor(actor, m_handle);
			}
			m_controller->release();
			m_controller = nullptr;
		}
		if (m_material) {
			m_material->release();
			m_material = nullptr;
		}
		m_built = false;
		m_destroyed = true;
		m_curHits.clear();
		m_prevHits.clear();
	}

	void PhysicsCharacter::Move(const Vec3& displacement, float elapsedTime) {
		Build();
		if (!m_controller) {
			return;
		}
		auto ptrTrans = GetGameObject()->GetComponent<Transform>();
		auto& param = ptrTrans->GetTransParam();
		//Transformを書き換えた(瞬間移動させた)ときは、中心を置き直す
		if (m_forceSync || param.position != m_syncPos) {
			Vec3 center = param.position + m_centerOffset;
			m_controller->setPosition(physx::PxExtendedVec3(center.x, center.y, center.z));
			m_forceSync = false;
		}
		m_elapsed = elapsedTime;
		m_curHits.clear();
		physx::PxControllerFilters filters(nullptr, this, nullptr);
		physx::PxControllerCollisionFlags flags = m_controller->move(
			bsmUtil::ToPxVec3(displacement), 0.0001f, elapsedTime, filters, nullptr);
		m_grounded = (flags & physx::PxControllerCollisionFlag::eCOLLISION_DOWN) ? true : false;
		m_ceiling = (flags & physx::PxControllerCollisionFlag::eCOLLISION_UP) ? true : false;
		m_side = (flags & physx::PxControllerCollisionFlag::eCOLLISION_SIDES) ? true : false;
		const physx::PxExtendedVec3& p = m_controller->getPosition();
		param.position = Vec3((float)p.x, (float)p.y, (float)p.z) - m_centerOffset;
		m_syncPos = param.position;
		QueueEvents();
	}

	void PhysicsCharacter::QueueEvents() {
		//前回のMoveと比べて、入る・続く・出るを溜める(配るのは、物理を進めるとき)
		for (auto& cur : m_curHits) {
			PhysicsHandle other;
			if (!Physics::ResolveHandle(cur.actor, false, other)) {
				continue;
			}
			bool found = false;
			for (auto& prev : m_prevHits) {
				if (prev.actor == cur.actor) {
					found = true;
					break;
				}
			}
			Physics::PushPair(found ? PhysicsEvent::ContactStay : PhysicsEvent::ContactEnter,
				m_handle, other, &m_handle, cur.actor, cur.point, cur.normal, 0.0f);
		}
		for (auto& prev : m_prevHits) {
			bool found = false;
			for (auto& cur : m_curHits) {
				if (prev.actor == cur.actor) {
					found = true;
					break;
				}
			}
			if (!found) {
				PhysicsHandle other;
				other.stage = m_handle.stage;
				other.object = prev.object;
				Physics::PushPair(PhysicsEvent::ContactExit, m_handle, other, &m_handle, prev.actor,
					Vec3(0.0f), Vec3(0.0f), 0.0f);
			}
		}
		m_prevHits.swap(m_curHits);
		m_curHits.clear();
	}

	void PhysicsCharacter::onShapeHit(const physx::PxControllerShapeHit& hit) {
		if (!hit.actor) {
			return;
		}
		for (auto& rec : m_curHits) {
			if (rec.actor == hit.actor) {
				//同じ相手には、1回のMoveで1回だけ
				return;
			}
		}
		HitRecord rec;
		rec.actor = hit.actor;
		PhysicsHandle other;
		if (Physics::ResolveHandle(hit.actor, false, other)) {
			rec.object = other.object;
		}
		rec.point = Vec3((float)hit.worldPos.x, (float)hit.worldPos.y, (float)hit.worldPos.z);
		rec.normal = bsmUtil::ToVec3(hit.worldNormal);
		m_curHits.push_back(rec);
		//Dynamicの体は、動かした向き(横方向)に押す
		if (m_pushPower > 0.0f) {
			physx::PxRigidDynamic* dyn = hit.actor->is<physx::PxRigidDynamic>();
			if (dyn && !(dyn->getRigidBodyFlags() & physx::PxRigidBodyFlag::eKINEMATIC)) {
				physx::PxVec3 d(hit.dir.x, 0.0f, hit.dir.z);
				if (d.magnitudeSquared() > 0.01f) {
					d.normalize();
					physx::PxRigidBodyExt::addForceAtPos(*dyn, d * (m_pushPower * m_elapsed),
						physx::PxVec3((float)hit.worldPos.x, (float)hit.worldPos.y, (float)hit.worldPos.z),
						physx::PxForceMode::eIMPULSE, true);
				}
			}
		}
	}

	physx::PxQueryHitType::Enum PhysicsCharacter::preFilter(const physx::PxFilterData&, const physx::PxShape*,
		const physx::PxRigidActor* actor, physx::PxHitFlags&) {
		PhysicsHandle h;
		if (Physics::ResolveHandle(actor, false, h) && h.stage != m_handle.stage) {
			//ほかのステージの体は、当たらない
			return physx::PxQueryHitType::eNONE;
		}
		return physx::PxQueryHitType::eBLOCK;
	}

	physx::PxQueryHitType::Enum PhysicsCharacter::postFilter(const physx::PxFilterData&, const physx::PxQueryHit&,
		const physx::PxShape*, const physx::PxRigidActor*) {
		return physx::PxQueryHitType::eBLOCK;
	}

}
// end namespace basecross
