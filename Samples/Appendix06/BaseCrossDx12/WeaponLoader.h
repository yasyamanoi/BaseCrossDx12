/*!
@file WeaponLoader.h
@brief 武器のファイル(weapons.json)を読んで、武器の一覧にする関数
*/


#pragma once
#include "stdafx.h"
// 読み込んだ結果を入れる構造体
#include "WeaponData.h"
#include <string>

namespace basecross
{
	// STEP6: 武器のファイルの場所(media フォルダの中)。モデルを登録する Scene と、武器を作る GameStage の両方が読む
	inline const std::wstring WeaponsFileName = L"Stages\\weapons.json";

	// STEP6: 武器のファイルを読んで、武器種と武器の一覧にして返す。書き間違いは BaseException にする。
	// 引数は、ファイルの場所(絶対パス)
	WeaponCatalog LoadWeaponsFromJson(const std::wstring& path);
}
// end namespace basecross
