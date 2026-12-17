/*!
@file Enemy.h
@brief 敵(スケルトン)。状態に応じて動く(待つ・追う・戻る・逃げる・見回す)
*/


#pragma once
#include "stdafx.h"
// STEP1: 状態の基底クラス。Enemy は std::unique_ptr<EnemyState> をメンバに持つ。
// unique_ptr は、消す場所で中身の型の定義が要る。
// 実測: 前方宣言(class EnemyState;)だけにして、定義の無い .cpp で Enemy を作って消すと、C2027 と C2338(不完全な型は delete できない)になった。そのため、ここで読み込む
#include "EnemyState.h"

namespace basecross
{
	// 敵の動きの設定をまとめた構造体。第25回の STEP4 まで Enemy.cpp に別々の定数として書いていた値を、1つにまとめた。
	// メンバの既定値が「ふつうの敵」の設定。敵ごとに変えたいときは、構造体の変数を作って、変えたい値だけ書き換えて渡す
	struct EnemyMovementSettings
	{
		// 最高速度(m/秒)。騎士の歩き(2.0 m/秒)より遅いので、歩き続ければ引き離せる。立ち止まると追いつかれる
		float maxSpeed = 1.5f;
		// 力の上限(m/秒^2。質量 1 として)。大きいほど急に曲がれる。
		// 実測(第25回の STEP1 の形。騎士が横へ瞬間移動して、約 75 度曲がる場面): 上限なしだと 1フレームの向きの変化が最大 10.8 度、この値だと 4.1 度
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
		// 騎士を見つける距離(m)。待っている敵は、騎士がこの距離以内に入ると、追い始める。
		// 6体の出発点は、騎士の出発点から 7.4 m から 9.4 m 離れている。それより小さい値にしたので、最初は6体とも待つ(実測: 300 フレームのあいだ、状態が変わった敵は 0)
		float detectDistance = 5.0f;
		// 騎士を見失う距離(m)。追っている敵は、騎士がこの距離より遠くなると、追うのをやめて戻る。
		// 見つける距離より大きくする。実測: 同じ 5.0 m にして、騎士が境目の 0.3 m 内側と 0.3 m 外側を 1/6 秒ごとに行き来すると、敵の状態は 1 秒に約 6 回切り替わった(追う ⇔ 戻る)。
		// この値(見つける距離の 3 m 先)だと、同じ動きでも、追い始めたまま 1 回も切り替わらなかった
		float loseDistance = 8.0f;
		// 出発点に着いたとみなす距離(m)。戻っている敵は、出発点からこの距離以内に入ったら、待つ。
		// 到着の速度は、近づくほど遅くなるので、ぴったりには着かない。ぴったりを待たずに、着いたことにする。
		// 実測: 0.05 にすると、出発点の 0.10 m 手前で止まり、戻る状態のまま終わらなかった(Steering::MinDirectionLength の 0.1 m より近いと、向きが決まらず、望む速度が 0 になる)。
		// 0.3 だと、出発点の 0.29 m 手前で止まって、待つになった(出発点の 1.45 m 手前から戻り始めて、約 3.4 秒)
		float arriveDistance = 0.3f;
		// STEP4: 見回す時間(秒)。見失ったあと、戻る前に、止まって周りを見る長さ
		float lookSeconds = 2.0f;
	};

	class Enemy : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 最初の位置(足元。単位はm)を受け取る。動きの設定も受け取る
		Enemy(const std::shared_ptr<Stage>& stage, const Vec3& position, const EnemyMovementSettings& settings);
		~Enemy() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// 最初の位置と向きに戻す。敵に捕まったときに、GameStage が呼ぶ。速度も 0 に戻し、状態も待つに戻す
		void ResetPosition();

		// 弾が当たったときに呼ばれる。どの状態からでも、逃げる状態にする。しばらく騎士から逃げて、そのあとは追うか戻る
		void Scare();

		// STEP1: 今の状態の名前を返す。GameStage が、画面に出す文字を作るときに聞く
		std::wstring GetStateName() const;

		// STEP1: ここから下の const の関数は、状態クラスが、敵の様子を読むための関数。
		// 状態クラスは、敵の private なメンバを見られない。読むのに必要なものだけを公開して、書き換える関数は公開しない(状態が、敵の位置や速度を勝手に変えないように)
		// 敵の今の位置(足元。m)
		Vec3 GetPosition() const;

