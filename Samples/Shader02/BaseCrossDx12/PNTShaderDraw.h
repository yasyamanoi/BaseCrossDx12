/*!
@file PNTShaderDraw.h
@brief シェーダーを、.cso のファイル名で選んで描く、汎用の描画コンポーネント(頂点は位置・法線・UV の形)
*/


#pragma once
#include "stdafx.h"
// offsetof を使う
#include <cstddef>
// uint8_t を使う
#include <cstdint>
// std::is_trivially_copyable_v を使う
#include <type_traits>
#include <array>

namespace basecross
{
	// STEP3: 値の混ぜ方(ブレンド)。パイプラインステートの設定なので、変えると別のパイプラインステートで描く
	enum class ShaderBlend
	{
		Opaque,		// 不透明
		Alpha,		// 半透明(アルファブレンド)
		Additive,	// 加算
	};

	// STEP3: どちら側の面を描くか(カリング)。パイプラインステートの設定なので、変えると別のパイプラインステートで描く
	enum class ShaderCull
	{
		Back,	// 片面(表だけ描く。裏を向いた面は描かない)
		None,	// 両面
	};

	// STEP2: スロットの数。シェーダーの t0~t7・s0~s3 に合わせる(ライブラリ既定のルートシグネチャに、この数だけスロットがある)
	constexpr int PNTShaderTextureCount = 8;
	constexpr int PNTShaderSamplerCount = 4;
	// STEP3: 定数バッファ b0 の、シェーダーごとに自由な欄の大きさ(バイト)。float4 が 64 個ぶん
	constexpr size_t PNTShaderUserBytes = 1024;

	// STEP1: 定数バッファ b0 の中身。前半はこのコンポーネントが毎フレーム入れる共通の欄、後半(STEP3 から)はシェーダーごとに自由な欄。
	// GPU は、メモリに並んだバイトの並びだけを見て、C++ の変数とシェーダーの変数を対応させる。
	// 変数の名前は関係ないので、順番・型・隙間を INCPNTShaderCommon.hlsli と必ず合わせる(Shader01 の BoardConstant と同じ考え方)。
	// HLSL は、16バイト(float 4つぶん)を1つの区切りにして詰める。この区切りを「レジスタ」と呼び、
	// 下の c12 などは、0 から数えたレジスタの番号(INCPNTShaderCommon.hlsli の packoffset と同じ番号)。
	// 新しい値は、自由な欄の手前に足していく。前の値の位置は変わらず、自由な欄の位置だけが後ろへずれる。
	// ずれるたびに、下の static_assert と INCPNTShaderCommon.hlsli の packoffset を直す
	struct PNTShaderConstant
	{
		// STEP1: ワールド・ビュー・射影の行列(1つ64バイト)。c0~c11
		Mat4x4 world;
		Mat4x4 view;
		Mat4x4 projection;
		// STEP1: 材質の拡散の色(赤・緑・青・不透明度)。c12
		Col4 diffuse;
		// STEP3: 光が進む向き(ワールド)。c13 の x・y・z
		Vec3 lightDirection;
		// STEP3: このコンポーネントができてからの時間(秒)。c13 の w。Vec3(12バイト)の次の4バイトで、区切りの残りにちょうど入る
		float time = 0.0f;
		// STEP3: 光の拡散の色(赤・緑・青)。c14
		Col4 lightDiffuse;
		// STEP4: 法線を世界の向きに直す行列(ワールド行列の逆転置と同じ向きに回す)。c15~c18
		Mat4x4 worldInverseTranspose;
		// STEP4: 発光の色。c19
		Col4 emissive;
		// STEP4: 鏡面の色(赤・緑・青)と鋭さ。xyz が色、w が鋭さ(大きいほど小さく鋭い)。c20
		Vec4 specular;
		// STEP4: 光の鏡面の色。c21
		Col4 lightSpecular;
		// STEP4: 半球の環境光の、空の色と地面の色。c22・c23
		Col4 ambientSky;
		Col4 ambientGround;
		// STEP4: 霧の色。c24
		Col4 fogColor;
		// STEP4: 霧の距離。x が開始、y が終了(カメラからの距離。m)。z と w は使わない。c25
		Vec4 fogParams;
		// STEP4: カメラの位置(ワールド)。xyz を使い、w は使わない。c26
		Vec4 cameraPosition;
		// STEP4: フラグ。y が霧を使うか(0 か 1)。x は影を受けるか(STEP5)。z と w は使わない。c27
		XMUINT4 flags;
		// STEP5: 光から見たビュー×射影(転置)。シャドウマップの上の位置を求めるのに使う。c28~c31
		Mat4x4 lightViewProjection;
		// STEP5: 影のずれ防止。x が定数のバイアス、y が傾きのバイアス、z が法線方向のずらし(いずれもメートル)、w が 1/(far-near)。c32
		Vec4 shadowParams;
		// STEP8: 影を落とす側の設定。x が、シャドウマップに描くとき、光の進む向きへずらす距離(m)。y・z・w は使わない。c33
		Vec4 shadowCaster;
		// STEP3: シェーダーごとに自由な欄。SetUserData で渡した値が入る
		uint8_t user[PNTShaderUserBytes] = {};
	};

