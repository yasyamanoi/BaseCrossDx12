//*********************************************************
//
// Copyright (c) Microsoft. All rights reserved.
// This code is licensed under the MIT License (MIT).
// THIS CODE IS PROVIDED *AS IS* WITHOUT WARRANTY OF
// ANY KIND, EITHER EXPRESS OR IMPLIED, INCLUDING ANY
// IMPLIED WARRANTIES OF FITNESS FOR A PARTICULAR
// PURPOSE, MERCHANTABILITY, OR NON-INFRINGEMENT.
//
//*********************************************************

/*!
@file FrameResource.cpp
@brief フレームクラス　実体
@copyright WiZ Tamura Hiroki,Yamanoi Yasushi MIT License (MIT).
 MIT License URL: https://opensource.org/license/mit
*/

#include "stdafx.h"

namespace basecross {


	using namespace SceneEnums;

	ConstantBufferAllocator::ConstantBufferAllocator(ID3D12Device* pDevice) :
		m_device(pDevice)
	{
		AddPage(PageSize);
	}

	void ConstantBufferAllocator::AddPage(size_t size)
	{
		Page page;
		page.size = size;
		const CD3DX12_HEAP_PROPERTIES heap(D3D12_HEAP_TYPE_UPLOAD);
		const CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);
		ThrowIfFailed(m_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
			D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&page.buffer)));
		NAME_D3D12_OBJECT(page.buffer);
		const CD3DX12_RANGE readRange(0, 0);
		ThrowIfFailed(page.buffer->Map(0, &readRange, reinterpret_cast<void**>(&page.mapped)));
		m_pages.push_back(page);
	}

	D3D12_GPU_VIRTUAL_ADDRESS ConstantBufferAllocator::Write(const void* pData, size_t size)
	{
		const size_t alignedSize = CalculateConstantBufferByteSize(static_cast<UINT>(size));
		//入る所まで、次のバッファへ進む
		while (m_pageIndex < m_pages.size() && m_offset + alignedSize > m_pages[m_pageIndex].size) {
			++m_pageIndex;
			m_offset = 0;
		}
		if (m_pageIndex == m_pages.size()) {
			AddPage((std::max)(PageSize, alignedSize));
		}
		const Page& page = m_pages[m_pageIndex];
		memcpy(page.mapped + m_offset, pData, size);
		const D3D12_GPU_VIRTUAL_ADDRESS address = page.buffer->GetGPUVirtualAddress() + m_offset;
		m_offset += alignedSize;
		m_usedBytes += alignedSize;
		return address;
	}

	FrameResource::FrameResource(ID3D12Device* pDevice, ID3D12CommandQueue* pCommandQueue) :
		m_constantAllocator(pDevice)
	{
		ThrowIfFailed(pDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_commandAllocator)));
		NAME_D3D12_OBJECT(m_commandAllocator);

		// Create command list allocators for worker threads. One per open command list.
		ThrowIfFailed(pDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_contextCommandAllocator)));
		NAME_D3D12_OBJECT(m_contextCommandAllocator);

	}

	FrameResource::~FrameResource()
	{
	}

	void FrameResource::InitFrame()
	{
		// Reset the main thread command allocator.
		m_commandAllocator->Reset();
		// Reset the worker command allocators.
		ThrowIfFailed(m_contextCommandAllocator->Reset());
	}

}
// end namespace basecross

