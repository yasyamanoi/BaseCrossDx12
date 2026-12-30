/*!
@file Barrel.h
@brief 樽(剣で壊せる物)
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// 剣で叩かれる物の共通の窓口
#include "Hittable.h"

namespace basecross
{
	// 剣で叩かれる物なので、Hittable も継承する(親が2つになる。Hittable は関数だけの窓口)
	class Barrel : public GameObjectEx, public Hittable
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

		// 樽は、いつでも叩かれる
		bool CanBeHit() const override;

		// 樽の真ん中の位置(単位はm)を返す。底の位置(GetPosition)ではなく、剣先との距離を測るときの基準にする
		Vec3 GetHitCenter() const override;

		// 樽の大きさを表す半径(単位はm)を返す
		float GetHitRadius() const override;

		// STEP7: 真ん中から direction の向きに、表面の外に出るまでの距離(m)を返す
		float GetSurfaceDistance(const Vec3& direction) const override;

		// 剣で叩かれたときに呼ぶ。1回目は樽を押し飛ばし、2回目は壊す。
		// direction は、叩いた側から樽へ向かう水平の向き(長さ1。0でもよい)。飛ぶ向きは、これに上向きの成分を足して決まる
		void TakeHit(const Vec3& direction) override;

	private:
		// 壊れたときの処理。ステージから外して消す。叩かれた2回目に、TakeHit が呼ぶ
		void Break();

		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置と大きさを設定する
		void SetupTransform();

		// 物理のボディを用意する
		void SetupCollision();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// すでに1回叩かれて、飛ばされたとき true。次に叩かれたときは壊れる
		bool m_isLaunched = false;
	};
}
// end namespace basecross
