/*!
@file Ball.h
@brief 球のオブジェクト
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	class Ball : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 位置と速度(単位はm/秒)を受け取る
		Ball(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& velocity);
		~Ball() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 最初の位置を設定する
		void SetupTransform();

		// 衝突判定を用意する
		void SetupCollision();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;
		// 速度(単位はm/秒)。端で折り返すときに向きを変えるので、毎フレーム値が変わる
		Vec3 m_velocity;

		// STEP4: Transform のコンポーネント。毎フレーム使うので、作ったときに1回だけ覚える(Player の m_transform と同じ。理由は Player.h に書いた)。
		// 覚えるのは GetComponent のあと(SetupTransform の中)
		std::shared_ptr<Transform> m_transform;
	};
}
// end namespace basecross
