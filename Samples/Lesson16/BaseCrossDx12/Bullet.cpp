/*!
@file Bullet.cpp
@brief 弾のオブジェクト 実体
*/

#include "stdafx.h"
#include "Bullet.h"
// 当たった相手を Barrel 型として扱うので読み込む
#include "Barrel.h"
// テクスチャ・メッシュ・タグのキー
#include "ResourceKeys.h"

namespace basecross
{
	// 弾の直径(m)
	constexpr float BulletDiameter = 0.3f;
	// 弾の速さ(m/秒)。速すぎると、1フレームで進む距離が長くなり、薄い物を飛び越えて当たらなくなる
	// (衝突判定は、その瞬間に重なっているかだけを調べるため)。
	// 10m/秒なら、60fps で1フレームに約 0.17m 進み、弾の直径(0.3m)より短い。
	// 実測: 厚さ 0.5m の門の柱に 60fps で17発ずつ撃つと、10m/秒と 25m/秒は全弾命中、50m/秒は16発、100m/秒は4発しか当たらなかった
	constexpr float BulletSpeed = 10.0f;
	// 弾が飛んでいられる時間(秒)。この時間がたつと、何にも当たらなくても戻る。
	// 1.5秒 × 10m/秒 = 15m 飛ぶ(床の幅は 20m)
	constexpr float BulletLifeSeconds = 1.5f;

	// コンストラクタ
	// STEP2: 受け取った値を、初期化子リストでメンバ変数に入れる。位置と向きは、撃つとき(Launch)に決まる
	Bullet::Bullet(const std::shared_ptr<Stage>& stage, const std::shared_ptr<GameObject>& owner) :
		GameObject(stage),
		m_owner(owner)
	{
	}

