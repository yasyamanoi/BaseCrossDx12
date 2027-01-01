/*!
@file Player.cpp
@brief プレイヤー(コントローラで動かすキャラクター) 実体
*/

#include "stdafx.h"
#include "Player.h"
// 剣を触るために剣のクラスを使う
#include "Sword.h"
// 火花と爆発を出してもらうステージ
#include "GameStage.h"
// 足跡・魔法陣・範囲を床や箱に描いてもらう
#include "SurfaceOverlay.h"
// STEP3: 霧の種類を切り替える。STEP9: 低い霧も晴らしてもらう
#include "Fog.h"
// 剣で叩かれる物(樽・壁の箱)を、同じ手順で叩くために使う
#include "Hittable.h"
// モデル・テクスチャ・アニメーションのキー
#include "ResourceKeys.h"
// 登れる段差の高さを、階段の設定から読む
#include "StageSettings.h"
// std::atan2 を使う
#include <cmath>

namespace basecross
{
	// スティックを最大まで倒したときの、歩きの速さ(m/秒)。歩きのアニメーションの足の動き(約0.8m/秒)に近づけるため、球のときの 4.0 から遅くした
	constexpr float MoveSpeed = 2.0f;
	// ダッシュ中の速さが、ふだんの何倍になるか(倍率なので単位は無い)
	constexpr float DashSpeedScale = 2.0f;
	// 重力加速度(m/秒^2)。1秒たつごとに、縦の速さが何 m/秒 変わるか。下向きなので負。
	// 現実の重力は -9.8 だが、ゲームでは大きめにして、きびきび動かす
	constexpr float GravityAcceleration = -20.0f;
	// これより下まで落ちたら、最初の位置に戻す高さ(m)
	constexpr float FallLimitY = -10.0f;
	// 跳んだ瞬間の上向きの速さ(m/秒)。最高点の高さ = 速さ^2 ÷ (2 × 重力の大きさ) を 1.0m にするため、
	// 速さ = √(2 × 20 × 1.0) = 6.3245... を、小数第4位までで丸めた値にした。重力加速度を変えたら、ここも計算し直す
	constexpr float JumpSpeed = 6.3246f;
	// シェイプ(カプセル)の大きさ。カプセルは、円柱の上下に半球を付けた形
	constexpr float BodyDiameter = 0.8f;			// 太さ=直径(m)
	// 円柱の部分の高さ(m)。上下の半球の中心どうしの距離で、半球は含まない。
	// 全高は 1.74 + 0.8 = 2.54m で、騎士の身長に合わせてある
	constexpr float BodyCylinderHeight = 1.74f;
	// 足元(Transform の位置)から、カプセルの中心までの高さ(m)。全高 2.54m の半分
	constexpr float BodyCenterHeight = 1.27f;
	// 騎士が歩いて Dynamic のボディ(壁の箱・樽)を押す強さ(1秒あたりの力。単位は N。PhysicsCharacter の既定は 100)。
	// 実測(壁は、1個 10kg・一辺 0.5m の箱を 14 列 × 6 段に積んだ物。壁の真ん中に向かって、15 秒歩き続けた。動いたとは、最初の位置から 5cm 以上動いたこと):
	// 100 では、壁の手前(z = 4.34)で止まり、動いた箱は 1 個か 2 個。15 秒たつと、壁の真ん中(z = 5.0)まで食い込んだが、通り抜けなかった(動いた箱は 7 個)。
	// 150・200 では、15 秒のうちに壁を越えた。300 では 200 フレーム目までに、壁の箱の上へ登って越えた。
	// 樽(15kg)は、100 でも押せた。壁を押し抜かれにくく、樽を押せるいちばん弱い値なので、100 にした。壁は、押しても崩れない。剣で崩す(CheckAttackHit)
	constexpr float PushPower = 100.0f;

