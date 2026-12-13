/*!
@file Foo.cpp
@brief GameObject派生クラスのテンプレ
*/

#include "stdafx.h"
#include "Foo.h"

namespace basecross
{
	// コンストラクタ
	Foo::Foo(const std::shared_ptr<Stage>& stage) :
		GameObject(stage)
	{
	}

	// 初期化処理
	void Foo::OnCreate()
	{

	}

	// 更新処理
	void Foo::OnUpdate(double delta)
	{

	}

}
// end namespace basecross
