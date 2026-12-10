/*!
@file PNTModelDraw.cpp
@brief 光・影・霧を計算するモデル描画コンポーネント　実体
*/

#include "stdafx.h"

namespace basecross {

	PNTModelDraw::PNTModelDraw(const std::shared_ptr<GameObject>& gameObjectPtr) :
		PNTBoneDraw(gameObjectPtr)
	{
	}

	void PNTModelDraw::EnsureMaterialBuffers(size_t count) {
		auto pBaseScene = BaseScene::Get();
		auto& frameResources = pBaseScene->GetFrameResources();
		auto pBaseDevice = BaseDevice::GetBaseDevice();
		while (m_materialBufferIndex.size() < count) {
			size_t index = 0;
			for (size_t i = 0; i < BaseDevice::FrameCount; i++) {
				index = frameResources[i]->AddBaseConstantBufferSet<PNTBoneConstant>(pBaseDevice->GetD3D12Device());
			}
			m_materialBufferIndex.push_back(index);
		}
	}

	void PNTModelDraw::SetModel(const std::wstring& key) {
		SetModel(BaseScene::Get()->GetModel(key));
	}

	void PNTModelDraw::SetModel(const std::shared_ptr<BaseModel>& model) {
		m_model = model;
		ClearMaterialOverrides();
		if (m_model) {
			SetBaseMesh(m_model->GetMesh());
			EnsureMaterialBuffers(m_model->GetMaterials().size());
		}
	}

	void PNTModelDraw::SetMaterialTexture(size_t materialIndex, const std::shared_ptr<BaseTexture>& texture) {
		if (m_textureOverride.size() <= materialIndex) {
			m_textureOverride.resize(materialIndex + 1);
		}
		m_textureOverride[materialIndex] = texture;
	}

	void PNTModelDraw::SetMaterialDiffuse(size_t materialIndex, const Col4& color) {
		if (m_diffuseOverride.size() <= materialIndex) {
			m_diffuseOverride.resize(materialIndex + 1);
			m_diffuseOverrideActive.resize(materialIndex + 1, false);
		}
		m_diffuseOverride[materialIndex] = color;
		m_diffuseOverrideActive[materialIndex] = true;
	}

	void PNTModelDraw::ClearMaterialOverrides() {
		m_textureOverride.clear();
		m_diffuseOverride.clear();
		m_diffuseOverrideActive.clear();
	}

	void PNTModelDraw::OnUpdateConstantBuffers() {
		if (!m_model) {
			return;
		}
		//光・影・霧・行列・骨は、材質に関係なく共通。画像と材質の色は、あとで材質ごとに入れる
		if (!FillBoneConstant(m_constant, false)) {
			return;
		}
		const auto& materials = m_model->GetMaterials();
		m_materialConstants.assign(materials.size(), m_constant);
		for (size_t i = 0; i < materials.size(); i++) {
			StaticLitConstant& lit = m_materialConstants[i].lit;
			const ModelMaterialData& data = materials[i].data;
			Col4 diffuse(data.diffuse[0], data.diffuse[1], data.diffuse[2], data.diffuse[3]);
			if (i < m_diffuseOverrideActive.size() && m_diffuseOverrideActive[i]) {
				diffuse = m_diffuseOverride[i];
			}
			std::shared_ptr<BaseTexture> texture = materials[i].texture;
			if (i < m_textureOverride.size() && m_textureOverride[i]) {
				texture = m_textureOverride[i];
			}
			//拡散 = 材質の色 × 部品の SetDiffuse、発光 = 材質の発光 + 部品の SetEmissive
			lit.diffuse = Col4(diffuse.x * m_state.m_diffuse.x, diffuse.y * m_state.m_diffuse.y,
				diffuse.z * m_state.m_diffuse.z, diffuse.w * m_state.m_diffuse.w);
			lit.emissive = Col4(data.emissive[0] + m_lit.m_emissive.x, data.emissive[1] + m_lit.m_emissive.y,
				data.emissive[2] + m_lit.m_emissive.z, m_lit.m_emissive.w);
			lit.flags.x = texture ? 1 : 0;
			//切り抜きの材質(シェーダーで、透明度が境目より小さい所を捨てる)
			lit.flags.w = data.alphaMask ? 1 : 0;
		}
		//使う描き方のパイプラインステートは、描く前(定数の更新)に用意しておく
		GetCurrentPipelineState(false);
		GetCurrentPipelineState(true);
	}

	void PNTModelDraw::OnCommitConstantBuffers() {
		auto pCurrentFrameResource = BaseScene::Get()->GetCurrentFrameResource();
		const size_t count = (std::min)(m_materialConstants.size(), m_materialBufferIndex.size());
		for (size_t i = 0; i < count; i++) {
			memcpy(pCurrentFrameResource->m_baseConstantBufferSetVec[m_materialBufferIndex[i]].m_pBaseConstantBufferWO,
				&m_materialConstants[i], sizeof(PNTBoneConstant));
		}
	}

	void PNTModelDraw::OnSceneDraw(ID3D12GraphicsCommandList* pCommandList) {
		auto mesh = GetBaseMesh();
		if (!m_model || !mesh) {
			return;
		}
		const auto& materials = m_model->GetMaterials();
		const auto& subsets = m_model->GetSubsets();
		if (m_materialBufferIndex.size() < materials.size() || m_materialConstants.size() < materials.size()) {
			return;
		}
		auto pBaseScene = BaseScene::Get();
		auto pCurrentFrameResource = pBaseScene->GetCurrentFrameResource();
		const bool objectAlpha = GetGameObject()->IsAlphaActive();
		pCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		pCommandList->IASetVertexBuffers(0, 1, &mesh->GetVertexBufferView());
		pCommandList->IASetIndexBuffer(&mesh->GetIndexBufferView());
		//不透明のサブセット(pass 0)を先に、半透明のサブセット(pass 1)をあとに描く
		for (int pass = 0; pass < 2; pass++) {
			for (auto& subset : subsets) {
				if (subset.materialIndex >= materials.size()) {
					continue;
				}
				const ModelMaterial& material = materials[subset.materialIndex];
				const bool alpha = objectAlpha || material.data.alphaBlend;
				if ((pass == 1) != alpha) {
					continue;
				}
				pCommandList->SetPipelineState(GetCurrentPipelineState(alpha).Get());
				//この材質の画像(上書きがあればそちら)
				std::shared_ptr<BaseTexture> texture = material.texture;
				if (subset.materialIndex < m_textureOverride.size() && m_textureOverride[subset.materialIndex]) {
					texture = m_textureOverride[subset.materialIndex];
				}
				StaticDrawUtil::SetDrawResources(pCommandList,
					pCurrentFrameResource->m_baseConstantBufferSetVec[m_materialBufferIndex[subset.materialIndex]].m_baseConstantBuffer->GetGPUVirtualAddress(),
					texture, m_state.m_textureWrapEnabled, m_lit.m_ownShadowActive);
				pCommandList->DrawIndexedInstanced(subset.indexCount, 1, subset.startIndex, 0, 0);
			}
		}
	}

}
// end namespace basecross
