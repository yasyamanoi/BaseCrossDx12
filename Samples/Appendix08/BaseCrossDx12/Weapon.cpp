/*!
@file Weapon.cpp
@brief 武器(床に落ちていて、拾われると手に持たれる) 実体
*/

#include "stdafx.h"
#include "Weapon.h"
// テクスチャとモデルのキー
#include "ResourceKeys.h"

namespace basecross
{
	// 武器ごとに違う値は、WeaponData に移した。ここに残すのは、どの武器にも共通の値だけ。
	// 床に寝かせるために、X軸まわりに回す角度(度)。モデルのままだと刃が上を向いて立つので、刃が横を向くよう90度倒す
	constexpr float LyingDegrees = 90.0f;
	// 床の上で回る速さ(度/秒)
	constexpr float SpinDegreesPerSecond = 60.0f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	Weapon::Weapon(const std::shared_ptr<Stage>& stage, const Vec3& position, const WeaponData& data, const WeaponStyle& style) :
		GameObjectEx(stage),
		m_startPosition(position),
		m_data(data),
		m_style(style)
	{
	}

	// 初期化処理
	void Weapon::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
		SetupGroup();
	}

	// 更新処理
	void Weapon::OnUpdate(double delta)
	{
		// 持たれている間は、Animator が位置と向きを毎フレーム上書きするので、ここでは何もしない
		if (m_isHeld)
		{
			return;
		}

		// 床の上では、ゆっくり回る。360 度を超えたら 0 に戻して、値が大きくなり続けないようにする
		m_spinDegrees += SpinDegreesPerSecond * ToSeconds(delta);
		if (m_spinDegrees >= 360.0f)
		{
			m_spinDegrees -= 360.0f;
		}
		// 寝かせた向きのまま、世界の上向きの軸(Y軸)まわりに回す。X軸・Y軸・Z軸の3つを渡すと、Y軸の回転は最後に掛かる
		SetEulerDegrees(Vec3(LyingDegrees, m_spinDegrees, 0.0f));
	}

	// 手に持たれたかどうかを設定する
	void Weapon::SetHeld(bool isHeld)
	{
		m_isHeld = isHeld;
	}

	// 武器種の値を返す
	const WeaponStyle& Weapon::GetStyle() const
	{
		return m_style;
	}

	// 当たりの余裕を返す
	float Weapon::GetHitMargin() const
	{
		return m_data.hitMargin;
	}

	// STEP7: 剣閃の色を返す
	Vec3 Weapon::GetTrailColor() const
	{
		return m_data.trailColor;
	}

	// STEP7: 剣閃が残る秒数を返す
	float Weapon::GetTrailSeconds() const
	{
		return m_data.trailSeconds;
	}

	// 剣先の今の位置を返す
	Vec3 Weapon::GetTipPosition() const
	{
		return GetBladePoint(m_data.tipModelY);
	}

	// 刃の付け根の今の位置を返す
	Vec3 Weapon::GetBladeBasePosition() const
	{
		return GetBladePoint(m_data.bladeBaseModelY);
	}

	// モデルの Y 軸の上の点の、今の位置を返す
	Vec3 Weapon::GetBladePoint(float modelY) const
	{
		// モデルの座標での点を、世界の行列(位置・向き・大きさをまとめた行列)で変換する。
		// 手に持たれている間は、Animator が毎フレーム書き換える位置と向きが、この行列に入る
		const Mat4x4& world = m_transform->GetWorldMatrix();
		return Vec3(XMVector3TransformCoord(XMVectorSet(0.0f, modelY, 0.0f, 1.0f), (XMMATRIX)world));
	}

	// 手のボーンに取り付けるときの、ボーンからの相対の行列を作る
	Mat4x4 Weapon::GetGripOffset() const
	{
		Quat rotation;
		rotation.rotationRollPitchYawFromVector(Vec3(
			XMConvertToRadians(m_data.gripRotationDegrees.x),
			XMConvertToRadians(m_data.gripRotationDegrees.y),
			XMConvertToRadians(m_data.gripRotationDegrees.z)));
		Mat4x4 offset;
		// 大きさは 1 倍(取り付けるときに、ボーンの大きさは引き継がない設定にしている)
		offset.affineTransformation(Vec3(1.0f, 1.0f, 1.0f), Vec3(0.0f, 0.0f, 0.0f), rotation, m_data.gripPosition);
		return offset;
	}

	// 床に置く
	void Weapon::PutDown(const Vec3& floorPosition)
	{
		// 持たれていない扱いに戻す。OnUpdate が、また回し始める
		m_isHeld = false;
		// 回る角度は 0 から数え直す。手の中の向きは、床の上の向きとは関係が無い
		m_spinDegrees = 0.0f;
		// 最初に床へ置いたときと同じ形にする(厚みの半分だけ上げて、寝かせる)。大きさは、持たれている間も変わっていない
		SetPosition(floorPosition + Vec3(0.0f, m_data.restHeight, 0.0f));
		SetEulerDegrees(Vec3(LyingDegrees, 0.0f, 0.0f));
	}

	// 床に置いてある武器の、真下の床の点を返す
	Vec3 Weapon::GetFloorPosition() const
	{
		// PutDown と SetupTransform で、床の点から restHeight だけ上げて置いたので、同じだけ下げる
		return GetPosition() - Vec3(0.0f, m_data.restHeight, 0.0f);
	}

	// 拾える武器のグループに、自分を入れる
	void Weapon::SetupGroup()
	{
		// グループはステージが名前を付けて持っている。false を渡すと、まだ無いときに例外にならず、nullptr が返る。
		// グループが無ければ、最初の1本が作る(同じ名前で2つ作ると例外になるので、作る前に必ず探す)
		const std::shared_ptr<Stage> stage = GetStage();
		std::shared_ptr<GameObjectGroup> group = stage->GetSharedObjectGroup(SharedKey::Weapons, false);
		if (!group)
		{
			group = stage->CreateSharedObjectGroup(SharedKey::Weapons);
		}
		// グループは weak_ptr で覚えるので、武器の寿命は延びない(持ち主は、ステージの一覧のまま)。
		// 自分を shared_ptr にした物は GetThis で得る
		group->IntoGroup(GetThis<Weapon>());
	}

	// 影(シャドウマップ)を用意する
	void Weapon::SetupShadow()
	{
		// 影の形に使うメッシュは、モデルが持っている。武器は自分では動かない(動かされる)ので、静的な影でよい
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(m_data.modelFile);
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(model->GetMesh());
	}

	// 見た目(描画コンポーネント)を用意する
	void Weapon::SetupDraw()
	{
		// 武器はボーンを持たない静的な形なので、静的な描画コンポーネントにモデルのメッシュを渡す
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(m_data.modelFile);
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(model->GetMesh());
		// モデルを読むときに模様は読まなかったので、Scene に登録した模様をここで貼る
		draw->SetBaseTexture(TextureKey::Weapons);
		draw->SetOwnShadowActive(true);
	}

	// 最初の位置と大きさを設定する
	void Weapon::SetupTransform()
	{
		// 受け取った位置は床の点。武器の中心は、厚みの半分だけ上げる
		SetPosition(m_startPosition + Vec3(0.0f, m_data.restHeight, 0.0f));
		SetScale(Vec3(m_data.scale, m_data.scale, m_data.scale));
		SetEulerDegrees(Vec3(LyingDegrees, 0.0f, 0.0f));
	}

}
// end namespace basecross
