/*!
@file SoundSettings.h
@brief 音の設定(音量など)をまとめたヘッダ
*/


#pragma once
#include <cstddef>

namespace basecross
{
	// 音の設定。StageSettings.h と同じく、ヘッダに置く定数には inline constexpr を付ける(C++17)。
	// 音量は割合(単位は無い)。1 が wav ファイルそのままの大きさ、0 は無音で、1 より大きくすると元より大きく鳴る。
	// 効果音の素材は大きさをそろえてあるので、基本は 1.0 にして、聞き比べて目立たせたい音・控えたい音だけ変える。BGM は素材が効果音より小さめに作ってあるので、1 より大きくして、ゲーム中とメニューで同じ値にする。
	// 音量を全部ここに並べておけば、聞き比べながら、ここだけを直せば済む。耳で聞いて直してよい
	namespace SoundSetting
	{
		// 音を1回だけ鳴らすときの、くり返す回数。Start の第2引数に渡す(0 回くり返す、つまり1回だけ鳴る)
		inline constexpr std::size_t PlayOnce = 0;

		// 撃つ音の音量。連射で何度も鳴るので小さくする
		inline constexpr float ShotVolume = 0.5f;
		// 跳ぶ音の音量
		inline constexpr float JumpVolume = 1.0f;
		// 弾が当たった音の音量
		inline constexpr float HitVolume = 1.0f;
		// 樽が壊れる音の音量。目立たせたいので大きくする
		inline constexpr float BreakVolume = 2.0f;
		// コインを拾う音の音量。目立たせたいので大きくする
		inline constexpr float CoinVolume = 1.5f;
		// 扉が開く音・閉まる音の音量
		inline constexpr float DoorVolume = 1.0f;
		// ステージの BGM の音量。素材が小さめなので、1 より大きくする
		inline constexpr float BgmVolume = 1.8f;
		// STEP4: タイトルと結果の BGM の音量。ゲーム中の BGM と同じにする
		inline constexpr float MenuBgmVolume = 1.8f;
	}
}
// end namespace basecross
