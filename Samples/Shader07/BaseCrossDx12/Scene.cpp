/*!
@file Scene.cpp
@brief シーンクラス　実体
*/
#include "stdafx.h"
#include "GameStage.h"
// テクスチャとモデルのキー
#include "ResourceKeys.h"
// 画面に、今の霧の種類を出す
#include "Fog.h"
// STEP8: 画面に、今の時刻を出す
#include "Sky.h"
// 描いた命令の数と時間(PNTShaderDraw の統計)を、画面に出す
#include "PNTShaderDraw.h"
#include <iomanip>
#include <sstream>
// std::vector を使う
#include <vector>

namespace basecross
{
	using namespace SceneEnums;

	// 板の格子の分割数(縦も横も同じ。マス目の数)。
	// 波は板の幅に1.5個入るので、波1個あたり約21個の頂点が並び、なめらかな曲線になる。
	// 頂点は 33 x 33 = 1089 個、三角形は 2048 枚で、1枚の板としては十分に軽い
	constexpr uint32_t BoardGridDivisions = 32;
	// 1マス目に使うインデックスの数(三角形2枚 x 3頂点)
	constexpr uint32_t IndicesPerCell = 6;

	//--------------------------------------------------------------------------------------
	// シーン
	//--------------------------------------------------------------------------------------
	Scene::Scene(UINT frameCount, PrimDevice* pPrimDevice) :
		BaseScene(frameCount, pPrimDevice)
	{
	}

	Scene::~Scene()
	{
	}

	void Scene::CreateAssetResources(ID3D12Device* pDevice, ID3D12GraphicsCommandList* pCommandList)
	{
		// テクスチャを登録する。ステージが作られるときに使うので、ステージ作成より前に行う
		// 登録の手順は LoadTexture にまとめ、ここはキーとファイル名の対応だけを並べる
		LoadTexture(pCommandList, TextureKey::Wall, L"wall.jpg");
		LoadTexture(pCommandList, TextureKey::Floor, L"Floor.png");
		LoadTexture(pCommandList, TextureKey::Ball, L"trace3.png");
		// ノイズの画像。値の順位を均してある(0 から 255 まで、どの値も同じ数だけある)ので、しきい値がそのまま消える割合になる
		LoadTexture(pCommandList, TextureKey::Noise, L"Noise.png");
		// 粒に貼る画像(火花)
		LoadTexture(pCommandList, TextureKey::Spark, L"point.png");
		// 爆発のコマ送りの画像
		LoadTexture(pCommandList, TextureKey::Explosion, L"explosion.png");
		// 跡の画像
		LoadTexture(pCommandList, TextureKey::Decals, L"decals.png");
		// 詠唱の魔法陣の画像
		LoadTexture(pCommandList, TextureKey::CastCircle, L"cast_circle.png");

		// プレイヤーのモデルを登録する。ステージが作られるときに使うので、ステージ作成より前に行う。
		// モデルの作成にはコマンドリストが要り、これは CreateAssetResources が呼ばれている間しか有効でないため、
		// この関数の中でしか作れない
		LoadPlayerModel(pCommandList);

		// 剣のモデルと模様を登録する
		LoadSwordModel(pCommandList);

		// 樽のモデルと模様を登録する
		LoadBarrelModel(pCommandList);

		// 板のメッシュを登録する。ステージが作られるときに使うので、ステージ作成より前に行う。
		// メッシュの作成にもコマンドリストが要るので、この関数の中で作る
		LoadBoardMesh(pCommandList);

		// 粒の板のメッシュを登録する
		LoadParticleMesh(pCommandList);

		//ステージ作成
		ResetActiveStage<GameStage>(pDevice);
	}

