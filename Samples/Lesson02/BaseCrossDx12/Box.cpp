/*!
@file Box.cpp
@brief 箱のオブジェクト 実体
*/

#include "stdafx.h"
#include "Box.h"

namespace basecross
{
	// コンストラクタ
	Box::Box(const std::shared_ptr<Stage>& stage) :
		GameObject(stage)
	{
	}

	// 初期化処理
	void Box::OnCreate()
	{
		SetupDraw();
	}

	// 更新処理
	void Box::OnUpdate(double delta)
	{

	}

	// STEP4: 見た目(描画コンポーネント)を用意する
	void Box::SetupDraw()
	{
		// STEP3: 描画コンポーネントを付けて、立方体のメッシュを指定する
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(L"DEFAULT_CUBE");
	}

}
// end namespace basecross
