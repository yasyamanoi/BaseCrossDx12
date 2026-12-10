/*!
@file BulletPool.h
@brief 弾のプール(あらかじめ作っておいた弾を、使い回すための入れ物)
*/


#pragma once
#include "stdafx.h"
// 弾を並べて持つので、vector を使う
#include <vector>

namespace basecross
{
	// 弾の型。詳しい中身は BulletPool.cpp で読み込む
	class Bullet;

	// 弾をあらかじめまとめて作っておき、撃つときに空いている弾を使い回す入れ物(オブジェクトプール)。
	// GameObject ではない普通のクラスで、Player が持つ。
	// メンバ変数は、最初は空の vector だけで、コンストラクタで決めることは無いので、コンストラクタは書かない
	class BulletPool
	{
	public :
		// 弾を count 個、ステージに作る。撃った者(owner)は、作るときに全部の弾に教える
		void Create(const std::shared_ptr<Stage>& stage, const std::shared_ptr<GameObject>& owner, int count);

		// 空いている弾を1つ探して、位置(m)と向き(長さ1)を決めて撃つ。撃てたら true、全部使用中で撃てなければ false を返す
		bool Fire(const Vec3& position, const Vec3& direction);

		// STEP4: 使用中の弾の数(個)を返す
		int GetActiveCount() const;

		// STEP4: 作った弾の数(個)を返す
		int GetCount() const;

	private:
		// 作った弾。弾は削除しないので、寿命はステージと同じ。ステージの一覧とは別に、プールも shared_ptr で持つ。
		// 見ているだけなら weak_ptr(第15回)だが、プールは弾を使い回す持ち主の1人なので、shared_ptr にする
		std::vector<std::shared_ptr<Bullet>> m_bullets;
	};
}
// end namespace basecross
