/*!
@file Board.h
@brief 板(自作のシェーダーで描く看板)のオブジェクト
*/


#pragma once
#include "stdafx.h"
// STEP4: PlayerInput をメンバ変数の型に使うので、ヘッダで読み込む
#include "PlayerInput.h"

namespace basecross
{
	class Board : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 位置(板の中心。単位はm)と、板の一辺の長さ(m)を受け取る
		Board(const std::shared_ptr<Stage>& stage, const Vec3& position, float size);
		~Board() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

	private:
		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;
		float m_size;

		// STEP4: 板を回したい向きを聞く部品。PlayerInput は状態を持たないので、Player やカメラとは別に持ってよい
		PlayerInput m_input;

		// STEP4: 今の向き(Y軸まわりの角度。単位は度)。前のフレームの値を覚えておくのでメンバ変数にする
		float m_rotationYDegrees = 0.0f;
	};
}
// end namespace basecross
