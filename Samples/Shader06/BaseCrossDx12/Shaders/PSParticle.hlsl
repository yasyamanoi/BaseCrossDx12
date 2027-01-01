/*!
@file PSParticle.hlsl
@brief 粒のピクセルシェーダー。画像に色を掛けるだけで、光と影は受けない
*/

#include "INCParticle.hlsli"

float4 main(PSInput input) : SV_TARGET
{
	// UV の端で画像を繰り返さない s1(LinearClamp)で読む
	// STEP5: 霧は、頂点シェーダー(VSParticle)が色に掛けてある
	return Tex0.Sample(Samp1, input.uv) * input.instanceColor;
}
