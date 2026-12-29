/*!
@file Player.cpp
@brief プレイヤー(コントローラで動かすキャラクター) 実体
*/

#include "stdafx.h"
#include "Player.h"
// 武器を触るために武器のクラスを使う
#include "Weapon.h"
// 剣閃を始める・終える
#include "WeaponTrail.h"
#include "WeaponTrailRenderer.h"
// 武器で叩かれる物(樽・壁の箱)を、同じ手順で叩くために使う
#include "Hittable.h"
// 軌道のアーチ
#include "ThrowArc.h"
// 投げる球
#include "ThrownBall.h"
// STEP6: 飛び上がった足元に衝撃波を出す。値はステージが持っている
#include "GameStage.h"
#include "TubeEffect.h"
// モデル・テクスチャ・アニメーションのキー
#include "ResourceKeys.h"
// 登れる段差の高さを、階段の設定から読む
#include "StageSettings.h"
// std::atan2 を使う
#include <cmath>
// 当たりを調べる線分の並び(std::vector)
#include <vector>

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
	// 武器を拾える距離(m)。足元どうしの水平の距離で測る(武器は床にあり、高さの差は拾えるかどうかに関係しないため)
	constexpr float PickUpRange = 1.2f;
	// 武器を置くとき、プレイヤーの前(向いている方向)のどれだけ先(m)に置くか。拾える距離(PickUpRange)より近いので、置いたあとすぐ、同じ場所で拾い直せる
	constexpr float PutDownDistance = 0.8f;
	// 前のフレームの刃から今の刃までを、この数に分けて調べる。
	// 今の刃と剣先の通った道の2本だけだと、速く振るときに、そのあいだの物を見逃す(両手剣の剣先は1フレームで最大 1.2m 動く)。
	// 両手剣を振って、騎士のまわりに樽を 5cm おきに置いた場合で、刃が通る 1763 か所のうち当たらなかった数を数えた:
	// 1(2本の線分だけ)では、経過時間 1/60 秒で 45 か所、1/30 秒で 185 か所。4 では 1 か所と 25 か所(刃がかすめるだけの所。届く範囲との差は 4cm 以内)
	constexpr int BladeSweepDivisions = 4;
	// 上半身のレイヤーの名前(Animator の中で区別するための名前)
	const std::wstring UpperBodyLayerName = L"UpperBody";
	// 上半身のレイヤーの動き(振る・構え)を重ねる・切り替える・外すときの、混ぜ合わせる秒数
	constexpr float UpperBodyFadeSeconds = 0.1f;
	// アニメーションを切り替えるとき、前の動きと混ぜ合わせる秒数(0なら即座に切り替わる)
	constexpr float AnimationFadeSeconds = 0.2f;
	// 投げる速さ(m/秒)。前へ進む速さと上向きの速さを別々に持ち、左トリガーの押し込みで、それぞれを最小と最大の間で混ぜる。
	// 押し込むほど、遠くへ、高く飛ぶ。床に立って投げると、球は、最小で体の約 1.6m 先に落ち(投げ始めから約 0.2m 上がる)、
	// 最大で約 6.5m 先に落ちる(約 2.9m 上がる)。どれも放物線の式の値。
	// 上向きの速さの最大は、いっぱいに押し込んでも、アーチが画面の上からはみ出ない高さにした(カメラがいつもの角度と距離のとき)
	constexpr float MinThrowForwardSpeed = 1.2f;
	constexpr float MaxThrowForwardSpeed = 3.5f;
	constexpr float MinThrowUpSpeed = 2.1f;
	constexpr float MaxThrowUpSpeed = 7.5f;
	// 投げ始めの位置。足元から、前へ ThrowStartForward、上へ ThrowStartHeight(m)。
	// 高さは騎士の胸のあたり(胸のボーン chest は、待機中、足元から 0.9〜1.0m)。
	// 前は、シェイプ(半径 0.4m)の外にする。中から始めると、投げた球が騎士自身にぶつかる
	constexpr float ThrowStartForward = 0.7f;
	constexpr float ThrowStartHeight = 1.0f;
	// 狙っている間の歩きの速さ(m/秒)。ダッシュ中でも、この速さになる。
	// 球が前へ進む速さのいちばん小さい値(MinThrowForwardSpeed = 1.2)より遅くして、前へ歩きながら弱く投げても、自分の球に追いついて当たらないようにする
	constexpr float AimMoveSpeed = 1.0f;

	// 当たりの調べ方に使う小さな型と関数は、この Player.cpp の中だけで使うので、無名名前空間に入れる
	namespace
	{
		// 当たりを調べる線分。a から b まで
		struct Segment
		{
			Vec3 a;
			Vec3 b;
		};

		// 前のフレームの刃(previousBase から previousTip)が、今の刃(base から tip)まで動くあいだに通った所を、線分の並びにする。
		// 途中の刃は、付け根をまっすぐ動かし、刃の向きを少しずつ変えて作る。剣先を直線で結ぶだけだと、弧を描いて動く剣先より内側を通ってしまう
		std::vector<Segment> MakeSweepSegments(const Vec3& previousBase, const Vec3& previousTip, const Vec3& base, const Vec3& tip)
		{
			const Vec3 previousBlade = previousTip - previousBase;
			const Vec3 blade = tip - base;
			const float bladeLength = blade.length();

			std::vector<Segment> segments;
			Vec3 lastTip = previousTip;
			for (int step = 1; step <= BladeSweepDivisions; ++step)
			{
				// 前のフレーム(0)から今のフレーム(1)までの、どこか
				const float ratio = static_cast<float>(step) / static_cast<float>(BladeSweepDivisions);
				const Vec3 middleBase = previousBase + (base - previousBase) * ratio;
				Vec3 direction = previousBlade + (blade - previousBlade) * ratio;
				// ちょうど反対向きの刃のあいだでは長さが 0 になって向きが決まらないので、今の刃の向きを使う
				if (direction.length() == 0.0f)
				{
					direction = blade;
				}
				direction.normalize();
				const Vec3 middleTip = middleBase + direction * bladeLength;
				segments.push_back({ middleBase, middleTip });		// 途中の刃
				segments.push_back({ lastTip, middleTip });			// 剣先が通った道
				lastTip = middleTip;
			}
			return segments;
		}

		// 点 point から、線分(a から b までの、まっすぐな線)までの、一番近い距離(m)を返す。
		// 線分の上の点は、a から b へ向かう向きを ab として、a + ab × t(t は 0 から 1)と書ける。
		// point に一番近い点の t は、a から point へのベクトルを ab に垂直に落とした長さで決まる。t が 0 から 1 の外なら、線分の端が一番近い
		float DistanceToSegment(const Vec3& point, const Vec3& a, const Vec3& b)
		{
			const Vec3 ab = b - a;
			const float lengthSquared = ab.dot(ab);
			// a と b が同じ場所(線分が点になっている)ときは、a までの距離。0 で割らないための分岐
			if (lengthSquared <= 0.0f)
			{
				return (point - a).length();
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
			return (point - (a + ab * t)).length();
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
		// STEP6: 騎士だと分かる印を付ける
		AddTag(TagKey::Player);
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

		// X を押した瞬間に、拾う・持ち替える・置くのどれかをする。
		// 1回の押しで起きるのは1つだけ(置いた武器を、同じ押しで拾い直すことは無い)
		if (m_input.IsPickUpTriggered())
		{
			HandleWeaponButton();
		}

		// A を押した瞬間に、武器を振る。振っている間は、終わったかどうかを毎フレーム調べる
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
		Move(moveDirection, deltaSeconds);
		ResetIfFallen();

		if (m_input.IsResetTriggered())
		{
			ResetPosition();
		}

		// このフレームで動いたあとの位置と向きで、アーチを作り直す
		UpdateAim();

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
		m_upperBodyLayer = animator->AddLayer(UpperBodyLayerName, AnimLayerBlend::Override, &upperBodyMask);
		animator->Stop(m_upperBodyLayer);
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
		// 狙っている間は、ダッシュ中でもゆっくり歩く。ダッシュの切り替えは覚えたままなので、左トリガーを離すと元の速さに戻る
		if (IsAiming())
		{
			speed = AimMoveSpeed;
		}
		else if (m_input.IsDashing())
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
		// STEP6: 飛び上がる足元に衝撃波を出す。Jump は Move より前に呼ばれるので、GetPosition はまだ飛び上がる前の足元。
		// 向きは省くので上向き。階段の上でも同じ
		const std::shared_ptr<GameStage> stage = GetTypedStage<GameStage>();
		if (stage)
		{
			stage->AddGameObject<TubeEffect>(GetPosition(), stage->GetShockwaveParams());
		}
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

		// ダッシュ中なら走り、それ以外は歩き。狙っている間は、ダッシュ中でも歩き
		if (m_input.IsDashing() && !IsAiming())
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

	// X ボタンが押されたときの処理
	void Player::HandleWeaponButton()
	{
		const std::shared_ptr<Weapon> nearbyWeapon = FindNearbyWeapon();
		if (!GetHeldWeapon())
		{
			// 手ぶらのときは、近くに武器があれば拾う
			if (nearbyWeapon)
			{
				HoldWeapon(nearbyWeapon);
			}
		}
		else if (nearbyWeapon)
		{
			SwapWeapon(nearbyWeapon);
		}
		else
		{
			PutDownWeapon();
		}
	}

	// 拾える距離の中にある、一番近い武器を返す
	std::shared_ptr<Weapon> Player::FindNearbyWeapon() const
	{
		// 武器は、自分でステージの武器のグループ(SharedKey::Weapons)に入っている。ステージの型は知らなくてよい。
		// false を渡すと、グループがまだ無い(武器を1本も置いていない)ときに例外にならず、nullptr が返る
		const std::shared_ptr<GameObjectGroup> weaponGroup = GetStage()->GetSharedObjectGroup(SharedKey::Weapons, false);
		if (!weaponGroup)
		{
			return nullptr;
		}

		// グループは weak_ptr の一覧。lock() で shared_ptr にして、片付けられた物(nullptr)は飛ばす。
		// グループの型は GameObject なので、dynamic_pointer_cast で武器として取り出す(武器でなければ nullptr)。
		// 水平の距離が拾える範囲の中で、一番近い武器を選ぶ
		// 手に持っている武器は、候補にしない。手の武器は、騎士のすぐそばにあるので、除かないと自分の武器を選んでしまう
		const std::shared_ptr<Weapon> heldWeapon = GetHeldWeapon();
		std::shared_ptr<Weapon> weapon;
		float nearestDistance = 0.0f;
		for (const std::weak_ptr<GameObject>& weakObject : weaponGroup->GetGroupVector())
		{
			const std::shared_ptr<Weapon> candidate = std::dynamic_pointer_cast<Weapon>(weakObject.lock());
			if (!candidate || candidate == heldWeapon)
			{
				continue;
			}
			// STEP3: 距離は床の点で測る。刺した武器は傾いているので、Transform の位置(柄の側)は、床の点から水平にずれている
			Vec3 toCandidate = candidate->GetFloorPosition() - GetPosition();
			toCandidate.y = 0.0f;
			const float distance = toCandidate.length();
			if (distance > PickUpRange)
			{
				continue;
			}
			// 最初に見つけた武器か、今までより近い武器なら、選び直す
			if (!weapon || distance < nearestDistance)
			{
				weapon = candidate;
				nearestDistance = distance;
			}
		}
		return weapon;
	}

	// 武器を右手に持つ
	void Player::HoldWeapon(const std::shared_ptr<Weapon>& weapon)
	{
		// 右手のボーンに取り付ける。取り付けると、武器の位置と向きは、毎フレーム Animator がボーンに合わせて上書きする。
		// どのボーンで持つか(BoneKey::RightHand)は持つ側の Player が決め、ボーンからのずらし方(GetGripOffset)は武器が教えてくれる。
		// 最後の false は「ボーンの大きさを引き継がない」。武器は自分の大きさ(WeaponData の倍率)のまま持たれる
		const auto animator = GetComponent<Animator>();
		animator->AttachObject(BoneKey::RightHand, weapon, weapon->GetGripOffset(), false);
		weapon->SetHeld(true);
		m_weapon = weapon;
		// 持った武器の構えにする
		ApplyWeaponStance();
	}

	// 武器を持っていれば、振る動きを始める
	void Player::StartAttack()
	{
		// 持っていないときは何もしない。振っている途中で押しても、最初からやり直さない
		const std::shared_ptr<Weapon> weapon = GetHeldWeapon();
		if (!weapon || m_isAttacking)
		{
			return;
		}

		// 1回だけ再生する(loop を false にする)。ループのままだと、終わらずに振り続ける。
		// 歩き・走り・待機はベース層(0 番)のまま続くので、脚は止まらない
		// どの動きで振るかは、持っている武器の武器種に聞く
		GetComponent<Animator>()->Play(weapon->GetStyle().attackClip, UpperBodyFadeSeconds, false, m_upperBodyLayer);
		m_isAttacking = true;
		// 新しい振りが始まるので、前の振りで叩いた物の覚えを空にする
		m_hitObjects.clear();
		// 前のフレームの刃を、今の刃で初期化する。振り始めに、前に振ったときの古い位置から線を引かないため
		m_previousBasePosition = weapon->GetBladeBasePosition();
		m_previousTipPosition = weapon->GetTipPosition();
		// 剣閃を始める。当たる時間だけでなく、振る動きの全体で出す
		const std::shared_ptr<WeaponTrailRenderer> trailRenderer = FindTrailRenderer();
		if (trailRenderer)
		{
			m_trail = trailRenderer->StartTrail(weapon);
		}
	}

	// 剣閃を描く物を返す
	std::shared_ptr<WeaponTrailRenderer> Player::FindTrailRenderer() const
	{
		return std::dynamic_pointer_cast<WeaponTrailRenderer>(GetStage()->GetSharedGameObject(SharedKey::WeaponTrails, false));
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
		if (animator->IsFinished(m_upperBodyLayer))
		{
			// 終わった時点では、動きは最後の姿勢で止まったまま、重みが 1 で残っている(実測: 終わりで正規化した時刻が 1.0、重みが 1.0)。
			// そのままだと上半身を上書きし続けるので、今の武器の構えに切り替える(構えが無ければ、レイヤーを外す)
			ApplyWeaponStance();
			m_isAttacking = false;
			// 剣閃の記録も、ここで終える
			const std::shared_ptr<WeaponTrail> trail = m_trail.lock();
			if (trail)
			{
				trail->End();
			}
		}
	}

	// 武器が、叩かれる物(樽・Dynamic の箱)に届いていれば、その物を叩く
	void Player::CheckAttackHit()
	{
		const std::shared_ptr<Weapon> weapon = GetHeldWeapon();
		if (!weapon)
		{
			return;
		}

		// 武器の今の姿勢(刃の付け根と剣先)。この姿勢は1フレーム前の物。Player::OnUpdate は Animator の更新より先に動くので、
		// Animator がまだこのフレームの姿勢に武器を動かしていないため。次に読む正規化した時刻も同じ1フレーム前の物なので、時刻と姿勢はずれない
		const Vec3 tipPosition = weapon->GetTipPosition();
		const Vec3 basePosition = weapon->GetBladeBasePosition();
		// 前のフレームの刃を取り出して、すぐに今の刃で覚え直す。攻撃が当たる時間でなくても毎フレーム覚え直すので、
		// 攻撃が当たる時間になった最初のフレームでも、刃が「1フレームで通った所」だけが調べられる
		// 瞬間移動した直後は、覚えている刃の代わりに今の刃を使い、移動の前と後を結ばない。
		// このとき読む今の刃は、移動した先の物になる(瞬間移動は当たりを調べたあとに起き、そのあとで Animator が武器を移動した先に置くため)
		const Vec3 previousBasePosition = m_isPreviousBladeStale ? basePosition : m_previousBasePosition;
		const Vec3 previousTipPosition = m_isPreviousBladeStale ? tipPosition : m_previousTipPosition;
		m_isPreviousBladeStale = false;
		m_previousBasePosition = basePosition;
		m_previousTipPosition = tipPosition;

		// 攻撃が当たる時間でなければ調べない。構えただけ、振り終わりの戻りだけでは、当たらない
		const double progress = GetComponent<Animator>()->GetNormalizedTime(m_upperBodyLayer);
		// 攻撃が当たる時間は武器種ごと、当たりの余裕は武器ごとの値を使う
		const WeaponStyle& style = weapon->GetStyle();
		if (progress < style.hitWindowStart || progress > style.hitWindowEnd)
		{
			return;
		}

		// 刃が前のフレームから今のフレームまでに通った所を、線分の並びにする
		const std::vector<Segment> segments = MakeSweepSegments(previousBasePosition, previousTipPosition, basePosition, tipPosition);

		// ステージの一覧から、叩かれる物(Hittable)だけを取り出して、1つずつ調べる。樽も箱も、同じ手順で調べる。
		// 当たりの調べ方は、線分と物の真ん中との距離。Physics::SphereCast も使えるが、使わなかった。
		// SphereCast は、道の上で最初に当たった1つしか返さない。1回の振りで、並んだ箱に何個も当てたいので、1つずつ距離を調べるほうが向いている。
		// 箱の数(壁は84個)ぶんの距離の計算は、攻撃が当たる時間の間だけ(1/60 秒で、片手剣は約8フレーム、両手剣は約15フレーム)なので軽い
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

			// 線分のどれか1本でも、物の真ん中から「物の半径 + 余裕」以内なら、当たり。
			// 剣先だけでなく、刃の途中が物に掛かっても当たる
			const Vec3 center = hittable->GetHitCenter();
			const float hitRadius = hittable->GetHitRadius() + weapon->GetHitMargin();
			bool isHit = false;
			for (const Segment& segment : segments)
			{
				if (DistanceToSegment(center, segment.a, segment.b) <= hitRadius)
				{
					isHit = true;
					break;
				}
			}
			if (isHit)
			{
				// 叩く向きは、騎士から物へ向かう水平の向き。高さの差は含めない(含めると、低い物は下向きに、高い物は上向きに飛んでしまう)。
				// 長さ0(真上や真下の物)では向きが決まらないので、normalize せず、0 のまま渡す(上向きだけに飛ぶ)
				Vec3 hitDirection = center - GetPosition();
				hitDirection.y = 0.0f;
				if (hitDirection.length() > 0.0f)
				{
					hitDirection.normalize();
				}
				m_hitObjects.push_back(object);
				hittable->TakeHit(hitDirection);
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

	// 手の武器を、床の点に置く。持ち替えるときと、前に置くときの両方で使う
	void Player::ReleaseWeapon(const Vec3& floorPosition)
	{
		const std::shared_ptr<Weapon> weapon = GetHeldWeapon();
		if (!weapon)
		{
			return;
		}

		// 手のボーンから外す。外さないと、Animator が毎フレーム、武器を手の位置に戻してしまう
		GetComponent<Animator>()->DetachObject(weapon);
		weapon->PutDown(floorPosition);
		// 騎士を描いていないときに置くと、武器も描かれないままになる。置いた武器は、手を離れたので、いつも描く
		weapon->SetDrawActive(true);
		// 借りるのをやめる。もう手に無いので、持っていない状態に戻る
		m_weapon.reset();
	}

	// 手の武器を手放せるかを返す
	bool Player::CanReleaseWeapon() const
	{
		// 空中では置かない。置く高さは足元の高さに合わせるので、跳んでいる間に置くと、床から浮いた所に刺さった形の武器になる(武器には重力が掛からない)。
		// 振っている途中は置かない。置くと、手の武器が消えたまま、振る動きだけが最後まで続いてしまう
		return m_isGrounded && !m_isAttacking;
	}

	// 持っている武器を、プレイヤーの前の床に置く
	void Player::PutDownWeapon()
	{
		if (!GetHeldWeapon() || !CanReleaseWeapon())
		{
			return;
		}

		// 足元の高さのまま前へ動かした点が、置く場所(床の点)になる。箱の上に立っていれば、箱の上に置かれる
		ReleaseWeapon(GetPosition() + GetForward() * PutDownDistance);
		// 手ぶらになったので、構えを外す
		ApplyWeaponStance();
	}

	// 持っている武器と、nextWeapon を持ち替える
	void Player::SwapWeapon(const std::shared_ptr<Weapon>& nextWeapon)
	{
		if (!CanReleaseWeapon())
		{
			return;
		}

		// 置く場所は、次に持つ武器があった床の点。先に聞いておく(持つと、位置が手の位置に変わる)
		const Vec3 floorPosition = nextWeapon->GetFloorPosition();
		ReleaseWeapon(floorPosition);
		// 構えは、HoldWeapon の中で、新しい武器に合わせる
		HoldWeapon(nextWeapon);
	}

	// 上半身のレイヤーを、今の武器の構えに合わせる。
	// 持ったとき・振り終わったとき・置いたときの3か所で呼ぶ。「今の武器の構えは何か」を決めるのは、この関数だけ
	void Player::ApplyWeaponStance()
	{
		const std::shared_ptr<Weapon> weapon = GetHeldWeapon();
		const auto animator = GetComponent<Animator>();
		if (weapon && !weapon->GetStyle().idleClip.empty())
		{
			// 繰り返し再生する(loop を true にする)。外していたレイヤーも、Play すると重みが 1 に戻っていく。
			// 前の動きがあれば、混ぜ合わせながら切り替わる
			animator->Play(weapon->GetStyle().idleClip, UpperBodyFadeSeconds, true, m_upperBodyLayer);
		}
		else
		{
			// 重みを 0 に向けて下げて、ベース層(歩き・走り・待機)の動きだけに戻す
			animator->Stop(m_upperBodyLayer, UpperBodyFadeSeconds);
		}
	}

	// 持っている武器を返す
	std::shared_ptr<Weapon> Player::GetHeldWeapon() const
	{
		// 武器が片付けられていれば、lock() は空の shared_ptr を返す。拾う前の空の weak_ptr でも同じ
		return m_weapon.lock();
	}

	// 今のシェイプ(カプセル)の位置と大きさを返す
	Player::BodyCapsule Player::GetBodyCapsule() const
	{
		// カプセルの中心の線分は、円柱の部分(半球を含まない)。中心は足元から BodyCenterHeight の高さで、円柱の高さの半分だけ上下に伸びる
		const Vec3 center = GetPosition() + Vec3(0.0f, BodyCenterHeight, 0.0f);
		const float halfCylinder = BodyCylinderHeight / 2.0f;
		BodyCapsule capsule;
		capsule.bottom = center - Vec3(0.0f, halfCylinder, 0.0f);
		capsule.top = center + Vec3(0.0f, halfCylinder, 0.0f);
		capsule.radius = BodyDiameter / 2.0f;
		return capsule;
	}

	// 騎士と、持っている武器を、描くか描かないかを切り替える
	void Player::SetBodyVisible(bool visible)
	{
		SetDrawActive(visible);
		// 持っている武器も同じにする。持っていなければ、何もしない
		const std::shared_ptr<Weapon> weapon = GetHeldWeapon();
		if (weapon)
		{
			weapon->SetDrawActive(visible);
		}
		// 剣閃も同じにする。騎士と武器を描かないときに、帯だけが宙に残って見えないようにする
		const std::shared_ptr<WeaponTrailRenderer> trailRenderer = FindTrailRenderer();
		if (trailRenderer)
		{
			trailRenderer->SetDrawActive(visible);
		}
	}

	// 狙っている間は、アーチを描く
	void Player::UpdateAim()
	{
		// false を渡すと、アーチがステージに無いときは例外にならず、nullptr が返る
		const std::shared_ptr<ThrowArc> arc = std::dynamic_pointer_cast<ThrowArc>(GetStage()->GetSharedGameObject(SharedKey::ThrowArc, false));
		if (!arc)
		{
			return;
		}

		const float strength = m_input.GetThrowStrength();
		// 左トリガーを離しているときと、狙えないときは、描かない
		if (strength <= 0.0f || !CanAim())
		{
			arc->Hide();
			return;
		}
		// アーチと球で、同じ始まりの位置と速度を使う。別々に計算すると、片方だけ直したときに、球がアーチから外れる
		const Vec3 startPosition = CalculateThrowStart();
		const Vec3 velocity = CalculateThrowVelocity(strength);
		// 壁に体を寄せていると、投げ始めの位置が、壁の中や向こう側になる。そのときは狙えないことにする(アーチを出さず、投げない)
		if (IsThrowStartBlocked(startPosition))
		{
			arc->Hide();
			return;
		}
		arc->Show(startPosition, velocity, GetThis<Player>());
		if (m_input.IsThrowTriggered())
		{
			GetStage()->AddGameObject<ThrownBall>(startPosition, velocity);
		}
	}

	// 狙えるかどうかを返す
	bool Player::CanAim() const
	{
		return m_isGrounded && !m_isAttacking;
	}

	// 狙っているかどうかを返す。狙える状態で、左トリガーを押し込んでいるとき(投げ始めがふさがって、アーチが出ないときも含む)
	bool Player::IsAiming() const
	{
		return CanAim() && m_input.GetThrowStrength() > 0.0f;
	}

	// 投げ始めの位置までがふさがっているかを返す
	bool Player::IsThrowStartBlocked(const Vec3& startPosition)
	{
		// 体の真ん中は、シェイプ(半径 0.4m)の中にあるので、壁の中には無い。そこから、投げる球を投げ始めの位置まで動かして調べる。
		// 自分のシェイプには当たらないことにする
		const Vec3 bodyCenter = GetPosition() + Vec3(0.0f, BodyCenterHeight, 0.0f);
		PhysicsHit hit;
		return ThrowArc::CastBall(bodyCenter, startPosition, GetThis<Player>(), hit);
	}

	// 向いている水平の向きを返す
	Vec3 Player::GetForward() const
	{
		// モデルの正面は -Z で、Y 軸まわりに θ 回すと (-sinθ, 0, -cosθ) を向く
		const float yawRadians = XMConvertToRadians(GetYawDegrees());
		return Vec3(-std::sin(yawRadians), 0.0f, -std::cos(yawRadians));
	}

	// 投げ始めの位置を返す
	Vec3 Player::CalculateThrowStart() const
	{
		return GetPosition() + GetForward() * ThrowStartForward + Vec3(0.0f, ThrowStartHeight, 0.0f);
	}

	// 始めの速度を返す
	Vec3 Player::CalculateThrowVelocity(float strength) const
	{
		const float forwardSpeed = MinThrowForwardSpeed + (MaxThrowForwardSpeed - MinThrowForwardSpeed) * strength;
		const float upSpeed = MinThrowUpSpeed + (MaxThrowUpSpeed - MinThrowUpSpeed) * strength;
		return GetForward() * forwardSpeed + Vec3(0.0f, upSpeed, 0.0f);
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
		// 覚えている前のフレームの刃は、移動する前の場所の物になる。そのまま使うと、移動の前と後の間にある物に当たる。
		// ここで武器の位置を読んで覚え直しても、Animator がまだ武器を動かしていないので、移動する前の位置が返る。そのため、印だけを付ける
		m_isPreviousBladeStale = true;

		// 瞬間移動の前の記録と、後の記録を結ぶと、長い帯になる。帯を消して、振っている途中なら、移動した先から始め直す
		const std::shared_ptr<WeaponTrailRenderer> trailRenderer = FindTrailRenderer();
		if (trailRenderer)
		{
			trailRenderer->ClearTrails();
			const std::shared_ptr<Weapon> weapon = GetHeldWeapon();
			if (m_isAttacking && weapon)
			{
				m_trail = trailRenderer->StartTrail(weapon);
			}
		}
	}

}
// end namespace basecross
