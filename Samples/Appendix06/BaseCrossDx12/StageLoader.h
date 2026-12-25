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
	// JSON のファイルを読んで、置く物のデータの並びにして返す。
	// ファイルの形式(JSON)を知っているのはこの関数だけで、受け取る側(GameStage)は、できあがった並びだけを使う。
	// 引数は、ファイルの場所(絶対パス)
	std::vector<StagePlacement> LoadPlacementsFromJson(const std::wstring& path);
}
// end namespace basecross
