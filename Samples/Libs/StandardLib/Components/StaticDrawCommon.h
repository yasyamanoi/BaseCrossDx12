/*!
@file StaticDrawCommon.h
@brief スタティック描画の共通部分(描き方・深度・サンプラー・UV と、光・影・霧の定数)
*/

#pragma once
#include "stdafx.h"

namespace basecross {

	//--------------------------------------------------------------------------------------
	///	描き方(ブレンドの種類)
	//--------------------------------------------------------------------------------------
	enum class StaticBlendKind {
		Opaque,		///< 不透明
		Alpha,		///< 半透明(ふつうの半透明)
		Additive,	///< 加算
		Multiply,	///< 乗算
	};

	//--------------------------------------------------------------------------------------
	/*!
	@brief	描く面(名前は、描く面を表す)。<br />
	表は、見ている側から頂点が時計回りに並ぶ面。
	DirectX12 の設定(D3D12_CULL_MODE)は「描かない面」を指定するので、名前が逆になる(Front なら CULL_MODE_BACK)。<br />
	影(Shadowmap)は、この設定に関係なく表の面だけで作る
	*/
	//--------------------------------------------------------------------------------------
	enum class DrawFace {
		Both,	///< 両面
		Front,	///< 表だけ
		Back,	///< 裏だけ
	};

	//--------------------------------------------------------------------------------------
	/*!
	@brief	色・ブレンド・深度・サンプラー・UV・描く面の設定。<br />
	描画コンポーネントのメンバとして持って使う(PCTStaticDraw、PNTStaticDraw、骨用の部品)。
	加算と乗算は同時に true にならない
	*/
	//--------------------------------------------------------------------------------------
	struct StaticDrawState
	{
		/// 全体の色
		Col4 m_diffuse = Col4(1.0f, 1.0f, 1.0f, 1.0f);
		bool m_blendAdditive = false;
		bool m_blendMultiply = false;
		bool m_depthTestEnabled = true;
		bool m_textureWrapEnabled = false;
		Vec2 m_uvOffset = Vec2(0.0f, 0.0f);
		Vec2 m_uvScale = Vec2(1.0f, 1.0f);
		DrawFace m_drawFace = DrawFace::Both;

		//加算にする(true にすると乗算は false になる)
		void SetBlendAdditive(bool b) {
			m_blendAdditive = b;
			if (b) {
				m_blendMultiply = false;
			}
		}
		//乗算にする(true にすると加算は false になる)
		void SetBlendMultiply(bool b) {
			m_blendMultiply = b;
			if (b) {
				m_blendAdditive = false;
			}
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	描き方を決める。加算・乗算は alphaActive に関係なくその描き方になる
		@param[in]	alphaActive	物(GameObject)が半透明かどうか
		@return	描き方
		*/
		//--------------------------------------------------------------------------------------
		StaticBlendKind GetBlendKind(bool alphaActive) const {
			if (m_blendAdditive) {
				return StaticBlendKind::Additive;
			}
			if (m_blendMultiply) {
				return StaticBlendKind::Multiply;
			}
			return alphaActive ? StaticBlendKind::Alpha : StaticBlendKind::Opaque;
		}
		//UV の変換(xy=ずらし、zw=拡大)。シェーダーで uv * zw + xy
		Vec4 GetUVTransform() const {
			return Vec4(m_uvOffset.x, m_uvOffset.y, m_uvScale.x, m_uvScale.y);
		}
	};

	//--------------------------------------------------------------------------------------
	/*!
	@brief	スタティック描画の道具(static呼び出しのみ)。<br />
	描き方(パイプラインステート)の作成、行列の用意、サンプラーや画像の設定をまとめている
	*/
	//--------------------------------------------------------------------------------------
	struct StaticDrawUtil
	{
		//--------------------------------------------------------------------------------------
		/*!
		@brief	描き方に合うパイプラインステートを得る。<br />
		PipelineStatePool に無ければ作って登録する(使われた組み合わせだけ作る)。
		深度は、不透明は見て書き込む。半透明・加算・乗算は見るが書き込まない。depthTest が false なら見ない・書き込まない
		@param[in]	keyPrefix	プールに登録する名前の前半(部品ごとに変える)
		@param[in]	inputLayout	頂点の入力レイアウト
		@param[in]	vs	頂点シェーダー
		@param[in]	ps	ピクセルシェーダー
		@param[in]	kind	描き方
		@param[in]	depthTest	深度テストをするか
		@param[in]	drawFace	描く面
		@return	パイプラインステート
		*/
		//--------------------------------------------------------------------------------------
		static ComPtr<ID3D12PipelineState> GetPipelineState(const std::wstring& keyPrefix,
			const D3D12_INPUT_LAYOUT_DESC& inputLayout,
			const D3D12_SHADER_BYTECODE& vs, const D3D12_SHADER_BYTECODE& ps,
			StaticBlendKind kind, bool depthTest, DrawFace drawFace = DrawFace::Both);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	ワールド・ビュー・射影の行列を転置して書く
		@param[out]	world	ワールド行列の書き込み先
		@param[out]	view	ビュー行列の書き込み先
		@param[out]	projection	射影行列の書き込み先
		@param[in]	gameObject	物(Transform とカメラを使う)
		@return	書けたら true(ステージが無いときは false)
		*/
		//--------------------------------------------------------------------------------------
		static bool FillMatrices(Mat4x4& world, Mat4x4& view, Mat4x4& projection,
			const std::shared_ptr<GameObject>& gameObject);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	描画先とルートシグネチャの設定(t0・t1・s0・s1・b0)をする。<br />
		画像が無い(texture が null)ときは、t1 に共通の空のビュー(ヒープの先頭の null SRV)を設定する。
		t0 は、shadowMap が true なら影の地図、false なら空のビュー。
		サンプラー s0 は、wrap が true なら LinearWrap、false なら LinearClamp。s1 は比較用(ComparisonLinear)
		@param[in]	pCommandList	コマンドリスト
		@param[in]	constantBufferAddress	この描画のコンスタントバッファのアドレス
		@param[in]	texture	画像(無ければ null)
		@param[in]	wrap	UV を繰り返すか
		@param[in]	shadowMap	t0 に影の地図を設定するか
		*/
		//--------------------------------------------------------------------------------------
		static void SetDrawResources(ID3D12GraphicsCommandList* pCommandList,
			D3D12_GPU_VIRTUAL_ADDRESS constantBufferAddress,
			const std::shared_ptr<BaseTexture>& texture, bool wrap, bool shadowMap = false);
	};

