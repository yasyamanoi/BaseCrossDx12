/*!
@file PlayerInput.cpp
@brief プレイヤーの入力(何をしたいか)を答えるクラス 実体
*/

#include "stdafx.h"
#include "PlayerInput.h"
// STEP1: std::fabs を使う
#include <cmath>

namespace basecross
{
	// 動かすコントローラの番号。0 は1人目のコントローラ(GetControllerVec は4台ぶんの状態を持つ)
	constexpr int ControllerIndex = 0;

	// STEP1: 見上げる操作の、上下の遊び。スティックの上下の倒れがこの値以下なら 0 にする。
	// カメラを回そうとして横に倒すと、親指が少し上下にずれる。ライブラリの遊びは、左右と上下の両方が小さいときにだけ 0 にするので、
	// 横に倒している間は、上下の小さな値もそのまま届く。0.4 なら、横にいっぱい倒したとき、上下へ約 23 度ずれても見上げない
	constexpr float LookUpDeadZone = 0.4f;

	// ボタンの割り当て。割り当てを変えるときは、ここだけ直せばよい
	// 拾う・振るために、押しやすい X と A を空けた。ジャンプは B、ダッシュは右の肩の RB、リセットは中央右の Start にした
	constexpr WORD PickUpButton = XINPUT_GAMEPAD_X;
	constexpr WORD AttackButton = XINPUT_GAMEPAD_A;
	constexpr WORD JumpButton = XINPUT_GAMEPAD_B;
	constexpr WORD DashButton = XINPUT_GAMEPAD_RIGHT_SHOULDER;
	constexpr WORD ResetButton = XINPUT_GAMEPAD_START;
	// ステージの作り直しは、ゲームで使わない Back(View)ボタンにした。遊ぶ操作と間違えて押さないようにする
	constexpr WORD ReloadStageButton = XINPUT_GAMEPAD_BACK;

	// ボタンの切り替えの状態を、このフレームの入力に合わせて進める
	void PlayerInput::Update()
	{
		// RB を押した瞬間に、走る・歩くを入れ替える。走っている間にもう一度押すと、歩きに戻る
		if (IsButtonPressed(DashButton))
		{
			m_isDashing = !m_isDashing;
		}

		// スティックを離したら、歩きに戻す。「離した」の判定は、移動の不感帯と同じ。
		// 遊び(デッドゾーン)の中は GetMoveDirection がちょうど長さ 0 を返すので、その値で調べる。
		// 立ち止まったまま RB を押しても、この行で同じフレームのうちに解けるので、何も起きない(走り出すには、スティックを倒してから押す)
		if (GetMoveDirection().length() == 0.0f)
		{
			m_isDashing = false;
		}
	}

	// 左スティックの入力を、XZ平面の移動方向にして返す
	Vec3 PlayerInput::GetMoveDirection() const
	{
		const CONTROLLER_STATE& controller = GetController();

		// 接続されていなければ入力なし(長さ0)を返す
		if (!controller.bConnected)
		{
			return Vec3(0.0f, 0.0f, 0.0f);
		}

		// スティックを右に倒すと +X、上に倒すと +Z(奥)。
		// スティックの上下(fThumbLY)を、画面の奥行き(Z)に対応させる
		Vec3 moveDirection(controller.fThumbLX, 0.0f, controller.fThumbLY);

		// 斜めに倒すと長さが1を超える(約1.4)ので、1に収める。1以下ならそのまま(弱く倒せばゆっくり動く)
		if (moveDirection.length() > 1.0f)
		{
			moveDirection.normalize();
		}

		return moveDirection;
	}

	// 右スティックの左右の入力を、カメラを回したい向きと強さにして返す
	float PlayerInput::GetCameraTurn() const
	{
		const CONTROLLER_STATE& controller = GetController();

		// 接続されていなければ入力なし(0)を返す
		if (!controller.bConnected)
		{
			return 0.0f;
		}

		// 右に倒すと正、左に倒すと負。上下(fThumbRY)は、見上げる操作(GetCameraLookUp)で使う。
		// スティックが遊び(デッドゾーン)の中にあるときはちょうど 0 になるので、触っていないときにカメラが勝手に回ることはない
		return controller.fThumbRX;
	}

