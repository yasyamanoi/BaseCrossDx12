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
	// 当たった相手を調べる関数の戻り値に使う。詳しい中身は Player.cpp で読み込む
	class Coin;
	// STEP5: 撃った弾を覚えておく変数の型に使う。詳しい中身は Player.cpp で読み込む
	class Bullet;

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

		// 他の物にぶつかった最初のフレームに、ライブラリ(衝突判定)が呼んでくれる関数
		void OnCollisionEnter(const CollisionPair& pair) override;

		// 他の物にぶつかり続けている間、毎フレーム、ライブラリが呼んでくれる関数
		void OnCollisionExecute(const CollisionPair& pair) override;

		// これまでに集めたコインの数を返す
		int GetCoinCount() const;

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// アニメーションを再生するコンポーネントを用意し、最初は待機の動きにする
		void SetupAnimator();

		// 最初の位置を設定する
		void SetupTransform();

		// 衝突判定(体の形)を用意する
		void SetupCollision();

		// 左スティックの入力を、カメラから見た向きに直した移動方向(XZ平面。長さ0から1)を返す
		Vec3 CalculateMoveDirection() const;

		// 移動方向と速さから、経過時間(秒)ぶんだけ位置を動かす
		void Move(const Vec3& moveDirection, float deltaSeconds);

		// ジャンプする。縦の速さを、上向きの速さにする。床に立っていないときは何もしない
		void Jump();

		// 経過時間(秒)ぶんだけ、下に落とす。重力で、落ちる速さが少しずつ増えていく。
		// 床に着いたかどうかは調べない。あとの衝突判定が決める
		void Fall(float deltaSeconds);

		// ぶつかった相手の面の向き(法線)を見て、床の上に立った・頭をぶつけた、を処理する
		void HandleCollision(const CollisionPair& pair);

		// 当たった相手がコインならそのコインを返す。コインでなければ nullptr を返す
		std::shared_ptr<Coin> GetCoin(const CollisionPair& pair) const;

		// 進む方向に体を向ける。方向の長さが0(止まっている)ときは、今の向きのままにする
		void FaceDirection(const Vec3& direction);

		// 今の状況から、再生すべきアニメーションのキーを1つ返す。切り替えの条件はここだけに書く
		std::wstring SelectAnimation(const Vec3& moveDirection) const;

		// 今再生しているものと違うときだけ、アニメーションを切り替える
		void ChangeAnimation(const std::wstring& animationKey);

		// 最初の位置に戻す。縦の速さも 0 に戻す。前のフレームの位置も一緒に設定する(瞬間移動)
		void ResetPosition();

		// STEP1: 弾を撃つ。騎士の向いている前方に、弾を1発作る
		void Shoot();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// 縦の速さ(m/秒)。上向きが正、下向きが負。重力が毎フレームこれを変える
		float m_verticalSpeed = 0.0f;

		// 床や箱の上に立っているとき true。最初は空中から始まるので false。
		// 毎フレーム、OnUpdate の最後で false に戻す。立っていれば、そのあとの衝突判定のコールバックが true に付け直す
		bool m_isGrounded = false;

		// これまでに集めたコインの数(枚)
		int m_coinCount = 0;

		// STEP5: 撃った弾。弾の持ち主はステージの一覧で、ここは見ているだけなので weak_ptr にする。
		// shared_ptr で持つと、弾に消えるよう頼んでも、ここで持っている限り弾は生き残り、消えたことに気づけず、二度と撃てなくなる
		std::weak_ptr<Bullet> m_bullet;

		// プレイヤーが何をしたいか(移動・ダッシュ・ジャンプ・リセット・撃つ)を答えてくれるクラス。
		// Player だけが使い、寿命も Player と同じなので、ポインタではなく、そのまま持つ
		PlayerInput m_input;
	};
}
// end namespace basecross
