/*!
@file Ball.cpp
@brief 球のオブジェクト 実体
*/

#include "stdafx.h"
#include "Ball.h"

namespace basecross
{
	// コンストラクタ
	// STEP5: 受け取った値を、初期化子リストでメンバ変数に入れる
	Ball::Ball(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& velocity) :
		GameObject(stage),
		m_startPosition(position),
		m_velocity(velocity)
	{
	}

	// 初期化処理
	void Ball::OnCreate()
	{
		SetupDraw();
		SetupTransform();
	}

	// 更新処理
	void Ball::OnUpdate(double delta)
	{
		const float deltaSeconds = static_cast<float>(delta);
		auto transform = GetComponent<Transform>();

		// STEP6: 速度(m/秒) × 経過時間(秒) = このフレームで進む距離(m)
		Vec3 position = transform->GetPosition();
		position += m_velocity * deltaSeconds;

		// STEP6: 原点から左右にこの距離(単位はm)まで行ったら折り返す
		constexpr float MoveLimitX = 4.0f;
		// 端を超えた分は位置を端に戻す。戻さないと、端の外で毎フレーム符号が反転して震えることがある
		if (position.x > MoveLimitX)
		{
			position.x = MoveLimitX;
			m_velocity.x = -m_velocity.x;
		}
		else if (position.x < -MoveLimitX)
		{
			position.x = -MoveLimitX;
			m_velocity.x = -m_velocity.x;
		}

		transform->SetPosition(position);
	}

	// STEP5: 見た目(描画コンポーネント)を用意する
	void Ball::SetupDraw()
	{
		// 描画コンポーネントを付けて、球のメッシュを指定する
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(L"DEFAULT_SPHERE");
	}

	// STEP5: 最初の位置を設定する
	void Ball::SetupTransform()
	{
		auto transform = GetComponent<Transform>();
		transform->SetPosition(m_startPosition);
	}

}
// end namespace basecross
