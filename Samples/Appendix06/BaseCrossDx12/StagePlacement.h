/*!
@file StagePlacement.h
@brief ステージに置く物1つぶんのデータ(種類・位置・速さ)
*/


#pragma once
#include "stdafx.h"
// STEP2: std::wstring を使う
#include <string>

namespace basecross
{
	// ステージに置く物の種類。
	// 文字列("Ball" など)で持つと、打ち間違えても実行するまで気づけない。enum class にしておけば、打ち間違えはコンパイルエラーになる。
	// 普通の enum ではなく enum class にしたのは、名前が PlacementKind:: の中に閉じるから。
	// 普通の enum だと、列挙子の Ball が、同じ名前のクラス Ball とぶつかる
	enum class PlacementKind
	{
		Player,		// 騎士
		Weapon,		// STEP2: 武器(どの武器かは、weaponName で決まる)
		Barrel,		// 樽
		Ball,		// 球(動き出す速さを持つ)
	};

	// ステージに置く物1つぶんのデータ。
	// 「何を・どこに置くか」だけを持つ。物を作る処理(AddGameObject)は GameStage が受け持つので、読み込みの処理はこの構造体を作って返せばよい。
	// 構造体にしたのは、データだけの入れ物で、振る舞いが無いから(振る舞いを持たせるなら class)。
	// ヘッダだけで済むので、.cpp は無い
	struct StagePlacement
	{
		PlacementKind kind;							// 種類
		Vec3 position;								// 置く位置(m)
		Vec3 velocity = Vec3(0.0f, 0.0f, 0.0f);		// 動き出す速さ(m/秒)。球だけが使う。ほかの種類は 0 のまま
		std::wstring weaponName;					// STEP2: 武器の名前(WeaponData の name)。武器だけが使う
	};
}
// end namespace basecross
