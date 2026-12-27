/*!
@file Interpolation.h
@brief 補間(間の値を求める計算)の関数をまとめたヘッダ
*/


#pragma once
#include "stdafx.h"
// std::atan2, std::sin, std::cos を使う
#include <cmath>

namespace basecross
{
	// 補間の関数をまとめた名前空間。
	// ライブラリに Lerp という名前の構造体があるので、名前が重ならないよう、namespace に入れて Interpolation::Lerp と呼ぶ。
	// ヘッダに置く関数には、inline か constexpr を付ける(StageSettings.h の定数の inline constexpr と同じ理由)。
	// 付けないと、このヘッダを読み込んだ .cpp ごとに同じ関数が作られ、リンクのときに「何度も定義されている」というエラーになる。
	// constexpr を付けた関数は、自動で inline にもなる
	namespace Interpolation
	{
		// 線形補間。start から end まで、一定の速さで進む。
		// t は「どこまで進んだか」の割合(0 から 1。単位は無い)。t が 0 なら start、1 なら end、0.5 ならちょうど真ん中を返す
		constexpr float Lerp(float start, float end, float t)
		{
			return start + (end - start) * t;
		}

		// Vec3 版。Vec3 は、コンパイル時に計算できる型ではないので、constexpr は付けられない。inline だけを付ける
		inline Vec3 Lerp(const Vec3& start, const Vec3& end, float t)
		{
			return start + (end - start) * t;
		}

		// 動き出しがゆっくりで、あとになるほど速くなる(加速)。式は t の2乗。
		// t が 0 に近いうちは、2乗するとさらに小さくなるので、ほとんど進まない。0 から 1 を受け取り、0 から 1 を返す
		constexpr float EaseIn(float t)
		{
			return t * t;
		}

		// 動き出しが速く、終わりにかけてゆっくりになる(減速)。式は 1 - (1 - t) の2乗。
		// EaseIn を上下さかさまにした形。0 から 1 を受け取り、0 から 1 を返す
		constexpr float EaseOut(float t)
		{
			const float remaining = 1.0f - t;
			return 1.0f - remaining * remaining;
		}

		// 動き出しも終わりもゆっくりで、真ん中が一番速い(加速してから減速)。式は 3t^2 - 2t^3(smoothstep と呼ばれる形)。
		// 0 から 1 を受け取り、0 から 1 を返す。t が 0 と 1 のところで、進む速さがちょうど 0 になる
		constexpr float EaseInOut(float t)
		{
			return 3.0f * t * t - 2.0f * t * t * t;
		}

		// 角度(ラジアン)を、-π から π の範囲に直す。
		// 2π(1周)ぶん違う角度は、同じ向きを指している。-π から π にそろえると、どの向きへも、いちばん短く(半周以内で)回れる。
		// sin と cos は、何周していても同じ値になる。そこから atan2 で角度に戻すと、-π から π の角度が出てくる。
		// std::atan2 は constexpr ではないので、inline だけを付ける
		inline float WrapAngleRadians(float angleRadians)
		{
			return std::atan2(std::sin(angleRadians), std::cos(angleRadians));
		}

		// STEP5: Catmull-Rom。4つの点から、p1 と p2 の間を通る、なめらかな曲線の途中の点を求める。
		// t が 0 なら p1、1 なら p2 になる。曲線は p1 と p2 を必ず通り、前の点 p0 と次の点 p3 は、曲がり方を決めるのに使う。
		// 式は、t の3乗までの多項式(t を何回か掛けた項の足し算)
		inline Vec3 CatmullRom(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3, float t)
		{
			const float t2 = t * t;
			const float t3 = t2 * t;
			return (p1 * 2.0f
				+ (p2 - p0) * t
				+ (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * t2
				+ (p1 * 3.0f - p0 - p2 * 3.0f + p3) * t3) * 0.5f;
		}
	}
}
// end namespace basecross
