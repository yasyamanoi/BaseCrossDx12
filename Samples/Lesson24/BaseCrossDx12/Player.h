/*!
@file Player.h
@brief プレイヤー(コントローラで動かすキャラクター)
*/


#pragma once
#include "stdafx.h"
// PlayerInput をメンバ変数の型に使うので、ヘッダで読み込む
#include "PlayerInput.h"
// BulletPool をメンバ変数の型に使うので、ヘッダで読み込む
#include "BulletPool.h"

namespace basecross
{
	// 当たった相手を調べる関数の戻り値に使う。詳しい中身は Player.cpp で読み込む
	class Coin;
	// STEP4: 当たった相手を調べる関数の戻り値に使う。詳しい中身は Player.cpp で読み込む
	class Enemy;
	// 乗っている床を覚える変数の型と、当たった相手を調べる関数の戻り値に使う。詳しい中身は Player.cpp で読み込む
	class MovingFloor;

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

		// STEP4: 敵に捕まった(ぶつかった)ら true を返す。最初の位置に戻る(ResetPosition)と false に戻る
		bool IsCaught() const;

		// 使用中(飛んでいる)の弾の数を返す
		int GetActiveBulletCount() const;

		// 用意してある弾の数を返す
		int GetBulletCount() const;

		// STEP4: 最初の位置に戻す。縦の速さも 0 に戻す。前のフレームの位置も一緒に設定する(瞬間移動)。
		// 敵に捕まったときに、GameStage が呼ぶので、private から public に移した
		void ResetPosition();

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

		// ぶつかった相手のオブジェクトを返す。相手がもう無ければ nullptr を返す
		std::shared_ptr<GameObject> GetOpponent(const CollisionPair& pair) const;

		// 当たった相手がコインならそのコインを返す。コインでなければ nullptr を返す
		std::shared_ptr<Coin> GetCoin(const CollisionPair& pair) const;

		// STEP4: 当たった相手が敵ならその敵を返す。敵でなければ nullptr を返す
		std::shared_ptr<Enemy> GetEnemy(const CollisionPair& pair) const;

		// 当たった相手が動く床ならその床を返す。動く床でなければ nullptr を返す
		std::shared_ptr<MovingFloor> GetMovingFloor(const CollisionPair& pair) const;

		// 乗っている床があれば、その床が動いた分だけ一緒に動き、床の速さを覚える。
		// 床がなければ、立っているときは覚えた速さを捨て、空中にいるときは覚えた速さのまま進む(慣性)。経過時間(秒)を受け取る
		void CarryByFloor(float deltaSeconds);

		// 進む方向に、なめらかに体を向ける。経過時間(秒)ぶんだけ、今の向きを目標の向きに近づける。
		// 方向の長さが0(止まっている)ときは、今の向きのままにする
		void FaceDirection(const Vec3& direction, float deltaSeconds);

		// 今の状況から、再生すべきアニメーションのキーを1つ返す。切り替えの条件はここだけに書く
		std::wstring SelectAnimation(const Vec3& moveDirection) const;

		// 今再生しているものと違うときだけ、アニメーションを切り替える
		void ChangeAnimation(const std::wstring& animationKey);

		// 撃つボタンを押している間、決まった間隔で撃つ
		void UpdateShooting(float deltaSeconds);

		// 弾を撃つ。騎士の向いている前方に、プールの弾を撃つ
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

		// 次に撃てるまでの残り時間(秒)。0 以下なら撃てる。撃つたびに ShootIntervalSeconds ふえ、毎フレーム減っていく
		float m_shootCooldownSeconds = 0.0f;

		// 今の体の向き(Y軸まわりの角度。ラジアン)。-π から π の範囲に収める。最初は 0(モデルの正面 -Z を向く)。
		// Transform から読み戻すことはできないので、自分で覚える(GetRotation は、四元数から作り直した値を返すため、設定した角度とは違う値になる)
		float m_yawRadians = 0.0f;

		// STEP4: 敵に捕まったとき true。衝突判定のコールバックが true にし、ResetPosition が false に戻す。
		// 戻す処理はコールバックの中ではせず、GameStage が確かめてから、敵と一緒に戻す
		bool m_isCaught = false;

		// 乗っている動く床。床の持ち主はステージの一覧で、ここは見ているだけなので weak_ptr にする。
		// 衝突判定のコールバックが、立っている間、毎フレーム覚え直す。運ぶのに使ったら、すぐ忘れる(離れたら運ばない)
		std::weak_ptr<MovingFloor> m_ridingFloor;

		// 動く床から受け継いだ、水平方向の速さ(m/秒)。縦(Y)は、m_verticalSpeed が受け持つので 0。
		// 床に乗っている間は、毎フレーム、床の速さに覚え直す。跳んだり、歩いて床から落ちたりして床を離れたあとは、
		// 着地するまで、この速さのまま水平に進み続ける(慣性)。床ではない物の上に立つと、0 に戻す
		Vec3 m_inheritedVelocity = Vec3(0.0f, 0.0f, 0.0f);

		// Transform と Animator のコンポーネント。毎フレーム使うので、OnCreate で1回だけ覚える(DigitSprite の m_draw と同じ考え方)。
		// GetComponent は、コンポーネントの入れ物(map)を端から1つずつ dynamic_pointer_cast で調べて探す(GameObject.h の SearchDynamicComponent)ので、
		// 毎フレーム何度も呼ぶより、作ったときに1回覚えるほうがよい。
		// 自分のコンポーネントを shared_ptr で覚えても循環参照にならない(コンポーネントは持ち主を weak_ptr で見ている。Component.h の m_gameObject)。
		// 覚えるのは AddComponent / GetComponent のあと(SetupTransform と SetupAnimator の中)。RemoveComponent すると古いコンポーネントが残る
		std::shared_ptr<Transform> m_transform;
		std::shared_ptr<Animator> m_animator;

		// 弾をあらかじめまとめて作っておき、使い回す入れ物。
		// Player だけが使い、寿命も Player と同じなので、ポインタではなく、そのまま持つ(PlayerInput と同じ)
		BulletPool m_bulletPool;

		// プレイヤーが何をしたいか(移動・ダッシュ・ジャンプ・リセット・撃つ)を答えてくれるクラス。
		// Player だけが使い、寿命も Player と同じなので、ポインタではなく、そのまま持つ
		PlayerInput m_input;
	};
}
// end namespace basecross
