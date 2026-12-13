/*!
@file VSShadowBasic.hlsl
@brief 影の頂点シェーダー(ピクセルシェーダーは無い)。物の位置を、光から見た位置へ変換して、シャドウマップに深度を書く。
どの物にも使える既定の影(SetCompiledShadowVertexShader を呼ばなければこれ)
*/

// 自由な欄を使わないので、中身の無い UserData を置いてもらう
#define PNT_NO_USER_DATA
#include "INCPNTShaderCommon.hlsli"

float4 main(VSInput input) : SV_POSITION
{
	// ワールドの位置。ライブラリの Shadowmap と同じく、光の進む向きへ少しだけずらして、シャドウマップに描く。
	// 物の表面と、影を比べる深度が、ちょうど同じになって、自分の影が出る(しま模様になる)のを防ぐため
	float3 worldPosition = mul(float4(input.position, 1.0), World).xyz;
	worldPosition += normalize(LightDirection) * ShadowCaster.x;
	// 光から見たビュー×射影で、シャドウマップの位置に変換する。カメラの View・Projection は使わない
	return mul(float4(worldPosition, 1.0), LightViewProjection);
}
