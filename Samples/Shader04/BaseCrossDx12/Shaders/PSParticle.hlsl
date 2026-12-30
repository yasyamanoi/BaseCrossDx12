/*!
@file PSParticle.hlsl
@brief 粒のピクセルシェーダー。画像に色を掛けるだけで、光と影は受けない
*/

#include "INCParticle.hlsli"

float4 main(PSInput input) : SV_TARGET
{
	// UV の端で画像を繰り返さない s1(LinearClamp)で読む
	float4 color = Tex0.Sample(Samp1, input.uv) * input.instanceColor;

	// STEP2: 霧。加算では、霧の色に近づけると、霧の色を足すことになって、遠くの粒が明るくなってしまう。
	// そこで、霧が濃いほど、足す量を減らす
	color.rgb *= 1.0 - FogFactor(input.worldPosition);
	return color;
}
