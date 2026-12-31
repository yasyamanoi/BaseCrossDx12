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
// 箱ごとのデータを入れるバッファ(InstanceBuffer)を、メンバ変数で持つので、ヘッダで読み込む
#include "InstanceBuffer.h"

namespace basecross
{
	// 値の混ぜ方(ブレンド)。パイプラインステートの設定なので、変えると別のパイプラインステートで描く
	enum class ShaderBlend
	{
		Opaque,		// 不透明
		Alpha,		// 半透明(アルファブレンド)
		Additive,	// 加算
	};

	// どちら側の面を描くか(カリング)。パイプラインステートの設定なので、変えると別のパイプラインステートで描く
	enum class ShaderCull
	{
		Back,	// 片面(表だけ描く。裏を向いた面は描かない)
		None,	// 両面
	};

	// スロットの数。シェーダーの t0~t7・s0~s3 に合わせる(ライブラリ既定のルートシグネチャに、この数だけスロットがある)
	constexpr int PNTShaderTextureCount = 8;
	constexpr int PNTShaderSamplerCount = 4;
	// 定数バッファ b0 の、シェーダーごとに自由な欄の大きさ(バイト)。float4 が 64 個ぶん
	constexpr size_t PNTShaderUserBytes = 1024;
	// 箱ごとのデータ(InstanceBuffer)を置くスロットの番号。シェーダーでは t5 になる。
	// t5 は、画像(Texture2D)も置けるスロットだが、同じスロットに、画像とバッファの両方は置けない。
	// 箱ごとのデータのバッファを渡した描画コンポーネントは、t5 をバッファに使うので、画像は t0~t4・t6・t7 の7枚までになる
	constexpr int PNTShaderInstanceSlot = 5;

	// 定数バッファ b0 の中身。前半はこのコンポーネントが毎フレーム入れる共通の欄、後半はシェーダーごとに自由な欄。
	// GPU は、メモリに並んだバイトの並びだけを見て、C++ の変数とシェーダーの変数を対応させる。
	// 変数の名前は関係ないので、順番・型・隙間を INCPNTShaderCommon.hlsli と必ず合わせる(Shader01 の BoardConstant と同じ考え方)。
	// HLSL は、16バイト(float 4つぶん)を1つの区切りにして詰める。この区切りを「レジスタ」と呼び、
	// 下の c12 などは、0 から数えたレジスタの番号(INCPNTShaderCommon.hlsli の packoffset と同じ番号)。
	// 新しい値は、自由な欄の手前に足していく。前の値の位置は変わらず、自由な欄の位置だけが後ろへずれる。
	// ずれるたびに、下の static_assert と INCPNTShaderCommon.hlsli の packoffset を直す
	struct PNTShaderConstant
	{
		// ワールド・ビュー・射影の行列(1つ64バイト)。c0~c11
		Mat4x4 world;
		Mat4x4 view;
		Mat4x4 projection;
		// 材質の拡散の色(赤・緑・青・不透明度)。c12
		Col4 diffuse;
		// 光が進む向き(ワールド)。c13 の x・y・z
		Vec3 lightDirection;
		// このコンポーネントができてからの時間(秒)。c13 の w。Vec3(12バイト)の次の4バイトで、区切りの残りにちょうど入る
		float time = 0.0f;
		// 光の拡散の色(赤・緑・青)。c14
		Col4 lightDiffuse;
		// 法線を世界の向きに直す行列(ワールド行列の逆転置と同じ向きに回す)。c15~c18
		Mat4x4 worldInverseTranspose;
		// 発光の色。c19
		Col4 emissive;
		// 鏡面の色(赤・緑・青)と鋭さ。xyz が色、w が鋭さ(大きいほど小さく鋭い)。c20
		Vec4 specular;
		// 光の鏡面の色。c21
		Col4 lightSpecular;
		// 半球の環境光の、空の色と地面の色。c22・c23
		Col4 ambientSky;
		Col4 ambientGround;
		// 霧の色。c24
		Col4 fogColor;
		// 霧の距離。x が開始、y が終了(カメラからの距離。m)。z と w は使わない。c25
		Vec4 fogParams;
		// カメラの位置(ワールド)。xyz を使い、w は使わない。c26
		Vec4 cameraPosition;
		// フラグ。y が霧を使うか(0 か 1)。x は影を受けるか。z は、1個ずつ描くときの、最初の箱の番号。w は使わない。c27
		XMUINT4 flags;
		// 光から見たビュー×射影(転置)。シャドウマップの上の位置を求めるのに使う。c28~c31
		Mat4x4 lightViewProjection;
		// 影のずれ防止。x が定数のバイアス、y が傾きのバイアス、z が法線方向のずらし(いずれもメートル)、w が 1/(far-near)。c32
		Vec4 shadowParams;
		// 影を落とす側の設定。x が、シャドウマップに描くとき、光の進む向きへずらす距離(m)。y・z・w は使わない。c33
		Vec4 shadowCaster;
		// シェーダーごとに自由な欄。SetUserData で渡した値が入る
		uint8_t user[PNTShaderUserBytes] = {};
	};

