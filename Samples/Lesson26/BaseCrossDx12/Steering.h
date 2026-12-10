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
	// 相手のクラスを知らなくても呼べる。逆に、m_yawRadians のような自分の状態を書き換える処理(Player::FaceDirection と、Enemy::FaceVelocity)は、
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

		// STEP1: from から to までの、水平の距離(m)を返す。Y は使わない。
		// 騎士が見つける距離に入ったか、出発点に着いたかを調べるのに使う。GetArrivalVelocity も同じ計算をしていたので、この関数を使うようにした
		inline float GetHorizontalDistance(const Vec3& from, const Vec3& to)
		{
			Vec3 offset = to - from;
			offset.y = 0.0f;
			return offset.length();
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

		// ベクトルの長さを maxLength までに切る(短ければそのまま返す)。力と速度に上限をつけるときに使う
		inline Vec3 ClampLength(const Vec3& vector, float maxLength)
		{
			const float length = vector.length();
			if (length <= maxLength)
			{
				return vector;
			}
			// ここへ来るのは length が maxLength より大きいとき(0 ではない)なので、割り算してよい。向きはそのままで、長さだけ maxLength にする
			return vector * (maxLength / length);
		}

		// from から to へ「最高速度で向かいたい」ときの、望む速度(m/秒)を返す。水平だけで、Y は 0。
		// 向きが決まらないほど近いときは、長さ 0(止まりたい)
		inline Vec3 GetSeekVelocity(const Vec3& from, const Vec3& to, float maxSpeed)
		{
			return GetHorizontalDirection(from, to) * maxSpeed;
		}

		// 今の速度を、望む速度へ近づけるための力を返す。力は質量 1 として、単位は m/秒^2 (加速度と同じ)。
		// 差(望む速度 - 今の速度)を、reactionSeconds 秒で埋めたいときの力。reactionSeconds が短いほど、強い力になる
		inline Vec3 GetSteeringForce(const Vec3& desiredVelocity, const Vec3& currentVelocity, float reactionSeconds)
		{
			return (desiredVelocity - currentVelocity) / reactionSeconds;
		}

		// from から to へ向かい、to に近づくほど遅くなる望む速度(m/秒)を返す。水平だけで、Y は 0。
		// 距離が slowRadius 以上なら最高速度。それより近いと、最高速度 × 距離 / slowRadius (距離に比例して遅くなり、to の位置で 0)
		inline Vec3 GetArrivalVelocity(const Vec3& from, const Vec3& to, float maxSpeed, float slowRadius)
		{
			const Vec3 direction = GetHorizontalDirection(from, to);
			// 長さ 0 は、向きが決まらないほど近い(止まりたい)
			if (direction.length() == 0.0f)
			{
				return direction;
			}

			const float distance = GetHorizontalDistance(from, to);
			// 遠いうちは最高速度のまま。近づいたら、距離に比例して遅くする
			const float speed = distance >= slowRadius ? maxSpeed : maxSpeed * distance / slowRadius;
			return direction * speed;
		}

		// other にいる仲間から離れるための力を、1組ぶんだけ返す(単位は m/秒^2)。水平だけで、Y は 0。
		// radius より遠い仲間には、力は 0。radius より近いと、離れる向きに、近いほど強い力(重なる距離で strength、radius で 0)
		inline Vec3 GetSeparationForce(const Vec3& selfPosition, const Vec3& otherPosition, float radius, float strength)
		{
			// 仲間から自分へ向かうベクトル = 離れる向き
			Vec3 away = selfPosition - otherPosition;
			away.y = 0.0f;
			const float distance = away.length();

			// 遠い仲間は気にしない。ぴったり同じ位置(距離 0)は、向きが決まらないので、ここで止める。
			// 実測: normalize() は長さ 0 でも 0 を返した。しかし「away * (力 / distance)」と割り算で書くと、0 ÷ 0 で NaN になり、敵 6 体の速度が全部 NaN になって動かなくなった
			if (distance >= radius || distance < MinDirectionLength)
			{
				return Vec3(0.0f, 0.0f, 0.0f);
			}

			away.normalize();
			return away * (strength * (radius - distance) / radius);
		}
	}
}
// end namespace basecross
