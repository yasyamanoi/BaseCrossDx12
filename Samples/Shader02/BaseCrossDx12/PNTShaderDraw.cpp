/*!
@file PNTShaderDraw.cpp
@brief シェーダーを、.cso のファイル名で選んで描く、汎用の描画コンポーネント(頂点は位置・法線・UV の形) 実体
*/

#include "stdafx.h"
#include "PNTShaderDraw.h"
#include "ShaderCache.h"
// STEP8: 影用シェーダーの既定のファイル名(ShaderFile::VSShadowBasic)を使う
#include "ResourceKeys.h"

namespace basecross
{
	// STEP1: ライブラリ既定のルートシグネチャの名前。シーンが ScenePass(STEP8 から ShadowPass も)の頭で設定する。
	// このコンポーネントは専用のルートシグネチャを作らず、これをそのまま使う(パイプラインステートを作るときに、この名前で渡す)
	const std::wstring DefaultRootSignatureName = L"BaseCrossDefault";
	// STEP1: パイプラインステートをプールに入れるときの名前の頭
	const std::wstring PipelineNamePrefix = L"PNTShaderDraw_";
	// STEP8: 影のパス用のパイプラインステートの名前の頭
	const std::wstring ShadowPipelineNamePrefix = L"PNTShaderShadow_";

	// STEP1: 既定のルートシグネチャの、スロットの番号(ルートパラメーターは、設定するときに番号で指す)。
	// 番号は BaseScene が持っていて、レジスタ名(L"b0" など)から GetGpuSlotID で引ける。ライブラリの描画コンポーネントと同じやり方で取る。
	// スロットはライブラリの描画コンポーネントと共用なので、描くたびに、使うスロットを全部設定し直す
	struct SlotIds
	{
		UINT constantBuffer = 0;						// b0
		UINT textures[PNTShaderTextureCount] = {};		// STEP2: t0~t7
		UINT samplers[PNTShaderSamplerCount] = {};		// STEP2: s0~s3
		// STEP5: 影の専用のスロット。シャドウマップ(t8)と、影を比べるサンプラー(s4)
		UINT shadowMap = 0;								// t8
		UINT shadowSampler = 0;							// s4
	};
	static SlotIds s_slots;

	// STEP2: スロットに最初から置いておくサンプラー。名前はライブラリにあるもの(ライブラリには3種類しかないので、s3 は s0 と同じにしてある)。
	// s0 は、画像を貼る普通のサンプラー(LinearWrap。UV が 0~1 の外へ出ると、繰り返す)
	const std::wstring DefaultSamplerNames[PNTShaderSamplerCount] =
	{
		L"LinearWrap",
		L"LinearClamp",
		L"PointClamp",
		L"LinearWrap",
	};

	// STEP5: 影を比べるサンプラーの名前。比べた結果(影の中か外か)を返す、比較用のサンプラー
	const std::wstring ShadowSamplerName = L"ComparisonLinear";

	// STEP1: これまでに作ったパイプラインステートの数(確認用)
	static size_t s_pipelineCreateCount = 0;

	namespace
	{
		// STEP5: 影のずれ(シャドウアクネ)を防ぐ値。単位は「シャドウマップの1画素が世界で何メートルか」の倍数。
		// ライブラリの箱(PNTStaticDraw)と同じ値にして、同じ見え方にする
		constexpr float ShadowConstantBiasTexels = 0.5f;	// 定数のバイアス。面が光に正対していても、これだけは甘く比べる
		constexpr float ShadowSlopeBiasTexels = 0.75f;		// 傾きのバイアス。光に斜めの面ほど、深度の比べ方を甘くする
		constexpr float ShadowNormalOffsetTexels = 1.5f;	// 法線方向のずらし。光に斜めの面は、法線の向きに少しずらして比べる

