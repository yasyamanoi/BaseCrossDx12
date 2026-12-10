/*!
@file PlayerInput.cpp
@brief プレイヤーの入力(何をしたいか)を答えるクラス 実体
*/

#include "stdafx.h"
#include "PlayerInput.h"

namespace basecross
{
	// STEP3: 動かすコントローラの番号。0 は1人目のコントローラ(GetControllerVec は4台ぶんの状態を持つ)
	constexpr int ControllerIndex = 0;

	// STEP3: ボタンの割り当て。割り当てを変えるときは、ここだけ直せばよい
	constexpr WORD DashButton = XINPUT_GAMEPAD_X;
	constexpr WORD LookChangeButton = XINPUT_GAMEPAD_A;
	constexpr WORD ResetButton = XINPUT_GAMEPAD_B;

	// STEP3: 左スティックの入力を、XZ平面の移動方向にして返す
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

	// STEP3: ダッシュは「押している間」の入力
	bool PlayerInput::IsDashing() const
	{
		return IsButtonDown(DashButton);
	}

	// STEP3: 見た目の切り替えは「押した瞬間」の入力。押しっぱなしで毎フレーム切り替わらないようにする
	bool PlayerInput::IsLookChangeTriggered() const
	{
		return IsButtonPressed(LookChangeButton);
	}

	// STEP3: リセットも「押した瞬間」の入力
	bool PlayerInput::IsResetTriggered() const
	{
		return IsButtonPressed(ResetButton);
	}

	// STEP3: 動かすコントローラの状態を返す
	const CONTROLLER_STATE& PlayerInput::GetController() const
	{
		// 4台ぶんのコントローラの状態を、コピーせずに const 参照で受ける
		const auto& controllers = App::GetInputDevice().GetControllerVec();
		return controllers[ControllerIndex];
	}

	// STEP3: ボタンを押している間 true を返す
	bool PlayerInput::IsButtonDown(WORD button) const
	{
		const CONTROLLER_STATE& controller = GetController();
		// 接続されていないときは、ボタンの値が古いまま残るので、必ず接続を確かめる。
		// ビット演算の結果は0かどうかで比べて、bool にする
		return controller.bConnected && (controller.wButtons & button) != 0;
	}

	// STEP3: ボタンを押した瞬間(押した最初の1フレームだけ) true を返す
	bool PlayerInput::IsButtonPressed(WORD button) const
	{
		const CONTROLLER_STATE& controller = GetController();
		return controller.bConnected && (controller.wPressedButtons & button) != 0;
	}

}
// end namespace basecross
