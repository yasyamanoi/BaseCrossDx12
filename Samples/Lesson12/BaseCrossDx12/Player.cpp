/*!
@file Player.cpp
@brief プレイヤー(コントローラで動かすキャラクター) 実体
*/

#include "stdafx.h"
#include "Player.h"
// モデル・テクスチャ・アニメーションのキー
#include "ResourceKeys.h"
// STEP6: 床の大きさと高さ(GameStage と共有する)
#include "StageSettings.h"
// std::atan2, std::abs を使う
#include <cmath>

namespace basecross
{
	// スティックを最大まで倒したときの、歩きの速さ(m/秒)。歩きのアニメーションの足の動き(約0.8m/秒)に近づけるため、球のときの 4.0 から遅くした
	constexpr float MoveSpeed = 2.0f;
	// ダッシュ中の速さが、ふだんの何倍になるか(倍率なので単位は無い)
	constexpr float DashSpeedScale = 2.0f;
	// STEP3: 重力加速度(m/秒^2)。1秒たつごとに、縦の速さが何 m/秒 変わるか。下向きなので負。
	// 現実の重力は -9.8 だが、ゲームでは大きめにして、きびきび動かす
	constexpr float GravityAcceleration = -20.0f;
	// STEP6: これより下まで落ちたら、最初の位置に戻す高さ(m)
	constexpr float FallLimitY = -10.0f;
	// STEP4: 跳んだ瞬間の上向きの速さ(m/秒)。最高点の高さ = 速さ^2 ÷ (2 × 重力の大きさ) を 1.0m にするため、
	// 速さ = √(2 × 20 × 1.0) = 6.3245... を、小数第4位までで丸めた値にした。重力加速度を変えたら、ここも計算し直す
	constexpr float JumpSpeed = 6.3246f;
	// 騎士のモデルのマテリアル(模様を貼る単位)の番号。マテリアルは1つだけなので 0
	constexpr size_t KnightMaterialIndex = 0;
	// アニメーションを切り替えるとき、前の動きと混ぜ合わせる秒数(0なら即座に切り替わる)
	constexpr float AnimationFadeSeconds = 0.2f;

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
	}

	// 更新処理
	void Player::OnUpdate(double delta)
	{
		const float deltaSeconds = static_cast<float>(delta);

		// スティックの入力を、カメラから見た向きに直す。移動・体の向き・アニメーションの選択は、すべてこの方向を使う
		const Vec3 moveDirection = CalculateMoveDirection();
		Move(moveDirection, deltaSeconds);
		FaceDirection(moveDirection);

		// STEP4: A を押した瞬間に跳ぶ。そのあと Fall が、重力で上向きの速さを減らしていく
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

		// STEP6: 位置は制限しない。床の端を越えて出たら、床が無いので、あとの Fall が落とす
		auto transform = GetComponent<Transform>();
		transform->SetPosition(transform->GetPosition() + movement);
	}

	// STEP4: 縦の速さを、上向きの速さ(JumpSpeed)にする。床に立っているときだけ跳べる
	void Player::Jump()
	{
		// 空中で押されても、何もしない(空中で何度でも跳べてしまわないように)
		if (!m_isGrounded)
		{
			return;
		}

		m_verticalSpeed = JumpSpeed;
		// 跳んだので、もう床には立っていない
		m_isGrounded = false;
	}

	// STEP2: 経過時間(秒)ぶんだけ、下に落とす。床に着いたら止まる。
	// STEP3: 落ちる速さは一定ではなく、重力で毎フレーム増えていく
	void Player::Fall(float deltaSeconds)
	{
		// 速さ(m/秒) += 加速度(m/秒^2) × 経過時間(秒)。速さを先に更新してから、位置を動かす
		m_verticalSpeed += GravityAcceleration * deltaSeconds;

		auto transform = GetComponent<Transform>();
		Vec3 position = transform->GetPosition();

		// 位置(m) += 速さ(m/秒) × 経過時間(秒) = このフレームで動く距離(m)
		position.y += m_verticalSpeed * deltaSeconds;

		// 床に着いたら、床の上に戻して、床に立っていることにする。
		// 落ちる速さも 0 に戻す(戻さないと、床に立っている間も速さが増え続けてしまう)
		if (IsLanding(position))
		{
			position.y = FloorSetting::TopY;
			m_verticalSpeed = 0.0f;
			m_isGrounded = true;
		}
		else
		{
			m_isGrounded = false;
		}

		transform->SetPosition(position);

		// STEP6: 床の外へ落ちて、FallLimitY より下まで来たら、最初の位置に戻す(落ち続けて見えなくならないように)
		if (position.y < FallLimitY)
		{
			ResetPosition();
		}
	}

	// STEP6: 足元の位置が、床の範囲(XZ平面)の中にあるか。床は原点が中心なので、幅と奥行きの半分より内側かどうかで調べる。
	// 調べるのは足元の1点だけ(体の幅は考えない)
	bool Player::IsOverFloor(const Vec3& position) const
	{
		return std::abs(position.x) <= FloorSetting::Width / 2.0f
			&& std::abs(position.z) <= FloorSetting::Depth / 2.0f;
	}

	// STEP6: 床に着いたか。足元が床の高さ以下で、床の範囲の上にいて、上向きに動いていない(下向きか、止まっている)とき。
	// 上向きに動いているときは、跳び上がっているので、床に着いたとは言えない
	bool Player::IsLanding(const Vec3& position) const
	{
		return position.y <= FloorSetting::TopY
			&& IsOverFloor(position)
			&& m_verticalSpeed <= 0.0f;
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
		// STEP5: 床に立っていない(跳んでいる・落ちている)間は、ほかの条件よりも優先して空中の姿勢にする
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
		GetComponent<Transform>()->SetPosition(m_startPosition);
		// STEP3: 落ちている途中で戻ることもあるので、縦の速さも 0 に戻す
		m_verticalSpeed = 0.0f;
		// STEP4: 最初の位置は空中なので、床には立っていないことにする(床の上にいるかどうかは、次の Fall で調べ直す)
		m_isGrounded = false;
	}

}
// end namespace basecross
