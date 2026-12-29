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
	// 持っている武器を weak_ptr で覚えるだけなので、ヘッダでは名前の宣言だけにする(中身は Player.cpp で Weapon.h を読み込む)
	class Weapon;

	// 剣閃(weak_ptr で覚える)と、それを描く物。ヘッダでは、名前の宣言だけにする
	class WeaponTrail;
	class WeaponTrailRenderer;

	// 武器で叩かれる物(樽・壁の箱)の共通の窓口。ヘッダでは、名前の宣言だけにする(中身は Player.cpp で Hittable.h を読み込む)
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

		// シェイプ(カプセル)の、中心の線分(下の端 bottom・上の端 top。ワールド。単位はm)と半径(m)
		struct BodyCapsule
		{
			Vec3 bottom;
			Vec3 top;
			float radius = 0.0f;
		};

		// 今のシェイプの位置と大きさを返す。カメラが、近くの面がシェイプに入ったかを調べるために使う。
		// 大きさは、SetupPhysics で物理に渡した値と同じ。同じ数字をカメラに写さず、持ち主の Player が答える
		BodyCapsule GetBodyCapsule() const;

		// 騎士と、持っている武器を、描くか描かないかを切り替える。描かないだけで、更新・物理・入力・武器の当たりは今のまま動く(ステージは、描かない物の影も描かないので、影も消える)。
		// 武器は別のゲームオブジェクトなので、騎士だけ描かないと、武器だけが宙に浮いて見える。どの武器を持っているかは Player だけが知っているので、ここでまとめて切り替える
		// 剣閃も同じに切り替える
		void SetBodyVisible(bool visible);

		// STEP8: オーラの動き(GameStage のラムダ式)からも聞くので、public にした。
		// 持っている武器を返す。持っていないとき(まだ拾っていない、または武器が片付けられた)は nullptr
		std::shared_ptr<Weapon> GetHeldWeapon() const;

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

		// 武器を持っていれば、振る動きを始める。持っていないときや、振っている途中は何もしない
		void StartAttack();

		// 武器(付け根から剣先までの刃)が、叩かれる物(樽・Dynamic の箱)に届いていれば、その物を叩く(樽は1回目は飛ばし、2回目は壊す。箱は飛ばす)。
		// 振っている間の、攻撃が当たる時間の間だけ調べる。
		// 1回の振りで、同じ物は1回しか叩かない。違う物は、何個でも叩く
		void CheckAttackHit();

		// この物を、今の振りですでに叩いたかどうかを返す
		bool IsAlreadyHitInThisSwing(const std::shared_ptr<GameObject>& object) const;

		// ステージの、剣閃を描く物を返す。無ければ nullptr
		std::shared_ptr<WeaponTrailRenderer> FindTrailRenderer() const;

		// 振る動きが終わったら、今の武器の構えに戻る(構えが無い武器なら、元の動きに戻る)。振っていないときは何もしない
		void UpdateAttack();

		// 上半身のレイヤーを、今の武器の構えに合わせる。構えがあれば繰り返し再生し、構えが無いか、武器を持っていなければ外す
		void ApplyWeaponStance();

		// X ボタンが押されたときの処理。持っていなければ近くの武器を拾う。持っていて、近くに別の武器があれば持ち替え、無ければ前に置く
		void HandleWeaponButton();

		// 拾える距離の中にある、一番近い武器を返す。手に持っている武器は候補にしない。無ければ nullptr
		std::shared_ptr<Weapon> FindNearbyWeapon() const;

		// 武器を右手に持ち、構えを合わせる
		void HoldWeapon(const std::shared_ptr<Weapon>& weapon);

		// 手の武器を、床の点(単位はm)に置く。持っていないときは何もしない
		void ReleaseWeapon(const Vec3& floorPosition);

		// 手の武器を手放せるときに true(床に立っていて、振っている途中でない)
		bool CanReleaseWeapon() const;

		// 持っている武器を、プレイヤーの前の床に置く。持っていないときや、手放せないときは何もしない
		void PutDownWeapon();

		// 持っている武器を、nextWeapon があった床の点に置いて、nextWeapon を持つ。手放せないときは何もしない
		void SwapWeapon(const std::shared_ptr<Weapon>& nextWeapon);

		// 狙っている間は、軌道のアーチを描く。狙っていないときは、アーチを消す。狙っている間に投げる
		void UpdateAim();

		// 狙えるときに true(床に立っていて、武器を振っている途中でない)
		bool CanAim() const;

		// 体の真ん中から投げ始めの位置 startPosition までの間が、何かでふさがっているときに true
		bool IsThrowStartBlocked(const Vec3& startPosition);

		// 狙っているときに true。歩く速さとアニメーションを変えるのに使う
		bool IsAiming() const;

		// 向いている水平の向き(長さ1)を返す
		Vec3 GetForward() const;

		// 投げ始めの位置(m)を返す。体の少し前の、胸の高さ
		Vec3 CalculateThrowStart() const;

		// 狙いの強さ strength(0から1)で投げるときの、始めの速度(m/秒)を返す
		Vec3 CalculateThrowVelocity(float strength) const;

		// 最初の位置に戻す。縦の速さも 0 に戻す。前のフレームの位置も一緒に設定する(瞬間移動)
		// 出ている剣閃は消す。振っている途中なら、移動した先から始め直す
		void ResetPosition();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// 縦の速さ(m/秒)。上向きが正、下向きが負。重力が毎フレームこれを変える。
		// 縦の速さ・接地・入力は、Player だけが使うので、土台ではなく Player に置く
		float m_verticalSpeed = 0.0f;

		// 床や箱の上に立っているとき true。最初は空中から始まるので false。
		// 毎フレーム、Move のあとに、物理のキャラクターの答え(IsGrounded)を写す
		bool m_isGrounded = false;

		// 持っている武器。武器の持ち主(寿命を決める側)はステージなので、Player は shared_ptr ではなく weak_ptr で借りるだけにする。
		// 拾う前は空(expired)。使うときは GetHeldWeapon で shared_ptr にして、nullptr でないか確かめてから使う
		std::weak_ptr<Weapon> m_weapon;

		// 上半身だけに効くレイヤーの番号。振る動きと、武器の構えに使う。0 番はベース層(歩き・走り・待機)で、その上に重ねる
		size_t m_upperBodyLayer = 0;

		// 振っている間 true。レイヤーに動きが残っているかを Animator に聞かず、自分で覚える
		bool m_isAttacking = false;

		// 今の振りの剣閃。持ち主は WeaponTrailRenderer なので、weak_ptr で借りる
		std::weak_ptr<WeaponTrail> m_trail;

		// 前のフレームの刃(付け根と剣先。ワールド。単位はm)。刃が1フレームで通った所を調べるために覚える。振り始めに、今の刃で初期化する
		Vec3 m_previousBasePosition;
		Vec3 m_previousTipPosition;
		// 瞬間移動した直後は true。覚えている刃が移動する前の場所の物なので、次に当たりを調べるときに使わない
		bool m_isPreviousBladeStale = false;

		// 今の振りで、もう叩いた物(樽・箱)。攻撃が当たる時間は何フレームも続くので、覚えておかないと、同じ物を1回の振りの中で何回も叩いてしまう
		// (樽なら、1回目で飛ばし、すぐ2回目で壊してしまう。箱なら、毎フレーム力が加わって、飛びすぎる)。
		// 樽と箱は別のクラスだが、どちらも GameObject なので、GameObject として1つの一覧にまとめて覚える。
		// 物の持ち主はステージなので、weak_ptr で借りるだけにする。振り始めに空にする
		std::vector<std::weak_ptr<GameObject>> m_hitObjects;

		// プレイヤーが何をしたいか(移動・ダッシュ・拾う・振る・ジャンプ・リセット)を答えてくれるクラス。
		// Player だけが使い、寿命も Player と同じなので、ポインタではなく、そのまま持つ
		PlayerInput m_input;
	};
}
// end namespace basecross
