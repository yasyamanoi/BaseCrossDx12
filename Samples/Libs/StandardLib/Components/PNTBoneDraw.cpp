/*!
@file PNTBoneDraw.cpp
@brief 光・影・霧を計算する骨で動く物の描画コンポーネント　実体
*/

#include "stdafx.h"

namespace basecross {

	//--------------------------------------------------------------------------------------
	///	PNTBone描画コンポーネント
	//--------------------------------------------------------------------------------------
	//ピクセルシェーダーは PNTStaticDraw と共通の PSPNTStatic
	IMPLEMENT_DX12SHADER(VSPNTBone, App::GetShadersDir() + L"VSPNTBone.cso")

	PNTBoneDraw::PNTBoneDraw(const std::shared_ptr<GameObject>& gameObjectPtr) :
		Component(gameObjectPtr),
		m_constantIndex(0)
	{
	}

	void PNTBoneDraw::OnCreate() {
		auto pBaseScene = BaseScene::Get();
		auto& frameResources = pBaseScene->GetFrameResources();
		auto pBaseDevice = BaseDevice::GetBaseDevice();
		//コンスタントバッファ(フレーム分)
		for (size_t i = 0; i < BaseDevice::FrameCount; i++) {
			m_constantIndex =
				frameResources[i]->AddBaseConstantBufferSet<PNTBoneConstant>(pBaseDevice->GetD3D12Device());
		}
	}

	ComPtr<ID3D12PipelineState> PNTBoneDraw::GetCurrentPipelineState(bool alpha) {
		const StaticBlendKind kind = m_state.GetBlendKind(alpha);
		D3D12_INPUT_LAYOUT_DESC layout = { VertexPositionNormalTextureSkinning::GetVertexElement(), VertexPositionNormalTextureSkinning::GetNumElements() };
		D3D12_SHADER_BYTECODE vs = {
			reinterpret_cast<UINT8*>(VSPNTBone::GetPtr()->GetShaderComPtr()->GetBufferPointer()),
			VSPNTBone::GetPtr()->GetShaderComPtr()->GetBufferSize()
		};
		D3D12_SHADER_BYTECODE ps = {
			reinterpret_cast<UINT8*>(PSPNTStatic::GetPtr()->GetShaderComPtr()->GetBufferPointer()),
			PSPNTStatic::GetPtr()->GetShaderComPtr()->GetBufferSize()
		};
		//影の有無は定数で切り替えるので、パイプラインステートは同じ
		return StaticDrawUtil::GetPipelineState(L"PNTBone", layout, vs, ps, kind, true);
	}

	const std::vector<Mat4x4>& PNTBoneDraw::GetEffectiveBoneTransforms() const {
		auto gameObject = m_gameObject.lock();
		if (gameObject) {
			//同じ物に Animator があれば、その行列を優先する
			auto animator = gameObject->GetComponent<Animator>(false);
			if (animator) {
				return animator->GetBoneTransforms();
			}
		}
		return m_boneTransforms;
	}

	void PNTBoneDraw::FillBoneRows(Vec4* rows, const std::vector<Mat4x4>& bones) {
		const size_t count = (std::min)(bones.size(), static_cast<size_t>(MAX_BONES));
		for (size_t i = 0; i < count; i++) {
			const XMMATRIX mat = (XMMATRIX)bones[i];
			rows[i * 3] = mat.r[0];
			rows[i * 3 + 1] = mat.r[1];
			rows[i * 3 + 2] = mat.r[2];
		}
		//骨が無いときは、全部の骨を単位行列にして、元の形のまま描く
		if (count == 0) {
			const XMMATRIX identity = XMMatrixIdentity();
			for (size_t i = 0; i < static_cast<size_t>(MAX_BONES); i++) {
				rows[i * 3] = identity.r[0];
				rows[i * 3 + 1] = identity.r[1];
				rows[i * 3 + 2] = identity.r[2];
			}
		}
	}

	bool PNTBoneDraw::FillBoneConstant(PNTBoneConstant& constant, bool hasTexture) {
		auto gameObject = m_gameObject.lock();
		if (!gameObject) {
			return false;
		}
		//光・影・霧・材質・行列は PNTStaticDraw と共通の道具で作る
		if (!StaticLitUtil::FillConstant(constant.lit, m_state, m_lit, gameObject, hasTexture)) {
			return false;
		}
		//骨の行列(1本につき上3行。BcPNTBoneDraw と同じ詰め方)
		FillBoneRows(constant.bones, GetEffectiveBoneTransforms());
		return true;
	}

	void PNTBoneDraw::OnUpdateConstantBuffers() {
		if (!FillBoneConstant(m_constant, GetBaseTexture() != nullptr)) {
			return;
		}
		//使う描き方のパイプラインステートは、描く前(定数の更新)に用意しておく
		GetCurrentPipelineState(GetGameObject()->IsAlphaActive());
	}

	void PNTBoneDraw::OnCommitConstantBuffers() {
		auto pCurrentFrameResource = BaseScene::Get()->GetCurrentFrameResource();
		memcpy(pCurrentFrameResource->m_baseConstantBufferSetVec[m_constantIndex].m_pBaseConstantBufferWO,
			&m_constant, sizeof(m_constant));
	}

	void PNTBoneDraw::OnSceneDraw(ID3D12GraphicsCommandList* pCommandList) {
		auto pBaseScene = BaseScene::Get();
		auto pCurrentFrameResource = pBaseScene->GetCurrentFrameResource();
		auto mesh = GetBaseMesh();
		if (!mesh) {
			return;
		}
		const UINT numIndices = mesh->GetNumIndices();
		if (numIndices == 0) {
			return;
		}
		auto pipelineState = GetCurrentPipelineState(GetGameObject()->IsAlphaActive());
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
