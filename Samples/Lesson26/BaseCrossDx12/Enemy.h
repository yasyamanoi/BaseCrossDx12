/*!
@file Enemy.h
@brief 敵(スケルトン)。状態に応じて動く(待つ・追う・戻る・逃げる)
*/


#pragma once
#include "stdafx.h"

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
		// STEP1: 騎士を見つける距離(m)。待っている敵は、騎士がこの距離以内に入ると、追い始める。
		// 6体の出発点は、騎士の出発点から 7.4 m から 9.4 m 離れている。それより小さい値にしたので、最初は6体とも待つ(実測: 300 フレームのあいだ、状態が変わった敵は 0)
		float detectDistance = 5.0f;
		// STEP3: 騎士を見失う距離(m)。追っている敵は、騎士がこの距離より遠くなると、追うのをやめて戻る。
		// 見つける距離より大きくする。実測: 同じ 5.0 m にして、騎士が境目の 0.3 m 内側と 0.3 m 外側を 1/6 秒ごとに行き来すると、敵の状態は 1 秒に約 6 回切り替わった(追う ⇔ 戻る)。
		// この値(見つける距離の 3 m 先)だと、同じ動きでも、追い始めたまま 1 回も切り替わらなかった
		float loseDistance = 8.0f;
		// STEP3: 出発点に着いたとみなす距離(m)。戻っている敵は、出発点からこの距離以内に入ったら、待つ。
		// 到着の速度は、近づくほど遅くなるので、ぴったりには着かない。ぴったりを待たずに、着いたことにする。
		// 実測: 0.05 にすると、出発点の 0.10 m 手前で止まり、戻る状態のまま終わらなかった(Steering::MinDirectionLength の 0.1 m より近いと、向きが決まらず、望む速度が 0 になる)。
		// 0.3 だと、出発点の 0.29 m 手前で止まって、待つになった(出発点の 1.45 m 手前から戻り始めて、約 3.4 秒)
		float arriveDistance = 0.3f;
	};

	// 敵の状態。「今、何をしているか」を表す。enum class は、名前の付いた選択肢の集まり(第17回の DoorState と同じ)。
	// STEP5: 状態を1つ足すときに直す場所。足した状態(戻る・逃げる、チャレンジの見回す・探す)で数えると、
	// この enum、GetEnemyStateName の switch、UpdateState の switch、CalculateDesiredVelocity の switch の 4 つは、毎回直した。
	// UpdateState は、新しい状態の case に加えて、そこへ移る既存の case も直すことが多い(戻る・見回す・探すは 2 か所。逃げるは Scare() が肩代わりするので 1 か所)。
	// case を足し忘れても、警告は出ない(実測: 警告レベル 3)
	enum class EnemyState
	{
		Wait,       // 待つ(出発点で止まっている)
		Chase,      // 追う(騎士へ向かう)
		Return,     // STEP3: 戻る(出発点へ向かう)
		Flee,       // STEP4: 逃げる(騎士から離れる)
	};

	// STEP2: 状態の名前(画面に出す文字)を返す。
	// どの敵のメンバ変数も使わず、引数の状態だけで答えが決まるので、メンバ関数にせず、自由関数にした(第24回の Steering と同じ使い分け)。
	// 文字列は std::wstring で返す(C 言語の文字列へのポインタは使わない)
	std::wstring GetEnemyStateName(EnemyState state);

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

		// STEP2: 今の状態を返す。GameStage が、画面に出す文字を作るときに聞く
		EnemyState GetState() const;

	private:
		// STEP1: 状態を切り替える。切り替えは、m_state に直接代入せず、必ずこの関数を通す。
		// 切り替えるときにしたいことが増えても、書く場所がここ1か所で済む
		void ChangeState(EnemyState newState);

		// 切り替わる条件を調べて、満たしていれば状態を切り替える。毎フレーム、動きを決める前に呼ぶ
		void UpdateState();

		// STEP5: 騎士との距離(m)が、見つける距離以内かを返す。待つ・戻る・逃げるの 3 か所で同じ判定をしていたので、まとめた
		bool IsPlayerDetected(float playerDistance) const;

		// STEP1: 騎士を探して返す。見つからなければ nullptr。望む速度を決めるときと、状態を決めるときの両方で使う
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
		// 騎士が見つからないとき、近すぎて向きが決まらないときは、長さ 0(止まりたい)を返す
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

		// STEP1: 今の状態。最初は待つ
		EnemyState m_state = EnemyState::Wait;

		// 今の体の向き(Y軸まわりの角度。ラジアン)。-π から π の範囲に収める。最初は 0(モデルの正面 -Z を向く)。
		// Player と同じく、Transform から読み戻すことはできないので、自分で覚える
		float m_yawRadians = 0.0f;

		// 今の速度(水平だけ。m/秒)。毎フレーム、力を足して変わっていく。最初は 0(止まっている)
		Vec3 m_velocity = Vec3(0.0f, 0.0f, 0.0f);

		// STEP4: 今の状態に入ってから経った時間(秒)。状態を切り替えるたびに 0 に戻る(ChangeState)。
		// 第25回の「逃げ続ける残り時間」の代わり。逃げる状態が fleeSeconds だけ続いたかを、これで調べる
		float m_stateSeconds = 0.0f;

		// Transform と Animator のコンポーネント。Player と同じく、作ったときに1回だけ覚える
		std::shared_ptr<Transform> m_transform;
		std::shared_ptr<Animator> m_animator;
	};
}
// end namespace basecross
