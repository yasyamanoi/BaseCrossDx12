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
// カメラのほうへ向ける計算
#include "Billboard.h"
// 火花を頼む相手(GameStage)を使うので読み込む
#include "GameStage.h"
// 火花の飛び散り方の設定(SparkPreset)を使う
#include "Spark.h"
// STEP4: 音の音量
#include "SoundSettings.h"

namespace basecross
{
	// 弾の直径(m)。当たり判定の球の直径で、光の板の一辺も同じ長さにする。
	// ただし point.png は、中心から縁までの距離(半径)の 0.75 倍のところで真っ黒になり、加算では黒は何も足されない。
	// そのため、光って見える範囲は直径の約 3/4 で、当たりの球(直径そのまま)より、見た目は少し小さい
	constexpr float BulletDiameter = 0.3f;
	// 弾の光の色。赤・緑・青の割合(0 から 1。単位は無い)で、少し黄色がかったオレンジ
	constexpr float BulletGlowRed = 1.0f;
	constexpr float BulletGlowGreen = 0.7f;
	constexpr float BulletGlowBlue = 0.2f;
	// 弾が1発当たったときに樽の体力を減らす量(点)。樽の最大の体力は 3
	constexpr int BulletDamage = 1;
	// 弾の速さ(m/秒)。速すぎると、1フレームで進む距離が長くなり、薄い物を飛び越えて当たらなくなる
	// (衝突判定は、その瞬間に重なっているかだけを調べるため)。
	// 10m/秒なら、60fps で1フレームに約 0.17m 進み、弾の直径(0.3m)より短い。
	// 実測: 厚さ 0.5m の門の柱に 60fps で17発ずつ撃つと、10m/秒と 25m/秒は全弾命中、50m/秒は16発、100m/秒は4発しか当たらなかった
	constexpr float BulletSpeed = 10.0f;
	// 弾が飛んでいられる時間(秒)。この時間がたつと、何にも当たらなくても戻る。
	// 1.5秒 × 10m/秒 = 15m 飛ぶ(床の幅は 20m)
	constexpr float BulletLifeSeconds = 1.5f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる。位置と向きは、撃つとき(Launch)に決まる
	Bullet::Bullet(const std::shared_ptr<Stage>& stage, const std::shared_ptr<GameObject>& owner) :
		GameObject(stage),
		m_owner(owner)
	{
	}

	// 初期化処理
	void Bullet::OnCreate()
	{
		SetupDraw();
		SetupTransform();
		SetupCollision();
		// 作った直後の弾は、撃たれるまで使わない。止めて、隠しておく
		SetActive(false);
	}

	// 更新処理
	void Bullet::OnUpdate(double delta)
	{
		const float deltaSeconds = static_cast<float>(delta);

		// 向き(長さ1) × 速さ(m/秒) × 経過時間(秒) = このフレームで進む距離(m)
		m_transform->SetPosition(m_transform->GetPosition() + m_direction * (BulletSpeed * deltaSeconds));

		// 残りの時間を減らして、なくなったら戻る
		m_remainingSeconds -= deltaSeconds;
		if (m_remainingSeconds <= 0.0f)
		{
			Recall();
		}
	}

	// 弾をカメラのほうへ向ける
	void Bullet::OnUpdate2(double delta)
	{
		// OnUpdate2 は、全部の OnUpdate と衝突判定が終わったあとに呼ばれる。弾はこのフレームの動きを終えているので、動き終わった位置を基準に向きを決められる。
		// ただし、カメラ自身が動くのはステージの更新の最後(OnUpdate2 のあと)なので、ここで読めるのは、画面に映るカメラの位置の1フレーム前になる。
		// そのずれ(向きの誤差)は、カメラが速く動くほど、弾とカメラが近いほど大きい。カメラを全速(1秒に 120 度)で回しながら撃って測ると、最大でも約 3.5 度だった
		const Vec3 cameraPosition = GetStage()->GetCamera()->GetEye();
		// 弾は宙に浮いていて、カメラが上にあれば板の表を上へ傾け、下にあれば下へ傾ける(上下も含めた全部の向き)。
		// Y 軸まわりだけだと、上から見下ろしたとき、板が立ったまま細く見えてしまう
		m_rotationRadians = Billboard::CalculateRotationRadians(m_transform->GetPosition(), cameraPosition, m_rotationRadians);
		m_transform->SetRotation(m_rotationRadians);
	}

	// 他の物にぶつかった最初のフレームに呼ばれる。何に当たっても弾は戻る
	void Bullet::OnCollisionEnter(const CollisionPair& pair)
	{
		// もう戻っている弾(Recall のコメントにある、同じフレームの2回目の呼び出し)では、何もしない。
		// 火花を2回散らさないため(箱の継ぎ目に撃つと、同じフレームに2つの箱に当たって、2回呼ばれることを実測した)
		if (!m_isActive)
		{
			return;
		}

		// 何に当たっても、当たった所に火花を散らす
		EmitHitSparks();

		// 相手が樽なら、体力を減らしてもらう(壊れるかどうかは、樽が決める)
		const std::shared_ptr<Barrel> barrel = GetBarrel(pair);
		if (barrel)
		{
			barrel->Damage(BulletDamage);
		}
		// STEP2: 何に当たっても、当たった音を鳴らす。上の「戻った弾は何もしない」を通ったあとなので、同じフレームの2回目では鳴らない。
		// STEP4: ただし、この弾で樽が壊れたときは鳴らさない。壊れる音が同じフレームに鳴るので、2つを重ねると、大きくなりすぎて壊れる音が聞き取りにくい
		const bool isBarrelBroken = barrel && barrel->IsBroken();
		if (!isBarrelBroken)
		{
			BaseScene::Get()->GetXAudio2Manager()->Start(SoundKey::Hit, SoundSetting::PlayOnce, SoundSetting::HitVolume);
		}

		Recall();
	}

