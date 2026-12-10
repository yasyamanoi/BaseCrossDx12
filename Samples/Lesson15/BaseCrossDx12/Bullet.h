/*!
@file Bullet.h
@brief 弾のオブジェクト
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// STEP4: 当たった相手を調べる関数の戻り値に使う。詳しい中身は Bullet.cpp で読み込む
	class Barrel;

	class Bullet : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 最初の位置(単位はm)と、飛んでいく向き(長さ1)と、撃った者を受け取る
		Bullet(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& direction, const std::shared_ptr<GameObject>& owner);
		~Bullet() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP3: 他の物にぶつかった最初のフレームに、ライブラリ(衝突判定)が呼んでくれる関数
		void OnCollisionEnter(const CollisionPair& pair) override;

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 最初の位置と大きさを設定する
		void SetupTransform();

		// STEP3: 衝突判定を用意する
		void SetupCollision();

		// STEP4: 当たった相手が樽ならその樽を返す。樽でなければ nullptr を返す
		std::shared_ptr<Barrel> GetBarrel(const CollisionPair& pair) const;

		// STEP2: 自分を消してほしいと、ステージに頼む。消えるのは次のフレームの最初
		void Vanish();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;
		// 飛んでいく向き(長さ1)。変わらないが、毎フレーム使うので覚えておく
		Vec3 m_direction;
		// STEP3: 撃った者。弾は撃った者の「持ち主」ではなく、見ているだけなので weak_ptr にする
		// (持ち主はステージの一覧。弾が持つと、撃った者が消えても弾が生かし続けてしまう)
		std::weak_ptr<GameObject> m_owner;
		// STEP2: 消えるまでの残りの時間(単位は秒)。毎フレーム減っていくのでメンバ変数にする
		float m_remainingSeconds = 0.0f;
	};
}
// end namespace basecross
