/*!
@file FollowCamera.cpp
@brief プレイヤーを追いかけるカメラ 実体
*/

#include "stdafx.h"
#include "FollowCamera.h"
// STEP5: cos, sin, fmod を使う
#include <cmath>

namespace basecross
{
	// STEP3: 注視点(At)の高さ(m)。相手の足元から、体の中心あたりを見る
	constexpr float AtHeight = 1.2f;
	// STEP3: 相手からカメラまでの水平の距離(m)
	constexpr float EyeDistance = 8.0f;
	// STEP3: カメラの高さ(m)。注視点から、どれだけ上に置くか
	constexpr float EyeHeight = 4.0f;
	// STEP5: スティックを最大まで倒したときの、カメラが回る速さ(度/秒)
	constexpr float TurnSpeedDegrees = 120.0f;

	// STEP3: 追いかける相手を覚える
	void FollowCamera::SetTarget(const std::shared_ptr<GameObject>& target)
	{
		m_target = target;
		// 最初の OnUpdate を待たずに、ここで一度カメラの位置を決めておく
		FollowTarget();
	}

	// STEP3: 毎フレーム、相手の位置に合わせてカメラを動かす
	void FollowCamera::OnUpdate(double elapsedTime)
	{
		Turn(static_cast<float>(elapsedTime));
		FollowTarget();

		// 上書きすると、親の OnUpdate は呼ばれなくなる。親がしていた処理(行列の計算)も残すため、自分で呼ぶ。
		// SetEye / SetAt も行列を計算し直すので、呼ばなくても今は結果が同じだが、上書きしたら親の処理をどうするか決めておく
		PerspecCamera::OnUpdate(elapsedTime);
	}

	// STEP5: 右スティックの入力に合わせて、角度を進める
	void FollowCamera::Turn(float deltaSeconds)
	{
		// 回したい向きと強さ(-1から1) × 回る速さ(ラジアン/秒) × 経過時間(秒) = このフレームで回る角度(ラジアン)
		m_angleYRadians += m_input.GetCameraTurn() * XMConvertToRadians(TurnSpeedDegrees) * deltaSeconds;

		// 角度が大きくなりすぎないよう、1周(2π)ごとに折り返す。fmod は負の値(逆回転)でも使える
		m_angleYRadians = std::fmod(m_angleYRadians, XM_2PI);
	}

	// STEP3: 相手の位置から、カメラの位置(Eye)と注視点(At)を決める
	void FollowCamera::FollowTarget()
	{
		// weak_ptr は lock() で shared_ptr にして使う。相手がもう消えていたら空になるので、何もしない
		const std::shared_ptr<GameObject> target = m_target.lock();
		if (!target)
		{
			return;
		}

		// 注視点は、相手の足元から AtHeight だけ上(体の中心あたり)
		const Vec3 at = target->GetComponent<Transform>()->GetPosition() + Vec3(0.0f, AtHeight, 0.0f);
		SetAt(at);
		SetEye(CalculateEye(at));
	}

	// STEP5: 注視点と角度から、カメラの位置を求める
	Vec3 FollowCamera::CalculateEye(const Vec3& at) const
	{
		// 注視点から水平に EyeDistance だけ離れた、円周上の点を求める(第5回の輪と同じ cos / sin)。
		// 角度 0 のときに真後ろ(-Z 側)になるよう、x に -sin、z に -cos を使っている。
		// 角度が増えると(右スティックを右に倒すと)、カメラは -X 側(最初の画面の左側)へ回り込み、見る向きは右へ回る
		const float offsetX = -EyeDistance * std::sin(m_angleYRadians);
		const float offsetZ = -EyeDistance * std::cos(m_angleYRadians);

		// 高さは、角度に関係なく注視点から EyeHeight だけ上
		return at + Vec3(offsetX, EyeHeight, offsetZ);
	}

}
// end namespace basecross
