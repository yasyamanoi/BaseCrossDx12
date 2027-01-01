/*!
@file PSLitFog.hlsl
@brief 半透明の球のピクセルシェーダー。PSLit と同じ色に、画面全体の霧と同じ計算の霧を掛ける
*/

// t4 を、画像ではなく、霧の値のバッファにする印
#define PNT_SLOT4_BUFFER
#include "INCLit.hlsli"
#include "INCFog.hlsli"

float4 main(PSInput input) : SV_TARGET
{
	float4 albedo = Diffuse * input.instanceColor * Tex0.Sample(Samp1, input.uv);
	float4 color = ComputeLitColor(input, albedo, input.worldNormal, float3(0.0, 0.0, 0.0));
	// STEP5: 半透明の物は、画面の霧を描いたあとに描くので、自分で霧を掛ける
	color.rgb = lerp(color.rgb, FogBuffer[0].color, CalculateFogAmount(input.worldPosition));
	// このブレンドは、色に不透明度を掛けてから渡す形
	color.rgb *= color.a;
	return color;
}
