/*!
@file StageLoader.h
@brief ステージのファイルを読んで、置く物のデータの並びにする関数
*/


#pragma once
#include "stdafx.h"
// 読み込んだ結果を入れる構造体
#include "StagePlacement.h"
// std::vector・std::string を使う
#include <vector>
#include <string>

namespace basecross
{
	// CSV のファイルを読んで、置く物のデータの並びにして返す。
	// ファイルの形式(CSV)を知っているのはこの関数だけで、受け取る側(GameStage)は、できあがった並びだけを使う。
	// そうしておくと、ファイルの形式を替えても(STEP5 で JSON に替えた)、受け取る側は変わらない。
	// 引数は、ファイルの場所(絶対パス)
	std::vector<StagePlacement> LoadPlacementsFromCsv(const std::wstring& path);

	// STEP5: JSON のファイルを読んで、置く物のデータの並びにして返す。CSV の関数と、引数も戻り値も同じ。
	// 同じ並びを返す関数なので、GameStage は、呼ぶ関数を替えるだけでよい(CSV の関数も、そのまま残してある)
	std::vector<StagePlacement> LoadPlacementsFromJson(const std::wstring& path);

	// 種類の名前("Ball" など)から、種類を求める。知らない名前なら false を返す。
	// ファイルに書く名前は、形式(CSV でも JSON でも)が違っても同じにしたいので、読み込みの関数が共通で使えるように、ここに出しておく
	bool TryParsePlacementKind(const std::string& name, PlacementKind& kind);
}
// end namespace basecross
