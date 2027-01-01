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
		// STEP1: 不透明な物を描き終わったあとのパス。霧を重ねて、そのあと半透明の物を描く
		virtual void PostprocessPass(ID3D12GraphicsCommandList* pCommandList)override;

	private:
		// 画像ファイルを読み込み、キーを付けてテクスチャとして登録する(media/Textures フォルダの中のファイル名を渡す)
		void LoadTexture(ID3D12GraphicsCommandList* pCommandList, const std::wstring& key, const std::wstring& fileName);

		// プレイヤーのモデル(騎士)とアニメーションを読み込み、キーを付けて登録する
		void LoadPlayerModel(ID3D12GraphicsCommandList* pCommandList);

		// 剣のモデルと模様を読み込み、キーを付けて登録する
		void LoadSwordModel(ID3D12GraphicsCommandList* pCommandList);

		// 樽のモデルと模様を読み込み、キーを付けて登録する
		void LoadBarrelModel(ID3D12GraphicsCommandList* pCommandList);

		// 板のメッシュ(頂点とインデックス)を作り、キーを付けて登録する
		void LoadBoardMesh(ID3D12GraphicsCommandList* pCommandList);

		// 粒の板のメッシュを作り、キーを付けて登録する
		void LoadParticleMesh(ID3D12GraphicsCommandList* pCommandList);

		// 一辺 1m の板を、縦横 divisions 個ずつのマス目に分けたときの、頂点を並べて返す
		static std::vector<VertexPositionNormalTexture> CreateGridVertices(uint32_t divisions);

		// 格子のマス目ごとに、三角形2つぶんのインデックスを並べて返す
		static std::vector<uint32_t> CreateGridIndices(uint32_t divisions);
	};
}
//end namespace basecross

