/*!
@file FallZone.cpp
@brief 床の下の、落ちた物を片付ける領域 実体
*/

#include "stdafx.h"
#include "FallZone.h"
// 片付けてよい物の印(タグ)の名前
#include "ResourceKeys.h"

namespace basecross
{
	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	FallZone::FallZone(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& scale) :
		GameObjectEx(stage),
		m_startPosition(position),
		m_startScale(scale)
	{
	}

	// 初期化処理
	void FallZone::OnCreate()
	{
		SetupTransform();
		SetupCollision();
	}

	// 更新処理
	void FallZone::OnUpdate(double delta)
	{
		// 領域は動かず、見た目も無い(描画のコンポーネントを付けないので、画面には何も出ない)。毎フレームすることは無い
	}

	// 何かが領域に入った瞬間の処理
	void FallZone::OnTriggerEnter(const PhysicsTrigger& trigger)
	{
		// 入ってきた相手は、騎士かもしれない(騎士も、床の外へ落ちると、この領域を通る)。
		// 騎士は、Player が FallLimitY で最初の位置に戻すので、ここでは消さない。
		// 片付けてよい物かどうかは、タグで見分ける。タグの付いていない物(騎士・球)は、何もしない
		if (!trigger.other->FindTag(TagKey::RemoveOnFall))
		{
			return;
		}

		// ステージから外す。外れるのは次のフレームの初めで、そのとき物理のボディも世界から外れる。
		// 通知を配っている途中でも、安全に外せる(物理の更新が終わったあとに、通知が配られるため)
		GetStage()->RemoveGameObject(trigger.other);
	}

	// 位置と大きさを設定する
	void FallZone::SetupTransform()
	{
		SetPosition(m_startPosition);
		SetScale(m_startScale);
	}

	// 物理のボディ(トリガー)を用意する
	void FallZone::SetupCollision()
	{
		// 動かない領域なので Static のボディにする。シェイプは、Transform の大きさの直方体
		auto body = AddComponent<PhysicsBody>(PhysicsBodyType::Static);
		// トリガーにする。トリガーは、ぶつかって止めたり押し返したりはせず、入った・出たことだけを知らせる。
		// 指定を忘れると、ふつうの Static の箱になり、落ちた物が見えない床に乗って止まる
		body->SetTrigger(true);
	}

}
// end namespace basecross
