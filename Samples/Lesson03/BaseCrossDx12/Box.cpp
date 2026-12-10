/*!
@file Box.cpp
@brief 箱のオブジェクト 実体
*/

#include "stdafx.h"
#include "Box.h"

namespace basecross
{
	// コンストラクタ
	// STEP4: 受け取った値を、初期化子リストでメンバ変数に入れる
	Box::Box(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& scale, float rotationYDegrees) :
		GameObject(stage),
		m_startPosition(position),
		m_startScale(scale),
		m_startRotationYDegrees(rotationYDegrees)
	{
	}

	// 初期化処理
	void Box::OnCreate()
	{
		SetupDraw();
		SetupTransform();
	}

	// 更新処理
	void Box::OnUpdate(double delta)
	{

	}

	// 見た目(描画コンポーネント)を用意する
	void Box::SetupDraw()
	{
		// 描画コンポーネントを付けて、立方体のメッシュを指定する
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(L"DEFAULT_CUBE");
	}

	// STEP2: 位置・大きさ・向きを設定する
	void Box::SetupTransform()
	{
		auto transform = GetComponent<Transform>();
		transform->SetPosition(m_startPosition);
		// STEP3: 大きさと向きも設定する
		transform->SetScale(m_startScale);
		// SetRotation は角度をラジアンで受け取るので、度から変換する
		transform->SetRotation(Vec3(0.0f, XMConvertToRadians(m_startRotationYDegrees), 0.0f));
	}

}
// end namespace basecross
