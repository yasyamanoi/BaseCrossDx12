//--------------------------------------------------------------------------------------
// File: VSPNTStatic.hlsl
// PNTStaticDraw用の頂点シェーダー(光・影・霧の計算は INCPNTLighting.hlsli)
//--------------------------------------------------------------------------------------

#include "INCPNTLighting.hlsli"

struct VSPNTInput
{
	float4 position : POSITION;
	float3 normal : NORMAL;
	float2 tex : TEXCOORD;
};

PSPNTLitInput main(VSPNTInput input)
{
	//ワールド位置
	float3 worldPos = mul(float4(input.position.xyz, 1.0f), World).xyz;
	//法線は、ワールド行列の逆転置で回す(縮尺が縦横で違っても正しい)
	float3 worldNormal = mul(input.normal, (float3x3)WorldInverseTranspose);
	return PNTMakeLitOutput(worldPos, worldNormal, input.tex);
}
