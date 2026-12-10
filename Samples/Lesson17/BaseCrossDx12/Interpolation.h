/*!
@file Interpolation.h
@brief 補間(間の値を求める計算)の関数をまとめたヘッダ
*/


#pragma once
#include "stdafx.h"
// STEP4: std::atan2, std::sin, std::cos を使う
#include <cmath>

namespace basecross
{
	// STEP1: 補間の関数をまとめた名前空間。
	// ライブラリに Lerp という名前の構造体があるので、名前が重ならないよう、namespace に入れて Interpolation::Lerp と呼ぶ。
	// ヘッダに置く関数には、inline か constexpr を付ける(StageSettings.h の定数の inline constexpr と同じ理由)。
	// 付けないと、このヘッダを読み込んだ .cpp ごとに同じ関数が作られ、リンクのときに「何度も定義されている」というエラーになる。
	// constexpr を付けた関数は、自動で inline にもなる
	namespace Interpolation
	{
		// STEP1: 線形補間。start から end まで、一定の速さで進む。
		// t は「どこまで進んだか」の割合(0 から 1。単位は無い)。t が 0 なら start、1 なら end、0.5 ならちょうど真ん中を返す
		constexpr float Lerp(float start, float end, float t)
		{
			return start + (end - start) * t;
		}

		// STEP1: Vec3 版。Vec3 は、コンパイル時に計算できる型ではないので、constexpr は付けられない。inline だけを付ける
		inline Vec3 Lerp(const Vec3& start, const Vec3& end, float t)
		{
			return start + (end - start) * t;
		}

		// STEP2: 動き出しがゆっくりで、あとになるほど速くなる(加速)。式は t の2乗。
		// t が 0 に近いうちは、2乗するとさらに小さくなるので、ほとんど進まない。0 から 1 を受け取り、0 から 1 を返す
		constexpr float EaseIn(float t)
		{
			return t * t;
		}

		// STEP2: 動き出しが速く、終わりにかけてゆっくりになる(減速)。式は 1 - (1 - t) の2乗。
		// EaseIn を上下さかさまにした形。0 から 1 を受け取り、0 から 1 を返す
		constexpr float EaseOut(float t)
		{
			const float remaining = 1.0f - t;
			return 1.0f - remaining * remaining;
		}

		// STEP2: 動き出しも終わりもゆっくりで、真ん中が一番速い(加速してから減速)。式は 3t^2 - 2t^3(smoothstep と呼ばれる形)。
		// 0 から 1 を受け取り、0 から 1 を返す。t が 0 と 1 のところで、進む速さがちょうど 0 になる
		constexpr float EaseInOut(float t)
		{
			return 3.0f * t * t - 2.0f * t * t * t;
		}

		// STEP4: 角度(ラジアン)を、-π から π の範囲に直す。
		// 2π(1周)ぶん違う角度は、同じ向きを指している。-π から π にそろえると、どの向きへも、いちばん短く(半周以内で)回れる。
		// sin と cos は、何周していても同じ値になる。そこから atan2 で角度に戻すと、-π から π の角度が出てくる。
		// std::atan2 は constexpr ではないので、inline だけを付ける
		inline float WrapAngleRadians(float angleRadians)
		{
			return std::atan2(std::sin(angleRadians), std::cos(angleRadians));
		}
	}
}
// end namespace basecross
