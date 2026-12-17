/*!
@file Player.h
@brief プレイヤー(コントローラで動かすキャラクター)
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// PlayerInput をメンバ変数の型に使うので、ヘッダで読み込む
#include "PlayerInput.h"

namespace basecross
{
	// STEP1: 持っている剣を weak_ptr で覚えるだけなので、ヘッダでは名前の宣言だけにする(中身は Player.cpp で Sword.h を読み込む)
	class Sword;

	class Player : public GameObjectEx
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

		// 進む方向に体を向ける。方向の長さが0(止まっている)ときは、今の向きのままにする
		void FaceDirection(const Vec3& direction);

		// 今の状況から、再生すべきアニメーションのキーを1つ返す。切り替えの条件はここだけに書く
		std::wstring SelectAnimation(const Vec3& moveDirection) const;

		// 今再生しているものと違うときだけ、アニメーションを切り替える
		void ChangeAnimation(const std::wstring& animationKey);

		// STEP2: 剣を持っていれば、振る動きを始める。持っていないときや、振っている途中は何もしない
		void StartAttack();

		// STEP3: 剣(付け根から剣先までの刃)が樽に届いていれば、その樽を壊す。振っている間の、決まった時間の窓のあいだだけ調べる
		void CheckAttackHit();

		// STEP2: 振る動きが終わったら、上半身のレイヤーを外して元の動きに戻す。振っていないときは何もしない
		void UpdateAttack();

		// STEP1: 近くに剣が落ちていれば拾って、右手に持つ。すでに持っているときや、遠いときは何もしない
		void TryPickUp();

		// STEP1: 持っている剣を、プレイヤーの前の床に置く。持っていないときや、空中にいるときは何もしない
		void PutDownSword();

		// STEP1: 持っている剣を返す。持っていないとき(まだ拾っていない、または剣が片付けられた)は nullptr
		std::shared_ptr<Sword> GetHeldSword() const;

		// 最初の位置に戻す。縦の速さも 0 に戻す。前のフレームの位置も一緒に設定する(瞬間移動)
		void ResetPosition();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// 縦の速さ(m/秒)。上向きが正、下向きが負。重力が毎フレームこれを変える。
		// 縦の速さ・接地・入力は、Player だけが使うので、土台ではなく Player に置く
		float m_verticalSpeed = 0.0f;

		// 床や箱の上に立っているとき true。最初は空中から始まるので false。
		// 毎フレーム、OnUpdate の最後で false に戻す。立っていれば、そのあとの衝突判定のコールバックが true に付け直す
		bool m_isGrounded = false;

		// STEP1: 持っている剣。剣の持ち主(寿命を決める側)はステージなので、Player は shared_ptr ではなく weak_ptr で借りるだけにする。
		// 拾う前は空(expired)。使うときは GetHeldSword で shared_ptr にして、nullptr でないか確かめてから使う
		std::weak_ptr<Sword> m_sword;

		// STEP2: 上半身だけに効く、振る動き用のレイヤーの番号。0 番はベース層(歩き・走り・待機)で、その上に重ねる
		size_t m_attackLayer = 0;

		// STEP2: 振っている間 true。レイヤーに動きが残っているかを Animator に聞かず、自分で覚える
		bool m_isAttacking = false;

		// STEP3: 前のフレームの剣先(ワールド。単位はm)。剣先が1フレームで通った道を調べるために覚える。振り始めに、今の剣先で初期化する
		Vec3 m_previousTipPosition;

		// プレイヤーが何をしたいか(移動・ダッシュ・拾う・振る・ジャンプ・リセット)を答えてくれるクラス。
		// Player だけが使い、寿命も Player と同じなので、ポインタではなく、そのまま持つ
		PlayerInput m_input;
	};
}
// end namespace basecross
