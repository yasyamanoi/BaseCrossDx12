/*!
@file Box.h
@brief 箱のオブジェクト
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	class Box : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		Box(const std::shared_ptr<Stage>& stage);
		~Box() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

	private:
		// STEP4: 見た目(描画コンポーネント)を用意する
		void SetupDraw();
	};
}
// end namespace basecross
