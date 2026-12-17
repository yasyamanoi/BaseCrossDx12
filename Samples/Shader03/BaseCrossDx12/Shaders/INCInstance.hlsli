/*!
@file INCInstance.hlsli
@brief インスタンス描画のシェーダー(VSInstanceLit・VSInstanceShadow・VSInstanceShadowUV)の共通部分。
箱ごとのデータ(位置・大きさのワールド行列など)を StructuredBuffer で読み、SV_InstanceID で、描いている箱の番号を知る。
.hlsli は単体ではコンパイルしないファイルなので、ビルドの対象にしない
*/

// STEP1: インスタンス描画のシェーダーは、自由な欄(UserData)を読まない。中身の無い UserData を置いてもらう
#define PNT_NO_USER_DATA
// STEP1: t5 を、画像ではなく、箱ごとのデータのバッファにする印。
// 同じ t5 に、画像(Texture2D)とバッファ(StructuredBuffer)の2つの型は置けないので、
// 共通ファイル(INCPNTShaderCommon.hlsli)は、この印があるとき、t5 の画像(Tex5)を宣言しない。
// そのかわり、このシェーダーで使える画像は、t0~t4・t6・t7 の7枚になる
#define PNT_INSTANCE_BUFFER

#include "INCPNTShaderCommon.hlsli"

//--------------------------------------------------------------------------------------
// STEP1: 箱1つぶんのデータ。C++ 側の InstanceData(ShaderUserData.h)と、並びを必ず合わせる。
// StructuredBuffer は、定数バッファと違い、16 バイトの区切り(レジスタ)が無い。
// 変数は、宣言した順に、すき間なく並ぶ(行列の 64 バイトの次に、すぐ次の変数が続く)。
// 並びがずれたままビルドが通ると、画面がおかしくなるので、C++ 側は static_assert で大きさと位置を確かめている
//--------------------------------------------------------------------------------------
struct InstanceData
{
	float4x4 World;		// STEP1: ワールド行列(C++ 側で転置して書いてある)
	float4 Color;		// STEP3: 箱の色(材質の色と、画像に掛ける)
	float Threshold;	// STEP7: 溶けるしきい値(ノイズの値がこれより小さい所が消える)
};

// STEP1: 箱ごとのデータの並び。t5 に、InstanceBuffer の SRV を置く(PNTShaderDraw が、SetInstanceBuffer で渡されたバッファを置く)
StructuredBuffer<InstanceData> Instances : register(t5);

//--------------------------------------------------------------------------------------
// STEP1: instanceId 番目の箱のデータを返す。
// SV_InstanceID は、描く命令(DrawIndexedInstanced)の中で、0 から数えた箱の番号。
// STEP5: 1個ずつ描くとき(命令1回につき箱1個)は、毎回 0 になるので、最初の箱の番号(Flags.z)を足す。
// 命令の最後の引数 StartInstanceLocation は、SV_InstanceID には足されない(頂点バッファの、箱ごとの値の読み出しにだけ使われる)ので、
// 番号は、定数バッファで渡す。まとめて描くときは、Flags.z が 0 なので、足しても変わらない
//--------------------------------------------------------------------------------------
InstanceData LoadInstance(uint instanceId)
{
	return Instances[instanceId + Flags.z];
}

//--------------------------------------------------------------------------------------
// STEP1: 頂点シェーダーの共通の仕事(インスタンス版)。位置と法線を、箱ごとのワールド行列で世界へ変換する。
// 法線は、ワールド行列の左上 3x3 で回して、長さを 1 に直す。
// 今までの TransformVertex は、法線を、法線用の行列(逆転置)で回していたが、ここでは使わない。
// 箱は回さず、拡大・縮小は軸に沿っているだけなので、面の向きは、行列で回しても、長さを 1 に直せば、ずれないため
//--------------------------------------------------------------------------------------
PSInput TransformInstanceVertex(uint instanceId, float3 localPosition, float3 localNormal, float2 uv)
{
	InstanceData instance = LoadInstance(instanceId);
	float4 world = mul(float4(localPosition, 1.0), instance.World);
	float3 worldNormal = normalize(mul(localNormal, (float3x3)instance.World));
	// 画面の位置と、影を比べる位置は、今までの頂点シェーダーと同じ仕事なので、共通ファイルの関数に任せる
	PSInput result = TransformWorldVertex(world, worldNormal, uv);
	// STEP3: 箱の色を、ピクセルシェーダーへ渡す
	result.instanceColor = instance.Color;
	// STEP7: 箱の溶けるしきい値を、ピクセルシェーダーへ渡す
	result.instanceThreshold = instance.Threshold;
	return result;
}
