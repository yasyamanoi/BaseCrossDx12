/*!
@file ThrownBall.cpp
@brief 投げた球 実体
*/

#include "stdafx.h"
#include "ThrownBall.h"
// メッシュとタグのキー
#include "ResourceKeys.h"
// 球の半径
#include "ThrowSettings.h"
// STEP6: 当たった所に衝撃波を出す。値はステージが持っている
#include "GameStage.h"
#include "TubeEffect.h"

namespace basecross
{
	// 投げてから片付けるまでの秒数。投げ続けても、ステージの物が増え続けないようにする。
	constexpr float BallLifeSeconds = 4.0f;
	// 球の重さ(kg)。壁の箱(10kg)や樽(15kg)より軽くする。
	// 重くするほど当たった物をよく押すが、5kg では、壁の上の段や樽に続けて5回当てても、ほとんど動かない(5cm ほどまで)
	constexpr float BallMass = 5.0f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	ThrownBall::ThrownBall(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& velocity) :
		GameObjectEx(stage),
		m_startPosition(position),
		m_startVelocity(velocity)
	{
	}

	// 初期化処理
	void ThrownBall::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
		SetupPhysics();
	}

	// 更新処理
	void ThrownBall::OnUpdate(double delta)
	{
		// 決まった秒数がたったら、自分をステージから外す。
		// 床の外へ落ちた球は、その前に FallZone が外すこともある。同じ物を2回外そうとしても、2回目は何も起きない
		m_ageSeconds += ToSeconds(delta);
		if (m_ageSeconds >= BallLifeSeconds)
		{
			Destroy();
		}
	}

	// STEP6: 接触が始まった瞬間の処理
	void ThrownBall::OnContactEnter(const PhysicsContact& contact)
	{
		// 球は当たったあとも跳ねて転がり、そのたびに呼ばれる。同時に2つの物に当たれば、相手ごとに呼ばれる。出すのは、最初の1回だけ
		if (m_hasMadeShockwave)
		{
			return;
		}
		// 騎士に当たったときは、数えない(印も付けない)。そのあと床や壁に当たった所で出す
		if (contact.other->FindTag(TagKey::Player))
		{
			return;
		}
		m_hasMadeShockwave = true;
		// この通知は、物理の更新が終わった後に配られるので、ここで物を足してよい。
		// 足した物は、次のフレームの初めにステージの一覧に入る。contact.point は、当たった点。
		// STEP7: contact.normal は面の向き(相手から球へ向かう、長さ1)
		const std::shared_ptr<GameStage> stage = GetTypedStage<GameStage>();
		if (stage)
		{
			stage->AddGameObject<TubeEffect>(contact.point, stage->GetShockwaveParams(), contact.normal);
		}
	}

	// 影(シャドウマップ)を用意する
	void ThrownBall::SetupShadow()
	{
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(MeshKey::Sphere);
	}

	// 見た目(描画コンポーネント)を用意する
	void ThrownBall::SetupDraw()
	{
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(MeshKey::Sphere);
		// 転がっている球(Ball)と見分けられるように、画像を貼らず、だいだい色にする
		draw->SetDiffuse(Col4(1.0f, 0.6f, 0.1f, 1.0f));
		draw->SetOwnShadowActive(true);
	}

	// 位置と大きさを設定する
	void ThrownBall::SetupTransform()
	{
		SetPosition(m_startPosition);
		// 球のメッシュは直径 1m なので、直径を倍率にする
		const float diameter = ThrowSetting::BallRadius * 2.0f;
		SetScale(Vec3(diameter, diameter, diameter));
	}

	// 物理のボディを用意する
	void ThrownBall::SetupPhysics()
	{
		auto body = AddComponent<PhysicsBody>(PhysicsBodyType::Dynamic);
		body->SetShapeSphere(ThrowSetting::BallRadius);
		body->SetMass(BallMass);
		// 床の外へ落ちたら片付ける物の印(タグ)を付ける
		AddTag(TagKey::RemoveOnFall);
		// 始めの速度を渡す。SetVelocity は、ボディがまだ物理の世界に無ければ、ここで作ってから速度を入れる。
		// そのため、OnCreate の中で呼んでも速度は消えない。大きさや形の設定を、この行より後に書くと、ボディが作り直されて速度は 0 に戻る
		body->SetVelocity(m_startVelocity);
	}

}
// end namespace basecross
