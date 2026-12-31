/*!
@file PSSurface.hlsl
@brief 床と動かない箱のピクセルシェーダー。画素のワールド座標を使って、面の色に、跡・詠唱の魔法陣・魔法の範囲を重ねる。
板を足さないので、面と重なった面の取り合い(ちらつき)が起きない。
跡は地の色に「掛ける」(光と影が、跡にも当たる)。魔法陣は発光に「足す」(影の中でも光る)。
範囲は、地の色を範囲の色の発光に「入れ替える」(どんな色の床でも、影の中でも、同じ赤に見える)。
重ねる計算は INCSurface.hlsli にある(溶ける壁と箱の PSDissolve と同じ物)。
テクスチャは、t0 が床や箱の画像、t2 が跡の画像、t3 が魔法陣の画像。重ねる値は t6、跡のデータは t7
*/

// t6 と t7 は、画像ではなく、重ねる値と跡のデータのバッファにする
#define PNT_SLOT6_BUFFER
#define PNT_SLOT7_BUFFER
// このシェーダーは、自由な欄を使わない
#define PNT_NO_USER_DATA
#include "INCPNTShaderLighting.hlsli"
#include "INCSurface.hlsli"

float4 main(PSInput input) : SV_TARGET
{
	// 地の色は、PSLit と同じ。跡も魔法も無ければ、PSLit と同じ色になる
	float4 albedo = Diffuse * input.instanceColor * Tex0.Sample(Samp1, input.uv);
	float3 glow;
	ApplySurfaceOverlay(input.worldPosition, normalize(input.worldNormal), albedo.rgb, glow);
	return ComputeLitColor(input, albedo, input.worldNormal, glow);
}
