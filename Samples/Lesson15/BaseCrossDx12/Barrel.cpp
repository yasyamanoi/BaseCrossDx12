/*!
@file Barrel.cpp
@brief 樽のオブジェクト 実体
*/

#include "stdafx.h"
#include "Barrel.h"
// テクスチャとモデルのキー
#include "ResourceKeys.h"

namespace basecross
{
	// STEP4: barrel_small.fbx は、読み込んだままだと高さが約 101.77 もある(メートルの約100倍。実測)。
	// 縮めて高さを約 1m にする倍率(倍率なので単位は無い)
	constexpr float BarrelScale = 0.01f;
	// 衝突判定の球の直径(m)。樽の太さ(約 1m)に合わせた
	constexpr float CollisionDiameter = 1.0f;
	// 樽の底から、衝突判定の球の中心までの高さ(m)。樽の高さ(約 1.02m)の半分。
	// 樽の原点は底にあるので、ずらさないと球の中心が底に来て、球の下半分が床にめり込む
	constexpr float CollisionCenterHeight = 0.5088f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	Barrel::Barrel(const std::shared_ptr<Stage>& stage, const Vec3& position) :
		GameObject(stage),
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

	// STEP4: 弾が当たったときの処理
	void Barrel::Break()
	{
		// 自分を消してほしいと、ステージに頼む(弾の Vanish と同じ。消えるのは次のフレームの最初)。
		// 壊れる様子(破片や音)は作らず、ただ消える
		GetStage()->RemoveGameObject(GetThis<Barrel>());
	}

	// 影(シャドウマップ)を用意する
	void Barrel::SetupShadow()
	{
		// 影の形に使うメッシュは、モデルが持っている(見た目と同じ)。コインと同じ静的な影でよい
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(ModelKey::Barrel);
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(model->GetMesh());
	}

	// 見た目(描画コンポーネント)を用意する
	void Barrel::SetupDraw()
	{
		// コインと同じ静的な描画コンポーネントに、モデルのメッシュを渡す。樽はボーンのアニメーションを使わない
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(ModelKey::Barrel);
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(model->GetMesh());
		// モデルを読むときに模様は読まなかったので、Scene に登録した模様をここで貼る(コインと同じ画像)
		draw->SetBaseTexture(TextureKey::Dungeon);
		// 他の物が落とした影が、樽の表面にも映るようにする
		draw->SetOwnShadowActive(true);
	}

	// 位置と大きさを設定する
	void Barrel::SetupTransform()
	{
		auto transform = GetComponent<Transform>();
		// モデルの原点は樽の底の中心なので、位置は底の中心の位置になる
		transform->SetPosition(m_startPosition);
		// 縮める倍率は、縦・横・厚みで同じにする(形が変わらないように)
		transform->SetScale(Vec3(BarrelScale, BarrelScale, BarrelScale));
	}

	// 衝突判定を用意する
	void Barrel::SetupCollision()
	{
		// 球の形の衝突判定を付ける。大きさにも、中心をずらす量にも Transform の大きさ(BarrelScale)が掛かるので、
		// 掛かる前の値に直して渡す(コインの SetBaseDiameter と同じ)
		auto collision = AddComponent<CollisionSphere>();
		collision->SetBaseDiameter(CollisionDiameter / BarrelScale);
		collision->SetCenterOffset(Vec3(0.0f, CollisionCenterHeight / BarrelScale, 0.0f));
		// 樽は動かない側なので Fixed(固定)にする。ぶつかった相手(プレイヤーや弾)だけが押し戻される
		collision->SetFixed(true);
	}

}
// end namespace basecross
