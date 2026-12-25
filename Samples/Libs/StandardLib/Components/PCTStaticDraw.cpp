/*!
@file PCTStaticDraw.cpp
@brief 頂点の色を持つスタティック描画コンポーネント　実体
*/

#include "stdafx.h"

namespace basecross {

	//--------------------------------------------------------------------------------------
	///	PCTStatic描画コンポーネント
	//--------------------------------------------------------------------------------------
	IMPLEMENT_DX12SHADER(VSPCTStatic, App::GetShadersDir() + L"VSPCTStatic.cso")
	IMPLEMENT_DX12SHADER(PSPCTStatic, App::GetShadersDir() + L"PSPCTStatic.cso")

	PCTStaticDraw::PCTStaticDraw(const std::shared_ptr<GameObject>& gameObjectPtr) :
		Component(gameObjectPtr),
		m_constantIndex(0)
	{
	}

	PCTStaticDraw::PCTStaticDraw(const std::shared_ptr<GameObject>& gameObjectPtr,
		const std::vector<VertexPositionColorTexture>& vertices, const std::vector<uint32_t>& indices) :
		Component(gameObjectPtr),
		m_constantIndex(0)
	{
		ID3D12GraphicsCommandList* pCommandList = BaseScene::Get()->m_pTgtCommandList;
		//自分用のメッシュを作って持ち続ける。描くときもこれを使う(SetBaseMesh でほかのメッシュを指定すればそちらが優先)
		m_ownMesh = BaseMesh::CreateBaseMesh<VertexPositionColorTexture>(pCommandList, vertices, indices);
		SetBaseMesh(m_ownMesh);
	}

	void PCTStaticDraw::OnCreate() {
		auto pBaseScene = BaseScene::Get();
		auto& frameResources = pBaseScene->GetFrameResources();
		auto pBaseDevice = BaseDevice::GetBaseDevice();
		//コンスタントバッファ(フレームごと)
		for (size_t i = 0; i < BaseDevice::FrameCount; i++) {
			m_constantIndex =
				frameResources[i]->AddBaseConstantBufferSet<UnlitConstant>(pBaseDevice->GetD3D12Device());
		}
	}

	ComPtr<ID3D12PipelineState> PCTStaticDraw::GetCurrentPipelineState() {
		const StaticBlendKind kind = m_state.GetBlendKind(GetGameObject()->IsAlphaActive());
		D3D12_INPUT_LAYOUT_DESC layout = { VertexPositionColorTexture::GetVertexElement(), VertexPositionColorTexture::GetNumElements() };
		D3D12_SHADER_BYTECODE vs = {
			reinterpret_cast<UINT8*>(VSPCTStatic::GetPtr()->GetShaderComPtr()->GetBufferPointer()),
			VSPCTStatic::GetPtr()->GetShaderComPtr()->GetBufferSize()
		};
		D3D12_SHADER_BYTECODE ps = {
			reinterpret_cast<UINT8*>(PSPCTStatic::GetPtr()->GetShaderComPtr()->GetBufferPointer()),
			PSPCTStatic::GetPtr()->GetShaderComPtr()->GetBufferSize()
		};
		return StaticDrawUtil::GetPipelineState(L"PCTStatic", layout, vs, ps, kind, m_state.m_depthTestEnabled, m_state.m_drawFace);
	}

	void PCTStaticDraw::OnUpdateConstantBuffers() {
		auto gameObject = m_gameObject.lock();
		if (!gameObject) {
			return;
		}
		//初期化
		m_constant = {};
		if (!StaticDrawUtil::FillMatrices(m_constant.world, m_constant.view, m_constant.projection, gameObject)) {
			return;
		}
		m_constant.diffuse = m_state.m_diffuse;
		m_constant.uvTransform = m_state.GetUVTransform();
		m_constant.activeFlg.x = GetBaseTexture() ? 1 : 0;
		m_constant.activeFlg.y = m_state.m_blendMultiply ? 1 : 0;
		//使う描き方のパイプラインステートは、ここ(描く前)で用意しておく
		GetCurrentPipelineState();
	}

	void PCTStaticDraw::OnCommitConstantBuffers() {
		auto pCurrentFrameResource = BaseScene::Get()->GetCurrentFrameResource();
		memcpy(pCurrentFrameResource->m_baseConstantBufferSetVec[m_constantIndex].m_pBaseConstantBufferWO,
			&m_constant, sizeof(m_constant));
	}

	void PCTStaticDraw::OnSceneDraw(ID3D12GraphicsCommandList* pCommandList) {
		auto pBaseScene = BaseScene::Get();
		auto pCurrentFrameResource = pBaseScene->GetCurrentFrameResource();
		//Component::m_mesh は weak_ptr。外れていたら、コンストラクタで作ったメッシュを使う
		auto mesh = GetBaseMesh();
		if (!mesh) {
			mesh = m_ownMesh;
		}
		if (!mesh) {
			return;
		}
		auto texture = GetBaseTexture();
		auto pipelineState = GetCurrentPipelineState();
		pCommandList->SetPipelineState(pipelineState.Get());
		StaticDrawUtil::SetDrawResources(pCommandList,
			pCurrentFrameResource->m_baseConstantBufferSetVec[m_constantIndex].m_baseConstantBuffer->GetGPUVirtualAddress(),
			texture, m_state.m_textureWrapEnabled);
		//Draw
		const UINT numIndices = mesh->GetNumIndices();
		if (numIndices == 0) {
			return;
		}
		pCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		pCommandList->IASetVertexBuffers(0, 1, &mesh->GetVertexBufferView());
		pCommandList->IASetIndexBuffer(&mesh->GetIndexBufferView());
		pCommandList->DrawIndexedInstanced(numIndices, 1, 0, 0, 0);
	}

}
// end namespace basecross
