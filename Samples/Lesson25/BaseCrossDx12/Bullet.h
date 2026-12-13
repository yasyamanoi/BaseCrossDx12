/*!
@file Bullet.h
@brief 弾のオブジェクト
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// 当たった相手を調べる関数の戻り値に使う。詳しい中身は Bullet.cpp で読み込む
	class Barrel;
	// STEP3: 当たった相手を調べる関数の戻り値に使う。詳しい中身は Bullet.cpp で読み込む
	class Enemy;

	class Bullet : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 撃った者を受け取る。位置と向きは、撃つとき(Launch)に受け取る
		Bullet(const std::shared_ptr<Stage>& stage, const std::shared_ptr<GameObject>& owner);
		~Bullet() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// 毎フレーム、全部の OnUpdate と衝突判定が終わったあとに呼ばれる関数。ここで弾をカメラのほうへ向ける
		void OnUpdate2(double delta) override;

		// 他の物にぶつかった最初のフレームに、ライブラリ(衝突判定)が呼んでくれる関数
		void OnCollisionEnter(const CollisionPair& pair) override;

		// 撃つ。止めていた弾を、位置(m)と向き(長さ1)を決めて、動かし始める
		void Launch(const Vec3& position, const Vec3& direction);

		// 撃たれて飛んでいる最中(使用中)なら true、止めて隠している(空き)なら false を返す
		bool IsActive() const;

	private:
		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 大きさを設定する
		void SetupTransform();

		// 衝突判定を用意する
		void SetupCollision();

		// 当たった相手が樽ならその樽を返す。樽でなければ nullptr を返す
		std::shared_ptr<Barrel> GetBarrel(const CollisionPair& pair) const;

		// STEP3: 当たった相手が敵ならその敵を返す。敵でなければ nullptr を返す
		std::shared_ptr<Enemy> GetEnemy(const CollisionPair& pair) const;

		// 弾を戻す。止めて、隠す。弾は消えずにステージの一覧に残り、次の Launch でまた使う
		void Recall();

		// 使用中か空きかを切り替える。更新・描画・m_isActive をそろえて切り替える
		void SetActive(bool isActive);

		// 撃った者。弾は撃った者の「持ち主」ではなく、見ているだけなので weak_ptr にする
		// (持ち主はステージの一覧。弾が持つと、撃った者が消えても弾が生かし続けてしまう)
		std::weak_ptr<GameObject> m_owner;
		// 飛んでいく向き(長さ1)。Launch で決まる。変わらないが、毎フレーム使うので覚えておく
		Vec3 m_direction = Vec3(0.0f, 0.0f, 0.0f);
		// 戻るまでの残りの時間(単位は秒)。毎フレーム減っていくのでメンバ変数にする。Launch で寿命に戻す
		float m_remainingSeconds = 0.0f;
		// 使用中(撃たれて飛んでいる)なら true。作った直後は空き
		bool m_isActive = false;

		// 今の向き(x がピッチ、y がヨー、z がロール。ラジアン)。Transform から読み戻すことはできないので、自分で覚える(Player の m_yawRadians と同じ理由)
		Vec3 m_rotationRadians = Vec3(0.0f, 0.0f, 0.0f);

		// Transform と描画のコンポーネント。毎フレーム使うので、作ったときに1回だけ覚える(Player の m_transform と同じ考え方。GetComponent は呼ぶたびにコンポーネントを探すため)。
		// 覚えるのは AddComponent / GetComponent のあと(SetupTransform と SetupDraw の中)
		std::shared_ptr<Transform> m_transform;
		std::shared_ptr<PCTStaticDraw> m_draw;
	};
}
// end namespace basecross
