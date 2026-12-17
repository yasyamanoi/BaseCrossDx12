/*!
@file Door.h
@brief 近づくと開き、離れると閉じる扉
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// 扉の状態。enum class は、値を DoorState::Closed のように、型の名前を付けて書く。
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
		// 閉じているときの位置(中心。単位はm)と、大きさ(m)を受け取る
		Door(const std::shared_ptr<Stage>& stage, const Vec3& closedPosition, const Vec3& size);
		~Door() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// 近づいたかどうかを調べる相手(騎士)を覚える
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

		// 相手が、扉の近く(OpenDistance より近く)にいれば true を返す。相手がいなければ false
		bool IsTargetNear() const;

		// 状態を見て、開き具合を進め、次の状態を決める
		void UpdateState(float deltaSeconds);

		// 開き具合から、扉の位置を決める
		void ApplyPosition();

		// STEP3: 状態が変わったフレームだけ、扉の音を止めたり鳴らしたりする。previousState は、変わる前の状態
		void UpdateSound(DoorState previousState);

		// 生成時に受け取った値を覚えておくメンバ変数
		// 閉じているときの位置(m)
		Vec3 m_closedPosition;
		// 開ききったときの位置(m)。閉じた位置より下(床の下)
		Vec3 m_openPosition;
		// 大きさ(m)
		Vec3 m_size;

		// 近づいたかどうかを調べる相手。扉は相手を「持っている」のではなく「見ているだけ」なので weak_ptr にする
		std::weak_ptr<GameObject> m_target;

		// 今の状態。最初は閉じている
		DoorState m_state = DoorState::Closed;

		// 開き具合(0 から 1。単位は無い)。0 が閉じきった状態、1 が開ききった状態。
		// 時間に比例して増えたり減ったりするので、前のフレームの値を覚えておくメンバ変数にする
		float m_openRatio = 0.0f;

		// STEP3: 扉の音を鳴らしている間だけ、その音を覚えておく。止めるときに、どの音かを Stop に教えるために要る。
		// 開く音と閉まる音は同時には鳴らさないので、1 つで足りる。鳴らしていないときは nullptr
		std::shared_ptr<SoundItem> m_doorSound;

		// Transform のコンポーネント。毎フレーム使うので、作ったときに1回だけ覚える(Player の m_transform と同じ。理由は Player.h に書いた)。
		// 覚えるのは GetComponent のあと(SetupTransform の中)
		std::shared_ptr<Transform> m_transform;
	};
}
// end namespace basecross
