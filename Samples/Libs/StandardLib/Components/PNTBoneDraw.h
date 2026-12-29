/*!
@file PNTBoneDraw.h
@brief 光・影・霧を計算する骨で動く物の描画コンポーネント(法線つき・骨つき頂点用)
*/

#pragma once
#include "stdafx.h"
#include "StaticDrawCommon.h"

namespace basecross {

	DECLARE_DX12SHADER(VSPNTBone)

	//--------------------------------------------------------------------------------------
	/*!
	@brief	骨用の定数バッファ。先頭は StaticLitConstant(光・影・霧・材質・行列)で、その直後(c34)に骨の行列が続く。<br />
	シェーダー側は INCPNTConstant.hlsli の PNT_BONE と並びを合わせる
	*/
	//--------------------------------------------------------------------------------------
	struct PNTBoneConstant
	{
		/// 光・影・霧・材質・行列(PNTStaticDraw と共通)
		StaticLitConstant lit;
		/// 骨の行列(1本につき行列の上3行。BcPNTBoneDraw と同じ詰め方)
		Vec4 bones[3 * MAX_BONES];
		PNTBoneConstant() {
			memset(bones, 0, sizeof(bones));
		};
	};
	static_assert(sizeof(PNTBoneConstant) == sizeof(StaticLitConstant) + sizeof(Vec4) * 3 * MAX_BONES,
		"PNTBoneConstant must match INCPNTConstant.hlsli (PNT_BONE)");

	//--------------------------------------------------------------------------------------
	/*!
	@brief	骨つき頂点(VertexPositionNormalTextureSkinning)のメッシュを、光・影・霧を計算して描くコンポーネント。<br />
	光・影・霧・材質の式と設定の名前は PNTStaticDraw と同じ(主の光1つ、半球の環境光、影の係数は直接の光だけ、霧は最後)。
	骨の行列は SetBoneTransforms で渡す(Assimp の行列のまま)。同じ物に Animator が付いていれば、Animator の行列を使う。
	骨が1本もないときは、全部の骨を単位行列として描く(元の形のまま)。骨は最大 MAX_BONES(200)本。<br />
	影を落とすには、物に ShadowmapBone を付ける(PNTBoneDraw だけ・Animator なしでも、SetBoneTransforms の行列で影が落ちる)。
	影を受けるには SetOwnShadowActive(true)。<br />
	描き方: 何もしないと不透明。物(GameObject)の SetAlphaActive(true) で半透明、SetBlendAdditive(true) で加算(深度は見るが書き込まない)。
	画像が無くても描ける。メッシュは SetBaseMesh、画像は SetBaseTexture で渡す。法線は、ワールド行列の逆転置で回す
	*/
	//--------------------------------------------------------------------------------------
	class PNTBoneDraw : public Component {
	protected:
		StaticDrawState m_state;
		StaticLitState m_lit;
		/// このコンポーネント1つ分の定数(PNTModelDraw では、材質ごとの定数の元になる)
		PNTBoneConstant m_constant;
		D3D12_GPU_VIRTUAL_ADDRESS m_constantAddress = 0;
		/// SetBoneTransforms で渡された骨の行列
		std::vector<Mat4x4> m_boneTransforms;

		//--------------------------------------------------------------------------------------
		/*!
		@brief	この描画の設定に合ったパイプラインステートを得る(プールに無ければ作る)
		@param[in]	alpha	半透明で描くか(物の SetAlphaActive や、半透明の材質)
		@return	パイプラインステート
		*/
		//--------------------------------------------------------------------------------------
		ComPtr<ID3D12PipelineState> GetCurrentPipelineState(bool alpha);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	描くときに使う骨の行列を得る。同じ物に Animator があればその行列、無ければ SetBoneTransforms の行列
		@return	骨の行列
		*/
		//--------------------------------------------------------------------------------------
		const std::vector<Mat4x4>& GetEffectiveBoneTransforms() const;
		//--------------------------------------------------------------------------------------
		/*!
		@brief	光・影・霧・材質・行列と、骨の行列を定数に書く(光などは StaticLitUtil::FillConstant を使う)
		@param[out]	constant	書き込み先
		@param[in]	hasTexture	画像を読むか
		@return	書けたら true(ステージが無いときなどは false)
		*/
		//--------------------------------------------------------------------------------------
		bool FillBoneConstant(PNTBoneConstant& constant, bool hasTexture);
	public:
		explicit PNTBoneDraw(const std::shared_ptr<GameObject>& gameObjectPtr);
		virtual ~PNTBoneDraw() {}