	// 並びがずれたままビルドが通ると、画面がおかしくなる理由を探すのが大変なので、ビルドの時点で止める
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

	// 1個ずつ描くときに、描く命令ごとに別の定数バッファを使うための、定数バッファ1つぶんの間隔(バイト)。
	// 定数バッファの置き場所(アドレス)は、256 バイトの倍数にする決まりがあるので、PNTShaderConstant の大きさを、256 の倍数に切り上げる
	constexpr UINT PNTShaderConstantStride = static_cast<UINT>((sizeof(PNTShaderConstant) + 255) / 256 * 256);

	// シェーダーを、.cso のファイル名で選んで描く描画コンポーネント。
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

		// 毎フレーム呼ばれる更新用関数。時間を進める
		void OnUpdate(double elapsedTime) override;

		// 毎フレーム、シェーダーに渡す値を作る
		void OnUpdateConstantBuffers() override;

		// 作った値を、GPU から読める定数バッファへ書き込む
		void OnCommitConstantBuffers() override;

		// 描画する
		void OnSceneDraw(ID3D12GraphicsCommandList* pCommandList) override;

		// シャドウマップに描く(影のパスで呼ばれる)。影用のシェーダー(SetCompiledShadowVertexShader など)で、物の形を光から見た位置へ変換する
		void OnShadowDraw(ID3D12GraphicsCommandList* pCommandList) override;

		// 描く頂点シェーダーを、.cso のファイル名で選ぶ(例: ShaderFile::VSLit)。実行中に呼んで切り替えてもよい。
		// ファイル名が .cso で終わらないときと、ファイルが無いときは、ファイル名を入れた BaseException を投げる。
		// 呼んだ時点で読み込むので、打ち間違いにすぐ気づける
		void SetCompiledVertexShader(const std::wstring& fileName);

		// 描くピクセルシェーダーを、.cso のファイル名で選ぶ(例: ShaderFile::PSLit)。そのほかは SetCompiledVertexShader と同じ
		void SetCompiledPixelShader(const std::wstring& fileName);

		// 今選んでいるシェーダーのファイル名(まだ選んでいなければ空)
		const std::wstring& GetCompiledVertexShader() const
		{
			return m_vertexShaderFile;
		}
		const std::wstring& GetCompiledPixelShader() const
		{
			return m_pixelShaderFile;
		}

		// 影のパスで使う頂点シェーダーを、.cso のファイル名で選ぶ。既定は ShaderFile::VSShadowBasic(どの物にも使える)。
		// UV を渡したいとき(ピクセルシェーダーで画像を読むとき)は、ShaderFile::VSShadowUV を選ぶ
		void SetCompiledShadowVertexShader(const std::wstring& fileName);

		// 影のパスで使うピクセルシェーダーを、.cso のファイル名で選ぶ。既定は無し(物の形のまま、深度だけを書く)。
		// ピクセルを捨てる clip をしたいときに選ぶ。L"" を渡すと、無しに戻る
		void SetCompiledShadowPixelShader(const std::wstring& fileName);

		// ブレンドとカリングを選ぶ(組み合わせごとに別のパイプラインステートを使う)
		void SetBlend(ShaderBlend blend)
		{
			m_blend = blend;
		}
		void SetCull(ShaderCull cull)
		{
			m_cull = cull;
		}

		// テクスチャのスロット slot(0~7。シェーダーでは t0~t7)に、キーで登録したテクスチャを置く。
		// キーが空なら、そのスロットを「空のスロット」に戻す。キーが登録されていなければ、BaseException を投げる
		void SetTexture(int slot, const std::wstring& key);

		// サンプラーのスロット slot(0~3。シェーダーでは s0~s3)に、名前のサンプラーを置く。
		// 名前は、ライブラリにあるもの(LinearWrap・LinearClamp・PointClamp)
		void SetSampler(int slot, const std::wstring& name);

