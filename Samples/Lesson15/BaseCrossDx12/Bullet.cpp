/*!
@file Bullet.cpp
@brief 弾のオブジェクト 実体
*/

#include "stdafx.h"
#include "Bullet.h"
// STEP4: 当たった相手を Barrel 型として扱うので読み込む
#include "Barrel.h"
// テクスチャ・メッシュ・タグのキー
#include "ResourceKeys.h"

namespace basecross
{
	// STEP1: 弾の直径(m)
	constexpr float BulletDiameter = 0.3f;
	// STEP1: 弾の速さ(m/秒)。速すぎると、1フレームで進む距離が長くなり、薄い物を飛び越えて当たらなくなる
	// (衝突判定は、その瞬間に重なっているかだけを調べるため。STEP3 で衝突判定を付けると起きる)。
	// 10m/秒なら、60fps で1フレームに約 0.17m 進み、弾の直径(0.3m)より短い。
	// 実測: 厚さ 0.5m の門の柱に 60fps で17発ずつ撃つと、10m/秒と 25m/秒は全弾命中、50m/秒は16発、100m/秒は4発しか当たらなかった
	constexpr float BulletSpeed = 10.0f;
	// STEP2: 弾が飛んでいられる時間(秒)。この時間がたつと、何にも当たらなくても消える。
	// 1.5秒 × 10m/秒 = 15m 飛ぶ(床の幅は 20m)
	constexpr float BulletLifeSeconds = 1.5f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	Bullet::Bullet(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& direction, const std::shared_ptr<GameObject>& owner) :
		GameObject(stage),
		m_startPosition(position),
		m_direction(direction),
		m_owner(owner),
		m_remainingSeconds(BulletLifeSeconds)
	{
	}

	// 初期化処理
	void Bullet::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
		SetupCollision();
	}

	// 更新処理
	void Bullet::OnUpdate(double delta)
	{
		const float deltaSeconds = static_cast<float>(delta);
		auto transform = GetComponent<Transform>();

		// 向き(長さ1) × 速さ(m/秒) × 経過時間(秒) = このフレームで進む距離(m)
		transform->SetPosition(transform->GetPosition() + m_direction * (BulletSpeed * deltaSeconds));

		// STEP2: 残りの時間を減らして、なくなったら消える
		m_remainingSeconds -= deltaSeconds;
		if (m_remainingSeconds <= 0.0f)
		{
			Vanish();
		}
	}

	// STEP3: 他の物にぶつかった最初のフレームに呼ばれる。何に当たっても弾は消える
	void Bullet::OnCollisionEnter(const CollisionPair& pair)
	{
		// STEP4: 相手が樽なら、壊してもらう
		const std::shared_ptr<Barrel> barrel = GetBarrel(pair);
		if (barrel)
		{
			barrel->Break();
		}

		Vanish();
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

	// 最初の位置と大きさを設定する
	void Bullet::SetupTransform()
	{
		auto transform = GetComponent<Transform>();
		transform->SetPosition(m_startPosition);
		// 球のメッシュは直径 1m なので、直径をそのまま大きさ(倍率)にすれば、その直径の球になる
		transform->SetScale(Vec3(BulletDiameter, BulletDiameter, BulletDiameter));
	}

	// STEP3: 衝突判定を用意する
	void Bullet::SetupCollision()
	{
		// 球の形の衝突判定を付ける。大きさは Transform の大きさ(直径 0.3m)がそのまま使われる
		auto collision = AddComponent<CollisionSphere>();
		// 弾は Fixed にしない。ぶつかったときのコールバックは Fixed でない側にだけ来るので、
		// 弾が OnCollisionEnter を受け取るには Fixed でない必要がある
		collision->SetFixed(false);
		// STEP3: 撃った者とは当たらないようにする。弾は撃った者の体と重なる位置から生まれるので、除外しないと、生まれてすぐ(最初の衝突判定で)撃った者に当たって消える(60fps での実測。フレームレートが低いと、1フレームで体の外まで進んで当たらないこともある)。
		// 撃った者が既にいないとき(lock が空)は、除外する相手がいないので飛ばす
		const std::shared_ptr<GameObject> owner = m_owner.lock();
		if (owner)
		{
			collision->AddExcludeCollisionGameObject(owner);
		}
		// STEP3: コインは通り抜ける。タグで除外すれば、コインが何枚あっても、そもそも当たらなくなる
		// (OnCollisionEnter の中で見分けて return する第14回のやり方とは違い、衝突判定そのものが起きない)
		collision->AddExcludeCollisionTag(TagKey::Coin);
	}

	// STEP4: 当たった相手が樽ならその樽を返す。樽でなければ nullptr を返す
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

	// STEP2: 自分を消してほしいと、ステージに頼む
	void Bullet::Vanish()
	{
		// 物を持っているのはステージ(ステージの一覧が shared_ptr で持っている)なので、消す仕事もステージに頼む。
		// ステージには、自分を指す shared_ptr を渡す。GetThis は、その shared_ptr を作ってくれる。
		// this(ふつうのポインタ)を渡すことはできない。
		// 頼んだだけで、すぐには消えない。実際に一覧から外れるのは次のフレームの最初で、
		// それまでは、このフレームの残りの更新・衝突判定・描画は続く
		GetStage()->RemoveGameObject(GetThis<Bullet>());
	}

}
// end namespace basecross
