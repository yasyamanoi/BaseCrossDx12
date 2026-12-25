/*!
@file StaticDrawCommon.cpp
@brief スタティック描画の共通部分　実体
*/

#include "stdafx.h"

namespace basecross {

	//--------------------------------------------------------------------------------------
	///	スタティック描画の道具
	//--------------------------------------------------------------------------------------
	ComPtr<ID3D12PipelineState> StaticDrawUtil::GetPipelineState(const std::wstring& keyPrefix,
		const D3D12_INPUT_LAYOUT_DESC& inputLayout,
		const D3D12_SHADER_BYTECODE& vs, const D3D12_SHADER_BYTECODE& ps,
		StaticBlendKind kind, bool depthTest, DrawFace drawFace) {
		//名前: 前半_描き方_深度テストの有無(片面だけ描くときは、そのあとに面)
		std::wstring key = keyPrefix;
		switch (kind) {
		case StaticBlendKind::Alpha:
			key += L"_Alpha";
			break;
		case StaticBlendKind::Additive:
			key += L"_Additive";
			break;
		case StaticBlendKind::Multiply:
			key += L"_Multiply";
			break;
		default:
			key += L"_Opaque";
			break;
		}
		key += depthTest ? L"_Depth" : L"_NoDepth";
		//描く面。DirectX12 には「描かない面」を指定するので、逆になる
		D3D12_CULL_MODE cullMode = D3D12_CULL_MODE_NONE;
		switch (drawFace) {
		case DrawFace::Front:
			key += L"_FrontFace";
			cullMode = D3D12_CULL_MODE_BACK;
			break;
		case DrawFace::Back:
			key += L"_BackFace";
			cullMode = D3D12_CULL_MODE_FRONT;
			break;
		default:
			break;
		}
		//プールを同時に触らないよう守る
		static std::mutex s_mutex;
		std::lock_guard<std::mutex> lock(s_mutex);
		ComPtr<ID3D12PipelineState> pipelineState = PipelineStatePool::GetPipelineState(key);
		if (pipelineState) {
			return pipelineState;
		}
		CD3DX12_RASTERIZER_DESC rasterizerStateDesc(D3D12_DEFAULT);
		//カリング
		rasterizerStateDesc.CullMode = cullMode;
		//深度
		CD3DX12_DEPTH_STENCIL_DESC depthStencilDesc(D3D12_DEFAULT);
		if (!depthTest) {
			//見ない・書き込まない
			depthStencilDesc.DepthEnable = FALSE;
			depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
		}
		else if (kind != StaticBlendKind::Opaque) {
			//見るが書き込まない
			depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
		}
		//ブレンド
		D3D12_BLEND_DESC blendDesc;
		switch (kind) {
		case StaticBlendKind::Alpha:
			blendDesc = BlendState::GetAlphaBlendEx();
			break;
		case StaticBlendKind::Additive:
			blendDesc = BlendState::GetAdditiveBlend();
			break;
		case StaticBlendKind::Multiply:
			blendDesc = BlendState::GetMultiplyBlend();
			break;
		default:
			blendDesc = BlendState::GetOpaqueBlend();
			break;
		}
		D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
		ZeroMemory(&psoDesc, sizeof(psoDesc));
		psoDesc.InputLayout = inputLayout;
		psoDesc.pRootSignature = RootSignaturePool::GetRootSignature(L"BaseCrossDefault").Get();
		psoDesc.VS = vs;
		psoDesc.PS = ps;
		psoDesc.RasterizerState = rasterizerStateDesc;
		psoDesc.BlendState = blendDesc;
		psoDesc.DepthStencilState = depthStencilDesc;
		psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
		psoDesc.SampleMask = UINT_MAX;
		psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		psoDesc.NumRenderTargets = 1;
		psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
		psoDesc.SampleDesc.Count = 1;
		ThrowIfFailed(App::GetID3D12Device()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pipelineState)));
		NAME_D3D12_OBJECT(pipelineState);
		PipelineStatePool::AddPipelineState(key, pipelineState);
		return pipelineState;
	}

	bool StaticDrawUtil::FillMatrices(Mat4x4& world, Mat4x4& view, Mat4x4& projection,
		const std::shared_ptr<GameObject>& gameObject) {
		auto stage = gameObject->GetStage(false);
		if (!stage) {
			return false;
		}
		auto camera = gameObject->GetCamera();
		auto ptrTrans = gameObject->GetComponent<Transform>();
		//転置して書く
		world = ptrTrans->GetWorldMatrix();
		world.transpose();
		view = camera->GetViewMatrix();
		view.transpose();
		projection = camera->GetProjMatrix();
		projection.transpose();
		return true;
	}

	void StaticDrawUtil::SetDrawResources(ID3D12GraphicsCommandList* pCommandList,
		D3D12_GPU_VIRTUAL_ADDRESS constantBufferAddress,
		const std::shared_ptr<BaseTexture>& texture, bool wrap, bool shadowMap) {
		auto pBaseScene = BaseScene::Get();
		//ヒープの先頭の null SRV。影を受けないときの t0 と、画像が無いときの t1 に使う
		CD3DX12_GPU_DESCRIPTOR_HANDLE cbvSrvGpuNullHandle(
			pBaseScene->GetCbvSrvUavDescriptorHeap()->GetGPUDescriptorHandleForHeapStart());
		//t0(影の地図、または空)
		if (shadowMap) {
			auto depthGPUDsvs = pBaseScene->GetDepthSrvGpuHandles();
			pCommandList->SetGraphicsRootDescriptorTable(pBaseScene->GetGpuSlotID(L"t0"),
				depthGPUDsvs[SceneEnums::DepthGenPass::Shadow]);
		}
		else {
			pCommandList->SetGraphicsRootDescriptorTable(pBaseScene->GetGpuSlotID(L"t0"), cbvSrvGpuNullHandle);
		}
		//Sampler s0
		const std::wstring samplerName = wrap ? L"LinearWrap" : L"LinearClamp";
		UINT index = pBaseScene->GetSamplerIndex(samplerName);
		if (index == UINT_MAX) {
			throw BaseException(
				samplerName + L"サンプラーが見つかりません。",
				L"if (index == UINT_MAX)",
				L"StaticDrawUtil::SetDrawResources()"
			);
		}
		CD3DX12_GPU_DESCRIPTOR_HANDLE samplerHandle(
			pBaseScene->GetSamplerDescriptorHeap()->GetGPUDescriptorHandleForHeapStart(),
			index,
			pBaseScene->GetSamplerDescriptorHandleIncrementSize()
		);
		pCommandList->SetGraphicsRootDescriptorTable(pBaseScene->GetGpuSlotID(L"s0"), samplerHandle);
		//Sampler s1(比較用。既存の部品と同じく設定する)
		index = pBaseScene->GetSamplerIndex(L"ComparisonLinear");
		if (index == UINT_MAX) {
			throw BaseException(
				L"ComparisonLinearサンプラーが見つかりません。",
				L"if (index == UINT_MAX)",
				L"StaticDrawUtil::SetDrawResources()"
			);
		}
		CD3DX12_GPU_DESCRIPTOR_HANDLE samplerHandle2(
			pBaseScene->GetSamplerDescriptorHeap()->GetGPUDescriptorHandleForHeapStart(),
			index,
			pBaseScene->GetSamplerDescriptorHandleIncrementSize()
		);
		pCommandList->SetGraphicsRootDescriptorTable(pBaseScene->GetGpuSlotID(L"s1"), samplerHandle2);
		//t1(画像)。無いときは null SRV(シェーダーは読まない)
		if (texture) {
			CD3DX12_GPU_DESCRIPTOR_HANDLE srvHandle(
				pBaseScene->GetCbvSrvUavDescriptorHeap()->GetGPUDescriptorHandleForHeapStart(),
				texture->GetSrvIndex(),
				pBaseScene->GetCbvSrvUavDescriptorHandleIncrementSize()
			);
			pCommandList->SetGraphicsRootDescriptorTable(pBaseScene->GetGpuSlotID(L"t1"), srvHandle);
		}
		else {
			pCommandList->SetGraphicsRootDescriptorTable(pBaseScene->GetGpuSlotID(L"t1"), cbvSrvGpuNullHandle);
		}
		//Cbv
		pCommandList->SetGraphicsRootConstantBufferView(pBaseScene->GetGpuSlotID(L"b0"), constantBufferAddress);
	}

	//--------------------------------------------------------------------------------------
	///	光のある描画の定数
	//--------------------------------------------------------------------------------------
	namespace {
		//影のずれ(シャドウアクネ)を防ぐ値。単位は「影の地図の1画素が世界で何メートルか」の倍数
		//傾いた面ほど、深度の比べ方を甘くする(傾き)。光に斜めの面は、法線の向きに少しずらして比べる
		constexpr float ShadowConstantBiasTexels = 0.5f;
		constexpr float ShadowSlopeBiasTexels = 0.75f;
		constexpr float ShadowNormalOffsetTexels = 1.5f;
	}

	//--------------------------------------------------------------------------------------
	/*!
	@brief	法線をワールドに回す行列を作る。<br />
	ワールド行列の3x3の余因子行列(逆転置に行列式を掛けたもの)を、シェーダーで mul(法線, (float3x3)行列) と
	使える向き(転置)で返す。向きは逆転置と同じで、縮尺が縦横で違っていても正しい。
	縮尺が 0 の軸がある平らな板でも壊れず、反転した(縮尺が負の)物でも法線は外向きのまま
	*/
	//--------------------------------------------------------------------------------------
	static Mat4x4 MakeNormalMatrix(const Mat4x4& world) {
		const XMMATRIX m = world;
		const XMVECTOR cofactor0 = XMVector3Cross(m.r[1], m.r[2]);
		const XMVECTOR cofactor1 = XMVector3Cross(m.r[2], m.r[0]);
		const XMVECTOR cofactor2 = XMVector3Cross(m.r[0], m.r[1]);
		//行列式が負(反転している)ときは、向きを戻す
		const float determinant = XMVectorGetX(XMVector3Dot(cofactor0, m.r[0]));
		const float sign = determinant < 0.0f ? -1.0f : 1.0f;
		const XMMATRIX cofactor(cofactor0 * sign, cofactor1 * sign, cofactor2 * sign, XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f));
		return Mat4x4(XMMatrixTranspose(cofactor));
	}

	bool StaticLitUtil::FillConstant(StaticLitConstant& constant, const StaticDrawState& drawState,
		const StaticLitState& litState, const std::shared_ptr<GameObject>& gameObject, bool hasTexture) {
		constant = {};
		if (!StaticDrawUtil::FillMatrices(constant.world, constant.view, constant.projection, gameObject)) {
			return false;
		}
		auto camera = gameObject->GetCamera();
		auto lightSet = gameObject->GetLightSet();
		if (!lightSet) {
			return false;
		}
		auto ptrTrans = gameObject->GetComponent<Transform>();
		//法線用の行列(逆転置と同じ向きに回す)
		constant.worldInverseTranspose = MakeNormalMatrix(ptrTrans->GetWorldMatrix());
		//材質
		constant.diffuse = drawState.m_diffuse;
		constant.emissive = litState.m_emissive;
		constant.specular = Vec4(litState.m_specular.x, litState.m_specular.y, litState.m_specular.z,
			(std::max)(litState.m_specularPower, 1.0f));
		constant.uvTransform = drawState.GetUVTransform();
		//光は主の光1つ。影もこの光の向きで判定する
		const Light mainLight = lightSet->GetMainBaseLight();
		Vec3 lightDir = mainLight.m_directional;
		if (lightDir.lengthSqr() < 0.0001f) {
			lightDir = Vec3(0.0f, -1.0f, 0.0f);
		}
		lightDir.normalize();
		constant.lightDirection = Vec4(lightDir.x, lightDir.y, lightDir.z, 0.0f);
		constant.lightDiffuse = Col4(mainLight.m_diffuseColor.x, mainLight.m_diffuseColor.y, mainLight.m_diffuseColor.z, 1.0f);
		constant.lightSpecular = Col4(mainLight.m_specularColor.x, mainLight.m_specularColor.y, mainLight.m_specularColor.z, 1.0f);
		//環境光は空と地面の2色
		constant.ambientSky = lightSet->GetHemisphereSkyColor();
		constant.ambientGround = lightSet->GetHemisphereGroundColor();
		//霧(カメラからの距離)
		constant.fogColor = litState.m_fogColor;
		constant.fogParams = Vec4(litState.m_fogStart, litState.m_fogEnd, litState.m_fogEnabled ? 1.0f : 0.0f, 0.0f);
		const Vec3 eye = camera->GetEye();
		constant.eyePosition = Vec4(eye.x, eye.y, eye.z, 1.0f);
		//影。光の行列は Shadowmap の static の値から作る(Shadowmap::OnUpdateConstantBuffers と同じ作り方)
		const Vec3 lightAt = camera->GetAt();
		const Vec3 lightEye = lightAt + (-lightDir) * Shadowmap::GetLightHeight();
		const XMMATRIX lightView = XMMatrixLookAtLH(lightEye, lightAt, Vec3(0.0f, 1.0f, 0.0f));
		const XMMATRIX lightProj = XMMatrixOrthographicLH(Shadowmap::GetViewWidth(), Shadowmap::GetViewHeight(),
			Shadowmap::GetLightNear(), Shadowmap::GetLightFar());
		constant.lightViewProjection = Mat4x4(XMMatrixTranspose(XMMatrixMultiply(lightView, lightProj)));
		//影の地図は画面と同じ大きさ。1画素が世界で何メートルか
		const auto& viewport = BaseScene::Get()->GetViewport();
		const float texelMeters = (std::max)(Shadowmap::GetViewWidth() / viewport.Width,
			Shadowmap::GetViewHeight() / viewport.Height);
		const float lightRange = Shadowmap::GetLightFar() - Shadowmap::GetLightNear();
		constant.shadowParams = Vec4(texelMeters * ShadowConstantBiasTexels, texelMeters * ShadowSlopeBiasTexels,
			texelMeters * ShadowNormalOffsetTexels, 1.0f / (std::max)(lightRange, 0.001f));
		//フラグ
		constant.flags.x = hasTexture ? 1 : 0;
		constant.flags.y = litState.m_ownShadowActive ? 1 : 0;
		constant.flags.z = drawState.m_blendAdditive ? 1 : 0;
		return true;
	}

}
// end namespace basecross
