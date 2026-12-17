/*!
@file VSInstanceShadowUV.hlsl
@brief 影の頂点シェーダー(インスタンス描画版)。位置を光から見た位置へ変換し、UV と、箱ごとの溶けるしきい値を、ピクセルシェーダー(PSDissolveShadow)へ渡す。
VSShadowUV のインスタンス版。見た目と同じ箱ごとのしきい値で clip しないと、見た目で溶けた壁の影だけが残る
*/

#include "INCInstance.hlsli"

ShadowPSInput main(VSInput input, uint instanceId : SV_InstanceID)
{
	InstanceData instance = LoadInstance(instanceId);
	ShadowPSInput result;
	float3 worldPosition = mul(float4(input.position, 1.0), instance.World).xyz;
	worldPosition += normalize(LightDirection) * ShadowCaster.x;
	result.position = mul(float4(worldPosition, 1.0), LightViewProjection);
	result.uv = input.uv;
	result.threshold = instance.Threshold;
	return result;
}
