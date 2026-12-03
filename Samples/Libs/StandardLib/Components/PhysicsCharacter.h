/*!
@file PhysicsCharacter.h
@brief PhysXのキャラクター(歩く人)の部品
*/

#pragma once
#include "stdafx.h"

namespace basecross {

	//--------------------------------------------------------------------------------------
	/*!
	@brief	PhysXのキャラクターの部品(縦向きのカプセル。PxCapsuleControllerを包む)
	@details
	使い方:
	  auto chara = obj->AddComponent<PhysicsCharacter>();
	  chara->SetCapsule(0.8f, 1.0f);
	  stage->SetPhysicsActive(true);
	  //毎フレーム、自分で決めた移動量(重力による落下を含む)を渡す
	  chara->Move(Vec3(vx, vy, vz) * elapsedTime, (float)elapsedTime);
	  bool onGround = chara->IsGrounded();
	重力は持たない。落ちる速さは、使う側が決めて、移動量に入れる。
	IsGrounded()は、下へ動かそうとして床に当たったときにtrueになる。立っているあいだも、毎フレーム少し下へ動かす量を渡すこと。
	Transformの位置は、カプセルの中心からSetCenterOffsetの分だけずらした点。向き(回転)は、物理の側では使わない。
	Dynamicの体に当たったら、SetPushPowerの力で押す。0にすれば押さない。
	当たった物へは、OnContactEnter / OnContactStay / OnContactExit(キャラクター側と相手側の両方)を、Moveのあとの次の物理の更新で配る。
	落ちてきた物に当たられたときの接触の通知は出ない(キャラクター自身がMoveで当たったものだけ)。
	*/
	//--------------------------------------------------------------------------------------
	class PhysicsCharacter : public Component, private physx::PxUserControllerHitReport, private physx::PxQueryFilterCallback {
		friend class Physics;
		//大きさ(指定が無ければ、Transformのスケールから。直径=スケールX、全体の高さ=スケールY)
		bool m_sizeSpecified;
		float m_diameter;
		float m_height;			//円柱部の高さ(両端の半球は含まない)
		Vec3 m_centerOffset;
		float m_stepOffset;
		float m_slopeLimit;		//登れる坂の角度(度)
		float m_skinWidth;
		float m_pushPower;
		//作ったコントローラー
		physx::PxController* m_controller;
		physx::PxMaterial* m_material;
		bool m_built;
		bool m_destroyed;
		PhysicsHandle m_handle;
		//最後にTransformと合わせた位置
		Vec3 m_syncPos;
		bool m_forceSync;
		//最後のMoveの結果
		bool m_grounded;
		bool m_ceiling;
		bool m_side;
		float m_elapsed;
		//今回のMoveで当たった物と、前回のMoveで当たった物
		struct HitRecord {
			const physx::PxActor* actor;
			std::weak_ptr<GameObject> object;
			Vec3 point;
			Vec3 normal;
		};
		std::vector<HitRecord> m_curHits;
		std::vector<HitRecord> m_prevHits;
		void Build();
		void QueueEvents();
		//PxUserControllerHitReport
		virtual void onShapeHit(const physx::PxControllerShapeHit& hit)override;
		virtual void onControllerHit(const physx::PxControllersHit& hit)override {}
		virtual void onObstacleHit(const physx::PxControllerObstacleHit& hit)override {}
		//PxQueryFilterCallback
		virtual physx::PxQueryHitType::Enum preFilter(const physx::PxFilterData& filterData, const physx::PxShape* shape,
			const physx::PxRigidActor* actor, physx::PxHitFlags& queryFlags)override;
		virtual physx::PxQueryHitType::Enum postFilter(const physx::PxFilterData& filterData, const physx::PxQueryHit& hit,
			const physx::PxShape* shape, const physx::PxRigidActor* actor)override;
	public:
		//--------------------------------------------------------------------------------------
		/*!
		@brief	コンストラクタ
		@param[in]	GameObjectPtr	ゲームオブジェクト
		*/
		//--------------------------------------------------------------------------------------
		explicit PhysicsCharacter(const std::shared_ptr<GameObject>& GameObjectPtr);
		virtual ~PhysicsCharacter();
		//--------------------------------------------------------------------------------------
		/*!
		@brief	カプセルの大きさを決める。指定しなければ、直径はTransformのスケールX、全体の高さはスケールY
		@param[in]	diameter	直径
		@param[in]	cylinderHeight	円柱部の高さ(両端の半球は含まない)。全体の高さは、これに直径を足した値
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		void SetCapsule(float diameter, float cylinderHeight);
		//! カプセルの中心を、Transformの位置からずらす(足元を位置にしたいときなど)
		void SetCenterOffset(const Vec3& offset);
		//! カプセルの中心のずらしを得る
		const Vec3& GetCenterOffset() const {
			return m_centerOffset;
		}
		//! 登れる段差の高さ(既定は0.3)
		void SetStepOffset(float stepOffset);
		//! 登れる坂の角度(度。既定は45)。これより急な坂は登れない
		void SetSlopeLimit(float degree);
		//! 床や壁との間に空ける隙間(既定は0.03)。大きいと、床から浮いて見える
		void SetSkinWidth(float skinWidth);
		//! Dynamicの体を押す力(単位N。既定は100)。0にすれば押さない
		void SetPushPower(float power);
		//! Dynamicの体を押す力を得る
		float GetPushPower() const {
			return m_pushPower;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	その場で動かして、Transformへ書き戻す
		@param[in]	displacement	移動量(今回動かしたい分。速さ×経過時間)
		@param[in]	elapsedTime	経過時間(秒)
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		void Move(const Vec3& displacement, float elapsedTime);
		//! 最後のMoveで、下に当たったか(着地)
		bool IsGrounded() const {
			return m_grounded;
		}
		//! 最後のMoveで、上に当たったか(天井)
		bool IsTouchingCeiling() const {
			return m_ceiling;
		}
		//! 最後のMoveで、横に当たったか(壁)
		bool IsTouchingSide() const {
			return m_side;
		}
		//! ステージ(内部用)
		Stage* GetStagePtr() const {
			return m_handle.stage;
		}
		//! コントローラーを外す(内部用。ステージが替わるとき・Destroyのとき)
		void ReleaseController();
		virtual void OnCreate()override;
		virtual void OnUpdate(double elapsedTime)override {}
		virtual void OnDestroy()override;
	};

}
// end namespace basecross
