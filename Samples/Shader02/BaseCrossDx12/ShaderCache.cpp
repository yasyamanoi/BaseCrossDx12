/*!
@file ShaderCache.cpp
@brief .cso のファイル名でシェーダーを読み込み、覚えておく仕組み 実体
*/

#include "stdafx.h"
#include "ShaderCache.h"

namespace basecross
{
	std::map<std::wstring, ComPtr<ID3DBlob>> ShaderCache::s_blobs;

	// STEP1: ファイルの中身を返す
	const ComPtr<ID3DBlob>& ShaderCache::Get(const std::wstring& fileName)
	{
		const auto found = s_blobs.find(fileName);
		if (found != s_blobs.end())
		{
			return found->second;
		}

		// .cso で終わっているかの確認は、ここだけで行う。.hlsl(ソースのファイル)を渡してしまう間違いに、すぐ気づけるようにする
		const std::wstring extension = L".cso";
		if (fileName.size() < extension.size() || fileName.compare(fileName.size() - extension.size(), extension.size(), extension) != 0)
		{
			throw BaseException(
				L".hlsl ではなく、ビルドでできる .cso のファイル名を渡す(例: ShaderFile::VSLit)",
				fileName,
				L"ShaderCache::Get()"
			);
		}

		// media/Shaders の中の .cso を読む。フォルダは決まっているので、呼ぶ側はファイル名だけを渡す
		const std::wstring filePath = App::GetShadersDir() + fileName;
		ComPtr<ID3DBlob> blob;
		const HRESULT hr = D3DReadFileToBlob(filePath.c_str(), &blob);
		if (FAILED(hr))
		{
			// ファイル名の打ち間違い、ビルドのし忘れ(FxCompile に登録していない)を、ファイル名から気づけるようにする
			throw BaseException(
				L"シェーダーファイルを読み込めません。名前の綴りと、FxCompile への登録を確かめてください。",
				filePath,
				L"ShaderCache::Get()"
			);
		}
		// 読めたときだけ覚える(読めなかったファイルは、覚えない)
		return s_blobs.emplace(fileName, blob).first->second;
	}

	// STEP1: 今までに読み込んだファイルの数
	size_t ShaderCache::GetCount()
	{
		return s_blobs.size();
	}
}
// end namespace basecross
