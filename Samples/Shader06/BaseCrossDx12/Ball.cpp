/*!
@file Ball.cpp
@brief 球のオブジェクト 実体
*/

#include "stdafx.h"
#include "Ball.h"
// テクスチャ・メッシュ・シェーダーのキー
#include "ResourceKeys.h"
// STEP5: 球を描くコンポーネント
#include "PNTShaderDraw.h"

namespace basecross
{
	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	Ball::Ball(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& velocity) :
		GameObjectEx(stage),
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
		// float への型変換は、土台の ToSeconds に任せる
		const float deltaSeconds = ToSeconds(delta);

		// 速度(m/秒) × 経過時間(秒) = このフレームで進む距離(m)
		// 土台の GetPosition で、位置を読む
		Vec3 position = GetPosition();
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

		SetPosition(position);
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
		// STEP5: 半透明の物は、画面の霧を描いたあとに描くので、自分のシェーダーで霧を計算する必要がある。
		// そこで、シェーダーを選べる描画コンポーネント(PNTShaderDraw)で描く。霧の値は、Fog が渡す
		auto draw = AddComponent<PNTShaderDraw>();
		draw->SetBaseMesh(MeshKey::Sphere);
		draw->SetCompiledVertexShader(ShaderFile::VSLit);
		draw->SetCompiledPixelShader(ShaderFile::PSLitFog);
		// 球は1種類の見た目だけなので、テクスチャのキーは外から受け取らず、ここで直接指定する
		draw->SetTexture(0, TextureKey::Ball);
		// ここから3つは、ライブラリの PNTStaticDraw の半透明と同じ見た目にする設定。
		// 半透明で混ぜて、裏の面も描く。影は、下の Shadowmap が落とすので、このコンポーネントは落とさない
		draw->SetBlend(ShaderBlend::Alpha);
		draw->SetCull(ShaderCull::None);
		draw->SetCastShadow(false);
		// 半透明の部分を透けて見せる。透明処理の指定は描画コンポーネントではなく、GameObject の関数で行う
		SetAlphaActive(true);
	}

	// 最初の位置を設定する
	void Ball::SetupTransform()
	{
		SetPosition(m_startPosition);
	}

	// 物理のボディを用意する
	void Ball::SetupCollision()
	{
		// 球は、自分の OnUpdate で決めた速さで動き続ける。物理の力では動かさず、コードで動かす物なので、Kinematic のボディにする。
		// Kinematic は、Transform の位置へ向かって動き、ほかの物を押しのけるが、自分は押されない。
		// 動かない Static のボディと違い、Transform を動かせばそれについてくる。動き方のコード(OnUpdate)は、これまでのまま変えない
		auto body = AddComponent<PhysicsBody>(PhysicsBodyType::Kinematic);
		// シェイプは球にする。指定が無いときのシェイプは箱なので、球にしたいときは必ず指定する。
		// 半径は、Transform の大きさ(直径 1m)の半分
		constexpr float BallRadius = 0.5f;
		body->SetShapeSphere(BallRadius);
	}

}
// end namespace basecross
