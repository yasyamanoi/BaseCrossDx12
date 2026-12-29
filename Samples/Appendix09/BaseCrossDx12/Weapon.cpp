/*!
@file Weapon.cpp
@brief 武器(床に刺さっていて、拾われると手に持たれる) 実体
*/

#include "stdafx.h"
#include "Weapon.h"
// テクスチャとモデルのキー
#include "ResourceKeys.h"

namespace basecross
{
	// 武器ごとに違う値は、WeaponData に移した。ここに残すのは、どの武器にも共通の値だけ。
	// STEP3: 床に刺すときの傾き(度)。剣先が真下を向く 180 度から、この角度だけ引く。まっすぐ立てるより、突き刺した物に見える
	constexpr float StickTiltDegrees = 12.0f;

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
		// STEP3: 床の武器は動かない。持たれている間は Animator が動かすので、ここですることは無い。
		// OnUpdate は土台の純粋仮想関数なので、空でも書く
	}

	// 手に持たれたかどうかを設定する
	void Weapon::SetHeld(bool isHeld)
	{
		m_isHeld = isHeld;
	}

	// STEP5: 手に持たれているかを返す
	bool Weapon::IsHeld() const
	{
		return m_isHeld;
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

	// 剣閃の色を返す
	Vec3 Weapon::GetTrailColor() const
	{
		return m_data.trailColor;
	}

	// 剣閃が残る秒数を返す
	float Weapon::GetTrailSeconds() const
	{
		return m_data.trailSeconds;
	}

	// STEP4: 魔法陣の角の数を返す
	int Weapon::GetCircleSides() const
	{
		return m_data.circleSides;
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
		// 持たれていない扱いに戻す
		m_isHeld = false;
		// STEP3: 最初に床へ置いたときと同じように刺す。大きさは、持たれている間も変わっていない
		PlaceOnFloor(floorPosition);
	}

	// STEP3: 床の点に刺す
	void Weapon::PlaceOnFloor(const Vec3& floorPosition)
	{
		m_floorPosition = floorPosition;
		// モデルは Y 軸の + が剣先。X 軸まわりに 180 度回すと剣先が真下を向くので、そこから傾きのぶんを引く
		const float degrees = 180.0f - StickTiltDegrees;
		// 回したあとの剣先の向き(長さ1)。X 軸まわりに回すと、(0, 1, 0) は (0, cos, sin) になる
		const float radians = XMConvertToRadians(degrees);
		const Vec3 tipDirection(0.0f, std::cos(radians), std::sin(radians));
		// 刃が床の面を通る点は、モデルの原点から剣先の向きへ「剣先までの長さ - 刺さる深さ」進んだ所。
		// そこが床の点に重なるように、原点の位置を決める。傾けるので、原点は床の点の真上から水平にずれる
		const float originToFloor = m_data.tipModelY * m_data.scale - m_data.stickDepth;
		SetPosition(floorPosition - tipDirection * originToFloor);
		SetEulerDegrees(Vec3(degrees, 0.0f, 0.0f));
	}

	// 床に刺さっている武器の、床の点を返す
	Vec3 Weapon::GetFloorPosition() const
	{
		// STEP3: Transform の位置は床の点の真上ではないので、刺したときに覚えた点を返す
		return m_floorPosition;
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
		SetScale(Vec3(m_data.scale, m_data.scale, m_data.scale));
		// STEP3: 受け取った位置は床の点。そこに刺す
		PlaceOnFloor(m_startPosition);
	}

}
// end namespace basecross
