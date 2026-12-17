/*!
@file Enemy.cpp
@brief 敵(スケルトン)。状態に応じて動く(待つ・追う・戻る・逃げる・見回す) 実体
*/

#include "stdafx.h"
#include "Enemy.h"
// STEP1: 状態のクラス(待つ・追う など)。状態を作って差し替えるので、この .cpp で読み込む(Enemy.h は、EnemyStates.h を読み込まず、基底の EnemyState.h だけを読み込んでいる)
#include "EnemyStates.h"
// モデル・テクスチャ・アニメーションのキー
#include "ResourceKeys.h"
// 角度を目標へ近づける割合を 1 までに収める std::min を使う。位置を床の範囲に収める std::clamp も使う
#include <algorithm>
// 進む向きと力の計算(自由関数)
#include "Steering.h"
// 床の大きさ(FloorSetting)。逃げる敵が床の外へ出ないように、位置を収める範囲を求めるのに使う
#include "StageSettings.h"

namespace basecross
{
	// スケルトンのモデルのマテリアル(模様を貼る単位)の番号。マテリアルは2つある。0 番が skeleton(体全体)、1 番が Glow(目の部分。顔の前の、高さ 1.58m から 1.70m のごく小さな範囲)。
	// GetMaterials() の名前と、マテリアルごとの頂点の範囲を調べて決めた。模様(skeleton_texture.png)を貼るのは体の 0 番。Glow には貼らない(模様なしの灰色のまま)
	constexpr size_t SkeletonMaterialIndex = 0;

	// この速さ(m/秒)より遅いときは、止まっているとみなす。向きを変えず、待機の動きにする。
	// 速度が 0 に近いと、向きを決められない(長さ 0 のベクトルに向きは無い)ため
	constexpr float WalkSpeedThreshold = 0.1f;

	// アニメーションを切り替えるとき、前の動きと混ぜ合わせる秒数(0なら即座に切り替わる)
	constexpr float AnimationFadeSeconds = 0.2f;
	// 体の衝突判定(カプセル)の大きさ。カプセルは、円柱の上下に半球を付けた形。
	// スケルトンの身長は 2.17m(モデルの頂点の高さの範囲を測った。騎士は 2.54m)で、騎士の約 0.85 倍。
	// 太さ(直径)も、騎士の 0.8m に 0.85 を掛けた 0.68m を丸めて 0.7m にした(胴の幅は約 0.74m なので、胴に収まる)
	constexpr float BodyDiameter = 0.7f;
	// 円柱の部分の高さ(m)。上下の半球の中心どうしの距離で、半球は含まない。全高 2.17m から直径 0.7m を引いた値
	constexpr float BodyCylinderHeight = 1.47f;
	// 足元(Transform の位置)から、カプセルの中心までの高さ(m)。全高 2.17m の半分
	constexpr float BodyCenterHeight = 1.085f;

	// 体の向きの変わりやすさ(1/秒)。騎士と同じ値。1フレームで、目標までの角度の差のうち、「この値 × 経過時間(秒)」の割合だけ近づく。
	// 60fps(1フレーム 1/60秒)なら、15 × 1/60 = 0.25 で、差の4分の1ずつ近づく
	constexpr float TurnSharpness = 15.0f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	// 動きの設定(settings)も受け取って、メンバ変数にコピーして持つ。受け取る側は const 参照なので、コピーは1回だけ
	Enemy::Enemy(const std::shared_ptr<Stage>& stage, const Vec3& position, const EnemyMovementSettings& settings) :
		GameObject(stage),
		m_startPosition(position),
		m_settings(settings),
		// STEP1: 最初の状態は待つ。メンバ変数の宣言順(m_startPosition, m_settings, m_state)に並べる
		m_state(std::make_unique<WaitState>())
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

