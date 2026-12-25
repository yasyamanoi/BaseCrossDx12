/*!
@file ArrowBoard.h
@brief 矢印の看板
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"

namespace basecross
{
	// STEP1: 自分で頂点を並べて作った形を、ステージに立てる。
	// 形(メッシュ)は Scene が作って登録してあり、このクラスはキーで指定して描くだけ
	class ArrowBoard : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		// 置く位置(看板の真ん中。単位はm)を受け取る
		ArrowBoard(const std::shared_ptr<Stage>& stage, const Vec3& position);
		~ArrowBoard() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

	private:
		// STEP2: 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置を設定する
		void SetupTransform();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;
	};
}
// end namespace basecross
