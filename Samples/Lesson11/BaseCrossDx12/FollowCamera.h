/*!
@file FollowCamera.h
@brief プレイヤーを追いかけるカメラ
*/


#pragma once
#include "stdafx.h"
// STEP5: PlayerInput をメンバ変数の型に使うので、ヘッダで読み込む
#include "PlayerInput.h"

namespace basecross
{
	// STEP2: PerspecCamera を継承したカメラ。追いかける相手を覚えて、毎フレーム、その周りを回りながら付いていく
	class FollowCamera : public PerspecCamera
	{
	public :
		// STEP3: 追いかける相手を覚える。最初のフレームから相手を映せるよう、すぐにカメラの位置も決める
		void SetTarget(const std::shared_ptr<GameObject>& target);

		// STEP3: 毎フレーム呼ばれる更新用関数。親の OnUpdate を上書きして、相手に付いていく
		void OnUpdate(double elapsedTime) override;

	private:
		// STEP5: 右スティックの入力に合わせて、カメラが相手の周りを回る角度を進める
		void Turn(float deltaSeconds);

		// STEP3: 相手の位置から、カメラの位置(Eye)と注視点(At)を決める。相手がいなければ何もしない
		void FollowTarget();

		// STEP5: 注視点と、回った角度から、カメラの位置(Eye)を求める
		Vec3 CalculateEye(const Vec3& at) const;

		// STEP3: 追いかける相手。カメラは相手を「持っている」のではなく「見ているだけ」なので、weak_ptr にする
		// (相手が消えても、カメラが相手を生かし続けないようにするため)
		std::weak_ptr<GameObject> m_target;

		// STEP5: カメラが相手の周りを回った角度(ラジアン)。0 のとき、相手の真後ろ(-Z 側)から +Z を向く
		float m_angleYRadians = 0.0f;

		// STEP5: 右スティックの入力を読むクラス。PlayerInput は状態を持たないので、Player とカメラが別々に持ってよい
		PlayerInput m_input;
	};
}
// end namespace basecross
