/*!
@file MazeSettings.h
@brief 迷路の設定(マスの大きさ・タイルの厚さ・壁の高さ・壊れる壁の溶け方)をまとめたヘッダ
*/


#pragma once
#include "stdafx.h"
// 床の厚さと上面の高さ(FloorSetting)を使う
#include "StageSettings.h"

namespace basecross
{
	// STEP1: 迷路の設定(単位はm)。MazeMap(文字の地図)の1文字が、ここで決めた大きさのマス1つになる。
	// 値をここにまとめておけば、迷路の大きさや壁の高さを変えるとき、ここだけを直せばよい。
	// ヘッダに置く定数には inline constexpr を付ける(C++17)
	namespace MazeSetting
	{
		// マス1つの一辺(m)。タイルも壁も、1マスに1つ置く。1m にしたのは、騎士(幅 約 0.86m)が通れる通路を、マス2つ(2m)の幅で作るため
		inline constexpr float CellSize = 1.0f;

		// タイルの厚さ(m)。今までの床(FloorSetting)と同じ厚さにして、上面の高さも同じ(FloorSetting::TopY)にする。
		// 地面は、1マスに1枚のタイルを並べて作る
		inline constexpr float TileThickness = FloorSetting::Thickness;

		// STEP2: 壁の高さ(m)。騎士が跳んだときの足の高さは 1m ほど(GameStage.cpp の RingBoxHeight のコメントの、約 0.98m)なので、
		// その倍の 2.0m にして、跳んでも壁を跳び越えられないようにする。壁は、1マスに1つ、1段だけ置く
		inline constexpr float WallHeight = 2.0f;

		// STEP6: 壊れる壁(地図の B)の色が波のように変わる速さ(ラジアン/秒)と、隣のマスとの波のずれ(ラジアン/マス)。
		// 隣のマスと少しずつずらすと、色が壁の上を波のように流れて見える
		inline constexpr float BreakWaveSpeed = 3.0f;
		inline constexpr float BreakWavePhasePerCell = 0.8f;

		// STEP7: 壊れる壁の溶け方。DissolveBox(S2)と同じ決まりで、溶けるのに 1.5 秒かかる。
		// しきい値 = -縁の幅 + 進み具合 x (1 + 2 x 縁の幅)。進み具合 0 で縁も光らず、1 で全部消える
		inline constexpr float BreakDissolveSeconds = 1.5f;
		// 縁で光る幅(ノイズの値の幅)。Noise.png は値の順位が均してあるので、0.08 は、表面の約 8% が縁として光る
		inline constexpr float BreakEdgeWidth = 0.08f;
		// 縁の色(赤・緑・青・不透明度)。燃えるような橙
		inline const Col4 BreakEdgeColor(1.0f, 0.45f, 0.1f, 1.0f);
		// しきい値がこの値に届いたら、当たりを止める(戻るときは、下回ったら戻す)。半分が消えた状態で、騎士が通れる穴ができている
		inline constexpr float BreakCollisionOffThreshold = 0.5f;
		// 溶けていない壁の、しきい値。進み具合 0 のしきい値と同じ(縁も光らない)
		inline constexpr float RestThreshold = -BreakEdgeWidth;
	}
}
// end namespace basecross
