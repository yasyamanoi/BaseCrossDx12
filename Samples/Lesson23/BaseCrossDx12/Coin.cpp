/*!
@file Coin.cpp
@brief コインのオブジェクト 実体
*/

#include "stdafx.h"
#include "Coin.h"
// テクスチャ・モデル・タグのキー
#include "ResourceKeys.h"
// 角度の折り返しに std::fmod を使う
#include <cmath>
// 音の音量
#include "SoundSettings.h"
// 火花を頼む関数(RequestSparks)と、飛び散り方の設定(SparkPreset)を使う
#include "Spark.h"

namespace basecross
{
	// coin.fbx を読み込んだままのコインの直径(ゲームの中の単位で 36m にもなる。実測)。
	// 騎士の身長 2.54m と比べて巨大なので、縮めて使う
	constexpr float ModelDiameter = 36.0f;
	// ゲームの中でのコインの直径(m)。プレイヤーの体(カプセル)の直径 0.8m に合わせた
	constexpr float CoinDiameter = 0.8f;
	// Transform に設定する大きさ。モデルの直径が CoinDiameter になる倍率(倍率なので単位は無い)
	constexpr float CoinScale = CoinDiameter / ModelDiameter;
	// コインを立たせるために、X 軸まわりに回す角度(度)。モデルは円盤が寝た向きで読み込まれる(実測)
	constexpr float StandUpDegrees = 90.0f;
	// コインが縦の軸のまわりを回る速さ(度/秒)
	constexpr float SpinSpeedDegrees = 90.0f;
	// 回転角を折り返す1周の角度(度)
	constexpr float FullTurnDegrees = 360.0f;
	// 触れたと見なす球の直径(m)。見た目と同じにした
	constexpr float CollisionDiameter = CoinDiameter;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	Coin::Coin(const std::shared_ptr<Stage>& stage, const Vec3& position) :
		GameObject(stage),
		m_startPosition(position)
	{
	}

	// 初期化処理
	void Coin::OnCreate()
	{
		// 「これはコインだ」という印(タグ)を付ける。相手がコインかどうかを、名前で聞けるようになる
		AddTag(TagKey::Coin);
		SetupShadow();
		SetupDraw();
		SetupTransform();
		SetupCollision();
	}

	// 更新処理
	void Coin::OnUpdate(double delta)
	{
		const float deltaSeconds = static_cast<float>(delta);
		// 1秒あたりの回転量(度/秒) × 経過時間(秒)。FPS が違っても、1秒間に回る角度は同じになる。
		// 角度が増え続けないよう、1周ごとに折り返す
		m_spinDegrees = std::fmod(m_spinDegrees + SpinSpeedDegrees * deltaSeconds, FullTurnDegrees);
		ApplyRotation();
	}

	// 集められたときの処理
	void Coin::Collect()
	{
		// 拾った音を鳴らす
		BaseScene::Get()->GetXAudio2Manager()->Start(SoundKey::Coin, SoundSetting::PlayOnce, SoundSetting::CoinVolume);
		// 課題1: 音と同じフレームに、拾った所へ火花を散らしてほしいと、ステージに頼む(飛び散り方は、コイン用の設定 SparkPreset::Collect)
		RequestSparks(GetStage(), m_transform->GetPosition(), SparkPreset::Collect);
		// 自分を消してほしいと、ステージに頼む(第15回で弾を消したのと同じ)。
		// 第14回の SetDrawActive / SetUpdateActive は、見えなくして動きを止めるだけで、コインは一覧に残り、メモリも使ったままだった。
		// RemoveGameObject は、一覧から外す。ほかに shared_ptr で持っている者がいなければ、メモリも片付く。消えるのは次のフレームの最初
		GetStage()->RemoveGameObject(GetThis<Coin>());
	}

	// 影(シャドウマップ)を用意する
	void Coin::SetupShadow()
	{
		// コインのモデルはボーンを1つだけ持つが、動かさないので、箱と同じ静的な影でよい。
		// 影の形に使うメッシュは、モデルが持っている(見た目と同じ)
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(ModelKey::Coin);
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(model->GetMesh());
	}

	// 見た目(描画コンポーネント)を用意する
	void Coin::SetupDraw()
	{
		// 箱と同じ静的な描画コンポーネントに、モデルのメッシュを渡す。コインはボーンのアニメーションを使わない
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(ModelKey::Coin);
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(model->GetMesh());
		// モデルを読むときに模様は読まなかったので、Scene に登録した模様をここで貼る
		draw->SetBaseTexture(TextureKey::Dungeon);
		// 他の物が落とした影が、コインの表面にも映るようにする
		draw->SetOwnShadowActive(true);
	}

	// 位置・大きさ・向きを設定する
	void Coin::SetupTransform()
	{
		// Transform は最初から付いているので、GetComponent で取り出してメンバ変数に覚える。ApplyRotation が使うので、呼ぶより前に覚える
		m_transform = GetComponent<Transform>();
		// モデルの原点はコインの中心なので、位置はコインの中心の位置になる
		m_transform->SetPosition(m_startPosition);
		// 縮める倍率は、縦・横・厚みで同じにする(形が変わらないように)
		m_transform->SetScale(Vec3(CoinScale, CoinScale, CoinScale));
		ApplyRotation();
	}

	// 衝突判定を用意する
	void Coin::SetupCollision()
	{
		// 球の形の衝突判定を付ける。大きさには Transform の大きさ(CoinScale)も掛かるので、
		// 掛かる前の値に直して渡す。直さないと、触れる範囲が CoinScale 倍の極小の球になる
		auto collision = AddComponent<CollisionSphere>();
		collision->SetBaseDiameter(CollisionDiameter / CoinScale);
		// コインは動かない側なので Fixed(固定)にする。コールバックは、Fixed でないプレイヤーの側にだけ来る
		collision->SetFixed(true);
		// 押し戻さずに、通り抜けさせる。ぶつかった(触れた)ことだけが、コールバックで分かる。
		// 指定しない(Auto)と、普通の箱と同じように壁になって、プレイヤーが通れなくなる
		collision->SetAfterCollision(AfterCollision::None);
	}

	// 今の回転角を Transform に設定する
	void Coin::ApplyRotation()
	{
		// SetRotation の (X, Y, Z) は、X 軸まわりに回して立たせたあと、世界の Y 軸まわりに回る順に効く(実測)。
		// だから、立ったまま、縦の軸のまわりをくるくる回る。SetRotation はラジアンで受け取るので、度から変換する
		const Vec3 rotation(XMConvertToRadians(StandUpDegrees), XMConvertToRadians(m_spinDegrees), 0.0f);
		// 毎フレーム呼ばれるので、GetComponent で探さず、覚えておいたコンポーネントを使う
		m_transform->SetRotation(rotation);
	}

}
// end namespace basecross
