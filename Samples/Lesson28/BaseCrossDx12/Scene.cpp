/*!
@file Scene.cpp
@brief シーンクラス　実体
*/
#include "stdafx.h"
#include "GameStage.h"
// 最初のステージ(タイトル)を作るので読み込む
#include "TitleStage.h"
// テクスチャとモデルのキー
#include "ResourceKeys.h"
#include <iomanip>
// 鳴っている音を数える std::count_if を使う
#include <algorithm>
#include <sstream>

namespace basecross
{
	using namespace SceneEnums;

	// 正方形の板の一辺(m)。実際の大きさは Transform の拡大で決めるので、掛けても変わらない 1m にしておく
	constexpr float SquareSize = 1.0f;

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
		// 画面に出す数字の画像
		LoadTexture(pCommandList, TextureKey::Number, L"number.png");
		// 弾の光の画像
		// 256 x 256 ピクセルの画像で、中心が白く、外へ向かって黒くなる。アルファ(透明度)は付いていない
		LoadTexture(pCommandList, TextureKey::Point, L"point.png");
		// STEP4: 敵の頭上の「!」の画像。media/Textures に置いてある(背景が透明の画像)
		LoadTexture(pCommandList, TextureKey::Alert, L"alert.png");
		// UI の画像をまとめたアトラス。media/Textures に置いてある(文字のまわりが透明な画像を、1 枚に並べてある)
		LoadTexture(pCommandList, TextureKey::UiAtlas, L"ui_atlas.png");
		// 弾の光・火花・体力ゲージ・「!」の板に使う、正方形の板のメッシュ
		LoadColorSquareMesh(pCommandList);

		// プレイヤーのモデルを登録する。ステージが作られるときに使うので、ステージ作成より前に行う。
		// モデルの作成にはコマンドリストが要り、これは CreateAssetResources が呼ばれている間しか有効でないため、
		// この関数の中でしか作れない
		LoadPlayerModel(pCommandList);
		// 敵のモデルも同じように登録する
		LoadEnemyModel(pCommandList);
		// コインと樽が使う模様を先に登録してから、それぞれのモデルを登録する
		LoadDungeonTexture(pCommandList);
		// コインのモデルも同じように登録する
		LoadCoinModel(pCommandList);
		// 樽のモデルも登録する
		LoadBarrelModel(pCommandList);

		// 音を登録する。ステージの中の物から鳴らすので、ステージ作成より前に行う。
		// 画像やモデルと違って、コマンドリスト(GPU への命令を入れる箱)は要らない。ここはキーとファイル名の対応だけを並べる
		LoadSound(SoundKey::Shot, L"shot.wav");
		LoadSound(SoundKey::Jump, L"jump.wav");
		LoadSound(SoundKey::Hit, L"hit.wav");
		LoadSound(SoundKey::Break, L"break.wav");
		LoadSound(SoundKey::Coin, L"coin.wav");
		LoadSound(SoundKey::Door, L"open.wav");
		LoadSound(SoundKey::Bgm, L"bgm1.wav");
		// タイトルと結果の BGM
		LoadSound(SoundKey::MenuBgm, L"bgm2.wav");

