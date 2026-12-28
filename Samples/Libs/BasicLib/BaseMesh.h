/*!
@file BaseMesh.h
@brief メッシュクラス
@copyright Copyright (c) 2022 WiZ Tamura Hiroki,Yamanoi Yasushi.
 MIT License URL: https://opensource.org/license/mit
*/

#pragma once
#include "stdafx.h"

namespace basecross {

#define INVALID_MATERIAL 0xFFFFFFFF


#define ASSIMP_LOAD_FLAGS (aiProcess_JoinIdenticalVertices |    \
                           aiProcess_Triangulate |              \
                           aiProcess_GenSmoothNormals |         \
                           aiProcess_LimitBoneWeights |         \
                           aiProcess_SplitLargeMeshes |         \
                           aiProcess_ImproveCacheLocality |     \
                           aiProcess_RemoveRedundantMaterials | \
                           aiProcess_FindDegenerates |          \
                           aiProcess_FindInvalidData |          \
                           aiProcess_GenUVCoords |              \
                           aiProcess_CalcTangentSpace)

#define MAX_NUM_BONES_PER_VERTEX 4
#define MAX_BONES (200)

	struct BasicMeshEntry {
		BasicMeshEntry()
		{
			NumIndices = 0;
			BaseVertex = 0;
			BaseIndex = 0;
			MaterialIndex = INVALID_MATERIAL;
		}

		uint32_t NumIndices;
		uint32_t BaseVertex;
		uint32_t BaseIndex;
		uint32_t MaterialIndex;
	};

	struct Vertex {
		Vec3 Position;
		Vec2 TexCoords;
		Vec3 Normal;
	};

	struct NodeInfo {

		NodeInfo() {}

		NodeInfo(const aiNode* n) { pNode = n; }

		const aiNode* pNode = NULL;
		bool isRequired = false;
	};


	struct VertexBoneData
	{
		uint32_t BoneIDs[MAX_NUM_BONES_PER_VERTEX] = { 0 };
		float Weights[MAX_NUM_BONES_PER_VERTEX] = { 0.0f };
		int index = 0;  // slot for the next update

		VertexBoneData()
		{
		}

		void AddBoneData(uint32_t BoneID, float Weight)
		{
			for (int i = 0; i < index; i++) {
				if (BoneIDs[i] == BoneID) {
					//  printf("bone %d already found at index %d old weight %f new weight %f\n", BoneID, i, Weights[i], Weight);
					return;
				}
			}
			if (Weight == 0.0f) {
				return;
			}
			// printf("Adding bone %d weight %f at index %i\n", BoneID, Weight, index);

			if (index == MAX_NUM_BONES_PER_VERTEX) {
				return;
				assert(0);
			}

			BoneIDs[index] = BoneID;
			Weights[index] = Weight;

			index++;
		}
	};


	struct SkinnedVertex {
		Vec3 Position;
		Vec2 TexCoords;
		Vec3 Normal;
		VertexBoneData Bones;
	};

	struct BoneInfo
	{
		Mat4x4 OffsetMatrix;
		Mat4x4 FinalTransformation;

		BoneInfo(const Mat4x4& Offset)
		{
			OffsetMatrix = Offset;
			FinalTransformation.identity();
		}
	};

	struct LocalTransform {
		aiVector3D Scaling;
		aiQuaternion Rotation;
		aiVector3D Translation;
	};

	struct SkinningMeshSet {
		std::vector<VertexPositionNormalTextureSkinning> vertices;
		std::vector<uint32_t> indices;
	};


	//--------------------------------------------------------------------------------------
	///	Assimpローダー
	//--------------------------------------------------------------------------------------
	struct BaseAssimp {
		BaseAssimp(const std::string& modelFile);
		~BaseAssimp() {}

		std::string m_ModelFile;

		Assimp::Importer m_importer;
		const aiScene* m_pScene;

		std::vector<BoneInfo> m_BoneInfo;
		std::map<std::string, NodeInfo> m_requiredNodeMap;
		std::vector<SkinnedVertex> m_SkinnedVertices;

		std::vector<std::vector<SkinnedVertex>> m_AllSkinnedVertices;


		std::vector<BasicMeshEntry> m_Meshes;
		std::vector<Vertex> m_Vertices;
		std::vector<uint32_t> m_Indices;

		std::vector<std::vector<uint32_t>> m_AllIndices;

		std::map<std::string, uint32_t> m_BoneNameToIndexMap;

		void MarkRequiredNodesForBone(const aiBone* pBone);
		int GetBoneId(const aiBone* pBone);
		void LoadSingleBone(uint32_t MeshIndex, const aiBone* pBone, std::vector<SkinnedVertex>& SkinnedVertices, int BaseVertex);
		void LoadMeshBones(uint32_t MeshIndex, const aiMesh* paiMesh, std::vector<SkinnedVertex>& SkinnedVertices, int BaseVertex);
		//シングルメッシュ用
		bool InitSingleScene(UINT meshIndex,std::vector<VertexPositionNormalTextureSkinning>& vertices,
				std::vector<uint32_t>& indices);

		//マルチメッシュ用
		bool InitMultiScene(std::vector <SkinningMeshSet>& meshSetVec);


		void CountVerticesAndIndices(uint32_t& NumVertices, uint32_t& NumIndices);
		void InitSingleMeshBase(UINT meshIndex);
		void InitAllMeshes();
		void InitializeRequiredNodeMap(const aiNode* pNode);
		void InitSingleMesh(uint32_t MeshIndex, const aiMesh* paiMesh);
		void ReserveSpace(uint32_t NumVertices, uint32_t NumIndices);

		void GetBoneTransforms(float AnimationTimeSec, std::vector<Mat4x4>& Transforms, unsigned int AnimationIndex = 0);
		float CalcAnimationTimeTicks(float TimeInSeconds, unsigned int AnimationIndex);
		void ReadNodeHierarchy(float AnimationTime, const aiNode* pNode, const Mat4x4& ParentTransform, const aiAnimation& Animation);
		const aiNodeAnim* FindNodeAnim(const aiAnimation& Animation, const std::string& NodeName);
		void CalcLocalTransform(LocalTransform& Transform, float AnimationTimeTicks, const aiNodeAnim* pNodeAnim);
		void CalcInterpolatedScaling(aiVector3D& Out, float AnimationTime, const aiNodeAnim* pNodeAnim);
		void CalcInterpolatedRotation(aiQuaternion& Out, float AnimationTime, const aiNodeAnim* pNodeAnim);
		void CalcInterpolatedPosition(aiVector3D& Out, float AnimationTime, const aiNodeAnim* pNodeAnim);
		uint32_t FindScaling(float AnimationTime, const aiNodeAnim* pNodeAnim);
		uint32_t FindRotation(float AnimationTime, const aiNodeAnim* pNodeAnim);
		uint32_t FindPosition(float AnimationTime, const aiNodeAnim* pNodeAnim);
		Mat4x4 m_GlobalInverseTransform;
	};


	//--------------------------------------------------------------------------------------
	///	メッシュ
	//--------------------------------------------------------------------------------------
	class BaseMesh {
		ComPtr<ID3D12Resource> m_vertexBuffer; //頂点バッファ
		ComPtr<ID3D12Resource> m_indexBuffer; //インデックスバッファ
		ComPtr<ID3D12Resource> m_vertexBufferUploadHeap; //頂点バッファのアップロードヒープ
		ComPtr<ID3D12Resource> m_indexBufferUploadHeap; //インデックスバッファのアップロードヒープ

		D3D12_VERTEX_BUFFER_VIEW m_vertexBufferView; //頂点バッファビュー
		D3D12_INDEX_BUFFER_VIEW m_indexBufferView; //インデックスバッファビュー
		UINT m_numVertices; //頂点数
		UINT m_numIndices; //インデックス数

		std::shared_ptr<BaseAssimp> m_BaseAssimp;

		//--------------------------------------------------------------------------------------
		//	毎フレーム書き換えられるメッシュ(動的メッシュ)の持ち物.
		//	フレーム数(BaseDevice::FrameCount)ぶんの UPLOAD ヒープのバッファを持ち、GPU はそこを直接読む。
		//	Map したままにするので、コマンドリストは使わない
		//--------------------------------------------------------------------------------------
		struct DynamicMeshData
		{
			UINT m_vertexStride = 0;	//頂点1個のバイト数
			size_t m_maxVertices = 0;	//最大の頂点数
			size_t m_maxIndices = 0;	//最大のインデックス数
			//以下はフレームごと(フレームリソースの並びの順)
			std::vector<ComPtr<ID3D12Resource>> m_vertexBuffers;
			std::vector<ComPtr<ID3D12Resource>> m_indexBuffers;
			std::vector<uint8_t*> m_pVertexBufferWOs;	//書き込み専用の Map したアドレス
			std::vector<uint8_t*> m_pIndexBufferWOs;
			std::vector<D3D12_VERTEX_BUFFER_VIEW> m_vertexBufferViews;
			std::vector<D3D12_INDEX_BUFFER_VIEW> m_indexBufferViews;
			std::vector<uint64_t> m_frameVersions;	//各フレームのバッファに写してある中身の版
			//最後に渡された中身と、その版
			std::vector<uint8_t> m_latestVertices;
			std::vector<uint32_t> m_latestIndices;
			uint64_t m_latestVersion = 1;
		};
		std::unique_ptr<DynamicMeshData> m_dynamic;

		static std::shared_ptr<BaseMesh> CreateDynamicMeshBuffers(UINT vertexStride, size_t maxVertices, size_t maxIndices);
		void SetDynamicData(UINT vertexStride, const void* pVertices, size_t numVertices,
			const uint32_t* pIndices, size_t numIndices);
		ComPtr<ID3D12Resource> GetDynamicVertexBuffer() const;
		ComPtr<ID3D12Resource> GetDynamicIndexBuffer() const;
		const D3D12_VERTEX_BUFFER_VIEW& GetDynamicVertexBufferView() const;
		const D3D12_INDEX_BUFFER_VIEW& GetDynamicIndexBufferView() const;
		void SyncDynamicBuffers(size_t frameIndex) const;
		static size_t GetDynamicFrameIndex();

	protected:
		BaseMesh() :m_BaseAssimp(nullptr){}
	public:
		~BaseMesh();	// バッファは GPU が使い終わってから解放する
		//--------------------------------------------------------------------------------------
		/*!
		@brief	頂点バッファの取得.<br />
		動的メッシュのときは、今のフレームのバッファ(中身も今のフレームの分にそろえる)
		@return	リソースのComPtr
		*/
		//--------------------------------------------------------------------------------------
		ComPtr<ID3D12Resource> GetVertexBuffer() const {
			if (m_dynamic) {
				return GetDynamicVertexBuffer();
			}
			return m_vertexBuffer;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	頂点バッファアップロードヒープの取得
		@return	リソースのComPtr
		*/
		//--------------------------------------------------------------------------------------
		ComPtr<ID3D12Resource> GetVertexBufferUploadHeap() const {
			return m_vertexBufferUploadHeap;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	インデックスバッファの取得.<br />
		動的メッシュのときは、今のフレームのバッファ(中身も今のフレームの分にそろえる)
		@return	リソースのComPtr
		*/
		//--------------------------------------------------------------------------------------
		ComPtr<ID3D12Resource> GetIndexBuffer() const {
			if (m_dynamic) {
				return GetDynamicIndexBuffer();
			}
			return m_indexBuffer;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	インデックスバッファアップロードヒープの取得
		@return	リソースのComPtr
		*/
		//--------------------------------------------------------------------------------------
		ComPtr<ID3D12Resource> GetIndexBufferUploadHeap() const {
			return m_indexBufferUploadHeap;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	頂点バッファの頂点数の取得
		@return	頂点バッファの頂点数
		*/
		//--------------------------------------------------------------------------------------
		UINT GetNumVertices()const {
			return m_numVertices;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	インデックスバッファの数の取得
		@return	インデックスバッファの数
		*/
		//--------------------------------------------------------------------------------------
		UINT GetNumIndices()const {
			return m_numIndices;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	頂点バッファビューの取得
		@return	頂点バッファビューの参照
		*/
		//--------------------------------------------------------------------------------------
		const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const {
			if (m_dynamic) {
				return GetDynamicVertexBufferView();
			}
			return m_vertexBufferView;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	インデックスバッファビューの取得
		@return	インデックスバッファビューの参照
		*/
		//--------------------------------------------------------------------------------------
		const D3D12_INDEX_BUFFER_VIEW& GetIndexBufferView() const {
			if (m_dynamic) {
				return GetDynamicIndexBufferView();
			}
			return m_indexBufferView;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	Assimpの取得
		@return	Assimpのポインタ
		*/
		//--------------------------------------------------------------------------------------
		std::shared_ptr<BaseAssimp> GetBaseAssimp() {
			return m_BaseAssimp;
		}



		//--------------------------------------------------------------------------------------
		/*!
		@brief 頂点のみで構成されるメッシュの作成
		@tparam T	作成する頂点の型
		@param[in]	pCommandList	コマンドリスト
		@param[in]	vertices	頂点の配列
		@return	BaseMeshのshared_ptr
		*/
		//--------------------------------------------------------------------------------------
		template<typename T>
		static std::shared_ptr<BaseMesh> CreateBaseMesh(ID3D12GraphicsCommandList* pCommandList,const std::vector<T>& vertices) {
			//デバイスの取得
			auto device = App::GetD3D12Device();
			std::shared_ptr<BaseMesh> ptrMesh = std::shared_ptr<BaseMesh>(new BaseMesh());
			UINT vertexBufferSize = (UINT)(sizeof(T) * vertices.size());
			//頂点バッファの作成
			{
				ThrowIfFailedEx(device->CreateCommittedResource(
					&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT),
					D3D12_HEAP_FLAG_NONE,
					&CD3DX12_RESOURCE_DESC::Buffer(vertexBufferSize),
					D3D12_RESOURCE_STATE_COPY_DEST,
					nullptr,
					IID_PPV_ARGS(&ptrMesh->m_vertexBuffer)),
					L"頂点バッファ作成に失敗しました。",
					L"if(FAILED(device->CreateCommittedResource())",
					L"BaseMesh::CreateBaseMesh()"
				);
				ThrowIfFailedEx(device->CreateCommittedResource(
					&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD),
					D3D12_HEAP_FLAG_NONE,
					&CD3DX12_RESOURCE_DESC::Buffer(vertexBufferSize),
					D3D12_RESOURCE_STATE_COMMON,
					nullptr,
					IID_PPV_ARGS(&ptrMesh->m_vertexBufferUploadHeap)),
					L"頂点バッファ作成に失敗しました。",
					L"if(FAILED(device->CreateCommittedResource())",
					L"BaseMesh::CreateBaseMesh()"
				);
				//頂点バッファの更新
				D3D12_SUBRESOURCE_DATA vertexData = {};
				vertexData.pData = &vertices[0];
				vertexData.RowPitch = vertexBufferSize;
				vertexData.SlicePitch = vertexData.RowPitch;

				UpdateSubresources<1>(
					pCommandList,
					ptrMesh->m_vertexBuffer.Get(),
					ptrMesh->m_vertexBufferUploadHeap.Get(),
					0, 
					0, 
					1, 
					&vertexData
					);
				ptrMesh->m_vertexBufferView.BufferLocation = ptrMesh->m_vertexBuffer->GetGPUVirtualAddress();
				ptrMesh->m_vertexBufferView.StrideInBytes = static_cast<UINT>(sizeof(T));
				ptrMesh->m_vertexBufferView.SizeInBytes = vertexBufferSize;
			}
			//頂点数の設定
			ptrMesh->m_numVertices = static_cast<UINT>(vertices.size());
			return ptrMesh;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief 頂点とインデックスで構成されるメッシュの作成
		@tparam T	作成する頂点の型
		@param[in]	pCommandList	コマンドリスト
		@param[in]	vertices	頂点の配列
		@param[in]	indices	インデックスの配列
		@return	BaseMeshのshared_ptr
		*/
		//--------------------------------------------------------------------------------------
		template<typename T>
		static std::shared_ptr<BaseMesh> CreateBaseMesh(ID3D12GraphicsCommandList* pCommandList,const std::vector<T>& vertices, const std::vector<uint32_t>& indices) {
			//デバイスの取得
			auto device = App::GetD3D12Device();
			std::shared_ptr<BaseMesh> ptrMesh = std::shared_ptr<BaseMesh>(new BaseMesh());
			UINT vertexBufferSize = (UINT)(sizeof(T) * vertices.size());
			//頂点バッファの作成
			{
				ThrowIfFailedEx(device->CreateCommittedResource(
					&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT),
					D3D12_HEAP_FLAG_NONE,
					&CD3DX12_RESOURCE_DESC::Buffer(vertexBufferSize),
					D3D12_RESOURCE_STATE_COMMON,
					nullptr,
					IID_PPV_ARGS(&ptrMesh->m_vertexBuffer)),
					L"頂点バッファ作成に失敗しました。",
					L"if(FAILED(device->CreateCommittedResource())",
					L"BaseMesh::CreateBaseMesh()"
				);
				ThrowIfFailedEx(device->CreateCommittedResource(
					&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD),
					D3D12_HEAP_FLAG_NONE,
					&CD3DX12_RESOURCE_DESC::Buffer(vertexBufferSize),
					D3D12_RESOURCE_STATE_COMMON,
					nullptr,
					IID_PPV_ARGS(&ptrMesh->m_vertexBufferUploadHeap)),
					L"頂点バッファアップロードヒープ作成に失敗しました。",
					L"if(FAILED(device->CreateCommittedResource())",
					L"BaseMesh::CreateBaseMesh()"
				);

				//頂点バッファの更新
				D3D12_SUBRESOURCE_DATA vertexData = {};
				vertexData.pData = &vertices[0];
				vertexData.RowPitch = vertexBufferSize;
				vertexData.SlicePitch = vertexData.RowPitch;

				UpdateSubresources<1>(
					pCommandList,
					ptrMesh->m_vertexBuffer.Get(),
					ptrMesh->m_vertexBufferUploadHeap.Get(),
					0,
					0,
					1,
					&vertexData
					);
				//頂点バッファビューの作成
				ptrMesh->m_vertexBufferView.BufferLocation = ptrMesh->m_vertexBuffer->GetGPUVirtualAddress();
				ptrMesh->m_vertexBufferView.StrideInBytes = static_cast<UINT>(sizeof(T));
				ptrMesh->m_vertexBufferView.SizeInBytes = vertexBufferSize;
			}
			//頂点数の設定
			ptrMesh->m_numVertices = static_cast<UINT>(vertices.size());
			//インデックスバッファの作成
			UINT indexBufferSize = static_cast<UINT>(sizeof(uint32_t) * indices.size());
			{
				ThrowIfFailedEx(device->CreateCommittedResource(
					&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT),
					D3D12_HEAP_FLAG_NONE,
					&CD3DX12_RESOURCE_DESC::Buffer(indexBufferSize),
					D3D12_RESOURCE_STATE_COMMON,
					nullptr,
					IID_PPV_ARGS(&ptrMesh->m_indexBuffer)),
					L"インデックスバッファ作成に失敗しました。",
					L"if(FAILED(device->CreateCommittedResource())",
					L"BaseMesh::CreateBaseMesh()"
				);
				ThrowIfFailedEx(device->CreateCommittedResource(
					&CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD),
					D3D12_HEAP_FLAG_NONE,
					&CD3DX12_RESOURCE_DESC::Buffer(indexBufferSize),
					D3D12_RESOURCE_STATE_COMMON,
					nullptr,
					IID_PPV_ARGS(&ptrMesh->m_indexBufferUploadHeap)),
					L"インデックスバッファのアップロードヒープ作成に失敗しました。",
					L"if(FAILED(device->CreateCommittedResource())",
					L"BaseMesh::CreateBaseMesh()"
				);
				// インデックスバッファの更新
				D3D12_SUBRESOURCE_DATA indexData = {};
				indexData.pData = (void*)&indices[0];
				indexData.RowPitch = indexBufferSize;
				indexData.SlicePitch = indexData.RowPitch;
				UpdateSubresources<1>(
					pCommandList,
					ptrMesh->m_indexBuffer.Get(), 
					ptrMesh->m_indexBufferUploadHeap.Get(), 
					0, 0, 1, &indexData
				);
				//インデックスバッファビューの作成
				ptrMesh->m_indexBufferView.BufferLocation = ptrMesh->m_indexBuffer->GetGPUVirtualAddress();
				ptrMesh->m_indexBufferView.Format = DXGI_FORMAT_R32_UINT;
				ptrMesh->m_indexBufferView.SizeInBytes = indexBufferSize;
			}
			//インデックス数の設定
			ptrMesh->m_numIndices = static_cast<UINT>(indices.size());
			return ptrMesh;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief 頂点とインデックスで構成されるシングルボーンモデルメッシュの作成
		@param[in]	pCommandList	コマンドリスト
		@param[in]	dataDir	データディレクトリ
		@param[in]	dataFile　データファイル名
		@param[in]	modelIndex　メッシュのインデックス
		@return	BaseMeshのshared_ptr
		*/
		//--------------------------------------------------------------------------------------
		static std::shared_ptr<BaseMesh> CreateSingleBoneModelMesh(
			ID3D12GraphicsCommandList* pCommandList,
			const std::wstring& dataDir, const std::wstring& dataFile,
			UINT modelIndex = 0);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	頂点の変更.<br />
		AccessWriteがtrueで作成されたリソースは、頂点の配列によって頂点を変更する。
		@tparam	T	頂点の型
		@param[in]	pCommandList	コマンドリスト
		@param[in]	vertices	頂点の配列
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		template<typename T>
		void UpdateVertexBuffer(ID3D12GraphicsCommandList* pCommandList, const std::vector<T>& vertices) {
			if (m_numVertices != vertices.size()) {
				throw BaseException(
					L"頂点数が違います。",
					L"BaseMesh::UpdateVertexBuffer()"
				);
			}
			//デバイスの取得
			auto device = App::GetD3D12Device();
			UINT vertexBufferSize = (UINT)(sizeof(T) * vertices.size());
			//頂点バッファの更新
			D3D12_SUBRESOURCE_DATA vertexData = {};
			vertexData.pData = &vertices[0];
			vertexData.RowPitch = vertexBufferSize;
			vertexData.SlicePitch = vertexData.RowPitch;

			auto s = UpdateSubresources<1>(
				pCommandList,
				m_vertexBuffer.Get(),
				m_vertexBufferUploadHeap.Get(),
				0,
				0,
				1,
				&vertexData
				);
			//以下必要かどうか検証必要
			//pCommandList->ResourceBarrier(
			//	1,
			//	&CD3DX12_RESOURCE_BARRIER::Transition(
			//		m_vertexBuffer.Get(),
			//		D3D12_RESOURCE_STATE_COPY_DEST,
			//		D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER
			//	)
			//);

			//頂点バッファビューの作成
			m_vertexBufferView.BufferLocation = m_vertexBuffer->GetGPUVirtualAddress();
			m_vertexBufferView.StrideInBytes = static_cast<UINT>(sizeof(T));
			m_vertexBufferView.SizeInBytes = vertexBufferSize;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	毎フレーム書き換えられるメッシュ(動的メッシュ)の作成.<br />
		最大の頂点数とインデックス数を決めて作る。作った直後の形は空(頂点0個・インデックス0個)。
		フレーム数ぶんの UPLOAD ヒープのバッファを持つので、コマンドリストは要らない。
		描画部品やシャドウマップは、ふつうのメッシュと同じに描ける。
		アップロードヒープの取得(GetVertexBufferUploadHeap など)は、動的メッシュでは空になる
		@tparam	T	頂点の型
		@param[in]	maxVertices	最大の頂点数
		@param[in]	maxIndices	最大のインデックス数
		@return	BaseMeshのshared_ptr
		*/
		//--------------------------------------------------------------------------------------
		template<typename T>
		static std::shared_ptr<BaseMesh> CreateDynamicMesh(size_t maxVertices, size_t maxIndices) {
			return CreateDynamicMeshBuffers(static_cast<UINT>(sizeof(T)), maxVertices, maxIndices);
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	動的メッシュの作成(初めの頂点とインデックスつき)
		@tparam	T	頂点の型
		@param[in]	maxVertices	最大の頂点数
		@param[in]	maxIndices	最大のインデックス数
		@param[in]	vertices	初めの頂点の配列
		@param[in]	indices	初めのインデックスの配列
		@return	BaseMeshのshared_ptr
		*/
		//--------------------------------------------------------------------------------------
		template<typename T>
		static std::shared_ptr<BaseMesh> CreateDynamicMesh(size_t maxVertices, size_t maxIndices,
			const std::vector<T>& vertices, const std::vector<uint32_t>& indices) {
			std::shared_ptr<BaseMesh> ptrMesh = CreateDynamicMesh<T>(maxVertices, maxIndices);
			ptrMesh->SetVertices(vertices, indices);
			return ptrMesh;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	動的メッシュの頂点とインデックスの設定.<br />
		OnUpdate から呼べる(コマンドリストは使わない)。毎フレーム呼ばなくてもよい。
		描く数は、渡した頂点・インデックスの数(0個でもよい)。
		作ったときの最大数を超える、または頂点の型の大きさが作ったときと違うときは例外
		@tparam	T	頂点の型
		@param[in]	vertices	頂点の配列
		@param[in]	indices	インデックスの配列
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		template<typename T>
		void SetVertices(const std::vector<T>& vertices, const std::vector<uint32_t>& indices) {
			SetDynamicData(static_cast<UINT>(sizeof(T)), vertices.data(), vertices.size(),
				indices.data(), indices.size());
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	動的メッシュかどうか
		@return	動的メッシュ(CreateDynamicMeshで作った)ならtrue
		*/
		//--------------------------------------------------------------------------------------
		bool IsDynamic() const {
			return m_dynamic != nullptr;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	4角形平面の作成
		@param[in]	pCommandList	コマンドリスト
		@param[in]	size		1辺のサイズ
		@return	メッシュのスマートポインタ
		*/
		//--------------------------------------------------------------------------------------
		static std::shared_ptr<BaseMesh> CreateSquare(ID3D12GraphicsCommandList* pCommandList,float size);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	キューブ（立方体）の作成
		@param[in]	pCommandList	コマンドリスト
		@param[in]	size	1辺のサイズ
		@return	メッシュのスマートポインタ
		*/
		//--------------------------------------------------------------------------------------
		static std::shared_ptr<BaseMesh> CreateCube(ID3D12GraphicsCommandList* pCommandList, float size);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	球体の作成
		@param[in]	pCommandList	コマンドリスト
		@param[in]	diameter	直径
		@param[in]	tessellation	分割数
		@return	メッシュのスマートポインタ
		*/
		//--------------------------------------------------------------------------------------
		static std::shared_ptr<BaseMesh> CreateSphere(ID3D12GraphicsCommandList* pCommandList, float diameter, size_t tessellation);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	カプセルの作成
		@param[in]	pCommandList	コマンドリスト
		@param[in]	diameter	直径
		@param[in]	height	高さ
		@param[in]	tessellation	分割数
		@return	メッシュのスマートポインタ
		*/
		//--------------------------------------------------------------------------------------
		static std::shared_ptr<BaseMesh> CreateCapsule(ID3D12GraphicsCommandList* pCommandList, float diameter, float height, size_t tessellation);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	シリンダーの作成
		@param[in]	pCommandList	コマンドリスト
		@param[in]	height	高さ
		@param[in]	diameter	直径
		@param[in]	tessellation	分割数
		@return	メッシュのスマートポインタ
		*/
		//--------------------------------------------------------------------------------------
		static std::shared_ptr<BaseMesh> CreateCylinder(ID3D12GraphicsCommandList* pCommandList, float height, float diameter, size_t tessellation);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	コーンの作成
		@param[in]	pCommandList	コマンドリスト
		@param[in]	diameter	直径
		@param[in]	height	高さ
		@param[in]	tessellation	分割数
		@return	メッシュのスマートポインタ
		*/
		//--------------------------------------------------------------------------------------
		static std::shared_ptr<BaseMesh> CreateCone(ID3D12GraphicsCommandList* pCommandList, float diameter, float height, size_t tessellation);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	トーラスの作成
		@param[in]	pCommandList	コマンドリスト
		@param[in]	diameter	直径
		@param[in]	thickness	ドーナッツの太さ
		@param[in]	tessellation	分割数
		@return	メッシュのスマートポインタ
		*/
		//--------------------------------------------------------------------------------------
		static std::shared_ptr<BaseMesh> CreateTorus(ID3D12GraphicsCommandList* pCommandList, float diameter, float thickness, size_t tessellation);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	正4面体の作成
		@param[in]	pCommandList	コマンドリスト
		@param[in]	size	1辺のサイズ
		@return	メッシュのスマートポインタ
		*/
		//--------------------------------------------------------------------------------------
		static std::shared_ptr<BaseMesh> CreateTetrahedron(ID3D12GraphicsCommandList* pCommandList, float size);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	正8面体の作成
		@param[in]	pCommandList	コマンドリスト
		@param[in]	size	1辺のサイズ
		@return	メッシュのスマートポインタ
		*/
		//--------------------------------------------------------------------------------------
		static std::shared_ptr<BaseMesh> CreateOctahedron(ID3D12GraphicsCommandList* pCommandList, float size);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	正12面体の作成
		@param[in]	pCommandList	コマンドリスト
		@param[in]	size	1辺のサイズ
		@return	メッシュのスマートポインタ
		*/
		//--------------------------------------------------------------------------------------
		static std::shared_ptr<BaseMesh> CreateDodecahedron(ID3D12GraphicsCommandList* pCommandList, float size);
		//--------------------------------------------------------------------------------------
		/*!
		@brief	正20面体の作成
		@param[in]	pCommandList	コマンドリスト
		@param[in]	size	1辺のサイズ
		@return	メッシュのスマートポインタ
		*/
		//--------------------------------------------------------------------------------------
		static std::shared_ptr<BaseMesh> CreateIcosahedron(ID3D12GraphicsCommandList* pCommandList, float size);


	};
}
//end basecross
