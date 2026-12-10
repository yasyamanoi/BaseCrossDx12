/*!
@file EnemyStates.cpp
@brief 敵の状態(待つ・追う・戻る・逃げる・見回す) 実体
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

	// STEP1: 状態の名前
	std::wstring WaitState::GetName() const
	{
		return L"Wait";
	}

	// STEP1: 待つ: 止まっていたい。
	// 使わない引数は、名前を書かずにコメントにして、使っていないことが読めるようにする
	Vec3 WaitState::CalculateDesiredVelocity(const Enemy& /*enemy*/) const
	{
		return Vec3(0.0f, 0.0f, 0.0f);
	}

	// STEP3: 待つ: 騎士が見つける距離以内に入ったら、追う
	std::unique_ptr<EnemyState> WaitState::Update(const Enemy& enemy, float /*deltaSeconds*/)
	{
		if (enemy.IsPlayerDetected())
		{
			return std::make_unique<ChaseState>();
		}
		return nullptr;
	}

	// ---------------------------------------------------------------- 追う

	// STEP1: 状態の名前
	std::wstring ChaseState::GetName() const
	{
		return L"Chase";
	}

	// STEP1: 追う: 騎士へ向かう。近づくと遅くなり、騎士の位置で止まりたい
	Vec3 ChaseState::CalculateDesiredVelocity(const Enemy& enemy) const
	{
		const EnemyMovementSettings& settings = enemy.GetSettings();
		return Steering::GetArrivalVelocity(enemy.GetPosition(), enemy.GetPlayerPosition(), settings.maxSpeed, settings.slowRadius);
	}

	// STEP4: 追う: 騎士が見失う距離より遠くなったら、見回す
	std::unique_ptr<EnemyState> ChaseState::Update(const Enemy& enemy, float /*deltaSeconds*/)
	{
		if (enemy.GetPlayerDistance() > enemy.GetSettings().loseDistance)
		{
			return std::make_unique<LookState>();
		}
		return nullptr;
	}

	// ---------------------------------------------------------------- 戻る

	// STEP2: 状態の名前
	std::wstring ReturnState::GetName() const
	{
		return L"Return";
	}

	// STEP2: 戻る: 出発点へ向かう。騎士へ向かうときと同じ関数で、行き先だけが違う
	Vec3 ReturnState::CalculateDesiredVelocity(const Enemy& enemy) const
	{
		const EnemyMovementSettings& settings = enemy.GetSettings();
		return Steering::GetArrivalVelocity(enemy.GetPosition(), enemy.GetStartPosition(), settings.maxSpeed, settings.slowRadius);
	}

	// STEP3: 戻る: 騎士が見つける距離以内に入ったら、また追う。そうでなくて、出発点に着いたら、待つ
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

	// STEP2: 状態の名前
	std::wstring FleeState::GetName() const
	{
		return L"Flee";
	}

	// STEP2: 逃げる: 騎士から離れる向きに、最高速度で逃げたい。騎士の位置から自分へ向かう向きが、離れる向き。
	// 向きの計算は、追いかけるときと同じ関数(from と to を入れ替えるだけ)
	Vec3 FleeState::CalculateDesiredVelocity(const Enemy& enemy) const
	{
		return Steering::GetSeekVelocity(enemy.GetPlayerPosition(), enemy.GetPosition(), enemy.GetSettings().maxSpeed);
	}

	// STEP3: 逃げる: 逃げる時間が過ぎたら、騎士が見つける距離以内なら追う。そうでなければ戻る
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
		return std::make_unique<ReturnState>();
	}

	// ---------------------------------------------------------------- 見回す

	// STEP4: 状態の名前
	std::wstring LookState::GetName() const
	{
		return L"Look";
	}

	// STEP4: 見回す: 止まっていたい
	Vec3 LookState::CalculateDesiredVelocity(const Enemy& /*enemy*/) const
	{
		return Vec3(0.0f, 0.0f, 0.0f);
	}

	// STEP4: 見回す: 騎士が見つける距離以内に入ったら、また追う。見回す時間が過ぎたら、戻る
	std::unique_ptr<EnemyState> LookState::Update(const Enemy& enemy, float deltaSeconds)
	{
		if (enemy.IsPlayerDetected())
		{
			return std::make_unique<ChaseState>();
		}

		m_seconds += deltaSeconds;
		if (m_seconds >= enemy.GetSettings().lookSeconds)
		{
			return std::make_unique<ReturnState>();
		}
		return nullptr;
	}
}
// end namespace basecross
