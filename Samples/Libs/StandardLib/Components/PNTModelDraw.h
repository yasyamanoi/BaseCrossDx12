/*!
@file PNTModelDraw.h
@brief 光・影・霧を計算するモデル描画コンポーネント(材質ごとの画像・色、骨の行列つき)
*/

#pragma once
#include "stdafx.h"

namespace basecross {

	//--------------------------------------------------------------------------------------
	/*!
	@brief	BaseModel を、光・影・霧を計算して描くコンポーネント(BcPNTModelDraw の見た目を新しくした版)。<br />
	材質(サブセット)ごとに画像・色を替えて描く。画像の無い材質は材質の色で描く。
	骨の行列は、同じ物の Animator を優先し、無ければ SetBoneTransforms の行列を使う。<br />
	色: 材質ごとの拡散の色 × 部品の SetDiffuse(既定は白。透明度もここ)、発光は 材質の発光 + 部品の SetEmissive。
	鏡面の強さ・鋭さは部品で1つ。<br />
	半透明の材質(alphaBlend)は、不透明の材質のあとに描く(物の SetAlphaActive(true) なら全部があと)。
	切り抜きの材質(alphaMask)は、色の透明度(画像 × 材質の色 × 部品の SetDiffuse)が 0.5 より小さい所を描かず、
	描く所は不透明として描く(不透明の組で深度を書き込み、影の中の色も不透明と同じ)。
	影の地図(ShadowmapBone)は切り抜かないので、切り抜いた形の影は入らない
	*/
	//--------------------------------------------------------------------------------------
	class PNTModelDraw : public PNTBoneDraw {
		std::shared_ptr<BaseModel> m_model;
		//材質ごとの定数の場所(0 は未書き込み)
		std::vector<D3D12_GPU_VIRTUAL_ADDRESS> m_materialAddress;
		std::vector<PNTBoneConstant> m_materialConstants;
		//材質ごとの上書き
		std::vector<std::shared_ptr<BaseTexture>> m_textureOverride;
		std::vector<bool> m_diffuseOverrideActive;
		std::vector<Col4> m_diffuseOverride;
		//材質の数だけ定数の場所を用意する
		void EnsureMaterialBuffers(size_t count);
	public:
		explicit PNTModelDraw(const std::shared_ptr<GameObject>& gameObjectPtr);
		virtual ~PNTModelDraw() {}
		//モデルを、Scene に登録したキーで設定する
		void SetModel(const std::wstring& key);
		//モデルを設定する。メッシュも設定される(材質ごとの上書きは消える)
		void SetModel(const std::shared_ptr<BaseModel>& model);
		//モデルを得る
		const std::shared_ptr<BaseModel>& GetModel() const {
			return m_model;
		}
		//材質の画像を上書きする(nullptr で上書きを解除)
		void SetMaterialTexture(size_t materialIndex, const std::shared_ptr<BaseTexture>& texture);
		//材質の拡散の色を上書きする
		void SetMaterialDiffuse(size_t materialIndex, const Col4& color);
		//上書きをすべて解除する
		void ClearMaterialOverrides();
		virtual void OnUpdateConstantBuffers()override;
		virtual void OnCommitConstantBuffers()override;
		virtual void OnSceneDraw(ID3D12GraphicsCommandList* pCommandList)override;
	};

}
// end namespace basecross
