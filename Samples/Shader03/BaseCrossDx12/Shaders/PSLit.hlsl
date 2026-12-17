/*!
@file PSLit.hlsl
@brief Lit のピクセルシェーダー。t0 の画像に、ライブラリの箱(PNTStaticDraw)と同じ光・霧を当てる
*/

#include "INCLit.hlsli"

float4 main(PSInput input) : SV_TARGET
{
	// 画像(t0)に、材質の拡散の色を掛ける。ライブラリの箱は、UV の端で画像を繰り返さない(LinearClamp)ので、s1 を使う
	// STEP3: 箱ごとの色も掛ける。箱ごとのデータを使わない頂点シェーダー(VSLit)は、白を入れるので、掛けても変わらない
	float4 albedo = Diffuse * input.instanceColor * Tex0.Sample(Samp1, input.uv);
	// 光・影・霧の計算は、共通ファイルに任せる。発光を足さないので、float3(0, 0, 0)
	return ComputeLitColor(input, albedo, input.worldNormal, float3(0.0, 0.0, 0.0));
}
