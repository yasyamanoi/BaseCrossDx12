/*!
@file ScoreSettings.h
@brief 点数の決め方(1つあたりの点)をまとめたヘッダ
*/


#pragma once

namespace basecross
{
	// 点数の設定。StageSettings.h や SoundSettings.h と同じく、ヘッダに置く定数には inline constexpr を付ける。
	// 点数の決め方をここにまとめておけば、ゲームの難しさを調整するとき、ここだけを直せばよい。
	// 点数は整数(点)にする。小数にすると、合計に細かい端数が出て、画面に出すときに困る
	namespace ScoreSetting
	{
		// コイン1枚の点(点)
		inline constexpr int CoinPoints = 100;
		// 樽を1個壊したときの点(点)。弾を3発当てる手間がかかるので、コインより高くした
		inline constexpr int BarrelPoints = 300;
		// 全部集めてクリアしたときの、残り時間1秒あたりの点(点/秒)。早くクリアするほど高くなる
		inline constexpr int TimeBonusPerSecond = 10;
	}
}
// end namespace basecross
