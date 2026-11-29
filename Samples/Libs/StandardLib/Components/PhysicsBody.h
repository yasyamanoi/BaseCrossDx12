/*!
@file PhysicsBody.h
@brief PhysXの体(動かない・物理で動く・コードで動かす)と、世界への問い合わせ
*/

#pragma once
#include "stdafx.h"

namespace basecross {

	class Stage;
	class GameObject;
	class PhysicsBody;
	class PhysicsCharacter;

	//--------------------------------------------------------------------------------------
	///	接触の通知(OnContactEnter / OnContactStay / OnContactExit に渡す)
	//--------------------------------------------------------------------------------------
	struct PhysicsContact {
		//! 相手のゲームオブジェクト
		std::shared_ptr<GameObject> other;
		//! 当たった点(ワールド座標)。Exitのときは0
		Vec3 point;
		//! 面の向き(相手から自分へ向かう単位ベクトル)。Exitのときは0
		Vec3 normal;
		//! 瞬間の力(力積の大きさ)。キャラクターが相手のときは0
		float impulse;
		PhysicsContact() :
			point(0.0f),
			normal(0.0f),
			impulse(0.0f)
		{
		}
	};

	//--------------------------------------------------------------------------------------
	///	トリガーの通知(OnTriggerEnter / OnTriggerExit に渡す)
	//--------------------------------------------------------------------------------------
	struct PhysicsTrigger {
		//! 入った(出た)相手のゲームオブジェクト。トリガー側にも、相手側にも配る
		std::shared_ptr<GameObject> other;
	};

	//--------------------------------------------------------------------------------------
	///	Physics::Raycast / Physics::SphereCast の結果
	//--------------------------------------------------------------------------------------
	struct PhysicsHit {
		//! 当たったゲームオブジェクト。新しい部品を持たない物(Rigidbodyなど)に当たったときは空
		std::shared_ptr<GameObject> object;
		//! 当たった点(ワールド座標)。SphereCastでは球が止まったときの接点
		Vec3 point;
		//! 面の向き(当たった物から外へ向かう単位ベクトル)
		Vec3 normal;
		//! 始点から当たるまでの距離(SphereCastでは球の中心が進んだ距離)
		float distance;
		//! 始めから重なっていたときtrue(SphereCast。distanceは0)
		bool startedOverlapping;
		PhysicsHit() :
			point(0.0f),
			normal(0.0f),
			distance(0.0f),
			startedOverlapping(false)
		{
		}
	};

	//--------------------------------------------------------------------------------------
	///	体の種類
	//--------------------------------------------------------------------------------------
	enum class PhysicsBodyType {
		Static,		//!< 動かない(床・壁・箱)
		Dynamic,	//!< 物理で動く(転がる・倒れる)
		Kinematic	//!< コードで動かし、ほかの物を押す(回る箱)
	};

	//--------------------------------------------------------------------------------------
	///	形の種類
	//--------------------------------------------------------------------------------------
	enum class PhysicsShapeType {
		Box,		//!< 箱
		Sphere,		//!< 球
		Capsule		//!< カプセル(縦向き)
	};

	//--------------------------------------------------------------------------------------
	///	PhysXのアクターが指す小さな構造体(userData)。部品が持つ
	//--------------------------------------------------------------------------------------
	struct PhysicsHandle {
		std::weak_ptr<GameObject> object;
		Stage* stage = nullptr;
	};

	//--------------------------------------------------------------------------------------
	///	溜めておく通知(PhysXのコールバックの中では呼ばず、fetchResultsのあとで配る)
	//--------------------------------------------------------------------------------------
	struct PhysicsEvent {
		enum Kind {
			ContactEnter,
			ContactStay,
			ContactExit,
			TriggerEnter,
			TriggerExit
		};
		Kind kind = ContactEnter;
		Stage* stage = nullptr;
		std::weak_ptr<GameObject> self;
		std::weak_ptr<GameObject> other;
		//重複を除くための目印(中身は読まない)
		const void* selfKey = nullptr;
		const void* otherKey = nullptr;
		Vec3 point = Vec3(0.0f);
		Vec3 normal = Vec3(0.0f);
		float impulse = 0.0f;
	};

	//--------------------------------------------------------------------------------------
	///	PhysXの世界への問い合わせと、ライブラリ内部の取りまとめ(staticな関数だけ)
	//--------------------------------------------------------------------------------------
	class Physics {
	public:
		//! 物理を進める一定の間隔(秒)
		static constexpr float FixedTimeStep = 1.0f / 60.0f;
		//! 1フレームで進める最大の回数
		static constexpr int MaxSubSteps = 3;
		//! 新しい部品が形に付ける印(filterDataのword0)
		static constexpr physx::PxU32 FilterMark = 0x50485953;
		//! 印の中の「キャラクターの形」を表すビット(filterDataのword1)
		static constexpr physx::PxU32 FilterCharacter = 1;