		// STEP4: 法線をワールドの向きに回す行列を作る。
		// 縦・横・奥行きの倍率が違う物(DissolveBox など)の法線を、ワールド行列の左上 3x3 でそのまま回すと、面に垂直でなくなる。
		// 法線には「逆転置」(逆行列を転置したもの)を使う。ここでは、逆転置と向きが同じで、逆行列の計算が要らない余因子行列を作る
		// (余因子は、2本の軸の外積。厚みが 0 の板でも壊れない)。
		// 行列式が負(反転している)ときは、法線が内向きになるので、符号を戻す。
		// シェーダーで mul(法線, (float3x3)行列) と書けるよう、転置して返す
		Mat4x4 MakeNormalMatrix(const Mat4x4& world)
		{
			const XMMATRIX m = world;
			const XMVECTOR cofactor0 = XMVector3Cross(m.r[1], m.r[2]);
			const XMVECTOR cofactor1 = XMVector3Cross(m.r[2], m.r[0]);
			const XMVECTOR cofactor2 = XMVector3Cross(m.r[0], m.r[1]);
			const float determinant = XMVectorGetX(XMVector3Dot(cofactor0, m.r[0]));
			const float sign = determinant < 0.0f ? -1.0f : 1.0f;
			const XMMATRIX cofactor(cofactor0 * sign, cofactor1 * sign, cofactor2 * sign, XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f));
			return Mat4x4(XMMatrixTranspose(cofactor));
		}

		// STEP4: 主役のライトの、光が進む向きを返す(長さ 1)。長さが 0 のライトは向きが決まらないので、真下に向ける
		Vec3 GetMainLightDirection(const Light& light)
		{
			Vec3 direction = light.m_directional;
			if (direction.lengthSqr() < 0.0001f)
			{
				return Vec3(0.0f, -1.0f, 0.0f);
			}
			direction.normalize();
			return direction;
		}

