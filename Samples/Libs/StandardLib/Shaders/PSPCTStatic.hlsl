//--------------------------------------------------------------------------------------
// File: PSPCTStatic.hlsl
// PCTStaticDraw用のピクセルシェーダー
// 色 = 頂点の色 × 全体の色 × 画像の色(透明度も掛ける)。光・霧なし
//--------------------------------------------------------------------------------------

#include "SpINCStructs.hlsli"

cbuffer PCTStaticBuffer : register(b0)
{
	float4x4 World : packoffset(c0);
	float4x4 View : packoffset(c4);
	float4x4 Projection : packoffset(c8);
	float4 Diffuse : packoffset(c12);
	float4 UvTransform : packoffset(c13);	//xy=ずらし、zw=拡大
	uint4 Activeflags : packoffset(c14);	//x=画像を読むか、y=乗算か
};

Texture2D g_texture : register(t1);
SamplerState g_sampler : register(s0);

float4 main(PSPCTInput input) : SV_TARGET
{
	float4 result = input.color * Diffuse;
	//画像が無いときは読まない
	if (Activeflags.x) {
		result *= g_texture.Sample(g_sampler, input.tex);
	}
	//乗算は、透明度 a が 1 でふつうの乗算、0 で何も変えない(白を掛ける)
	if (Activeflags.y) {
		result.rgb = lerp(float3(1.0f, 1.0f, 1.0f), result.rgb, saturate(result.a));
	}
	return result;
}
