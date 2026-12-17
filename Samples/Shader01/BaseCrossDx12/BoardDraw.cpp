/*!
@file BoardDraw.cpp
@brief 板を自作のシェーダーで描く描画コンポーネント 実体
*/

#include "stdafx.h"
#include "BoardDraw.h"

namespace basecross
{
	// STEP1: シェーダーを読み込む仕組み。
	// 実際のシェーダーは、VSBoard.hlsl と PSBoard.hlsl をビルドしたときに media/Shaders にできる .cso ファイル。
	// 起動時でなく、最初に使うときに読み込まれる
	DECLARE_DX12SHADER(VSBoard)
	DECLARE_DX12SHADER(PSBoard)
	IMPLEMENT_DX12SHADER(VSBoard, App::GetShadersDir() + L"VSBoard.cso")
	IMPLEMENT_DX12SHADER(PSBoard, App::GetShadersDir() + L"PSBoard.cso")

	// パイプラインステートをプールに入れるときの名前
	const std::wstring BoardPipelineName = L"Board";
	// 定数バッファを渡すルートシグネチャのスロット(ルートシグネチャ "BaseCrossDefault" の b0)の名前
	const std::wstring ConstantBufferSlotName = L"b0";
	// STEP1: 板の色(赤・緑・青・不透明度)
	const Col4 BoardColor(0.25f, 0.55f, 0.90f, 1.0f);
	// STEP2: 色が揺れる速さ(ラジアン/秒)。sin は 2π(約 6.28)ラジアンで1周するので、π なら2秒で1周する
	constexpr float ColorSpeed = XM_PI;
	// STEP3: しまの数。板の幅(u が 0 から 1)に、2色1組のしまがいくつ入るか(組)
	constexpr float StripeCount = 4.0f;
	// STEP3: しまが流れる速さ(組/秒)。1秒に、この組数ぶんだけ模様が進む
	constexpr float StripeSpeed = 0.5f;
	// STEP3: しまのもう1色(赤・緑・青・不透明度)
	const Col4 AccentColor(1.0f, 0.85f, 0.30f, 1.0f);
	// STEP4: 環境光の強さ(0 から 1)。光が全く当たらない面でも、この割合の明るさは残る。
	// ライブラリのライトの環境光(GetAmbient)は使わず、この板で決める
	constexpr float AmbientStrength = 0.25f;
	// STEP5: 波の高さ(板の一辺を 1 とした割合)。板は一辺 2.5m なので、0.05 なら、波の山と谷の差が片側で約 0.13m
	constexpr float WaveAmplitude = 0.05f;
	// STEP5: 波の細かさ(板の一辺あたりのラジアン)。2π(約 6.28)で波が1個。横は 1.5 個、縦は 0.5 個入る
	constexpr float WaveNumberX = XM_2PI * 1.5f;
	constexpr float WaveNumberY = XM_2PI * 0.5f;
	// STEP5: 波が進む速さ(ラジアン/秒)。2π の 0.6 倍なので、約 1.7 秒で波1個ぶん進む
	constexpr float WaveSpeed = XM_2PI * 0.6f;

	// コンストラクタ
	BoardDraw::BoardDraw(const std::shared_ptr<GameObject>& gameObjectPtr) :
		Component(gameObjectPtr)
	{
	}

	// 初期化処理
	void BoardDraw::OnCreate()
	{
		CreateConstantBuffers();
		CreatePipelineState();
	}

	// STEP2: 更新処理。時間を進める
	void BoardDraw::OnUpdate(double elapsedTime)
	{
		// 経過時間は double なので、float に合わせて型変換して足す。
		// 足し続けた合計が、シェーダーの sin に渡す時間になる(フレームの速さが違っても、色が揺れる速さは同じ)
		m_time += static_cast<float>(elapsedTime);
	}

	// フレームごとの定数バッファを作る
	void BoardDraw::CreateConstantBuffers()
	{
		BaseScene* const scene = BaseScene::Get();
		ID3D12Device* const device = BaseDevice::GetBaseDevice()->GetD3D12Device();
		// GPU が前のフレームを描いている間に、CPU は次のフレームの値を書く。
		// 同じバッファを両方が触らないよう、フレームリソースごとに別のバッファを作る。
		// どのフレームリソースでも同じ番号になるので、最後に返った番号を覚えておけばよい
		for (const auto& frameResource : scene->GetFrameResources())
		{
			m_constantIndex = frameResource->AddBaseConstantBufferSet<BoardConstant>(device);
		}
	}