	// STEP1: 右スティックの上下の入力を、見上げたい向きと強さにして返す
	float PlayerInput::GetCameraLookUp() const
	{
		const CONTROLLER_STATE& controller = GetController();

		// 接続されていなければ入力なし(0)を返す
		if (!controller.bConnected)
		{
			return 0.0f;
		}

		const float vertical = controller.fThumbRY;
		if (std::fabs(vertical) <= LookUpDeadZone)
		{
			return 0.0f;
		}
		// 遊びを引いた残りを、いっぱいで 1 になるように割る。遊びを超えた直後は 0 に近い値から始まり、なめらかに増える
		const float strength = (std::fabs(vertical) - LookUpDeadZone) / (1.0f - LookUpDeadZone);
		return (vertical > 0.0f) ? strength : -strength;
	}

	// 左トリガーの押し込みを、0から1にして返す
	float PlayerInput::GetThrowStrength() const
	{
		const CONTROLLER_STATE& controller = GetController();

		// 接続されていなければ入力なし(0)を返す
		if (!controller.bConnected)
		{
			return 0.0f;
		}

		// トリガーの値は 0 から 255。少し触れただけで反応しないように、遊び(XINPUT_GAMEPAD_TRIGGER_THRESHOLD = 30)までは 0 にする
		const int over = controller.bLeftTrigger - XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
		if (over <= 0)
		{
			return 0.0f;
		}
		// 遊びを引いた残りを、いっぱいで 1 になるように割る。遊びを超えた直後は 0 に近い値から始まり、なめらかに増える
		constexpr int TriggerMax = 255;
		return static_cast<float>(over) / static_cast<float>(TriggerMax - XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
	}

	// ダッシュは「ボタンで切り替えた状態」の入力。押している間ではなく、Update が覚えている状態を答える
	bool PlayerInput::IsDashing() const
	{
		return m_isDashing;
	}

	// 拾う・持ち替える・置くのも「押した瞬間」の入力。押しっぱなしで毎フレーム拾おうとしたり、置いてすぐ拾い直したりしないようにする
	bool PlayerInput::IsPickUpTriggered() const
	{
		return IsButtonPressed(PickUpButton);
	}

	// 振るのも「押した瞬間」の入力。押しっぱなしで毎フレーム振り始めないようにする
	bool PlayerInput::IsAttackTriggered() const
	{
		// 狙っている間の A は「投げる」なので、振らない
		return GetThrowStrength() <= 0.0f && IsButtonPressed(AttackButton);
	}

	// 狙っている間の A は「投げる」
	bool PlayerInput::IsThrowTriggered() const
	{
		return GetThrowStrength() > 0.0f && IsButtonPressed(AttackButton);
	}

	// ジャンプは「押した瞬間」の入力。押しっぱなしで毎フレーム始まらないようにする
	bool PlayerInput::IsJumpTriggered() const
	{
		return IsButtonPressed(JumpButton);
	}

	// リセットも「押した瞬間」の入力
	bool PlayerInput::IsResetTriggered() const
	{
		return IsButtonPressed(ResetButton);
	}

	// ステージの作り直しも「押した瞬間」の入力。押しっぱなしで毎フレーム作り直さないようにする
	bool PlayerInput::IsReloadStageTriggered() const
	{
		return IsButtonPressed(ReloadStageButton);
	}

	// 動かすコントローラの状態を返す
	const CONTROLLER_STATE& PlayerInput::GetController() const
	{
		// 4台ぶんのコントローラの状態を、コピーせずに const 参照で受ける
		const auto& controllers = App::GetInputDevice().GetControllerVec();
		return controllers[ControllerIndex];
	}

	// ボタンを押した瞬間(押した最初の1フレームだけ) true を返す
	bool PlayerInput::IsButtonPressed(WORD button) const
	{
		const CONTROLLER_STATE& controller = GetController();
		// 接続されていないときは、ボタンの値が古いまま残るので、必ず接続を確かめる。
		// ビット演算の結果は0かどうかで比べて、bool にする
		return controller.bConnected && (controller.wPressedButtons & button) != 0;
	}

}
// end namespace basecross
