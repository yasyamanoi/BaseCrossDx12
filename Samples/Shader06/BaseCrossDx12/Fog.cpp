/*!
@file Fog.cpp
@brief 描き終わった画面に重ねる霧 実体
*/

#include "stdafx.h"
#include "Fog.h"
#include "ShaderCache.h"
// テクスチャとシェーダーのキー
#include "ResourceKeys.h"
// STEP5: 半透明の物の描画コンポーネント
#include "PNTShaderDraw.h"
// STEP6: 床の高さ(FloorSetting::TopY)
#include "StageSettings.h"
// STEP7: 迷路の地図の位置と大きさ(低い霧の範囲)
#include "MazeMap.h"
// STEP7: マス1つの大きさ(MazeSetting::CellSize)
#include "MazeSettings.h"
// STEP9: std::min を使う
#include <algorithm>

namespace basecross
{
	// STEP1: パイプラインステートをプールに入れるときの名前
	const std::wstring FogPipelineName = L"Fog";

	// STEP3: 霧の色と濃さ。濃さは「1m 進むごとに、光がどれだけ減るか」で、大きいほど近くで見えなくなる
	// 色は、朝のもやらしい、少し青みのある白。明るい色は暗い色より目立つので、濃さは控えめにする
	const XMFLOAT3 FogColor(0.80f, 0.84f, 0.90f);
	// 遠くの霧の濃さと、かかり始める距離(m)。騎士はカメラから約 9m にいるので、その先から始める
	constexpr float FarFogDensity = 0.040f;
	constexpr float FarFogStart = 9.0f;
	// STEP6: 低い霧の濃さと、上の高さ(m)。迷路の壁(2m)の半分より少し上にして、壁の足元が沈むように見せる
	constexpr float LowFogDensity = 0.55f;
	constexpr float LowFogTopY = 1.1f;

	// STEP8: 霧が流れる速さ(m/秒。x と z)と、ノイズの画像1枚ぶんの一辺(m)
	const XMFLOAT2 FogWindVelocity(0.35f, 0.2f);
	constexpr float FogNoiseSize = 10.0f;

	// STEP9: 騎士の足元を晴らす半径(m)と強さ。詠唱の魔法陣(一辺 3m。角は中心から約 2.1m)が見える広さにする
	constexpr float FollowClearingRadius = 2.8f;
	constexpr float FollowClearingStrength = 0.85f;
	// STEP9: 詠唱中の範囲を晴らす強さと、晴れる・戻るのにかける時間(秒)
	constexpr float CastClearingStrength = 0.85f;
	constexpr float CastClearingFadeSeconds = 0.4f;
	// 晴れる場所は、範囲の外まで少し広げる(m)。縁はなめらかに薄くなるので、そのぶんを足して、範囲の端まで見えるようにする
	constexpr float CastClearingMargin = 1.0f;

	// STEP9: 爆発や魔法で晴れる場所が、広がりきるまでの時間(秒)
	constexpr float ClearingSpreadSeconds = 0.2f;
	// 広がる前の半径の、広がりきった半径に対する割合。0 から広げると、爆発した瞬間の足元に霧が残って見える
	constexpr float ClearingStartRadiusRate = 0.4f;
	// 全体の時間のうち、後ろのこの割合を使って戻す
	constexpr float ClearingReturnRate = 0.6f;

	namespace
	{
		// STEP9: バッファの中身に、晴れる場所を1つ足す。水平の距離で調べるので、中心は x と z だけを渡す
		void AppendClearingData(FogData& data, const Vec3& center, float radius, float strength)
		{
			data.clearings[data.clearingCount] = { XMFLOAT2(center.x, center.z), radius, strength };
			++data.clearingCount;
		}
	}

	// コンストラクタ
	Fog::Fog(const std::shared_ptr<Stage>& stage, const std::vector<std::shared_ptr<GameObject>>& transparentObjects) :
		GameObjectEx(stage),
		m_transparentObjects(transparentObjects.begin(), transparentObjects.end())
	{
	}