	// 画像ファイルを読み込み、キーを付けてテクスチャとして登録する
	void Scene::LoadTexture(ID3D12GraphicsCommandList* pCommandList, const std::wstring& key, const std::wstring& fileName)
	{
		// このプロジェクトの media/Textures フォルダの中のファイルを指す
		const std::wstring filePath = App::GetMediaDir() + L"Textures\\" + fileName;
		const std::shared_ptr<BaseTexture> texture = BaseTexture::CreateTextureFromFile(pCommandList, filePath);
		RegisterTexture(key, texture);
	}

	// プレイヤーのモデル(騎士)とアニメーションを読み込み、キーを付けて登録する
	void Scene::LoadPlayerModel(ID3D12GraphicsCommandList* pCommandList)
	{
		// モデルの素材は、このサンプルの media/Models フォルダの中に置いてある
		const std::wstring modelDir = App::GetMediaDir() + L"Models\\";

		// Knight.fbx の中には、模様の画像の場所が作者のパソコンの絶対パスで書かれていて、この PC では見つからない。
		// そこで、モデルを読むときは模様を読まず(loadTextures = false)、模様はあとで別に読み込んで貼る
		ModelLoadOptions options;
		options.loadTextures = false;
		const std::shared_ptr<BaseModel> model = BaseModel::CreateFromFile(pCommandList, modelDir + L"Knight.fbx", options);

		// 動き(アニメーション)は別のファイルに入っている。同じボーン構成(Rig_Medium)のモデルなら、そのまま使える
		model->AddAnimationsFromFile(modelDir + L"Rig_Medium_General.fbx");
		model->AddAnimationsFromFile(modelDir + L"Rig_Medium_MovementBasic.fbx");
		// 武器で戦う動き(振り下ろしなど)
		model->AddAnimationsFromFile(modelDir + L"Rig_Medium_CombatMelee.fbx");

		// 同じモデルをもう一度作るとアニメーションの追加も必要になるので、1つだけ登録して使い回す
		RegisterModel(ModelKey::Player, model);

		// 騎士の模様を読み込んで登録する。モデルの画像はモデルと同じ media/Models にあるので、ここで直接読み込む
		const std::shared_ptr<BaseTexture> texture = BaseTexture::CreateTextureFromFile(pCommandList, modelDir + L"knight_texture.png");
		RegisterTexture(TextureKey::Player, texture);
	}

	// 剣のモデルと模様を読み込み、キーを付けて登録する
	void Scene::LoadSwordModel(ID3D12GraphicsCommandList* pCommandList)
	{
		const std::wstring modelDir = App::GetMediaDir() + L"Models\\";

		// 騎士と同じく、模様はモデルを読むときには読まず、別に読み込んで貼る
		ModelLoadOptions options;
		options.loadTextures = false;
		const std::shared_ptr<BaseModel> model = BaseModel::CreateFromFile(pCommandList, modelDir + L"sword_B.fbx", options);
		RegisterModel(ModelKey::Sword, model);

		// 剣の模様(KayKit の武器の素材は、どの武器も同じ1枚の画像を使う)
		const std::shared_ptr<BaseTexture> texture = BaseTexture::CreateTextureFromFile(pCommandList, modelDir + L"weapons_bits_texture.png");
		RegisterTexture(TextureKey::Weapons, texture);
	}

	// 樽のモデルと模様を読み込み、キーを付けて登録する
	void Scene::LoadBarrelModel(ID3D12GraphicsCommandList* pCommandList)
	{
		const std::wstring modelDir = App::GetMediaDir() + L"Models\\";

		// 騎士・剣と同じく、模様はモデルを読むときには読まず、別に読み込んで貼る
		ModelLoadOptions options;
		options.loadTextures = false;
		const std::shared_ptr<BaseModel> model = BaseModel::CreateFromFile(pCommandList, modelDir + L"barrel_small.fbx", options);
		RegisterModel(ModelKey::Barrel, model);

		// 樽の模様(KayKit のダンジョンの素材は、どの物も同じ1枚の画像を使う)
		const std::shared_ptr<BaseTexture> texture = BaseTexture::CreateTextureFromFile(pCommandList, modelDir + L"dungeon_texture.png");
		RegisterTexture(TextureKey::Dungeon, texture);
	}

