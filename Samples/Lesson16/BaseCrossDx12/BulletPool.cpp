/*!
@file BulletPool.cpp
@brief 弾のプール(あらかじめ作っておいた弾を、使い回すための入れ物) 実体
*/

#include "stdafx.h"
#include "BulletPool.h"
// 弾を作って、撃つので読み込む
#include "Bullet.h"
// STEP4: std::find_if、std::count_if を使う
#include <algorithm>

namespace basecross
{
	// 弾を count 個作る
	void BulletPool::Create(const std::shared_ptr<Stage>& stage, const std::shared_ptr<GameObject>& owner, int count)
	{
		// 入れる数が決まっているので、先に場所を確保しておく(入れるたびに引っ越しをしないため)
		m_bullets.reserve(static_cast<size_t>(count));
		for (int index = 0; index < count; ++index)
		{
			m_bullets.push_back(stage->AddGameObject<Bullet>(owner));
		}
	}

	// 空いている弾を探して撃つ
	bool BulletPool::Fire(const Vec3& position, const Vec3& direction)
	{
		// STEP4: 範囲 for で書いていた「先頭から順に見て、条件に合う最初の物を探す」は、std::find_if が1行でしてくれる。
		// 3つ目の [](...) { ... } がラムダ式で、「弾を1つ受け取って、空きなら true を返す」という名前の無い小さな関数。
		// 見つかれば、その場所(iterator)を返し、見つからなければ m_bullets.end() を返す
		const auto freeBullet = std::find_if(m_bullets.begin(), m_bullets.end(),
			[](const std::shared_ptr<Bullet>& bullet)
			{
				return !bullet->IsActive();
			});

		// 見つからなかったとき(全部使用中)は、end() と同じ。end() の先は何も無いので、使う前に必ず確かめる。
		if (freeBullet == m_bullets.end())
		{
			return false;
		}

		// iterator は、ポインタのように * で中身(shared_ptr<Bullet>)を取り出す
		(*freeBullet)->Launch(position, direction);
		return true;
	}

	// STEP4: 使用中の弾を数える
	int BulletPool::GetActiveCount() const
	{
		// std::count_if は、条件に合う物の数を返す。型が大きい整数なので、int に直す
		const auto activeCount = std::count_if(m_bullets.begin(), m_bullets.end(),
			[](const std::shared_ptr<Bullet>& bullet)
			{
				return bullet->IsActive();
			});
		return static_cast<int>(activeCount);
	}

	// STEP4: 作った弾の数を返す
	int BulletPool::GetCount() const
	{
		return static_cast<int>(m_bullets.size());
	}

}
// end namespace basecross