		// 箱ごとのデータ(InstanceBuffer)を渡す。渡すと、このコンポーネントは、同じメッシュを、バッファの要素の数だけ、1回の描く命令でまとめて描く。
		// バッファは、t5 に置く(シェーダーでは StructuredBuffer を t5 で宣言して、SV_InstanceID の番号で読む)。
		// 渡さなければ(空のポインタを渡すと元に戻る)、今までと同じく、メッシュを1つだけ描く。頂点シェーダー・入力の形・ルートシグネチャは、どちらも同じ
		void SetInstanceBuffer(const std::shared_ptr<InstanceBuffer>& buffer);

		// STEP4: 画像のスロット slot(0~7)に、描く数とは関係の無いデータのバッファを置く(シェーダーでは、同じ番号の StructuredBuffer で読む)。
		// 空のポインタを渡すと元に戻る。決まり: t5 は SetInstanceBuffer が使うので置けない(BaseException を投げる)。
		// 画像(SetTexture)と同じスロットに置いたときは、バッファのほうを使う
		void SetBuffer(int slot, const std::shared_ptr<InstanceBuffer>& buffer);

		// 描く数(インスタンスの数)。SetInstanceBuffer で、バッファの要素の数に決まる。
		// バッファの要素より少ない数を指定すると、先頭からその数だけ描く。多い数を指定すると、BaseException を投げる
		void SetInstanceCount(UINT count);
		UINT GetInstanceCount() const
		{
			return m_instanceCount;
		}

		// 箱を1個ずつ(描く命令を箱の数だけ出して)描くか、まとめて(命令1回で)描くか。既定はまとめて。
		// 1個ずつ描くときは、命令ごとに、最初の箱の番号(Flags.z)を入れた定数バッファを渡す。見た目は変わらず、変わるのは CPU の負担
		void SetDrawOneByOne(bool oneByOne)
		{
			m_drawOneByOne = oneByOne;
		}
		bool IsDrawOneByOne() const
		{
			return m_drawOneByOne;
		}

		// 画面に出す統計。箱ごとのデータで描いたコンポーネントの、前のフレームの、描く命令の回数と、命令を積むのにかかった時間(ミリ秒)、1個ずつ描いたか。
		// BeginFrameStats を、毎フレームの更新の頭で呼ぶと、そこまでの数え方を「前のフレーム」として取っておき、数え直す
		static void BeginFrameStats();
		static UINT GetDrawCallCount();
		static double GetRecordMilliseconds();
		static bool IsLastDrawOneByOne();

		// 定数バッファ b0 の、シェーダーごとに自由な欄へ、構造体の中身を渡す。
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

		// 材質の拡散の色。ライブラリの PNTStaticDraw と同じ名前・同じ既定値(白)
		Col4 GetDiffuse() const
		{
			return m_diffuse;
		}
		void SetDiffuse(const Col4& color)
		{
			m_diffuse = color;
		}

		// 材質のそのほか。ライブラリの PNTStaticDraw と同じ名前・同じ既定値(発光なし、鏡面は弱い灰色・鋭さ 32)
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

		// 霧。既定は、ライブラリの PNTStaticDraw と同じ(灰色の霧を、カメラから 25m で出し始め、40m で全部霧の色にする)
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

		// 他の物が落とした影を、この物の表面に映すか(既定は映さない。PNTStaticDraw と同じ名前)
		bool IsOwnShadowActive() const
		{
			return m_ownShadowActive;
		}
		void SetOwnShadowActive(bool active)
		{
			m_ownShadowActive = active;
		}

		// この物が影を落とすか(既定は落とす)。落とさない物は、影のパスで何も描かない
		void SetCastShadow(bool cast)
		{
			m_castShadow = cast;
		}

		// これまでに作ったパイプラインステートの数(確認用。切り替えや作り直しを繰り返しても増えないことを確かめる)
		static size_t GetPipelineCreateCount();

	private:
		// ライブラリ既定のルートシグネチャのスロットの番号を、レジスタ名から引いて覚える(最初の1つだけが引く)
		static void CacheSlotIds();

		// フレームごとの定数バッファを作る
		void CreateConstantBuffers();

		// 今のシェーダーの組み合わせに合うパイプラインステートを返す。まだ無ければ作ってプールに入れる
		ComPtr<ID3D12PipelineState> GetOrCreatePipelineState() const;

