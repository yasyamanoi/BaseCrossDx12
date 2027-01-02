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
	// ダッシュが切り替え式になったので、メンバ変数を1つ持つ。初期値を宣言のところに書いてあるので、コンストラクタは書かない(コンパイラが用意してくれる)
	class PlayerInput
	{
	public :
		// 毎フレームの最初に1度だけ呼ぶ。ボタンの切り替え(ダッシュ)の状態を、このフレームの入力に合わせて進める
		void Update();

		// 移動したい方向(XZ平面。長さ0から1)を返す。入力が無ければ長さ0
		Vec3 GetMoveDirection() const;

		// カメラを回したい向きと強さ(-1から1。右に回したいとき正)を返す。入力が無ければ 0
		float GetCameraTurn() const;

		// STEP1: 見上げたい向きと強さ(-1から1。上を見たいとき正)を返す。入力が無ければ 0
		float GetCameraLookUp() const;

		// ダッシュしたいとき(ボタンで切り替えた状態。スティックを離すと解ける)true を返す
		bool IsDashing() const;

		// 近くの物を拾いたいとき、持っている物を置きたいとき(同じボタン。押した瞬間だけ)true を返す。
		// どちらをするかは、持っているかどうかで Player が決める
		bool IsPickUpTriggered() const;

		// 振りたいとき(ボタンを押した瞬間だけ)true を返す
		bool IsAttackTriggered() const;

		// ジャンプしたいとき(ボタンを押した瞬間だけ)true を返す
		bool IsJumpTriggered() const;

		// 最初の位置に戻りたいとき(ボタンを押した瞬間だけ)true を返す
		bool IsResetTriggered() const;

		// 板を回したい向き(右に回したいとき 1、左に回したいとき -1、回さないとき 0)を返す。両方押していれば 0
		float GetBoardTurn() const;

		// 溶けた箱を元に戻したいとき(ボタンを押した瞬間だけ)true を返す
		bool IsRestoreTriggered() const;

		// 迷路の描き方(1個ずつ描く・まとめて描く)を入れ替えたいとき(ボタンを押した瞬間だけ)true を返す
		bool IsDrawModeTriggered() const;

		// 火花と爆発を出したいとき(ボタンを押した瞬間だけ)true を返す
		bool IsEffectTriggered() const;

		// 詠唱したい間(左のトリガーを引いている間) true を返す
		bool IsCastHeld() const;

		// 魔法の範囲の形を入れ替えたいとき(ボタンを押した瞬間だけ) true を返す
		bool IsCastShapeTriggered() const;

		// 霧の種類を切り替えたいとき(ボタンを押した瞬間だけ) true を返す
		bool IsFogModeTriggered() const;

		// STEP8: 時刻を進めたい間(右のトリガーを引いている間) true を返す
		bool IsTimeAdvanceHeld() const;

	private:
		// 動かすコントローラの状態を返す。接続されていなくても返すので、使う側が bConnected を確かめる
		const CONTROLLER_STATE& GetController() const;

		// ボタンを押している間 true を返す。コントローラが無ければ false。
		// ダッシュを切り替え式にしたときに使う所が無くなって消えたが、板を回すのに、押している間だけ回したいので、また使う
		bool IsButtonDown(WORD button) const;

		// ボタンを押した瞬間(押した最初の1フレームだけ) true を返す。コントローラが無ければ false
		bool IsButtonPressed(WORD button) const;

		// ダッシュしている間 true。ボタンを押すたびに入れ替わり、スティックを離すと false に戻る
		bool m_isDashing = false;
	};
}
// end namespace basecross
