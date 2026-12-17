/*!
@file GlowDraw.cpp
@brief 光る板(弾や火花の粒)の見た目の設定 実体
*/

#include "stdafx.h"
#include "GlowDraw.h"
// テクスチャとメッシュのキー
#include "ResourceKeys.h"

namespace basecross
{
	// 光る板の描画コンポーネントを付けて返す
	std::shared_ptr<PCTStaticDraw> AddGlowDraw(GameObject& owner)
	{
		// 球ではなく、光の板にする。頂点の色を持つ正方形の板のメッシュに、光の画像を貼る。
		// 影(Shadowmap)は付けない。影の形は板のメッシュ(正方形)で決まり、画像の模様は関係しない。光の影が四角く落ちても、光らしくない
		std::shared_ptr<PCTStaticDraw> draw = owner.AddComponent<PCTStaticDraw>();
		draw->SetBaseMesh(MeshKey::ColorSquare);
		draw->SetBaseTexture(TextureKey::Point);
		// 加算で描く。描く色を、もとの画面の色に足す。point.png の黒い部分は、足しても何も変わらないので、四角く残らない。
		// 普通の半透明では、「描く色をそのまま足したうえで、もとの色を(1 - アルファ)倍する」。point.png のアルファは 1 なので、
		// もとの色が 0 倍になり、黒い部分も黒く塗られて、四角い黒が残る
		draw->SetBlendAdditive(true);
		// 色は、呼んだ側が SetDiffuse で付ける。このコンポーネントは光を受けないので、板の向きや光の向きに関係なく、付けた色がそのまま出る。
		// 加算では、描く色に4つ目(アルファ)を掛けて足すので、呼んだ側はアルファを 1 にする
		// 加算の物にも SetAlphaActive(true) を付ける。付けないと不透明の物と同じ組(作った順)で描かれ、
		// 加算は深度を書かないので、あとから描かれる奥の物に上書きされて、光が隠れて見えなくなることがある(描かれる順は、実際に確かめた)。
		// 付ければ、不透明の物を全部描いたあとに、カメラから遠い順に描かれる
		owner.SetAlphaActive(true);
		return draw;
	}

}
// end namespace basecross
