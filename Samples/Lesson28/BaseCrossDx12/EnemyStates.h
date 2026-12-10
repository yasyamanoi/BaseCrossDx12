/*!
@file EnemyStates.h
@brief 敵の状態(待つ・巡回する・追う・戻る・逃げる・見回す)。EnemyState を継承して、状態ごとにクラスを作る
*/


#pragma once
#include "stdafx.h"
#include "EnemyState.h"

namespace basecross
{
	// 待つ状態。出発点で止まっている。騎士が見つける距離以内に入ったら、追う。
	// final は「これを継承するクラスは作らない」の印(作ろうとするとエラーになる)
	class WaitState final : public EnemyState
	{
	public :
		std::wstring GetName() const override;
		Vec3 CalculateDesiredVelocity(const Enemy& enemy) const override;
		std::unique_ptr<EnemyState> Update(const Enemy& enemy, float deltaSeconds) override;
	};

	// STEP1: 巡回する状態。巡回点を順に回る。騎士に気づいたら(IsPlayerDetected)、追う。
	// 今向かっている巡回点の番号を、この状態自身のメンバに持つ(逃げる状態の秒と同じ。敵は、状態ごとのメンバを持たなくてよい)
	class PatrolState final : public EnemyState
	{
	public :
		// 最初に向かう巡回点の番号を受け取る
		explicit PatrolState(size_t startIndex);

		std::wstring GetName() const override;
		Vec3 CalculateDesiredVelocity(const Enemy& enemy) const override;
		std::unique_ptr<EnemyState> Update(const Enemy& enemy, float deltaSeconds) override;

	private:
		// 今向かっている巡回点の番号(0 から、巡回点の数 - 1 まで)
		size_t m_index;
	};

	// 追う状態。騎士へ向かう。騎士が見失う距離より遠くなったら、見回す
	class ChaseState final : public EnemyState
	{
	public :
		std::wstring GetName() const override;
		Vec3 CalculateDesiredVelocity(const Enemy& enemy) const override;
		std::unique_ptr<EnemyState> Update(const Enemy& enemy, float deltaSeconds) override;
		// STEP4: 追っている状態なので true(頭上の「!」を出す)
		bool IsChasing() const override;
	};

	// 戻る状態。出発点へ向かう。騎士が見つける距離以内に入ったら、また追う。そうでなくて、出発点に着いたら、待つ。
	// STEP3: 巡回する敵は、この状態にならない(見失ったあとは、近い巡回点から巡回に戻る)ので、ここへ来るのは巡回しない敵だけ
	class ReturnState final : public EnemyState
	{
	public :
		std::wstring GetName() const override;
		Vec3 CalculateDesiredVelocity(const Enemy& enemy) const override;
		std::unique_ptr<EnemyState> Update(const Enemy& enemy, float deltaSeconds) override;
	};

	// 逃げる状態。騎士から離れる。弾が当たると、どの状態からでもこの状態になる。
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

	// 見回す状態。見失ったあと、戻る前に、止まって周りを見る。騎士に気づいたら(IsPlayerDetected)、また追う。見回す時間が過ぎたら、見失ったあとの状態へ(巡回する敵は、近い巡回点から巡回に戻る)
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
