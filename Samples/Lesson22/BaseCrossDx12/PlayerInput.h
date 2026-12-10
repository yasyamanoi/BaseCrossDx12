/*!
@file PlayerInput.h
@brief プレイヤーの入力(何をしたいか)を答えるクラス
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// プレイヤーが「何をしたいか」を答えるクラス。ボタンの名前ではなく、したいことの名前で聞く。
	// どのボタンやスティックに割り当てているかは、このクラスの中(PlayerInput.cpp)だけが知っている。
	// メンバ変数を持たないので、コンストラクタは書かない(コンパイラが用意してくれる)
	class PlayerInput
	{
	public :
		// 移動したい方向(XZ平面。長さ0から1)を返す。入力が無ければ長さ0
		Vec3 GetMoveDirection() const;

		// カメラを回したい向きと強さ(-1から1。右に回したいとき正)を返す。入力が無ければ 0
		float GetCameraTurn() const;

		// ダッシュしたいとき(ボタンを押している間)true を返す
		bool IsDashing() const;

		// ジャンプしたいとき(ボタンを押した瞬間だけ)true を返す
		bool IsJumpTriggered() const;

		// 最初の位置に戻りたいとき(ボタンを押した瞬間だけ)true を返す
		bool IsResetTriggered() const;

		// 撃ちたいとき(ボタンを押している間)true を返す
		bool IsShooting() const;

		// STEP1: 決定したいとき(ボタンを押した瞬間だけ)true を返す。タイトルや結果の画面で、次へ進むときに使う
		bool IsConfirmTriggered() const;

	private:
		// 動かすコントローラの状態を返す。接続されていなくても返すので、使う側が bConnected を確かめる
		const CONTROLLER_STATE& GetController() const;

		// ボタンを押している間 true を返す。コントローラが無ければ false
		bool IsButtonDown(WORD button) const;

		// ボタンを押した瞬間(押した最初の1フレームだけ) true を返す。コントローラが無ければ false
		bool IsButtonPressed(WORD button) const;
	};
}
// end namespace basecross
