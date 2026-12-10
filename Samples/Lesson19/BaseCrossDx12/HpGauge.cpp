/*!
@file HpGauge.cpp
@brief 体力ゲージ(背景の板と、残りを表す板の2枚)をまとめて扱う入れ物 実体
*/

#include "stdafx.h"
#include "HpGauge.h"
// 板1枚を作って、割合を伝えるので読み込む
#include "GaugeBoard.h"
// STEP4: 色を混ぜる Interpolation::Lerp を使う
#include "Interpolation.h"

namespace basecross
{
	// ゲージの幅(m)。樽の太さ(約 1m)に合わせた
	constexpr float GaugeWidth = 1.0f;
	// ゲージの高さ(m)
	constexpr float GaugeHeight = 0.15f;
	// 残りの板を、背景の板より、カメラ側へ出す距離(m)。
	// 同じ面に重ねると、手前になるのがどちらか、深度の誤差で決まってしまい、ちらつく。
	// 1cm あれば、カメラが 10m 離れていても、深度の細かさ(計算での見積りで 0.00001m 程度)よりずっと大きい
	constexpr float FillFrontOffset = 0.01f;

	// ゲージを作る
	void HpGauge::Create(const std::shared_ptr<Stage>& stage, const Vec3& gaugeCenter)
	{
		// 背景の板は暗い灰色。カメラ側へは出さない(frontOffset が 0)。残りの板はその手前に重ねる。
		// 色の 4つ目(アルファ)は 1(不透明)
		const Col4 backgroundColor(0.15f, 0.15f, 0.15f, 1.0f);
		m_background = stage->AddGameObject<GaugeBoard>(gaugeCenter, GaugeWidth, GaugeHeight, 0.0f, backgroundColor);
		m_fill = stage->AddGameObject<GaugeBoard>(gaugeCenter, GaugeWidth, GaugeHeight, FillFrontOffset, CalculateFillColor(1.0f));
	}

	// 体力の残りの割合を決める
	void HpGauge::SetRatio(float ratio)
	{
		// 板を消した(Remove した)あとは、lock() が空になる。使う前に必ず確かめる
		const std::shared_ptr<GaugeBoard> fill = m_fill.lock();
		if (!fill)
		{
			return;
		}
		fill->SetRatio(ratio);
		// STEP4: 割合に合わせて色も変える
		fill->SetColor(CalculateFillColor(ratio));
	}

	// ゲージを消してほしいと、ステージに頼む
	void HpGauge::Remove(const std::shared_ptr<Stage>& stage)
	{
		// 2枚とも頼む。持ち主はステージなので、ここで頼まないと、樽が消えたあとも板だけが空中に残る
		const std::shared_ptr<GaugeBoard> background = m_background.lock();
		if (background)
		{
			stage->RemoveGameObject(background);
		}
		const std::shared_ptr<GaugeBoard> fill = m_fill.lock();
		if (fill)
		{
			stage->RemoveGameObject(fill);
		}
	}

	// 残りの割合に合わせた色を返す
	Col4 HpGauge::CalculateFillColor(float ratio) const
	{
		// 色は、赤・緑・青の割合(0 から 1)。緑が体力満タン、赤が体力 0。4つ目(アルファ)は 1
		const Vec3 fullRgb(0.1f, 1.0f, 0.1f);
		const Vec3 emptyRgb(1.0f, 0.1f, 0.1f);
		// STEP4: 赤から緑まで、割合に合わせて混ぜる(第17回の Interpolation::Lerp。Vec3 版を使うと、3つの色を一度に混ぜられる)
		const Vec3 rgb = Interpolation::Lerp(emptyRgb, fullRgb, ratio);
		return Col4(rgb.x, rgb.y, rgb.z, 1.0f);
	}

}
// end namespace basecross
