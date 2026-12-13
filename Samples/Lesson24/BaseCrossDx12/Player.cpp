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
// 当たった相手を MovingFloor 型として扱うので読み込む
#include "MovingFloor.h"
// STEP4: 当たった相手を Enemy 型として扱うので読み込む
#include "Enemy.h"
// 角度を目標へ近づける割合を 1 までに収める std::min を使う
#include <algorithm>
// STEP5: 向きの計算(自由関数)
#include "Steering.h"
// 音の音量
#include "SoundSettings.h"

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
	// 弾を撃つ間隔(秒)。RB を押し続けている間、この間隔で連射する
	constexpr float ShootIntervalSeconds = 0.1f;
	// 用意しておく弾の数(個)。弾は Bullet.cpp の BulletLifeSeconds(1.5秒)の間、戻らずに飛び続けるので、
	// 1.5秒 ÷ 撃つ間隔 0.1秒 = 15発が同時に飛ぶ。それより多く、16個にする。
	// 寿命や間隔を変えたら、ここも見直す(足りないと、撃てない間ができる)
	constexpr int BulletPoolSize = 16;
	// 体の向きの変わりやすさ(1/秒)。1フレームで、目標までの角度の差のうち、「この値 × 経過時間(秒)」の割合だけ近づく。
	// 大きいほど速く向きが変わり、小さいほどゆっくり回る。60fps(1フレーム 1/60秒)なら、15 × 1/60 = 0.25 で、差の4分の1ずつ近づく
	constexpr float TurnSharpness = 15.0f;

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
		// 弾をまとめて作っておく。撃った者として、自分を渡す。GetThis は、自分を指す shared_ptr を作る
		m_bulletPool.Create(GetStage(), GetThis<GameObject>(), BulletPoolSize);
	}

	// 更新処理
	void Player::OnUpdate(double delta)
	{
		const float deltaSeconds = static_cast<float>(delta);

		// 動く床に乗っていたら、床が動いた分だけ、先に一緒に動く。床から離れて空中にいるときは、床から受け継いだ速さで進む。
		// このあとの移動の計算より先にすると、運ばれた位置から歩き始める
		CarryByFloor(deltaSeconds);

		// スティックの入力を、カメラから見た向きに直す。移動・体の向き・アニメーションの選択は、すべてこの方向を使う
		const Vec3 moveDirection = CalculateMoveDirection();
		Move(moveDirection, deltaSeconds);
		FaceDirection(moveDirection, deltaSeconds);

		// A を押した瞬間に跳ぶ。そのあと Fall が、重力で上向きの速さを減らしていく
		if (m_input.IsJumpTriggered())
		{
			Jump();
		}
		Fall(deltaSeconds);

		// RB を押している間、決まった間隔で撃つ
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

	// 他の物にぶつかった最初のフレームに呼ばれる。STEP4: コインなら集め、敵なら捕まったことを覚え、それ以外は面の向きを見て処理する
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

		// STEP4: 相手が敵なら、捕まったことを覚えて終わり。コインと同じく、床や壁の処理(HandleCollision)には進まない。
		// 戻す処理は、ここではしない。敵も一緒に戻すので、ステージ(GameStage)がまとめて頼む
		if (GetEnemy(pair))
		{
			m_isCaught = true;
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

	// STEP4: 敵に捕まったら true を返す
	bool Player::IsCaught() const
	{
		return m_isCaught;
	}

	// 使用中(飛んでいる)の弾の数を返す
	int Player::GetActiveBulletCount() const
	{
		return m_bulletPool.GetActiveCount();
	}

	// 用意してある弾の数を返す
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
		// 付けたコンポーネントは、メンバ変数に覚える
		m_animator = AddComponent<Animator>();
		m_animator->SetModel(ModelKey::Player);
		m_animator->Play(AnimationKey::Idle);
	}

	// 最初の位置を設定する
	void Player::SetupTransform()
	{
		// Transform は最初から付いているので、GetComponent で取り出してメンバ変数に覚える
		m_transform = GetComponent<Transform>();
		m_transform->SetPosition(m_startPosition);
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
		m_transform->SetPosition(m_transform->GetPosition() + movement);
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
		// 跳ぶ音を鳴らす。床に立っているときだけここまで来るので、空中でボタンを押しても鳴らない
		BaseScene::Get()->GetXAudio2Manager()->Start(SoundKey::Jump, SoundSetting::PlayOnce, SoundSetting::JumpVolume);
	}

	// 経過時間(秒)ぶんだけ、下に落とす。
	// 落ちる速さは一定ではなく、重力で毎フレーム増えていく。
	// 床に着いたかどうかは、ここでは調べない。あとの衝突判定が、床の上に押し戻してくれる
	void Player::Fall(float deltaSeconds)
	{
		// 速さ(m/秒) += 加速度(m/秒^2) × 経過時間(秒)。速さを先に更新してから、位置を動かす
		m_verticalSpeed += GravityAcceleration * deltaSeconds;

		Vec3 position = m_transform->GetPosition();

		// 位置(m) += 速さ(m/秒) × 経過時間(秒) = このフレームで動く距離(m)
		position.y += m_verticalSpeed * deltaSeconds;

		m_transform->SetPosition(position);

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

			// 立っている相手が動く床なら覚えておく。次のフレームの最初(CarryByFloor)に、床が動いた分だけ一緒に動く。
			// 動く床でないときは覚え直さない(別の物と同時に触れていても、床を忘れないように)
			const std::shared_ptr<MovingFloor> floor = GetMovingFloor(pair);
			if (floor)
			{
				m_ridingFloor = floor;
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

	// ぶつかった相手のオブジェクトを返す。相手がもう無ければ nullptr を返す
	std::shared_ptr<GameObject> Player::GetOpponent(const CollisionPair& pair) const
	{
		// 相手の衝突判定コンポーネントは weak_ptr で持っている。lock() で shared_ptr を取り出すが、
		// 相手がもう無ければ空(nullptr)になるので、使う前に必ず確かめる
		const std::shared_ptr<Collision> otherCollision = pair.m_Dest.lock();
		if (!otherCollision)
		{
			return nullptr;
		}

		return otherCollision->GetGameObject();
	}

	// 当たった相手がコインならそのコインを返す。コインでなければ nullptr を返す
	std::shared_ptr<Coin> Player::GetCoin(const CollisionPair& pair) const
	{
		// 相手は GameObject 型で受け取るが、Coin だけの関数 Collect を呼ぶには、Coin 型に直す必要がある。
		// 本当にコインなら dynamic_pointer_cast が成功して中身が入り、箱や球など別の物なら nullptr になる。
		// 相手が nullptr のときも dynamic_pointer_cast は nullptr を返すので、GetOpponent の結果をそのまま渡してよい
		return std::dynamic_pointer_cast<Coin>(GetOpponent(pair));
	}

	// STEP4: 当たった相手が敵ならその敵を返す。敵でなければ nullptr を返す
	std::shared_ptr<Enemy> Player::GetEnemy(const CollisionPair& pair) const
	{
		// GetCoin と同じ形
		return std::dynamic_pointer_cast<Enemy>(GetOpponent(pair));
	}

	// 当たった相手が動く床ならその床を返す。動く床でなければ nullptr を返す
	std::shared_ptr<MovingFloor> Player::GetMovingFloor(const CollisionPair& pair) const
	{
		return std::dynamic_pointer_cast<MovingFloor>(GetOpponent(pair));
	}

	// 乗っている床があれば、その床が動いた分だけ一緒に動き、床の速さを覚える。
	// 床がなければ、立っているときは覚えた速さを捨て、空中にいるときは覚えた速さのまま進む(慣性)
	void Player::CarryByFloor(float deltaSeconds)
	{
		// 乗っている床は、前のフレームの衝突判定が覚えている。使ったらすぐ忘れる。
		// 床から離れると、衝突判定が覚え直さないので、次のフレームからは乗っている床がないことになる
		const std::shared_ptr<MovingFloor> floor = m_ridingFloor.lock();
		m_ridingFloor.reset();

		if (floor)
		{
			// 床に乗っている。床が動いた量を、自分の位置に足す。床の上に立っているだけでは、床が動いても、騎士はその場に残ってしまうため。
			// 床自身が「このフレームに動いた量」を出しているので、一覧の順番が離れていても(床が騎士より後に更新されても)運べる
			const Vec3 movement = floor->GetMovement();
			m_transform->SetPosition(m_transform->GetPosition() + movement);

			// 床の速さ(m/秒) = 動いた量(m) ÷ 経過時間(秒)。覚えるのは水平の分だけ(Y を 0 にする)。
			// 縦の動きは m_verticalSpeed が受け持っているので、ここで混ぜると、ジャンプの高さが変わってしまう
			Vec3 horizontalMovement = movement;
			horizontalMovement.y = 0.0f;
			m_inheritedVelocity = horizontalMovement / deltaSeconds;
			return;
		}

		// 乗っている床がない。m_isGrounded は、前のフレームの衝突判定が付けた値
		if (m_isGrounded)
		{
			// 床ではない物(地面、箱、壁の上)に立っている。覚えた速さを捨てる。
			// 捨てないと、動く床から壁の上へ跳び移ったあとも、床の速さ(約 2.2 m/秒)のまま滑り続け、壁の端から落ちた(実測)
			m_inheritedVelocity = Vec3(0.0f, 0.0f, 0.0f);
			return;
		}

		// 空中にいる(跳んだ、または歩いて床から落ちた)。覚えた速さのまま、水平に進み続ける(慣性)。
		// 床が同じ速さで動き続ければ、床の同じ場所に着地する。床が止まったり遅くなったりすれば、その分ずれて着地する。
		// 実測: 床が最高速(2.25 m/秒)の付近で垂直に跳ぶと、着地での床に対するずれは 0.05m 以内。この処理がないと 1.2m から 1.5m 後ろに置いていかれた。
		// 床が止まる直前に跳ぶと、床より先に進んで、最大で 約 0.3m 前にずれて着地する
		m_transform->SetPosition(m_transform->GetPosition() + m_inheritedVelocity * deltaSeconds);
	}

	// 撃つボタンを押している間、決まった間隔で撃つ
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

	// 弾を撃つ。騎士の向いている前方に、プールの弾を撃つ
	void Player::Shoot()
	{
		// モデルの正面は -Z。GetForward は回転した後の +Z の向きを返すので、符号を逆にすると正面になる。
		// 弾は水平に飛ばしたいので Y を 0 にして、長さ1に直す
		Vec3 direction = -(m_transform->GetForward());
		direction.y = 0.0f;
		direction.normalize();

		// 弾が生まれる位置: 足元から MuzzleHeight 上、体の中心から前へ MuzzleDistance
		const Vec3 muzzlePosition = m_transform->GetPosition() + Vec3(0.0f, MuzzleHeight, 0.0f) + direction * MuzzleDistance;
		// プールの空いている弾を撃つ。全部使用中のときは撃てないが、何もしない。
		// 撃てたとき(Fire が true を返したとき)だけ、撃つ音を鳴らす。撃てなかったときにも鳴らすと、弾が出ないのに音だけ鳴ってしまう。
		// Start の戻り値(鳴らしている音)は、止める必要が無い音では使わない
		if (m_bulletPool.Fire(muzzlePosition, direction))
		{
			BaseScene::Get()->GetXAudio2Manager()->Start(SoundKey::Shot, SoundSetting::PlayOnce, SoundSetting::ShotVolume);
		}
	}

	// 進む方向に、なめらかに体を向ける
	void Player::FaceDirection(const Vec3& direction, float deltaSeconds)
	{
		// 止まっているとき(長さ0)は向きが決まらないので、今の向きのままにする。
		// スティックが遊びの中にあるときは、PlayerInput がちょうど 0 を返す
		if (direction.length() == 0.0f)
		{
			return;
		}

		// STEP5: 目標の向きと、そこへ近づく計算は、Steering にまとめた(Enemy::FaceDirection と同じ関数を使う)。
		// 向きを覚えている m_yawRadians を書き換えるのは、このクラスの仕事なので、ここ(メンバ関数)に残す
		const float targetYawRadians = Steering::GetYawRadians(direction);
		// 1フレームで差のどれだけを詰めるか(0 から 1)。経過時間が長いフレームほど大きい。1 を超えると目標を行き過ぎるので、1 までに収める
		const float turnRatio = std::min(1.0f, TurnSharpness * deltaSeconds);
		m_yawRadians = Steering::TurnTowards(m_yawRadians, targetYawRadians, turnRatio);
		m_transform->SetRotation(0.0f, m_yawRadians, 0.0f);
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
		if (m_animator->GetCurrentClipName() != animationKey)
		{
			m_animator->Play(animationKey, AnimationFadeSeconds);
		}
	}

	// 最初の位置に戻す
	void Player::ResetPosition()
	{
		// SetPosition だと、前のフレームの位置から一気に動いてきた扱いになる。戻った先が床に接していると、
		// 衝突判定が、動いてきた向きから押し戻そうとして、床の下へ押し出してしまうことがある。
		// ResetPosition は今の位置と前の位置の両方を設定するので、最初からそこにいた扱いになる
		m_transform->ResetPosition(m_startPosition);
		// 落ちている途中で戻ることもあるので、縦の速さも 0 に戻す
		m_verticalSpeed = 0.0f;
		// 乗っていた床も忘れる(戻った先まで、床の動きが付いてこないように)
		m_ridingFloor.reset();
		// 床から受け継いだ速さも捨てる(捨てないと、床から跳んだ空中でリセットしたとき、戻った先で落ちながら横へ流れる。実測では 1m 以上流れた)
		m_inheritedVelocity = Vec3(0.0f, 0.0f, 0.0f);
		// 最初の位置は空中なので、床には立っていないことにする(立っていれば、このあとの衝突判定が true に付け直す)
		m_isGrounded = false;
		// STEP4: 捕まった印も消す(消さないと、戻ったあとも毎フレーム捕まったままになる)
		m_isCaught = false;
	}

}
// end namespace basecross