		//--------------------------------------------------------------------------------------
		/*!
		@brief	線で調べる。いちばん近い当たりを返す。トリガーは調べない
		@param[in]	origin	始点
		@param[in]	direction	向き(長さは何でもよい。0ならfalse)
		@param[in]	maxDistance	調べる距離
		@param[out]	hit	結果(当たったときだけ書き換える)
		@param[in]	ignore	無視するゲームオブジェクト(無ければnullptr)
		@return	当たったらtrue
		*/
		//--------------------------------------------------------------------------------------
		static bool Raycast(const Vec3& origin, const Vec3& direction, float maxDistance,
			PhysicsHit& hit, const std::shared_ptr<GameObject>& ignore = nullptr);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	球を動かして調べる。いちばん近い当たりを返す。トリガーは調べない
		@param[in]	origin	球の中心の始点
		@param[in]	radius	球の半径
		@param[in]	direction	向き(長さは何でもよい。0ならfalse)
		@param[in]	maxDistance	動かす距離
		@param[out]	hit	結果(当たったときだけ書き換える)
		@param[in]	ignore	無視するゲームオブジェクト(無ければnullptr)
		@return	当たったらtrue。始めから重なっているときも、true(distanceは0、startedOverlappingはtrue)
		*/
		//--------------------------------------------------------------------------------------
		static bool SphereCast(const Vec3& origin, float radius, const Vec3& direction, float maxDistance,
			PhysicsHit& hit, const std::shared_ptr<GameObject>& ignore = nullptr);

		//以下は、ライブラリの内部で使う(BaseSceneとStageから呼ばれる)
		//--------------------------------------------------------------------------------------
		/*!
		@brief	世界のフィルタ。印の無い形どうしは、PxDefaultSimulationFilterShaderと同じ結果を返す
		*/
		//--------------------------------------------------------------------------------------
		static physx::PxFilterFlags FilterShader(
			physx::PxFilterObjectAttributes attributes0, physx::PxFilterData filterData0,
			physx::PxFilterObjectAttributes attributes1, physx::PxFilterData filterData1,
			physx::PxPairFlags& pairFlags, const void* constantBlock, physx::PxU32 constantBlockSize);
		//! 世界に登録する、通知を受け取る役
		static physx::PxSimulationEventCallback* GetEventCallback();
		//! ステージの体を、一定の間隔で進める(Stage::UpdatePhysicsから)
		static void StepStage(Stage* stage, double elapsedTime, double& accumulator, const Vec3& gravity);
		//! ステージの体を、すべて世界から外す(Stage::OnDestroyから)
		static void ReleaseStage(Stage* stage);
		//! すべての体を、世界から外す(BaseSceneの後始末から)
		static void ReleaseAll();
		//! 通知を溜める
		static void PushEvent(const PhysicsEvent& ev);
		//! 外すアクターの持ち主を、次のfetchResultsまで覚えておく
		static void RememberReleasedActor(const physx::PxActor* actor, const PhysicsHandle& handle);
		//! 体を登録する・外す
		static void Register(PhysicsBody* body);
		static void Unregister(PhysicsBody* body);
		static void Register(PhysicsCharacter* chara);
		static void Unregister(PhysicsCharacter* chara);
		//! アクターの名前(自分の部品のアクターかどうかを調べる目印)
		static const char* ActorName();
		//! アクターから持ち主を得る。外したあと(removed)は、覚えておいた物から探す
		static bool ResolveHandle(const physx::PxActor* actor, bool removed, PhysicsHandle& out);
		//! 持ち主2つの組に、自分側・相手側の通知を溜める(ステージが違う組は溜めない)
		static void PushPair(PhysicsEvent::Kind kind, const PhysicsHandle& h0, const PhysicsHandle& h1,
			const void* key0, const void* key1, const Vec3& point, const Vec3& normal, float impulse);
	};