		// 出発点(m)
		const Vec3& GetStartPosition() const;

		// 動きの設定
		const EnemyMovementSettings& GetSettings() const;

		// 騎士の位置(m)。騎士がいないときは、自分の位置を返す(状態を呼ぶ前に、敵が騎士のいることを確かめているので、状態からは起きない)
		Vec3 GetPlayerPosition() const;

		// 騎士との水平の距離(m)
		float GetPlayerDistance() const;

		// 騎士が、見つける距離以内かを返す。待つ・戻る・逃げる・見回すの状態が、同じ判定をするので、まとめた
		bool IsPlayerDetected() const;

	private:
		// STEP3: 状態を切り替える。持っている状態を、新しい状態に差し替える(古い状態は、ここで消える)。
		// 切り替えは、m_state に直接代入せず、必ずこの関数を通す(第26回と同じ)。
		// 状態の中からは呼べないように、private にした。状態は、次の状態を返すだけ(EnemyState::Update)で、差し替えは、敵が Update から戻ったあとに行う
		void ChangeState(std::unique_ptr<EnemyState> newState);

		// STEP1: 今の状態に、切り替える条件を調べてもらう。毎フレーム、動きを決める前に呼ぶ。状態が次の状態を返してきたら、ここで切り替える
		void UpdateState(float deltaSeconds);

		// 騎士を探して返す。見つからなければ nullptr。望む速度を決めるときと、状態を決めるときの両方で使う
		std::shared_ptr<GameObject> FindPlayer() const;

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

		// 今、どんな速度で動きたいか(望む速度。水平だけ、m/秒)を返す。
		// 今の状態に聞く。騎士が見つからないときは、状態に聞かずに、長さ 0(止まりたい)を返す
		Vec3 CalculateDesiredVelocity() const;

		// 仲間から離れる力(m/秒^2)を返す。グループの仲間のうち、避ける距離より近い者ぶんを合計する
		Vec3 CalculateSeparationForce() const;

		// 速度に加える力(m/秒^2)を返す。望む速度に近づける力と、仲間から離れる力を足して、上限で切る
		Vec3 CalculateForce() const;

		// 力を速度に加える(速度 += 力 × 秒)。そのあと、速さを上限で切る
		void UpdateVelocity(const Vec3& force, float deltaSeconds);

		// 速度で位置を動かす(位置 += 速度 × 秒)
		void Move(float deltaSeconds);

		// 速度の向きに、なめらかに体を向ける。経過時間(秒)ぶんだけ、今の向きを目標の向きに近づける。
		// ほとんど止まっているとき(向きが決まらないほど遅いとき)は、今の向きのままにする
		void FaceVelocity(float deltaSeconds);

		// 今の状況から、再生すべきアニメーションのキーを1つ返す。速さが WalkSpeedThreshold より大きければ歩き、そうでなければ待機
		std::wstring SelectAnimation() const;

		// 今再生しているものと違うときだけ、アニメーションを切り替える
		void ChangeAnimation(const std::wstring& animationKey);

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// 動きの設定。受け取った構造体を、コピーして持つ(渡した側の変数が消えても、この敵は使い続けられる)
		EnemyMovementSettings m_settings;

		// STEP1: 今の状態。最初は待つ(コンストラクタで作る)。
		// 状態を持つ持ち主は、この敵ただ 1 人。unique_ptr は、持ち主が 1 人だけのポインタで、コピーできない(状態を渡すときは std::move で持ち主を移す)。
		// 基底クラス(EnemyState)のポインタで持つので、中身は待つでも追うでもよい。呼ぶ関数は、中身の本当の型の関数になる(仮想関数)
		std::unique_ptr<EnemyState> m_state;

		// 今の体の向き(Y軸まわりの角度。ラジアン)。-π から π の範囲に収める。最初は 0(モデルの正面 -Z を向く)。
		// Player と同じく、Transform から読み戻すことはできないので、自分で覚える
		float m_yawRadians = 0.0f;

		// 今の速度(水平だけ。m/秒)。毎フレーム、力を足して変わっていく。最初は 0(止まっている)
		Vec3 m_velocity = Vec3(0.0f, 0.0f, 0.0f);

		// Transform と Animator のコンポーネント。Player と同じく、作ったときに1回だけ覚える
		std::shared_ptr<Transform> m_transform;
		std::shared_ptr<Animator> m_animator;
	};
}
// end namespace basecross
