/*!
@file Enemy.h
@brief 敵(スケルトン)。状態に応じて動く(待つ・巡回する・追う・戻る・逃げる・見回す)
*/


#pragma once
#include "stdafx.h"
// 状態の基底クラス。Enemy は std::unique_ptr<EnemyState> をメンバに持つ。
// unique_ptr は、消す場所で中身の型の定義が要る。
// 実測: 前方宣言(class EnemyState;)だけにして、定義の無い .cpp で Enemy を作って消すと、C2027 と C2338(不完全な型は delete できない)になった。そのため、ここで読み込む
#include "EnemyState.h"
// STEP1: 巡回点の一覧(std::vector)を持つ
#include <vector>

namespace basecross
{
	// STEP4: 頭上の「!」の板の型。詳しい中身は Enemy.cpp で読み込む(ここでは、弱いポインタのメンバの型に使うだけ)
	class AlertBoard;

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
		// 騎士を見つける距離(m)。待っている敵(巡回しない敵)は、騎士がこの距離以内に入ると、追い始める(向きは関係ない)。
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
		// 見回す時間(秒)。見失ったあと、戻る前に、止まって周りを見る長さ
		float lookSeconds = 2.0f;
		// STEP1: 巡回する速さ(m/秒)。追う速さ(maxSpeed)より遅くして、見回っている様子にする
		float patrolSpeed = 1.0f;
		// STEP1: 巡回点に着いたとみなす距離(m)。巡回している敵は、巡回点からこの距離以内に入ったら、次の点へ向かう。
		// 巡回の動きは、近づいても遅くならない(最高速度のまま向かう)ので、ぴったりには着けない。ぴったりを待たずに、着いたことにする。
		// 実測(巡回する 2 体、1500 フレーム): この値(0.3)では、いちばん遅くなったときでも 0.56 m/秒で、止まらずに回り続けた。
		// 0.01 では 0.24 m/秒まで遅くなり、0.001 では、点の 0.016 m 手前で速さが 0 になり、2 体とも巡回が止まった(Steering の向きが決まらない距離 0.1 m より近いと、望む速度が 0 になるため)
		float patrolArriveDistance = 0.3f;
		// STEP2: 視界の距離(m)。巡回する敵は、前向きの扇形の中で、この距離以内の騎士に気づく
		float sightDistance = 6.0f;
		// STEP2: 視界の半分の角度(度)。前向きから、左右にこの角度までが見える(45 なら、左右 45 度ずつで、合わせて 90 度の扇形)
		float sightHalfAngleDegrees = 45.0f;
		// STEP2: ごく近い距離(m)。巡回する敵は、後ろにいても、この距離以内の騎士には気づく
		float noticeDistance = 1.5f;
	};

	class Enemy : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 最初の位置(足元。単位はm)を受け取る。動きの設定も受け取る。
		// STEP1: 巡回点の一覧(m)も受け取る。空なら、巡回せずに出発点で待つ敵になる(第27回と同じ)
		Enemy(const std::shared_ptr<Stage>& stage, const Vec3& position, const EnemyMovementSettings& settings, const std::vector<Vec3>& waypoints);
		~Enemy() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// 最初の位置と向きに戻す。敵に捕まったときに、GameStage が呼ぶ。速度も 0 に戻し、状態も待つに戻す
		void ResetPosition();

		// 弾が当たったときに呼ばれる。どの状態からでも、逃げる状態にする。しばらく騎士から逃げて、そのあとは追うか戻る
		void Scare();

		// 今の状態の名前を返す。GameStage が、画面に出す文字を作るときに聞く
		std::wstring GetStateName() const;

		// ここから下の const の関数は、状態クラスが、敵の様子を読むための関数。
		// 状態クラスは、敵の private なメンバを見られない。読むのに必要なものだけを公開して、書き換える関数は公開しない(状態が、敵の位置や速度を勝手に変えないように)
		// 敵の今の位置(足元。m)
		Vec3 GetPosition() const;

		// 出発点(m)
		const Vec3& GetStartPosition() const;

		// 動きの設定
		const EnemyMovementSettings& GetSettings() const;

		// STEP1: 巡回点の一覧(m)。空なら、巡回しない敵
		const std::vector<Vec3>& GetWaypoints() const;

		// STEP3: 今いる所に、いちばん近い巡回点の番号を返す(水平の距離で比べる)。巡回点が無いときは 0 を返す(呼ぶのは、巡回点があるとき)。
		// 騎士を見失ったあとの状態を作る CreateStateAfterLost が使う。判定だけで、敵は書き換えない(const)
		size_t FindNearestWaypointIndex() const;

		// STEP3: 騎士を見失ったあと(見回し終わったとき、逃げ終わって騎士に気づかないとき)の状態を作って返す。
		// 巡回する敵は、いちばん近い巡回点から巡回を再開する(出発点へ戻らない)。巡回しない敵は、第27回のとおり、出発点へ戻る。
		// 状態が呼ぶので public。状態を作って返すだけで、敵の状態を切り替えるのは、第27回と同じく、敵が Update から戻ったあと
		std::unique_ptr<EnemyState> CreateStateAfterLost() const;

		// 騎士の位置(m)。騎士がいないときは、自分の位置を返す(状態を呼ぶ前に、敵が騎士のいることを確かめているので、状態からは起きない)
		Vec3 GetPlayerPosition() const;

		// 騎士との水平の距離(m)
		float GetPlayerDistance() const;

		// 騎士に気づいたかを返す。待つ・戻る・逃げる・見回す・巡回の状態が、同じ判定をするので、まとめた。
		// 巡回しない敵(待つ敵)は、向きに関係なく、見つける距離以内なら気づく(第27回と同じ)。巡回する敵は、視界(前向きの扇形と、ごく近く)の中なら気づく。
		// STEP3: 中の判定は、private の IsPlayerInSight と IsPlayerTooClose に分けた。判定だけで、状態は変えない
		bool IsPlayerDetected() const;

	private:
		// 状態を切り替える。持っている状態を、新しい状態に差し替える(古い状態は、ここで消える)。
		// 切り替えは、m_state に直接代入せず、必ずこの関数を通す(第26回と同じ)。
		// 状態の中からは呼べないように、private にした。状態は、次の状態を返すだけ(EnemyState::Update)で、差し替えは、敵が Update から戻ったあとに行う
		void ChangeState(std::unique_ptr<EnemyState> newState);

		// 今の状態に、切り替える条件を調べてもらう。毎フレーム、動きを決める前に呼ぶ。状態が次の状態を返してきたら、ここで切り替える
		void UpdateState(float deltaSeconds);

		// 騎士を探して返す。見つからなければ nullptr。望む速度を決めるときと、状態を決めるときの両方で使う
		std::shared_ptr<GameObject> FindPlayer() const;

		// STEP3: 最初の状態を作って返す。巡回点があれば、最初の巡回点へ向かう巡回、無ければ待つ。
		// コンストラクタと ResetPosition の、どちらも敵自身の関数から呼ぶだけなので、private にした(状態からは呼べない)。
		// 実測: 状態(ReturnState)から呼ぶと、C2248(private メンバーにアクセスできません)になった
		std::unique_ptr<EnemyState> CreateFirstState() const;

		// STEP3: 騎士が、視界の中(前向きの扇形)にいるかを返す。距離が視界の距離以内で、前向きとの角度が視界の半分以内。
		// 判定だけをして、敵の状態は書き換えない。だから const を付ける(IsPlayerDetected が const のまま呼べる)。
		// 実測: const を付けないと、const の IsPlayerDetected から呼んだところで C2662(const の Enemy から Enemy & へ this ポインターを変換できません)になった
		bool IsPlayerInSight() const;

		// STEP3: 騎士が、ごく近く(後ろでも気づく距離)にいるかを返す。判定だけなので const
		bool IsPlayerTooClose() const;

		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// STEP4: 頭上の「!」の板を作る(隠した状態で)
		void SetupAlert();

		// STEP4: 追っている間だけ、頭上に「!」を出す。追っているかどうかは、今の状態に聞く(IsChasing)。
		// 見せ方はここ(敵)で決める。判定(IsPlayerDetected など)の中で板を出したり隠したりしない
		void UpdateAlert();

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

		// STEP1: 巡回点の一覧(m)。これもコピーして持つ。
		// m_state より前に宣言する。メンバは宣言の順に初期化され、m_state の初期化(CreateFirstState)がこの一覧を読むため
		std::vector<Vec3> m_waypoints;

		// 今の状態。最初は、巡回点があれば巡回、無ければ待つ(コンストラクタで作る)。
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

		// STEP4: 頭上の「!」の板。板の持ち主はステージの一覧で、ここは出し入れするために見ているだけなので weak_ptr にする
		// (HpGauge の m_background と同じ)
		std::weak_ptr<AlertBoard> m_alertBoard;
	};
}
// end namespace basecross
