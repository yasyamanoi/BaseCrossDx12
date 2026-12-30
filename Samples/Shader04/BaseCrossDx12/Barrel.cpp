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
	// barrel_small.fbx は、読み込んだままだと高さが 101.77 ある(元の単位の約100倍)。
	// 縮めて高さを約 1m にする倍率(倍率なので単位は無い)
	constexpr float BarrelScale = 0.01f;
	// 樽のシェイプの大きさ(m)。モデルの頂点を測った値(実測): 高さ 1.0177m、胴の半径は中ほどで 0.447m、いちばん太い所で 0.501m。
	// 円柱のシェイプは無いので、立てた箱で近づける。幅は、胴の直径(0.447 の2倍)を丸めた 0.9m にする。
	// 箱の角の分だけ、見た目の外にはみ出す。球にすると、押したとき転がって、騎士が上に乗り上げた(実測: 騎士の足の高さが最高 1.03m)
	constexpr float ShapeWidth = 0.9f;
	constexpr float ShapeHeight = 1.0177f;
	// 樽の底から、シェイプの中心までの高さ(m)。樽の高さの半分。
	// 樽の原点は底にあるので、ずらさないと、シェイプの中心が底に来て、下半分が床にめり込む
	constexpr float ShapeCenterHeight = ShapeHeight / 2.0f;
	// 樽の半径(m)。樽は太さ(直径)が約 1m。剣が届いたかを調べるときの、樽の大きさとして使う
	constexpr float BarrelRadius = 0.5f;
	// 樽の重さ(kg)。決めなければ、体積から決まる(この大きさで約 8kg)。壁の箱(10kg)より少し重い、樽らしい重さにした。
	// 重すぎると、騎士が押せない(Player の PushPower と、摩擦の力に勝てなくなる)
	constexpr float BarrelMass = 15.0f;
	// 樽の摩擦(静止摩擦と動摩擦。0 で滑り、1 で止まりやすい)。
	// 実測(押す強さ 100、回転止めあり): 0.5 では 2 秒で 2.2m 押し出され、0.3 では 5.9m 押し出された(床の端から落ちた)
	constexpr float BarrelFriction = 0.5f;
	// 剣で1回目に叩かれたとき、樽に加える瞬間の力(力積。単位は N*s)。横向き(叩いた側から樽へ)と、上向きに分ける。
	// 飛び出す速さは、力積 ÷ 重さ(m/秒)で、横は約 5.3、上は 3.0。上向きを横向きの半分ほどにして、少し浮かせて遠くへ飛ばす。
	// 実測(重さ 15kg、物理の重力 -9.8): 空中に 35 フレーム(約 0.58 秒)いて、最高 0.43m まで浮き、4.7m 先で止まった。
	// 横 60 では 3.0m、上を 60(横 100)にすると最高 0.78m・5.1m だった
	constexpr float LaunchImpulseHorizontal = 80.0f;
	constexpr float LaunchImpulseUpward = 45.0f;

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

	// 樽は、いつでも叩かれる
	bool Barrel::CanBeHit() const
	{
		return true;
	}

	// STEP7: 表面までの距離は、当たりのシェイプの箱として求める
	float Barrel::GetSurfaceDistance(const Vec3& direction) const
	{
		return CalculateBoxSurfaceDistance(Vec3(ShapeWidth, ShapeHeight, ShapeWidth), m_transform->GetQuaternion(), direction);
	}

	// 樽の大きさを表す半径を返す
	float Barrel::GetHitRadius() const
	{
		return BarrelRadius;
	}

	// 樽の真ん中の位置を返す
	Vec3 Barrel::GetHitCenter() const
	{
		// 樽は物理で転がるので、向きが変わる。底から中心へのずらし(上向き)を、今の向きで回してから、底の位置に足す。
		// 向きを無視して真上に足すと、倒れた樽の中心がずれる
		const Vec3 centerOffset(XMVector3Rotate(Vec3(0.0f, ShapeCenterHeight, 0.0f), m_transform->GetQuaternion()));
		return GetPosition() + centerOffset;
	}

	// 叩かれたときの処理。1回目は飛ばし、2回目は壊す
	void Barrel::TakeHit(const Vec3& direction)
	{
		if (m_isLaunched)
		{
			Break();
			return;
		}
		m_isLaunched = true;

		// 叩いた側から離れる向き(横)に、少し上向きを足して、1度だけ力積を加える。力を毎フレーム加え続けるのではなく、瞬間の力(AddImpulse)にする。
		// 力積を加えたあとの動きは、物理が決める(空中で弧を描き、床で跳ねたり滑ったりして止まる)。
		// ボディの設定は、物理が最初に進む前に済んでいる。AddImpulse は、そのあとの物理の更新で効く
		const Vec3 impulse = direction * LaunchImpulseHorizontal + Vec3(0.0f, LaunchImpulseUpward, 0.0f);
		GetComponent<PhysicsBody>()->AddImpulse(impulse);
	}

	// 壊れたときの処理
	void Barrel::Break()
	{
		// 壊れた様子(破片や音)は作らず、ステージから外して消す。
		// 外れるのは次のフレームの初めで、そのとき物理のボディも世界から外れる(見えなくするだけの作りでは、見えない樽に騎士のボディがぶつかった)
		Destroy();
	}

	// 影(シャドウマップ)を用意する
	void Barrel::SetupShadow()
	{
		// 影の形に使うメッシュは、モデルが持っている(見た目と同じ)。ボーンの無い物の影は Shadowmap でよい。物理で動いても、毎フレームの位置と向きで描かれる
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

	// 物理のボディを用意する
	void Barrel::SetupCollision()
	{
		// 樽は、物理で動く(押されて動く・叩かれて飛ぶ)物なので Dynamic のボディにする。
		// Static にすると動かず、騎士が押しても動かない
		auto body = AddComponent<PhysicsBody>(PhysicsBodyType::Dynamic);

		// シェイプは、必ず指定する。指定しないと Transform の大きさ(BarrelScale = 0.01)から決まり、1cm の箱になる。
		// 指定した大きさは、Transform の大きさ(0.01倍)の影響を受けない。メートルで書いた値がそのまま使われる
		body->SetShapeBox(Vec3(ShapeWidth, ShapeHeight, ShapeWidth));
		// シェイプの中心を、底から中心の高さへずらす(樽の原点は底にあるため)
		body->SetCenterOffset(Vec3(0.0f, ShapeCenterHeight, 0.0f));
		body->SetMass(BarrelMass);
		body->SetFriction(BarrelFriction, BarrelFriction);
		// X 軸と Z 軸まわりには回らないようにする(立ったまま、縦の軸まわりにだけ回れる)。
		// 回れるままだと、騎士が押したとき、樽が前に倒れて、騎士が樽の上に乗り上げてしまった(実測: 足の高さが最高 1.15m。回らないようにすると 0.03m)。
		// そのかわり、飛ばされても転がらず、立ったまま飛ぶ
		body->SetFreezeRotation(true, false, true);

		// 落ちたら片付ける物の印(タグ)を付ける。床の下の領域(FallZone)が、この印を見て消す
		AddTag(TagKey::RemoveOnFall);
	}

}
// end namespace basecross
