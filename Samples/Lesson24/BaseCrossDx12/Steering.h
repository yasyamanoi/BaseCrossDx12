/*!
@file Steering.h
@brief 進む向きと体の向きの計算(ベクトル計算)の関数をまとめたヘッダ
*/


#pragma once
#include "stdafx.h"
// std::atan2 を使う
#include <cmath>
// 角度の補間の関数(WrapAngleRadians と Lerp)
#include "Interpolation.h"

namespace basecross
{
	// 進む向きと体の向きの計算をまとめた名前空間。Interpolation.h と同じ置き方。
	// ここの関数は、どのオブジェクトのメンバ変数も使わず、引数だけで答えが決まる。
	// そういう計算は、メンバ関数ではなく自由関数(クラスに属さない関数)にすると、Player からも Enemy からも、
	// 相手のクラスを知らなくても呼べる。逆に、m_yawRadians のような自分の状態を書き換える処理(FaceDirection)は、
	// 状態を持つクラスのメンバ関数のままにする。
	// ヘッダに置く関数には inline を付ける(Interpolation.h と同じ理由。付けないと、リンクのときに「何度も定義されている」というエラーになる)
	namespace Steering
	{
		// 向きが決まらないほど近いときの距離(m)。長さ 0 のベクトルは、長さ 1 にできない(0 で割ることになる)ので、これより近いときは、向きを求めない。
		// 1フレームに敵が動く距離(1.5 m/秒 ÷ 60 = 0.025m)より大きく、騎士と敵の体が触れる距離(0.75m)より小さい値にした
		inline constexpr float MinDirectionLength = 0.1f;

		// from から to へ向かう、水平の向き(Y を 0 にした、長さ 1 のベクトル)を返す。
		// 水平の距離が MinDirectionLength より近いときは、向きが決まらないので、長さ 0 のベクトルを返す
		inline Vec3 GetHorizontalDirection(const Vec3& from, const Vec3& to)
		{
			// 向かうベクトル = 行き先 - 今いる所。高さは使わないので、Y を 0 にする
			Vec3 direction = to - from;
			direction.y = 0.0f;

			if (direction.length() < MinDirectionLength)
			{
				return Vec3(0.0f, 0.0f, 0.0f);
			}

			// 長さを 1 にする(正規化)
			direction.normalize();
			return direction;
		}

		// 水平の向き(direction)を向くために、モデルを Y 軸まわりに回す角度(ラジアン)を返す。
		// モデルの正面は -Z。Y 軸まわりに θ(ラジアン)回すと、正面は (-sinθ, 0, -cosθ) を向く
		// (BaseCross の Y 回転は、X 軸を Z のマイナス側へ回す)。これを direction に合わせると θ = atan2(-direction.x, -direction.z) になる。
		// direction の長さは 1 でなくてよいが、0 のときは向きが決まらない(atan2(-0.0, -0.0) は -π を返す)ので、呼ぶ前に確かめる
		inline float GetYawRadians(const Vec3& direction)
		{
			return std::atan2(-direction.x, -direction.z);
		}

		// 今の向き(currentYawRadians)を、目標の向き(targetYawRadians)へ、turnRatio(0 から 1)の割合だけ近づけた角度を返す。
		// 結果は -π から π に収める(増え続けないように)
		inline float TurnTowards(float currentYawRadians, float targetYawRadians, float turnRatio)
		{
			// まず、今の向きから目標までの差を、-π から π に直す。直さないと、たとえば +170度 から -170度 へ向くとき、
			// 差が -340度 になり、20度で済むところを、逆回りに 340度も回ってしまう
			const float differenceRadians = Interpolation::WrapAngleRadians(targetYawRadians - currentYawRadians);
			// 直した差を足したものが、遠回りしない目標の向き
			const float nearestTargetRadians = currentYawRadians + differenceRadians;
			// 今の向きから、遠回りしない目標の向きへ、turnRatio の割合だけ進む
			return Interpolation::WrapAngleRadians(Interpolation::Lerp(currentYawRadians, nearestTargetRadians, turnRatio));
		}
	}
}
// end namespace basecross
