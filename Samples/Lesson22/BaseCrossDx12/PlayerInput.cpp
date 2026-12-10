/*!
@file PlayerInput.cpp
@brief プレイヤーの入力(何をしたいか)を答えるクラス 実体
*/

#include "stdafx.h"
#include "PlayerInput.h"

namespace basecross
{
	// 動かすコントローラの番号。0 は1人目のコントローラ(GetControllerVec は4台ぶんの状態を持つ)
	constexpr int ControllerIndex = 0;

	// ボタンの割り当て。割り当てを変えるときは、ここだけ直せばよい
	constexpr WORD DashButton = XINPUT_GAMEPAD_X;
	constexpr WORD JumpButton = XINPUT_GAMEPAD_A;
	// STEP1: 決定のボタン。ジャンプと同じ A ボタンだが、したいことが違うので、別の名前にしておく
	// (どちらかだけ別のボタンに変えたくなったとき、ここだけ直せばよい)
	constexpr WORD ConfirmButton = XINPUT_GAMEPAD_A;
	constexpr WORD ResetButton = XINPUT_GAMEPAD_B;
	// 右の上のボタン(RB)
	constexpr WORD ShootButton = XINPUT_GAMEPAD_RIGHT_SHOULDER;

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

		// 右に倒すと正、左に倒すと負。上下(fThumbRY)は使わない。
		// スティックが遊び(デッドゾーン)の中にあるときはちょうど 0 になるので、触っていないときにカメラが勝手に回ることはない
		return controller.fThumbRX;
	}

	// ダッシュは「押している間」の入力
	bool PlayerInput::IsDashing() const
	{
		return IsButtonDown(DashButton);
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

	// 撃つのは「押している間」の入力。押している間、Player が決まった間隔で撃ち続ける(連射)
	bool PlayerInput::IsShooting() const
	{
		return IsButtonDown(ShootButton);
	}

	// STEP1: 決定は「押した瞬間」の入力。押しっぱなしにしても、次の画面まで続けて進んでしまわない
	bool PlayerInput::IsConfirmTriggered() const
	{
		return IsButtonPressed(ConfirmButton);
	}

	// 動かすコントローラの状態を返す
	const CONTROLLER_STATE& PlayerInput::GetController() const
	{
		// 4台ぶんのコントローラの状態を、コピーせずに const 参照で受ける
		const auto& controllers = App::GetInputDevice().GetControllerVec();
		return controllers[ControllerIndex];
	}

	// ボタンを押している間 true を返す
	bool PlayerInput::IsButtonDown(WORD button) const
	{
		const CONTROLLER_STATE& controller = GetController();
		// 接続されていないときは、ボタンの値が古いまま残るので、必ず接続を確かめる。
		// ビット演算の結果は0かどうかで比べて、bool にする
		return controller.bConnected && (controller.wButtons & button) != 0;
	}

	// ボタンを押した瞬間(押した最初の1フレームだけ) true を返す
	bool PlayerInput::IsButtonPressed(WORD button) const
	{
		const CONTROLLER_STATE& controller = GetController();
		return controller.bConnected && (controller.wPressedButtons & button) != 0;
	}

}
// end namespace basecross
