/*!
@file PlayerInput.h
@brief プレイヤーの入力(何をしたいか)を答えるクラス
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// STEP2: プレイヤーが「何をしたいか」を答えるクラス。ボタンの名前ではなく、したいことの名前で聞く。
	// どのボタンやスティックに割り当てているかは、このクラスの中(PlayerInput.cpp)だけが知っている。
	// メンバ変数を持たないので、コンストラクタは書かない(コンパイラが用意してくれる)
	class PlayerInput
	{
	public :
		// STEP2: 移動したい方向(XZ平面。長さ0から1)を返す。入力が無ければ長さ0
		Vec3 GetMoveDirection() const;

		// STEP2: ダッシュしたいとき(ボタンを押している間)true を返す
		bool IsDashing() const;

		// STEP2: 見た目を切り替えたいとき(ボタンを押した瞬間だけ)true を返す
		bool IsLookChangeTriggered() const;

		// STEP2: 最初の位置に戻りたいとき(ボタンを押した瞬間だけ)true を返す
		bool IsResetTriggered() const;

	private:
		// STEP3: 動かすコントローラの状態を返す。接続されていなくても返すので、使う側が bConnected を確かめる
		const CONTROLLER_STATE& GetController() const;

		// STEP3: ボタンを押している間 true を返す。コントローラが無ければ false
		bool IsButtonDown(WORD button) const;

		// STEP3: ボタンを押した瞬間(押した最初の1フレームだけ) true を返す。コントローラが無ければ false
		bool IsButtonPressed(WORD button) const;
	};
}
// end namespace basecross
