//--------------------------------------------------------------------------------------
// File: PSPNTStatic.hlsl
// PNTStaticDraw用のピクセルシェーダー(光・影・霧の計算は INCPNTLighting.hlsli)
//--------------------------------------------------------------------------------------

#include "INCPNTLighting.hlsli"

float4 main(PSPNTLitInput input) : SV_TARGET
{
	return PNTComputeLitColor(input);
}
