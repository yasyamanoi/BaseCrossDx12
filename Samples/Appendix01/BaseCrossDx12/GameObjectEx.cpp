/*!
@file GameObjectEx.cpp
@brief すべてのゲームオブジェクトの共通の土台クラス 実体
*/

#include "stdafx.h"
#include "GameObjectEx.h"

namespace basecross
{
	// STEP1: コンストラクタ
	GameObjectEx::GameObjectEx(const std::shared_ptr<Stage>& stage) :
		GameObject(stage)
	{
	}

	// STEP1: 生成の直前の処理
	void GameObjectEx::OnPreCreate()
	{
		// 先に親を呼ぶ。親の OnPreCreate が Transform を足すので、呼ばないと、足されていない Transform を探すことになる
		// (実測: 「コンポーネントが見つかりません」のエラーが出て、ステージが作れない)。
		// 覚えるのは OnCreate ではなく、ここ。OnCreate は派生クラスが上書きするので、土台の OnCreate は、派生クラスが呼ばないと動かない
		// (実測: 派生クラスの OnCreate の最後で呼ぶと、ステージを作る途中で落ちた)
		GameObject::OnPreCreate();
		// 足された Transform を覚える
		m_transform = GetComponent<Transform>();
	}

	// STEP2: 位置を返す
	Vec3 GameObjectEx::GetPosition() const
	{
		return m_transform->GetPosition();
	}

	// STEP2: 位置を設定する
	void GameObjectEx::SetPosition(const Vec3& position)
	{
		m_transform->SetPosition(position);
	}

	// STEP2: 大きさを返す
	Vec3 GameObjectEx::GetScale() const
	{
		return m_transform->GetScale();
	}

	// STEP2: 大きさを設定する
	void GameObjectEx::SetScale(const Vec3& scale)
	{
		m_transform->SetScale(scale);
	}

	// STEP2: 3軸の向きを、度で返す
	Vec3 GameObjectEx::GetEulerDegrees() const
	{
		// Transform::GetRotation は、回転を表すベクトルを長さ1にそろえて返すので、角度が分からなくなる
		// (実測: Y軸まわり 30度で (0, 1, 0)、90度で (0, 0.447, 0.894))。向きの角度には使えない。
		// 回転は Quat(クォータニオン)で持っているので、toRotVec で3軸の角度(ラジアン)にして、度にする。
		// 同じ向きでも、渡した値と同じ組が返るとは限らない(実測: (180, 0, 0) を渡すと (0, 180, 180) が返る。(0, 450, 0) を渡すと、ほぼ (0, 90, 0) が返る)。
		// X軸が 90度か -90度のときは、Y軸とZ軸を区別できないので、Z軸が 0 で返る(実測: (90, 30, 40) を渡すと (90, -10, 0) が返る)
		const Vec3 radians = m_transform->GetQuaternion().toRotVec();
		return Vec3(XMConvertToDegrees(radians.x), XMConvertToDegrees(radians.y), XMConvertToDegrees(radians.z));
	}

	// STEP2: 3軸の向きを、度で設定する
	void GameObjectEx::SetEulerDegrees(const Vec3& degrees)
	{
		// SetRotation は角度をラジアンで受け取るので、度から変換する
		m_transform->SetRotation(Vec3(XMConvertToRadians(degrees.x), XMConvertToRadians(degrees.y), XMConvertToRadians(degrees.z)));
	}

	// STEP2: Y軸まわりの向きを、度で返す
	float GameObjectEx::GetYawDegrees() const
	{
		// X軸やZ軸にも回してある物でも、Y軸の角度だけが返る
		return GetEulerDegrees().y;
	}

	// STEP2: Y軸まわりの向きを、度で設定する
	void GameObjectEx::SetYawDegrees(float degrees)
	{
		// 今の向きを読んで、Y軸だけを入れ替えて、設定し直す。X軸とZ軸の向きは残る
		Vec3 euler = GetEulerDegrees();
		euler.y = degrees;
		SetEulerDegrees(euler);
	}

	// STEP3: 自分をステージから外す
	void GameObjectEx::Destroy()
	{
		GetStage()->RemoveGameObject(GetThis<GameObject>());
	}

	// STEP3: 経過時間を float の秒にして返す
	float GameObjectEx::ToSeconds(double delta)
	{
		return static_cast<float>(delta);
	}

}
// end namespace basecross
