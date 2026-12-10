/*!
@file Barrel.h
@brief 樽のオブジェクト
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	class Barrel : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 置く位置(樽の底の中心。単位はm)を受け取る
		Barrel(const std::shared_ptr<Stage>& stage, const Vec3& position);
		~Barrel() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP4: 弾が当たったときに呼ぶ。樽を壊す(消す)
		void Break();

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置と大きさを設定する
		void SetupTransform();

		// 衝突判定を用意する
		void SetupCollision();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;
	};
}
// end namespace basecross
