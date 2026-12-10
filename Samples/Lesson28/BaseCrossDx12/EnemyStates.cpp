/*!
@file EnemyStates.cpp
@brief 敵の状態(待つ・巡回する・追う・戻る・逃げる・見回す) 実体
*/

#include "stdafx.h"
#include "EnemyStates.h"
// 状態が、敵の様子を読むために、敵の関数を呼ぶ。
// 読み込むのは、この .cpp だけ(EnemyState.h は敵の前方宣言だけで済ませてある)
#include "Enemy.h"
// 進む向きの計算(自由関数)
#include "Steering.h"

namespace basecross
{
	// ---------------------------------------------------------------- 待つ

	// 状態の名前
	std::wstring WaitState::GetName() const
	{
		return L"Wait";
	}

	// 待つ: 止まっていたい。
	// 使わない引数は、名前を書かずにコメントにして、使っていないことが読めるようにする
	Vec3 WaitState::CalculateDesiredVelocity(const Enemy& /*enemy*/) const
	{
		return Vec3(0.0f, 0.0f, 0.0f);
	}

	// 待つ: 騎士が見つける距離以内に入ったら、追う
	std::unique_ptr<EnemyState> WaitState::Update(const Enemy& enemy, float /*deltaSeconds*/)
	{
		if (enemy.IsPlayerDetected())
		{
			return std::make_unique<ChaseState>();
		}
		return nullptr;
	}

	// ---------------------------------------------------------------- 巡回

	// STEP1: 巡回: 最初に向かう巡回点の番号を覚える
	PatrolState::PatrolState(size_t startIndex) :
		m_index(startIndex)
	{
	}

	// STEP1: 状態の名前
	std::wstring PatrolState::GetName() const
	{
		return L"Patrol";
	}

	// STEP1: 巡回: 今の巡回点へ、巡回の速さで向かいたい。
	// 戻る・追うと違い、近づいても遅くならない(GetSeekVelocity。着いたかどうかは Update が調べて、次の点へ切り替える)
	Vec3 PatrolState::CalculateDesiredVelocity(const Enemy& enemy) const
	{
		const std::vector<Vec3>& waypoints = enemy.GetWaypoints();
		return Steering::GetSeekVelocity(enemy.GetPosition(), waypoints[m_index], enemy.GetSettings().patrolSpeed);
	}

	// STEP1: 巡回: 騎士に気づいたら(IsPlayerDetected)、追う。そうでなくて、巡回点に着いたら、次の点へ進む
	std::unique_ptr<EnemyState> PatrolState::Update(const Enemy& enemy, float /*deltaSeconds*/)
	{
		if (enemy.IsPlayerDetected())
		{
			return std::make_unique<ChaseState>();
		}

		const std::vector<Vec3>& waypoints = enemy.GetWaypoints();
		if (Steering::GetHorizontalDistance(enemy.GetPosition(), waypoints[m_index]) <= enemy.GetSettings().patrolArriveDistance)
		{
			// 次の点の番号。最後の点の次は、最初の点(番号 0)に戻る。
			// 「点の数で割った余り」(%)にすると、番号が点の数に達したときに 0 になる(最後の点の番号は 点の数 - 1)
			// 実測: 余りを使わず「m_index + 1」だけにすると、最後の点(番号 3)に着いた直後に、番号 4 の点を読んで、Debug ビルドの vector の検査(vector subscript out of range)で止まった
			m_index = (m_index + 1) % waypoints.size();
		}
		// 状態は変えない(次の点へ向かうのは、同じ巡回の状態のまま。番号が変わるだけ)
		return nullptr;
	}

	// ---------------------------------------------------------------- 追う

	// 状態の名前
	std::wstring ChaseState::GetName() const
	{
		return L"Chase";
	}

	// 追う: 騎士へ向かう。近づくと遅くなり、騎士の位置で止まりたい
	Vec3 ChaseState::CalculateDesiredVelocity(const Enemy& enemy) const
	{
		const EnemyMovementSettings& settings = enemy.GetSettings();
		return Steering::GetArrivalVelocity(enemy.GetPosition(), enemy.GetPlayerPosition(), settings.maxSpeed, settings.slowRadius);
	}