	// 登れる段差の高さ(m)。階段の1段(StairsSetting::StepHeight)に合わせる。
	// 実測: 0.3(既定)と 0.45 では、階段の1段目に乗ったあと、2段目の手前で止まった。0.49 と 0.5 では、5段とも歩いて登れた
	constexpr float MaxStepHeight = StairsSetting::StepHeight;
	// 騎士のモデルのマテリアル(模様を貼る単位)の番号。マテリアルは1つだけなので 0
	constexpr size_t KnightMaterialIndex = 0;
	// 剣を拾える距離(m)。足元どうしの水平の距離で測る(剣は床にあり、高さの差は拾えるかどうかに関係しないため)
	constexpr float PickUpRange = 1.2f;
	// 剣を置くとき、プレイヤーの前(向いている方向)のどれだけ先(m)に置くか。拾える距離(PickUpRange)より近いので、置いたあとすぐ、同じ場所で拾い直せる
	constexpr float PutDownDistance = 0.8f;
	// 振る動きのレイヤーの名前(Animator の中で区別するための名前)
	const std::wstring AttackLayerName = L"Attack";
	// 攻撃が当たる時間(剣を振り下ろしている間のこと)。振る動き全体を 0(始まり)から 1(終わり)とした正規化した時刻で、始まりと終わりを決める。
	// 振る動きは、剣を左上へ振り上げて構える(0 から 0.33 まで)、左上から右下へ一気に振り下ろす(0.33 から 0.47 まで)、
	// 下ろしたままゆっくり戻っていく(0.47 から 1 まで)の3つの部分に分かれる。攻撃が当たる時間は、振り下ろす部分だけにする。
	// 実測(経過時間を 1/60 秒に固定): 0.33 のとき、剣先は高さ 1.45m で、ほぼ止まっている(1フレームに 0.01m)。
	// 0.47 までの8フレームで、剣先は高さ 0.21m まで下がり、横に 2.5m 動く(1フレームに最大 0.69m)。0.47 から先は、1フレームに 0.05m 以下しか動かない
	constexpr double HitWindowStart = 0.33;
	constexpr double HitWindowEnd = 0.47;
	// 当たりの余裕(m)。刃には幅があるのに、線で調べるので、その分を足す。刃の太い所は片側 0.09m ほど(モデルの頂点で測った。0.01 倍して)。
	// 線分(刃や、剣先の通った道)が、物の真ん中から「物の半径(Hittable::GetHitRadius)+ この余裕」以内に入ったら、当たったことにする
	constexpr float SwordHitMargin = 0.1f;
	// ボタンで出す火花の位置。騎士の前への距離と、足元からの高さ(胸の高さ)。単位は、どちらも m
	constexpr float EffectDistance = 1.0f;
	constexpr float EffectHeight = 1.3f;
	// 爆発を出す前に物があったとき、その面から手前へ離す距離(m)
	constexpr float EffectSurfaceMargin = 0.2f;
	// 剣が当たった火花を、物の表面から離す距離(m)
	constexpr float HitEffectMargin = 0.15f;
	// 足跡1つぶんの歩幅(m)。歩きと走りで変える。いつものカメラで、跡が道のようにつながって見える間隔を、画面を見て決めた
	// (足の動きの1歩で体が進む距離よりは短い)
	constexpr float WalkStride = 0.7f;
	constexpr float RunStride = 1.1f;
	// 足跡の一辺(m)と、体の真ん中から左右へずらす距離(m)
	constexpr float FootprintSize = 0.6f;
	constexpr float FootprintSideOffset = 0.2f;
	// 1フレームの移動がこれ(m)以下なら、止まっているとみなす
	constexpr float FootprintMinMovement = 0.002f;
	// 振る動きを重ねる・外すときの、前の動きと混ぜ合わせる秒数
	constexpr float AttackFadeSeconds = 0.1f;
	// アニメーションを切り替えるとき、前の動きと混ぜ合わせる秒数(0なら即座に切り替わる)
	constexpr float AnimationFadeSeconds = 0.2f;

	// 当たりの調べ方に使う小さな関数は、この Player.cpp の中だけで使うので、無名名前空間に入れる
	namespace
	{
		// 線分(a から b までの、まっすぐな線)の上で、点 point に一番近い点を返す。
		// 線分の上の点は、a から b へ向かう向きを ab として、a + ab × t(t は 0 から 1)と書ける。
		// point に一番近い点の t は、a から point へのベクトルを ab に垂直に落とした長さで決まる。t が 0 から 1 の外なら、線分の端が一番近い
		Vec3 ClosestPointOnSegment(const Vec3& point, const Vec3& a, const Vec3& b)
		{
			const Vec3 ab = b - a;
			const float lengthSquared = ab.dot(ab);
			// a と b が同じ場所(線分が点になっている)ときは a。0 で割らないための分岐
			if (lengthSquared <= 0.0f)
			{
				return a;
			}

			// t を 0 から 1 の範囲に収める。0 より小さければ a、1 より大きければ b が一番近い
			float t = (point - a).dot(ab) / lengthSquared;
			if (t < 0.0f)
			{
				t = 0.0f;
			}
			else if (t > 1.0f)
			{
				t = 1.0f;
			}
			return a + ab * t;
		}

		// 点 point から線分までの、一番近い距離(m)を返す
		float DistanceToSegment(const Vec3& point, const Vec3& a, const Vec3& b)
		{
			return (point - ClosestPointOnSegment(point, a, b)).length();
		}

		// 剣が当たった所(火花を出す位置)を返す。刃(a から b)の上の、物の真ん中に一番近い点を使う。
		// その点が物の中にあるときは、騎士の側(水平)へ、表面の外まで出す。
		// forward は騎士が向いている向き、hitDirection は騎士から物へ向かう向き(どちらも水平で、長さ 1 か 0)
		Vec3 CalculateHitEffectPosition(const Hittable& hittable, const Vec3& a, const Vec3& b, const Vec3& forward, const Vec3& hitDirection)
		{
			const Vec3 center = hittable.GetHitCenter();
			const Vec3 position = ClosestPointOnSegment(center, a, b);
			// 前にある物は、騎士の向きの逆へ、まっすぐ手前に出す。物の真ん中から騎士への斜めの向きに出すと、積んだ壁では、隣の箱の中に入ることがあった。
			// 横や後ろにある物は、物の真ん中から騎士への向きに出す
			Vec3 outward = hitDirection.dot(forward) > 0.0f ? forward * -1.0f : hitDirection * -1.0f;
			// 真上や真下の物は、水平の向きが決まらないので、上へ出す
			if (hitDirection.length() <= 0.0f)
			{
				outward = Vec3(0.0f, 1.0f, 0.0f);
			}
			// 真ん中から outward の向きに、どこまで離れているか。足りなければ、足りない分だけ動かす
			const float distance = (position - center).dot(outward);
			const float needed = hittable.GetSurfaceDistance(outward) + HitEffectMargin;
			if (distance < needed)
			{
				return position + outward * (needed - distance);
			}
			return position;
		}
	}

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	Player::Player(const std::shared_ptr<Stage>& stage, const Vec3& position) :
		GameObjectEx(stage),
		m_startPosition(position)
	{
	}

