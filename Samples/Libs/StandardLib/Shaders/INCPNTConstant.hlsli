//--------------------------------------------------------------------------------------
// File: INCPNTConstant.hlsli
// PNTStaticDraw と、骨で動く物の部品で共通の定数バッファとリソース。
// 先頭(c0～c33)の並びは、C++ の StaticLitConstant と同じにする。
// 骨用の頂点シェーダーは、このファイルを include する前に PNT_BONE を定義する(骨の行列が c34 から続く)
//--------------------------------------------------------------------------------------

cbuffer PNTStaticBuffer : register(b0)
{
	float4x4 World : packoffset(c0);
	float4x4 View : packoffset(c4);
	float4x4 Projection : packoffset(c8);
	float4x4 WorldInverseTranspose : packoffset(c12);	//法線用の行列。mul(法線, (float3x3)これ) で、ワールド行列の逆転置と同じ向きに回る
	float4x4 LightViewProjection : packoffset(c16);
	float4 Diffuse : packoffset(c20);					//材質の拡散の色(a=透明度)
	float4 Emissive : packoffset(c21);
	float4 Specular : packoffset(c22);					//xyz=色、w=鋭さ
	float4 UvTransform : packoffset(c23);				//xy=ずらし、zw=拡大
	float4 LightDirection : packoffset(c24);			//光の進む向き
	float4 LightDiffuse : packoffset(c25);
	float4 LightSpecular : packoffset(c26);
	float4 AmbientSky : packoffset(c27);
	float4 AmbientGround : packoffset(c28);
	float4 FogColor : packoffset(c29);
	float4 FogParams : packoffset(c30);					//x=開始距離、y=終了距離、z=霧を使うか
	float4 EyePosition : packoffset(c31);
	float4 ShadowParams : packoffset(c32);				//x=定数のバイアス、y=傾きのバイアス、z=法線方向のずらし(メートル)、w=1/(far-near)
	uint4 Flags : packoffset(c33);						//x=画像を読むか、y=影を受けるか、z=加算で描くか、w=切り抜き(透明度が0.5より小さい所を捨てる)
#ifdef PNT_BONE
	float4x3 Bones[200] : packoffset(c34);
#endif
};

Texture2D g_depthMap : register(t0);
Texture2D g_texture : register(t1);
SamplerState g_sampler : register(s0);
SamplerComparisonState g_depthSampler : register(s1);
