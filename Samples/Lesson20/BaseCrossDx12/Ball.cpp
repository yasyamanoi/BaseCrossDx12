/*!
@file Ball.cpp
@brief 球のオブジェクト 実体
*/

#include "stdafx.h"
#include "Ball.h"
// テクスチャとメッシュのキー
#include "ResourceKeys.h"

namespace basecross
{
	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	Ball::Ball(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& velocity) :
		GameObject(stage),
		m_startPosition(position),
		m_velocity(velocity)
	{
	}

	// 初期化処理
	void Ball::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
		SetupCollision();
	}

	// 更新処理
	void Ball::OnUpdate(double delta)
	{
		const float deltaSeconds = static_cast<float>(delta);

		// 速度(m/秒) × 経過時間(秒) = このフレームで進む距離(m)。
		// STEP4: 毎フレーム呼ばれるので、GetComponent で探さず、覚えておいたコンポーネントを使う
		Vec3 position = m_transform->GetPosition();
		position += m_velocity * deltaSeconds;

		// 原点から左右にこの距離(単位はm)まで行ったら折り返す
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

		m_transform->SetPosition(position);
	}

	// 影(シャドウマップ)を用意する
	void Ball::SetupShadow()
	{
		// この球の影を作る。影の形に使うメッシュは、見た目と同じ球にする
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(MeshKey::Sphere);
	}

	// 見た目(描画コンポーネント)を用意する
	void Ball::SetupDraw()
	{
		// 描画コンポーネントを付けて、球のメッシュを指定する
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(MeshKey::Sphere);
		// 球は1種類の見た目だけなので、テクスチャのキーは外から受け取らず、ここで直接指定する
		draw->SetBaseTexture(TextureKey::Ball);
		// 半透明の部分を透けて見せる。透明処理の指定は描画コンポーネントではなく、GameObject の関数で行う
		SetAlphaActive(true);
	}

	// 最初の位置を設定する
	void Ball::SetupTransform()
	{
		// STEP4: Transform は最初から付いているので、GetComponent で取り出してメンバ変数に覚える
		m_transform = GetComponent<Transform>();
		m_transform->SetPosition(m_startPosition);
	}

	// 衝突判定を用意する
	void Ball::SetupCollision()
	{
		// 球の形の衝突判定を付ける。大きさは Transform の大きさ(直径 1m)がそのまま使われる
		auto collision = AddComponent<CollisionSphere>();
		// 球は、自分の OnUpdate で決めた速さで動き続ける。ぶつかっても押し戻されないよう Fixed にする。
		// すると、球にぶつかったプレイヤーだけが押される
		collision->SetFixed(true);
	}

}
// end namespace basecross