	// 初期化処理
	void Player::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupAnimator();
		SetupTransform();
		SetupPhysics();
	}

	// 更新処理
	void Player::OnUpdate(double delta)
	{
		// float への型変換は、土台の ToSeconds に任せる
		const float deltaSeconds = ToSeconds(delta);

		// 入力の状態を、このフレームの分に更新する(ダッシュの切り替えが進む)。入力を答えてもらう前に、1度だけ呼ぶ
		m_input.Update();

		// スティックの入力を、カメラから見た向きに直す。移動・体の向き・アニメーションの選択は、すべてこの方向を使う
		const Vec3 moveDirection = CalculateMoveDirection();
		FaceDirection(moveDirection);

		// X を押した瞬間に、剣を持っていなければ近くの剣を拾い、持っていれば前に置く。
		// 1回の押しで、拾う・置くのどちらか1つだけが起きる(置いた剣を、同じ押しで拾い直すことは無い)
		if (m_input.IsPickUpTriggered())
		{
			if (GetHeldSword())
			{
				PutDownSword();
			}
			else
			{
				TryPickUp();
			}
		}

		// A を押した瞬間に、剣を振る。振っている間は、終わったかどうかを毎フレーム調べる
		if (m_input.IsAttackTriggered())
		{
			StartAttack();
		}
		UpdateAttack();

		// B を押した瞬間に跳ぶ。そのあと ApplyGravity が、重力で上向きの速さを減らしていく
		if (m_input.IsJumpTriggered())
		{
			Jump();
		}
		// 縦の速さを重力で変えてから、横の移動と合わせて物理のキャラクターに動かしてもらう。
		// 縦の速さを先に決める順番は、これまでの Fall と同じ(跳び方が変わらない)
		ApplyGravity(deltaSeconds);
		// 足跡は、実際に動いた量で決める(壁に向かって押し続けても、動いていなければ付かない)
		const Vec3 previousPosition = GetPosition();
		Move(moveDirection, deltaSeconds);
		UpdateFootprints(GetPosition() - previousPosition);
		ResetIfFallen();

		// LB を押した瞬間に、騎士の前に火花と爆発を出す。動いたあとの位置を使う
		if (m_input.IsEffectTriggered())
		{
			EmitEffectInFront();
		}

		if (m_input.IsResetTriggered())
		{
			ResetPosition();
		}

		// 魔法陣と範囲は、動いたあとの位置と向きに合わせる
		UpdateSpell(deltaSeconds);

		// STEP3: 霧の種類の切り替え
		if (m_input.IsFogModeTriggered())
		{
			ToggleFogMode();
		}

		// STEP9: 霧の晴れる場所も、動いたあとの位置にする
		UpdateFog();

		// 今の状況に合うアニメーションを選んで、違うときだけ切り替える
		ChangeAnimation(SelectAnimation(moveDirection));
	}

	// 影(シャドウマップ)を用意する
	void Player::SetupShadow()
	{
		// このプレイヤーの影を作る。アニメーションの姿勢に合わせて影も動くよう、ShadowmapBone を使う。
		// 影の形に使うメッシュは、モデルが持っている
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(ModelKey::Player);
		auto shadow = AddComponent<ShadowmapBone>();
		shadow->SetBaseMesh(model->GetMesh());
	}

	// 見た目(描画コンポーネント)を用意する
	void Player::SetupDraw()
	{
		// 描画コンポーネントを付けて、Scene に登録したモデルを指定する
		auto draw = AddComponent<PNTModelDraw>();
		draw->SetModel(ModelKey::Player);
		// モデルを読むときに模様は読まなかったので、Scene に登録した模様をここで貼る
		draw->SetMaterialTexture(KnightMaterialIndex, BaseScene::Get()->GetTexture(TextureKey::Player));
	}

	// アニメーションを再生するコンポーネントを用意し、最初は待機の動きにする
	void Player::SetupAnimator()
	{
		auto animator = AddComponent<Animator>();
		animator->SetModel(ModelKey::Player);
		animator->Play(AnimationKey::Idle);

		// 上半身だけに効く層を、ベース層の上に足す。マスクは上半身のボーンだけを 1(全部効かせる)にした物で、腰と両脚は 0。
		// マスクが無いと、振る動きが全身を上書きして、歩いている脚が止まる。
		// 層は作った時点では重みが 1 なので、重みを 0 に戻す(Stop)。Play すると、重みが 1 に戻って動き出す
		const BoneMask upperBodyMask = BoneMask::Subtree(animator->GetModel()->GetLoader(), BoneKey::UpperBody);
		m_attackLayer = animator->AddLayer(AttackLayerName, AnimLayerBlend::Override, &upperBodyMask);
		animator->Stop(m_attackLayer);
	}

	// 最初の位置を設定する
	void Player::SetupTransform()
	{
		// 土台の SetPosition で設定する
		SetPosition(m_startPosition);
	}

	// 物理のキャラクター(ボディとシェイプ)を用意する
	void Player::SetupPhysics()
	{
		// 物理のキャラクターのコンポーネントを付ける。人が歩くための動きに向いたコンポーネントで、縦向きのカプセル(円柱の上下に半球を付けた形)を持つ。
		// 箱や樽のボディ(PhysicsBody)と違い、重力も持たない(落ちる速さは、Player が縦の速さとして決めて、Move で渡す)。
		// 大きさは Transform の大きさから決まるが、騎士の Transform の大きさは 1 のままなので、ここで指定する。
		// シェイプや段差の設定は、最初の Move(アクターができる前)までに済ませる。あとから変えると作り直しになる
		auto character = AddComponent<PhysicsCharacter>();
		character->SetCapsule(BodyDiameter, BodyCylinderHeight);
		// シェイプの中心は、ふつう Transform の位置(騎士の足元)に置かれる。そのままだと、シェイプの下半分が足元より下にはみ出し、
		// そのぶんボディが床から浮いてしまうので、シェイプの中心を騎士の真ん中の高さへずらす
		character->SetCenterOffset(Vec3(0.0f, BodyCenterHeight, 0.0f));
		// 立っているときの足元の高さは 0.03m になる(実測)。コンポーネントが床との間に空ける隙間(SetSkinWidth。既定は 0.03m)の分だけ浮く。
		// これまでの衝突判定では 0.003m だった。0.03m は見た目では分からないので、既定のままにした
		// 登れる段差の高さ。既定は 0.3m で、階段の1段(0.5m)より低く、歩いて登れない
		character->SetStepOffset(MaxStepHeight);
		// Dynamic のボディ(壁の箱・樽)を歩いて押す強さ
		character->SetPushPower(PushPower);
	}

	// スティックの入力を、カメラから見た向きに直して、移動方向にする
	Vec3 Player::CalculateMoveDirection() const
	{
		// スティックの入力は、右が +X、上が +Z(奥)。これは、カメラが +Z を向いているときの向き
		const Vec3 input = m_input.GetMoveDirection();

		// カメラの向き(前)は、注視点 - カメラの位置。水平の向きだけ使いたいので、Y を 0 にする
		const std::shared_ptr<Camera> camera = GetStage()->GetCamera();
		Vec3 forward = camera->GetAt() - camera->GetEye();
		forward.y = 0.0f;

		// 真上から見下ろしていると、水平の向きが決まらない(長さ0のものを長さ1にはできない)ので、変換せずにそのまま返す
		if (forward.length() == 0.0f)
		{
			return input;
		}
		forward.normalize();

		// 右は、前を Y 軸まわりに90度回した向き。前が +Z (0, 0, 1) のとき、右は +X (1, 0, 0) になる
		const Vec3 right(forward.z, 0.0f, -forward.x);

		// 右への入力 × 右 + 奥への入力 × 前。右と前は長さ1で直角なので、スティックの倒し具合(長さ)は変わらない
		return right * input.x + forward * input.z;
	}

	// 移動量を決めて、物理のキャラクターに動かしてもらう
	void Player::Move(const Vec3& moveDirection, float deltaSeconds)
	{
		// ダッシュしたいとき(RB で切り替えた間)は、速さを DashSpeedScale 倍にする
		float speed = MoveSpeed;
		if (m_input.IsDashing())
		{
			speed *= DashSpeedScale;
		}

		// 方向(長さ0から1) × 速さ(m/秒) × 経過時間(秒) = このフレームの横の移動量(m)。最大まで倒すと speed の速さになる。
		// 縦の移動量は、縦の速さ(m/秒) × 経過時間(秒)。
		// 立っているあいだも、縦の速さ(重力で毎フレーム少し下向きになる)を渡し続ける。
		// 下へ動かそうとして床に当たったときだけ、IsGrounded が true になるため(下向きの量を渡さないと、立っていても false のまま)
		Vec3 displacement = moveDirection * (speed * deltaSeconds);
		displacement.y = m_verticalSpeed * deltaSeconds;

		// 位置を直接足す代わりに、コンポーネントに動かしてもらう。壁や箱にぶつかったときは、コンポーネントが止めたり、壁に沿って滑らせたりして、
		// 動いた結果を Transform に書き戻してくれる。床の端を越えて出たら、床が無いので落ちる
		const std::shared_ptr<PhysicsCharacter> character = GetComponent<PhysicsCharacter>();
		character->Move(displacement, deltaSeconds);

		// 床に立ったとき・頭をぶつけたときの処理は、コンポーネントの答えを見て決める(これまでは、衝突の面の向きを自分で調べていた)
		m_isGrounded = character->IsGrounded();
		if (m_isGrounded)
		{
			m_groundHeight = GetPosition().y;
		}
		if (m_isGrounded && m_verticalSpeed < 0.0f)
		{
			// 落ちる速さを 0 に戻す(戻さないと、立っている間も速さが増え続けてしまう)
			m_verticalSpeed = 0.0f;
		}
		if (character->IsTouchingCeiling() && m_verticalSpeed > 0.0f)
		{
			// 上向きの速さを 0 に戻す(戻さないと、天井に押しつけられたまま、速さが減るまで張り付いてしまう)
			m_verticalSpeed = 0.0f;
		}
	}

	// 歩いた距離を足していき、歩幅ごとに足跡を付ける
	void Player::UpdateFootprints(const Vec3& movement)
	{
		Vec3 horizontal = movement;
		horizontal.y = 0.0f;
		const float distance = horizontal.length();
		// 床でも、階段や箱の上でも付ける。どの面に付くかは、SurfaceOverlay が足の下を調べて決める
		if (!m_isGrounded || distance <= FootprintMinMovement)
		{
			return;
		}

		m_walkedDistance += distance;
		const float stride = m_input.IsDashing() ? RunStride : WalkStride;
		if (m_walkedDistance < stride)
		{
			return;
		}
		m_walkedDistance -= stride;

		const std::shared_ptr<GameStage> gameStage = GetTypedStage<GameStage>();
		if (!gameStage)
		{
			return;
		}
		// つま先は進む向き。右の向きは、進む向きを Y 軸まわりに 90 度回した向き
		const Vec3 direction = horizontal * (1.0f / distance);
		const Vec3 right(direction.z, 0.0f, -direction.x);
		const float side = m_isNextFootLeft ? -FootprintSideOffset : FootprintSideOffset;
		const DecalKind kind = m_isNextFootLeft ? DecalKind::LeftFoot : DecalKind::RightFoot;
		gameStage->GetSurfaceOverlay()->AddFootprint(kind, GetPosition() + right * side, direction, FootprintSize, GetThis<GameObject>());
		m_isNextFootLeft = !m_isNextFootLeft;
	}

	// 詠唱を進める
	void Player::UpdateSpell(float deltaSeconds)
	{
		// 詠唱の途中でも、形を入れ替えられる
		if (m_input.IsCastShapeTriggered())
		{
			m_spellCaster.ToggleShape();
		}
		const bool isReleasedFull = m_spellCaster.Update(m_input.IsCastHeld(), deltaSeconds);

		const std::shared_ptr<GameStage> gameStage = GetTypedStage<GameStage>();
		if (!gameStage)
		{
			return;
		}
		// 範囲は、見た目と判定で同じ物を使う
		const SpellArea area = m_spellCaster.CalculateArea(GetPosition(), GetForward());
		// 満ちた状態で離したら、発動する
		if (isReleasedFull)
		{
			gameStage->CastSpell(area, m_spellCaster.GetShape(), GetThis<GameObject>());
		}

		const std::shared_ptr<SurfaceOverlay> overlay = gameStage->GetSurfaceOverlay();
		if (m_spellCaster.IsCasting())
		{
			// 魔法陣は、足元の高さの面に出す
			const Vec3 position = GetPosition();
			overlay->ShowCastCircle(Vec3(position.x, m_groundHeight, position.z), m_spellCaster.GetProgress());
			overlay->ShowArea(area, m_spellCaster.GetProgress());
			// STEP9: 詠唱している間は、範囲の中の霧も薄くする
			gameStage->GetFog()->SetCastClearing(area);
		}
		else
		{
			overlay->HideCast();
		}
	}

	// STEP3: 霧の種類を次へ
	void Player::ToggleFogMode()
	{
		const std::shared_ptr<GameStage> gameStage = GetTypedStage<GameStage>();
		if (!gameStage)
		{
			return;
		}
		gameStage->GetFog()->ToggleMode();
	}

	// STEP9: 霧に、足元の位置を渡す
	void Player::UpdateFog()
	{
		const std::shared_ptr<GameStage> gameStage = GetTypedStage<GameStage>();
		if (!gameStage)
		{
			return;
		}
		gameStage->GetFog()->SetFollow(GetPosition());
	}

	// 縦の速さを、上向きの速さ(JumpSpeed)にする。床に立っているときだけ跳べる
	void Player::Jump()
	{
		// 空中で押されても、何もしない(空中で何度でも跳べてしまわないように)
		if (!m_isGrounded)
		{
			return;
		}

		m_verticalSpeed = JumpSpeed;
		// 跳んだので、もう床には立っていない。このフレームのアニメーションの選択にも使うので、ここで false にする
		m_isGrounded = false;
	}

	// 経過時間(秒)ぶんだけ、縦の速さを重力で変える。
	// 落ちる速さは一定ではなく、重力で毎フレーム増えていく。
	// この重力は騎士だけの物。物理のキャラクターは、世界の重力(Stage::SetPhysicsGravity)を受けない。
	// 落ちる量は、使う側(ここ)が決めて、Move で渡す
	void Player::ApplyGravity(float deltaSeconds)
	{
		// 速さ(m/秒) += 加速度(m/秒^2) × 経過時間(秒)
		m_verticalSpeed += GravityAcceleration * deltaSeconds;
	}

	// 床の外へ落ちて、FallLimitY より下まで来たら、最初の位置に戻す(落ち続けて見えなくならないように)
	void Player::ResetIfFallen()
	{
		if (GetPosition().y < FallLimitY)
		{
			ResetPosition();
		}
	}

	// 進む方向に体を向ける
	void Player::FaceDirection(const Vec3& direction)
	{
		// 止まっているとき(長さ0)は向きが決まらないので、今の向きのままにする。
		// スティックが遊びの中にあるときは、PlayerInput がちょうど 0 を返す
		if (direction.length() == 0.0f)
		{
			return;
		}

		// モデルの正面は -Z。Y 軸まわりに θ(ラジアン)回すと、正面は (-sinθ, 0, -cosθ) を向く
		// (BaseCross の Y 回転は、X 軸を Z のマイナス側へ回す)。
		// これを direction に合わせると θ = atan2(-direction.x, -direction.z) になる。
		// 向きはすぐに切り替える(なめらかに回すのは、補間を学ぶ第17回で扱う)。
		// 土台の SetYawDegrees は度で受け取るので、atan2 が返したラジアンを度に変換して渡す
		const float rotationYRadians = std::atan2(-direction.x, -direction.z);
		SetYawDegrees(XMConvertToDegrees(rotationYRadians));
	}

	// 今の状況から、再生すべきアニメーションのキーを1つ返す。切り替えの条件はここだけに書く
	std::wstring Player::SelectAnimation(const Vec3& moveDirection) const
	{
		// 床に立っていない(跳んでいる・落ちている)間は、ほかの条件よりも優先して空中の姿勢にする
		if (!m_isGrounded)
		{
			return AnimationKey::Air;
		}

		// 動いていない(長さ0)なら待機
		if (moveDirection.length() == 0.0f)
		{
			return AnimationKey::Idle;
		}

		// ダッシュ中なら走り、それ以外は歩き
		if (m_input.IsDashing())
		{
			return AnimationKey::Run;
		}
		return AnimationKey::Walk;
	}

	// 今再生しているものと違うときだけ、アニメーションを切り替える
	void Player::ChangeAnimation(const std::wstring& animationKey)
	{
		// Play は呼ぶたびに最初から再生し直すので、毎フレーム呼ぶと最初の姿勢で止まって見える。
		// 今のクリップの名前は Animator が覚えているので、自分で覚える変数は要らない
		const auto animator = GetComponent<Animator>();
		if (animator->GetCurrentClipName() != animationKey)
		{
			animator->Play(animationKey, AnimationFadeSeconds);
		}
	}

	// 近くに剣が落ちていれば拾って、右手に持つ
	void Player::TryPickUp()
	{
		// すでに持っているときは拾わない(手は1つしかない)
		if (GetHeldSword())
		{
			return;
		}

		// 剣は、自分でステージの武器のグループ(SharedKey::Weapons)に入っている。ステージの型は知らなくてよい。
		// false を渡すと、グループがまだ無い(剣を1本も置いていない)ときに例外にならず、nullptr が返る
		const std::shared_ptr<GameObjectGroup> weaponGroup = GetStage()->GetSharedObjectGroup(SharedKey::Weapons, false);
		if (!weaponGroup)
		{
			return;
		}

		// グループは weak_ptr の一覧。lock() で shared_ptr にして、片付けられた物(nullptr)は飛ばす。
		// 武器は剣だけとは限らないので、dynamic_pointer_cast で剣として取り出す(剣でなければ nullptr)。
		// 水平の距離が拾える範囲の中で、一番近い剣を選ぶ
		std::shared_ptr<Sword> sword;
		float nearestDistance = 0.0f;
		for (const std::weak_ptr<GameObject>& weakObject : weaponGroup->GetGroupVector())
		{
			const std::shared_ptr<Sword> candidate = std::dynamic_pointer_cast<Sword>(weakObject.lock());
			if (!candidate)
			{
				continue;
			}
			Vec3 toCandidate = candidate->GetPosition() - GetPosition();
			toCandidate.y = 0.0f;
			const float distance = toCandidate.length();
			if (distance > PickUpRange)
			{
				continue;
			}
			// 最初に見つけた剣か、今までより近い剣なら、選び直す
			if (!sword || distance < nearestDistance)
			{
				sword = candidate;
				nearestDistance = distance;
			}
		}
		// 拾える範囲に剣が無ければ、拾わない
		if (!sword)
		{
			return;
		}

		// 右手のボーンに取り付ける。取り付けると、剣の位置と向きは、毎フレーム Animator がボーンに合わせて上書きする。
		// どのボーンで持つか(BoneKey::RightHand)は持つ側の Player が決め、ボーンからのずらし方(GetGripOffset)は剣が教えてくれる。
		// 最後の false は「ボーンの大きさを引き継がない」。剣は自分の大きさ(Sword が決めた倍率)のまま持たれる
		const auto animator = GetComponent<Animator>();
		animator->AttachObject(BoneKey::RightHand, sword, sword->GetGripOffset(), false);
		sword->SetHeld(true);
		m_sword = sword;
	}

	// 剣を持っていれば、振る動きを始める
	void Player::StartAttack()
	{
		// 持っていないときは何もしない。振っている途中で押しても、最初からやり直さない
		if (!GetHeldSword() || m_isAttacking)
		{
			return;
		}

		// 1回だけ再生する(loop を false にする)。ループのままだと、終わらずに振り続ける。
		// 歩き・走り・待機はベース層(0 番)のまま続くので、脚は止まらない
		GetComponent<Animator>()->Play(AnimationKey::Attack, AttackFadeSeconds, false, m_attackLayer);
		m_isAttacking = true;
		// 新しい振りが始まるので、前の振りで叩いた物の覚えを空にする
		m_hitObjects.clear();
		// 前のフレームの剣先を、今の剣先で初期化する。振り始めに、前に振ったときの古い位置から線を引かないため
		m_previousTipPosition = GetHeldSword()->GetTipPosition();
	}

	// 振る動きが終わったら、元の動きに戻す
	void Player::UpdateAttack()
	{
		if (!m_isAttacking)
		{
			return;
		}

		// 振っている間だけ、当たりを調べる(攻撃が当たる時間でなければ、中で何もしない)
		CheckAttackHit();

		// 1回だけの再生が最後まで来て、混ぜ合わせも済んだら true になる
		const auto animator = GetComponent<Animator>();
		if (animator->IsFinished(m_attackLayer))
		{
			// 終わった時点では、動きは最後の姿勢で止まったまま、重みが 1 で残っている(実測: 終わりで正規化した時刻が 1.0、重みが 1.0)。
			// そのままだと上半身を上書きし続けるので、重みを 0 に向けて下げて、元の動きに戻す
			animator->Stop(m_attackLayer, AttackFadeSeconds);
			m_isAttacking = false;
		}
	}

	// 剣が、叩かれる物(樽・Dynamic の箱)に届いていれば、その物を叩く
	void Player::CheckAttackHit()
	{
		const std::shared_ptr<Sword> sword = GetHeldSword();
		if (!sword)
		{
			return;
		}

		// 剣の今の姿勢(刃の付け根と剣先)。この姿勢は1フレーム前の物。Player::OnUpdate は Animator の更新より先に動くので、
		// Animator がまだこのフレームの姿勢に剣を動かしていないため。次に読む正規化した時刻も同じ1フレーム前の物なので、時刻と姿勢はずれない
		const Vec3 tipPosition = sword->GetTipPosition();
		const Vec3 basePosition = sword->GetBladeBasePosition();
		// 前のフレームの剣先を取り出して、すぐに今の剣先で覚え直す。攻撃が当たる時間でなくても毎フレーム覚え直すので、
		// 攻撃が当たる時間になった最初のフレームでも、剣先が「1フレームで通った道」だけが調べられる
		const Vec3 previousTipPosition = m_previousTipPosition;
		m_previousTipPosition = tipPosition;

		// 攻撃が当たる時間でなければ調べない。構えただけ、振り終わりの戻りだけでは、当たらない
		const double progress = GetComponent<Animator>()->GetNormalizedTime(m_attackLayer);
		if (progress < HitWindowStart || progress > HitWindowEnd)
		{
			return;
		}

		// ステージの一覧から、叩かれる物(Hittable)だけを取り出して、1つずつ調べる。樽も箱も、同じ手順で調べる。
		// 当たりの調べ方は、線分と物の真ん中との距離。Physics::SphereCast も使えるが、使わなかった。
		// SphereCast は、道の上で最初に当たった1つしか返さない。1回の振りで、並んだ箱に何個も当てたいので、1つずつ距離を調べるほうが向いている。
		// 箱の数(壁は84個)ぶんの距離の計算は、攻撃が当たる時間の間(約8フレーム)だけなので軽い
		for (const std::shared_ptr<GameObject>& object : GetStage()->GetGameObjectVec())
		{
			const std::shared_ptr<Hittable> hittable = std::dynamic_pointer_cast<Hittable>(object);
			// 叩かれる物でないものは飛ばす。動かない箱(床・階段など)も、CanBeHit が false なので飛ばす。
			// 今の振りで、もう叩いた物も飛ばす。攻撃が当たる時間は何フレームも続くので、これが無いと、1回目で飛ばした樽を、すぐ次のフレームでまた叩いて壊してしまう
			// (実測: 1回の振りの中で、1フレーム目に飛ばし、次のフレームで壊した)。箱も、毎フレーム力が加わって飛びすぎる。
			// (A2 までは、叩いた樽がすぐ壊れてステージの一覧から外れたので、覚えなくてよかった)
			if (!hittable || !hittable->CanBeHit() || IsAlreadyHitInThisSwing(object))
			{
				continue;
			}

			// 調べる線分は2本。どちらかが物の真ん中から「物の半径 + 余裕」以内なら、当たり。
			// 1本目は、今の刃(付け根から剣先まで)。剣先だけでなく、刃の途中が物に掛かっても当たる。
			// 2本目は、剣先が前のフレームから今のフレームまでに通った道。速く振ると、剣先は1フレームで 0.7m ほど動くので、
			// 今の刃だけでは、そのあいだに物を通り過ぎたとき見逃す
			const Vec3 center = hittable->GetHitCenter();
			const float hitRadius = hittable->GetHitRadius() + SwordHitMargin;
			const float bladeDistance = DistanceToSegment(center, basePosition, tipPosition);
			const float pathDistance = DistanceToSegment(center, previousTipPosition, tipPosition);
			if (bladeDistance <= hitRadius || pathDistance <= hitRadius)
			{
				// 叩く向きは、騎士から物へ向かう水平の向き。高さの差は含めない(含めると、低い物は下向きに、高い物は上向きに飛んでしまう)。
				// 長さ0(真上や真下の物)では向きが決まらないので、normalize せず、0 のまま渡す(上向きだけに飛ぶ)
				Vec3 hitDirection = center - GetPosition();
				hitDirection.y = 0.0f;
				if (hitDirection.length() > 0.0f)
				{
					hitDirection.normalize();
				}
				// 叩く前の姿勢で、火花を出す位置を決める
				const Vec3 effectPosition = CalculateHitEffectPosition(*hittable, basePosition, tipPosition, GetForward(), hitDirection);
				m_hitObjects.push_back(object);
				hittable->TakeHit(hitDirection);

				// 当たった所に火花を出す。爆発は、1回の振りで最初に当たった物だけ(加算が重なって、真っ白になるのを防ぐ)
				const std::shared_ptr<GameStage> gameStage = GetTypedStage<GameStage>();
				if (gameStage)
				{
					gameStage->EmitHitEffect(effectPosition, m_hitObjects.size() == 1, GetThis<GameObject>());
				}
			}
		}
	}

	// この物を、今の振りですでに叩いたかどうかを返す
	bool Player::IsAlreadyHitInThisSwing(const std::shared_ptr<GameObject>& object) const
	{
		for (const std::weak_ptr<GameObject>& weakObject : m_hitObjects)
		{
			// 壊れて片付けられた物は、lock() が空になるので、一致しない
			if (weakObject.lock() == object)
			{
				return true;
			}
		}
		return false;
	}

	// 持っている剣を、プレイヤーの前の床に置く
	void Player::PutDownSword()
	{
		const std::shared_ptr<Sword> sword = GetHeldSword();
		if (!sword)
		{
			return;
		}

		// 空中では置かない。置く高さは足元の高さに合わせるので、跳んでいる間に置くと、床から浮いたまま回り続ける剣になる(剣には重力が掛からない)
		if (!m_isGrounded)
		{
			return;
		}

		// 振っている途中は置かない。置くと、手の剣が消えたまま、振る動きだけが最後まで続いてしまう
		if (m_isAttacking)
		{
			return;
		}

		// 足元の高さのまま前へ動かした点が、置く場所(床の点)になる。箱の上に立っていれば、箱の上に置かれる
		const Vec3 floorPosition = GetPosition() + GetForward() * PutDownDistance;

		// 手のボーンから外す。外さないと、Animator が毎フレーム、剣を手の位置に戻してしまう
		GetComponent<Animator>()->DetachObject(sword);
		sword->PutDown(floorPosition);
		// 借りるのをやめる。もう手に無いので、持っていない状態に戻る
		m_sword.reset();
	}

	// 今向いている向きを返す
	Vec3 Player::GetForward() const
	{
		// モデルの正面は -Z で、Y 軸まわりに θ 回すと (-sinθ, 0, -cosθ) を向く
		const float yawRadians = XMConvertToRadians(GetYawDegrees());
		return Vec3(-std::sin(yawRadians), 0.0f, -std::cos(yawRadians));
	}

	// 騎士の前の、胸の高さに、火花と爆発を出す
	void Player::EmitEffectInFront()
	{
		const std::shared_ptr<GameStage> gameStage = GetTypedStage<GameStage>();
		if (gameStage)
		{
			const Vec3 chest = GetPosition() + Vec3(0.0f, EffectHeight, 0.0f);
			const Vec3 forward = GetForward();
			// すぐ前に箱や壁があると、爆発がその中に出てしまう。胸から前へ線を飛ばし、当たったら面の手前に出す
			float distance = EffectDistance;
			PhysicsHit hit;
			if (Physics::Raycast(chest, forward, EffectDistance, hit, GetThis<GameObject>()))
			{
				distance = (std::max)(hit.distance - EffectSurfaceMargin, 0.0f);
			}
			gameStage->EmitButtonEffect(chest + forward * distance, GetThis<GameObject>());
		}
	}

	// 持っている剣を返す
	std::shared_ptr<Sword> Player::GetHeldSword() const
	{
		// 剣が片付けられていれば、lock() は空の shared_ptr を返す。拾う前の空の weak_ptr でも同じ
		return m_sword.lock();
	}

	// 最初の位置に戻す
	void Player::ResetPosition()
	{
		// Transform の位置を書き換えると、物理のキャラクターは、次の Move の前にそれに気づいて、ボディの位置を置き直す。
		// 書き換えたあと、そのフレームの Move までに別の動きが入らなければ、最初の位置から動き出す。
		// ResetPosition は、今の位置と前の位置の両方を設定する Transform の関数で、土台が覚えている m_transform を直接使う
		m_transform->ResetPosition(m_startPosition);
		// 落ちている途中で戻ることもあるので、縦の速さも 0 に戻す
		m_verticalSpeed = 0.0f;
		// 最初の位置は空中なので、床には立っていないことにする(立っていれば、次の Move が true にする)
		m_isGrounded = false;
		// 歩いた距離を数え直す
		m_walkedDistance = 0.0f;
		// 詠唱をやめる
		m_spellCaster.Cancel();
		m_groundHeight = FloorSetting::TopY;
	}

}
// end namespace basecross