		// STEP5: 影に関する値(光から見たビュー×射影と、ずれ防止の値)を書く。
		// 光の行列は、シャドウマップを作る Shadowmap と同じ値(Shadowmap の static の値)から、同じ式で作る。
		// 作り方が違うと、シャドウマップに描いた位置と、影を読む位置がずれる
		void FillShadowConstants(PNTShaderConstant& constant, const std::shared_ptr<PerspecCamera>& camera, const Vec3& lightDirection)
		{
			// 光の位置は、カメラの注視点から、光の来る向きへ LightHeight だけ離れた所。そこから注視点を見る
			const Vec3 lightAt = camera->GetAt();
			const Vec3 lightEye = lightAt + (-lightDirection) * Shadowmap::GetLightHeight();
			const XMMATRIX lightView = XMMatrixLookAtLH(lightEye, lightAt, Vec3(0.0f, 1.0f, 0.0f));
			// 光は平行光線なので、遠近のない射影(正射影)で、決まった大きさの範囲をシャドウマップに写す
			const XMMATRIX lightProjection = XMMatrixOrthographicLH(Shadowmap::GetViewWidth(), Shadowmap::GetViewHeight(),
				Shadowmap::GetLightNear(), Shadowmap::GetLightFar());
			constant.lightViewProjection = Mat4x4(XMMatrixTranspose(XMMatrixMultiply(lightView, lightProjection)));

			// シャドウマップは画面と同じ大きさ。シャドウマップの1画素が、世界で何メートルにあたるか
			const auto& viewport = BaseScene::Get()->GetViewport();
			const float texelMeters = (std::max)(Shadowmap::GetViewWidth() / viewport.Width,
				Shadowmap::GetViewHeight() / viewport.Height);
			// 深度は 0~1 に写されているので、メートルのバイアスを、光の届く範囲(far - near)で割って、深度の単位に直す
			const float lightRange = Shadowmap::GetLightFar() - Shadowmap::GetLightNear();
			constant.shadowParams = Vec4(texelMeters * ShadowConstantBiasTexels, texelMeters * ShadowSlopeBiasTexels,
				texelMeters * ShadowNormalOffsetTexels, 1.0f / (std::max)(lightRange, 0.001f));
		}
	}

	// STEP1: コンストラクタ
	PNTShaderDraw::PNTShaderDraw(const std::shared_ptr<GameObject>& gameObjectPtr) :
		Component(gameObjectPtr)
	{
	}

	// STEP1: 初期化処理
	void PNTShaderDraw::OnCreate()
	{
		CacheSlotIds();
		CreateConstantBuffers();
		// STEP2: サンプラーを既定の組み合わせにしておく
		for (int slot = 0; slot < PNTShaderSamplerCount; ++slot)
		{
			SetSampler(slot, DefaultSamplerNames[slot]);
		}
		// STEP8: 影用の頂点シェーダーは、既定のもの(どの物にも使える)にしておく。ピクセルシェーダーは、既定では無し
		SetCompiledShadowVertexShader(ShaderFile::VSShadowBasic);
	}

	// STEP3: 更新処理。時間を進める
	void PNTShaderDraw::OnUpdate(double elapsedTime)
	{
		// 経過時間は double なので、float に合わせて型変換して足す。
		// 足し続けた合計がシェーダーの Time になる(フレームの速さが違っても、動きの速さは同じ)
		m_time += static_cast<float>(elapsedTime);
	}

	// STEP1: 既定のルートシグネチャのスロットの番号を、レジスタ名から引いて覚えておく
	void PNTShaderDraw::CacheSlotIds()
	{
		// 番号は変わらないので、最初の1つだけが引けばよい(描くたびに名前で探すと、無駄が多い)
		static bool s_ready = false;
		if (s_ready)
		{
			return;
		}
		BaseScene* const scene = BaseScene::Get();
		// 定数バッファのスロット(b0)の番号
		s_slots.constantBuffer = scene->GetGpuSlotID(L"b0");
		// STEP2: テクスチャとサンプラーのスロット。既定のルートシグネチャは、t0~t4 の5枚と b0・b1 が元からあり、t5~t8 は後ろに足してある。
		// どのテクスチャ・サンプラーも、頂点シェーダーからも見える設定になっている
		for (int i = 0; i < PNTShaderTextureCount; ++i)
		{
			s_slots.textures[i] = scene->GetGpuSlotID(L"t" + std::to_wstring(i));
		}
		for (int i = 0; i < PNTShaderSamplerCount; ++i)
		{
			s_slots.samplers[i] = scene->GetGpuSlotID(L"s" + std::to_wstring(i));
		}
		s_slots.shadowMap = scene->GetGpuSlotID(L"t8");
		s_slots.shadowSampler = scene->GetGpuSlotID(L"s4");
		s_ready = true;
	}

	// STEP1: フレームごとの定数バッファを作る
	void PNTShaderDraw::CreateConstantBuffers()
	{
		BaseScene* const scene = BaseScene::Get();
		ID3D12Device* const device = BaseDevice::GetBaseDevice()->GetD3D12Device();
		// GPU が前のフレームを描いている間に、CPU は次のフレームの値を書く。
		// 同じバッファを両方が触らないよう、フレームリソースごとに別のバッファを作る。
		// どのフレームリソースでも同じ番号になるので、最後に返った番号を覚えておけばよい
		for (const auto& frameResource : scene->GetFrameResources())
		{
			m_constantIndex = frameResource->AddBaseConstantBufferSet<PNTShaderConstant>(device);
		}
	}

	// STEP1: 頂点シェーダーを、.cso のファイル名で選ぶ
	void PNTShaderDraw::SetCompiledVertexShader(const std::wstring& fileName)
	{
		// 先に読み込んでおく(ファイルごとに1回)。.cso でないとき・ファイルが無いときは、ここで例外になり、今の選択は変わらない
		ShaderCache::Get(fileName);
		m_vertexShaderFile = fileName;
	}

	// STEP1: ピクセルシェーダーを、.cso のファイル名で選ぶ
	void PNTShaderDraw::SetCompiledPixelShader(const std::wstring& fileName)
	{
		ShaderCache::Get(fileName);
		m_pixelShaderFile = fileName;
	}

	// STEP8: 影の頂点シェーダーを、.cso のファイル名で選ぶ
	void PNTShaderDraw::SetCompiledShadowVertexShader(const std::wstring& fileName)
	{
		// SetCompiledVertexShader と同じく、先に読み込んで、打ち間違いにすぐ気づけるようにする
		ShaderCache::Get(fileName);
		m_shadowVertexShaderFile = fileName;
	}

	// STEP8: 影のピクセルシェーダーを、.cso のファイル名で選ぶ。空なら「無し」
	void PNTShaderDraw::SetCompiledShadowPixelShader(const std::wstring& fileName)
	{
		// 空のときは読むファイルが無い。空でなければ、先に読み込む
		if (!fileName.empty())
		{
			ShaderCache::Get(fileName);
		}
		m_shadowPixelShaderFile = fileName;
	}

	// STEP2: スロットにテクスチャを置く
	void PNTShaderDraw::SetTexture(int slot, const std::wstring& key)
	{
		if (slot < 0 || slot >= PNTShaderTextureCount)
		{
			throw BaseException(L"テクスチャのスロットの番号は 0 から 7 にしてください。", std::to_wstring(slot), L"PNTShaderDraw::SetTexture()");
		}
		// キーが空なら「空のスロット」。キーがあれば、ここで探しておく(無ければ GetTexture が、キー入りの例外を投げる)
		m_textures[slot] = key.empty() ? nullptr : BaseScene::Get()->GetTexture(key);
	}

	// STEP2: スロットにサンプラーを置く
	void PNTShaderDraw::SetSampler(int slot, const std::wstring& name)
	{
		if (slot < 0 || slot >= PNTShaderSamplerCount)
		{
			throw BaseException(L"サンプラーのスロットの番号は 0 から 3 にしてください。", std::to_wstring(slot), L"PNTShaderDraw::SetSampler()");
		}
		// 名前が無ければ GetSamplerIndex が、名前入りの例外を投げる
		m_samplerIndices[slot] = BaseScene::Get()->GetSamplerIndex(name);
	}

	size_t PNTShaderDraw::GetPipelineCreateCount()
	{
		return s_pipelineCreateCount;
	}

	// STEP1: 今のシェーダーの組み合わせに合うパイプラインステートを返す
	ComPtr<ID3D12PipelineState> PNTShaderDraw::GetOrCreatePipelineState() const
	{
		// パイプラインステートは作るのに時間がかかり、同じ設定なら何個の物でも共通に使える。
		// そこで、「頂点シェーダーのファイル名 + ピクセルシェーダーのファイル名 + ブレンド + カリング」ごとに1つだけ作り、
		// プールに名前で登録して使い回す。溶かして戻す、を何度繰り返しても、一度作った組み合わせは作り直さない
		const std::wstring key = PipelineNamePrefix + m_vertexShaderFile + L"_" + m_pixelShaderFile
			+ L"_b" + std::to_wstring(static_cast<int>(m_blend))
			+ L"_c" + std::to_wstring(static_cast<int>(m_cull));
		ComPtr<ID3D12PipelineState> pipelineState = PipelineStatePool::GetPipelineState(key);
		if (pipelineState)
		{
			return pipelineState;
		}

		// STEP3: カリング。既定(D3D12_DEFAULT)は、裏を向いた面を描かない
		CD3DX12_RASTERIZER_DESC rasterizerState(D3D12_DEFAULT);
		rasterizerState.CullMode = (m_cull == ShaderCull::None) ? D3D12_CULL_MODE_NONE : D3D12_CULL_MODE_BACK;

		// STEP3: ブレンド。半透明と加算は、手前の物の後ろにある物も見えるよう、深度の書き込みを止める。
		// 書き込むと、半透明の物の後ろに回った物が、深度の比べで描かれなくなる
		D3D12_BLEND_DESC blendState = BlendState::GetOpaqueBlend();
		CD3DX12_DEPTH_STENCIL_DESC depthStencilState(D3D12_DEFAULT);
		if (m_blend == ShaderBlend::Alpha)
		{
			blendState = BlendState::GetAlphaBlend();
			depthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
		}
		else if (m_blend == ShaderBlend::Additive)
		{
			blendState = BlendState::GetAdditiveBlend();
			depthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
		}

		// 読み込み済みのシェーダーの中身(SetCompiledVertexShader・SetCompiledPixelShader で読んである)
		const ComPtr<ID3DBlob>& vertexShader = ShaderCache::Get(m_vertexShaderFile);
		const ComPtr<ID3DBlob>& pixelShader = ShaderCache::Get(m_pixelShaderFile);

		D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
		// 頂点が持つ値の並び。メッシュの頂点(位置・法線・UV)と同じにする
		desc.InputLayout = { VertexPositionNormalTexture::GetVertexElement(), VertexPositionNormalTexture::GetNumElements() };
		// パイプラインステートは、どのルートシグネチャで使うかも決めて作る。ライブラリ既定のものを渡す
		desc.pRootSignature = RootSignaturePool::GetRootSignature(DefaultRootSignatureName, true).Get();
		desc.VS = { vertexShader->GetBufferPointer(), vertexShader->GetBufferSize() };
		desc.PS = { pixelShader->GetBufferPointer(), pixelShader->GetBufferSize() };
		desc.RasterizerState = rasterizerState;
		desc.BlendState = blendState;
		desc.DepthStencilState = depthStencilState;
		desc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
		desc.SampleMask = UINT_MAX;
		desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		desc.NumRenderTargets = 1;
		desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
		desc.SampleDesc.Count = 1;

		ThrowIfFailed(App::GetID3D12Device()->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pipelineState)));
		NAME_D3D12_OBJECT(pipelineState);
		PipelineStatePool::AddPipelineState(key, pipelineState);
		++s_pipelineCreateCount;
		return pipelineState;
	}

	// STEP8: 影のパス用のパイプラインステートを返す
	ComPtr<ID3D12PipelineState> PNTShaderDraw::GetOrCreateShadowPipelineState() const
	{
		// 影のパスは、ブレンドもカリングも決まった設定なので、影用シェーダーの組み合わせごとに1つ作れば足りる。
		// ピクセルシェーダーが無いときは、名前の最後を none にする
		const std::wstring key = ShadowPipelineNamePrefix + m_shadowVertexShaderFile + L"_"
			+ (m_shadowPixelShaderFile.empty() ? std::wstring(L"none") : m_shadowPixelShaderFile);
		ComPtr<ID3D12PipelineState> pipelineState = PipelineStatePool::GetPipelineState(key);
		if (pipelineState)
		{
			return pipelineState;
		}

		const ComPtr<ID3DBlob>& vertexShader = ShaderCache::Get(m_shadowVertexShaderFile);

		// 深度だけを書く設定。ライブラリの Shadowmap(シャドウマップに描くコンポーネント)のパイプラインステートと同じにする。
		// 同じシャドウマップに、ライブラリのコンポーネントと一緒に描くので、深度の比べ方が違うと、重なったときに食い違う
		CD3DX12_DEPTH_STENCIL_DESC depthStencilState(D3D12_DEFAULT);
		depthStencilState.DepthEnable = TRUE;
		depthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
		depthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
		depthStencilState.StencilEnable = FALSE;

		D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
		desc.InputLayout = { VertexPositionNormalTexture::GetVertexElement(), VertexPositionNormalTexture::GetNumElements() };
		desc.pRootSignature = RootSignaturePool::GetRootSignature(DefaultRootSignatureName, true).Get();
		desc.VS = { vertexShader->GetBufferPointer(), vertexShader->GetBufferSize() };
		// ピクセルシェーダーは、選んであるときだけ使う。無ければ、desc.PS は空のまま(深度だけを書く)
		if (!m_shadowPixelShaderFile.empty())
		{
			const ComPtr<ID3DBlob>& pixelShader = ShaderCache::Get(m_shadowPixelShaderFile);
			desc.PS = { pixelShader->GetBufferPointer(), pixelShader->GetBufferSize() };
		}
		desc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
		desc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
		desc.DepthStencilState = depthStencilState;
		desc.SampleMask = UINT_MAX;
		desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		// シャドウマップは、色を書かない(描画先なし)。深度だけを D32 に書く
		desc.NumRenderTargets = 0;
		desc.RTVFormats[0] = DXGI_FORMAT_UNKNOWN;
		desc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
		desc.SampleDesc.Count = 1;

		ThrowIfFailed(App::GetID3D12Device()->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pipelineState)));
		NAME_D3D12_OBJECT(pipelineState);
		PipelineStatePool::AddPipelineState(key, pipelineState);
		++s_pipelineCreateCount;
		return pipelineState;
	}

	// STEP1: 毎フレーム、シェーダーに渡す値を作る
	void PNTShaderDraw::OnUpdateConstantBuffers()
	{
		// 持ち主の GameObject とカメラとライトが無ければ、何もしない
		const std::shared_ptr<GameObject> gameObject = m_gameObject.lock();
		if (!gameObject)
		{
			return;
		}
		const auto camera = std::dynamic_pointer_cast<PerspecCamera>(gameObject->GetCamera());
		if (!camera)
		{
			return;
		}
		const std::shared_ptr<LightSet> lightSet = gameObject->GetLightSet();
		if (!lightSet)
		{
			return;
		}

		// 前のフレームの値を引きずらないよう、まず全部を初期値に戻す
		m_constant = PNTShaderConstant();

		// C++ の行列は、メモリに行ごとに並ぶ。HLSL の定数バッファは、既定では列ごとに並んでいると読む。
		// そのまま渡すと行と列が入れ替わった行列として読まれるので、渡す前に転置(行と列を入れ替える)しておく。
		// すると、シェーダーの mul(位置, 行列) が、DirectXMath の計算と同じになる
		const Mat4x4 worldMatrix = gameObject->GetComponent<Transform>()->GetWorldMatrix();
		Mat4x4 world = worldMatrix;
		world.transpose();
		Mat4x4 view = camera->GetViewMatrix();
		view.transpose();
		Mat4x4 projection = camera->GetProjMatrix();
		projection.transpose();
		m_constant.world = world;
		m_constant.view = view;
		m_constant.projection = projection;
		// STEP1: 材質の拡散の色
		m_constant.diffuse = m_diffuse;
		m_constant.time = m_time;

		// STEP3: ライトは3つあるが、使うのは主役(メイン)の1つだけ。その向きと色を渡す
		const Light mainLight = lightSet->GetMainBaseLight();
		const Vec3 lightDirection = GetMainLightDirection(mainLight);
		m_constant.lightDirection = lightDirection;
		m_constant.lightDiffuse = Col4(mainLight.m_diffuseColor.x, mainLight.m_diffuseColor.y, mainLight.m_diffuseColor.z, 1.0f);

		// STEP4: 法線用の行列(転置前のワールド行列から作る。MakeNormalMatrix が、転置して返す)
		m_constant.worldInverseTranspose = MakeNormalMatrix(worldMatrix);
		// STEP4: 材質のそのほか
		m_constant.emissive = m_emissive;
		m_constant.specular = Vec4(m_specular.x, m_specular.y, m_specular.z, (std::max)(m_specularPower, 1.0f));
		// STEP4: 光の鏡面の色と、半球の環境光(空と地面の2色)は、ライブラリのライトの値をそのまま使う
		m_constant.lightSpecular = Col4(mainLight.m_specularColor.x, mainLight.m_specularColor.y, mainLight.m_specularColor.z, 1.0f);
		m_constant.ambientSky = lightSet->GetHemisphereSkyColor();
		m_constant.ambientGround = lightSet->GetHemisphereGroundColor();
		// STEP4: 霧とカメラの位置
		m_constant.fogColor = m_fogColor;
		m_constant.fogParams = Vec4(m_fogStart, m_fogEnd, 0.0f, 0.0f);
		const Vec3 eye = camera->GetEye();
		m_constant.cameraPosition = Vec4(eye.x, eye.y, eye.z, 1.0f);
		m_constant.flags.y = m_fogEnabled ? 1 : 0;
		// STEP5: 影を受けるか、光から見た行列、ずれ防止の値
		m_constant.flags.x = m_ownShadowActive ? 1 : 0;
		FillShadowConstants(m_constant, camera, lightDirection);
		// STEP8: 影を落とすとき、光の進む向き(奥)へ、シャドウマップの中でだけずらす距離。ライブラリの Shadowmap と同じ値
		m_constant.shadowCaster = Vec4(Shadowmap::GetPosAdjustment(), 0.0f, 0.0f, 0.0f);

		// STEP3: シェーダーごとに自由な欄
		memcpy(m_constant.user, m_userData.data(), m_userData.size());
	}

	// STEP1: 作った値を、GPU から読める定数バッファへ書き込む
	void PNTShaderDraw::OnCommitConstantBuffers()
	{
		// 今のフレームで使うバッファへ、バイト列をそのままコピーする
		const auto currentFrameResource = BaseScene::Get()->GetCurrentFrameResource();
		memcpy(currentFrameResource->m_baseConstantBufferSetVec[m_constantIndex].m_pBaseConstantBufferWO, &m_constant, sizeof(m_constant));
	}

	// STEP2: b0・テクスチャ・サンプラーのスロットを、全部設定する。スロットはライブラリの描画コンポーネントと共用なので、描くたびに設定し直す
	void PNTShaderDraw::BindResources(ID3D12GraphicsCommandList* pCommandList) const
	{
		BaseScene* const scene = BaseScene::Get();
		const auto currentFrameResource = scene->GetCurrentFrameResource();

		// b0: 定数バッファ
		pCommandList->SetGraphicsRootConstantBufferView(s_slots.constantBuffer,
			currentFrameResource->m_baseConstantBufferSetVec[m_constantIndex].m_baseConstantBuffer->GetGPUVirtualAddress());

		// STEP2: t0~t7: テクスチャ。ヒープの先頭には、何も入っていないスロット(null SRV)がある(ライブラリの描画コンポーネントも、
		// 画像を使わないスロットにこれを置く)。SetTexture で渡していないスロットにも、これを置いて、スロットを空けたままにしない。
		// シェーダーがそのスロットを読むと、0 が返る
		const CD3DX12_GPU_DESCRIPTOR_HANDLE nullHandle(scene->GetCbvSrvUavDescriptorHeap()->GetGPUDescriptorHandleForHeapStart());
		for (int slot = 0; slot < PNTShaderTextureCount; ++slot)
		{
			if (m_textures[slot])
			{
				const CD3DX12_GPU_DESCRIPTOR_HANDLE handle(
					scene->GetCbvSrvUavDescriptorHeap()->GetGPUDescriptorHandleForHeapStart(),
					m_textures[slot]->GetSrvIndex(),
					scene->GetCbvSrvUavDescriptorHandleIncrementSize());
				pCommandList->SetGraphicsRootDescriptorTable(s_slots.textures[slot], handle);
			}
			else
			{
				pCommandList->SetGraphicsRootDescriptorTable(s_slots.textures[slot], nullHandle);
			}
		}

		// STEP2: s0~s3: サンプラー
		for (int slot = 0; slot < PNTShaderSamplerCount; ++slot)
		{
			const CD3DX12_GPU_DESCRIPTOR_HANDLE handle(
				scene->GetSamplerDescriptorHeap()->GetGPUDescriptorHandleForHeapStart(),
				m_samplerIndices[slot],
				scene->GetSamplerDescriptorHandleIncrementSize());
			pCommandList->SetGraphicsRootDescriptorTable(s_slots.samplers[slot], handle);
		}
	}

	// STEP5: シャドウマップ(t8)と、影を比べるサンプラー(s4)のスロットを設定する。
	// 影のパスでは、シャドウマップはいま書き込んでいる最中で、読めない。そのスロットには「空のスロット」を置く(スロットを未設定のままにしない)
	void PNTShaderDraw::BindShadowResources(ID3D12GraphicsCommandList* pCommandList, bool readShadowMap)
	{
		BaseScene* const scene = BaseScene::Get();

		// t8: シャドウマップ。ライブラリが、影のパスで深度を書いたテクスチャを、読める状態にして用意している(BaseScene が持つ)
		if (readShadowMap)
		{
			pCommandList->SetGraphicsRootDescriptorTable(s_slots.shadowMap, scene->GetDepthSrvGpuHandles()[SceneEnums::DepthGenPass::Shadow]);
		}
		else
		{
			const CD3DX12_GPU_DESCRIPTOR_HANDLE nullHandle(scene->GetCbvSrvUavDescriptorHeap()->GetGPUDescriptorHandleForHeapStart());
			pCommandList->SetGraphicsRootDescriptorTable(s_slots.shadowMap, nullHandle);
		}

		// s4: 影を比べるサンプラー
		const CD3DX12_GPU_DESCRIPTOR_HANDLE samplerHandle(
			scene->GetSamplerDescriptorHeap()->GetGPUDescriptorHandleForHeapStart(),
			scene->GetSamplerIndex(ShadowSamplerName),
			scene->GetSamplerDescriptorHandleIncrementSize());
		pCommandList->SetGraphicsRootDescriptorTable(s_slots.shadowSampler, samplerHandle);
	}

	// STEP1: 三角形のリストとして、メッシュの頂点とインデックスで描く
	void PNTShaderDraw::DrawMesh(ID3D12GraphicsCommandList* pCommandList, const std::shared_ptr<BaseMesh>& mesh)
	{
		pCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		pCommandList->IASetVertexBuffers(0, 1, &mesh->GetVertexBufferView());
		pCommandList->IASetIndexBuffer(&mesh->GetIndexBufferView());
		pCommandList->DrawIndexedInstanced(mesh->GetNumIndices(), 1, 0, 0, 0);
	}

	// STEP1: 描画する
	void PNTShaderDraw::OnSceneDraw(ID3D12GraphicsCommandList* pCommandList)
	{
		// メッシュが決まっていなければ、描くものが無い
		const std::shared_ptr<BaseMesh> mesh = GetBaseMesh();
		if (!mesh)
		{
			return;
		}
		// 通常の描画は、頂点シェーダーとピクセルシェーダーの両方が要る。片方でも選んでいなければ、描く所で分かるように例外にする
		if (m_vertexShaderFile.empty() || m_pixelShaderFile.empty())
		{
			throw BaseException(
				L"頂点シェーダーとピクセルシェーダーの両方を、SetCompiledVertexShader と SetCompiledPixelShader で選んでください。",
				L"VS=" + m_vertexShaderFile + L" PS=" + m_pixelShaderFile,
				L"PNTShaderDraw::OnSceneDraw()"
			);
		}

		// ルートシグネチャは、シーンが ScenePass の頭で "BaseCrossDefault" に設定してある。ここでは切り替えない。
		// スロットはライブラリの描画コンポーネントと共用で、前の物体が設定したスロットが残っている。そのため、使うスロットを毎回全部設定し直す
		pCommandList->SetPipelineState(GetOrCreatePipelineState().Get());
		BindResources(pCommandList);
		BindShadowResources(pCommandList, true);
		DrawMesh(pCommandList, mesh);
	}

	// STEP8: シャドウマップに描く
	void PNTShaderDraw::OnShadowDraw(ID3D12GraphicsCommandList* pCommandList)
	{
		const std::shared_ptr<BaseMesh> mesh = GetBaseMesh();
		if (!m_castShadow || !mesh)
		{
			return;
		}

		// 影のパスのコマンドリストには、ライブラリが、テクスチャとサンプラーのヒープを設定していない
		// (ライブラリの影の描画は、画像を読まないので要らない)。ノイズなどの画像を読むスロットを設定するには、ヒープが要る。
		// ヒープが設定されていないままスロットを設定すると、D3D12 のエラーになる。そのため、このコンポーネントが、先に設定する。
		// ヒープは、あとで描く別のコンポーネントが使うスロットにも影響しない(同じヒープを、そのまま設定し直すだけ)
		BaseScene* const scene = BaseScene::Get();
		ID3D12DescriptorHeap* const heaps[] = { scene->GetCbvSrvUavDescriptorHeap().Get(), scene->GetSamplerDescriptorHeap().Get() };
		pCommandList->SetDescriptorHeaps(_countof(heaps), heaps);

		// ルートシグネチャは、シーンが ShadowPass の頭で "BaseCrossDefault" に設定してある。描くときと同じく、スロットを全部設定し直す。
		// シャドウマップは、いま書き込んでいる最中なので、読むスロット(t8)は「空のスロット」にする
		pCommandList->SetPipelineState(GetOrCreateShadowPipelineState().Get());
		BindResources(pCommandList);
		BindShadowResources(pCommandList, false);
		DrawMesh(pCommandList, mesh);
	}

}
// end namespace basecross
