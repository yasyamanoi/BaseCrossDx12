/*!
@file Foo.h
@brief ゲームオブジェクト派生クラスのテンプレ
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	class Foo : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		Foo(const std::shared_ptr<Stage>& stage);
		~Foo() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;
	};
}
// end namespace basecross
