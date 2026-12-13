/*!
@file Barrel.cpp
@brief 樽のオブジェクト 実体
*/

#include "stdafx.h"
#include "Barrel.h"
// テクスチャとモデルのキー
#include "ResourceKeys.h"
// 火花を頼む相手(GameStage)と、飛び散り方の設定(SparkPreset)を使うので読み込む
#include "GameStage.h"
#include "Spark.h"
// std::clamp を使う
#include <algorithm>
// STEP4: 音の音量
#include "SoundSettings.h"

namespace basecross
{
	// barrel_small.fbx は、読み込んだままだと高さが約 101.77 もある(メートルの約100倍。実測)。
	// 縮めて高さを約 1m にする倍率(倍率なので単位は無い)
	constexpr float BarrelScale = 0.01f;
	// 衝突判定の球の直径(m)。樽の太さ(約 1m)に合わせた
	constexpr float CollisionDiameter = 1.0f;
	// 樽の底から、衝突判定の球の中心までの高さ(m)。樽の高さ(約 1.02m)の半分。
	// 樽の原点は底にあるので、ずらさないと球の中心が底に来て、球の下半分が床にめり込む
	constexpr float CollisionCenterHeight = 0.5088f;
	// 樽の最大の体力(点)。弾は1発で 1 減らす(Bullet.cpp の BulletDamage)ので、3発で壊れる
	constexpr int BarrelMaxHitPoints = 3;
	// 樽の底から、ゲージの中心までの高さ(m)。樽の高さ(約 1.02m)の上に、少しすき間をあけて置く
	constexpr float GaugeCenterHeight = 1.3f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	Barrel::Barrel(const std::shared_ptr<Stage>& stage, const Vec3& position) :
		GameObject(stage),
		m_startPosition(position),
		m_hitPoints(BarrelMaxHitPoints)
	{
	}

	// 初期化処理
	void Barrel::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
		SetupCollision();
		SetupGauge();
	}

	// 更新処理
	void Barrel::OnUpdate(double delta)
	{
		// 樽は置かれた場所から動かないので、毎フレームすることは無い
	}

	// 弾が当たったときの処理
	void Barrel::Damage(int damage)
	{
		// 体力が 0 の樽は、もう壊れている(Break を頼んだフレームの間に、別の弾が当たることがある)。何もしない
		if (m_hitPoints <= 0)
		{
			return;
		}

		// 体力は 0 より下にしない
		m_hitPoints = std::clamp(m_hitPoints - damage, 0, BarrelMaxHitPoints);
		// 残りの割合(0 から 1)をゲージに伝える。int どうしで割ると小数点以下が切り捨てられるので、float に直してから割る
		m_hpGauge.SetRatio(static_cast<float>(m_hitPoints) / static_cast<float>(BarrelMaxHitPoints));

		if (m_hitPoints == 0)
		{
			Break();
		}
	}

	// STEP4: 壊れていれば true を返す
	bool Barrel::IsBroken() const
	{
		return m_hitPoints <= 0;
	}

	// 樽を壊す
	void Barrel::Break()
	{
		// ゲージを消してほしいと、ステージに頼む。樽と同じフレームに頼めば、2つとも次のフレームの最初に一緒に消える。
		// ゲージの側が樽を見ていて、樽が消えたのを見つけてから自分を消す作りだと、1フレーム余分に残る(実測)。
		// 頼み忘れると、樽が消えたあとも、ゲージだけが空中に残る
		m_hpGauge.Remove(GetStage());
		// 壊れた所から、大きく飛び散らせてほしいと、ステージに頼む。頼み方は Bullet::EmitHitSparks と同じ。
		// 粒を飛ばす処理は同じものを使い、渡す設定を SparkPreset::Break に変えるだけで、数も速さも大きさも変わる。
		// 樽は動かないので、置いた位置(底)に、衝突判定の球の中心までの高さを足せば、樽の真ん中になる
		const std::shared_ptr<GameStage> gameStage = std::dynamic_pointer_cast<GameStage>(GetStage());
		if (gameStage)
		{
			gameStage->EmitSparks(m_startPosition + Vec3(0.0f, CollisionCenterHeight, 0.0f), SparkPreset::Break);
		}
		// STEP2: 壊れる音を鳴らす。壊れる様子の破片は作らない(火花と音で表す)
		BaseScene::Get()->GetXAudio2Manager()->Start(SoundKey::Break, SoundSetting::PlayOnce, SoundSetting::BreakVolume);
		// 自分を消してほしいと、ステージに頼む(第15回で弾を消したのと同じ。消えるのは次のフレームの最初)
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

	// 樽の上に、体力ゲージを用意する
	void Barrel::SetupGauge()
	{
		// 樽の原点は底なので、底の位置から GaugeCenterHeight だけ上げた所が、ゲージの中心。
		// 樽は動かないので、位置は作るときに1回決めるだけでよい。GetStage は OnCreate の中なら使える
		const Vec3 gaugeCenter = m_startPosition + Vec3(0.0f, GaugeCenterHeight, 0.0f);
		m_hpGauge.Create(GetStage(), gaugeCenter);
	}

}
// end namespace basecross
