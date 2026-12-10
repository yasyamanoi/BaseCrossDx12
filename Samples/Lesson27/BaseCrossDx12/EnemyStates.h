/*!
@file EnemyStates.h
@brief 敵の状態(待つ・追う・戻る・逃げる・見回す)。EnemyState を継承して、状態ごとにクラスを作る
*/


#pragma once
#include "stdafx.h"
#include "EnemyState.h"

namespace basecross
{
	// STEP1: 待つ状態。出発点で止まっている。騎士が見つける距離以内に入ったら、追う。
	// final は「これを継承するクラスは作らない」の印(作ろうとするとエラーになる)
	class WaitState final : public EnemyState
	{
	public :
		std::wstring GetName() const override;
		Vec3 CalculateDesiredVelocity(const Enemy& enemy) const override;
		std::unique_ptr<EnemyState> Update(const Enemy& enemy, float deltaSeconds) override;
	};

	// STEP1: 追う状態。騎士へ向かう。騎士が見失う距離より遠くなったら、見回す
	class ChaseState final : public EnemyState
	{
	public :
		std::wstring GetName() const override;
		Vec3 CalculateDesiredVelocity(const Enemy& enemy) const override;
		std::unique_ptr<EnemyState> Update(const Enemy& enemy, float deltaSeconds) override;
	};

	// STEP2: 戻る状態。出発点へ向かう。騎士が見つける距離以内に入ったら、また追う。そうでなくて、出発点に着いたら、待つ
	class ReturnState final : public EnemyState
	{
	public :
		std::wstring GetName() const override;
		Vec3 CalculateDesiredVelocity(const Enemy& enemy) const override;
		std::unique_ptr<EnemyState> Update(const Enemy& enemy, float deltaSeconds) override;
	};

	// STEP2: 逃げる状態。騎士から離れる。弾が当たると、どの状態からでもこの状態になる。
	// 逃げ始めてからの時間を、この状態自身のメンバに持つ(第26回は、敵が全部の状態のぶんを m_stateSeconds に持っていた)
	class FleeState final : public EnemyState
	{
	public :
		std::wstring GetName() const override;
		Vec3 CalculateDesiredVelocity(const Enemy& enemy) const override;
		std::unique_ptr<EnemyState> Update(const Enemy& enemy, float deltaSeconds) override;

	private:
		// 逃げ始めてから経った時間(秒)。状態を新しく作るたびに 0 から数える(だから「0 に戻し忘れる」ことが起きない)
		float m_seconds = 0.0f;
	};

	// STEP4: 見回す状態。見失ったあと、戻る前に、止まって周りを見る。騎士が見つける距離以内に入ったら、また追う。見回す時間が過ぎたら、戻る
	class LookState final : public EnemyState
	{
	public :
		std::wstring GetName() const override;
		Vec3 CalculateDesiredVelocity(const Enemy& enemy) const override;
		std::unique_ptr<EnemyState> Update(const Enemy& enemy, float deltaSeconds) override;

	private:
		// 見回し始めてから経った時間(秒)
		float m_seconds = 0.0f;
	};
}
// end namespace basecross
