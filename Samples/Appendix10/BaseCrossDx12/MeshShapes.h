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
	// 法線を持つ頂点(PNTStaticDraw 用)でできた形。BaseMesh::CreateBaseMesh に、そのまま渡せる
	struct NormalMeshData
	{
		std::vector<VertexPositionNormalTexture> vertices;
		std::vector<uint32_t> indices;
	};

	// 色を持つ頂点(PCTStaticDraw 用)でできた形
	struct ColorMeshData
	{
		std::vector<VertexPositionColorTexture> vertices;
		std::vector<uint32_t> indices;
	};

	// ある瞬間の刃。付け根と剣先の位置(ワールド。m)
	struct BladeSample
	{
		Vec3 basePosition;
		Vec3 tipPosition;
		// 帯の濃さ。1 でそのまま、0 で見えない
		float strength = 1.0f;
	};

	// 形を作る関数の集まり。渡された数値だけから頂点とインデックスを作り、描画もゲームも知らない。
	// どこで使うかを知らないので、同じ関数を、ほかの物の形にも使える
	namespace MeshShapes
	{
		// 横 width × 縦 height(m)の、まっすぐ立った四角形を作る。真ん中が原点で、表は手前(-Z)を向く。画像は、上下左右そのままに貼る
		NormalMeshData CreateQuad(float width, float height);

		// STEP2: CreateQuad と同じ並びの四角形を、色を持つ頂点(PCTStaticDraw 用)で作る。4つの頂点は、どれも color にする
		ColorMeshData CreateColorQuad(float width, float height, const Col4& color);

		// 点の並び points に沿って曲がる、幅 width(m)の帯を作る。帯は、進む向きに対して左右に広がる(面はほぼ上を向く)。
		// UV の縦は、始まりからの道のり(m)を repeatLength(m)で割って決め、画像の上が進む向きになる(値は負の向きに増える)。
		// 点が 2 つ未満のときは、面ができないので、空の形を返す
		ColorMeshData CreateRibbon(const std::vector<Vec3>& points, float width, float repeatLength, const Col4& color);

		// 刃の並び blades(古い順)を結んだ帯を作る。刃ごとに付け根と剣先の2つの頂点を置き、隣の刃との間を2枚の三角形で結ぶ。
		// 刃が2つ未満のときは、面ができないので、空の形を返す。頂点の透明度は、色の透明度に、刃ごとの濃さを掛けた値。
		// 付け根の頂点は baseColor、剣先の頂点は tipColor にする。間の色は、GPU がなめらかにつなぐ。
		// UV の横(U)は古さで、1 - 濃さ(記録したばかりが 0、消える直前が 1 に近い)。縦(V)は、付け根が 0、剣先が 1
		ColorMeshData CreateBladeTrail(const std::vector<BladeSample>& blades, const Col4& baseColor, const Col4& tipColor);

		// mesh の後ろに、別の形 added の頂点とインデックスをつなげる。2つの形を、1回で描ける1つの形にする
		void AppendMesh(ColorMeshData& mesh, const ColorMeshData& added);
	}
}
// end namespace basecross
