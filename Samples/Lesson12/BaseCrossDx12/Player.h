/*!
@file Player.h
@brief プレイヤー(コントローラで動かすキャラクター)
*/


#pragma once
#include "stdafx.h"
// PlayerInput をメンバ変数の型に使うので、ヘッダで読み込む
#include "PlayerInput.h"

namespace basecross
{
	class Player : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 最初の位置(単位はm)を受け取る
		Player(const std::shared_ptr<Stage>& stage, const Vec3& position);
		~Player() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// アニメーションを再生するコンポーネントを用意し、最初は待機の動きにする
		void SetupAnimator();

		// 最初の位置を設定する
		void SetupTransform();

		// 左スティックの入力を、カメラから見た向きに直した移動方向(XZ平面。長さ0から1)を返す
		Vec3 CalculateMoveDirection() const;

		// 移動方向と速さから、経過時間(秒)ぶんだけ位置を動かす
		void Move(const Vec3& moveDirection, float deltaSeconds);

		// STEP4: ジャンプする。縦の速さを、上向きの速さにする。床に立っていないときは何もしない
		void Jump();

		// STEP2: 経過時間(秒)ぶんだけ、下に落とす。STEP3: 重力で、落ちる速さが少しずつ増えていく
		void Fall(float deltaSeconds);

		// STEP6: 足元の位置が、床の範囲(XZ平面)の中にあるとき true を返す
		bool IsOverFloor(const Vec3& position) const;

		// STEP6: 床に着いたとき true を返す。足元が床の高さ以下で、床の範囲の上にいて、上向きに動いていない
		bool IsLanding(const Vec3& position) const;

		// 進む方向に体を向ける。方向の長さが0(止まっている)ときは、今の向きのままにする
		void FaceDirection(const Vec3& direction);

		// 今の状況から、再生すべきアニメーションのキーを1つ返す。切り替えの条件はここだけに書く
		std::wstring SelectAnimation(const Vec3& moveDirection) const;

		// 今再生しているものと違うときだけ、アニメーションを切り替える
		void ChangeAnimation(const std::wstring& animationKey);

		// 最初の位置に戻す。STEP3: 縦の速さも 0 に戻す
		void ResetPosition();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// STEP3: 縦の速さ(m/秒)。上向きが正、下向きが負。重力が毎フレームこれを変える
		float m_verticalSpeed = 0.0f;

		// STEP4: 床に立っているとき true。最初は空中から始まるので false。
		// 床の上から始めても、最初の Fall で判定し直されるので困らない
		bool m_isGrounded = false;

		// プレイヤーが何をしたいか(移動・ダッシュ・ジャンプ・リセット)を答えてくれるクラス。
		// Player だけが使い、寿命も Player と同じなので、ポインタではなく、そのまま持つ
		PlayerInput m_input;
	};
}
// end namespace basecross
