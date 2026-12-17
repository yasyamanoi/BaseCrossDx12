/*!
@file InstanceBuffer.h
@brief 箱ごとのデータ(インスタンスのデータ)を入れる、GPU のバッファ(StructuredBuffer)を作って持つクラス
*/


#pragma once
#include "stdafx.h"
// std::vector を使う
#include <vector>
// std::is_trivially_copyable_v を使う
#include <type_traits>

namespace basecross
{
	// STEP1: 同じ形(メッシュ)を、位置や色を変えて何千個も描くとき、箱ごとに変わるデータを入れておくバッファ。
	// 1個ぶんのデータ(要素)を並べた配列で、シェーダーでは StructuredBuffer<要素の型> として読む。
	// シェーダーは、SV_InstanceID(何個目の箱を描いているか)で、自分の分の要素を読む。
	// このクラスは、バッファを作ることと、シェーダーが読むための SRV(シェーダーリソースビュー)を、ディスクリプタヒープに置くことだけを受け持つ。
	// 描くコンポーネント(PNTShaderDraw)は、このクラスを受け取って、SRV の番号を聞くだけにする
	class InstanceBuffer
	{
	public :
		// コンストラクタとデストラクタ。作るときは、下の CreateStatic か CreateDynamic を使う
		InstanceBuffer() = default;
		~InstanceBuffer() = default;

		// STEP1: 中身を最初に1度だけ書いて、あとは読むだけのバッファを作る。
		// GPU の専用のメモリ(既定のヒープ)に置くので、描くときの読み出しが速い。
		// 最初の書き込みは、CPU から GPU へのコピーの命令で行う。命令を積むコマンドリストは、ステージを作るときに使えるものを使う
		template<typename T>
		static std::shared_ptr<InstanceBuffer> CreateStatic(const std::vector<T>& elements)
		{
			static_assert(std::is_trivially_copyable_v<T>, "バイト列のままコピーできる構造体にする");
			return CreateStaticBuffer(static_cast<UINT>(sizeof(T)), static_cast<UINT>(elements.size()), elements.data());
		}

		// STEP6: 毎フレーム書き換えられるバッファを作る。
		// CPU から直接書ける専用のメモリ(アップロードヒープ)に、フレームの数だけバッファを作る。
		// GPU が前のフレームを描いている間に、CPU が次のフレームの値を書くので、同じバッファを両方が触らないよう、フレームごとに別のバッファを使う(定数バッファと同じ考え方)
		template<typename T>
		static std::shared_ptr<InstanceBuffer> CreateDynamic(const std::vector<T>& elements)
		{
			static_assert(std::is_trivially_copyable_v<T>, "バイト列のままコピーできる構造体にする");
			return CreateDynamicBuffer(static_cast<UINT>(sizeof(T)), static_cast<UINT>(elements.size()), elements.data());
		}

		// STEP6: 全部の要素を、新しい値に書き換える(動的なバッファだけ)。
		// 渡した値を覚えておくだけで、GPU のバッファへの書き込みは、描くときに(GetSrvIndex の中で)する。
		// 要素の大きさと数が、作ったときと違えば、BaseException を投げる
		template<typename T>
		void SetData(const std::vector<T>& elements)
		{
			SetRawData(static_cast<UINT>(sizeof(T)), static_cast<UINT>(elements.size()), elements.data());
		}

		// STEP1: 要素の数
		UINT GetCount() const
		{
			return m_count;
		}

		// STEP1: 1つの要素の大きさ(バイト)
		UINT GetElementSize() const
		{
			return m_elementSize;
		}

		// STEP1: 今のフレームで描くときに読む、SRV のディスクリプタヒープの中の番号を返す。
		// 描くコンポーネントが、この番号の位置(GetGPUDescriptorHandleForHeapStart から番号ぶん進んだ所)を、ルートシグネチャの t5 に置く
		UINT GetSrvIndex();

		// STEP1: 今のフレームリソースの番号(0 から BaseDevice::FrameCount - 1)。フレームごとに別のバッファを使う物が、どれを使うか決めるのに使う
		static size_t GetCurrentFrameIndex();

	private:
		// STEP1: CreateStatic の中身(型に依らない部分)
		static std::shared_ptr<InstanceBuffer> CreateStaticBuffer(UINT elementSize, UINT count, const void* data);

		// STEP6: CreateDynamic と SetData の中身(型に依らない部分)
		static std::shared_ptr<InstanceBuffer> CreateDynamicBuffer(UINT elementSize, UINT count, const void* data);
		void SetRawData(UINT elementSize, UINT count, const void* data);

		// STEP1: バッファ全体を見る SRV を、ディスクリプタヒープに作って、その番号を返す
		UINT CreateSrv(ID3D12Resource* resource) const;

		// STEP1: 要素の大きさ(バイト)と数
		UINT m_elementSize = 0;
		UINT m_count = 0;
		// STEP1: GPU のバッファ。静的なバッファは1つ、動的なバッファはフレームの数だけ持つ
		std::vector<ComPtr<ID3D12Resource>> m_buffers;
		// STEP1: 最初の書き込みで使ったアップロード用のバッファ。GPU のコピーが終わるまで残しておく必要があるので、持ち続ける
		ComPtr<ID3D12Resource> m_uploadBuffer;
		// STEP1: m_buffers と同じ順番の、SRV の番号
		std::vector<UINT> m_srvIndices;
		// STEP6: 動的なバッファの、CPU から書き込む先(Map したまま持つ)
		std::vector<uint8_t*> m_mapped;
		// STEP6: 最新の中身。フレームごとのバッファは、描くときに、この中身が古ければ書き直す
		std::vector<uint8_t> m_latest;
		// STEP6: 最新の中身の版と、フレームごとのバッファが持っている中身の版。版が違うバッファだけを書き直す
		UINT m_latestVersion = 1;
		std::vector<UINT> m_bufferVersions;
	};
}
// end namespace basecross
