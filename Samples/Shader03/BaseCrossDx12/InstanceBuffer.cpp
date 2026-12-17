/*!
@file InstanceBuffer.cpp
@brief 箱ごとのデータ(インスタンスのデータ)を入れる、GPU のバッファ(StructuredBuffer)を作って持つクラス 実体
*/

#include "stdafx.h"
#include "InstanceBuffer.h"
// std::memcpy を使う
#include <cstring>

namespace basecross
{
	// STEP1: 今のフレームリソースの番号を返す
	size_t InstanceBuffer::GetCurrentFrameIndex()
	{
		BaseScene* const scene = BaseScene::Get();
		const auto currentFrameResource = scene->GetCurrentFrameResource();
		const auto& frameResources = scene->GetFrameResources();
		for (size_t index = 0; index < frameResources.size(); ++index)
		{
			if (frameResources[index].get() == currentFrameResource)
			{
				return index;
			}
		}
		throw BaseException(
			L"今のフレームリソースが見つかりません。",
			L"if (frameResources[index].get() == currentFrameResource)",
			L"InstanceBuffer::GetCurrentFrameIndex()"
		);
	}

	// STEP1: バッファ全体を見る SRV を作る
	UINT InstanceBuffer::CreateSrv(ID3D12Resource* resource) const
	{
		BaseScene* const scene = BaseScene::Get();
		// ディスクリプタヒープの空きの番号を1つもらう。テクスチャを登録するときも、同じ関数で番号をもらっている
		const UINT srvIndex = scene->GetSrvNextIndex();

		D3D12_SHADER_RESOURCE_VIEW_DESC desc = {};
		// StructuredBuffer は、画素の形式(Format)ではなく、要素の大きさ(StructureByteStride)で読む。形式は UNKNOWN にする
		desc.Format = DXGI_FORMAT_UNKNOWN;
		desc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
		desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		desc.Buffer.FirstElement = 0;
		desc.Buffer.NumElements = m_count;
		desc.Buffer.StructureByteStride = m_elementSize;
		desc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;

		// 番号の位置(ヒープの先頭から、番号 x 1つぶんの大きさ進んだ所)に、SRV を書き込む
		const CD3DX12_CPU_DESCRIPTOR_HANDLE handle(
			scene->GetCbvSrvUavDescriptorHeap()->GetCPUDescriptorHandleForHeapStart(),
			srvIndex,
			scene->GetCbvSrvUavDescriptorHandleIncrementSize());
		App::GetID3D12Device()->CreateShaderResourceView(resource, &desc, handle);
		return srvIndex;
	}

