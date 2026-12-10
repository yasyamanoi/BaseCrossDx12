/*!
@file EnemyState.h
@brief 敵の状態の基底クラス(抽象クラス)。状態ごとの動きは、これを継承したクラス(EnemyStates.h)に書く
*/


#pragma once
#include "stdafx.h"
// std::unique_ptr を使う
#include <memory>

namespace basecross
{
	// 敵の前方宣言(「Enemy という名前のクラスがある」と知らせるだけ)。
	// このファイルでは、敵を「参照」で受け取る関数を宣言するだけなので、Enemy.h を読み込まなくても足りる。
	// Enemy.h のほうがこのファイルを読み込むので、ここで Enemy.h を読み込むと、お互いに読み込み合ってしまう(循環 include)
	class Enemy;

	// 敵の状態の基底クラス。「今、何をしているか」を、1つの状態につき 1 つのクラスで表す。
	// 純粋仮想関数(= 0 の付いた仮想関数)を持つので、抽象クラスになる。抽象クラスは、そのものを作れない(std::make_unique<EnemyState>() はエラー)。
	// 状態ごとの動きは、これを継承して、純粋仮想関数をすべて override したクラスに書く
	class EnemyState
	{
	public :
		// 仮想デストラクタ。基底クラスのポインタ(std::unique_ptr<EnemyState>)で持った状態を消すとき、
		// 本当の型(WaitState など)のデストラクタまで呼ばれるようにする。
		// 実測: virtual を外すと、消すときに、派生クラスのメンバのデストラクタが呼ばれなかった。警告もエラーも出ない
		virtual ~EnemyState() = default;

		// 状態の名前(画面に出す文字)を返す。第26回の GetEnemyStateName の switch の代わり
		virtual std::wstring GetName() const = 0;

		// この状態のとき、どんな速度で動きたいか(望む速度。水平だけ、m/秒)を返す。第26回の CalculateDesiredVelocity の switch の、各 case の代わり。
		// 敵の様子を読むだけなので、敵は const の参照で受け取る
		virtual Vec3 CalculateDesiredVelocity(const Enemy& enemy) const = 0;

		// 毎フレーム、動きを決める前に呼ばれる。時間を進めて、切り替える条件を調べる。
		// 切り替えるなら、次の状態を作って返す。今のままなら nullptr を返す。
		// 実際に切り替える(今の状態を消す)のは、この関数から戻ったあとの、敵の仕事(Enemy::UpdateState)。
		// 状態の中から切り替えて、そのあとも自分のメンバを使うと、もう消えている自分を使うことになる(実測: 読むと化けた値になり、基底クラスの参照を通して仮想関数を呼ぶと落ちた)。
		// 切り替えは返す値で伝えるので、敵を書き換える必要が無くなった。敵は const の参照で受け取る(第27回の STEP1・STEP2 は、ChangeState を呼ぶために、書き換えられる参照だった)
		virtual std::unique_ptr<EnemyState> Update(const Enemy& enemy, float deltaSeconds) = 0;

		// STEP4: この状態が、騎士を追っている状態かを返す。頭上の「!」を出すかどうかを、敵が決めるときに聞く。
		// 状態の名前(GetName の文字列)で比べない。名前を変えたり、追う状態が増えたりしたときに、比べる側が壊れる。
		// 純粋仮想関数にはしない。ほとんどの状態は false なので、既定の実装(false)を持たせ、追う状態だけが override する(全部の状態に書かなくてよい)
		virtual bool IsChasing() const
		{
			return false;
		}
	};
}
// end namespace basecross
