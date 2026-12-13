/*!
@file Player.cpp
@brief プレイヤー(コントローラで動かすキャラクター) 実体
*/

#include "stdafx.h"
#include "Player.h"
// STEP4: モデル・テクスチャ・アニメーションのキー
#include "ResourceKeys.h"
// std::clamp を使う
#include <algorithm>
// STEP5: std::atan2 を使う
#include <cmath>

namespace basecross
{
	// STEP2: スティックを最大まで倒したときの、歩きの速さ(m/秒)。歩きのアニメーションの足の動き(約0.8m/秒)に近づけるため、球のときの 4.0 から遅くした
	constexpr float MoveSpeed = 2.0f;
	// ダッシュ中の速さが、ふだんの何倍になるか(倍率なので単位は無い)
	constexpr float DashSpeedScale = 2.0f;
	// STEP2: 床から落ちないための、原点からの距離の上限(m)。床(20m x 14m)の半分から、体の幅の半分(0.5m)を引いた値
	constexpr float MoveLimitX = 9.5f;
	constexpr float MoveLimitZ = 6.5f;
	// STEP2: 騎士のモデルのマテリアル(模様を貼る単位)の番号。マテリアルは1つだけなので 0
	constexpr size_t KnightMaterialIndex = 0;
	// STEP4: アニメーションを切り替えるとき、前の動きと混ぜ合わせる秒数(0なら即座に切り替わる)
	constexpr float AnimationFadeSeconds = 0.2f;
	// STEP6: ジャンプのクリップ(Jump_Full_Short)の中で、足が地面から離れる時刻(秒)。それまではしゃがむ動き
	constexpr float JumpAirStartSeconds = 0.27f;
	// STEP6: 足が地面から離れている時間(秒)
	constexpr float JumpAirSeconds = 0.45f;
	// STEP6: ジャンプの最高点の高さ(m)
	constexpr float JumpHeight = 1.0f;
	// STEP6: 空中の進み具合 p(0から1)から高さを求める式 p * (1 - p) は、最大が 0.25 になる。これを 1 にそろえる倍率
	constexpr float JumpCurveScale = 4.0f;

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
		const Vec3 moveDirection = m_input.GetMoveDirection();
		Move(moveDirection, static_cast<float>(delta));
		FaceDirection(moveDirection);

		// STEP6: A を押した瞬間にジャンプを始める。ジャンプ中の高さと終わりの判定は、毎フレーム UpdateJump が行う
		if (m_input.IsJumpTriggered())
		{
			StartJump();
		}
		UpdateJump();

		if (m_input.IsResetTriggered())
		{
			ResetPosition();
		}