	// STEP1: 最初に1度だけ書く、GPU の専用のメモリのバッファを作る
	std::shared_ptr<InstanceBuffer> InstanceBuffer::CreateStaticBuffer(UINT elementSize, UINT count, const void* data)
	{
		if (elementSize == 0 || count == 0 || data == nullptr)
		{
			throw BaseException(
				L"要素の大きさと数は 1 以上にして、中身を渡してください。",
				L"if (elementSize == 0 || count == 0 || data == nullptr)",
				L"InstanceBuffer::CreateStatic()"
			);
		}
		const std::shared_ptr<InstanceBuffer> buffer = std::make_shared<InstanceBuffer>();
		buffer->m_elementSize = elementSize;
		buffer->m_count = count;

		ID3D12Device* const device = BaseDevice::GetBaseDevice()->GetD3D12Device();
		const UINT64 bufferSize = static_cast<UINT64>(elementSize) * count;
		const CD3DX12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(bufferSize);

		// GPU の専用のメモリ(既定のヒープ)に、読むためのバッファを作る。最初の状態は「コピーの書き込み先」
		const CD3DX12_HEAP_PROPERTIES defaultHeap(D3D12_HEAP_TYPE_DEFAULT);
		ComPtr<ID3D12Resource> gpuBuffer;
		ThrowIfFailed(device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc,
			D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&gpuBuffer)));
		NAME_D3D12_OBJECT(gpuBuffer);

		// 既定のヒープは、CPU から直接書けない。そこで、CPU が書けるアップロードヒープに中身を置き、GPU にコピーさせる。
		// コピーは、命令をコマンドリストに積んでおくだけで、GPU が実行するのは後になる。それまでアップロード用のバッファが消えないよう、メンバ変数に持つ
		const CD3DX12_HEAP_PROPERTIES uploadHeap(D3D12_HEAP_TYPE_UPLOAD);
		ThrowIfFailed(device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc,
			D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer->m_uploadBuffer)));
		NAME_D3D12_OBJECT(buffer->m_uploadBuffer);

		D3D12_SUBRESOURCE_DATA subresource = {};
		subresource.pData = data;
		subresource.RowPitch = static_cast<LONG_PTR>(bufferSize);
		subresource.SlicePitch = subresource.RowPitch;
		UpdateSubresources<1>(BaseScene::Get()->m_pTgtCommandList, gpuBuffer.Get(), buffer->m_uploadBuffer.Get(), 0, 0, 1, &subresource);

		buffer->m_srvIndices.push_back(buffer->CreateSrv(gpuBuffer.Get()));
		buffer->m_buffers.push_back(gpuBuffer);
		return buffer;
	}

	// STEP6: フレームの数だけ、CPU から直接書けるバッファを作る
	std::shared_ptr<InstanceBuffer> InstanceBuffer::CreateDynamicBuffer(UINT elementSize, UINT count, const void* data)
	{
		if (elementSize == 0 || count == 0 || data == nullptr)
		{
			throw BaseException(
				L"要素の大きさと数は 1 以上にして、中身を渡してください。",
				L"if (elementSize == 0 || count == 0 || data == nullptr)",
				L"InstanceBuffer::CreateDynamic()"
			);
		}
		const std::shared_ptr<InstanceBuffer> buffer = std::make_shared<InstanceBuffer>();
		buffer->m_elementSize = elementSize;
		buffer->m_count = count;

		ID3D12Device* const device = BaseDevice::GetBaseDevice()->GetD3D12Device();
		const size_t bufferSize = static_cast<size_t>(elementSize) * count;
		const CD3DX12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(bufferSize);
		const CD3DX12_HEAP_PROPERTIES uploadHeap(D3D12_HEAP_TYPE_UPLOAD);
		// CPU からは書くだけで、読まない。読む範囲を 0 にして Map する(定数バッファと同じ)
		const CD3DX12_RANGE readRange(0, 0);

		for (UINT frame = 0; frame < BaseDevice::FrameCount; ++frame)
		{
			ComPtr<ID3D12Resource> frameBuffer;
			ThrowIfFailed(device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc,
				D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&frameBuffer)));
			NAME_D3D12_OBJECT(frameBuffer);
			// Map したまま持ち続けてよい(毎フレーム Map と Unmap を繰り返さなくて済む)
			uint8_t* mapped = nullptr;
			ThrowIfFailed(frameBuffer->Map(0, &readRange, reinterpret_cast<void**>(&mapped)));
			memcpy(mapped, data, bufferSize);

			buffer->m_srvIndices.push_back(buffer->CreateSrv(frameBuffer.Get()));
			buffer->m_mapped.push_back(mapped);
			buffer->m_buffers.push_back(frameBuffer);
			// 作った直後は、どのフレームのバッファも、最新の中身(版 1)が入っている
			buffer->m_bufferVersions.push_back(buffer->m_latestVersion);
		}
		buffer->m_latest.resize(bufferSize);
		memcpy(buffer->m_latest.data(), data, bufferSize);
		return buffer;
	}

	// STEP6: 新しい中身を覚える
	void InstanceBuffer::SetRawData(UINT elementSize, UINT count, const void* data)
	{
		if (m_mapped.empty())
		{
			throw BaseException(
				L"書き換えられるのは、CreateDynamic で作ったバッファだけです。",
				L"if (m_mapped.empty())",
				L"InstanceBuffer::SetData()"
			);
		}
		if (elementSize != m_elementSize || count != m_count)
		{
			throw BaseException(
				L"要素の大きさか数が、作ったときと違います。",
				L"if (elementSize != m_elementSize || count != m_count)",
				L"InstanceBuffer::SetData()"
			);
		}
		memcpy(m_latest.data(), data, m_latest.size());
		// 中身が変わったので、版を進める。フレームごとのバッファは、次に使うときに、最新へそろえる
		++m_latestVersion;
	}

	// STEP1: 今のフレームで読む SRV の番号を返す
	UINT InstanceBuffer::GetSrvIndex()
	{
		// STEP6: 動的なバッファは、今のフレームのバッファが古ければ、最新の中身を書く。
		// 今のフレームのバッファは、このフレームの前の描画を GPU が終えるまで待ったあとのものなので、GPU が読んでいる最中のバッファには書かない。
		// ほかのフレームのバッファには触らない
		const size_t slot = GetCurrentFrameIndex() % m_srvIndices.size();
		if (!m_mapped.empty() && m_bufferVersions[slot] != m_latestVersion)
		{
			memcpy(m_mapped[slot], m_latest.data(), m_latest.size());
			m_bufferVersions[slot] = m_latestVersion;
		}
		return m_srvIndices[slot];
	}

}
// end namespace basecross
