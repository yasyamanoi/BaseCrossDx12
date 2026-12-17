/*!
@file VSInstanceShadow.hlsl
@brief 影の頂点シェーダー(インスタンス描画版。ピクセルシェーダーは無い)。箱ごとのワールド行列で、光から見た位置へ変換して、シャドウマップに深度を書く。
VSShadowBasic と違うのは、ワールド行列を、定数バッファの World ではなく、箱ごとのデータから読むところだけ
*/

#include "INCInstance.hlsli"

float4 main(VSInput input, uint instanceId : SV_InstanceID) : SV_POSITION
{
	// ワールドの位置。VSShadowBasic と同じく、光の進む向きへ少しずらして、シャドウマップに描く
	float3 worldPosition = mul(float4(input.position, 1.0), LoadInstance(instanceId).World).xyz;
	worldPosition += normalize(LightDirection) * ShadowCaster.x;
	// 光から見たビュー×射影で、シャドウマップの位置に変換する
	return mul(float4(worldPosition, 1.0), LightViewProjection);
}
