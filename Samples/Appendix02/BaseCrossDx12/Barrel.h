/*!
@file Barrel.h
@brief 樽(剣で壊せる物)
*/


#pragma once
#include "stdafx.h"
// STEP3: 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"

namespace basecross
{
	class Barrel : public GameObjectEx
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

		// STEP3: 樽の真ん中の位置(単位はm)を返す。底の位置(GetPosition)ではなく、剣先との距離を測るときの基準にする
		Vec3 GetCenterPosition() const;

		// STEP3: 壊れたときに呼ぶ。STEP4: 見えなくするだけをやめて、ステージから外す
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
