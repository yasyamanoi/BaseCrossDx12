/*!
@file Player.cpp
@brief プレイヤー(コントローラで動かす球) 実体
*/

#include "stdafx.h"
#include "Player.h"
// テクスチャとメッシュのキー
#include "ResourceKeys.h"
// std::clamp を使う
#include <algorithm>

namespace basecross
{
	// 動かすコントローラの番号。0 は1人目のコントローラ(GetControllerVec は4台ぶんの状態を持つ)
	constexpr int ControllerIndex = 0;
	// スティックを最大まで倒したときの移動の速さ(m/秒)
	constexpr float MoveSpeed = 4.0f;
	// STEP2: ダッシュ中の速さが、ふだんの何倍になるか(倍率なので単位は無い)
	constexpr float DashSpeedScale = 2.0f;
	// STEP4: ダッシュに使うボタン。割り当てを変えるときは、ここだけ直せばよい
	constexpr WORD DashButton = XINPUT_GAMEPAD_X;
	// 床から落ちないための、原点からの距離の上限(m)。床(20m x 14m)の半分から球の半径0.5を引いた値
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
		// 入力を読む・移動量を求める・位置に反映する、は Move にまとめた
		Move(static_cast<float>(delta));

		// STEP3: A ボタンで見た目を切り替える
		UpdateLook();

		// STEP4: B ボタンで最初の位置に戻る
		UpdateReset();
	}

	// 影(シャドウマップ)を用意する
	void Player::SetupShadow()
	{
		// このプレイヤーの影を作る。影の形に使うメッシュは、見た目と同じ球にする
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(MeshKey::Sphere);
	}

	// 見た目(描画コンポーネント)を用意する
	void Player::SetupDraw()
	{
		// 描画コンポーネントを付けて、球のメッシュと模様を指定する
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(MeshKey::Sphere);
		// 半透明の模様ではないので、SetAlphaActive は必要ない
		draw->SetBaseTexture(TextureKey::Player);
	}

	// 最初の位置を設定する
	void Player::SetupTransform()
	{
		auto transform = GetComponent<Transform>();
		transform->SetPosition(m_startPosition);
	}

	// STEP4: A ボタンを押した瞬間に見た目を切り替える
	void Player::UpdateLook()
	{
		if (IsButtonPressed(XINPUT_GAMEPAD_A))
		{
			m_isAlternateLook = !m_isAlternateLook;
			const std::wstring& textureKey = m_isAlternateLook ? TextureKey::PlayerAlternate : TextureKey::Player;
			// 描画のたびに今のテクスチャを参照するので、実行中に差し替えてもよい
			GetComponent<PNTStaticDraw>()->SetBaseTexture(textureKey);
		}
	}

	// STEP4: B ボタンを押した瞬間に、最初の位置へ戻る
	void Player::UpdateReset()
	{
		if (IsButtonPressed(XINPUT_GAMEPAD_B))
		{
			GetComponent<Transform>()->SetPosition(m_startPosition);
		}
	}

	// STEP4: 動かすコントローラの状態を返す
	const CONTROLLER_STATE& Player::GetController() const
	{
		// 4台ぶんのコントローラの状態を、コピーせずに const 参照で受ける
		const auto& controllers = App::GetInputDevice().GetControllerVec();
		return controllers[ControllerIndex];
	}

	// STEP4: ボタンを押している間 true を返す
	bool Player::IsButtonDown(WORD button) const
	{
		const CONTROLLER_STATE& controller = GetController();
		// 接続されていないときは、ボタンの値が古いまま残るので、必ず接続を確かめる。
		// ビット演算の結果は0かどうかで比べて、bool にする
		return controller.bConnected && (controller.wButtons & button) != 0;
	}

	// STEP4: ボタンを押した瞬間(押した最初の1フレームだけ) true を返す
	bool Player::IsButtonPressed(WORD button) const
	{
		const CONTROLLER_STATE& controller = GetController();
		return controller.bConnected && (controller.wPressedButtons & button) != 0;
	}

	// 左スティックの入力を、XZ平面の移動方向にして返す
	Vec3 Player::GetMoveInput() const
	{
		const CONTROLLER_STATE& controller = GetController();

		// 接続されていなければ入力なし(長さ0)を返す
		if (!controller.bConnected)
		{
			return Vec3(0.0f, 0.0f, 0.0f);
		}

		// スティックを右に倒すと +X、上に倒すと +Z(奥)。
		// スティックの上下(fThumbLY)を、画面の奥行き(Z)に対応させる
		Vec3 moveInput(controller.fThumbLX, 0.0f, controller.fThumbLY);

		// 斜めに倒すと長さが1を超える(約1.4)ので、1に収める。1以下ならそのまま(弱く倒せばゆっくり動く)
		if (moveInput.length() > 1.0f)
		{
			moveInput.normalize();
		}

		return moveInput;
	}

	// 入力から移動量を求めて、位置に足す
	void Player::Move(float deltaSeconds)
	{
		const Vec3 moveInput = GetMoveInput();

		// STEP2: ダッシュボタンを押している間は、速さを DashSpeedScale 倍にする
		float speed = MoveSpeed;
		if (IsButtonDown(DashButton))
		{
			speed *= DashSpeedScale;
		}

		// 入力(長さ0から1) × 速さ(m/秒) × 経過時間(秒) = このフレームの移動量(m)。最大まで倒すと speed の速さになる
		const Vec3 movement = moveInput * (speed * deltaSeconds);

		auto transform = GetComponent<Transform>();
		Vec3 position = transform->GetPosition() + movement;

		// 床の外に出ないよう、位置を範囲の中に収める
		position.x = std::clamp(position.x, -MoveLimitX, MoveLimitX);
		position.z = std::clamp(position.z, -MoveLimitZ, MoveLimitZ);

		transform->SetPosition(position);
	}

}
// end namespace basecross