	// 見た目(描画コンポーネント)を用意する
	void Bullet::SetupDraw()
	{
		// 球ではなく、光の板にする。頂点の色を持つ正方形の板のメッシュに、光の画像を貼る。付けたコンポーネントはメンバ変数に覚える。
		// 影(Shadowmap)は付けない。影の形は板のメッシュ(正方形)で決まり、画像の模様は関係しない。光の影が四角く落ちても、光らしくない
		m_draw = AddComponent<PCTStaticDraw>();
		m_draw->SetBaseMesh(MeshKey::ColorSquare);
		m_draw->SetBaseTexture(TextureKey::Point);
		// 加算で描く。描く色を、もとの画面の色に足す。point.png の黒い部分は、足しても何も変わらないので、四角く残らない。
		// 普通の半透明では、「描く色をそのまま足したうえで、もとの色を(1 - アルファ)倍する」。point.png のアルファは 1 なので、
		// もとの色が 0 倍になり、黒い部分も黒く塗られて、四角い黒が残る
		m_draw->SetBlendAdditive(true);
		// 色は SetDiffuse で付ける。このコンポーネントは光を受けないので、板の向きや光の向きに関係なく、付けた色がそのまま出る。
		// 4つ目(アルファ)は、加算で描くときに色へ掛けられるので 1 にする
		m_draw->SetDiffuse(Col4(BulletGlowRed, BulletGlowGreen, BulletGlowBlue, 1.0f));
		// 加算の物にも SetAlphaActive(true) を付ける。付けないと不透明の物と同じ組(作った順)で描かれ、
		// 加算は深度を書かないので、あとから描かれる奥の物に上書きされて、光が隠れて見えなくなることがある(描かれる順は、実際に確かめた)。
		// 付ければ、不透明の物を全部描いたあとに、カメラから遠い順に描かれる
		SetAlphaActive(true);
	}

	// 大きさを設定する。位置は、撃つとき(Launch)に決める
	void Bullet::SetupTransform()
	{
		// Transform は最初から付いているので、GetComponent で取り出してメンバ変数に覚える
		m_transform = GetComponent<Transform>();
		// 板のメッシュは一辺 1m なので、直径をそのまま大きさ(倍率)にすれば、その長さの板になる(Z は板が平らなので意味が無い)
		m_transform->SetScale(Vec3(BulletDiameter, BulletDiameter, BulletDiameter));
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
		// 除外は、弾を作ったときの1回だけにする。弾は使い回すので、撃つたびに足すと、除外の一覧が増え続けてしまう(同じ相手かどうかは調べずに足される)。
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

	// 今いる所に、火花を散らしてほしいと、ステージに頼む
	void Bullet::EmitHitSparks() const
	{
		// 火花を持っているのは GameStage。GetStage() は Stage 型なので、dynamic_pointer_cast で GameStage 型に直して頼む。
		// 別のステージだったら nullptr になるので、使う前に確かめる(Scene::UpdateUI と同じ)
		const std::shared_ptr<GameStage> gameStage = std::dynamic_pointer_cast<GameStage>(GetStage());
		if (!gameStage)
		{
			return;
		}
		// 飛び散り方は、小さな火花の設定(SparkPreset::Hit)
		gameStage->EmitSparks(m_transform->GetPosition(), SparkPreset::Hit);
	}

	// 撃つ。止めていた弾を、位置と向きを決めて、動かし始める
	void Bullet::Launch(const Vec3& position, const Vec3& direction)
	{
		// SetPosition ではなく ResetPosition を使う。弾を止めている間は、前のフレームの位置が更新されず、古いまま残っている。
		// SetPosition だと、その古い位置から一気に動いてきた扱いになり、撃った場所が壁などに重なっているとき、
		// 衝突判定が間違った向きから押し戻して、弾を壁の裏へ押し出すことがある(実測)。
		// ResetPosition は今の位置と前の位置の両方を設定するので、最初からそこにいた扱いになる(Player::ResetPosition と同じ理由)
		m_transform->ResetPosition(position);
		m_direction = direction;
		m_remainingSeconds = BulletLifeSeconds;
		SetActive(true);
	}

	// 撃たれて飛んでいる最中(使用中)なら true を返す
	bool Bullet::IsActive() const
	{
		return m_isActive;
	}

	// 弾を戻す。止めて、隠す。消すわけではないので、次の Launch でまた使える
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

	// 使用中か空きかを切り替える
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
