/*!
@file FallZone.h
@brief 床の下の、落ちた物を片付ける領域
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"

namespace basecross
{
	class FallZone : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		// 領域の中心の位置と大きさ(単位はm)を受け取る
		FallZone(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& scale);
		~FallZone() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// 何かがこの領域に入った瞬間に、ライブラリ(物理)が呼んでくれる関数。
		// 入ってきた物が、片付けてよい物(タグが付いた物)なら、ステージから外す
		void OnTriggerEnter(const PhysicsTrigger& trigger) override;

	private:
		// 位置と大きさを設定する
		void SetupTransform();

		// 物理のボディ(トリガー)を用意する
		void SetupCollision();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;
		Vec3 m_startScale;
	};
}
// end namespace basecross