	// STEP1: 初期化処理
	void Fog::OnCreate()
	{
		// 毎フレーム書き換えるので、動的なバッファにする
		m_buffer = InstanceBuffer::CreateDynamic(m_data);
		CreatePipelineState();
		SetupTransparentDraw();
	}

	// STEP1: 毎フレームの更新。STEP8: 時計を進める。STEP9: 晴れる場所も進める
	void Fog::OnUpdate(double delta)
	{
		const float deltaSeconds = ToSeconds(delta);
		m_time += deltaSeconds;

		for (EffectClearing& clearing : m_effectClearings)
		{
			clearing.ageSeconds += deltaSeconds;
		}
		UpdateCastClearing(deltaSeconds);
	}

	// STEP1: 画面全体を描くパイプラインステートを作る
	void Fog::CreatePipelineState()
	{
		m_pipelineState = PipelineStatePool::GetPipelineState(FogPipelineName);
		if (m_pipelineState)
		{
			return;
		}
		const ComPtr<ID3DBlob>& vertexShader = ShaderCache::Get(ShaderFile::VSFullScreen);
		const ComPtr<ID3DBlob>& pixelShader = ShaderCache::Get(ShaderFile::PSFog);

		D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
		// 頂点バッファを使わないので、入力の並び(InputLayout)は空のまま
		desc.pRootSignature = RootSignaturePool::GetRootSignature(L"BaseCrossDefault", true).Get();
		desc.VS = { vertexShader->GetBufferPointer(), vertexShader->GetBufferSize() };
		desc.PS = { pixelShader->GetBufferPointer(), pixelShader->GetBufferSize() };
		desc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
		desc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
		// 今の画面の色に、霧の色を不透明度で混ぜる。シェーダーは、色に不透明度を掛けてから返す
		desc.BlendState = BlendState::GetAlphaBlend();
		// 深度は、シェーダーが画像として読む。同じ深度を、描くときの比べにも使うことはできないので、深度は使わない
		desc.DepthStencilState.DepthEnable = FALSE;
		desc.DepthStencilState.StencilEnable = FALSE;
		desc.DSVFormat = DXGI_FORMAT_UNKNOWN;
		desc.SampleMask = UINT_MAX;
		desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		desc.NumRenderTargets = 1;
		desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
		desc.SampleDesc.Count = 1;

		ThrowIfFailed(App::GetID3D12Device()->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&m_pipelineState)));
		NAME_D3D12_OBJECT(m_pipelineState);
		PipelineStatePool::AddPipelineState(FogPipelineName, m_pipelineState);
	}

	// STEP1: 画面全体に霧を重ねる
	void Fog::Draw(ID3D12GraphicsCommandList* pCommandList) const
	{
		if (m_mode == FogMode::Off)
		{
			return;
		}
		BaseScene* const scene = BaseScene::Get();

		// このコマンドリストは、物を描くパスとは別なので、設定は引き継がれていない。使う物を全部設定する
		pCommandList->SetGraphicsRootSignature(RootSignaturePool::GetRootSignature(L"BaseCrossDefault", true).Get());
		pCommandList->RSSetViewports(1, &scene->GetViewport());
		pCommandList->RSSetScissorRects(1, &scene->GetScissorRect());
		pCommandList->SetPipelineState(m_pipelineState.Get());

		const CD3DX12_GPU_DESCRIPTOR_HANDLE heapStart(scene->GetCbvSrvUavDescriptorHeap()->GetGPUDescriptorHandleForHeapStart());
		const UINT increment = scene->GetCbvSrvUavDescriptorHandleIncrementSize();
		// t0: 深度。ウィンドウの大きさが変わると中身が作り直されるので、毎回ここで聞く
		pCommandList->SetGraphicsRootDescriptorTable(scene->GetGpuSlotID(L"t0"),
			scene->GetDepthSrvGpuHandles()[SceneEnums::DepthGenPass::Scene]);
		// t1: ノイズの画像
		pCommandList->SetGraphicsRootDescriptorTable(scene->GetGpuSlotID(L"t1"),
			CD3DX12_GPU_DESCRIPTOR_HANDLE(heapStart, scene->GetTexture(TextureKey::Noise)->GetSrvIndex(), increment));
		// t4: 霧の値
		pCommandList->SetGraphicsRootDescriptorTable(scene->GetGpuSlotID(L"t4"),
			CD3DX12_GPU_DESCRIPTOR_HANDLE(heapStart, m_buffer->GetSrvIndex(), increment));
		// s0: ノイズを繰り返して読むサンプラー
		pCommandList->SetGraphicsRootDescriptorTable(scene->GetGpuSlotID(L"s0"),
			CD3DX12_GPU_DESCRIPTOR_HANDLE(scene->GetSamplerDescriptorHeap()->GetGPUDescriptorHandleForHeapStart(),
				scene->GetSamplerIndex(L"LinearWrap"), scene->GetSamplerDescriptorHandleIncrementSize()));

		// 頂点バッファは使わない。頂点シェーダーが、番号(0~2)から三角形の角を決める
		pCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		pCommandList->DrawInstanced(3, 1, 0, 0);
	}

	// STEP2: 霧の値を作る
	void Fog::OnUpdateConstantBuffers()
	{
		const std::shared_ptr<Camera> camera = GetStage()->GetCamera();
		FogData& data = m_data[0];

		// STEP2: 画面の位置と深度から、ワールドの位置に戻す行列。描くときと同じビューと射影から、逆行列を作る。
		// ほかの定数と同じく、転置して渡す
		const XMMATRIX viewProjection = XMMatrixMultiply(XMMATRIX(camera->GetViewMatrix()), XMMATRIX(camera->GetProjMatrix()));
		XMStoreFloat4x4(&data.inverseViewProjection, XMMatrixTranspose(XMMatrixInverse(nullptr, viewProjection)));
		// STEP3: カメラの位置と、霧の色と、遠くの霧
		data.cameraPosition = camera->GetEye();
		data.color = FogColor;
		// 使わない霧は、濃さを 0 にする。半透明の物のシェーダーも同じ値を読むので、同じように切り替わる
		const bool useFar = m_mode == FogMode::Both || m_mode == FogMode::FarOnly;
		const bool useLow = m_mode == FogMode::Both || m_mode == FogMode::LowOnly;
		data.farDensity = useFar ? FarFogDensity : 0.0f;
		data.farStart = FarFogStart;
		// STEP6: 低い霧
		data.lowDensity = useLow ? LowFogDensity : 0.0f;
		data.lowTopY = LowFogTopY;
		data.lowBottomY = FloorSetting::TopY;
		// STEP7: 低い霧は、迷路の地図がある範囲だけにする。地図の角の位置と、マスの数から求める
		data.lowMinXZ = XMFLOAT2(MazeMap::OriginX, MazeMap::OriginZ);
		data.lowMaxXZ = XMFLOAT2(
			MazeMap::OriginX + static_cast<float>(MazeMap::Columns) * MazeSetting::CellSize,
			MazeMap::OriginZ + static_cast<float>(MazeMap::Rows) * MazeSetting::CellSize);
		// STEP8: 霧を流すための値
		data.time = m_time;
		data.windVelocity = FogWindVelocity;
		data.noiseSize = FogNoiseSize;
		WriteClearings(data);

		m_buffer->SetData(m_data);
	}

	// STEP3: 霧の種類を次へ
	void Fog::ToggleMode()
	{
		switch (m_mode)
		{
		case FogMode::Both:
			m_mode = FogMode::FarOnly;
			break;
		case FogMode::FarOnly:
			m_mode = FogMode::LowOnly;
			break;
		case FogMode::LowOnly:
			m_mode = FogMode::Off;
			break;
		case FogMode::Off:
			m_mode = FogMode::Both;
			break;
		}
	}

	// STEP3: 今の霧の種類の名前
	std::wstring Fog::GetModeName() const
	{
		switch (m_mode)
		{
		case FogMode::Both:
			return L"far + low";
		case FogMode::FarOnly:
			return L"far";
		case FogMode::LowOnly:
			return L"low";
		}
		return L"off";
	}

	// STEP5: 半透明の物に、霧の値を渡す
	void Fog::SetupTransparentDraw() const
	{
		for (const std::weak_ptr<GameObject>& weakObject : m_transparentObjects)
		{
			const std::shared_ptr<GameObject> object = weakObject.lock();
			if (!object)
			{
				continue;
			}
			const auto draw = object->GetComponent<PNTShaderDraw>();
			// 霧の値は t4(INCFog.hlsli の番号と合わせる)
			draw->SetBuffer(4, m_buffer);
			// STEP8: ノイズの画像は t1
			draw->SetTexture(1, TextureKey::Noise);
		}
	}

	// STEP9: 晴れる場所を1つ足す
	void Fog::AddClearing(const Vec3& center, float radius, float strength, float seconds)
	{
		// 最大数を超えたら、一番古い場所を上書きする
		EffectClearing& clearing = m_effectClearings[m_nextClearingIndex];
		m_nextClearingIndex = (m_nextClearingIndex + 1) % m_effectClearings.size();
		clearing = { center, radius, strength, seconds, 0.0f };
	}

	// STEP9: 騎士の足元を覚える
	void Fog::SetFollow(const Vec3& position)
	{
		m_followPosition = position;
	}

	// STEP9: 詠唱中の範囲を覚える
	void Fog::SetCastClearing(const SpellArea& area)
	{
		// 扇のときは中心が騎士なので、騎士のまわりを丸く晴らす
		m_castCenter = area.center;
		m_castRadius = area.radius + CastClearingMargin;
		m_isCasting = true;
	}

	// STEP9: 晴れる場所を書く。シェーダーは、中心・半径・強さを読むだけにする
	void Fog::WriteClearings(FogData& data) const
	{
		data.clearingCount = 0;
		AppendClearingData(data, m_followPosition, FollowClearingRadius, FollowClearingStrength);
		if (m_castStrength > 0.0f)
		{
			AppendClearingData(data, m_castCenter, m_castRadius, m_castStrength);
		}
		for (const EffectClearing& clearing : m_effectClearings)
		{
			if (clearing.ageSeconds >= clearing.seconds)
			{
				continue;
			}
			// すぐに広がる
			const float spread = (std::min)(clearing.ageSeconds / ClearingSpreadSeconds, 1.0f);
			const float radius = clearing.radius * (ClearingStartRadiusRate + (1.0f - ClearingStartRadiusRate) * spread);
			// 残りの時間が少なくなったら、弱くしていく
			const float remaining = (clearing.seconds - clearing.ageSeconds) / (clearing.seconds * ClearingReturnRate);
			AppendClearingData(data, clearing.center, radius, clearing.strength * (std::min)(remaining, 1.0f));
		}
	}

	// STEP9: 詠唱中の範囲の強さを進める
	void Fog::UpdateCastClearing(float deltaSeconds)
	{
		// 急に変わらないよう、1秒あたりの変化の量を決めて、目標へ近づける
		const float step = CastClearingStrength * deltaSeconds / CastClearingFadeSeconds;
		if (m_isCasting)
		{
			m_castStrength = (std::min)(m_castStrength + step, CastClearingStrength);
		}
		else
		{
			m_castStrength = (std::max)(m_castStrength - step, 0.0f);
		}
		// このオブジェクトは Player より後に更新されるので、次のフレームの Player が呼ぶまで false にしておける
		m_isCasting = false;
	}

}
// end namespace basecross
