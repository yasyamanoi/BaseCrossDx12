/*!
@file PSDissolveShadow.hlsl
@brief Dissolve の影のピクセルシェーダー。見た目と同じノイズ・同じしきい値で clip して、溶けて消えた所の影も抜く。
色は書かない(シャドウマップは深度だけ)ので、戻り値は無い。頂点シェーダーは VSShadowUV と組む
*/

#include "INCDissolve.hlsli"

void main(ShadowPSInput input)
{
	// PSDissolve.hlsl と同じ式。しきい値を同じにしないと、見た目で消えた所に影だけ残る(clip を忘れたときと同じ)
	float noise = Tex1.Sample(Samp0, input.uv).r;
	// STEP7: 見た目(PSDissolve)と同じく、自由な欄のしきい値に、箱ごとのしきい値を足す
	clip(noise - (User.Threshold + input.threshold));
}