	// 板のメッシュ(頂点とインデックス)を作り、キーを付けて登録する
	void Scene::LoadBoardMesh(ID3D12GraphicsCommandList* pCommandList)
	{
		// 正方形1枚(頂点4個)では、頂点シェーダーで動かせる点が四隅だけで、波にならない。
		// そこで、板を格子状に細かく分けたメッシュを、頂点とインデックスを自分で並べて作る。
		// 板は XY 平面に立っていて、中心が原点、一辺 1m。法線は -Z を向く。大きさは、Board が Transform の倍率で決める
		const std::vector<VertexPositionNormalTexture> vertices = CreateGridVertices(BoardGridDivisions);
		const std::vector<uint32_t> indices = CreateGridIndices(BoardGridDivisions);

		// 頂点とインデックスから、GPU に置くメッシュを作って登録する
		const std::shared_ptr<BaseMesh> mesh = BaseMesh::CreateBaseMesh<VertexPositionNormalTexture>(pCommandList, vertices, indices);
		RegisterMesh(MeshKey::Board, mesh);
	}

	// 粒の板のメッシュを作る。一辺 1m の正方形1枚(マス目が1つの格子)
	void Scene::LoadParticleMesh(ID3D12GraphicsCommandList* pCommandList)
	{
		const std::shared_ptr<BaseMesh> mesh = BaseMesh::CreateBaseMesh<VertexPositionNormalTexture>(pCommandList, CreateGridVertices(1), CreateGridIndices(1));
		RegisterMesh(MeshKey::Particle, mesh);
	}

	// 一辺 1m の板を、縦横 divisions 個ずつのマス目に分けたときの、頂点を並べて返す。
	// 頂点は、縦横とも divisions + 1 個ずつ並ぶ。並べる順は、左上から右へ、右端まで来たら1段下へ。
	// 引数で vector を受け取って中に足す形にしないのは、呼ぶ側が1行で済んで const にできること、
	// 中身の入った vector を渡して、古いデータに足してしまう誤りが起きないことの2つのため。
	// 返すときは、ムーブかコピーの省略になるので、中身のコピーは起きず重くない。
	// (ライブラリの MeshUtil::CreateSquare は参照で受け取る形のままだが、自分で作る関数は戻り値で返す形にした)
	std::vector<VertexPositionNormalTexture> Scene::CreateGridVertices(uint32_t divisions)
	{
		const uint32_t countPerSide = divisions + 1;
		std::vector<VertexPositionNormalTexture> vertices;
		vertices.reserve(static_cast<size_t>(countPerSide) * countPerSide);
		for (uint32_t row = 0; row < countPerSide; ++row)
		{
			for (uint32_t column = 0; column < countPerSide; ++column)
			{
				// UV は、左上が (0, 0)、右下が (1, 1)。uint32_t のままだと整数の割り算になるので、float に変換してから割る
				const float u = static_cast<float>(column) / static_cast<float>(divisions);
				const float v = static_cast<float>(row) / static_cast<float>(divisions);
				// 位置は、UV から 0.5 を引いて、中心を原点にする。上(v = 0)が +Y。法線は MeshUtil の正方形と同じ -Z
				vertices.push_back(VertexPositionNormalTexture(XMFLOAT3(u - 0.5f, 0.5f - v, 0.0f), XMFLOAT3(0.0f, 0.0f, -1.0f), XMFLOAT2(u, v)));
			}
		}
		return vertices;
	}

