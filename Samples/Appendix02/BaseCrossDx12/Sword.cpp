/*!
@file Sword.cpp
@brief 剣(床に落ちていて、拾われると手に持たれる) 実体
*/

#include "stdafx.h"
#include "Sword.h"
// テクスチャとモデルのキー
#include "ResourceKeys.h"

namespace basecross
{
	// STEP1: sword_B.fbx は、読み込んだままだと柄尻から刃先までが約 179(柄尻から刃先の向きは、モデルの Y 軸)ある。
	// 100分の1に縮めて、長さを約 1.8m にする倍率(倍率なので単位は無い)
	constexpr float SwordScale = 0.01f;
	// STEP1: 床に寝かせるために、X軸まわりに回す角度(度)。モデルのままだと刃が上を向いて立つので、刃が横を向くよう90度倒す
	constexpr float LyingDegrees = 90.0f;
	// STEP1: 床に置いたとき、剣の中心を床から浮かせる高さ(m)。剣の厚み(約 0.12m)の半分で、床にめり込まず、浮きもしない
	constexpr float SwordRestHeight = 0.06f;
	// STEP3: 剣先の位置。剣のモデルの Y 軸の先(モデルの座標で約 142。0.01 倍される前の値)
	constexpr float TipModelY = 141.98f;
	// STEP3: 刃の付け根の位置。鍔(柄と刃のあいだに横へ張り出した部分。X に ±30 ほど出ている)の上の端の、モデルの Y の値。
	// 測り方は剣先と同じで、モデルの頂点の Y を調べた。鍔の頂点は Y=8 ほどから 23.43 までにあり、そのすぐ上から刃が始まる。
	// 付け根から剣先までは、モデルの座標で約 118.5(0.01 倍して約 1.19m)
	constexpr float BladeBaseModelY = 23.43f;
	// STEP1: 床の上で回る速さ(度/秒)
	constexpr float SpinDegreesPerSecond = 60.0f;
	// STEP1: 剣を手に持たせるときの、手のボーンからの位置(m。ボーンの向きに沿った軸で測る)と向き(度。X・Y・Z軸まわり)。
	// 何も補正しないと、剣のモデルの原点(柄の先のほう。柄尻までは 0.37m、刃先までは 1.42m)がボーンの位置に付く。
	// 手のボーンの Y 軸は、剣の長い向き(Y 軸)と同じ向きなので、向きは補正しない。柄の真ん中あたり(原点の 0.08m 後ろ)を手に合わせるため、ボーンの Y 軸に沿って 0.08m ずらす。
	// この値はモデルの形で決まるので、Player ではなく剣が持つ(どのボーンで持つかは、Player が決める)
	const Vec3 SwordGripPosition(0.0f, 0.08f, 0.0f);
	const Vec3 SwordGripRotationDegrees(0.0f, 0.0f, 0.0f);

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	Sword::Sword(const std::shared_ptr<Stage>& stage, const Vec3& position) :
		GameObjectEx(stage),
		m_startPosition(position)
	{
	}

