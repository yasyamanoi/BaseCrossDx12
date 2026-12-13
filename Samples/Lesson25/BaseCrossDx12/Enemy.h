/*!
@file Enemy.h
@brief 敵(スケルトン)。プレイヤーを追いかける
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// STEP5: 敵の動きの設定をまとめた構造体。STEP4 まで Enemy.cpp に別々の定数として書いていた値を、1つにまとめた。
	// メンバの既定値が「ふつうの敵」の設定。敵ごとに変えたいときは、構造体の変数を作って、変えたい値だけ書き換えて渡す
	struct EnemyMovementSettings
	{
		// 最高速度(m/秒)。騎士の歩き(2.0 m/秒)より遅いので、歩き続ければ引き離せる。立ち止まると追いつかれる
		float maxSpeed = 1.5f;
		// 力の上限(m/秒^2。質量 1 として)。大きいほど急に曲がれる。
		// 実測(STEP1 の形。騎士が横へ瞬間移動して、約 75 度曲がる場面): 上限なしだと 1フレームの向きの変化が最大 10.8 度、この値だと 4.1 度
		float maxForce = 5.0f;
		// 望む速度との差を、何秒で埋めたいか(秒)。短いほど、力が強くなる(上限 maxForce で切られる)
		float reactionSeconds = 0.1f;
		// 騎士に近づくと遅くなり始める距離(m)。最高速度で 2 秒かかる距離。
		// 実測: 0.05m まで小さくすると、止まる手前まで最高速度で来て、0.125m 行き過ぎてから 0.054m で止まった。この値だと行き過ぎなかった
		float slowRadius = 3.0f;
		// 弾が当たってから逃げ続ける時間(秒)。実測: 騎士からの距離が 2.0m から 5.8m まで広がってから、追い直した
		float fleeSeconds = 3.0f;
		// 仲間を避け始める距離(m)
		float separationRadius = 1.5f;
		// 仲間と重なる距離のときの、避ける力(m/秒^2)。実測(6体が騎士を追うとき、仲間との最短距離): 6 で 1.06m、12 で 1.20m、24 で 1.47m(避け始める距離 1.5m に近い)。
		// 60 にすると、騎士のそばへ寄れない敵が出た
		float separationStrength = 24.0f;
	};

	class Enemy : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 最初の位置(足元。単位はm)を受け取る。STEP5: 動きの設定も受け取る
		Enemy(const std::shared_ptr<Stage>& stage, const Vec3& position, const EnemyMovementSettings& settings);
		~Enemy() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// 最初の位置と向きに戻す。敵に捕まったときに、GameStage が呼ぶ。STEP1: 速度も 0 に戻す。STEP3: 逃げている残り秒も 0 に戻す
		void ResetPosition();

		// STEP3: 弾が当たったときに呼ばれる。しばらくのあいだ、騎士から逃げる(その後はまた追いかける)
		void Scare();

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// アニメーションを再生するコンポーネントを用意し、最初は待機の動きにする
		void SetupAnimator();

		// 最初の位置を設定する
		void SetupTransform();

		// 衝突判定(体の形)を用意する
		void SetupCollision();

		// STEP1: 今、どんな速度で動きたいか(望む速度。水平だけ、m/秒)を返す。
		// 騎士が見つからないとき、近すぎて向きが決まらないときは、長さ 0(止まりたい)を返す
		Vec3 CalculateDesiredVelocity() const;

		// STEP4: 仲間から離れる力(m/秒^2)を返す。グループの仲間のうち、避ける距離より近い者ぶんを合計する
		Vec3 CalculateSeparationForce() const;

		// STEP1: 速度に加える力(m/秒^2)を返す。望む速度に近づける力と、仲間から離れる力を足して、上限で切る
		Vec3 CalculateForce() const;

		// STEP1: 力を速度に加える(速度 += 力 × 秒)。そのあと、速さを上限で切る
		void UpdateVelocity(const Vec3& force, float deltaSeconds);

		// STEP1: 速度で位置を動かす(位置 += 速度 × 秒)
		void Move(float deltaSeconds);

		// STEP1: 速度の向きに、なめらかに体を向ける。経過時間(秒)ぶんだけ、今の向きを目標の向きに近づける。
		// ほとんど止まっているとき(向きが決まらないほど遅いとき)は、今の向きのままにする
		void FaceVelocity(float deltaSeconds);

		// STEP1: 今の状況から、再生すべきアニメーションのキーを1つ返す。速さが WalkSpeedThreshold より大きければ歩き、そうでなければ待機
		std::wstring SelectAnimation() const;

		// 今再生しているものと違うときだけ、アニメーションを切り替える
		void ChangeAnimation(const std::wstring& animationKey);

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// STEP5: 動きの設定。受け取った構造体を、コピーして持つ(渡した側の変数が消えても、この敵は使い続けられる)
		EnemyMovementSettings m_settings;

		// 今の体の向き(Y軸まわりの角度。ラジアン)。-π から π の範囲に収める。最初は 0(モデルの正面 -Z を向く)。
		// Player と同じく、Transform から読み戻すことはできないので、自分で覚える
		float m_yawRadians = 0.0f;

		// STEP1: 今の速度(水平だけ。m/秒)。毎フレーム、力を足して変わっていく。最初は 0(止まっている)
		Vec3 m_velocity = Vec3(0.0f, 0.0f, 0.0f);

		// STEP3: 逃げ続ける残り時間(秒)。0 のときは、逃げていない(追いかけている)。
		// 「逃げているかどうか」を別の変数(bool など)で持たず、この数字だけで決める
		float m_scaredSeconds = 0.0f;

		// Transform と Animator のコンポーネント。Player と同じく、作ったときに1回だけ覚える
		std::shared_ptr<Transform> m_transform;
		std::shared_ptr<Animator> m_animator;
	};
}
// end namespace basecross
