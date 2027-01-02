/*!
@file ShaderUserData.h
@brief シェーダーごとの「自由な欄」(定数バッファ b0 の後半)に渡す値の構造体
*/


#pragma once
#include "stdafx.h"
// offsetof を使う
#include <cstddef>
// uint32_t を使う
#include <cstdint>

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

	// 箱ごとのデータ。InstanceBuffer に並べる、箱1個ぶんの要素。INCInstance.hlsli の InstanceData と、並びを必ず合わせる。
	// 定数バッファと違い、StructuredBuffer には 16 バイトの区切り(レジスタ)が無く、変数は宣言した順に、すき間なく並ぶ。
	// C++ の XMFLOAT4X4・XMFLOAT4・float は、境界が 4 バイトなので、同じようにすき間なく並ぶ。
	// (Vec4 などの SIMD の型は 16 バイト境界になって、すき間が空くので、ここでは使わない)
	struct InstanceData
	{
		// ワールド行列(64 バイト)。転置して書く(定数バッファの行列と同じ理由)
		XMFLOAT4X4 world;
		// 箱の色(16 バイト。赤・緑・青・不透明度)。画像と材質の色に掛ける
		XMFLOAT4 color = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
		// 溶けるしきい値(4 バイト)。ノイズの値がこれより小さい所が消える
		float threshold = 0.0f;
	};
	static_assert(sizeof(InstanceData) == 64 + 16 + 4, "InstanceData の大きさは、INCInstance.hlsli の InstanceData と合わせる");
	static_assert(offsetof(InstanceData, color) == 64, "color は、ワールド行列の次(64 バイト目)に置く(INCInstance.hlsli と合わせる)");
	static_assert(offsetof(InstanceData, threshold) == 80, "threshold は、色の次(80 バイト目)に置く(INCInstance.hlsli と合わせる)");

	// 粒1つぶんのデータ。INCParticle.hlsli の ParticleData と、並びを必ず合わせる。
	// 生まれたときの値だけを持つ。今の位置は、頂点シェーダーが時刻から計算する
	struct ParticleData
	{
		XMFLOAT3 position = XMFLOAT3(0.0f, 0.0f, 0.0f);	// 生まれた位置(m)
		float birthTime = 0.0f;								// 生まれた時刻(秒)
		XMFLOAT3 velocity = XMFLOAT3(0.0f, 0.0f, 0.0f);	// 生まれたときの速度(m/秒)
		float lifeSeconds = 0.0f;							// 寿命(秒)。0 は、まだ使っていない粒
		XMFLOAT4 color = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);	// 色
		float size = 0.0f;									// 生まれたときの板の一辺(m)
	};
	static_assert(sizeof(ParticleData) == 52, "ParticleData の大きさは、INCParticle.hlsli の ParticleData と合わせる");
	static_assert(offsetof(ParticleData, birthTime) == 12, "birthTime は 12 バイト目に置く(INCParticle.hlsli と合わせる)");
	static_assert(offsetof(ParticleData, velocity) == 16, "velocity は 16 バイト目に置く(INCParticle.hlsli と合わせる)");
	static_assert(offsetof(ParticleData, lifeSeconds) == 28, "lifeSeconds は 28 バイト目に置く(INCParticle.hlsli と合わせる)");
	static_assert(offsetof(ParticleData, color) == 32, "color は 32 バイト目に置く(INCParticle.hlsli と合わせる)");
	static_assert(offsetof(ParticleData, size) == 48, "size は 48 バイト目に置く(INCParticle.hlsli と合わせる)");

	// 粒を描くシェーダーの自由な欄。INCParticle.hlsli の UserData と、並びを必ず合わせる
	struct ParticleUserData
	{
		float time = 0.0f;		// ParticleSystem の時計(秒)
		float gravityY = 0.0f;	// 重力加速度(m/秒^2)
		float stretchPerSpeed = 0.0f;	// 飛ぶ向きに伸ばす割合(画面での速さ 1m/秒 あたり)
		float maxStretch = 0.0f;		// 伸ばして足す長さの上限(一辺の何倍ぶんか)
		float columns = 1.0f;	// コマの列の数
		float rows = 1.0f;		// コマの行の数
		float towardCameraDistance = 0.0f;	// 板をカメラの側へ寄せる距離(m)
		// 自由な欄の大きさは、16 バイトの倍数にする決まりがある(SetUserData が確かめる)。
		// 2つ目の区切りは上の3つで 12 バイトなので、残りの 4 バイトを、使わない値で埋めて、全部で 32 バイトにする
		float padding = 0.0f;
	};
	static_assert(sizeof(ParticleUserData) == 32, "ParticleUserData の大きさは、INCParticle.hlsli の UserData(2つの区切り)と合わせる");

	// 跡1つぶんのデータ(64 バイト)。INCSurface.hlsli の DecalData と、並びを必ず合わせる。
	// 床だけでなく箱の側面にも付けるので、位置は3次元で持ち、面の向き(法線)と、絵の上が向く向きも持つ
	struct DecalData
	{
		XMFLOAT3 position = XMFLOAT3(0.0f, 0.0f, 0.0f);		// 中心の位置(面の上の点。m)
		float size = 0.0f;									// 一辺(m)
		XMFLOAT3 normal = XMFLOAT3(0.0f, 1.0f, 0.0f);		// 付けた面の向き(長さ 1)
		float birthTime = 0.0f;								// 付けた時刻(秒)
		XMFLOAT3 upDirection = XMFLOAT3(0.0f, 0.0f, 1.0f);	// 絵の上が向く向き(面に沿う。長さ 1)
		float lifeSeconds = 0.0f;							// 寿命(秒)。0 は、まだ使っていない場所
		uint32_t kind = 0;									// 種類(DecalKind の番号)
		// 全体を 16 の倍数にするための空き。そろえた方が、GPU が跡を読むのが速かった
		XMFLOAT3 padding = XMFLOAT3(0.0f, 0.0f, 0.0f);
	};
	static_assert(sizeof(DecalData) == 64, "DecalData の大きさは、INCSurface.hlsli の DecalData と合わせる");
	static_assert(offsetof(DecalData, size) == 12, "size は 12 バイト目に置く(INCSurface.hlsli と合わせる)");
	static_assert(offsetof(DecalData, normal) == 16, "normal は 16 バイト目に置く(INCSurface.hlsli と合わせる)");
	static_assert(offsetof(DecalData, upDirection) == 32, "upDirection は 32 バイト目に置く(INCSurface.hlsli と合わせる)");
	static_assert(offsetof(DecalData, kind) == 48, "kind は 48 バイト目に置く(INCSurface.hlsli と合わせる)");

	// 詠唱の魔法陣。INCSurface.hlsli の CastCircleData と合わせる
	struct CastCircleData
	{
		XMFLOAT3 center = XMFLOAT3(0.0f, 0.0f, 0.0f);		// 中心(足元の高さ)
		float size = 0.0f;									// 一辺(m)
		XMFLOAT3 upDirection = XMFLOAT3(0.0f, 0.0f, 1.0f);	// 回った向き(絵の上が向く向き。水平)
		float progress = 0.0f;								// 満ち具合(0 から 1)
		float strength = 0.0f;								// 光の強さ。0 なら出さない
		XMFLOAT4 color = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
	};
	static_assert(sizeof(CastCircleData) == 52, "CastCircleData の大きさは、INCSurface.hlsli の CastCircleData と合わせる");
	static_assert(offsetof(CastCircleData, upDirection) == 16, "upDirection は 16 バイト目に置く(INCSurface.hlsli と合わせる)");
	static_assert(offsetof(CastCircleData, color) == 36, "color は 36 バイト目に置く(INCSurface.hlsli と合わせる)");

	// 魔法の範囲。INCSurface.hlsli の AreaData と合わせる
	struct AreaData
	{
		XMFLOAT2 center = XMFLOAT2(0.0f, 0.0f);		// 中心(x と z)
		XMFLOAT2 direction = XMFLOAT2(0.0f, 1.0f);	// 扇の真ん中の向き
		float radius = 0.0f;						// 半径(m)
		float halfAngleCos = -1.0f;					// 扇の半分の角度の cos。円は -1
		float progress = 0.0f;						// 満ち具合(0 から 1)
		float strength = 0.0f;						// 色の濃さ(0 から 1)。0 なら出さない
		XMFLOAT4 color = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
	};
	static_assert(sizeof(AreaData) == 48, "AreaData の大きさは、INCSurface.hlsli の AreaData と合わせる");
	static_assert(offsetof(AreaData, color) == 32, "color は 32 バイト目に置く(INCSurface.hlsli と合わせる)");

	// 面に重ねる物全体の値。要素が1つの StructuredBuffer(t6)に入れる。INCSurface.hlsli の SurfaceData と、並びを必ず合わせる。
	// 自由な欄に入れないのは、溶けるシェーダーが、自由な欄を自分の値に使っているため
	struct SurfaceData
	{
		float time = 0.0f;			// 跡の時計(秒)
		uint32_t decalCount = 0;	// 調べる跡の数
		CastCircleData castCircle;
		AreaData area;
		float padding = 0.0f;		// 全体を 16 の倍数にするための空き
	};
	static_assert(sizeof(SurfaceData) == 112, "SurfaceData の大きさは、INCSurface.hlsli の SurfaceData と合わせる");
	static_assert(offsetof(SurfaceData, castCircle) == 8, "castCircle は 8 バイト目に置く(INCSurface.hlsli と合わせる)");
	static_assert(offsetof(SurfaceData, area) == 60, "area は 60 バイト目に置く(INCSurface.hlsli と合わせる)");

	// 爆発と魔法で晴れる場所を、同時に覚えておける数。超えたら、一番古い場所を上書きする
	constexpr uint32_t FogEffectClearingCount = 16;
	// シェーダーに渡す晴れる場所の数の上限(騎士の足元 + 詠唱中の範囲 + 爆発と魔法)。INCFog.hlsli の FogClearingCount と合わせる
	constexpr uint32_t FogClearingCount = 2 + FogEffectClearingCount;

	// 晴れる場所1つ。INCFog.hlsli の FogClearingData と合わせる
	struct FogClearingData
	{
		XMFLOAT2 center = XMFLOAT2(0.0f, 0.0f);	// 中心(x と z)
		float radius = 0.0f;					// 半径(m)
		float strength = 0.0f;					// 晴れる強さ(0 から 1)
	};

	// 霧の値。要素が1つの StructuredBuffer(t4)に入れて、シェーダーが読む。
	// INCFog.hlsli の FogData と、並びを必ず合わせる。StructuredBuffer には 16 バイトの区切りが無いので、足した順に、すき間なく並ぶ
	struct FogData
	{
		XMFLOAT4X4 inverseViewProjection = XMFLOAT4X4();			// 画面の位置と深度から、ワールドの位置に戻す行列(転置)
		XMFLOAT3 cameraPosition = XMFLOAT3(0.0f, 0.0f, 0.0f);	// カメラの位置
		XMFLOAT3 color = XMFLOAT3(0.0f, 0.0f, 0.0f);				// 霧の色
		float farDensity = 0.0f;								// 遠くの霧の濃さ(1m あたり)
		float farStart = 0.0f;									// 遠くの霧が始まる距離(m)
		float lowDensity = 0.0f;								// 低い霧の濃さ(1m あたり)
		float lowTopY = 0.0f;									// 低い霧の上の高さ(m)
		float lowBottomY = 0.0f;								// 低い霧の床の高さ(m)
		XMFLOAT2 lowMinXZ = XMFLOAT2(0.0f, 0.0f);				// 低い霧の範囲の、x と z の小さい方(m)
		XMFLOAT2 lowMaxXZ = XMFLOAT2(0.0f, 0.0f);				// 低い霧の範囲の、x と z の大きい方(m)
		float time = 0.0f;										// 霧を流す時計(秒)
		XMFLOAT2 windVelocity = XMFLOAT2(0.0f, 0.0f);			// 霧が流れる速さ(m/秒)
		float noiseSize = 1.0f;									// ノイズの画像1枚ぶんの一辺(m)
		uint32_t clearingCount = 0;								// 晴れる場所の数
		float farTopY = 0.0f;									// STEP5: 空の画素に掛ける遠くの霧の、層の上の高さ(m)
		FogClearingData clearings[FogClearingCount];
	};
	// 大きさが違うと、StructuredBuffer の中の読む場所がずれるので、コンパイルで止める
	static_assert(sizeof(FogData) == 148 + 16 * FogClearingCount, "FogData の大きさは、INCFog.hlsli の FogData と合わせる");

	// STEP3: 空の値。要素が1つの StructuredBuffer(t6)に入れて、シェーダーが読む。
	// INCSky.hlsli の SkyData と、並びを必ず合わせる
	struct SkyData
	{
		XMFLOAT3 zenithColor = XMFLOAT3(0.0f, 0.0f, 0.0f);		// STEP3: 真上の色
		XMFLOAT3 horizonColor = XMFLOAT3(0.0f, 0.0f, 0.0f);	// STEP3: 地平線の色
		XMFLOAT3 sunDirection = XMFLOAT3(0.0f, 1.0f, 0.0f);	// STEP4: 地上から太陽へ向かう向き(長さ 1)
		XMFLOAT3 sunColor = XMFLOAT3(0.0f, 0.0f, 0.0f);		// STEP4: 太陽の色
		XMFLOAT3 cloudLitColor = XMFLOAT3(0.0f, 0.0f, 0.0f);	// STEP6: 雲の色(光が当たる側)
		float cloudCoverage = 0.0f;								// STEP6: 雲の量(0 から 1)
		float cloudOpacity = 0.0f;								// STEP6: 雲の不透明度
		float cloudScale = 0.0f;								// STEP6: 雲の大きさ(ノイズの画像の座標の倍率)
		XMFLOAT2 cloudWind = XMFLOAT2(0.0f, 0.0f);				// STEP7: 雲が流れる速さ
		float time = 0.0f;										// STEP7: 雲を流す時計(秒)
		XMFLOAT3 cloudShadeColor = XMFLOAT3(0.0f, 0.0f, 0.0f);	// STEP7: 雲の色(陰の側)
		XMFLOAT3 moonColor = XMFLOAT3(0.0f, 0.0f, 0.0f);		// STEP9: 月の色
		float starAmount = 0.0f;								// STEP9: 星の見える量(0 から 1)
	};
	static_assert(sizeof(SkyData) == 112, "SkyData の大きさは、INCSky.hlsli の SkyData と合わせる");
}
// end namespace basecross