		// 影のパス用のパイプラインステートを返す。影用シェーダーの組み合わせごとに1つ作って使い回す
		ComPtr<ID3D12PipelineState> GetOrCreateShadowPipelineState() const;

		// b0・テクスチャ・サンプラーのスロットを、全部設定する。スロットはライブラリの描画コンポーネントと共用なので、描くたびに設定し直す
		void BindResources(ID3D12GraphicsCommandList* pCommandList) const;

		// シャドウマップ(t8)と、影を比べるサンプラー(s4)のスロットを設定する。シャドウマップに描いている間(影のパス)は読めないので、readShadowMap を false にして、t8 を「空のスロット」にする
		static void BindShadowResources(ID3D12GraphicsCommandList* pCommandList, bool readShadowMap);


		// メッシュを描く(頂点とインデックスを渡して、三角形のリストとして描く)。
		// instanceCount は、同じメッシュを描く数。1 なら今までどおり、2 以上なら、1回の命令で、その数だけまとめて描く
		static void DrawMesh(ID3D12GraphicsCommandList* pCommandList, const std::shared_ptr<BaseMesh>& mesh, UINT instanceCount);

		// 箱ごとのデータがあるとき、1個ずつかまとめてかを選んで描く
		void DrawInstances(ID3D12GraphicsCommandList* pCommandList, const std::shared_ptr<BaseMesh>& mesh) const;

		// 1個ずつ描くための、命令ごとの定数バッファ(フレームの数だけ)を、まだ無ければ作る
		void EnsureOneByOneBuffers();

		// このフレームの定数バッファの中身。OnUpdateConstantBuffers で作り、OnCommitConstantBuffers で GPU 側へ写す
		PNTShaderConstant m_constant{};
		// フレームリソースの中の、このコンポーネントの定数バッファの番号
		size_t m_constantIndex = 0;
		// このコンポーネントができてからの時間(秒)
		float m_time = 0.0f;

		// 選んでいるシェーダーの、.cso のファイル名
		std::wstring m_vertexShaderFile;
		std::wstring m_pixelShaderFile;
		// ブレンドとカリングの設定
		ShaderBlend m_blend = ShaderBlend::Opaque;
		ShaderCull m_cull = ShaderCull::Back;
		// スロットに置いたテクスチャ(空なら「空のスロット」)
		std::array<std::shared_ptr<BaseTexture>, PNTShaderTextureCount> m_textures;
		// スロットに置いたサンプラーの番号(サンプラー用のヒープの中の位置)
		std::array<UINT, PNTShaderSamplerCount> m_samplerIndices{};
		// 自由な欄へ渡す中身
		std::array<uint8_t, PNTShaderUserBytes> m_userData{};
		// STEP4: スロットに置いたデータのバッファ(SetBuffer。無ければ空)
		std::array<std::shared_ptr<InstanceBuffer>, PNTShaderTextureCount> m_dataBuffers;
		// 箱ごとのデータ(無ければ空)と、描く数(無いときは 1)
		std::shared_ptr<InstanceBuffer> m_instanceBuffer;
		UINT m_instanceCount = 1;
		// 1個ずつ描くか。描くときに使う、命令ごとの定数バッファ(フレームの数だけ。CPU から書けるアップロードヒープ)と、書き込み先
		bool m_drawOneByOne = false;
		std::vector<ComPtr<ID3D12Resource>> m_oneByOneBuffers;
		std::vector<uint8_t*> m_oneByOneMapped;
		// 材質の拡散の色(既定値は PNTStaticDraw と同じ)
		Col4 m_diffuse = Col4(1.0f, 1.0f, 1.0f, 1.0f);
		// 材質のそのほかと、霧の設定(既定値は PNTStaticDraw と同じ)
		Col4 m_emissive = Col4(0.0f, 0.0f, 0.0f, 1.0f);
		Col4 m_specular = Col4(0.1f, 0.1f, 0.1f, 1.0f);
		float m_specularPower = 32.0f;
		bool m_fogEnabled = true;
		Col4 m_fogColor = Col4(0.8f, 0.8f, 0.8f, 1.0f);
		float m_fogStart = 25.0f;
		float m_fogEnd = 40.0f;
		// 影を受けるか
		bool m_ownShadowActive = false;
		// 影を落とすか、落とすときの影用シェーダーの .cso のファイル名(ピクセルシェーダーは、空なら無し)
		bool m_castShadow = true;
		std::wstring m_shadowVertexShaderFile;
		std::wstring m_shadowPixelShaderFile;
	};
}
// end namespace basecross