	// 追う: 騎士が見失う距離より遠くなったら、見回す
	std::unique_ptr<EnemyState> ChaseState::Update(const Enemy& enemy, float /*deltaSeconds*/)
	{
		if (enemy.GetPlayerDistance() > enemy.GetSettings().loseDistance)
		{
			return std::make_unique<LookState>();
		}
		return nullptr;
	}

	// STEP4: 追う: 追っている状態
	bool ChaseState::IsChasing() const
	{
		return true;
	}

	// ---------------------------------------------------------------- 戻る

	// 状態の名前
	std::wstring ReturnState::GetName() const
	{
		return L"Return";
	}

	// 戻る: 出発点へ向かう。騎士へ向かうときと同じ関数で、行き先だけが違う
	Vec3 ReturnState::CalculateDesiredVelocity(const Enemy& enemy) const
	{
		const EnemyMovementSettings& settings = enemy.GetSettings();
		return Steering::GetArrivalVelocity(enemy.GetPosition(), enemy.GetStartPosition(), settings.maxSpeed, settings.slowRadius);
	}

	// 戻る: 騎士が見つける距離以内に入ったら、また追う。そうでなくて、出発点に着いたら、待つ
	std::unique_ptr<EnemyState> ReturnState::Update(const Enemy& enemy, float /*deltaSeconds*/)
	{
		if (enemy.IsPlayerDetected())
		{
			return std::make_unique<ChaseState>();
		}
		if (Steering::GetHorizontalDistance(enemy.GetPosition(), enemy.GetStartPosition()) <= enemy.GetSettings().arriveDistance)
		{
			return std::make_unique<WaitState>();
		}
		return nullptr;
	}

	// ---------------------------------------------------------------- 逃げる

	// 状態の名前
	std::wstring FleeState::GetName() const
	{
		return L"Flee";
	}

	// 逃げる: 騎士から離れる向きに、最高速度で逃げたい。騎士の位置から自分へ向かう向きが、離れる向き。
	// 向きの計算は、追いかけるときと同じ関数(from と to を入れ替えるだけ)
	Vec3 FleeState::CalculateDesiredVelocity(const Enemy& enemy) const
	{
		return Steering::GetSeekVelocity(enemy.GetPlayerPosition(), enemy.GetPosition(), enemy.GetSettings().maxSpeed);
	}

	// 逃げる: 逃げる時間が過ぎたら、騎士に気づいていれば(IsPlayerDetected)追う。そうでなければ、見失ったあとの状態へ
	std::unique_ptr<EnemyState> FleeState::Update(const Enemy& enemy, float deltaSeconds)
	{
		// 逃げ始めてからの時間を進める
		m_seconds += deltaSeconds;
		if (m_seconds < enemy.GetSettings().fleeSeconds)
		{
			return nullptr;
		}

		if (enemy.IsPlayerDetected())
		{
			return std::make_unique<ChaseState>();
		}
		// STEP3: 騎士に気づかなければ、見失ったあとの状態へ(巡回する敵は、近い巡回点から巡回、しない敵は戻る)
		return enemy.CreateStateAfterLost();
	}

	// ---------------------------------------------------------------- 見回す

	// 状態の名前
	std::wstring LookState::GetName() const
	{
		return L"Look";
	}

	// 見回す: 止まっていたい
	Vec3 LookState::CalculateDesiredVelocity(const Enemy& /*enemy*/) const
	{
		return Vec3(0.0f, 0.0f, 0.0f);
	}

	// 見回す: 騎士に気づいたら(IsPlayerDetected)、また追う。見回す時間が過ぎたら、見失ったあとの状態へ
	std::unique_ptr<EnemyState> LookState::Update(const Enemy& enemy, float deltaSeconds)
	{
		if (enemy.IsPlayerDetected())
		{
			return std::make_unique<ChaseState>();
		}

		m_seconds += deltaSeconds;
		if (m_seconds >= enemy.GetSettings().lookSeconds)
		{
			// STEP3: 見回し終わったら、見失ったあとの状態へ(巡回する敵は、近い巡回点から巡回、しない敵は戻る)
			return enemy.CreateStateAfterLost();
		}
		return nullptr;
	}
}
// end namespace basecross
