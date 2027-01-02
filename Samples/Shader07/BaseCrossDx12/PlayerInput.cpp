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
	// STEP1: 右スティックの上下の遊び。横に倒したときの小さな上下のずれで見上げないように、大きめにする
	constexpr float LookUpDeadZone = 0.4f;

	// ボタンの割り当て。割り当てを変えるときは、ここだけ直せばよい
	// 拾う・振るために、押しやすい X と A を空けた。ジャンプは B、ダッシュは右の肩の RB、リセットは中央右の Start にした
	constexpr WORD PickUpButton = XINPUT_GAMEPAD_X;
	constexpr WORD AttackButton = XINPUT_GAMEPAD_A;
	constexpr WORD JumpButton = XINPUT_GAMEPAD_B;
	constexpr WORD DashButton = XINPUT_GAMEPAD_RIGHT_SHOULDER;
	constexpr WORD ResetButton = XINPUT_GAMEPAD_START;
	// 板を右へ回すボタンと、左へ回すボタン(押している間、回る)。十字キーの右と左にした。
	// 肩のボタン(RB・LB)は、RB がダッシュに割り当て済みで、LB だけでは左右の2つに足りないため、板には使わない
	constexpr WORD BoardTurnRightButton = XINPUT_GAMEPAD_DPAD_RIGHT;
	constexpr WORD BoardTurnLeftButton = XINPUT_GAMEPAD_DPAD_LEFT;
	// 迷路の描き方を入れ替えるボタン。十字キーの上(右と左は板を回すのに使っている)
	constexpr WORD DrawModeButton = XINPUT_GAMEPAD_DPAD_UP;
	// 溶けた箱を戻すボタン。空いているボタン(X が拾う、A が振る、B がジャンプ、RB がダッシュ、Start がリセット、十字キーの左右が板)から選んだ
	constexpr WORD RestoreButton = XINPUT_GAMEPAD_Y;
	// 火花と爆発を出すボタン。左の肩の LB
	constexpr WORD EffectButton = XINPUT_GAMEPAD_LEFT_SHOULDER;
	// 魔法の範囲を、円と扇で入れ替えるボタン。十字キーの下(詠唱は左のトリガー)
	constexpr WORD CastShapeButton = XINPUT_GAMEPAD_DPAD_DOWN;
	// 霧の種類を切り替えるボタン。空いている BACK(中央左)
	constexpr WORD FogModeButton = XINPUT_GAMEPAD_BACK;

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
		if (!controller.bConnected)
		{
			return 0.0f;
		}

		const float vertical = controller.fThumbRY;
		if (std::fabs(vertical) <= LookUpDeadZone)
		{
			return 0.0f;
		}
		// 遊びを超えたぶんを、0 から 1 に割り直す。遊びを超えた直後は 0 に近い値から始まり、なめらかに増える
		const float strength = (std::fabs(vertical) - LookUpDeadZone) / (1.0f - LookUpDeadZone);
		return vertical > 0.0f ? strength : -strength;
	}

	// ダッシュは「ボタンで切り替えた状態」の入力。押している間ではなく、Update が覚えている状態を答える
	bool PlayerInput::IsDashing() const
	{
		return m_isDashing;
	}

	// 拾う・置くのも「押した瞬間」の入力。押しっぱなしで毎フレーム拾おうとしたり、置いてすぐ拾い直したりしないようにする
	bool PlayerInput::IsPickUpTriggered() const
	{
		return IsButtonPressed(PickUpButton);
	}

	// 振るのも「押した瞬間」の入力。押しっぱなしで毎フレーム振り始めないようにする
	bool PlayerInput::IsAttackTriggered() const
	{
		return IsButtonPressed(AttackButton);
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

	// 戻すのも「押した瞬間」の入力。押しっぱなしで、戻す・溶ける・戻す、と繰り返さないようにする
	bool PlayerInput::IsRestoreTriggered() const
	{
		return IsButtonPressed(RestoreButton);
	}

	// 描き方の入れ替えも「押した瞬間」の入力。押しっぱなしで、毎フレーム入れ替わらないようにする
	bool PlayerInput::IsDrawModeTriggered() const
	{
		return IsButtonPressed(DrawModeButton);
	}

	// 火花を出すのも「押した瞬間」の入力
	bool PlayerInput::IsEffectTriggered() const
	{
		return IsButtonPressed(EffectButton);
	}

	// トリガーはボタンと違い、引いた深さ(0~255)で分かる。遊び(XINPUT_GAMEPAD_TRIGGER_THRESHOLD)より深ければ、引いているとみなす
	bool PlayerInput::IsCastHeld() const
	{
		const CONTROLLER_STATE& controller = GetController();
		return controller.bConnected && controller.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
	}

	// STEP8: 時刻は、右のトリガーを引いている間だけ進める
	bool PlayerInput::IsTimeAdvanceHeld() const
	{
		const CONTROLLER_STATE& controller = GetController();
		return controller.bConnected && controller.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
	}

	// 形の入れ替えも「押した瞬間」の入力
	bool PlayerInput::IsCastShapeTriggered() const
	{
		return IsButtonPressed(CastShapeButton);
	}

	// 霧の切り替えも「押した瞬間」の入力
	bool PlayerInput::IsFogModeTriggered() const
	{
		return IsButtonPressed(FogModeButton);
	}

	// 板を回したい向きを、十字キーの右・左から決める
	float PlayerInput::GetBoardTurn() const
	{
		float turn = 0.0f;
		if (IsButtonDown(BoardTurnRightButton))
		{
			turn += 1.0f;
		}
		if (IsButtonDown(BoardTurnLeftButton))
		{
			turn -= 1.0f;
		}
		return turn;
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
		// 接続されていないときは、ボタンの値が古いまま残るので、必ず接続を確かめる。
		// ビット演算の結果は0かどうかで比べて、bool にする
		return controller.bConnected && (controller.wPressedButtons & button) != 0;
	}

}
// end namespace basecross
