/*!
@file Player.cpp
@brief プレイヤー(コントローラで動かすキャラクター) 実体
*/

#include "stdafx.h"
#include "Player.h"
// モデル・テクスチャ・アニメーションのキー
#include "ResourceKeys.h"
// 当たった相手を Coin 型として扱うので読み込む
#include "Coin.h"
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
	// アニメーションを切り替えるとき、前の動きと混ぜ合わせる秒数(0なら即座に切り替わる)
	constexpr float AnimationFadeSeconds = 0.2f;
	// 弾を撃つ高さ(足元からの高さ。m)。胸の高さ(1.2m)だと、高さ約 1m の樽の上を越えてしまい、当たらないので、0.8m にした
	constexpr float MuzzleHeight = 0.8f;
	// 弾が生まれる位置の、体の中心から前方への距離(m)。体の半径(0.4m)より少し内側から出す。
	// 体と重なる位置なので、弾は撃った者を除外する(Bullet.cpp)
	constexpr float MuzzleDistance = 0.3f;
	// STEP1: 弾を撃つ間隔(秒)。RB を押し続けている間、この間隔で連射する
	constexpr float ShootIntervalSeconds = 0.1f;
	// STEP3: 用意しておく弾の数(個)。弾は Bullet.cpp の BulletLifeSeconds(1.5秒)の間、戻らずに飛び続けるので、
	// 1.5秒 ÷ 撃つ間隔 0.1秒 = 15発が同時に飛ぶ。それより多く、16個にする。
	// 寿命や間隔を変えたら、ここも見直す(足りないと、撃てない間ができる)
	constexpr int BulletPoolSize = 16;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	Player::Player(const std::shared_ptr<Stage>& stage, const Vec3& position) :
		GameObject(stage),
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
		// STEP3: 弾をまとめて作っておく。撃った者として、自分を渡す。GetThis は、自分を指す shared_ptr を作る
		m_bulletPool.Create(GetStage(), GetThis<GameObject>(), BulletPoolSize);
	}

	// 更新処理
	void Player::OnUpdate(double delta)
	{
		const float deltaSeconds = static_cast<float>(delta);

		// スティックの入力を、カメラから見た向きに直す。移動・体の向き・アニメーションの選択は、すべてこの方向を使う
		const Vec3 moveDirection = CalculateMoveDirection();
		Move(moveDirection, deltaSeconds);
		FaceDirection(moveDirection);

		// A を押した瞬間に跳ぶ。そのあと Fall が、重力で上向きの速さを減らしていく
		if (m_input.IsJumpTriggered())
		{
			Jump();
		}
		Fall(deltaSeconds);

		// STEP1: RB を押している間、決まった間隔で撃つ
		UpdateShooting(deltaSeconds);

		if (m_input.IsResetTriggered())
		{
			ResetPosition();
		}

		// 今の状況に合うアニメーションを選んで、違うときだけ切り替える
		ChangeAnimation(SelectAnimation(moveDirection));

		// 床に立っているかどうかは、このあとの衝突判定が決め直す。立っていれば、押し戻したあとにコールバックが true にする
		m_isGrounded = false;
	}

	// 他の物にぶつかった最初のフレームに呼ばれる。コインなら集め、それ以外は面の向きを見て処理する
	void Player::OnCollisionEnter(const CollisionPair& pair)
	{
		// 相手がコインなら、集めて終わり。コインは通り抜けるだけの物なので、床や壁の処理(HandleCollision)には進まない。
		// 進んでしまうと、コインの下から触れたときに「頭をぶつけた」と見なされて、ジャンプが途中で終わってしまう
		const std::shared_ptr<Coin> coin = GetCoin(pair);
		if (coin)
		{
			coin->Collect();
			++m_coinCount;
			return;
		}

		HandleCollision(pair);
	}

	// 他の物にぶつかり続けている間、毎フレーム呼ばれる。立っているだけのときも呼ばれ続ける
	void Player::OnCollisionExecute(const CollisionPair& pair)
	{
		HandleCollision(pair);
	}

	// これまでに集めたコインの数を返す
	int Player::GetCoinCount() const
	{
		return m_coinCount;
	}

	// STEP4: 使用中(飛んでいる)の弾の数を返す
	int Player::GetActiveBulletCount() const
	{
		return m_bulletPool.GetActiveCount();
	}

	// STEP4: 用意してある弾の数を返す
	int Player::GetBulletCount() const
	{
		return m_bulletPool.GetCount();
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
	}

	// 最初の位置を設定する
	void Player::SetupTransform()
	{
		auto transform = GetComponent<Transform>();
		transform->SetPosition(m_startPosition);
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
		// ダッシュしたいとき(ボタンを押している間)は、速さを DashSpeedScale 倍にする
		float speed = MoveSpeed;
		if (m_input.IsDashing())
		{
			speed *= DashSpeedScale;
		}

		// 方向(長さ0から1) × 速さ(m/秒) × 経過時間(秒) = このフレームの移動量(m)。最大まで倒すと speed の速さになる
		const Vec3 movement = moveDirection * (speed * deltaSeconds);

		// 位置は制限しない。壁や箱にぶつかったときの押し戻しは、あとの衝突判定がする。
		// 床の端を越えて出たら、床が無いので、あとの Fall が落とす
		auto transform = GetComponent<Transform>();
		transform->SetPosition(transform->GetPosition() + movement);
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

		auto transform = GetComponent<Transform>();
		Vec3 position = transform->GetPosition();

		// 位置(m) += 速さ(m/秒) × 経過時間(秒) = このフレームで動く距離(m)
		position.y += m_verticalSpeed * deltaSeconds;

		transform->SetPosition(position);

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

	// 当たった相手がコインならそのコインを返す。コインでなければ nullptr を返す
	std::shared_ptr<Coin> Player::GetCoin(const CollisionPair& pair) const
	{
		// 相手の衝突判定コンポーネントは weak_ptr で持っている。lock() で shared_ptr を取り出すが、
		// 相手がもう無ければ空(nullptr)になるので、使う前に必ず確かめる
		const std::shared_ptr<Collision> otherCollision = pair.m_Dest.lock();
		if (!otherCollision)
		{
			return nullptr;
		}

		// 相手は GameObject 型で受け取るが、Coin だけの関数 Collect を呼ぶには、Coin 型に直す必要がある。
		// 本当にコインなら dynamic_pointer_cast が成功して中身が入り、箱や球など別の物なら nullptr になる
		return std::dynamic_pointer_cast<Coin>(otherCollision->GetGameObject());
	}

	// STEP1: 撃つボタンを押している間、決まった間隔で撃つ
	void Player::UpdateShooting(float deltaSeconds)
	{
		// 次に撃てるまでの残り時間を減らす。0 以下になったら、減らすのをやめる。
		// 押していない間も減り続けると、押した直後に「たまった分」をまとめて撃ててしまう
		if (m_shootCooldownSeconds > 0.0f)
		{
			m_shootCooldownSeconds -= deltaSeconds;
		}

		// 押していて、撃てるとき。間隔を「足す」ので、フレームの区切りで出た端数も次に持ち越され、平均が間隔どおりになる
		if (m_input.IsShooting() && m_shootCooldownSeconds <= 0.0f)
		{
			Shoot();
			m_shootCooldownSeconds += ShootIntervalSeconds;
		}
	}

	// STEP3: 弾を撃つ。騎士の向いている前方に、プールの弾を撃つ
	void Player::Shoot()
	{
		auto transform = GetComponent<Transform>();

		// モデルの正面は -Z。GetForward は回転した後の +Z の向きを返すので、符号を逆にすると正面になる。
		// 弾は水平に飛ばしたいので Y を 0 にして、長さ1に直す
		Vec3 direction = -(transform->GetForward());
		direction.y = 0.0f;
		direction.normalize();

		// 弾が生まれる位置: 足元から MuzzleHeight 上、体の中心から前へ MuzzleDistance
		const Vec3 muzzlePosition = transform->GetPosition() + Vec3(0.0f, MuzzleHeight, 0.0f) + direction * MuzzleDistance;
		// STEP3: プールの空いている弾を撃つ。全部使用中のときは撃てないが、何もしない
		m_bulletPool.Fire(muzzlePosition, direction);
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
		// 向きはすぐに切り替える(なめらかに回すのは、補間を学ぶ第17回で扱う)
		const float rotationYRadians = std::atan2(-direction.x, -direction.z);
		GetComponent<Transform>()->SetRotation(0.0f, rotationYRadians, 0.0f);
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

	// 最初の位置に戻す
	void Player::ResetPosition()
	{
		// SetPosition だと、前のフレームの位置から一気に動いてきた扱いになる。戻った先が床に接していると、
		// 衝突判定が、動いてきた向きから押し戻そうとして、床の下へ押し出してしまうことがある。
		// ResetPosition は今の位置と前の位置の両方を設定するので、最初からそこにいた扱いになる
		GetComponent<Transform>()->ResetPosition(m_startPosition);
		// 落ちている途中で戻ることもあるので、縦の速さも 0 に戻す
		m_verticalSpeed = 0.0f;
		// 最初の位置は空中なので、床には立っていないことにする(立っていれば、このあとの衝突判定が true に付け直す)
		m_isGrounded = false;
	}

}
// end namespace basecross
