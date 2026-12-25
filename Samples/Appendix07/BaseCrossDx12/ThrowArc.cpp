/*!
@file ThrowArc.cpp
@brief 投げる物の軌道を表すアーチ 実体
*/

#include "stdafx.h"
#include "ThrowArc.h"
// テクスチャと共有の名前のキー
#include "ResourceKeys.h"
// 重力と床の高さ
#include "StageSettings.h"
// STEP4: 帯の形を作る関数
#include "MeshShapes.h"
// STEP6: 投げた球を見分ける
#include "ThrownBall.h"
// STEP6: 球の半径
#include "ThrowSettings.h"
// std::fmod を使う
#include <cmath>

namespace basecross
{
	// STEP3: 点を1つ置く時間の間隔(秒)。大きくすると点が減り、アーチが折れ線に見えてくる
	constexpr float PointIntervalSeconds = 0.05f;
	// STEP3: 点を置くのは、最大でこの回数まで(0.05 秒 × 60 回 = 3 秒先まで)
	constexpr int MaxPointSteps = 60;
	// STEP4: アーチの帯の幅(m)と、矢印1つ分の長さ(m)
	constexpr float ArcWidth = 0.3f;
	constexpr float ArrowLength = 0.4f;
	// STEP5: 矢印が進む向きへ流れる速さ(m/秒)
	constexpr float ArrowFlowSpeed = 1.5f;
	// STEP4: メッシュに入れられる頂点とインデックスの最大数。動的なメッシュは、作るときに最大数を決め、超えると例外になる。
	// 点は最大 61 個(MaxPointSteps + 1)で、頂点は点ごとに2つの 122 個、インデックスは区間ごとに6つの 360 個。少し余裕を持たせる
	constexpr size_t MaxVertexCount = 128;
	constexpr size_t MaxIndexCount = MaxVertexCount * 3;

	// コンストラクタ
	ThrowArc::ThrowArc(const std::shared_ptr<Stage>& stage) :
		GameObjectEx(stage)
	{
	}

	// 初期化処理
	void ThrowArc::OnCreate()
	{
		SetupMesh();
		SetupDraw();
		// STEP4: 狙うまでは描かない
		Hide();
		// STEP4: 狙う側(Player)が見つけられるように、名前を付けて登録する
		GetStage()->SetSharedGameObject(SharedKey::ThrowArc, GetThis<ThrowArc>());
	}

	// 更新処理
	void ThrowArc::OnUpdate(double delta)
	{
		// STEP5: 画像を貼る位置を、時間で少しずつずらす。V を足すと、模様は V の小さいほう(進む向き)へ動いて見える。
		// 画像は繰り返して貼っているので、1 増えると同じ見た目に戻る。そこで、1 を超えた分だけを残し、値が大きくなり続けないようにする
		m_scrollV = std::fmod(m_scrollV + ArrowFlowSpeed * ToSeconds(delta) / ArrowLength, 1.0f);
		GetComponent<PCTStaticDraw>()->SetUVOffset(Vec2(0.0f, m_scrollV));
	}

	// STEP4: アーチを描く
	void ThrowArc::Show(const Vec3& startPosition, const Vec3& velocity, const std::shared_ptr<GameObject>& thrower)
	{
		// STEP3: 投げ始めの位置に置き、頂点は、そこからの差で作る。
		// 半透明の物は、この位置がカメラから遠い順に描かれるので、原点に置いたままにすると、描く順番が合わなくなる
		SetPosition(startPosition);
		const std::vector<Vec3> points = CalculatePoints(startPosition, velocity, thrower);
		const ColorMeshData ribbon = MeshShapes::CreateRibbon(points, ArcWidth, ArrowLength, Col4(1.0f, 1.0f, 1.0f, 0.85f));
		// 頂点とインデックスを丸ごと入れ替える。数は、前と違ってもよい。STEP6: 当たる所で終わるので、数は毎フレーム変わる
		m_arcMesh->SetVertices(ribbon.vertices, ribbon.indices);
		SetDrawActive(true);
	}

	// STEP4: アーチを描かない
	void ThrowArc::Hide()
	{
		SetDrawActive(false);
	}