	// 初期化処理
	void Sword::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
		SetupGroup();
	}

	// 更新処理
	void Sword::OnUpdate(double delta)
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

	// STEP1: 手に持たれたかどうかを設定する
	void Sword::SetHeld(bool isHeld)
	{
		m_isHeld = isHeld;
	}

	// STEP3: 剣先の今の位置を返す
	Vec3 Sword::GetTipPosition() const
	{
		return GetBladePoint(TipModelY);
	}

	// STEP3: 刃の付け根の今の位置を返す
	Vec3 Sword::GetBladeBasePosition() const
	{
		return GetBladePoint(BladeBaseModelY);
	}

	// STEP3: モデルの Y 軸の上の点の、今の位置を返す
	Vec3 Sword::GetBladePoint(float modelY) const
	{
		// モデルの座標での点を、世界の行列(位置・向き・大きさをまとめた行列)で変換する。
		// 手に持たれている間は、Animator が毎フレーム書き換える位置と向きが、この行列に入る
		const Mat4x4& world = m_transform->GetWorldMatrix();
		return Vec3(XMVector3TransformCoord(XMVectorSet(0.0f, modelY, 0.0f, 1.0f), (XMMATRIX)world));
	}

	// STEP1: 手のボーンに取り付けるときの、ボーンからの相対の行列を作る
	Mat4x4 Sword::GetGripOffset() const
	{
		Quat rotation;
		rotation.rotationRollPitchYawFromVector(Vec3(
			XMConvertToRadians(SwordGripRotationDegrees.x),
			XMConvertToRadians(SwordGripRotationDegrees.y),
			XMConvertToRadians(SwordGripRotationDegrees.z)));
		Mat4x4 offset;
		// 大きさは 1 倍(取り付けるときに、ボーンの大きさは引き継がない設定にしている)
		offset.affineTransformation(Vec3(1.0f, 1.0f, 1.0f), Vec3(0.0f, 0.0f, 0.0f), rotation, SwordGripPosition);
		return offset;
	}

	// STEP1: 床に置く
	void Sword::PutDown(const Vec3& floorPosition)
	{
		// 持たれていない扱いに戻す。OnUpdate が、また回し始める
		m_isHeld = false;
		// 回る角度は 0 から数え直す。手の中の向きは、床の上の向きとは関係が無い
		m_spinDegrees = 0.0f;
		// 最初に床へ置いたときと同じ形にする(厚みの半分だけ上げて、寝かせる)。大きさは、持たれている間も変わっていない
		SetPosition(floorPosition + Vec3(0.0f, SwordRestHeight, 0.0f));
		SetEulerDegrees(Vec3(LyingDegrees, 0.0f, 0.0f));
	}

	// STEP1: 拾える武器のグループに、自分を入れる
	void Sword::SetupGroup()
	{
		// グループはステージが名前を付けて持っている。false を渡すと、まだ無いときに例外にならず、nullptr が返る。
		// グループが無ければ、最初の1本が作る(同じ名前で2つ作ると例外になるので、作る前に必ず探す)
		const std::shared_ptr<Stage> stage = GetStage();
		std::shared_ptr<GameObjectGroup> group = stage->GetSharedObjectGroup(SharedKey::Weapons, false);
		if (!group)
		{
			group = stage->CreateSharedObjectGroup(SharedKey::Weapons);
		}
		// グループは weak_ptr で覚えるので、剣の寿命は延びない(持ち主は、ステージの一覧のまま)。
		// 自分を shared_ptr にした物は GetThis で得る
		group->IntoGroup(GetThis<Sword>());
	}

	// 影(シャドウマップ)を用意する
	void Sword::SetupShadow()
	{
		// 影の形に使うメッシュは、モデルが持っている。剣は自分では動かない(動かされる)ので、静的な影でよい
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(ModelKey::Sword);
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(model->GetMesh());
	}

	// 見た目(描画コンポーネント)を用意する
	void Sword::SetupDraw()
	{
		// 剣はボーンを持たない静的な形なので、静的な描画コンポーネントにモデルのメッシュを渡す
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(ModelKey::Sword);
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(model->GetMesh());
		// モデルを読むときに模様は読まなかったので、Scene に登録した模様をここで貼る
		draw->SetBaseTexture(TextureKey::Weapons);
		draw->SetOwnShadowActive(true);
	}

	// 最初の位置と大きさを設定する
	void Sword::SetupTransform()
	{
		// 受け取った位置は床の点。剣の中心は、厚みの半分だけ上げる
		SetPosition(m_startPosition + Vec3(0.0f, SwordRestHeight, 0.0f));
		SetScale(Vec3(SwordScale, SwordScale, SwordScale));
		SetEulerDegrees(Vec3(LyingDegrees, 0.0f, 0.0f));
	}

}
// end namespace basecross
