/*!
@file VSSky.hlsl
@brief 空の頂点シェーダー。球をカメラのまわりに置いて、深度を一番奥にそろえる
*/

#define PNT_NO_USER_DATA
// t6 を、画像ではなく、空の値のバッファにする印
#define PNT_SLOT6_BUFFER
#include "INCPNTShaderCommon.hlsli"
#include "INCSky.hlsli"

PSSkyInput main(VSInput input)
{
	PSSkyInput result;
	// STEP2: 頂点の向きをカメラの位置に足すと、どこへ歩いても、球の中心はカメラのままになる(空に近づけない)。
	// ワールド行列は使わないので、球の大きさや位置は関係ない
	float3 world = CameraPosition.xyz + input.position;
	result.position = mul(mul(float4(world, 1.0), View), Projection);
	// STEP2: 深度(z / w)を、一番奥のわずかに手前にそろえる。先に描かれた物があれば、空は描かれない
	result.position.z = result.position.w * SkyDepth;
	// STEP2: 頂点の向き(球の中心から頂点へ)が、そのままカメラから見た向きになる
	result.direction = input.position;
	return result;
}
