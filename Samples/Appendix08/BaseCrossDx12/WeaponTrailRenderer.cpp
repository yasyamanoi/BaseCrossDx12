/*!
@file WeaponTrailRenderer.cpp
@brief 剣閃を描くゲームオブジェクト 実体
*/

#include "stdafx.h"
#include "WeaponTrailRenderer.h"
// 剣閃1本ぶんのデータ
#include "WeaponTrail.h"
// 共有の名前のキー
#include "ResourceKeys.h"
// STEP3: std::remove_if を使う
#include <algorithm>

namespace basecross
{
	// STEP3: 同時に出せる剣閃の本数の上限。動的なメッシュは、作るときに決めた最大数を超えると例外になるので、本数にも上限を置く
	constexpr size_t MaxTrailCount = 4;

	// コンストラクタ
	WeaponTrailRenderer::WeaponTrailRenderer(const std::shared_ptr<Stage>& stage) :
		GameObjectEx(stage)
	{
	}

	// 初期化処理
	void WeaponTrailRenderer::OnCreate()
	{
		SetupMesh();
		SetupDraw();
		// STEP1: 剣閃を出す側(Player)が見つけられるように、名前を付けて登録する
		GetStage()->SetSharedGameObject(SharedKey::WeaponTrails, GetThis<WeaponTrailRenderer>());
	}

	// 更新処理
	void WeaponTrailRenderer::OnUpdate(double delta)
	{
		// STEP1: ここでは何もしない。刃の位置は OnUpdate2 で読む
	}

	// STEP1: 刃の位置を記録して、帯を作り直す。
	// 武器を手の位置へ動かすのは Player の Animator で、コンポーネントの更新は、全部の OnUpdate より後に行われる。
	// OnUpdate で読むと、1フレーム前の位置になり、帯の先が刃から離れる。OnUpdate2 は、このフレームの位置が決まった後に呼ばれる
	void WeaponTrailRenderer::OnUpdate2(double delta)
	{
		for (const std::shared_ptr<WeaponTrail>& trail : m_trails)
		{
			// STEP2: 経過時間を渡して、古い記録を外せるようにする
			trail->Update(ToSeconds(delta));
		}
		// STEP3: 消え終わった剣閃を、一覧から外す。std::remove_if は、残す物を前へ詰めて、残りの始まりを返すだけなので、erase で切り落とす
		m_trails.erase(
			std::remove_if(m_trails.begin(), m_trails.end(), [](const std::shared_ptr<WeaponTrail>& trail) { return trail->IsFinished(); }),
			m_trails.end());
		UpdateMesh();
	}

	// STEP1: 剣閃を始める
	std::shared_ptr<WeaponTrail> WeaponTrailRenderer::StartTrail(const std::shared_ptr<Weapon>& weapon)
	{
		// STEP3: 上限まで出ていたら、一番古い1本を外して、新しい振りの帯を必ず出す。
		// 呼んだ側は weak_ptr で覚えているので、外した剣閃を後で End しようとしても、lock() が空になるだけ
		if (m_trails.size() >= MaxTrailCount)
		{
			m_trails.erase(m_trails.begin());
		}
		m_trails.push_back(std::make_shared<WeaponTrail>(weapon));
		return m_trails.back();
	}

	// STEP1: 剣閃を全部消す
	void WeaponTrailRenderer::ClearTrails()
	{
		m_trails.clear();
		UpdateMesh();
	}

	// STEP1: メッシュを用意する
	void WeaponTrailRenderer::SetupMesh()
	{
		// 動的なメッシュは、作るときに最大数を決め、超えると例外になる。帯がいちばん長くなったときに合わせる
		// STEP3: 全部の剣閃が、いちばん長くなった場合の数にする
		m_trailMesh = BaseMesh::CreateDynamicMesh<VertexPositionColorTexture>(WeaponTrail::MaxVertexCount * MaxTrailCount, WeaponTrail::MaxIndexCount * MaxTrailCount);
	}

	// STEP1: 見た目を用意する
	void WeaponTrailRenderer::SetupDraw()
	{
		// 剣閃は物ではなく光の跡なので、光の影響を受けず、影を落とさない描画コンポーネントを使う。
		// 描く面は指定しない(両面)。帯は、裏からも見える
		auto draw = AddComponent<PCTStaticDraw>();
		draw->SetBaseMesh(m_trailMesh);
		// STEP6: 模様を貼る。画像の色は、頂点の色に掛け合わされる。黒い所は、加算では何も足さないので、背景を透明にしなくても見えない。
		// UV は 0 から 1 の中なので、繰り返し(SetTextureWrapEnabled)は指定しない
		draw->SetBaseTexture(TextureKey::Trail);
		// STEP4: 加算で描く。「帯の色 × 透明度」を後ろの色に足すので、重なるほど明るくなり、光っているように見える。
		// 後ろが明るい所では、足した色が上限に近づいて、白っぽく見える
		draw->SetBlendAdditive(true);
		// 半透明の物は、不透明な物を全部描いた後に描かれる。
		// STEP4: 加算でも true にする。false だと不透明な物と同じ順番で描かれ、帯より後に描かれた物が、奥にあっても帯の上に重なる(帯は奥行きを書き込まないため)
		SetAlphaActive(true);
	}

	// STEP1: 剣閃の形をメッシュに入れる。
	// 頂点は世界の座標で作るので、このゲームオブジェクトは原点に置いたまま動かさない。
	// STEP3: 全部の剣閃を1つの形につなげる。描画コンポーネントとメッシュは1つのままなので、振っても描画の物は増えない
	void WeaponTrailRenderer::UpdateMesh()
	{
		ColorMeshData mesh;
		for (const std::shared_ptr<WeaponTrail>& trail : m_trails)
		{
			MeshShapes::AppendMesh(mesh, trail->CreateMesh());
		}
		// 剣閃が無いときは、空の形を渡すので、何も描かれない
		m_trailMesh->SetVertices(mesh.vertices, mesh.indices);
	}
}
// end namespace basecross
