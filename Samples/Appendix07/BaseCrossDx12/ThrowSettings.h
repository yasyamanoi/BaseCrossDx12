/*!
@file ThrowSettings.h
@brief 投げる球の設定(軌道と球の両方が使う値)
*/


#pragma once

namespace basecross
{
	// STEP5: 投げる球の設定。球(ThrownBall)の大きさと、軌道(ThrowArc)の調べ方で、同じ値を使う
	namespace ThrowSetting
	{
		// 投げる球の半径(m)
		inline constexpr float BallRadius = 0.15f;
	}
}
// end namespace basecross