	// パイプラインステートを用意する
	void BoardDraw::CreatePipelineState()
	{
		// パイプラインステートは作るのに時間がかかり、同じ設定なら何枚の板でも共通に使える。
		// そこで、プールに名前で登録しておき、2つ目からは作らずに使い回す
		if (PipelineStatePool::GetPipelineState(BoardPipelineName))
		{
			return;
		}

		// STEP1: 板は裏からも見えるようにする。既定(D3D12_DEFAULT)では、裏を向いた面は描かれず、
		// 板を回り込むと消えて見える。面を片面だけ描く設定を、両面に変える
		CD3DX12_RASTERIZER_DESC rasterizerState(D3D12_DEFAULT);
		rasterizerState.CullMode = D3D12_CULL_MODE_NONE;

		D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
		// 頂点が持つ値の並び。メッシュの頂点(位置・法線・UV)と同じにする
		desc.InputLayout = { VertexPositionNormalTexture::GetVertexElement(), VertexPositionNormalTexture::GetNumElements() };
		desc.pRootSignature = RootSignaturePool::GetRootSignature(L"BaseCrossDefault").Get();
		// 頂点シェーダーとピクセルシェーダー。読み込んだ .cso の中身(バイト列)を渡す
		desc.VS = { VSBoard::GetPtr()->GetShaderComPtr()->GetBufferPointer(), VSBoard::GetPtr()->GetShaderComPtr()->GetBufferSize() };
		desc.PS = { PSBoard::GetPtr()->GetShaderComPtr()->GetBufferPointer(), PSBoard::GetPtr()->GetShaderComPtr()->GetBufferSize() };
		desc.RasterizerState = rasterizerState;
		// 半透明にしない(不透明)
		desc.BlendState = BlendState::GetOpaqueBlend();
		desc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
		desc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
		desc.SampleMask = UINT_MAX;
		desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		desc.NumRenderTargets = 1;
		desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
		desc.SampleDesc.Count = 1;

		ComPtr<ID3D12PipelineState> pipelineState;
		ThrowIfFailed(App::GetID3D12Device()->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pipelineState)));
		NAME_D3D12_OBJECT(pipelineState);
		PipelineStatePool::AddPipelineState(BoardPipelineName, pipelineState);
	}

	// 毎フレーム、シェーダーに渡す値を作る
	void BoardDraw::OnUpdateConstantBuffers()
	{
		// 持ち主の GameObject とカメラが無ければ、何もしない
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
		// STEP4: ステージのライトの組。ライトが無ければ、光の計算ができないので何もしない
		const std::shared_ptr<LightSet> lightSet = gameObject->GetLightSet();
		if (!lightSet)
		{
			return;
		}

		// 前のフレームの値を引きずらないよう、まず全部を初期値に戻す
		m_constant = BoardConstant();

		// STEP1: C++ の行列は、メモリに行ごとに並ぶ。HLSL の定数バッファは、既定では列ごとに並んでいると読む。
		// そのまま渡すと行と列が入れ替わった行列として読まれるので、渡す前に転置(行と列を入れ替える)しておく。
		// すると、シェーダーの mul(位置, 行列) が、DirectXMath の計算と同じになる
		Mat4x4 world = gameObject->GetComponent<Transform>()->GetWorldMatrix();
		world.transpose();
		Mat4x4 view = camera->GetViewMatrix();
		view.transpose();
		Mat4x4 projection = camera->GetProjMatrix();
		projection.transpose();
		m_constant.world = world;
		m_constant.view = view;
		m_constant.projection = projection;
		m_constant.baseColor = BoardColor;
		// STEP2: 時間と、色が揺れる速さ
		m_constant.time = m_time;
		m_constant.colorSpeed = ColorSpeed;
		// STEP3: しまの数と速さ、もう1色
		m_constant.stripeCount = StripeCount;
		m_constant.stripeSpeed = StripeSpeed;
		m_constant.accentColor = AccentColor;

		// STEP4: ライトは3つあるが、使うのは主役(メイン)の1つだけ。その向きと色を渡す
		const Light light = lightSet->GetLight(lightSet->GetMainIndex());
		m_constant.lightDirection = light.m_directional;
		m_constant.ambient = AmbientStrength;
		m_constant.lightColor = light.m_diffuseColor;

		// STEP5: 波の高さ・細かさ・速さ
		m_constant.waveAmplitude = WaveAmplitude;
		m_constant.waveNumberX = WaveNumberX;
		m_constant.waveNumberY = WaveNumberY;
		m_constant.waveSpeed = WaveSpeed;
	}

	// 作った値を、GPU から読める定数バッファへ書き込む
	void BoardDraw::OnCommitConstantBuffers()
	{
		// 今のフレームで使うバッファへ、バイト列をそのままコピーする
		const auto currentFrameResource = BaseScene::Get()->GetCurrentFrameResource();
		memcpy(currentFrameResource->m_baseConstantBufferSetVec[m_constantIndex].m_pBaseConstantBufferWO, &m_constant, sizeof(m_constant));
	}

	// 描画する
	void BoardDraw::OnSceneDraw(ID3D12GraphicsCommandList* pCommandList)
	{
		// メッシュが指定されていなければ、描くものが無い
		const std::shared_ptr<BaseMesh> mesh = GetBaseMesh();
		if (!mesh)
		{
			return;
		}

		BaseScene* const scene = BaseScene::Get();
		const auto currentFrameResource = scene->GetCurrentFrameResource();

		// どのシェーダーで描くかを決める(ルートシグネチャは、描画の前に Scene が設定済み)
		const ComPtr<ID3D12PipelineState> pipelineState = PipelineStatePool::GetPipelineState(BoardPipelineName, true);
		pCommandList->SetPipelineState(pipelineState.Get());

		// 定数バッファをシェーダーの b0 につなぐ。テクスチャとサンプラーは使わない
		pCommandList->SetGraphicsRootConstantBufferView(scene->GetGpuSlotID(ConstantBufferSlotName),
			currentFrameResource->m_baseConstantBufferSetVec[m_constantIndex].m_baseConstantBuffer->GetGPUVirtualAddress());

		// 三角形のリストとして、メッシュの頂点とインデックスで描く
		pCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		pCommandList->IASetVertexBuffers(0, 1, &mesh->GetVertexBufferView());
		pCommandList->IASetIndexBuffer(&mesh->GetIndexBufferView());
		pCommandList->DrawIndexedInstanced(mesh->GetNumIndices(), 1, 0, 0, 0);
	}

}
// end namespace basecross
