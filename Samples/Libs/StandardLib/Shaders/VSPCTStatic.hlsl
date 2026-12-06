//--------------------------------------------------------------------------------------
// File: VSPCTStatic.hlsl
// PCTStaticDraw用の頂点シェーダー(頂点の色・UVの拡大とずらし。光・霧なし)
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

PSPCTInput main(VSPCTInput input)
{
	PSPCTInput result;
	//頂点の位置を変換
	float4 pos = float4(input.position.xyz, 1.0f);
	//ワールド変換
	pos = mul(pos, World);
	//ビュー変換
	pos = mul(pos, View);
	//射影変換
	pos = mul(pos, Projection);
	result.position = pos;
	result.color = input.color;
	//UVは、拡大してからずらす
	result.tex = input.tex * UvTransform.zw + UvTransform.xy;
	return result;
}
