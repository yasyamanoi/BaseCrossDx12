//--------------------------------------------------------------------------------------
// File: VSPNTBone.hlsl
// PNTBoneDraw・PNTModelDraw用の頂点シェーダー(骨4本のスキニング。光・影・霧の計算は INCPNTLighting.hlsli)
// ピクセルシェーダーは PNTStaticDraw と共通の PSPNTStatic
//--------------------------------------------------------------------------------------

#define PNT_BONE
#include "INCPNTLighting.hlsli"

struct VSPNTBoneInput
{
	float4 position : POSITION;
	float3 normal : NORMAL;
	float2 tex : TEXCOORD0;
	uint4 indices : BLENDINDICES0;
	float4 weights : BLENDWEIGHT0;
};

PSPNTLitInput main(VSPNTBoneInput input)
{
	//骨で動かす(モデルの空間のまま)
	float4x3 skinning = 0;
	[unroll]
	for (int i = 0; i < 4; i++)
	{
		skinning += Bones[input.indices[i]] * input.weights[i];
	}
	float3 skinnedPos = mul(float4(input.position.xyz, 1.0f), skinning);
	float3 skinnedNormal = mul(input.normal, (float3x3)skinning);
	//ワールド位置
	float3 worldPos = mul(float4(skinnedPos, 1.0f), World).xyz;
	//法線は、ワールド行列の逆転置で回す(縮尺が縦横で違っても正しい)
	float3 worldNormal = mul(skinnedNormal, (float3x3)WorldInverseTranspose);
	return PNTMakeLitOutput(worldPos, worldNormal, input.tex);
}
