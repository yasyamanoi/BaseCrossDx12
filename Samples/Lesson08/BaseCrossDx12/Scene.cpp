/*!
@file Scene.cpp
@brief シーンクラス　実体
*/
#include "stdafx.h"
#include "GameStage.h"
// テクスチャのキー
#include "ResourceKeys.h"
#include <iomanip>
#include <sstream>

namespace basecross
{
	using namespace SceneEnums;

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
		// プレイヤー用の模様(青い無地)
		LoadTexture(pCommandList, TextureKey::Player, L"Blue.png");
		// STEP3: Aボタンで切り替える、もう1つの模様(赤い無地)
		LoadTexture(pCommandList, TextureKey::PlayerAlternate, L"Red.png");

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




