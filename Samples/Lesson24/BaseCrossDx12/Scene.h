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
		// 画像ファイルを読み込み、キーを付けてテクスチャとして登録する(media/Textures フォルダの中のファイル名を渡す)
		void LoadTexture(ID3D12GraphicsCommandList* pCommandList, const std::wstring& key, const std::wstring& fileName);

		// プレイヤーのモデル(騎士)とアニメーションを読み込み、キーを付けて登録する
		void LoadPlayerModel(ID3D12GraphicsCommandList* pCommandList);

		// STEP1: 敵のモデル(スケルトン)とアニメーションを読み込み、キーを付けて登録する
		void LoadEnemyModel(ID3D12GraphicsCommandList* pCommandList);

		// コインと樽が共通で使う模様(dungeon_texture.png)を読み込み、キーを付けて登録する
		void LoadDungeonTexture(ID3D12GraphicsCommandList* pCommandList);

		// 頂点の色を持つ正方形の板のメッシュを作り、キーを付けて登録する
		void LoadColorSquareMesh(ID3D12GraphicsCommandList* pCommandList);

		// コインのモデルを読み込み、キーを付けて登録する
		void LoadCoinModel(ID3D12GraphicsCommandList* pCommandList);

		// 樽のモデルを読み込み、キーを付けて登録する
		void LoadBarrelModel(ID3D12GraphicsCommandList* pCommandList);

		// 音(wav)を読み込み、キーを付けて登録する(media/Sounds フォルダの中のファイル名を渡す)
		void LoadSound(const std::wstring& key, const std::wstring& fileName);
	};
}
//end namespace basecross

