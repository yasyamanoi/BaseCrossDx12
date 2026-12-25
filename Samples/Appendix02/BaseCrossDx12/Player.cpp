/*!
@file Player.cpp
@brief プレイヤー(コントローラで動かすキャラクター) 実体
*/

#include "stdafx.h"
#include "Player.h"
// STEP1: 剣を触るために剣のクラスを使う
#include "Sword.h"
// STEP3: 当たった樽を壊すために使う
#include "Barrel.h"
// モデル・テクスチャ・アニメーションのキー
#include "ResourceKeys.h"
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
	// 体の衝突判定(カプセル)の大きさ。カプセルは、円柱の上下に半球を付けた形
	constexpr float BodyDiameter = 0.8f;			// 太さ=直径(m)
	// 円柱の部分の高さ(m)。上下の半球の中心どうしの距離で、半球は含まない。
	// 全高は 1.74 + 0.8 = 2.54m で、騎士の身長に合わせてある
	constexpr float BodyCylinderHeight = 1.74f;
	// 足元(Transform の位置)から、カプセルの中心までの高さ(m)。全高 2.54m の半分
	constexpr float BodyCenterHeight = 1.27f;
	// 衝突の法線の Y 成分がこの値より大きければ「下から支えられている(床や箱の上)」、-この値より小さければ「上から押さえられている(頭をぶつけた)」と見なす。
	// 法線の Y 成分は、面が真上を向いていれば 1、真横なら 0。0.7 は、面の傾きが約45度までなら床と見なす境目(cos45度 = 約0.71)
	constexpr float GroundNormalMinY = 0.7f;
	// 騎士のモデルのマテリアル(模様を貼る単位)の番号。マテリアルは1つだけなので 0
	constexpr size_t KnightMaterialIndex = 0;
	// STEP1: 剣を拾える距離(m)。足元どうしの水平の距離で測る(剣は床にあり、高さの差は拾えるかどうかに関係しないため)
	constexpr float PickUpRange = 1.2f;
	// STEP1: 剣を置くとき、プレイヤーの前(向いている方向)のどれだけ先(m)に置くか。拾える距離(PickUpRange)より近いので、置いたあとすぐ、同じ場所で拾い直せる
	constexpr float PutDownDistance = 0.8f;
	// STEP2: 振る動きのレイヤーの名前(Animator の中で区別するための名前)
	const std::wstring AttackLayerName = L"Attack";
	// STEP3: 攻撃が当たる時間(剣を振り下ろしている間のこと)。振る動き全体を 0(始まり)から 1(終わり)とした正規化した時刻で、始まりと終わりを決める。
	// 振る動きは、剣を右上へ振り上げて構える(0 から 0.33 まで)、右上から左下へ一気に振り下ろす(0.33 から 0.47 まで)、
	// 下ろしたままゆっくり戻っていく(0.47 から 1 まで)の3つの部分に分かれる。攻撃が当たる時間は、振り下ろす部分だけにする。
	// 実測(経過時間を 1/60 秒に固定): 0.33 のとき、剣先は高さ 1.45m で、ほぼ止まっている(1フレームに 0.01m)。
	// 0.47 までの8フレームで、剣先は高さ 0.21m まで下がり、横に 2.5m 動く(1フレームに最大 0.69m)。0.47 から先は、1フレームに 0.05m 以下しか動かない
	constexpr double HitWindowStart = 0.33;
	constexpr double HitWindowEnd = 0.47;
	// STEP3: 樽の半径(m)。樽は太さ(直径)が約 1m
	constexpr float BarrelRadius = 0.5f;
	// STEP3: 当たりの余裕(m)。刃には幅があるのに、線で調べるので、その分を足す。刃の太い所は片側 0.09m ほど(モデルの頂点で測った。0.01 倍して)
	constexpr float SwordHitMargin = 0.1f;
	// STEP3: 線分(刃や、剣先の通った道)が樽の真ん中からこの距離(m)以内に入ったら、当たったことにする
	constexpr float SwordHitRadius = BarrelRadius + SwordHitMargin;
	// STEP2: 振る動きを重ねる・外すときの、前の動きと混ぜ合わせる秒数
	constexpr float AttackFadeSeconds = 0.1f;
	// アニメーションを切り替えるとき、前の動きと混ぜ合わせる秒数(0なら即座に切り替わる)
	constexpr float AnimationFadeSeconds = 0.2f;

	// STEP3: 当たりの調べ方に使う小さな関数は、この Player.cpp の中だけで使うので、無名名前空間に入れる
	namespace
	{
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
		SetupShadow();
		SetupDraw();
		SetupAnimator();
		SetupTransform();
		SetupCollision();
	}

	// 更新処理
	void Player::OnUpdate(double delta)
	{
		// float への型変換は、土台の ToSeconds に任せる
		const float deltaSeconds = ToSeconds(delta);

		// STEP1: 入力の状態を、このフレームの分に更新する(ダッシュの切り替えが進む)。入力を答えてもらう前に、1度だけ呼ぶ
		m_input.Update();

		// スティックの入力を、カメラから見た向きに直す。移動・体の向き・アニメーションの選択は、すべてこの方向を使う
		const Vec3 moveDirection = CalculateMoveDirection();
		Move(moveDirection, deltaSeconds);
		FaceDirection(moveDirection);

		// STEP1: X を押した瞬間に、剣を持っていなければ近くの剣を拾い、持っていれば前に置く。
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

		// STEP2: A を押した瞬間に、剣を振る。振っている間は、終わったかどうかを毎フレーム調べる
		if (m_input.IsAttackTriggered())
		{
			StartAttack();
		}
		UpdateAttack();

		// B を押した瞬間に跳ぶ。そのあと Fall が、重力で上向きの速さを減らしていく
		if (m_input.IsJumpTriggered())
		{
			Jump();
		}
		Fall(deltaSeconds);

		if (m_input.IsResetTriggered())
		{
			ResetPosition();
		}

		// 今の状況に合うアニメーションを選んで、違うときだけ切り替える
		ChangeAnimation(SelectAnimation(moveDirection));

		// 床に立っているかどうかは、このあとの衝突判定が決め直す。立っていれば、押し戻したあとにコールバックが true にする
		m_isGrounded = false;
	}

	// 他の物にぶつかった最初のフレームに呼ばれる。ぶつかった相手の面の向きを見て処理する
	void Player::OnCollisionEnter(const CollisionPair& pair)
	{
		HandleCollision(pair);
	}

	// 他の物にぶつかり続けている間、毎フレーム呼ばれる。立っているだけのときも呼ばれ続ける
	void Player::OnCollisionExecute(const CollisionPair& pair)
	{
		HandleCollision(pair);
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

		// STEP2: 上半身だけに効く層を、ベース層の上に足す。マスクは上半身のボーンだけを 1(全部効かせる)にした物で、腰と両脚は 0。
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

	// 衝突判定(体の形)を用意する
	void Player::SetupCollision()
	{
		// カプセル(円柱の上下に半球を付けた形)の衝突判定を付ける。人の体に向いた形
		auto collision = AddComponent<CollisionCapsule>();
		collision->SetBaseDiameter(BodyDiameter);
		collision->SetBaseHeight(BodyCylinderHeight);
		// 形の中心は、ふつう Transform の位置(騎士の足元)に置かれる。そのままだと、形の下半分が足元より下にはみ出し、
		// そのぶん体が床から浮いてしまうので、形の中心を体の真ん中の高さへずらす
		collision->SetCenterOffset(Vec3(0.0f, BodyCenterHeight, 0.0f));
		// プレイヤーは壁や床にぶつかったら押し戻される側なので、Fixed にしない(Fixed の既定値は false だが、箱との違いが分かるよう書く)
		collision->SetFixed(false);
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

	// 移動方向から移動量を求めて、位置に足す
	void Player::Move(const Vec3& moveDirection, float deltaSeconds)
	{
		// STEP1: ダッシュしたいとき(RB で切り替えた間)は、速さを DashSpeedScale 倍にする
		float speed = MoveSpeed;
		if (m_input.IsDashing())
		{
			speed *= DashSpeedScale;
		}

		// 方向(長さ0から1) × 速さ(m/秒) × 経過時間(秒) = このフレームの移動量(m)。最大まで倒すと speed の速さになる
		const Vec3 movement = moveDirection * (speed * deltaSeconds);

		// 位置は制限しない。壁や箱にぶつかったときの押し戻しは、あとの衝突判定がする。
		// 床の端を越えて出たら、床が無いので、あとの Fall が落とす
		SetPosition(GetPosition() + movement);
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

	// 経過時間(秒)ぶんだけ、下に落とす。
	// 落ちる速さは一定ではなく、重力で毎フレーム増えていく。
	// 床に着いたかどうかは、ここでは調べない。あとの衝突判定が、床の上に押し戻してくれる
	void Player::Fall(float deltaSeconds)
	{
		// 速さ(m/秒) += 加速度(m/秒^2) × 経過時間(秒)。速さを先に更新してから、位置を動かす
		m_verticalSpeed += GravityAcceleration * deltaSeconds;

		Vec3 position = GetPosition();

		// 位置(m) += 速さ(m/秒) × 経過時間(秒) = このフレームで動く距離(m)
		position.y += m_verticalSpeed * deltaSeconds;

		SetPosition(position);

		// 床の外へ落ちて、FallLimitY より下まで来たら、最初の位置に戻す(落ち続けて見えなくならないように)
		if (position.y < FallLimitY)
		{
			ResetPosition();
		}
	}

	// ぶつかった相手の面の向き(法線)を見て、床の上に立った・頭をぶつけた、を処理する。
	// 押し戻す処理はライブラリがすでに済ませているので、ここでは「そのあと何をするか」だけを書く
	void Player::HandleCollision(const CollisionPair& pair)
	{
		// m_SrcHitNormal は、相手の面がこちらを押す向き(長さ1)。
		// 床や階段の上面なら真上 (0, 1, 0)、壁なら横向き、天井の下面なら真下 (0, -1, 0)
		const float normalY = pair.m_SrcHitNormal.y;

		if (normalY > GroundNormalMinY)
		{
			// 下から押し上げられている=床や箱の上に立っている。
			// 落ちる速さも 0 に戻す(戻さないと、立っている間も速さが増え続けてしまう)
			m_isGrounded = true;
			if (m_verticalSpeed < 0.0f)
			{
				m_verticalSpeed = 0.0f;
			}
		}
		else if (normalY < -GroundNormalMinY)
		{
			// 上から押し下げられている=頭をぶつけた。
			// 上向きの速さを 0 に戻す(戻さないと、天井に押しつけられたまま、速さが減るまで張り付いてしまう)
			if (m_verticalSpeed > 0.0f)
			{
				m_verticalSpeed = 0.0f;
			}
		}
		// 横からぶつかったとき(壁)は、何もしない。押し戻しはライブラリがしてくれて、壁に沿って滑る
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

	// STEP1: 近くに剣が落ちていれば拾って、右手に持つ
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

	// STEP2: 剣を持っていれば、振る動きを始める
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
		// STEP3: 前のフレームの剣先を、今の剣先で初期化する。振り始めに、前に振ったときの古い位置から線を引かないため
		m_previousTipPosition = GetHeldSword()->GetTipPosition();
	}

	// STEP2: 振る動きが終わったら、元の動きに戻す
	void Player::UpdateAttack()
	{
		if (!m_isAttacking)
		{
			return;
		}

		// STEP3: 振っている間だけ、当たりを調べる(攻撃が当たる時間でなければ、中で何もしない)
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

	// STEP3: 剣が樽に届いていれば、その樽を壊す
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

		// ステージの一覧から、樽だけを取り出して、1つずつ調べる
		for (const std::shared_ptr<GameObject>& object : GetStage()->GetGameObjectVec())
		{
			const std::shared_ptr<Barrel> barrel = std::dynamic_pointer_cast<Barrel>(object);
			// 樽でない物は飛ばす。壊れた樽はステージの一覧から外れるので、同じ樽を攻撃が当たる時間の間に何度も壊すことは無い
			if (!barrel)
			{
				continue;
			}

			// 調べる線分は2本。どちらかが樽の真ん中から SwordHitRadius 以内なら、当たり。
			// 1本目は、今の刃(付け根から剣先まで)。剣先だけでなく、刃の途中が樽に掛かっても当たる。
			// 2本目は、剣先が前のフレームから今のフレームまでに通った道。速く振ると、剣先は1フレームで 0.7m ほど動くので、
			// 今の刃だけでは、そのあいだに樽を通り過ぎたとき見逃す
			const Vec3 center = barrel->GetCenterPosition();
			const float bladeDistance = DistanceToSegment(center, basePosition, tipPosition);
			const float pathDistance = DistanceToSegment(center, previousTipPosition, tipPosition);
			if (bladeDistance <= SwordHitRadius || pathDistance <= SwordHitRadius)
			{
				barrel->Break();
			}
		}
	}

	// STEP1: 持っている剣を、プレイヤーの前の床に置く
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

		// STEP2: 振っている途中は置かない。置くと、手の剣が消えたまま、振る動きだけが最後まで続いてしまう
		if (m_isAttacking)
		{
			return;
		}

		// 向いている方向の前。モデルの正面は -Z で、Y 軸まわりに θ 回すと (-sinθ, 0, -cosθ) を向く
		const float yawRadians = XMConvertToRadians(GetYawDegrees());
		const Vec3 forward(-std::sin(yawRadians), 0.0f, -std::cos(yawRadians));
		// 足元の高さのまま前へ動かした点が、置く場所(床の点)になる。箱の上に立っていれば、箱の上に置かれる
		const Vec3 floorPosition = GetPosition() + forward * PutDownDistance;

		// 手のボーンから外す。外さないと、Animator が毎フレーム、剣を手の位置に戻してしまう
		GetComponent<Animator>()->DetachObject(sword);
		sword->PutDown(floorPosition);
		// 借りるのをやめる。もう手に無いので、持っていない状態に戻る
		m_sword.reset();
	}

	// STEP1: 持っている剣を返す
	std::shared_ptr<Sword> Player::GetHeldSword() const
	{
		// 剣が片付けられていれば、lock() は空の shared_ptr を返す。拾う前の空の weak_ptr でも同じ
		return m_sword.lock();
	}

	// 最初の位置に戻す
	void Player::ResetPosition()
	{
		// SetPosition だと、前のフレームの位置から一気に動いてきた扱いになる。戻った先が床に接していると、
		// 衝突判定が、動いてきた向きから押し戻そうとして、床の下へ押し出してしまうことがある。
		// ResetPosition は今の位置と前の位置の両方を設定するので、最初からそこにいた扱いになる
		// ResetPosition は Transform だけの関数なので、土台が覚えている m_transform を直接使う
		m_transform->ResetPosition(m_startPosition);
		// 落ちている途中で戻ることもあるので、縦の速さも 0 に戻す
		m_verticalSpeed = 0.0f;
		// 最初の位置は空中なので、床には立っていないことにする(立っていれば、このあとの衝突判定が true に付け直す)
		m_isGrounded = false;
	}

}
// end namespace basecross
