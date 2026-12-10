/*!
@file ResourceKeys.h
@brief リソース(テクスチャ・メッシュ)のキーをまとめたヘッダ
*/


#pragma once
#include <string>

namespace basecross
{
	// テクスチャのキー(Scene で登録するときと、SetBaseTexture で使うときの名前)
	// 文字列を直接あちこちに書くと、打ち間違えても実行するまで気づけない。
	// 名前付き定数にしておけば、打ち間違えはコンパイルエラーになる
	// 文字列の定数は std::wstring にする。ヘッダに置く変数には inline を付ける(C++17)。
	// inline が無いと、このヘッダを読み込んだ .cpp ごとに別々の変数ができてしまう。
	// inline を付ければ、プログラム全体で1つの変数にまとまる
	namespace TextureKey
	{
		inline const std::wstring Wall = L"WALL_TX";
		inline const std::wstring Floor = L"FLOOR_TX";
		inline const std::wstring Ball = L"BALL_TX";
		// プレイヤーの球に貼る模様
		inline const std::wstring Player = L"PLAYER_TX";
		// STEP3: Aボタンで切り替える、もう1つの模様
		inline const std::wstring PlayerAlternate = L"PLAYER_ALTERNATE_TX";
	}

	// メッシュのキー(ライブラリが最初から登録している立方体と球)
	namespace MeshKey
	{
		inline const std::wstring Cube = L"DEFAULT_CUBE";
		inline const std::wstring Sphere = L"DEFAULT_SPHERE";
	}
}
// end namespace basecross
