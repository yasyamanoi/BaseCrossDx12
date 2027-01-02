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

		// STEP1: 見上げたい向きと強さ(-1から1。スティックを上に倒したとき正)を返す。入力が無ければ 0
		float GetCameraLookUp() const;

		// ダッシュしたいとき(ボタンで切り替えた状態。スティックを離すと解ける)true を返す
		bool IsDashing() const;

		// 近くの物を拾いたいとき、持ち替えたいとき、持っている物を置きたいとき(同じボタン。押した瞬間だけ)true を返す。
		// どちらをするかは、持っているかどうかで Player が決める
		bool IsPickUpTriggered() const;

		// 狙いたい強さ(0から1)を返す。左トリガーを押し込むほど大きい。押していないとき、コントローラが無いときは 0
		float GetThrowStrength() const;

		// 振りたいとき(ボタンを押した瞬間だけ)true を返す。狙っている間(左トリガーを押している間)は false
		bool IsAttackTriggered() const;

		// 投げたいとき(狙っている間に、振るのと同じボタンを押した瞬間だけ)true を返す
		bool IsThrowTriggered() const;

		// ジャンプしたいとき(ボタンを押した瞬間だけ)true を返す
		bool IsJumpTriggered() const;

		// 最初の位置に戻りたいとき(ボタンを押した瞬間だけ)true を返す
		bool IsResetTriggered() const;
		// ステージを作り直したい(ファイルを読み直したい)とき(ボタンを押した瞬間だけ)true を返す。
		// プレイヤーの操作ではなく、作っている人の操作。ボタンの割り当てを PlayerInput.cpp の1か所にまとめるため、ここに置く
		bool IsReloadStageTriggered() const;

	private:
		// 動かすコントローラの状態を返す。接続されていなくても返すので、使う側が bConnected を確かめる
		const CONTROLLER_STATE& GetController() const;

		// ボタンを押した瞬間(押した最初の1フレームだけ) true を返す。コントローラが無ければ false。
		// 押している間 true を返す IsButtonDown は、ダッシュを切り替え式にして使う所が無くなったので、消した
		bool IsButtonPressed(WORD button) const;

		// ダッシュしている間 true。ボタンを押すたびに入れ替わり、スティックを離すと false に戻る
		bool m_isDashing = false;
	};
}
// end namespace basecross
