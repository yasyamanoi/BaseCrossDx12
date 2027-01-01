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
// SpellCaster をメンバ変数の型に使うので、ヘッダで読み込む
#include "SpellCaster.h"

namespace basecross
{
	// 持っている剣を weak_ptr で覚えるだけなので、ヘッダでは名前の宣言だけにする(中身は Player.cpp で Sword.h を読み込む)
	class Sword;

	// 剣で叩かれる物(樽・壁の箱)の共通の窓口。ヘッダでは、名前の宣言だけにする(中身は Player.cpp で Hittable.h を読み込む)
	class Hittable;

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

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// アニメーションを再生するコンポーネントを用意し、最初は待機の動きにする
		void SetupAnimator();

		// 最初の位置を設定する
		void SetupTransform();

		// 物理のキャラクター(ボディとシェイプ)を用意する
		void SetupPhysics();

		// 左スティックの入力を、カメラから見た向きに直した移動方向(XZ平面。長さ0から1)を返す
		Vec3 CalculateMoveDirection() const;

		// 今向いている向き(水平。長さ1)を返す
		Vec3 GetForward() const;

		// 騎士の前に、火花と爆発を出す
		void EmitEffectInFront();

		// 立って歩いた距離が歩幅に届くたびに、足跡を左右交互に付ける。movement は、このフレームに動いた量(m)
		void UpdateFootprints(const Vec3& movement);

		// 詠唱を進めて、魔法陣と範囲を出す・消す。満ちた状態で離したら、ステージに魔法の発動を頼む
		void UpdateSpell(float deltaSeconds);

		// STEP3: 霧の種類を、次へ切り替える
		void ToggleFogMode();

		// STEP9: 霧に、足元の位置を渡す
		void UpdateFog();

		// 移動方向・速さ・縦の速さから、経過時間(秒)ぶんの移動量を決め、物理のキャラクターに動かしてもらう。
		// 動かしたあとの、床に立っている・頭をぶつけた、もここで処理する
		void Move(const Vec3& moveDirection, float deltaSeconds);

		// ジャンプする。縦の速さを、上向きの速さにする。床に立っていないときは何もしない
		void Jump();

		// 経過時間(秒)ぶんだけ、縦の速さを重力で変える。落ちる速さが少しずつ増えていく。
		// 位置は動かさない(動かすのは Move)。床に着いたかどうかも、ここでは調べない
		void ApplyGravity(float deltaSeconds);

		// 床の外へ落ちて、FallLimitY より下まで来たら、最初の位置に戻す
		void ResetIfFallen();

		// 進む方向に体を向ける。方向の長さが0(止まっている)ときは、今の向きのままにする
		void FaceDirection(const Vec3& direction);

		// 今の状況から、再生すべきアニメーションのキーを1つ返す。切り替えの条件はここだけに書く
		std::wstring SelectAnimation(const Vec3& moveDirection) const;

		// 今再生しているものと違うときだけ、アニメーションを切り替える
		void ChangeAnimation(const std::wstring& animationKey);

		// 剣を持っていれば、振る動きを始める。持っていないときや、振っている途中は何もしない
		void StartAttack();

		// 剣(付け根から剣先までの刃)が、叩かれる物(樽・Dynamic の箱)に届いていれば、その物を叩く(樽は1回目は飛ばし、2回目は壊す。箱は飛ばす)。
		// 振っている間の、攻撃が当たる時間の間だけ調べる。
		// 1回の振りで、同じ物は1回しか叩かない。違う物は、何個でも叩く
		void CheckAttackHit();

		// この物を、今の振りですでに叩いたかどうかを返す
		bool IsAlreadyHitInThisSwing(const std::shared_ptr<GameObject>& object) const;

		// 振る動きが終わったら、上半身のレイヤーを外して元の動きに戻す。振っていないときは何もしない
		void UpdateAttack();

		// 近くに剣が落ちていれば拾って、右手に持つ。すでに持っているときや、遠いときは何もしない
		void TryPickUp();

		// 持っている剣を、プレイヤーの前の床に置く。持っていないときや、空中にいるときは何もしない
		void PutDownSword();

		// 持っている剣を返す。持っていないとき(まだ拾っていない、または剣が片付けられた)は nullptr
		std::shared_ptr<Sword> GetHeldSword() const;

		// 最初の位置に戻す。縦の速さも 0 に戻す。前のフレームの位置も一緒に設定する(瞬間移動)
		void ResetPosition();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// 縦の速さ(m/秒)。上向きが正、下向きが負。重力が毎フレームこれを変える。
		// 縦の速さ・接地・入力は、Player だけが使うので、土台ではなく Player に置く
		float m_verticalSpeed = 0.0f;

		// 床や箱の上に立っているとき true。最初は空中から始まるので false。
		// 毎フレーム、Move のあとに、物理のキャラクターの答え(IsGrounded)を写す
		bool m_isGrounded = false;
		// 最後に立っていた足元の高さ(m)。詠唱の魔法陣を出す高さ。跳んでいる間は、跳ぶ前の高さのまま
		float m_groundHeight = 0.0f;

		// 持っている剣。剣の持ち主(寿命を決める側)はステージなので、Player は shared_ptr ではなく weak_ptr で借りるだけにする。
		// 拾う前は空(expired)。使うときは GetHeldSword で shared_ptr にして、nullptr でないか確かめてから使う
		std::weak_ptr<Sword> m_sword;

		// 上半身だけに効く、振る動き用のレイヤーの番号。0 番はベース層(歩き・走り・待機)で、その上に重ねる
		size_t m_attackLayer = 0;

		// 振っている間 true。レイヤーに動きが残っているかを Animator に聞かず、自分で覚える
		bool m_isAttacking = false;

		// 前のフレームの剣先(ワールド。単位はm)。剣先が1フレームで通った道を調べるために覚える。振り始めに、今の剣先で初期化する
		Vec3 m_previousTipPosition;

		// 今の振りで、もう叩いた物(樽・箱)。攻撃が当たる時間は何フレームも続くので、覚えておかないと、同じ物を1回の振りの中で何回も叩いてしまう
		// (樽なら、1回目で飛ばし、すぐ2回目で壊してしまう。箱なら、毎フレーム力が加わって、飛びすぎる)。
		// 樽と箱は別のクラスだが、どちらも GameObject なので、GameObject として1つの一覧にまとめて覚える。
		// 物の持ち主はステージなので、weak_ptr で借りるだけにする。振り始めに空にする
		std::vector<std::weak_ptr<GameObject>> m_hitObjects;

		// プレイヤーが何をしたいか(移動・ダッシュ・拾う・振る・ジャンプ・リセット)を答えてくれるクラス。
		// Player だけが使い、寿命も Player と同じなので、ポインタではなく、そのまま持つ
		PlayerInput m_input;

		// 前の足跡から歩いた距離(m)と、次の足跡が左足か
		float m_walkedDistance = 0.0f;
		bool m_isNextFootLeft = true;

		// 詠唱の状態
		SpellCaster m_spellCaster;
	};
}
// end namespace basecross
