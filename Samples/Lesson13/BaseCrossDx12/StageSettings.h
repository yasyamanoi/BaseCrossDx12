/*!
@file StageSettings.h
@brief ステージの設定(床の大きさなど)をまとめたヘッダ
*/


#pragma once

namespace basecross
{
	// 床の設定(単位はm)。GameStage が床を作るときに読む。
	// STEP3: Player は、床の大きさを知らなくてよくなった(床に立っているかは、衝突判定が調べてくれる)。
	// 床の大きさをここにまとめておけば、ステージの広さを変えるときにここだけを直せばよい。
	// ヘッダに置く定数には inline constexpr を付ける(C++17)。
	// inline が無いと、このヘッダを読み込んだ .cpp ごとに別々の定数ができる。
	// inline を付ければ、プログラム全体で1つの定数にまとまる
	namespace FloorSetting
	{
		// 床の横幅(X方向。中心は X=0)
		inline constexpr float Width = 20.0f;
		// 床の奥行き(Z方向。中心は Z=0)
		inline constexpr float Depth = 14.0f;
		// 床の厚さ
		inline constexpr float Thickness = 0.2f;
		// 床の上面の高さ。床の上に立つ足元の高さでもある
		inline constexpr float TopY = 0.0f;
	}
}
// end namespace basecross
