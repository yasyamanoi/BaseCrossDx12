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
		// STEP4: 位置・大きさ・向き(Y軸まわりの角度。単位は度)を受け取る
		Box(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& scale, float rotationYDegrees);
		~Box() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

	private:
		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// STEP2: 位置・大きさ・向きを設定する
		void SetupTransform();

		// STEP4: 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;
		Vec3 m_startScale;
		float m_startRotationYDegrees;
	};
}
// end namespace basecross
