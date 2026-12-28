/*!
@file PCTStaticDraw.h
@brief 頂点の色を持つスタティック描画コンポーネント(光・霧・影なし)
*/

#pragma once
#include "stdafx.h"
#include "StaticDrawCommon.h"

namespace basecross {

	//--------------------------------------------------------------------------------------
	///	光を使わない描画用のコンスタントバッファ構造体(PCTStaticDraw用)
	//--------------------------------------------------------------------------------------
	struct UnlitConstant
	{
		/// ワールド行列
		Mat4x4 world;
		/// ビュー行列
		Mat4x4 view;
		/// 射影行列
		Mat4x4 projection;
		/// ディフューズ色(全体の色)
		Col4 diffuse;
		/// UVの変換(xy=ずらし、zw=拡大)。シェーダーで uv * zw + xy
		Vec4 uvTransform;
		/// フラグ(x=画像を読むか、y=乗算で描くか)
		XMUINT4 activeFlg;
		UnlitConstant() {
			memset(this, 0, sizeof(UnlitConstant));
			diffuse = Col4(1.0f, 1.0f, 1.0f, 1.0f);
			uvTransform = Vec4(0.0f, 0.0f, 1.0f, 1.0f);
		};
	};

	//--------------------------------------------------------------------------------------
	///	PCTStatic描画コンポーネント
	//--------------------------------------------------------------------------------------

	DECLARE_DX12SHADER(VSPCTStatic)
	DECLARE_DX12SHADER(PSPCTStatic)

	//--------------------------------------------------------------------------------------
	/*!
	@brief	頂点の色(VertexPositionColorTexture)を持つメッシュを、光・霧・影なしで描くコンポーネント。<br />
	色 = 頂点の色 × 全体の色(SetDiffuse) × 画像の色(透明度も掛け合わせる)。画像が無くても描ける。<br />
	描き方: 何も書かないと不透明。物(GameObject)の SetAlphaActive(true) で半透明、
	SetBlendAdditive(true) で加算、SetBlendMultiply(true) で乗算(この2つは SetAlphaActive が false でもその描き方で描く)。
	乗算のときは、透明度 a が 1 で ふつうの乗算、0 で何も変えない(白を掛ける)。
	描く面は SetDrawFace で選ぶ(既定は両面)。<br />
	影は受けない・落とさない(Shadowmap は付けない)
	*/
	//--------------------------------------------------------------------------------------
	class PCTStaticDraw : public Component {
		StaticDrawState m_state;
		UnlitConstant m_constant;
		D3D12_GPU_VIRTUAL_ADDRESS m_constantAddress = 0;
		//コンストラクタで作ったメッシュ(Component::m_mesh は weak_ptr なので、ここで持ち続ける)
		std::shared_ptr<BaseMesh> m_ownMesh;
		//今の設定に合うパイプラインステートを得る(プールに無ければ作る)
		ComPtr<ID3D12PipelineState> GetCurrentPipelineState();
	public:
		explicit PCTStaticDraw(const std::shared_ptr<GameObject>& gameObjectPtr);
		//頂点とインデックスから、自分用のメッシュを作る(コマンドリストが要る)
		PCTStaticDraw(const std::shared_ptr<GameObject>& gameObjectPtr,
			const std::vector<VertexPositionColorTexture>& vertices, const std::vector<uint32_t>& indices);
		virtual ~PCTStaticDraw() {}

		Col4 GetDiffuse()const {
			return m_state.m_diffuse;
		}
		void SetDiffuse(const Col4& col) {
			m_state.m_diffuse = col;
		}
		//加算で描くか(true にすると乗算は false になる)
		bool IsBlendAdditive()const {
			return m_state.m_blendAdditive;
		}
		void SetBlendAdditive(bool b) {
			m_state.SetBlendAdditive(b);
		}
		//乗算で描くか(true にすると加算は false になる)
		bool IsBlendMultiply()const {
			return m_state.m_blendMultiply;
		}
		void SetBlendMultiply(bool b) {
			m_state.SetBlendMultiply(b);
		}
		//深度テストをするか(既定 true)。false のときは深度を見ない・書き込まない
		bool IsDepthTestEnabled()const {
			return m_state.m_depthTestEnabled;
		}
		void SetDepthTestEnabled(bool b) {
			m_state.m_depthTestEnabled = b;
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
		//影は落とさない
		virtual void OnShadowDraw(ID3D12GraphicsCommandList* pCommandList)override {}
		virtual void OnSceneDraw(ID3D12GraphicsCommandList* pCommandList)override;
		virtual void OnDestroy()override {}
	};

}
// end namespace basecross
