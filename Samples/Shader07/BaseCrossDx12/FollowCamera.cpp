/*!
@file FollowCamera.cpp
@brief プレイヤーを追いかけるカメラ 実体
*/

#include "stdafx.h"
#include "FollowCamera.h"
// cos, sin, fmod, atan2, tan を使う
#include <cmath>
// STEP1: std::clamp と std::max を使う
#include <algorithm>

namespace basecross
{
	// 注視点(At)の高さ(m)。相手の足元から、体の中心あたりを見る
	constexpr float AtHeight = 1.2f;
	// 相手からカメラまでの水平の距離(m)
	constexpr float EyeDistance = 8.0f;
	// カメラの高さ(m)。注視点から、どれだけ上に置くか
	constexpr float EyeHeight = 4.0f;
	// スティックを最大まで倒したときの、カメラが回る速さ(度/秒)
	constexpr float TurnSpeedDegrees = 120.0f;
	// STEP1: スティックを最大まで倒したときの、見上げる速さ(度/秒)
	constexpr float LookSpeedDegrees = 60.0f;
	// STEP1: 見上げるときに、カメラを下げる下限(注視点からの高さ。m)。
	// 床に立つ騎士なら、床から 1.2 + 2.7 = 3.9m。ステージの中でいちばん高い門の横木(上の面が 3.5m)の上を通っても、
	// カメラの手前の限界(0.5m)で横木が切れて見えない高さにする
	constexpr float MinEyeHeight = 2.7f;
	// STEP1: 見る向きの上限(水平より上。度)。90 度(真上)にすると、カメラの左右の向きが決まらなくなる
	constexpr float MaxViewPitchDegrees = 75.0f;

	namespace
	{
		// STEP1: カメラの高さが height のときの、見下ろす角度(ラジアン)
		float CalculatePitchDown(float height)
		{
			return std::atan2(height, EyeDistance);
		}
	}

	// 追いかける相手を覚える
	void FollowCamera::SetTarget(const std::shared_ptr<GameObject>& target)
	{
		m_target = target;
		// 最初の OnUpdate を待たずに、ここで一度カメラの位置を決めておく
		FollowTarget();
	}

	// 毎フレーム、相手の位置に合わせてカメラを動かす
	void FollowCamera::OnUpdate(double elapsedTime)
	{
		Turn(static_cast<float>(elapsedTime));
		Look(static_cast<float>(elapsedTime));
		FollowTarget();

		// 上書きすると、親の OnUpdate は呼ばれなくなる。親がしていた処理(行列の計算)も残すため、自分で呼ぶ。
		// SetEye / SetAt も行列を計算し直すので、呼ばなくても今は結果が同じだが、上書きしたら親の処理をどうするか決めておく
		PerspecCamera::OnUpdate(elapsedTime);
	}

	// 右スティックの入力に合わせて、角度を進める
	void FollowCamera::Turn(float deltaSeconds)
	{
		// 回したい向きと強さ(-1から1) × 回る速さ(ラジアン/秒) × 経過時間(秒) = このフレームで回る角度(ラジアン)
		m_angleYRadians += m_input.GetCameraTurn() * XMConvertToRadians(TurnSpeedDegrees) * deltaSeconds;

		// 角度が大きくなりすぎないよう、1周(2π)ごとに折り返す。fmod は負の値(逆回転)でも使える
		m_angleYRadians = std::fmod(m_angleYRadians, XM_2PI);
	}

	// STEP1: 右スティックの上下の入力に合わせて、見上げる角度を進める
	void FollowCamera::Look(float deltaSeconds)
	{
		m_lookUpRadians += m_input.GetCameraLookUp() * XMConvertToRadians(LookSpeedDegrees) * deltaSeconds;

		// 最初の見下ろす角度のぶんと、上限の角度のぶんを合わせた所まで。下には、最初の向きより下げない
		const float maxRadians = CalculatePitchDown(EyeHeight) + XMConvertToRadians(MaxViewPitchDegrees);
		m_lookUpRadians = std::clamp(m_lookUpRadians, 0.0f, maxRadians);
	}

	// 相手の位置から、カメラの位置(Eye)と注視点(At)を決める
	void FollowCamera::FollowTarget()
	{
		// weak_ptr は lock() で shared_ptr にして使う。相手がもう消えていたら空になるので、何もしない
		const std::shared_ptr<GameObject> target = m_target.lock();
		if (!target)
		{
			return;
		}

		// 相手の足元から AtHeight だけ上(体の中心あたり)。見上げていないときは、ここが注視点になる
		const Vec3 targetCenter = target->GetComponent<Transform>()->GetPosition() + Vec3(0.0f, AtHeight, 0.0f);
		const Vec3 eye = CalculateEye(targetCenter);
		SetAt(CalculateAt(targetCenter, eye));
		SetEye(eye);
	}

	// 相手の体の中心と角度から、カメラの位置を求める
	Vec3 FollowCamera::CalculateEye(const Vec3& targetCenter) const
	{
		// 体の中心から水平に EyeDistance だけ離れた、円周上の点を求める(第5回の輪と同じ cos / sin)。
		// 角度 0 のときに真後ろ(-Z 側)になるよう、x に -sin、z に -cos を使っている。
		// 角度が増えると(右スティックを右に倒すと)、カメラは -X 側(最初の画面の左側)へ回り込み、見る向きは右へ回る
		const float offsetX = -EyeDistance * std::sin(m_angleYRadians);
		const float offsetZ = -EyeDistance * std::cos(m_angleYRadians);

		// STEP1: 見上げるときは、まずカメラを下げる。下げた高さから相手を見る角度が、見上げたぶんだけ浅くなる。
		// 見上げていないときは、計算せずに EyeHeight をそのまま使う
		float height = EyeHeight;
		if (m_lookUpRadians > 0.0f)
		{
			const float pitchDown = CalculatePitchDown(EyeHeight) - m_lookUpRadians;
			height = (std::max)(EyeDistance * std::tan(pitchDown), MinEyeHeight);
		}
		return targetCenter + Vec3(offsetX, height, offsetZ);
	}

	// STEP1: 見上げる角度から、注視点を求める
	Vec3 FollowCamera::CalculateAt(const Vec3& targetCenter, const Vec3& eye) const
	{
		// カメラを下げるのに使った残り。残りが無ければ、注視点は相手のまま
		const float lowerRadians = CalculatePitchDown(EyeHeight) - CalculatePitchDown(MinEyeHeight);
		const float raiseRadians = m_lookUpRadians - lowerRadians;
		if (raiseRadians <= 0.0f)
		{
			return targetCenter;
		}

		// カメラは動かさず、見る向きを上へ回す。注視点までの距離は、相手までの距離のままにする。
		// ライブラリの影は、注視点を中心にした 32m 四方の範囲にだけ作られる。注視点を遠くや高くに置くと、
		// 騎士のまわりが範囲から外れて、影が欠ける
		const float distance = (targetCenter - eye).length();
		const float pitch = raiseRadians - CalculatePitchDown(MinEyeHeight);
		const float horizontal = distance * std::cos(pitch);
		return eye + Vec3(horizontal * std::sin(m_angleYRadians), distance * std::sin(pitch), horizontal * std::cos(m_angleYRadians));
	}

}
// end namespace basecross
