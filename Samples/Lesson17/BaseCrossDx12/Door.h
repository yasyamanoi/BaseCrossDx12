/*!
@file Door.h
@brief 近づくと開き、離れると閉じる扉
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// STEP1: 扉の状態。enum class は、値を DoorState::Closed のように、型の名前を付けて書く。
	// 昔の enum と違って、名前が外に漏れず(Closed だけでは使えない)、整数に勝手に変わることもない
	enum class DoorState
	{
		Closed,		// 閉じきっている(止まっている)
		Opening,	// 開いている途中
		Open,		// 開ききっている(止まっている)
		Closing,	// 閉じている途中
	};

	class Door : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// STEP1: 閉じているときの位置(中心。単位はm)と、大きさ(m)を受け取る
		Door(const std::shared_ptr<Stage>& stage, const Vec3& closedPosition, const Vec3& size);
		~Door() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP1: 近づいたかどうかを調べる相手(騎士)を覚える
		void SetTarget(const std::shared_ptr<GameObject>& target);

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置と大きさを設定する
		void SetupTransform();

		// 衝突判定を用意する
		void SetupCollision();

		// STEP1: 相手が、扉の近く(OpenDistance より近く)にいれば true を返す。相手がいなければ false
		bool IsTargetNear() const;

		// STEP1: 状態を見て、開き具合を進め、次の状態を決める
		void UpdateState(float deltaSeconds);

		// STEP1: 開き具合から、扉の位置を決める
		void ApplyPosition();

		// 生成時に受け取った値を覚えておくメンバ変数
		// STEP1: 閉じているときの位置(m)
		Vec3 m_closedPosition;
		// STEP1: 開ききったときの位置(m)。閉じた位置より下(床の下)
		Vec3 m_openPosition;
		// STEP1: 大きさ(m)
		Vec3 m_size;

		// STEP1: 近づいたかどうかを調べる相手。扉は相手を「持っている」のではなく「見ているだけ」なので weak_ptr にする
		std::weak_ptr<GameObject> m_target;

		// STEP1: 今の状態。最初は閉じている
		DoorState m_state = DoorState::Closed;

		// STEP1: 開き具合(0 から 1。単位は無い)。0 が閉じきった状態、1 が開ききった状態。
		// 時間に比例して増えたり減ったりするので、前のフレームの値を覚えておくメンバ変数にする
		float m_openRatio = 0.0f;
	};
}
// end namespace basecross
