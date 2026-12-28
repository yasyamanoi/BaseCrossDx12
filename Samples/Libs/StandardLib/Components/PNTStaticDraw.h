/*!
@file PNTStaticDraw.h
@brief 光・影・霧を計算するスタティック描画コンポーネント(法線を持つ頂点用)
*/

#pragma once
#include "stdafx.h"
#include "StaticDrawCommon.h"

namespace basecross {

	DECLARE_DX12SHADER(VSPNTStatic)
	DECLARE_DX12SHADER(PSPNTStatic)

	//--------------------------------------------------------------------------------------
	/*!
	@brief	法線を持つ頂点(VertexPositionNormalTexture)のメッシュを、光・影・霧を計算して描くコンポーネント。<br />
	色 = 画像の色 × 材質の拡散(SetDiffuse) × (環境光 + 影の係数 × 拡散の光) + 影の係数 × 鏡面 + 発光(最後に saturate)。そのあと霧を掛ける。<br />
	光は LightSet の主の光1つ(拡散はランバート、鏡面はブリン・フォンで光の当たる面だけ)。
	環境光は LightSet の半球の環境光(SetHemisphereAmbient の空と地面の2色)。
	影の係数は直接の光(拡散と鏡面)だけに掛かり、影の中は環境光と発光だけが残る。
	影を受けるには SetOwnShadowActive(true)、影を落とすには物に Shadowmap を付ける。<br />
	描き方: 何も書かないと不透明。物(GameObject)の SetAlphaActive(true) で半透明、SetBlendAdditive(true) で加算(深度は見るが書き込まない)。
	画像が無くても描ける。法線は、ワールド行列の逆転置で回す。<br />
	メッシュは SetBaseMesh(動的なメッシュを含む)か、作るときに頂点とインデックスを渡す。
	頂点を渡して作ったメッシュを物の Shadowmap にも使うときは、Shadowmap の SetBaseMesh に GetBaseMesh() を渡す。<br />
	描く面は SetDrawFace で選ぶ(既定は両面)。裏の面も表と同じ法線で光を計算する(法線は反転しない)
	*/
	//--------------------------------------------------------------------------------------
	class PNTStaticDraw : public Component {
		StaticDrawState m_state;
		StaticLitState m_lit;
		StaticLitConstant m_constant;
		D3D12_GPU_VIRTUAL_ADDRESS m_constantAddress = 0;
		//コンストラクタで作ったメッシュ(Component::m_mesh は weak_ptr なので、ここで持ち続ける)
		std::shared_ptr<BaseMesh> m_ownMesh;
		//今の設定に合うパイプラインステートを得る(プールに無ければ作る)
		ComPtr<ID3D12PipelineState> GetCurrentPipelineState();
	public:
		explicit PNTStaticDraw(const std::shared_ptr<GameObject>& gameObjectPtr);
		//頂点とインデックスから、自分用のメッシュを作る(コマンドリストが要る)
		PNTStaticDraw(const std::shared_ptr<GameObject>& gameObjectPtr,
			const std::vector<VertexPositionNormalTexture>& vertices, const std::vector<uint32_t>& indices);
		virtual ~PNTStaticDraw() {}

		//材質の拡散の色(既定は白。透明度 a もここ)
		Col4 GetDiffuse()const {
			return m_state.m_diffuse;
		}
		void SetDiffuse(const Col4& col) {
			m_state.m_diffuse = col;
		}
		//発光の色(既定は黒)
		Col4 GetEmissive()const {
			return m_lit.m_emissive;
		}
		void SetEmissive(const Col4& col) {
			m_lit.m_emissive = col;
		}
		//鏡面の色(既定は弱い灰色 0.1)
		Col4 GetSpecular()const {
			return m_lit.m_specular;
		}
		void SetSpecular(const Col4& col) {
			m_lit.m_specular = col;
		}
		//鏡面の鋭さ(既定は 32。大きいほど小さく鋭い)
		float GetSpecularPower()const {
			return m_lit.m_specularPower;
		}
		void SetSpecularPower(float f) {
			m_lit.m_specularPower = f;
		}
		//影を受けるか(既定 false)。影を落とすのは、物に付けた Shadowmap
		bool IsOwnShadowActive()const {
			return m_lit.m_ownShadowActive;
		}
		void SetOwnShadowActive(bool b) {
			m_lit.m_ownShadowActive = b;
		}
		//霧(既定は有効)。最後に掛けるので、遠い所は霧の色にそろう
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
		//加算で描くか(物の SetAlphaActive が false でもこの描き方で描く)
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
		//描く面(既定は DrawFace::Both=両面)。影(Shadowmap)は、この設定に関係なく表の面だけで作る
		DrawFace GetDrawFace()const {
			return m_state.m_drawFace;
		}
		void SetDrawFace(DrawFace drawFace) {
			m_state.m_drawFace = drawFace;
		}

		virtual void OnCreate()override;
		virtual void OnUpdate(double elapsedTime)override {}
		virtual void OnUpdateConstantBuffers()override;
		virtual void OnCommitConstantBuffers()override;
		//影を落とすのは Shadowmap の仕事なので、ここでは何もしない
		virtual void OnShadowDraw(ID3D12GraphicsCommandList* pCommandList)override {}
		virtual void OnSceneDraw(ID3D12GraphicsCommandList* pCommandList)override;
		virtual void OnDestroy()override {}
	};

}
// end namespace basecross
