/*!
@file ShaderUserData.h
@brief シェーダーごとの「自由な欄」(定数バッファ b0 の後半)に渡す値の構造体
*/


#pragma once
#include "stdafx.h"
// offsetof を使う
#include <cstddef>

namespace basecross
{
	// 構造体は、シェーダーの INC<名前>.hlsli の struct UserData と、並びを必ず合わせる。
	// GPU は、メモリに並んだバイトの並びだけを見て、C++ の変数とシェーダーの変数を対応させる。
	// 変数の名前は関係ないので、順番・型・隙間が大事になる。
	// 大きさは 16 の倍数にする(float 4つ = 16 バイトが、HLSL の1つの区切り。区切りを「レジスタ」と呼び、c0 のように 0 から数える)。
	// 並びがずれたままビルドが通ると、画面がおかしくなる理由を探すのが大変なので、static_assert でビルドの時点で止める

	// 色は、ライブラリの Col4 ではなく、DirectXMath の XMFLOAT4 で持つ。Col4 は、コピーの関数を自分で持っているので、
	// 「バイト列のままコピーできる型」とは見なされず、SetUserData の static_assert(is_trivially_copyable_v)で止まる。
	// XMFLOAT4 は float が4つ並んだだけの型で、Col4 を代入すると、中身の4つの値がそのまま入る

	// Board 用(INCBoard.hlsli の UserData)。Shader01 の板で、定数バッファに直に並べていた値
	struct BoardUserData
	{
		// 1つ目の区切り(c0): 板の色
		XMFLOAT4 baseColor = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
		// 2つ目の区切り(c1): しまのもう1色
		XMFLOAT4 accentColor = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
		// 3つ目の区切り(c2): 色の揺れ・しま・環境光
		float colorSpeed = 0.0f;	// 色が揺れる速さ(ラジアン/秒)
		float stripeCount = 0.0f;	// しまの数(板の幅に、2色1組がいくつ入るか)
		float stripeSpeed = 0.0f;	// しまが流れる速さ(組/秒)
		float ambient = 0.0f;		// 環境光の強さ(0 から 1)。この板だけの値で、ライブラリの環境光(空と地面の2色)は使わない
		// 4つ目の区切り(c3): 波
		float waveAmplitude = 0.0f;	// 波の高さ(板の一辺を 1 とした割合)
		float waveNumberX = 0.0f;	// 波の細かさ・横(板の一辺あたりのラジアン)
		float waveNumberY = 0.0f;	// 波の細かさ・縦
		float waveSpeed = 0.0f;		// 波が進む速さ(ラジアン/秒)
	};
	static_assert(sizeof(BoardUserData) == 4 * 16, "BoardUserData の大きさは、INCBoard.hlsli の UserData(4つの区切り)と合わせる");
	static_assert(offsetof(BoardUserData, accentColor) == 1 * 16, "accentColor は c1 に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardUserData, colorSpeed) == 2 * 16, "colorSpeed は c2 の x に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardUserData, ambient) == 2 * 16 + 12, "ambient は c2 の w に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardUserData, waveAmplitude) == 3 * 16, "waveAmplitude は c3 の x に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardUserData, waveSpeed) == 3 * 16 + 12, "waveSpeed は c3 の w に置く(INCBoard.hlsli と合わせる)");

	// Dissolve 用(INCDissolve.hlsli の UserData)。PSDissolve と、影のパスの PSDissolveShadow が同じ並びで読む
	struct DissolveUserData
	{
		// 1つ目の区切り(c0)
		float threshold = 0.0f;		// しきい値。ノイズの値がこれより小さい所が消える
		float edgeWidth = 0.0f;		// 消える所の縁で光る幅(ノイズの値の幅)
		// c0 の残り(8 バイト)を埋める空き。HLSL の float4 は、区切りの途中からは始められず、次の区切り(c1)の先頭に置かれる。
		// C++ の XMFLOAT4 は、直前の float の次にそのまま続けて置かれるので、空きで埋めておかないと、縁の色の位置が 8 バイトずれる
		float padding[2] = {};
		// 2つ目の区切り(c1): 縁の色(赤・緑・青・不透明度)
		XMFLOAT4 edgeColor = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
	};
	static_assert(sizeof(DissolveUserData) == 2 * 16, "DissolveUserData の大きさは、INCDissolve.hlsli の UserData(2つの区切り)と合わせる");
	static_assert(offsetof(DissolveUserData, threshold) == 0, "threshold は c0 の x に置く(INCDissolve.hlsli と合わせる)");
	static_assert(offsetof(DissolveUserData, edgeWidth) == 4, "edgeWidth は c0 の y に置く(INCDissolve.hlsli と合わせる)");
	static_assert(offsetof(DissolveUserData, edgeColor) == 1 * 16, "edgeColor は c1 に置く(INCDissolve.hlsli と合わせる)");

	// STEP1: 箱ごとのデータ。InstanceBuffer に並べる、箱1個ぶんの要素。INCInstance.hlsli の InstanceData と、並びを必ず合わせる。
	// 定数バッファと違い、StructuredBuffer には 16 バイトの区切り(レジスタ)が無く、変数は宣言した順に、すき間なく並ぶ。
	// C++ の XMFLOAT4X4・XMFLOAT4・float は、境界が 4 バイトなので、同じようにすき間なく並ぶ。
	// (Vec4 などの SIMD の型は 16 バイト境界になって、すき間が空くので、ここでは使わない)
	struct InstanceData
	{
		// ワールド行列(64 バイト)。転置して書く(定数バッファの行列と同じ理由)
		XMFLOAT4X4 world;
		// STEP3: 箱の色(16 バイト。赤・緑・青・不透明度)。画像と材質の色に掛ける
		XMFLOAT4 color = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
		// STEP7: 溶けるしきい値(4 バイト)。ノイズの値がこれより小さい所が消える
		float threshold = 0.0f;
	};
	static_assert(sizeof(InstanceData) == 64 + 16 + 4, "InstanceData の大きさは、INCInstance.hlsli の InstanceData と合わせる");
	static_assert(offsetof(InstanceData, color) == 64, "color は、ワールド行列の次(64 バイト目)に置く(INCInstance.hlsli と合わせる)");
	static_assert(offsetof(InstanceData, threshold) == 80, "threshold は、色の次(80 バイト目)に置く(INCInstance.hlsli と合わせる)");
}
// end namespace basecross
