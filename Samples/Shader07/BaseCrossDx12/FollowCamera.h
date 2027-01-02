/*!
@file FollowCamera.h
@brief プレイヤーを追いかけるカメラ
*/


#pragma once
#include "stdafx.h"
// PlayerInput をメンバ変数の型に使うので、ヘッダで読み込む
#include "PlayerInput.h"

namespace basecross
{
	// PerspecCamera を継承したカメラ。追いかける相手を覚えて、毎フレーム、その周りを回りながら付いていく
	class FollowCamera : public PerspecCamera
	{
	public :
		// 追いかける相手を覚える。最初のフレームから相手を映せるよう、すぐにカメラの位置も決める
		void SetTarget(const std::shared_ptr<GameObject>& target);

		// 毎フレーム呼ばれる更新用関数。親の OnUpdate を上書きして、相手に付いていく
		void OnUpdate(double elapsedTime) override;

	private:
		// 右スティックの入力に合わせて、カメラが相手の周りを回る角度を進める
		void Turn(float deltaSeconds);

		// STEP1: 右スティックの上下の入力に合わせて、見上げる角度を進める
		void Look(float deltaSeconds);

		// 相手の位置から、カメラの位置(Eye)と注視点(At)を決める。相手がいなければ何もしない
		void FollowTarget();

		// 相手の体の中心と、回った角度・見上げる角度から、カメラの位置(Eye)を求める
		Vec3 CalculateEye(const Vec3& targetCenter) const;

		// STEP1: 見上げる角度から、注視点(At)を求める
		Vec3 CalculateAt(const Vec3& targetCenter, const Vec3& eye) const;

		// 追いかける相手。カメラは相手を「持っている」のではなく「見ているだけ」なので、weak_ptr にする
		// (相手が消えても、カメラが相手を生かし続けないようにするため)
		std::weak_ptr<GameObject> m_target;

		// カメラが相手の周りを回った角度(ラジアン)。0 のとき、相手の真後ろ(-Z 側)から +Z を向く
		float m_angleYRadians = 0.0f;

		// STEP1: 最初の向き(見下ろし)から、どれだけ見上げたか(ラジアン)
		float m_lookUpRadians = 0.0f;

		// 右スティックの入力を読むクラス。PlayerInput は状態を持たないので、Player とカメラが別々に持ってよい
		PlayerInput m_input;
	};
}
// end namespace basecross
