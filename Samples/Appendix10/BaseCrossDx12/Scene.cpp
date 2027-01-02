/*!
@file Scene.cpp
@brief シーンクラス　実体
*/
#include "stdafx.h"
#include "GameStage.h"
// ステージの作り直しの入力を答えるクラス
#include "PlayerInput.h"
// テクスチャとモデルのキー
#include "ResourceKeys.h"
// 形を作る関数
#include "MeshShapes.h"
// 武器のファイルを読む関数
#include "WeaponLoader.h"
// 同じモデルのファイルを2回読まないために覚える(std::set)
#include <set>
#include <iomanip>
#include <sstream>

namespace basecross
{
	using namespace SceneEnums;

	// 看板の大きさ(横と縦。m)
	constexpr float ArrowBoardSize = 1.2f;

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
		// 矢印の模様
		LoadTexture(pCommandList, TextureKey::Arrow, L"arrow.png");
		// 剣閃の模様
		LoadTexture(pCommandList, TextureKey::Trail, L"trail.png");
		// エフェクトの模様
		LoadTexture(pCommandList, TextureKey::Energy, L"energy.png");
		// 横線1本の模様と、魔法陣の模様
		LoadTexture(pCommandList, TextureKey::Line, L"line.png");
		LoadTexture(pCommandList, TextureKey::LinePattern, L"line_pattern.png");
		// オーラの模様
		LoadTexture(pCommandList, TextureKey::Aura, L"aura.png");
		// STEP3: 空の6面の画像を登録する。
		// STEP7: ファイル名の並び(SkyboxFile::FaceNames)を順に使う。キーは、ファイル名と同じ
		for (const std::wstring& name : SkyboxFile::FaceNames)
		{
			LoadTexture(pCommandList, name, SkyboxFile::Folder + name + L".bmp");
		}

		// プレイヤーのモデルを登録する。ステージが作られるときに使うので、ステージ作成より前に行う。
		// モデルの作成にはコマンドリストが要り、これは CreateAssetResources が呼ばれている間しか有効でないため、
		// この関数の中でしか作れない
		LoadPlayerModel(pCommandList);

		// 武器のモデルと模様を登録する
		LoadWeaponModels(pCommandList);

		// 樽のモデルと模様を登録する
		LoadBarrelModel(pCommandList);

		// 看板のメッシュを作る。動かない形のメッシュを作るにはコマンドリストが要るので、この関数の中で作る
		CreateArrowBoardMesh(pCommandList);

		// STEP2: 空の面のメッシュを作る
		CreateSkyboxFaceMesh(pCommandList);

		//ステージ作成
		ResetActiveStage<GameStage>(pDevice);
	}

	// ステージを作り直す。
	// ステージの置き換え(ResetActiveStage)ができるのはシーンなので、作り直しはシーンの仕事にした。
	// GameStage が自分を作り直すと、動いている最中の自分(と、その中のプレイヤー)を消すことになる。
	// 作り直した GameStage は、OnCreate でステージのファイルを読み直すので、ファイルを書き換えてあれば、置かれ方が変わる。
	// 画像やモデルは、シーンが持っていて、作り直しても残るので、読み直さなくてよい
	void Scene::ReloadStage()
	{
		ResetActiveStage<GameStage>(BaseDevice::GetBaseDevice()->GetD3D12Device());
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

	// 武器の一覧にあるモデルを全部登録する。武器ごとの読み込みのコードは書かないので、武器が増えても、この関数は変わらない
	void Scene::LoadWeaponModels(ID3D12GraphicsCommandList* pCommandList)
	{
		const std::wstring modelDir = App::GetMediaDir() + L"Models\\";

		// 騎士と同じく、模様はモデルを読むときには読まず、別に読み込んで貼る
		ModelLoadOptions options;
		options.loadTextures = false;
		// 武器の一覧は、ファイルから読む。書き足した武器のモデルも、コードを直さずに登録される
		const WeaponCatalog catalog = LoadWeaponsFromJson(App::GetMediaDir() + WeaponsFileName);
		std::set<std::wstring> loadedFiles;
		for (const WeaponData& data : catalog.weapons)
		{
			// 2本の武器が同じモデルを使っていれば、読むのは1回だけでよい
			if (!loadedFiles.insert(data.modelFile).second)
			{
				continue;
			}
			// モデルのキーは、ファイル名にする
			RegisterModel(data.modelFile, BaseModel::CreateFromFile(pCommandList, modelDir + data.modelFile, options));
		}

		// 武器の模様(KayKit の武器の素材は、どの武器も同じ1枚の画像を使う)
		const std::shared_ptr<BaseTexture> texture = BaseTexture::CreateTextureFromFile(pCommandList, modelDir + L"weapons_bits_texture.png");
		RegisterTexture(TextureKey::Weapons, texture);
	}

	// 樽のモデルと模様を読み込み、キーを付けて登録する
	void Scene::LoadBarrelModel(ID3D12GraphicsCommandList* pCommandList)
	{
		const std::wstring modelDir = App::GetMediaDir() + L"Models\\";

		// 騎士・武器と同じく、模様はモデルを読むときには読まず、別に読み込んで貼る
		ModelLoadOptions options;
		options.loadTextures = false;
		const std::shared_ptr<BaseModel> model = BaseModel::CreateFromFile(pCommandList, modelDir + L"barrel_small.fbx", options);
		RegisterModel(ModelKey::Barrel, model);

		// 樽の模様(KayKit のダンジョンの素材は、どの物も同じ1枚の画像を使う)
		const std::shared_ptr<BaseTexture> texture = BaseTexture::CreateTextureFromFile(pCommandList, modelDir + L"dungeon_texture.png");
		RegisterTexture(TextureKey::Dungeon, texture);
	}

	// 看板の四角形を作る。頂点の並べ方は MeshShapes が知っていて、ここは大きさを渡して登録するだけ
	void Scene::CreateArrowBoardMesh(ID3D12GraphicsCommandList* pCommandList)
	{
		const NormalMeshData quad = MeshShapes::CreateQuad(ArrowBoardSize, ArrowBoardSize);
		RegisterMesh(MeshKey::ArrowBoard, BaseMesh::CreateBaseMesh(pCommandList, quad.vertices, quad.indices));
	}

	// STEP2: 空の面の四角形を作る。一辺 1m で作り、大きさは SkyboxFace が Transform の倍率で決める。
	// 頂点の色は白。PCTStaticDraw は、頂点の色を画像の色に掛けるので、白なら画像のままの色になる
	void Scene::CreateSkyboxFaceMesh(ID3D12GraphicsCommandList* pCommandList)
	{
		const ColorMeshData quad = MeshShapes::CreateColorQuad(1.0f, 1.0f, Col4(1.0f, 1.0f, 1.0f, 1.0f));
		RegisterMesh(MeshKey::SkyboxFace, BaseMesh::CreateBaseMesh(pCommandList, quad.vertices, quad.indices));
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
		uiLayer->UpdateLabels(uiText.str());
	}

	void Scene::Update(double elapsedTime)
	{
		//親クラスのstatic変数にelapsedTimeをコピー
		s_elapsedTime = elapsedTime;
		// Back ボタンを押した瞬間に、ステージを作り直す。
		// ステージの更新より前に行う。更新の最中に作り直すと、更新の途中の物を、更新の途中で消すことになる
		const PlayerInput input{};
		if (input.IsReloadStageTriggered())
		{
			ReloadStage();
		}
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

}
// end namespace basecross




