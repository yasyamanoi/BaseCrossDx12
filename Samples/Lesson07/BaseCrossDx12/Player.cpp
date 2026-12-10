/*!
@file Player.cpp
@brief プレイヤー(左スティックで動かす球) 実体
*/

#include "stdafx.h"
#include "Player.h"
// STEP2: テクスチャとメッシュのキー
#include "ResourceKeys.h"
// STEP6: std::clamp を使う
#include <algorithm>

namespace basecross
{
	// STEP3: 動かすコントローラの番号。0 は1人目のコントローラ(GetControllerVec は4台ぶんの状態を持つ)
	constexpr int ControllerIndex = 0;
	// STEP3: スティックを最大まで倒したときの移動の速さ(m/秒)
	constexpr float MoveSpeed = 4.0f;
	// STEP6: 床から落ちないための、原点からの距離の上限(m)。床(20m x 14m)の半分から球の半径0.5を引いた値
	constexpr float MoveLimitX = 9.5f;
	constexpr float MoveLimitZ = 6.5f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	Player::Player(const std::shared_ptr<Stage>& stage, const Vec3& position) :
		GameObject(stage),
		m_startPosition(position)
	{
	}

	// 初期化処理
	void Player::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
	}

	// 更新処理
	void Player::OnUpdate(double delta)
	{
		// STEP4: 入力を読む・移動量を求める・位置に反映する、は Move にまとめた
		Move(static_cast<float>(delta));
	}

	// STEP2: 影(シャドウマップ)を用意する
	void Player::SetupShadow()
	{
		// このプレイヤーの影を作る。影の形に使うメッシュは、見た目と同じ球にする
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(MeshKey::Sphere);
	}

	// STEP2: 見た目(描画コンポーネント)を用意する
	void Player::SetupDraw()
	{
		// 描画コンポーネントを付けて、球のメッシュと模様を指定する
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(MeshKey::Sphere);
		// 半透明の模様ではないので、SetAlphaActive は必要ない
		draw->SetBaseTexture(TextureKey::Player);
	}

	// STEP2: 最初の位置を設定する
	void Player::SetupTransform()
	{
		auto transform = GetComponent<Transform>();
		transform->SetPosition(m_startPosition);
	}

	// STEP4: 左スティックの入力を、XZ平面の移動方向にして返す
	Vec3 Player::GetMoveInput() const
	{
		// 4台ぶんのコントローラの状態を、コピーせずに const 参照で受ける
		const auto& controllers = App::GetInputDevice().GetControllerVec();
		const CONTROLLER_STATE& controller = controllers[ControllerIndex];

		// 接続されていなければ入力なし(長さ0)を返す
		if (!controller.bConnected)
		{
			return Vec3(0.0f, 0.0f, 0.0f);
		}

		// スティックを右に倒すと +X、上に倒すと +Z(奥)。
		// スティックの上下(fThumbLY)を、画面の奥行き(Z)に対応させる
		Vec3 moveInput(controller.fThumbLX, 0.0f, controller.fThumbLY);

		// STEP5: 斜めに倒すと長さが1を超える(約1.4)ので、1に収める。1以下ならそのまま(弱く倒せばゆっくり動く)
		if (moveInput.length() > 1.0f)
		{
			moveInput.normalize();
		}

		return moveInput;
	}

	// STEP4: 入力から移動量を求めて、位置に足す
	void Player::Move(float deltaSeconds)
	{
		const Vec3 moveInput = GetMoveInput();
		// 入力(長さ0から1) × 速さ(m/秒) × 経過時間(秒) = このフレームの移動量(m)。最大まで倒すと MoveSpeed の速さになる
		const Vec3 movement = moveInput * (MoveSpeed * deltaSeconds);

		auto transform = GetComponent<Transform>();
		Vec3 position = transform->GetPosition() + movement;

		// STEP6: 床の外に出ないよう、位置を範囲の中に収める
		position.x = std::clamp(position.x, -MoveLimitX, MoveLimitX);
		position.z = std::clamp(position.z, -MoveLimitZ, MoveLimitZ);

		transform->SetPosition(position);
	}

}
// end namespace basecross
