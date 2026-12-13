/*!
@file HpGauge.h
@brief 体力ゲージ(背景の板と、残りを表す板の2枚)をまとめて扱う入れ物
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// 板1枚の型。詳しい中身は HpGauge.cpp で読み込む
	class GaugeBoard;

	// STEP3: 背景の板と、残りを表す板の2枚をまとめて扱う入れ物。
	// GameObject ではない普通のクラスで、樽が持つ(BulletPool や NumberDisplay と同じ立場)。
	// 板1枚が GameObject なのは、Transform と描画のコンポーネントを持つ物は GameObject だけだから。
	// ゲージが「何の」体力かは知らない(樽でも、敵でもよい)。割合を受け取って出すだけ
	class HpGauge
	{
	public :
		// ゲージを作る。gaugeCenter はゲージ全体の中心の位置(m)。
		// メンバ変数は最初は空の weak_ptr だけで、コンストラクタで決めることは無いので、コンストラクタは書かない(BulletPool と同じ)
		void Create(const std::shared_ptr<Stage>& stage, const Vec3& gaugeCenter);

		// 体力の残りの割合(0 から 1)を決める。残りの板の幅と色が変わる
		void SetRatio(float ratio);

		// ゲージを消してほしいと、ステージに頼む(消えるのは次のフレームの最初)
		void Remove(const std::shared_ptr<Stage>& stage);

	private:
		// 残りの割合に合わせた色を返す。割合が 1 なら緑、0 なら赤で、あいだは混ぜる
		Col4 CalculateFillColor(float ratio) const;

		// 板の持ち主はステージの一覧で、ここは割合を伝えるために見ているだけなので weak_ptr にする
		// (NumberDisplay の m_digits と同じ。プールの弾のように、使い回す持ち主の1人ではない)
		// 背景の板
		std::weak_ptr<GaugeBoard> m_background;
		// 残りを表す板
		std::weak_ptr<GaugeBoard> m_fill;
	};
}
// end namespace basecross