	// STEP1: 並びがずれたままビルドが通ると、画面がおかしくなる理由を探すのが大変なので、ビルドの時点で止める
	static_assert(offsetof(PNTShaderConstant, diffuse) == 12 * 16, "diffuse は c12 に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, lightDirection) == 13 * 16, "lightDirection は c13 の xyz に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, time) == 13 * 16 + 12, "time は c13 の w に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, lightDiffuse) == 14 * 16, "lightDiffuse は c14 に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, worldInverseTranspose) == 15 * 16, "worldInverseTranspose は c15 に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, specular) == 20 * 16, "specular は c20 に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, ambientSky) == 22 * 16, "ambientSky は c22 に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, fogParams) == 25 * 16, "fogParams は c25 に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, cameraPosition) == 26 * 16, "cameraPosition は c26 に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, flags) == 27 * 16, "flags は c27 に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, lightViewProjection) == 28 * 16, "lightViewProjection は c28 に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, shadowParams) == 32 * 16, "shadowParams は c32 に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, shadowCaster) == 33 * 16, "shadowCaster は c33 に置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(offsetof(PNTShaderConstant, user) == 34 * 16, "user は c34 から置く(INCPNTShaderCommon.hlsli と合わせる)");
	static_assert(sizeof(PNTShaderConstant) == 34 * 16 + PNTShaderUserBytes, "PNTShaderConstant の大きさは、共通の欄 + 自由な欄にする");
	// 全体の大きさは、16バイトの倍数でなければならない(定数バッファの大きさの決まり)
	static_assert(sizeof(PNTShaderConstant) % 16 == 0, "PNTShaderConstant の大きさは16バイトの倍数にする");

	// STEP1: シェーダーを、.cso のファイル名で選んで描く描画コンポーネント。
	// Component の派生クラスで、GameObject に AddComponent で付ける。描くメッシュは SetBaseMesh で指定する。
	// メッシュは、頂点に位置・法線・UV を持つ形(VertexPositionNormalTexture)にする。頂点の形を名前の頭に付けた(PNT)のは、
	// 別の形の頂点(色付き、ボーン付きなど)には、別のコンポーネントを作るため。
	// 頂点シェーダー(VS)とピクセルシェーダー(PS)は、別々に、ビルドで .hlsl から作られる .cso のファイル名で渡す
	// (例: SetCompiledVertexShader(ShaderFile::VSLit))。置き場所は media/Shaders に決まっていて、コンポーネントが前に付ける。
	// VS と PS は、形(VS が渡す値と、PS が受け取る値)が合えば、自由に組み合わせられる。
	// 見た目の設定(材質・霧・影を受けるか)は、ライブラリの PNTStaticDraw と同じ名前の関数で決める
	class PNTShaderDraw : public Component
	{
	public :
		// コンストラクタとデストラクタ
		explicit PNTShaderDraw(const std::shared_ptr<GameObject>& gameObjectPtr);
		~PNTShaderDraw() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数。スロットの番号を覚えて、定数バッファを用意する
		void OnCreate() override;

		// STEP3: 毎フレーム呼ばれる更新用関数。時間を進める
		void OnUpdate(double elapsedTime) override;

		// 毎フレーム、シェーダーに渡す値を作る
		void OnUpdateConstantBuffers() override;

		// 作った値を、GPU から読める定数バッファへ書き込む
		void OnCommitConstantBuffers() override;

		// 描画する
		void OnSceneDraw(ID3D12GraphicsCommandList* pCommandList) override;

		// STEP8: シャドウマップに描く(影のパスで呼ばれる)。影用のシェーダー(SetCompiledShadowVertexShader など)で、物の形を光から見た位置へ変換する
		void OnShadowDraw(ID3D12GraphicsCommandList* pCommandList) override;

		// STEP1: 描く頂点シェーダーを、.cso のファイル名で選ぶ(例: ShaderFile::VSLit)。実行中に呼んで切り替えてもよい。
		// ファイル名が .cso で終わらないときと、ファイルが無いときは、ファイル名を入れた BaseException を投げる。
		// 呼んだ時点で読み込むので、打ち間違いにすぐ気づける
		void SetCompiledVertexShader(const std::wstring& fileName);

		// STEP1: 描くピクセルシェーダーを、.cso のファイル名で選ぶ(例: ShaderFile::PSLit)。そのほかは SetCompiledVertexShader と同じ
		void SetCompiledPixelShader(const std::wstring& fileName);

		// STEP1: 今選んでいるシェーダーのファイル名(まだ選んでいなければ空)
		const std::wstring& GetCompiledVertexShader() const
		{
			return m_vertexShaderFile;
		}
		const std::wstring& GetCompiledPixelShader() const
		{
			return m_pixelShaderFile;
		}

		// STEP8: 影のパスで使う頂点シェーダーを、.cso のファイル名で選ぶ。既定は ShaderFile::VSShadowBasic(どの物にも使える)。
		// UV を渡したいとき(ピクセルシェーダーで画像を読むとき)は、ShaderFile::VSShadowUV を選ぶ
		void SetCompiledShadowVertexShader(const std::wstring& fileName);

		// STEP8: 影のパスで使うピクセルシェーダーを、.cso のファイル名で選ぶ。既定は無し(物の形のまま、深度だけを書く)。
		// ピクセルを捨てる clip をしたいときに選ぶ。L"" を渡すと、無しに戻る
		void SetCompiledShadowPixelShader(const std::wstring& fileName);

		// STEP3: ブレンドとカリングを選ぶ(組み合わせごとに別のパイプラインステートを使う)
		void SetBlend(ShaderBlend blend)
		{
			m_blend = blend;
		}
		void SetCull(ShaderCull cull)
		{
			m_cull = cull;
		}

		// STEP2: テクスチャのスロット slot(0~7。シェーダーでは t0~t7)に、キーで登録したテクスチャを置く。
		// キーが空なら、そのスロットを「空のスロット」に戻す。キーが登録されていなければ、BaseException を投げる
		void SetTexture(int slot, const std::wstring& key);

		// STEP2: サンプラーのスロット slot(0~3。シェーダーでは s0~s3)に、名前のサンプラーを置く。
		// 名前は、ライブラリにあるもの(LinearWrap・LinearClamp・PointClamp)
		void SetSampler(int slot, const std::wstring& name);

		// STEP3: 定数バッファ b0 の、シェーダーごとに自由な欄へ、構造体の中身を渡す。
		// 余った所は 0 で埋める。毎フレーム呼んで値を変えてもよい
		template<typename T>
		void SetUserData(const T& data)
		{
			static_assert(sizeof(T) <= PNTShaderUserBytes, "自由な欄は 1024 バイトまで");
			static_assert(sizeof(T) % 16 == 0, "自由な欄の構造体の大きさは、16バイト(float 4つ)の倍数にする");
			static_assert(std::is_trivially_copyable_v<T>, "バイト列のままコピーできる構造体にする");
			m_userData.fill(0);
			memcpy(m_userData.data(), &data, sizeof(T));
		}

		// STEP1: 材質の拡散の色。ライブラリの PNTStaticDraw と同じ名前・同じ既定値(白)
		Col4 GetDiffuse() const
		{
			return m_diffuse;
		}
		void SetDiffuse(const Col4& color)
		{
			m_diffuse = color;
		}

		// STEP4: 材質のそのほか。ライブラリの PNTStaticDraw と同じ名前・同じ既定値(発光なし、鏡面は弱い灰色・鋭さ 32)
		Col4 GetEmissive() const
		{
			return m_emissive;
		}
		void SetEmissive(const Col4& color)
		{
			m_emissive = color;
		}
		Col4 GetSpecular() const
		{
			return m_specular;
		}
		void SetSpecular(const Col4& color)
		{
			m_specular = color;
		}
		float GetSpecularPower() const
		{
			return m_specularPower;
		}
		void SetSpecularPower(float power)
		{
			m_specularPower = power;
		}

		// STEP4: 霧。既定は、ライブラリの PNTStaticDraw と同じ(灰色の霧を、カメラから 25m で出し始め、40m で全部霧の色にする)
		bool IsFogEnabled() const
		{
			return m_fogEnabled;
		}
		void SetFogEnabled(bool enabled)
		{
			m_fogEnabled = enabled;
		}
		void SetFogColor(const Col4& color)
		{
			m_fogColor = color;
		}
		void SetFogStart(float meters)
		{
			m_fogStart = meters;
		}
		void SetFogEnd(float meters)
		{
			m_fogEnd = meters;
		}

		// STEP5: 他の物が落とした影を、この物の表面に映すか(既定は映さない。PNTStaticDraw と同じ名前)
		bool IsOwnShadowActive() const
		{
			return m_ownShadowActive;
		}
		void SetOwnShadowActive(bool active)
		{
			m_ownShadowActive = active;
		}

		// STEP8: この物が影を落とすか(既定は落とす)。落とさない物は、影のパスで何も描かない
		void SetCastShadow(bool cast)
		{
			m_castShadow = cast;
		}

		// STEP1: これまでに作ったパイプラインステートの数(確認用。切り替えや作り直しを繰り返しても増えないことを確かめる)
		static size_t GetPipelineCreateCount();

	private:
		// STEP1: ライブラリ既定のルートシグネチャのスロットの番号を、レジスタ名から引いて覚える(最初の1つだけが引く)
		static void CacheSlotIds();

		// STEP1: フレームごとの定数バッファを作る
		void CreateConstantBuffers();

		// STEP1: 今のシェーダーの組み合わせに合うパイプラインステートを返す。まだ無ければ作ってプールに入れる
		ComPtr<ID3D12PipelineState> GetOrCreatePipelineState() const;

		// STEP8: 影のパス用のパイプラインステートを返す。影用シェーダーの組み合わせごとに1つ作って使い回す
		ComPtr<ID3D12PipelineState> GetOrCreateShadowPipelineState() const;

		// STEP2: b0・テクスチャ・サンプラーのスロットを、全部設定する。スロットはライブラリの描画コンポーネントと共用なので、描くたびに設定し直す
		void BindResources(ID3D12GraphicsCommandList* pCommandList) const;

		// STEP5: シャドウマップ(t8)と、影を比べるサンプラー(s4)のスロットを設定する。シャドウマップに描いている間(影のパス)は読めないので、readShadowMap を false にして、t8 を「空のスロット」にする
		static void BindShadowResources(ID3D12GraphicsCommandList* pCommandList, bool readShadowMap);


		// STEP1: メッシュを描く(頂点とインデックスを渡して、三角形のリストとして描く)
		static void DrawMesh(ID3D12GraphicsCommandList* pCommandList, const std::shared_ptr<BaseMesh>& mesh);

		// STEP1: このフレームの定数バッファの中身。OnUpdateConstantBuffers で作り、OnCommitConstantBuffers で GPU 側へ写す
		PNTShaderConstant m_constant{};
		// STEP1: フレームリソースの中の、このコンポーネントの定数バッファの番号
		size_t m_constantIndex = 0;
		// STEP3: このコンポーネントができてからの時間(秒)
		float m_time = 0.0f;

		// STEP1: 選んでいるシェーダーの、.cso のファイル名
		std::wstring m_vertexShaderFile;
		std::wstring m_pixelShaderFile;
		// STEP3: ブレンドとカリングの設定
		ShaderBlend m_blend = ShaderBlend::Opaque;
		ShaderCull m_cull = ShaderCull::Back;
		// STEP2: スロットに置いたテクスチャ(空なら「空のスロット」)
		std::array<std::shared_ptr<BaseTexture>, PNTShaderTextureCount> m_textures;
		// STEP2: スロットに置いたサンプラーの番号(サンプラー用のヒープの中の位置)
		std::array<UINT, PNTShaderSamplerCount> m_samplerIndices{};
		// STEP3: 自由な欄へ渡す中身
		std::array<uint8_t, PNTShaderUserBytes> m_userData{};
		// STEP1: 材質の拡散の色(既定値は PNTStaticDraw と同じ)
		Col4 m_diffuse = Col4(1.0f, 1.0f, 1.0f, 1.0f);
		// STEP4: 材質のそのほかと、霧の設定(既定値は PNTStaticDraw と同じ)
		Col4 m_emissive = Col4(0.0f, 0.0f, 0.0f, 1.0f);
		Col4 m_specular = Col4(0.1f, 0.1f, 0.1f, 1.0f);
		float m_specularPower = 32.0f;
		bool m_fogEnabled = true;
		Col4 m_fogColor = Col4(0.8f, 0.8f, 0.8f, 1.0f);
		float m_fogStart = 25.0f;
		float m_fogEnd = 40.0f;
		// STEP5: 影を受けるか
		bool m_ownShadowActive = false;
		// STEP8: 影を落とすか、落とすときの影用シェーダーの .cso のファイル名(ピクセルシェーダーは、空なら無し)
		bool m_castShadow = true;
		std::wstring m_shadowVertexShaderFile;
		std::wstring m_shadowPixelShaderFile;
	};
}
// end namespace basecross
