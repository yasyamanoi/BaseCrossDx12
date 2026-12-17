/*!
@file Enemy.cpp
@brief 敵(スケルトン)。プレイヤーを追いかける 実体
*/

#include "stdafx.h"
#include "Enemy.h"
// モデル・テクスチャ・アニメーションのキー
#include "ResourceKeys.h"
// STEP3: 角度を目標へ近づける割合を 1 までに収める std::min を使う
#include <algorithm>
// STEP5: 向きの計算(自由関数)
#include "Steering.h"

namespace basecross
{
	// STEP1: スケルトンのモデルのマテリアル(模様を貼る単位)の番号。マテリアルは2つある。0 番が skeleton(体全体)、1 番が Glow(目の部分。顔の前の、高さ 1.58m から 1.70m のごく小さな範囲)。
	// GetMaterials() の名前と、マテリアルごとの頂点の範囲を調べて決めた。模様(skeleton_texture.png)を貼るのは体の 0 番。Glow には貼らない(模様なしの灰色のまま)
	constexpr size_t SkeletonMaterialIndex = 0;

	// STEP2: 騎士を追いかける速さ(m/秒)。騎士の歩き(2.0 m/秒)より遅いので、歩き続ければ引き離せる。立ち止まると追いつかれる
	constexpr float ChaseSpeed = 1.5f;
	// STEP2: アニメーションを切り替えるとき、前の動きと混ぜ合わせる秒数(0なら即座に切り替わる)
	constexpr float AnimationFadeSeconds = 0.2f;
	// STEP2: 体の衝突判定(カプセル)の大きさ。カプセルは、円柱の上下に半球を付けた形。
	// スケルトンの身長は 2.17m(モデルの頂点の高さの範囲を測った。騎士は 2.54m)で、騎士の約 0.85 倍。
	// 太さ(直径)も、騎士の 0.8m に 0.85 を掛けた 0.68m を丸めて 0.7m にした(胴の幅は約 0.74m なので、胴に収まる)
	constexpr float BodyDiameter = 0.7f;
	// STEP2: 円柱の部分の高さ(m)。上下の半球の中心どうしの距離で、半球は含まない。全高 2.17m から直径 0.7m を引いた値
	constexpr float BodyCylinderHeight = 1.47f;
	// STEP2: 足元(Transform の位置)から、カプセルの中心までの高さ(m)。全高 2.17m の半分
	constexpr float BodyCenterHeight = 1.085f;

	// STEP3: 体の向きの変わりやすさ(1/秒)。騎士と同じ値。1フレームで、目標までの角度の差のうち、「この値 × 経過時間(秒)」の割合だけ近づく。
	// 60fps(1フレーム 1/60秒)なら、15 × 1/60 = 0.25 で、差の4分の1ずつ近づく
	constexpr float TurnSharpness = 15.0f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	Enemy::Enemy(const std::shared_ptr<Stage>& stage, const Vec3& position) :
		GameObject(stage),
		m_startPosition(position)
	{
	}