		// ステージ作成。最初はタイトル。ゲームのステージは、タイトルで A ボタンが押されたときに作る
		ResetActiveStage<TitleStage>(pDevice);
	}

	// 画像ファイルを読み込み、キーを付けてテクスチャとして登録する
	void Scene::LoadTexture(ID3D12GraphicsCommandList* pCommandList, const std::wstring& key, const std::wstring& fileName)
	{
		// このプロジェクトの media/Textures フォルダの中のファイルを指す
		const std::wstring filePath = App::GetMediaDir() + L"Textures\\" + fileName;
		const std::shared_ptr<BaseTexture> texture = BaseTexture::CreateTextureFromFile(pCommandList, filePath);
		RegisterTexture(key, texture);
	}

	// 頂点の色を持つ正方形の板のメッシュを作り、キーを付けて登録する
	void Scene::LoadColorSquareMesh(ID3D12GraphicsCommandList* pCommandList)
	{
		// 一辺 SquareSize の板。XY 平面(Z = 0)に広がり、表は -Z 側を向く(裏からも見える)。
		// 位置と UV は、ライブラリの正方形の板(法線つき)と同じ。頂点の色は白にする(色は描画コンポーネントの SetDiffuse で付ける)。
		// メッシュの作成にはコマンドリストが要り、これは CreateAssetResources が呼ばれている間しか有効でないため、この関数の中でしか作れない
		std::vector<VertexPositionNormalTexture> sourceVertices;
		std::vector<uint32_t> indices;
		MeshUtil::CreateSquare(SquareSize, sourceVertices, indices);
		std::vector<VertexPositionColorTexture> vertices;
		for (const VertexPositionNormalTexture& source : sourceVertices)
		{
			vertices.push_back(VertexPositionColorTexture(source.position, Col4(1.0f, 1.0f, 1.0f, 1.0f), source.textureCoordinate));
		}
		const std::shared_ptr<BaseMesh> mesh = BaseMesh::CreateBaseMesh<VertexPositionColorTexture>(pCommandList, vertices, indices);
		RegisterMesh(MeshKey::ColorSquare, mesh);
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

		// 同じモデルをもう一度作るとアニメーションの追加も必要になるので、1つだけ登録して使い回す
		RegisterModel(ModelKey::Player, model);

		// 騎士の模様を読み込んで登録する。モデルの画像はモデルと同じ media/Models にあるので、ここで直接読み込む
		const std::shared_ptr<BaseTexture> texture = BaseTexture::CreateTextureFromFile(pCommandList, modelDir + L"knight_texture.png");
		RegisterTexture(TextureKey::Player, texture);
	}

	// 敵のモデル(スケルトン)とアニメーションを読み込み、キーを付けて登録する
	void Scene::LoadEnemyModel(ID3D12GraphicsCommandList* pCommandList)
	{
		const std::wstring modelDir = App::GetMediaDir() + L"Models\\";

		// Skeleton_Minion.fbx も、Knight.fbx と同じく、模様の画像の場所が作者のパソコンの絶対パスなので、模様は読まない(loadTextures = false)
		ModelLoadOptions options;
		options.loadTextures = false;
		const std::shared_ptr<BaseModel> model = BaseModel::CreateFromFile(pCommandList, modelDir + L"Skeleton_Minion.fbx", options);

		// 動きは、騎士と同じファイルを使う。スケルトンも同じボーン構成(Rig_Medium)で、ボーンの名前が同じなので、そのまま使える
		model->AddAnimationsFromFile(modelDir + L"Rig_Medium_General.fbx");
		model->AddAnimationsFromFile(modelDir + L"Rig_Medium_MovementBasic.fbx");

		RegisterModel(ModelKey::Enemy, model);

		// スケルトンの模様を読み込んで登録する。騎士の模様と同じく、media/Models の中にある
		const std::shared_ptr<BaseTexture> texture = BaseTexture::CreateTextureFromFile(pCommandList, modelDir + L"skeleton_texture.png");
		RegisterTexture(TextureKey::Skeleton, texture);
	}

	// コインと樽が共通で使う模様(dungeon_texture.png)を読み込み、キーを付けて登録する
	void Scene::LoadDungeonTexture(ID3D12GraphicsCommandList* pCommandList)
	{
		const std::wstring modelDir = App::GetMediaDir() + L"Models\\";

		// モデルの画像はモデルと同じ media/Models にあるので、ここで直接読み込む。
		// 模様はコインと樽の両方が使うので、どちらのモデルを読む関数にも入れず、ここに独立させた
		// (入れてしまうと、樽を出すためにコインの読み込みが要る、という見えにくい決まりができる)
		const std::shared_ptr<BaseTexture> texture = BaseTexture::CreateTextureFromFile(pCommandList, modelDir + L"dungeon_texture.png");
		RegisterTexture(TextureKey::Dungeon, texture);
	}

	// コインのモデルを読み込み、キーを付けて登録する
	void Scene::LoadCoinModel(ID3D12GraphicsCommandList* pCommandList)
	{
		const std::wstring modelDir = App::GetMediaDir() + L"Models\\";

		// coin.fbx も、模様の画像の場所が作者のパソコンの絶対パスで書かれているので、Knight.fbx と同じく模様は読まない。
		// アニメーションの無いモデルだが、読み込みの手順は同じでよい
		ModelLoadOptions options;
		options.loadTextures = false;
		const std::shared_ptr<BaseModel> model = BaseModel::CreateFromFile(pCommandList, modelDir + L"coin.fbx", options);
		RegisterModel(ModelKey::Coin, model);
	}

	// 樽のモデルを読み込み、キーを付けて登録する
	void Scene::LoadBarrelModel(ID3D12GraphicsCommandList* pCommandList)
	{
		const std::wstring modelDir = App::GetMediaDir() + L"Models\\";

		// barrel_small.fbx も、Knight.fbx と同じく模様は読まない(模様は LoadDungeonTexture で登録した画像を貼る)。
		// アニメーションの無いモデルなので、読み込みの手順はコインと同じでよい
		ModelLoadOptions options;
		options.loadTextures = false;
		const std::shared_ptr<BaseModel> model = BaseModel::CreateFromFile(pCommandList, modelDir + L"barrel_small.fbx", options);
		RegisterModel(ModelKey::Barrel, model);
	}

	// 音のファイルを読み込み、キーを付けて登録する
	void Scene::LoadSound(const std::wstring& key, const std::wstring& fileName)
	{
		// 音の素材は、このサンプルの media/Sounds フォルダの中に置いてある(弾の光の point.png と同じ)。
		// RegisterWav は、登録と同時に読み込みもする。ファイルが見つからないと、ここで例外になる
		const std::wstring soundDir = App::GetMediaDir() + L"Sounds\\";
		RegisterWav(key, soundDir + fileName);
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

		// ステージにいるオブジェクトの数(個)は、どのステージでも出す。
		// ステージを何度切り替えても、この数がステージごとの決まった数に戻る(増え続けない)ことを確かめるための表示。
		// 弾を毎回作る形では撃つたびに増えたり減ったりし、プールでは変わらないことを確かめるための表示でもある
		if (m_activeStage)
		{
			uiText << L"Objects: " << m_activeStage->GetGameObjectVec().size() << std::endl;
		}

		// ゲームステージのときだけ、集めたコインの数を出す。
		// m_activeStage は Stage 型なので、GameStage だけが持つ関数を呼ぶには、dynamic_pointer_cast で GameStage 型に直す。
		// 別のステージのときは nullptr になる
		const std::shared_ptr<GameStage> gameStage = std::dynamic_pointer_cast<GameStage>(m_activeStage);
		if (gameStage)
		{
			uiText << gameStage->GetCoinText() << std::endl;
			// 使用中の弾の数 / 用意してある弾の数。プールでは、Objects の数は変わらず、こちらが増えたり減ったりする
			uiText << gameStage->GetBulletText() << std::endl;
			// 敵6体の今の状態。状態が切り替わるのを、文字で確かめられる
			uiText << gameStage->GetEnemyStateText() << std::endl;
			// 使用中の火花の粒の数 / 用意してある粒の数。弾が何かに当たると増え、寿命で減る
			uiText << gameStage->GetSparkText() << std::endl;
		}
		// 鳴っている音の数 / 用意されている音の入れ物の数。
		// SoundItem は、鳴らすたびに 1 つ使われる。鳴り終わった音は、ライブラリが毎フレーム片付けて(m_SourceVoice を nullptr にして)再利用するので、
		// 左の数は、鳴り終わると減る。右の数は、同時に鳴った最大の数までしか増えない
		const std::vector<std::shared_ptr<SoundItem>>& soundItems = GetXAudio2Manager()->GetSoundItemVec();
		const auto playingCount = std::count_if(soundItems.begin(), soundItems.end(), [](const std::shared_ptr<SoundItem>& item)
		{
			return item->m_SourceVoice != nullptr;
		});
		uiText << L"Sounds: " << playingCount << L" / " << soundItems.size() << std::endl;
		uiLayer->UpdateLabels(uiText.str());
	}

	void Scene::Update(double elapsedTime)
	{
		//親クラスのstatic変数にelapsedTimeをコピー
		s_elapsedTime = elapsedTime;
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




