/*!
@file ThrownBall.h
@brief 投げた球
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"

namespace basecross
{
	// 投げた球。始めの速度を渡したら、あとは物理(Dynamic のボディ)が飛ばす。決まった秒数がたつと、自分を片付ける
	class ThrownBall : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		// 投げ始めの位置(球の中心。単位はm)と、始めの速度(m/秒)を受け取る
		ThrownBall(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& velocity);
		~ThrownBall() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP6: 何かとの接触が始まった瞬間に呼ばれる関数
		void OnContactEnter(const PhysicsContact& contact) override;

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置と大きさを設定する
		void SetupTransform();

		// 物理のボディを用意して、始めの速度を渡す
		void SetupPhysics();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;
		Vec3 m_startVelocity;

		// 投げてからの時間(秒)
		float m_ageSeconds = 0.0f;

		// STEP6: 衝撃波を出したら true。1つの球につき、衝撃波は1回
		bool m_hasMadeShockwave = false;
	};
}
// end namespace basecross
