/*!
@file StageSettings.h
@brief ステージの設定(床の大きさなど)をまとめたヘッダ
*/


#pragma once

namespace basecross
{
	// 床の設定(単位はm)。GameStage が床を作るときに読む。
	// Player は、床の大きさを知らなくてよくなった(床に立っているかは、衝突判定が調べてくれる)。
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

	// 階段の設定(単位はm)。GameStage が階段を作るときと、Player が登れる段差の高さを決めるときの両方が読む。
	// 同じ値を2か所に書くと、片方だけ直したときに、階段が登れなくなる(実測: 登れる高さが 0.45m だと、2段目で止まった)。
	// そこで、ここに1つにまとめた
	namespace StairsSetting
	{
		// 1段ぶんの高さ(m)
		inline constexpr float StepHeight = 0.5f;
	}

	// STEP3: 物理の設定。GameStage が世界の重力を決めるときと、軌道を計算するときの両方が読む。
	// 同じ値を使わないと、投げた物が軌道の通りに飛ばない
	namespace PhysicsSetting
	{
		// 物理で動く物(Dynamic のボディ)にかかる重力加速度(m/秒^2)。下向きなので負。
		// 騎士の重力(Player の GravityAcceleration = -20)とは別の値にする。騎士のコンポーネント(物理のキャラクター)は世界の重力を受けないので、
		// 騎士は自分の -20 で跳ぶ。こちらは、箱や樽、投げた球の落ち方と飛び方を決める
		inline constexpr float GravityY = -9.8f;
	}
}
// end namespace basecross