	//--------------------------------------------------------------------------------------
	/*!
	@brief	PhysXの体の部品。種類(Static/Dynamic/Kinematic)と形(箱・球・カプセル)を1つにまとめている。
	@details
	使い方:
	  auto body = obj->AddComponent<PhysicsBody>(PhysicsBodyType::Dynamic);
	  body->SetShapeSphere(0.5f);
	  stage->SetPhysicsActive(true);
	形の設定は、アクターができる前(最初に物理を進める前)にする。後から変えると、作り直す(速さは0に戻る)。
	Dynamicは、物理を進めたあとにTransformへ返す。Kinematicは、Transformに書いた位置へ向けて動く。
	Staticを動かしたいときは、Kinematicにする(Staticは、作ったときのTransformのまま)。
	摩擦と跳ね返りは、PhysXの標準どおり、2つの物の値を平均して使う。
	*/
	//--------------------------------------------------------------------------------------
	class PhysicsBody : public Component {
		friend class Physics;
		PhysicsBodyType m_type;
		PhysicsShapeType m_shapeType;
		bool m_sizeSpecified;
		Vec3 m_boxSize;
		float m_radius;
		float m_cylinderHeight;
		Vec3 m_centerOffset;
		float m_staticFriction;
		float m_dynamicFriction;
		float m_restitution;
		bool m_isTrigger;
		float m_mass;
		bool m_freezeRot[3];
		//作ったアクター
		physx::PxRigidActor* m_actor;
		physx::PxRigidDynamic* m_dynamic;
		physx::PxShape* m_shape;
		physx::PxMaterial* m_material;
		bool m_built;
		bool m_destroyed;
		PhysicsHandle m_handle;
		//最後にTransformと合わせた位置と向き
		Vec3 m_syncPos;
		Quat m_syncRot;
		//作る・外す・作り直す
		void Build();
		void ReleaseActor();
		void Invalidate();
		//Physics::StepStageから
		void PrepareStep();
		void SetKinematicStep(float t);
		void AfterStep();
		physx::PxTransform m_kineFrom;
		physx::PxTransform m_kineTo;
	public:
		//--------------------------------------------------------------------------------------
		/*!
		@brief	コンストラクタ
		@param[in]	GameObjectPtr	ゲームオブジェクト
		@param[in]	type	体の種類
		*/
		//--------------------------------------------------------------------------------------
		explicit PhysicsBody(const std::shared_ptr<GameObject>& GameObjectPtr,
			PhysicsBodyType type = PhysicsBodyType::Static);
		virtual ~PhysicsBody();
		//! 体の種類を得る
		PhysicsBodyType GetBodyType() const {
			return m_type;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	箱の形にする。指定しなければ、Transformのスケールが箱の大きさになる
		@param[in]	size	箱の大きさ(縦横高さの全体)
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		void SetShapeBox(const Vec3& size);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	球の形にする。指定しなければ、Transformのスケール Xの半分が半径になる
		@param[in]	radius	半径
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		void SetShapeSphere(float radius);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	カプセルの形にする(縦向き)。指定しなければ、スケール Xの半分が半径、スケール Yが全体の高さになる
		@param[in]	radius	半径
		@param[in]	cylinderHeight	円柱部の高さ(両端の半球は含まない)
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		void SetShapeCapsule(float radius, float cylinderHeight);
		//! 形の種類だけ決める。大きさはTransformのスケールから決まる
		void SetShapeType(PhysicsShapeType shapeType);
		//! 形の種類を得る
		PhysicsShapeType GetShapeType() const {
			return m_shapeType;
		}
		//! 形の中心を、Transformの位置からずらす(SetCenterOffsetと同じ考え)
		void SetCenterOffset(const Vec3& offset);
		//! 形の中心のずらしを得る
		const Vec3& GetCenterOffset() const {
			return m_centerOffset;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	摩擦を決める
		@param[in]	staticFriction	静止摩擦
		@param[in]	dynamicFriction	動摩擦
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		void SetFriction(float staticFriction, float dynamicFriction);
		//! 跳ね返りを決める(0から1。既定は0)
		void SetRestitution(float restitution);
		//! 跳ね返りを得る
		float GetRestitution() const {
			return m_restitution;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	トリガーにする。当たっても押し戻さず、入る・出るの通知(OnTriggerEnter / OnTriggerExit)だけを出す
		@param[in]	b	trueでトリガー
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		void SetTrigger(bool b);
		//! トリガーかどうか
		bool IsTrigger() const {
			return m_isTrigger;
		}
		//! 重さを決める(Dynamicだけ。0なら大きさから決まる)
		void SetMass(float mass);
		//! 重さを得る(Dynamic以外は0)
		float GetMass();
		//! 回らないようにする軸(Dynamicだけ)
		void SetFreezeRotation(bool x, bool y, bool z);
		//! 速さを得る(Dynamic以外は0)
		Vec3 GetVelocity();
		//! 速さを決める(Dynamicだけ)
		void SetVelocity(const Vec3& velocity);
		//! 回る速さ(ラジアン毎秒)を得る(Dynamic以外は0)
		Vec3 GetAngularVelocity();
		//! 回る速さ(ラジアン毎秒)を決める(Dynamicだけ)
		void SetAngularVelocity(const Vec3& velocity);
		//! 力を加える(次に進める1回分だけ効く。単位はN)
		void AddForce(const Vec3& force);
		//! 瞬間の力を加える(力積。単位はN・s)
		void AddImpulse(const Vec3& impulse);
		//! 作ったアクターを得る(まだ作っていなければ、ここで作る)
		physx::PxRigidActor* GetActor();
		//! 世界から外したあとか(ステージが替わった・Destroyされた)
		bool IsDestroyed() const {
			return m_destroyed;
		}
		virtual void OnCreate()override;
		virtual void OnUpdate(double elapsedTime)override;
		virtual void OnDestroy()override;
	};

}
// end namespace basecross
