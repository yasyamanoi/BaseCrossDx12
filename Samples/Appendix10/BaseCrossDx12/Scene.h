/*!
@file Scene.h
@brief シーンクラス
*/
#pragma once
#include "stdafx.h"

namespace basecross {


	//--------------------------------------------------------------------------------------
	// シーン
	//--------------------------------------------------------------------------------------
	class Scene : public BaseScene
	{
	public:
		Scene(UINT frameCount, PrimDevice* pPrimDevice);
		virtual ~Scene();
	protected:
		virtual void CreateAssetResources(ID3D12Device* pDevice, ID3D12GraphicsCommandList* pCommandList)override;
		virtual void Update(double elapsedTime)override;
		virtual void UpdateConstantBuffers()override;
		virtual void CommitConstantBuffers()override;
		virtual void UpdateUI(std::unique_ptr<UILayer>& uiLayer)override;
		virtual void ShadowPass(ID3D12GraphicsCommandList* pCommandList)override;
		virtual void ScenePass(ID3D12GraphicsCommandList* pCommandList)override;

	private:
		// ステージを作り直す。作り直した GameStage は、ステージのファイルを読み直す
		void ReloadStage();

		// 画像ファイルを読み込み、キーを付けてテクスチャとして登録する(media/Textures フォルダの中のファイル名を渡す)
		void LoadTexture(ID3D12GraphicsCommandList* pCommandList, const std::wstring& key, const std::wstring& fileName);

		// プレイヤーのモデル(騎士)とアニメーションを読み込み、キーを付けて登録する
		void LoadPlayerModel(ID3D12GraphicsCommandList* pCommandList);

		// 武器の一覧にあるモデルと、武器の模様を読み込み、登録する
		void LoadWeaponModels(ID3D12GraphicsCommandList* pCommandList);

		// 樽のモデルと模様を読み込み、キーを付けて登録する
		void LoadBarrelModel(ID3D12GraphicsCommandList* pCommandList);

		// 看板のメッシュを作り、登録する
		void CreateArrowBoardMesh(ID3D12GraphicsCommandList* pCommandList);
		// STEP2: 空の面に使う四角形のメッシュを作って登録する
		void CreateSkyboxFaceMesh(ID3D12GraphicsCommandList* pCommandList);
	};
}
//end namespace basecross