	// 初期化処理
	void Bullet::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
		SetupCollision();
		// STEP2: 作った直後の弾は、撃たれるまで使わない。止めて、隠しておく
		SetActive(false);
	}

	// 更新処理
	void Bullet::OnUpdate(double delta)
	{
		const float deltaSeconds = static_cast<float>(delta);
		auto transform = GetComponent<Transform>();

		// 向き(長さ1) × 速さ(m/秒) × 経過時間(秒) = このフレームで進む距離(m)
		transform->SetPosition(transform->GetPosition() + m_direction * (BulletSpeed * deltaSeconds));

		// STEP2: 残りの時間を減らして、なくなったら戻る
		m_remainingSeconds -= deltaSeconds;
		if (m_remainingSeconds <= 0.0f)
		{
			Recall();
		}
	}

	// STEP2: 他の物にぶつかった最初のフレームに呼ばれる。何に当たっても弾は戻る
	void Bullet::OnCollisionEnter(const CollisionPair& pair)
	{
		// 相手が樽なら、壊してもらう
		const std::shared_ptr<Barrel> barrel = GetBarrel(pair);
		if (barrel)
		{
			barrel->Break();
		}

		Recall();
	}

	// 影(シャドウマップ)を用意する
	void Bullet::SetupShadow()
	{
		// この弾の影を作る。影の形に使うメッシュは、見た目と同じ球にする
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(MeshKey::Sphere);
	}

	// 見た目(描画コンポーネント)を用意する
	void Bullet::SetupDraw()
	{
		// 描画コンポーネントを付けて、球のメッシュと、球と同じ模様を指定する
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(MeshKey::Sphere);
		draw->SetBaseTexture(TextureKey::Ball);
		// 球と同じ模様には半透明の部分があるので、透けて見せる
		SetAlphaActive(true);
	}

	// STEP2: 大きさを設定する。位置は、撃つとき(Launch)に決める
	void Bullet::SetupTransform()
	{
		auto transform = GetComponent<Transform>();
		// 球のメッシュは直径 1m なので、直径をそのまま大きさ(倍率)にすれば、その直径の球になる
		transform->SetScale(Vec3(BulletDiameter, BulletDiameter, BulletDiameter));
	}

	// 衝突判定を用意する
	void Bullet::SetupCollision()
	{
		// 球の形の衝突判定を付ける。大きさは Transform の大きさ(直径 0.3m)がそのまま使われる
		auto collision = AddComponent<CollisionSphere>();
		// 弾は Fixed にしない。ぶつかったときのコールバックは Fixed でない側にだけ来るので、
		// 弾が OnCollisionEnter を受け取るには Fixed でない必要がある
		collision->SetFixed(false);
		// 撃った者とは当たらないようにする。弾は撃った者の体と重なる位置から撃ち出されるので、除外しないと、撃ってすぐ(最初の衝突判定で)撃った者に当たって戻る(60fps での実測。フレームレートが低いと、1フレームで体の外まで進んで当たらないこともある)。
		// STEP2: 除外は、弾を作ったときの1回だけにする。弾は使い回すので、撃つたびに足すと、除外の一覧が増え続けてしまう(同じ相手かどうかは調べずに足される)。
		// 撃った者が既にいないとき(lock が空)は、除外する相手がいないので飛ばす
		const std::shared_ptr<GameObject> owner = m_owner.lock();
		if (owner)
		{
			collision->AddExcludeCollisionGameObject(owner);
		}
		// コインは通り抜ける。タグで除外すれば、コインが何枚あっても、そもそも当たらなくなる
		// (OnCollisionEnter の中で見分けて return する第14回のやり方とは違い、衝突判定そのものが起きない)
		collision->AddExcludeCollisionTag(TagKey::Coin);
	}

	// 当たった相手が樽ならその樽を返す。樽でなければ nullptr を返す
	std::shared_ptr<Barrel> Bullet::GetBarrel(const CollisionPair& pair) const
	{
		// 相手の衝突判定コンポーネントは weak_ptr で持っている。lock() で shared_ptr を取り出すが、
		// 相手がもう無ければ空(nullptr)になるので、使う前に必ず確かめる
		const std::shared_ptr<Collision> otherCollision = pair.m_Dest.lock();
		if (!otherCollision)
		{
			return nullptr;
		}

		// 本当に樽なら dynamic_pointer_cast が成功して中身が入り、壁や箱など別の物なら nullptr になる
		return std::dynamic_pointer_cast<Barrel>(otherCollision->GetGameObject());
	}

	// STEP2: 撃つ。止めていた弾を、位置と向きを決めて、動かし始める
	void Bullet::Launch(const Vec3& position, const Vec3& direction)
	{
		// SetPosition ではなく ResetPosition を使う。弾を止めている間は、前のフレームの位置が更新されず、古いまま残っている。
		// SetPosition だと、その古い位置から一気に動いてきた扱いになり、撃った場所が壁などに重なっているとき、
		// 衝突判定が間違った向きから押し戻して、弾を壁の裏へ押し出すことがある(実測)。
		// ResetPosition は今の位置と前の位置の両方を設定するので、最初からそこにいた扱いになる(Player::ResetPosition と同じ理由)
		GetComponent<Transform>()->ResetPosition(position);
		m_direction = direction;
		m_remainingSeconds = BulletLifeSeconds;
		SetActive(true);
	}

	// STEP2: 撃たれて飛んでいる最中(使用中)なら true を返す
	bool Bullet::IsActive() const
	{
		return m_isActive;
	}

	// STEP2: 弾を戻す。止めて、隠す。消すわけではないので、次の Launch でまた使える
	void Bullet::Recall()
	{
		// 戻っている弾を、もう一度戻さない。壁の箱と箱の継ぎ目のように、2つの物に同時に重なると、
		// 同じフレームに OnCollisionEnter が2回呼ばれ、Recall も2回呼ばれる(実測)。1回目で空きになっているので、2回目は何もしない。
		// 今は2回目を通しても動きは変わらないが、戻すときにすることが増えたとき(数える、音を鳴らすなど)に、二重に実行されないようにする
		if (!m_isActive)
		{
			return;
		}

		SetActive(false);
	}

	// STEP2: 使用中か空きかを切り替える
	void Bullet::SetActive(bool isActive)
	{
		// SetUpdateActive は OnUpdate と衝突判定を、SetDrawActive は見た目と影を止める。別々のフラグなので、両方そろえて切り替える。
		// 片方だけだと、見えない弾が飛び続けて樽を壊したり、動かない弾が空中に見え続けたりする(実測)
		SetUpdateActive(isActive);
		SetDrawActive(isActive);
		m_isActive = isActive;
	}

}
// end namespace basecross