	// 格子のマス目ごとに、三角形2つぶんのインデックスを並べて返す。
	// 三角形の表裏は、MeshUtil の正方形と同じ向き(-Z 側から見て時計回りが表)にそろえる
	std::vector<uint32_t> Scene::CreateGridIndices(uint32_t divisions)
	{
		const uint32_t countPerSide = divisions + 1;
		std::vector<uint32_t> indices;
		indices.reserve(static_cast<size_t>(divisions) * divisions * IndicesPerCell);
		for (uint32_t row = 0; row < divisions; ++row)
		{
			for (uint32_t column = 0; column < divisions; ++column)
			{
				// マス目の四隅の頂点の番号
				const uint32_t topLeft = row * countPerSide + column;
				const uint32_t topRight = topLeft + 1;
				const uint32_t bottomLeft = topLeft + countPerSide;
				const uint32_t bottomRight = bottomLeft + 1;
				// 左上の三角形と、右下の三角形
				indices.push_back(topLeft);
				indices.push_back(topRight);
				indices.push_back(bottomLeft);
				indices.push_back(topRight);
				indices.push_back(bottomRight);
				indices.push_back(bottomLeft);
			}
		}
		return indices;
	}

	void Scene::UpdateConstantBuffers()
	{
		if (m_activeStage)
		{
			m_activeStage->OnUpdateConstantBuffers();
		}
	}

	void Scene::CommitConstantBuffers()
	{
		if (m_activeStage)
		{
			m_activeStage->OnCommitConstantBuffers();
		}
	}


	void Scene::UpdateUI(std::unique_ptr<UILayer>& uiLayer)
	{
		auto device = BaseDevice::GetBaseDevice();
		//1秒間に１回更新される安定したfpsを得る
		auto fps = device->GetStableFps();
		//1秒間に１回更新される安定したelapsedTimeを得る
		auto elapsedTime = device->GetStableElapsedTime();

		// 数値を混ぜた文字列は、wstringstream に << で流し込んで組み立てる
		std::wstringstream uiText;
		// 小数を、決まった桁数で表示する(fixed)
		uiText << std::fixed;
		uiText << L"FPS: " << std::setprecision(1) << fps << std::endl;
		uiText << L"ElapsedTime: " << std::setprecision(6) << elapsedTime << std::endl;
		// 迷路(箱ごとのデータで描く物)の、前のフレームの描き方・描く命令の回数・命令を積んだ時間(CPU)
		uiText << L"Maze draw: " << (PNTShaderDraw::IsLastDrawOneByOne() ? L"one by one" : L"batch") << L" (D-pad up)" << std::endl;
		uiText << L"Draw calls: " << PNTShaderDraw::GetDrawCallCount() << std::endl;
		uiText << L"Record CPU: " << std::setprecision(3) << PNTShaderDraw::GetRecordMilliseconds() << L" ms" << std::endl;
		// 生きている粒の数と、CPU が粒の更新にかけた時間
		const std::shared_ptr<GameStage> gameStage = std::dynamic_pointer_cast<GameStage>(m_activeStage);
		if (gameStage)
		{
			uiText << L"Particles: " << gameStage->CountAliveParticles() << L" (LB)" << std::endl;
			uiText << L"Particle CPU: " << std::setprecision(3) << gameStage->GetParticleUpdateMilliseconds() << L" ms" << std::endl;
			// 消えていない跡の数
			uiText << L"Decals: " << gameStage->CountAliveDecals() << std::endl;
			// 魔法の操作。形の切り替え
			uiText << L"Spell: LT (D-pad down: shape)" << std::endl;
			// 今の霧の種類
			uiText << L"Fog: " << gameStage->GetFog()->GetModeName() << L" (BACK)" << std::endl;
			// STEP8: 今の時刻
			uiText << L"Time: " << gameStage->GetSky()->GetTimeText() << L" (RT)" << std::endl;
		}
		uiLayer->UpdateLabels(uiText.str());
	}

	void Scene::Update(double elapsedTime)
	{
		//親クラスのstatic変数にelapsedTimeをコピー
		s_elapsedTime = elapsedTime;
		// 描く命令の統計を、次のフレームの数え直しへ進める
		PNTShaderDraw::BeginFrameStats();
		if (m_activeStage)
		{
			m_activeStage->UpdateStage(elapsedTime);
			UpdateConstantBuffers();
			CommitConstantBuffers();
		}
	}


