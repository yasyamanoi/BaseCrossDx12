/*!
@file Billboard.h
@brief 板をカメラのほうへ向ける計算(ビルボード)の関数をまとめたヘッダ
*/


#pragma once
#include "stdafx.h"
// STEP2: std::sqrt, std::atan2, std::asin を使う
#include <cmath>
// STEP2: std::clamp を使う
#include <algorithm>

namespace basecross
{
	// STEP2: 板をカメラのほうへ向ける計算をまとめた名前空間(Interpolation.h と同じ作り)。
	// 弾(Bullet)と体力ゲージ(GaugeBoard)の両方が使う。同じ式を2か所に書くと、直すときに両方を直すことになり、片方の直し忘れが起きる。
	// 向きは Transform::SetRotation にそのまま渡せる角度(ラジアン)で返す(x がピッチ、y がヨー、z がロール)。
	// 板の表は -Z 側を向いているので、「板の -Z 軸をカメラへ向ける」角度を求める。
	// ヘッダに置く関数には inline を付ける(理由は Interpolation.h と同じ)
	namespace Billboard
	{
		// これより短い長さ(m)は、向きを決められない(0 と同じ)ものとして扱う
		inline constexpr float MinLength = 0.0001f;

		// STEP2: 立っている板を、Y 軸まわりだけ回してカメラのほうへ向ける角度(ヨー。ラジアン)を返す。
		// 式は Player::FaceDirection と同じ形で、向きたい方向(板からカメラへ)を atan2(-x, -z) に入れる(第10回)。
		// 板とカメラが真上・真下に並ぶと、水平の向きが決まらない。そのときは currentYawRadians(今の角度)をそのまま返す
		inline float CalculateYawRadians(const Vec3& boardPosition, const Vec3& cameraPosition, float currentYawRadians)
		{
			const Vec3 toCamera = cameraPosition - boardPosition;
			// 水平(XZ 平面)での長さ
			const float horizontalLength = std::sqrt(toCamera.x * toCamera.x + toCamera.z * toCamera.z);
			if (horizontalLength < MinLength)
			{
				return currentYawRadians;
			}
			return std::atan2(-toCamera.x, -toCamera.z);
		}

		// STEP3: 板を、Y 軸まわりだけ回して、カメラの視線の反対へ向ける角度(ヨー。ラジアン)を返す。
		// 視線(カメラの位置から注視点へ)はどの板から見ても同じなので、並んだ板が全部同じ角度になり、そろって画面と平行になる。
		// 板の位置の代わりに注視点を渡すと、CalculateYawRadians が「注視点からカメラへの向き」= 視線の反対で向きを決める。
		// カメラが真下(真上)を見ていて水平の向きが無いときは、currentYawRadians(今の角度)をそのまま返す
		inline float CalculateViewYawRadians(const Vec3& cameraPosition, const Vec3& cameraAt, float currentYawRadians)
		{
			return CalculateYawRadians(cameraAt, cameraPosition, currentYawRadians);
		}

		// STEP2: 板を、上下も含めた全部の向きでカメラのほうへ向ける角度(x がピッチ、y がヨー、z は 0。ラジアン)を返す。
		// ヨーは立っている板と同じ(CalculateYawRadians)。ピッチは、板からカメラへの向き(長さ1)の Y 成分の asin で、
		// カメラが上にあれば板の表が上を向く(下にあれば下)。
		// 板とカメラが同じ位置(長さ 0)で向きが決まらないときは、currentRotationRadians(今の角度)をそのまま返す
		inline Vec3 CalculateRotationRadians(const Vec3& boardPosition, const Vec3& cameraPosition, const Vec3& currentRotationRadians)
		{
			const Vec3 toCamera = cameraPosition - boardPosition;
			const float length = toCamera.length();
			if (length < MinLength)
			{
				return currentRotationRadians;
			}
			// float の誤差で割り算の結果が 1 を少し超えると、asin が NaN(数でない値)を返す。-1 から 1 に収めてから渡す
			const float sinPitch = std::clamp(toCamera.y / length, -1.0f, 1.0f);
			const float pitchRadians = std::asin(sinPitch);
			const float yawRadians = CalculateYawRadians(boardPosition, cameraPosition, currentRotationRadians.y);
			return Vec3(pitchRadians, yawRadians, 0.0f);
		}
	}
}
// end namespace basecross
