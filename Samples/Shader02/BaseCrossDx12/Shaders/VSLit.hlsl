/*!
@file VSLit.hlsl
@brief Lit の頂点シェーダー。位置と法線をワールドへ変換するだけ。
どのピクセルシェーダーとも組み合わせられる(PSLit のほか、STEP6 では PSDissolve と組む)。
共通ファイル(INCPNTShaderCommon.hlsli)の PSInput を渡すので、PSInput を受け取るピクセルシェーダーとは形が合う
*/

#include "INCLit.hlsli"

PSInput main(VSInput input)
{
	return TransformVertex(input.position, input.normal, input.uv);
}
