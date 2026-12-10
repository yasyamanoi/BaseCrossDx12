/*!
@file Player.cpp
@brief プレイヤー(コントローラで動かす球) 実体
*/

#include "stdafx.h"
#include "Player.h"
// テクスチャとメッシュのキー
#include "ResourceKeys.h"
// std::clamp を使う
#include <algorithm>

namespace basecross
{
	// スティックを最大まで倒したときの移動の速さ(m/秒)
	constexpr float MoveSpeed = 4.0f;
	// ダッシュ中の速さが、ふだんの何倍になるか(倍率なので単位は無い)
	constexpr float DashSpeedScale = 2.0f;
	// 床から落ちないための、原点からの距離の上限(m)。床(20m x 14m)の半分から球の半径0.5を引いた値
	constexpr float MoveLimitX = 9.5f;
	constexpr float MoveLimitZ = 6.5f;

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
		SetupTransform();
	}

	// 更新処理
	void Player::OnUpdate(double delta)
	{
		// 入力を読む・移動量を求める・位置に反映する、は Move にまとめた
		Move(static_cast<float>(delta));

		// STEP4: 何をしたいかを PlayerInput に聞いて、対応する処理を呼ぶ。どのボタンかは、ここでは知らなくてよい
		if (m_input.IsLookChangeTriggered())
		{
			ToggleLook();
		}
		if (m_input.IsResetTriggered())
		{
			ResetPosition();
		}
	}

	// 影(シャドウマップ)を用意する
	void Player::SetupShadow()
	{
		// このプレイヤーの影を作る。影の形に使うメッシュは、見た目と同じ球にする
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(MeshKey::Sphere);
	}

	// 見た目(描画コンポーネント)を用意する
	void Player::SetupDraw()
	{
		// 描画コンポーネントを付けて、球のメッシュと模様を指定する
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(MeshKey::Sphere);
		// 半透明の模様ではないので、SetAlphaActive は必要ない
		draw->SetBaseTexture(TextureKey::Player);
	}

	// 最初の位置を設定する
	void Player::SetupTransform()
	{
		auto transform = GetComponent<Transform>();
		transform->SetPosition(m_startPosition);
	}

	// 入力から移動量を求めて、位置に足す
	void Player::Move(float deltaSeconds)
	{
		// STEP4: 移動したい方向とダッシュしたいかどうかは、PlayerInput に聞く
		const Vec3 moveDirection = m_input.GetMoveDirection();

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

	// STEP4: 見た目を、通常ともう1つの模様で交互に切り替える
	void Player::ToggleLook()
	{
		m_isAlternateLook = !m_isAlternateLook;
		const std::wstring& textureKey = m_isAlternateLook ? TextureKey::PlayerAlternate : TextureKey::Player;
		// 描画のたびに今のテクスチャを参照するので、実行中に差し替えてもよい
		GetComponent<PNTStaticDraw>()->SetBaseTexture(textureKey);
	}

	// STEP4: 最初の位置に戻す
	void Player::ResetPosition()
	{
		GetComponent<Transform>()->SetPosition(m_startPosition);
	}

}
// end namespace basecross