	// STEP6: 投げる球を動かして、当たるかを調べる
	bool ThrowArc::CastBall(const Vec3& from, const Vec3& to, const std::shared_ptr<GameObject>& ignore, PhysicsHit& hit)
	{
		const Vec3 movement = to - from;
		// SphereCast は、球を向きの方へ動かして、最初に当たる物を1つ返す。半径は投げる球と同じにする。
		// 線(Raycast)で調べると、球の端が角をかすめるような当たりを見落とす
		if (!Physics::SphereCast(from, ThrowSetting::BallRadius, movement, movement.length(), hit, ignore))
		{
			return false;
		}
		// 飛んでいる球は、次に投げるときにはそこに無い。投げた直後の球は投げ始めの位置の目の前にあるので、数に入れると、アーチが消えてしまう
		return !std::dynamic_pointer_cast<ThrownBall>(hit.object);
	}

	// STEP3: 投げた物が通る点を並べる
	std::vector<Vec3> ThrowArc::CalculatePoints(const Vec3& startPosition, const Vec3& velocity, const std::shared_ptr<GameObject>& thrower)
	{
		const Vec3 gravity(0.0f, PhysicsSetting::GravityY, 0.0f);
		std::vector<Vec3> points;
		// 最初の点は、投げ始めの位置そのもの(差は 0)
		points.push_back(Vec3(0.0f, 0.0f, 0.0f));
		for (int step = 1; step <= MaxPointSteps; ++step)
		{
			const float time = static_cast<float>(step) * PointIntervalSeconds;
			// 放物線の式は、位置 = 速度 × 時間 + 重力 × 時間² ÷ 2。横は同じ速さで進み、縦は重力で下向きに曲がる。
			// STEP5: 物理は、一定の間隔(Physics::FixedTimeStep = 1/60 秒)ごとに「速度を重力で変えてから、その速度で進む」ので、式より少し下を通る。
			// 時間² を 時間 × (時間 + 間隔) にすると、物理が進めた位置と合う。合わせないと、落ちるころの球がアーチの下を通る(左トリガーをいっぱいに押し込んで投げると、球の半径(0.15m)に近い所まで外れる)
			const Vec3 point = velocity * time + gravity * (time * (time + Physics::FixedTimeStep) / 2.0f);

			// STEP6: 直前の点から次の点までの間に、当たる物があるかを調べる
			const Vec3 from = startPosition + points.back();
			const Vec3 to = startPosition + point;
			PhysicsHit hit;
			if (CastBall(from, to, thrower, hit))
			{
				// 当たったときの球の中心(hit.distance だけ進んだ所)を、最後の点にする。hit.point は球の表面が触れる点なので、使わない。
				// 始めから重なっていたときは距離が 0 で、直前の点と同じ場所になるので、足さない
				if (hit.distance > 0.0f)
				{
					Vec3 direction = to - from;
					direction.normalize();
					points.push_back(points.back() + direction * hit.distance);
				}
				break;
			}

			points.push_back(point);
			// 床より下の点まで置いたら終わる(床の外へ飛んだときに、ここで終わる)
			if (to.y < FloorSetting::TopY)
			{
				break;
			}
		}
		return points;
	}

	// STEP4: メッシュを用意する
	void ThrowArc::SetupMesh()
	{
		// 動的なメッシュは、コマンドリストが無くても作れるので、ここで作る。作った直後は、頂点が0個
		m_arcMesh = BaseMesh::CreateDynamicMesh<VertexPositionColorTexture>(MaxVertexCount, MaxIndexCount);
	}

	// 見た目(描画コンポーネント)を用意する
	void ThrowArc::SetupDraw()
	{
		// STEP3: 光の影響を受けず、頂点ごとに色を持てる描画コンポーネントを使う。軌道は物ではなく目印なので、
		// 光の当たり方で暗くならないほうがよい。頂点の型は、描画コンポーネントに合わせる(PCT は、位置・色・UV)
		auto draw = AddComponent<PCTStaticDraw>();
		// STEP4: キーではなく、自分で持っているメッシュを指定する
		draw->SetBaseMesh(m_arcMesh);
		draw->SetBaseTexture(TextureKey::Arrow);
		// STEP3: UV が 0 から 1 の外になっても、画像を繰り返して貼る。指定しないと、端の画素の色が伸びる
		draw->SetTextureWrapEnabled(true);
		// 透明な所を透けさせる。帯は上からも下からも見えるので、描く面は指定しない(両面)
		SetAlphaActive(true);
	}

}
// end namespace basecross
