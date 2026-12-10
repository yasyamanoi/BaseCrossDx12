/*!
@file GlowDraw.h
@brief 光る板(弾や火花の粒)の見た目の設定を、1か所にまとめた関数
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// owner に、光る板の描画コンポーネントを付けて返す。弾(Bullet)と火花の粒(SparkBoard)が使う。
	// 正方形の板のメッシュに光の画像(point.png)を貼り、加算で描く設定が全部入っている。色(SetDiffuse)は、呼んだ側が付ける。
	// GameObject の関数ではなく、GameObject を受け取る普通の関数にした。同じ設定を使うのは、この2つのクラスだけで、
	// 親クラスにすると、無関係な動き(弾の寿命や火花の粒の置き場所)まで一緒に引き継いでしまうため
	std::shared_ptr<PCTStaticDraw> AddGlowDraw(GameObject& owner);
}
// end namespace basecross
