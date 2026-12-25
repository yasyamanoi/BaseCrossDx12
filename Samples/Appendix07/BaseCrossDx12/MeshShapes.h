/*!
@file MeshShapes.h
@brief 形(頂点とインデックス)を作る関数
*/


#pragma once
#include "stdafx.h"
// std::vector を使う
#include <vector>

namespace basecross
{
	// STEP2: 法線を持つ頂点(PNTStaticDraw 用)でできた形。BaseMesh::CreateBaseMesh に、そのまま渡せる
	struct NormalMeshData
	{
		std::vector<VertexPositionNormalTexture> vertices;
		std::vector<uint32_t> indices;
	};

	// STEP3: 色を持つ頂点(PCTStaticDraw 用)でできた形
	struct ColorMeshData
	{
		std::vector<VertexPositionColorTexture> vertices;
		std::vector<uint32_t> indices;
	};

	// STEP2: 形を作る関数の集まり。渡された数値だけから頂点とインデックスを作り、描画もゲームも知らない。
	// どこで使うかを知らないので、同じ関数を、ほかの物の形にも使える
	namespace MeshShapes
	{
		// 横 width × 縦 height(m)の、まっすぐ立った四角形を作る。真ん中が原点で、表は手前(-Z)を向く。画像は、上下左右そのままに貼る
		NormalMeshData CreateQuad(float width, float height);

		// STEP3: 点の並び points に沿って曲がる、幅 width(m)の帯を作る。帯は、進む向きに対して左右に広がる(面はほぼ上を向く)。
		// UV の縦は、始まりからの道のり(m)を repeatLength(m)で割って決め、画像の上が進む向きになる(値は負の向きに増える)。
		// 点が 2 つ未満のときは、面ができないので、空の形を返す
		ColorMeshData CreateRibbon(const std::vector<Vec3>& points, float width, float repeatLength, const Col4& color);
	}
}
// end namespace basecross