		//--------------------------------------------------------------------------------------
		/*!
		@brief	骨の行列を、シェーダーの定数の並び(1本につき上3行)に詰める。骨が1本もないときは、全部を単位行列にする。<br />
		ShadowmapBone も、影の地図に描くときにこれを使い、見た目の骨とそろえる
		@param[out]	rows	書き込み先(3 * MAX_BONES 個)
		@param[in]	bones	骨の行列(MAX_BONES 本より多い分は使わない)
		*/
		//--------------------------------------------------------------------------------------
		static void FillBoneRows(Vec4* rows, const std::vector<Mat4x4>& bones);
		//骨の行列を設定する(Assimp の行列のまま。Animator が付いていれば Animator が優先される)
		void SetBoneTransforms(const std::vector<Mat4x4>& transforms) {
			m_boneTransforms = transforms;
		}
		//SetBoneTransforms で渡した骨の行列
		const std::vector<Mat4x4>& GetBoneTransforms() const {
			return m_boneTransforms;
		}
		//材質の拡散の色(既定は白。透明度 a もここ)。PNTModelDraw では、材質ごとの色に掛ける
		Col4 GetDiffuse()const {
			return m_state.m_diffuse;
		}
		void SetDiffuse(const Col4& col) {
			m_state.m_diffuse = col;
		}
		//発光の色(既定は黒)。PNTModelDraw では、材質の発光に足す
		Col4 GetEmissive()const {
			return m_lit.m_emissive;
		}
		void SetEmissive(const Col4& col) {
			m_lit.m_emissive = col;
		}
		//鏡面の色(既定は弱い灰色 0.1)。部品で1つ
		Col4 GetSpecular()const {
			return m_lit.m_specular;
		}
		void SetSpecular(const Col4& col) {
			m_lit.m_specular = col;
		}
		//鏡面の鋭さ(既定は 32。大きいほど小さく鋭い)。部品で1つ
		float GetSpecularPower()const {
			return m_lit.m_specularPower;
		}
		void SetSpecularPower(float f) {
			m_lit.m_specularPower = f;
		}
		//影を受けるか(既定 false)。影を落とすのは、物に付けた ShadowmapBone
		bool IsOwnShadowActive()const {
			return m_lit.m_ownShadowActive;
		}
		void SetOwnShadowActive(bool b) {
			m_lit.m_ownShadowActive = b;
		}
		//霧(既定は有効)。最後に掛けるので、遠くは霧の色にそろう
		bool IsFogEnabled()const {
			return m_lit.m_fogEnabled;
		}
		void SetFogEnabled(bool b) {
			m_lit.m_fogEnabled = b;
		}
		//霧の色(既定は灰色 0.8)
		Col4 GetFogColor()const {
			return m_lit.m_fogColor;
		}
		void SetFogColor(const Col4& col) {
			m_lit.m_fogColor = col;
		}
		//霧の開始距離(カメラからの距離、メートル、既定 25)
		float GetFogStart()const {
			return m_lit.m_fogStart;
		}
		void SetFogStart(float f) {
			m_lit.m_fogStart = f;
		}
		//霧の終了距離(カメラからの距離、メートル、既定 40)
		float GetFogEnd()const {
			return m_lit.m_fogEnd;
		}
		void SetFogEnd(float f) {
			m_lit.m_fogEnd = f;
		}
		//加算で描くか(物の SetAlphaActive に関係なく加算の描き方で描く)
		bool IsBlendAdditive()const {
			return m_state.m_blendAdditive;
		}
		void SetBlendAdditive(bool b) {
			m_state.SetBlendAdditive(b);
		}
		//UVを繰り返すか(既定 false=LinearClamp、true=LinearWrap)
		bool IsTextureWrapEnabled()const {
			return m_state.m_textureWrapEnabled;
		}
		void SetTextureWrapEnabled(bool b) {
			m_state.m_textureWrapEnabled = b;
		}
		//UVのずらし(既定 (0,0))。シェーダーで uv * scale + offset
		Vec2 GetUVOffset()const {
			return m_state.m_uvOffset;
		}
		void SetUVOffset(const Vec2& offset) {
			m_state.m_uvOffset = offset;
		}
		//UVの拡大(既定 (1,1))
		Vec2 GetUVScale()const {
			return m_state.m_uvScale;
		}
		void SetUVScale(const Vec2& scale) {
			m_state.m_uvScale = scale;
		}

		virtual void OnCreate()override;
		virtual void OnUpdate(double elapsedTime)override {}
		virtual void OnUpdateConstantBuffers()override;
		virtual void OnCommitConstantBuffers()override;
		//影を落とすのは ShadowmapBone の仕事なので、ここでは何もしない
		virtual void OnShadowDraw(ID3D12GraphicsCommandList* pCommandList)override {}
		virtual void OnSceneDraw(ID3D12GraphicsCommandList* pCommandList)override;
		virtual void OnDestroy()override {}
	};

}
// end namespace basecross