		// STEP4: 今の状況に合うアニメーションを選んで、違うときだけ切り替える
		ChangeAnimation(SelectAnimation(moveDirection));
	}

	// 影(シャドウマップ)を用意する
	void Player::SetupShadow()
	{
		// STEP2: このプレイヤーの影を作る。アニメーションの姿勢に合わせて影も動くよう、ShadowmapBone を使う。
		// 影の形に使うメッシュは、モデルが持っている
		const std::shared_ptr<BaseModel> model = BaseScene::Get()->GetModel(ModelKey::Player);
		auto shadow = AddComponent<ShadowmapBone>();
		shadow->SetBaseMesh(model->GetMesh());
	}

	// 見た目(描画コンポーネント)を用意する
	void Player::SetupDraw()
	{
		// STEP2: 描画コンポーネントを付けて、Scene に登録したモデルを指定する
		auto draw = AddComponent<PNTModelDraw>();
		draw->SetModel(ModelKey::Player);
		// モデルを読むときに模様は読まなかったので、Scene に登録した模様をここで貼る
		draw->SetMaterialTexture(KnightMaterialIndex, BaseScene::Get()->GetTexture(TextureKey::Player));
	}

	// STEP3: アニメーションを再生するコンポーネントを用意し、最初は待機の動きにする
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

		auto transform = GetComponent<Transform>();
		Vec3 position = transform->GetPosition() + movement;

		// 床の外に出ないよう、位置を範囲の中に収める
		position.x = std::clamp(position.x, -MoveLimitX, MoveLimitX);
		position.z = std::clamp(position.z, -MoveLimitZ, MoveLimitZ);

		transform->SetPosition(position);
	}

	// STEP5: 進む方向に体を向ける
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

	// STEP4: 今の状況から、再生すべきアニメーションのキーを1つ返す。切り替えの条件はここだけに書く
	std::wstring Player::SelectAnimation(const Vec3& moveDirection) const
	{
		// STEP6: ジャンプ中は、ほかの条件よりも優先する
		if (m_isJumping)
		{
			return AnimationKey::Jump;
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

	// STEP4: 今再生しているものと違うときだけ、アニメーションを切り替える
	void Player::ChangeAnimation(const std::wstring& animationKey)
	{
		// Play は呼ぶたびに最初から再生し直すので、毎フレーム呼ぶと最初の姿勢で止まって見える。
		// 今のクリップの名前は Animator が覚えているので、自分で覚える変数は要らない
		const auto animator = GetComponent<Animator>();
		if (animator->GetCurrentClipName() != animationKey)
		{
			PlayAnimation(animationKey);
		}
	}

	// STEP6: アニメーションを再生する。ジャンプだけは、繰り返さずに1回だけ再生する
	void Player::PlayAnimation(const std::wstring& animationKey)
	{
		const bool isLoop = (animationKey != AnimationKey::Jump);
		GetComponent<Animator>()->Play(animationKey, AnimationFadeSeconds, isLoop);
	}

	// STEP6: ジャンプを始める
	void Player::StartJump()
	{
		// ジャンプ中にもう一度押されても、やり直さない
		if (m_isJumping)
		{
			return;
		}

		m_isJumping = true;
		// 切り替えの判定(ChangeAnimation)を待たずに、ここで再生を始める。
		// すぐあとの UpdateJump が、ジャンプのクリップの時刻から高さを求めるため
		PlayAnimation(AnimationKey::Jump);
	}

	// STEP6: ジャンプ中の高さを求めて位置に反映し、アニメーションが終わったらジャンプを終える
	void Player::UpdateJump()
	{
		if (!m_isJumping)
		{
			return;
		}

		const auto animator = GetComponent<Animator>();
		// ジャンプの高さは、クリップの中の今の時刻(秒)から求める
		const float jumpSeconds = static_cast<float>(animator->GetTime());

		// 高さは「床の高さ + ジャンプの高さ」。横の位置は Move が決めたものをそのまま使う
		auto transform = GetComponent<Transform>();
		Vec3 position = transform->GetPosition();
		position.y = m_startPosition.y + CalculateJumpHeight(jumpSeconds);
		transform->SetPosition(position);

		// ループしないクリップが終わりまで再生されたら、ジャンプは終わり
		if (animator->IsFinished())
		{
			m_isJumping = false;
		}
	}

	// STEP6: ジャンプを始めてからの時間(秒)から、ジャンプの高さ(m)を求める
	float Player::CalculateJumpHeight(float jumpSeconds) const
	{
		// 空中にいる区間の中での進み具合 p。区間の始まりで 0、終わりで 1
		const float airProgress = (jumpSeconds - JumpAirStartSeconds) / JumpAirSeconds;

		// しゃがんでいる間と、着地したあとは、床の高さのまま
		if (airProgress < 0.0f || airProgress > 1.0f)
		{
			return 0.0f;
		}

		// p * (1 - p) は p = 0.5 で最大、p = 0 と 1 で 0 になる。倍率をかけて、最大が JumpHeight になるようにする
		return JumpHeight * JumpCurveScale * airProgress * (1.0f - airProgress);
	}

	// 最初の位置に戻す
	void Player::ResetPosition()
	{
		// STEP6: ジャンプ中なら、ジャンプも取り消す(アニメーションは次の ChangeAnimation で待機などに戻る)
		m_isJumping = false;
		GetComponent<Transform>()->SetPosition(m_startPosition);
	}

}
// end namespace basecross
