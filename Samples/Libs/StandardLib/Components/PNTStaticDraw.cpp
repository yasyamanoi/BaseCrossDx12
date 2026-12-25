/*!
@file PNTStaticDraw.cpp
@brief 光・影・霧を計算するスタティック描画コンポーネント　実体
*/

#include "stdafx.h"

namespace basecross {

	//--------------------------------------------------------------------------------------
	///	PNTStatic描画コンポーネント
	//--------------------------------------------------------------------------------------
	IMPLEMENT_DX12SHADER(VSPNTStatic, App::GetShadersDir() + L"VSPNTStatic.cso")
	IMPLEMENT_DX12SHADER(PSPNTStatic, App::GetShadersDir() + L"PSPNTStatic.cso")

	PNTStaticDraw::PNTStaticDraw(const std::shared_ptr<GameObject>& gameObjectPtr) :
		Component(gameObjectPtr),
		m_constantIndex(0)
	{
	}

	PNTStaticDraw::PNTStaticDraw(const std::shared_ptr<GameObject>& gameObjectPtr,
		const std::vector<VertexPositionNormalTexture>& vertices, const std::vector<uint32_t>& indices) :
		Component(gameObjectPtr),
		m_constantIndex(0)
	{
		ID3D12GraphicsCommandList* pCommandList = BaseScene::Get()->m_pTgtCommandList;
		//自分用のメッシュを作って持ち続ける。描くときもこれを使う(SetBaseMesh でほかのメッシュを指定すればそちらが優先)
		m_ownMesh = BaseMesh::CreateBaseMesh<VertexPositionNormalTexture>(pCommandList, vertices, indices);
		SetBaseMesh(m_ownMesh);
	}

	void PNTStaticDraw::OnCreate() {
		auto pBaseScene = BaseScene::Get();
		auto& frameResources = pBaseScene->GetFrameResources();
		auto pBaseDevice = BaseDevice::GetBaseDevice();
		//コンスタントバッファ(フレームごと)
		for (size_t i = 0; i < BaseDevice::FrameCount; i++) {
			m_constantIndex =
				frameResources[i]->AddBaseConstantBufferSet<StaticLitConstant>(pBaseDevice->GetD3D12Device());
		}
	}

	ComPtr<ID3D12PipelineState> PNTStaticDraw::GetCurrentPipelineState() {
		const StaticBlendKind kind = m_state.GetBlendKind(GetGameObject()->IsAlphaActive());
		D3D12_INPUT_LAYOUT_DESC layout = { VertexPositionNormalTexture::GetVertexElement(), VertexPositionNormalTexture::GetNumElements() };
		D3D12_SHADER_BYTECODE vs = {
			reinterpret_cast<UINT8*>(VSPNTStatic::GetPtr()->GetShaderComPtr()->GetBufferPointer()),
			VSPNTStatic::GetPtr()->GetShaderComPtr()->GetBufferSize()
		};
		D3D12_SHADER_BYTECODE ps = {
			reinterpret_cast<UINT8*>(PSPNTStatic::GetPtr()->GetShaderComPtr()->GetBufferPointer()),
			PSPNTStatic::GetPtr()->GetShaderComPtr()->GetBufferSize()
		};
		//影の有無は定数で切り替えるので、パイプラインステートは同じ
		return StaticDrawUtil::GetPipelineState(L"PNTStatic", layout, vs, ps, kind, true, m_state.m_drawFace);
	}

	void PNTStaticDraw::OnUpdateConstantBuffers() {
		auto gameObject = m_gameObject.lock();
		if (!gameObject) {
			return;
		}
		//光・影・霧・材質・行列は共通の道具で作る
		if (!StaticLitUtil::FillConstant(m_constant, m_state, m_lit, gameObject, GetBaseTexture() != nullptr)) {
			return;
		}
		//使う描き方のパイプラインステートは、描く前(定数の更新)に用意しておく
		GetCurrentPipelineState();
	}

	void PNTStaticDraw::OnCommitConstantBuffers() {
		auto pCurrentFrameResource = BaseScene::Get()->GetCurrentFrameResource();
		memcpy(pCurrentFrameResource->m_baseConstantBufferSetVec[m_constantIndex].m_pBaseConstantBufferWO,
			&m_constant, sizeof(m_constant));
	}

	void PNTStaticDraw::OnSceneDraw(ID3D12GraphicsCommandList* pCommandList) {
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
		const UINT numIndices = mesh->GetNumIndices();
		if (numIndices == 0) {
			return;
		}
		auto pipelineState = GetCurrentPipelineState();
		pCommandList->SetPipelineState(pipelineState.Get());
		StaticDrawUtil::SetDrawResources(pCommandList,
			pCurrentFrameResource->m_baseConstantBufferSetVec[m_constantIndex].m_baseConstantBuffer->GetGPUVirtualAddress(),
			GetBaseTexture(), m_state.m_textureWrapEnabled, m_lit.m_ownShadowActive);
		//Draw
		pCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		pCommandList->IASetVertexBuffers(0, 1, &mesh->GetVertexBufferView());
		pCommandList->IASetIndexBuffer(&mesh->GetIndexBufferView());
		pCommandList->DrawIndexedInstanced(numIndices, 1, 0, 0, 0);
	}

}
// end namespace basecross
