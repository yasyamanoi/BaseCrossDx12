/*!
@file Player.h
@brief プレイヤー(左スティックで動かす球)
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	class Player : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 最初の位置(単位はm)を受け取る
		Player(const std::shared_ptr<Stage>& stage, const Vec3& position);
		~Player() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

	private:
		// STEP2: 影(シャドウマップ)を用意する
		void SetupShadow();

		// STEP2: 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// STEP2: 最初の位置を設定する
		void SetupTransform();

		// STEP4: 左スティックの入力を、XZ平面の移動方向(長さ0から1)にして返す。コントローラが無ければ長さ0
		Vec3 GetMoveInput() const;

		// STEP4: 移動方向と速さから、経過時間(秒)ぶんだけ位置を動かす
		void Move(float deltaSeconds);

		// STEP2: 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;
	};
}
// end namespace basecross