	void Scene::ShadowPass(ID3D12GraphicsCommandList* pCommandList)
	{
		auto rootSignature = RootSignaturePool::GetRootSignature(L"BaseCrossDefault", true);
		pCommandList->SetGraphicsRootSignature(rootSignature.Get());

		auto shadowPipeline = PipelineStatePool::GetPipelineState(L"PNTShadowmap", false);
		if (shadowPipeline)
		{
			pCommandList->SetPipelineState(shadowPipeline.Get());
		}

		pCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		pCommandList->RSSetViewports(1, &m_viewport);
		pCommandList->RSSetScissorRects(1, &m_scissorRect);
		pCommandList->OMSetRenderTargets(0, nullptr, FALSE, &m_depthDsvs[DepthGenPass::Shadow]);

		if (m_activeStage)
		{
			m_pTgtCommandList = pCommandList;
			m_activeStage->OnShadowDraw(pCommandList);
		}
	}

	void Scene::ScenePass(ID3D12GraphicsCommandList* pCommandList)
	{
		auto& viewport = GetViewport();
		auto& scissorRect = GetScissorRect();
		auto depthDsvs = GetDepthDsvs();
		auto rootSignature = RootSignaturePool::GetRootSignature(L"BaseCrossDefault", true);

		pCommandList->SetGraphicsRootSignature(rootSignature.Get());
		pCommandList->RSSetViewports(1, &viewport);
		pCommandList->RSSetScissorRects(1, &scissorRect);
		pCommandList->OMSetRenderTargets(1, &GetCurrentBackBufferRtvCpuHandle(), FALSE, &depthDsvs[DepthGenPass::Scene]);
		if (m_activeStage)
		{
			m_pTgtCommandList = pCommandList;
			m_activeStage->OnSceneDraw(pCommandList);
		}
	}

	// 霧と半透明の物を描く。呼ばれた時点で、画面の深度は「画像として読める状態」になっている
	void Scene::PostprocessPass(ID3D12GraphicsCommandList* pCommandList)
	{
		const std::shared_ptr<GameStage> gameStage = std::dynamic_pointer_cast<GameStage>(m_activeStage);
		if (!gameStage)
		{
			return;
		}
		const D3D12_CPU_DESCRIPTOR_HANDLE renderTarget = GetCurrentBackBufferRtvCpuHandle();

		// 霧。深度は画像として読むので、描き先は色だけにする
		pCommandList->OMSetRenderTargets(1, &renderTarget, FALSE, nullptr);
		gameStage->DrawFog(pCommandList);

		// 半透明の物。深度を比べて描くので、深度を「書ける状態」に戻す
		ID3D12Resource* const depthTexture = m_depthTextures[DepthGenPass::Scene].Get();
		const CD3DX12_RESOURCE_BARRIER toWrite = CD3DX12_RESOURCE_BARRIER::Transition(depthTexture,
			D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE);
		pCommandList->ResourceBarrier(1, &toWrite);

		pCommandList->SetGraphicsRootSignature(RootSignaturePool::GetRootSignature(L"BaseCrossDefault", true).Get());
		pCommandList->RSSetViewports(1, &m_viewport);
		pCommandList->RSSetScissorRects(1, &m_scissorRect);
		pCommandList->OMSetRenderTargets(1, &renderTarget, FALSE, &m_depthDsvs[DepthGenPass::Scene]);
		// ライブラリの描画コンポーネントは、このコマンドリストに命令を積む
		m_pTgtCommandList = pCommandList;
		gameStage->DrawTransparent(pCommandList);

		// このあとの EndFrame は、深度が「画像として読める状態」であることを前提にしているので、戻しておく
		const CD3DX12_RESOURCE_BARRIER toRead = CD3DX12_RESOURCE_BARRIER::Transition(depthTexture,
			D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		pCommandList->ResourceBarrier(1, &toRead);
	}

}
// end namespace basecross




