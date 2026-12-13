/*!
@file Barrel.cpp
@brief 樽(剣で壊せる物) 実体
*/

#include "stdafx.h"
#include "Barrel.h"
// テクスチャとモデルのキー
#include "ResourceKeys.h"

namespace basecross
{
	// STEP3: barrel_small.fbx は、読み込んだままだと高さが 101.77 ある(元の単位の約100倍)。
	// 縮めて高さを約 1m にする倍率(倍率なので単位は無い)
	constexpr float BarrelScale = 0.01f;
	// 衝突判定の球の直径(m)。樽の太さ(約 1m)に合わせる
	constexpr float CollisionDiameter = 1.0f;
	// 樽の底から、衝突判定の球の中心までの高さ(m)。樽の高さ(約 1.02m)の半分。
	// 樽の原点は底にあるので、ずらさないと球の中心が底に来て、球の下半分が床にめり込む
	constexpr float CollisionCenterHeight = 0.5088f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	Barrel::Barrel(const std::shared_ptr<Stage>& stage, const Vec3& position) :
		GameObjectEx(stage),
		m_startPosition(position)
	{
	}

	// 初期化処理
	void Barrel::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
		SetupCollision();
	}

	// 更新処理
	void Barrel::OnUpdate(double delta)
	{
		// 樽は置かれた場所から動かないので、毎フレームすることは無い
	}

	// STEP3: 樽の真ん中の位置を返す
	Vec3 Barrel::GetCenterPosition() const
	{
		// 衝突判定の球の中心と同じ高さ。底の位置に、球の中心までの高さを足す
		return GetPosition() + Vec3(0.0f, CollisionCenterHeight, 0.0f);
	}

	// STEP3: 壊れたときの処理
	void Barrel::Break()
	{
		// STEP4: 壊れた様子(破片や音)は作らず、ステージから外して消す。
		// 外れるのは次のフレームの初めで、そのとき衝突判定も一緒になくなる(STEP3 の見えなくするだけでは、見えない樽に体がぶつかった)
		Destroy();
	}

	// 影(シャドウマップ)を用意する
	void Barrel::SetupShadow()
	{
		// 影の形に使うメッシュは、モデルが持っている(見た目と同じ)。樽は動かないので、静的な影でよい
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(ModelKey::Barrel);
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(model->GetMesh());
	}

	// 見た目(描画コンポーネント)を用意する
	void Barrel::SetupDraw()
	{
		// 樽はボーンを持たない静的な形なので、静的な描画コンポーネントにモデルのメッシュを渡す
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(ModelKey::Barrel);
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(model->GetMesh());
		// モデルを読むときに模様は読まなかったので、Scene に登録した模様をここで貼る
		draw->SetBaseTexture(TextureKey::Dungeon);
		// 自分の影が、樽の表面にも映るようにする
		draw->SetOwnShadowActive(true);
	}

	// 位置と大きさを設定する
	void Barrel::SetupTransform()
	{
		// モデルの原点は樽の底の中心なので、位置は底の中心の位置になる
		SetPosition(m_startPosition);
		// 縮める倍率は、縦・横・奥行きで同じにする(形を変えないように)
		SetScale(Vec3(BarrelScale, BarrelScale, BarrelScale));
	}

	// 衝突判定を用意する
	void Barrel::SetupCollision()
	{
		// 球の形の衝突判定を付ける。大きさや、中心をずらす量には Transform の大きさ(BarrelScale)が掛かるので、
		// 掛かる前の値に直して渡す
		auto collision = AddComponent<CollisionSphere>();
		collision->SetBaseDiameter(CollisionDiameter / BarrelScale);
		collision->SetCenterOffset(Vec3(0.0f, CollisionCenterHeight / BarrelScale, 0.0f));
		// 樽は動かない物なので Fixed(固定)にする。ぶつかった相手(プレイヤー)だけが押し戻される
		collision->SetFixed(true);
	}

}
// end namespace basecross