	//--------------------------------------------------------------------------------------
	/*!
	@brief	光・影・霧・材質の定数バッファの先頭の並び(PNTStaticDraw と、骨で動く物の部品で共通)。<br />
	シェーダー側は INCPNTConstant.hlsli の同じ並びと合わせる。<br />
	骨用は、これの直後(c34)に骨の行列を足した構造体を作る(INCPNTConstant.hlsli の PNT_BONE)
	*/
	//--------------------------------------------------------------------------------------
	struct StaticLitConstant
	{
		/// ワールド行列(転置)
		Mat4x4 world;
		/// ビュー行列(転置)
		Mat4x4 view;
		/// 射影行列(転置)
		Mat4x4 projection;
		/// 法線用の行列(ワールド行列の余因子行列の転置。シェーダーで mul(法線, (float3x3)行列) とすると、逆転置と同じ向きに回る)
		Mat4x4 worldInverseTranspose;
		/// 光から見たビュー×射影(転置)
		Mat4x4 lightViewProjection;
		/// 材質の拡散の色(透明度 a を含む)
		Col4 diffuse;
		/// 発光の色
		Col4 emissive;
		/// 鏡面(xyz=色、w=鋭さ)
		Vec4 specular;
		/// UV の変換(xy=ずらし、zw=拡大)
		Vec4 uvTransform;
		/// 光の進む向き(xyz、正規化済み)
		Vec4 lightDirection;
		/// 光の拡散の色
		Col4 lightDiffuse;
		/// 光の鏡面の色
		Col4 lightSpecular;
		/// 環境光の空の色
		Col4 ambientSky;
		/// 環境光の地面の色
		Col4 ambientGround;
		/// 霧の色
		Col4 fogColor;
		/// 霧(x=開始距離、y=終了距離、z=霧を使うか(0 or 1))
		Vec4 fogParams;
		/// カメラの位置
		Vec4 eyePosition;
		/// 影のずれ防止(x=定数のバイアス、y=傾きのバイアス、z=法線方向のずらし(いずれもメートル)、w=1/(far-near))
		Vec4 shadowParams;
		/// フラグ(x=画像を読むか、y=影を受けるか、z=加算で描くか、w=切り抜き(PNTModelDraw の alphaMask の材質。透明度が0.5より小さい所を捨てる))
		XMUINT4 flags;
		StaticLitConstant() {
			memset(this, 0, sizeof(StaticLitConstant));
		};
	};
	static_assert(sizeof(StaticLitConstant) == 16 * 34, "StaticLitConstant must match INCPNTConstant.hlsli");

	//--------------------------------------------------------------------------------------
	/*!
	@brief	光のある描画の材質・霧・影の設定(描画コンポーネントのメンバとして持って使う)。<br />
	既定は、テカリが目立たない材質、25m～40m の灰色の霧、影なし
	*/
	//--------------------------------------------------------------------------------------
	struct StaticLitState
	{
		/// 発光の色
		Col4 m_emissive = Col4(0.0f, 0.0f, 0.0f, 1.0f);
		/// 鏡面の色
		Col4 m_specular = Col4(0.1f, 0.1f, 0.1f, 1.0f);
		/// 鏡面の鋭さ(大きいほど小さく鋭い)
		float m_specularPower = 32.0f;
		bool m_fogEnabled = true;
		Col4 m_fogColor = Col4(0.8f, 0.8f, 0.8f, 1.0f);
		/// 霧の開始距離(カメラから、メートル)
		float m_fogStart = 25.0f;
		/// 霧の終了距離(カメラから、メートル)
		float m_fogEnd = 40.0f;
		/// 影を受けるか
		bool m_ownShadowActive = false;
	};

	//--------------------------------------------------------------------------------------
	/*!
	@brief	光のある描画の定数を作る道具(static呼び出しのみ)。<br />
	骨用の部品からも、先頭の StaticLitConstant を作るために呼べる
	*/
	//--------------------------------------------------------------------------------------
	struct StaticLitUtil
	{
		//--------------------------------------------------------------------------------------
		/*!
		@brief	光・影・霧・材質・行列・UV・フラグを定数に書く。<br />
		光は主の光(LightSet::GetMainBaseLight)1つ、環境光は LightSet の空と地面の2色を使う
		@param[out]	constant	書き込み先(全部書き直す)
		@param[in]	drawState	色・ブレンド・UV の設定
		@param[in]	litState	材質・霧・影の設定
		@param[in]	gameObject	物(Transform・カメラ・LightSet を使う)
		@param[in]	hasTexture	画像を読むか
		@return	書けたら true(ステージが無いときは false)
		*/
		//--------------------------------------------------------------------------------------
		static bool FillConstant(StaticLitConstant& constant, const StaticDrawState& drawState,
			const StaticLitState& litState, const std::shared_ptr<GameObject>& gameObject, bool hasTexture);
	};

}
// end namespace basecross
