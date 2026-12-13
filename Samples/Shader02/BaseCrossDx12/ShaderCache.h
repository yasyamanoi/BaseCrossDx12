/*!
@file ShaderCache.h
@brief .cso のファイル名でシェーダーを読み込み、覚えておく仕組み
*/


#pragma once
#include "stdafx.h"
#include <map>

namespace basecross
{
	// STEP1: .cso のファイル名を渡すと、そのファイルの中身(バイト列)を返す。
	// .cso は、ビルドで .hlsl から作られるファイル。置き場所は media/Shaders に決まっていて、ここで App::GetShadersDir() を前に付けて読む。
	// 同じファイル名は、2回目からファイルを読まず、覚えている中身を返す(読み込みはファイルごとに1回)。
	//
	// ライブラリの DECLARE_DX12SHADER は、シェーダーごとにクラスを作る形なので、ファイル名の文字列では選べない。
	// そこで、D3DReadFileToBlob(.cso を読む関数)を直接呼ぶ。読んだ中身は、パイプラインステートを作るときに使う。
	// 頂点シェーダーとピクセルシェーダーは、別々のファイルとして1つずつ読む(組み合わせは、使う側が決める)
	class ShaderCache
	{
	public:
		// STEP1: ファイルの中身を返す。まだ読んでいなければ、ここで読む。
		// ファイル名が .cso で終わらないときと、ファイルが無いときは、ファイル名を入れた BaseException を投げる
		static const ComPtr<ID3DBlob>& Get(const std::wstring& fileName);

		// STEP1: 今までに読み込んだファイルの数(確認用)
		static size_t GetCount();

	private:
		// STEP1: ファイル名 → 中身。std::map は、あとから足しても、すでに入っている中身の場所が変わらないので、
		// Get が返した参照は、プログラムの終わりまで有効
		static std::map<std::wstring, ComPtr<ID3DBlob>> s_blobs;
	};
}
// end namespace basecross
