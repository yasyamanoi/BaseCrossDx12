/*!
@file Barrel.h
@brief 樽のオブジェクト
*/


#pragma once
#include "stdafx.h"
// HpGauge をメンバ変数の型に使うので、ヘッダで読み込む
#include "HpGauge.h"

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

		// 弾が当たったときに呼ぶ。damage だけ体力を減らし、ゲージに伝える。体力が 0 になったら壊す
		void Damage(int damage);

		// STEP4: 壊れていれば true を返す(体力が 0 になっている)
		bool IsBroken() const;

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置と大きさを設定する
		void SetupTransform();

		// 衝突判定を用意する
		void SetupCollision();

		// 樽の上に、体力ゲージを用意する
		void SetupGauge();

		// 樽を壊す(消す)。ゲージも一緒に消す。体力が 0 になったときに Damage が呼ぶ
		void Break();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// 体力(点)。最大の体力で始まり、弾が当たるたびに減る。0 になったら壊れる
		int m_hitPoints;

		// 樽の上に出す体力ゲージ(2枚の板)。板はステージに作ってもらう物なので、作るのは OnCreate の中(SetupGauge)にする。
		// コンストラクタの時点では、まだステージの一覧に入っていない。
		// 樽だけが使い、寿命も樽と同じなので、ポインタではなく、そのまま持つ(Player の m_bulletPool と同じ)
		HpGauge m_hpGauge;
	};
}
// end namespace basecross
