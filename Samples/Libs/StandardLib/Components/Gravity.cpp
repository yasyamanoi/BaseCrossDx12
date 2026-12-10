/*!
@file Gravity.cpp
@brief 重力コンポーネント　実体
*/
#include "stdafx.h"

namespace basecross {

	//--------------------------------------------------------------------------------------
	///	 重力コンポーネント
	//--------------------------------------------------------------------------------------
	Gravity::Gravity(const std::shared_ptr<GameObject>& GameObjectPtr, const Vec3& gravity) :
		Component(GameObjectPtr),
		m_Gravity(0),
		m_GravityVelocity(0)
	{
		m_Gravity = gravity;
	}

	Gravity::~Gravity() {}

	Vec3 Gravity::GetGravity() const {
		return m_Gravity;
	}
	void Gravity::SetGravity(const Vec3& gravity) {
		m_Gravity = gravity;
	}
	void Gravity::SetGravityZero() {
		m_Gravity = Vec3(0);
	}
	Vec3 Gravity::GetGravityVelocity() const {
		return m_GravityVelocity;
	}
	void Gravity::SetGravityVelocity(const Vec3& GravityVelocity) {
		m_GravityVelocity = GravityVelocity;
	}
	void Gravity::SetGravityVelocityZero() {
		m_GravityVelocity = Vec3(0);
	}

	void Gravity::StartJump(const Vec3& JumpVelocity) {
		m_GravityVelocity = JumpVelocity;
	}


	void Gravity::OnUpdate(double elapsedTime) {
		//コリジョンがあって、スリープ状態なら更新しない
		auto PtrCollision = GetGameObject()->GetComponent<Collision>(false);
		if (PtrCollision && PtrCollision->IsSleep()) {
			return;
		}
		auto ptrTransform = GetGameObject()->GetComponent<Transform>();
		//前回のターンからの時間
		float f_elapsedTime = (float)elapsedTime;
		m_GravityVelocity += m_Gravity * f_elapsedTime;
		auto pos = ptrTransform->GetPosition();
		pos += m_GravityVelocity * f_elapsedTime;
		ptrTransform->SetPosition(pos);
	}


}
// end namespace basecross
