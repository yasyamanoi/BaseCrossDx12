/*!
@file Enemy.h
@brief 敵(スケルトン)。プレイヤーを追いかける
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	class Enemy : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 最初の位置(足元。単位はm)を受け取る
		Enemy(const std::shared_ptr<Stage>& stage, const Vec3& position);
		~Enemy() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP4: 最初の位置と向きに戻す。敵に捕まったときに、GameStage が呼ぶ
		void ResetPosition();

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// アニメーションを再生するコンポーネントを用意し、最初は待機の動きにする
		void SetupAnimator();

		// 最初の位置を設定する
		void SetupTransform();

		// STEP2: 衝突判定(体の形)を用意する
		void SetupCollision();

		// STEP2: 追いかける向き(騎士へ向かう水平の向き。長さ1)を返す。
		// 騎士が見つからないとき、近すぎて向きが決まらないときは、長さ0(動かない)を返す
		Vec3 CalculateChaseDirection() const;

		// STEP2: 向きと速さから、経過時間(秒)ぶんだけ位置を動かす
		void Move(const Vec3& direction, float deltaSeconds);

		// STEP3: 進む向きに、なめらかに体を向ける。経過時間(秒)ぶんだけ、今の向きを目標の向きに近づける。
		// 向きの長さが0(止まっている)ときは、今の向きのままにする
		void FaceDirection(const Vec3& direction, float deltaSeconds);

		// STEP2: 今の状況から、再生すべきアニメーションのキーを1つ返す。動いていれば歩き、止まっていれば待機
		std::wstring SelectAnimation(const Vec3& direction) const;

		// STEP2: 今再生しているものと違うときだけ、アニメーションを切り替える
		void ChangeAnimation(const std::wstring& animationKey);

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// STEP3: 今の体の向き(Y軸まわりの角度。ラジアン)。-π から π の範囲に収める。最初は 0(モデルの正面 -Z を向く)。
		// Player と同じく、Transform から読み戻すことはできないので、自分で覚える
		float m_yawRadians = 0.0f;

		// Transform と Animator のコンポーネント。Player と同じく、作ったときに1回だけ覚える
		std::shared_ptr<Transform> m_transform;
		std::shared_ptr<Animator> m_animator;
	};
}
// end namespace basecross