	// 初期化処理
	void Enemy::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupAnimator();
		SetupTransform();
		SetupCollision();
	}

	// 更新処理
	void Enemy::OnUpdate(double delta)
	{
		const float deltaSeconds = static_cast<float>(delta);

		// STEP2: 騎士へ向かう向きを求めて、その向きに進む。向きが長さ0(騎士がいない・近すぎる)なら、その場に立つ
		const Vec3 direction = CalculateChaseDirection();
		Move(direction, deltaSeconds);
		// STEP3: 進む向きへ、体を向ける
		FaceDirection(direction, deltaSeconds);

		// STEP2: 動いていれば歩き、止まっていれば待機の動きにする
		ChangeAnimation(SelectAnimation(direction));
	}

	// 影(シャドウマップ)を用意する
	void Enemy::SetupShadow()
	{
		// 騎士と同じ。アニメーションの姿勢に合わせて影も動くよう、ShadowmapBone を使う。影の形に使うメッシュは、モデルが持っている
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(ModelKey::Enemy);
		auto shadow = AddComponent<ShadowmapBone>();
		shadow->SetBaseMesh(model->GetMesh());
	}

	// 見た目(描画コンポーネント)を用意する
	void Enemy::SetupDraw()
	{
		// 描画コンポーネントを付けて、Scene に登録したモデルを指定する
		auto draw = AddComponent<PNTModelDraw>();
		draw->SetModel(ModelKey::Enemy);
		// モデルを読むときに模様は読まなかったので、Scene に登録した模様をここで貼る
		draw->SetMaterialTexture(SkeletonMaterialIndex, BaseScene::Get()->GetTexture(TextureKey::Skeleton));
	}

	// アニメーションを再生するコンポーネントを用意し、最初は待機の動きにする
	void Enemy::SetupAnimator()
	{
		// 付けたコンポーネントは、メンバ変数に覚える
		m_animator = AddComponent<Animator>();
		m_animator->SetModel(ModelKey::Enemy);
		m_animator->Play(AnimationKey::Idle);
	}

	// 最初の位置を設定する
	void Enemy::SetupTransform()
	{
		// Transform は最初から付いているので、GetComponent で取り出してメンバ変数に覚える
		m_transform = GetComponent<Transform>();
		m_transform->SetPosition(m_startPosition);
	}

	// STEP2: 衝突判定(体の形)を用意する
	void Enemy::SetupCollision()
	{
		// 騎士と同じ、カプセルの衝突判定。壁や箱を通り抜けないようにする
		auto collision = AddComponent<CollisionCapsule>();
		collision->SetBaseDiameter(BodyDiameter);
		collision->SetBaseHeight(BodyCylinderHeight);
		// 形の中心は、ふつう Transform の位置(足元)に置かれる。そのままだと、形の下半分が足元より下にはみ出すので、体の真ん中の高さへずらす
		collision->SetCenterOffset(Vec3(0.0f, BodyCenterHeight, 0.0f));
		// 敵は壁や箱にぶつかったら押し戻される側なので、Fixed にしない
		collision->SetFixed(false);
	}

	// STEP2: 追いかける向き(騎士へ向かう水平の向き。長さ1)を返す
	Vec3 Enemy::CalculateChaseDirection() const
	{
		// 騎士を、共有オブジェクトとして探す。GameStage が、SharedKey::Player の名前で登録してある。
		// 第2引数の false は「見つからなくても例外にしない」という意味(見つからなければ nullptr が返る)。
		// 探すのは OnCreate ではなく、毎フレームの OnUpdate にする。OnCreate で探すと、騎士より前に敵を作ったとき、まだ登録されていなくて例外になる
		const std::shared_ptr<GameObject> player = GetStage()->GetSharedGameObject(SharedKey::Player, false);
		if (!player)
		{
			return Vec3(0.0f, 0.0f, 0.0f);
		}

		// STEP5: 騎士へ向かう水平の向き(Y を 0 にして、長さ 1 にしたもの。近すぎれば長さ 0)の計算は、Steering にまとめた。
		// 敵は重力が無く、水平に動くだけなので、騎士が跳んでいても、上へは向かわない
		return Steering::GetHorizontalDirection(m_transform->GetPosition(), player->GetComponent<Transform>()->GetPosition());
	}

	// STEP2: 向きと速さから、位置を動かす
	void Enemy::Move(const Vec3& direction, float deltaSeconds)
	{
		// 向き(長さ1) × 速さ(m/秒) × 経過時間(秒) = このフレームの移動量(m)
		Vec3 position = m_transform->GetPosition() + direction * (ChaseSpeed * deltaSeconds);

		// 重力は無いので、高さは最初の位置(床の上面)のままにする。
		// この行を外して測ったところ(輪や壁へ押し付けたとき、敵どうしが押し合うとき、騎士が頭に乗ったとき)、高さは 0.0000 のままで、ずれは起きなかった。
		// それでも残すのは、重力が無いので、もしずれても元へ戻る力が働かず、ずれたままになるため(保険。ずれた場面は見つかっていない)
		position.y = m_startPosition.y;
		m_transform->SetPosition(position);
	}

	// STEP4: 最初の位置と向きに戻す
	void Enemy::ResetPosition()
	{
		// Player::ResetPosition と同じ。SetPosition だと、前のフレームの位置から一気に動いてきた扱いになり、
		// 衝突判定が間違った向きに押し戻すことがある。Transform::ResetPosition は、今の位置と前の位置の両方を設定する
		m_transform->ResetPosition(m_startPosition);
		// 向きも最初に戻す(覚えている角度と、Transform の回転の両方)
		m_yawRadians = 0.0f;
		m_transform->SetRotation(0.0f, m_yawRadians, 0.0f);
	}

	// STEP3: 進む向きに、なめらかに体を向ける
	void Enemy::FaceDirection(const Vec3& direction, float deltaSeconds)
	{
		// 止まっているとき(長さ0)は向きが決まらないので、今の向きのままにする
		if (direction.length() == 0.0f)
		{
			return;
		}

		// STEP5: 目標の向きと、そこへ近づく計算は、Steering にまとめた。Player::FaceDirection と同じ関数を使う。
		// 向きを覚えている m_yawRadians を書き換えるのは、このクラスの仕事なので、ここ(メンバ関数)に残す
		const float targetYawRadians = Steering::GetYawRadians(direction);
		// 1フレームで差のどれだけを詰めるか(0 から 1)。経過時間が長いフレームほど大きい。1 を超えると目標を行き過ぎるので、1 までに収める
		const float turnRatio = std::min(1.0f, TurnSharpness * deltaSeconds);
		m_yawRadians = Steering::TurnTowards(m_yawRadians, targetYawRadians, turnRatio);
		m_transform->SetRotation(0.0f, m_yawRadians, 0.0f);
	}

	// STEP2: 今の状況から、再生すべきアニメーションのキーを1つ返す
	std::wstring Enemy::SelectAnimation(const Vec3& direction) const
	{
		// 動いていない(長さ0)なら待機、動いていれば歩き
		if (direction.length() == 0.0f)
		{
			return AnimationKey::Idle;
		}
		return AnimationKey::Walk;
	}

	// STEP2: 今再生しているものと違うときだけ、アニメーションを切り替える
	void Enemy::ChangeAnimation(const std::wstring& animationKey)
	{
		// Play は呼ぶたびに最初から再生し直すので、毎フレーム呼ぶと最初の姿勢で止まって見える(Player と同じ)
		if (m_animator->GetCurrentClipName() != animationKey)
		{
			m_animator->Play(animationKey, AnimationFadeSeconds);
		}
	}

}
// end namespace basecross
