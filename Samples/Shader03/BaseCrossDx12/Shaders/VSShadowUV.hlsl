/*!
@file VSShadowUV.hlsl
@brief 影の頂点シェーダー。位置を光から見た位置へ変換し、UV をピクセルシェーダーへ渡す(位置と UV を渡すだけ)。
ピクセルシェーダーで画像を読んで clip したい物(PSDissolveShadow など)と組む。どの物にも使える。
VSShadowBasic との違いは、UV を渡すかどうかだけ
*/

// 自由な欄を使わないので、中身の無い UserData を置いてもらう(ピクセルシェーダー側で、自由な欄を読むのは自由)
#define PNT_NO_USER_DATA
#include "INCPNTShaderCommon.hlsli"

ShadowPSInput main(VSInput input)
{
	ShadowPSInput result;
	// VSShadowBasic と同じ変換(光の進む向きへ少しずらして、光から見たビュー×射影へ)
	float3 worldPosition = mul(float4(input.position, 1.0), World).xyz;
	worldPosition += normalize(LightDirection) * ShadowCaster.x;
	result.position = mul(float4(worldPosition, 1.0), LightViewProjection);
	result.uv = input.uv;
	// STEP7: 箱ごとのしきい値は使わないので 0 にする(PSDissolveShadow が、自由な欄のしきい値に足しても変わらない)
	result.threshold = 0.0;
	return result;
}