	// 更新処理。力 → 速度 → 位置の順に、毎フレーム更新する
	void Enemy::OnUpdate(double delta)
	{
		const float deltaSeconds = static_cast<float>(delta);

		// 状態を決める。そのあとの動きは、決まった状態に従う
		UpdateState(deltaSeconds);

		// 力を求めて、速度に加え、速度で位置を動かす
		const Vec3 force = CalculateForce();
		UpdateVelocity(force, deltaSeconds);
		Move(deltaSeconds);
		// 速度の向きへ、体を向ける
		FaceVelocity(deltaSeconds);

		// 動いていれば歩き、止まっていれば待機の動きにする
		ChangeAnimation(SelectAnimation());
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

	// 衝突判定(体の形)を用意する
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

	// 望む速度(水平だけ。m/秒)を返す
	Vec3 Enemy::CalculateDesiredVelocity() const
	{
		// 騎士がいなければ、止まっていたい
		if (!FindPlayer())
		{
			return Vec3(0.0f, 0.0f, 0.0f);
		}

		// STEP1: 状態ごとの動きは、今の状態のクラスが決める。第26回は、ここに状態ごとの case が並んでいた
		return m_state->CalculateDesiredVelocity(*this);
	}

	// 騎士を探して返す
	std::shared_ptr<GameObject> Enemy::FindPlayer() const
	{
		// 騎士を、共有オブジェクトとして探す。GameStage が、SharedKey::Player の名前で登録してある。
		// 第2引数の false は「見つからなくても例外にしない」という意味(見つからなければ nullptr が返る)。
		// 探すのは OnCreate ではなく、毎フレームの OnUpdate にする。OnCreate で探すと、騎士より前に敵を作ったとき、まだ登録されていなくて例外になる
		return GetStage()->GetSharedGameObject(SharedKey::Player, false);
	}

	// 状態を切り替える
	void Enemy::ChangeState(std::unique_ptr<EnemyState> newState)
	{
		// STEP1: 持ち主を、引数から m_state へ移す(std::move)。
		// 古い状態は、ここで消える(unique_ptr が、持っているものを消す)。時間を数え直す必要は無い(状態は、新しく作られるたびに 0 から数える)
		m_state = std::move(newState);
	}

	// 今の状態に、切り替える条件を調べてもらう
	void Enemy::UpdateState(float deltaSeconds)
	{
		// 騎士がいなければ、距離が決まらないので、状態は変えない
		if (!FindPlayer())
		{
			return;
		}

		// STEP3: 状態に動かしてもらい、次の状態を返してきたら、ここで切り替える。
		// 切り替えは、状態の Update から戻ったあと。状態の中から切り替えると、実行中の状態(this)が消えてしまう
		std::unique_ptr<EnemyState> nextState = m_state->Update(*this, deltaSeconds);
		if (nextState)
		{
			ChangeState(std::move(nextState));
		}
	}

	// STEP1: 敵の今の位置(足元)を返す。状態が読む
	Vec3 Enemy::GetPosition() const
	{
		return m_transform->GetPosition();
	}

	// STEP1: 出発点を返す。状態が読む
	const Vec3& Enemy::GetStartPosition() const
	{
		return m_startPosition;
	}

	// STEP1: 動きの設定を返す。状態が読む。const の参照で返すので、状態は読むだけで書き換えられない
	const EnemyMovementSettings& Enemy::GetSettings() const
	{
		return m_settings;
	}

	// STEP1: 騎士の位置を返す。状態が読む
	Vec3 Enemy::GetPlayerPosition() const
	{
		const std::shared_ptr<GameObject> player = FindPlayer();
		if (!player)
		{
			return GetPosition();
		}
		return player->GetComponent<Transform>()->GetPosition();
	}

	// STEP1: 騎士との水平の距離を返す。状態が読む
	float Enemy::GetPlayerDistance() const
	{
		return Steering::GetHorizontalDistance(GetPosition(), GetPlayerPosition());
	}

	// 騎士が見つける距離以内かを返す
	bool Enemy::IsPlayerDetected() const
	{
		return GetPlayerDistance() <= m_settings.detectDistance;
	}

	// 仲間から離れる力(m/秒^2)を返す
	Vec3 Enemy::CalculateSeparationForce() const
	{
		// 仲間の一覧は、GameStage が SharedKey::Enemies の名前で作ったグループ。
		// 騎士を探すとき(GetSharedGameObject)と同じく、ステージに名前で聞く。名前が違うと、ここで例外になる
		const std::shared_ptr<GameObjectGroup> group = GetStage()->GetSharedObjectGroup(SharedKey::Enemies);
		const Vec3 myPosition = m_transform->GetPosition();

		Vec3 totalForce(0.0f, 0.0f, 0.0f);
		// グループは weak_ptr の一覧。範囲 for で順に取り出し、lock() で shared_ptr にする(相手が消えていたら nullptr)
		for (const std::weak_ptr<GameObject>& weakOther : group->GetGroupVector())
		{
			const std::shared_ptr<GameObject> other = weakOther.lock();
			// 自分もグループの一員なので、飛ばす。飛ばさないと、自分との距離は 0 になる(距離 0 は GetSeparationForce が弾くので、飛ばさなくても動きは変わらなかった。実測)
			if (!other || other.get() == this)
			{
				continue;
			}
			const Vec3 otherPosition = other->GetComponent<Transform>()->GetPosition();
			totalForce += Steering::GetSeparationForce(myPosition, otherPosition, m_settings.separationRadius, m_settings.separationStrength);
		}
		return totalForce;
	}

	// 速度に加える力(m/秒^2)を返す。仲間から離れる力も足す
	Vec3 Enemy::CalculateForce() const
	{
		// 望む速度に、今の速度を近づける力。望む速度との差が大きいほど、強い力になる
		const Vec3 steeringForce = Steering::GetSteeringForce(CalculateDesiredVelocity(), m_velocity, m_settings.reactionSeconds);
		// 仲間から離れる力。力は足し合わせられる(足し算で、2つの向きが混ざる)
		const Vec3 separationForce = CalculateSeparationForce();

		// 力の上限で切る。合計に対して切るので、力を何個足しても、1フレームに変えられる速度の量は上限を超えない
		return Steering::ClampLength(steeringForce + separationForce, m_settings.maxForce);
	}

	// 力を速度に加える
	void Enemy::UpdateVelocity(const Vec3& force, float deltaSeconds)
	{
		// 速度 += 力 × 経過時間。力(m/秒^2) × 秒 = 速度の変化(m/秒)
		m_velocity += force * deltaSeconds;
		// 速さの上限で切る。力は毎フレーム足されるので、切らないと、速度は大きくなりうる。
		// 実測: 第25回の STEP1 の力だけなら、切らなくても 1.5 m/秒を超えなかった(望む速度に引かれるため)が、仲間から離れる力を足すと、切らない形では 2.75 m/秒まで伸びた場面があった
		m_velocity = Steering::ClampLength(m_velocity, m_settings.maxSpeed);
	}

	// 速度で位置を動かす
	void Enemy::Move(float deltaSeconds)
	{
		// 速度(m/秒) × 経過時間(秒) = このフレームの移動量(m)
		Vec3 position = m_transform->GetPosition() + m_velocity * deltaSeconds;

		// 重力は無いので、高さは最初の位置(床の上面)のままにする。
		// この行を外して測ったところ(輪や壁へ押し付けたとき、敵どうしが押し合うとき、騎士が頭に乗ったとき)、高さは 0.0000 のままで、ずれは起きなかった。
		// それでも残すのは、重力が無いので、もしずれても元へ戻る力が働かず、ずれたままになるため(保険。ずれた場面は見つかっていない)
		position.y = m_startPosition.y;

		// 逃げると床の端に届く。床の外には壁も落ちる処理も無く、Y を固定しているので、収めないと宙に浮いて歩き続ける(実測: X が -10.6 まで出た)。
		// 範囲は床の設定(FloorSetting)から求める。床の中心は (0, 0)。体の半径(直径の半分)だけ内側にして、体が床からはみ出さないようにする
		const float limitX = FloorSetting::Width / 2.0f - BodyDiameter / 2.0f;
		const float limitZ = FloorSetting::Depth / 2.0f - BodyDiameter / 2.0f;
		position.x = std::clamp(position.x, -limitX, limitX);
		position.z = std::clamp(position.z, -limitZ, limitZ);
		m_transform->SetPosition(position);
	}

	// 最初の位置と向きに戻す
	void Enemy::ResetPosition()
	{
		// Player::ResetPosition と同じ。SetPosition だと、前のフレームの位置から一気に動いてきた扱いになり、
		// 衝突判定が間違った向きに押し戻すことがある。Transform::ResetPosition は、今の位置と前の位置の両方を設定する
		m_transform->ResetPosition(m_startPosition);
		// 向きも最初に戻す(覚えている角度と、Transform の回転の両方)
		m_yawRadians = 0.0f;
		m_transform->SetRotation(0.0f, m_yawRadians, 0.0f);
		// 状態も最初に戻す(最初は待つ)。逃げている途中だったら、それもやめる
		ChangeState(std::make_unique<WaitState>());
		// 速度も 0 に戻す(戻さないと、最初の位置から、前の速度のまま動き出す)
		m_velocity = Vec3(0.0f, 0.0f, 0.0f);
	}

	// 弾が当たったとき。どの状態からでも、逃げる状態にする
	void Enemy::Scare()
	{
		// STEP2: 逃げている間にもう一度当たったら、新しい逃げる状態を作って差し替える。時間は、新しい状態の 0 から数え直しになる
		ChangeState(std::make_unique<FleeState>());
	}

	// STEP1: 今の状態の名前を返す
	std::wstring Enemy::GetStateName() const
	{
		return m_state->GetName();
	}

	// 速度の向きに、なめらかに体を向ける
	void Enemy::FaceVelocity(float deltaSeconds)
	{
		// ほとんど止まっているときは、速度の向きが決まらないので、今の向きのままにする
		if (m_velocity.length() <= WalkSpeedThreshold)
		{
			return;
		}

		// 目標の向きと、そこへ近づく計算は、Steering にまとめてある。Player::FaceDirection と同じ関数を使う。
		// 向きを覚えている m_yawRadians を書き換えるのは、このクラスの仕事なので、メンバ関数に残す。
		// 第24回は、騎士へ向かう向きを向いた。今回は、実際に動いている向き(速度の向き)を向く
		const float targetYawRadians = Steering::GetYawRadians(m_velocity);
		// 1フレームで差のどれだけを詰めるか(0 から 1)。経過時間が長いフレームほど大きい。1 を超えると目標を行き過ぎるので、1 までに収める
		const float turnRatio = std::min(1.0f, TurnSharpness * deltaSeconds);
		m_yawRadians = Steering::TurnTowards(m_yawRadians, targetYawRadians, turnRatio);
		m_transform->SetRotation(0.0f, m_yawRadians, 0.0f);
	}

	// 今の状況から、再生すべきアニメーションのキーを1つ返す
	std::wstring Enemy::SelectAnimation() const
	{
		// 速さが WalkSpeedThreshold 以下なら待機、それより速ければ歩き
		if (m_velocity.length() <= WalkSpeedThreshold)
		{
			return AnimationKey::Idle;
		}
		return AnimationKey::Walk;
	}

	// 今再生しているものと違うときだけ、アニメーションを切り替える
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
