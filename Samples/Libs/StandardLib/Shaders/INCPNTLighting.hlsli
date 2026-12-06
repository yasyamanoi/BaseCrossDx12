//--------------------------------------------------------------------------------------
// File: INCPNTLighting.hlsli
// PNTStaticDraw と、骨で動く物の部品で共通の、光・影・霧の計算。
// 頂点シェーダーは、ワールド位置とワールド法線を作って PNTMakeLitOutput を呼ぶ。
// ピクセルシェーダーは PNTComputeLitColor を呼ぶ。
// 色 = 画像 x 材質の拡散 x (環境光 + 影の係数 x 拡散の光) + 影の係数 x 鏡面 + 発光 (saturate)。そのあと霧
//--------------------------------------------------------------------------------------

#include "INCPNTConstant.hlsli"

//切り抜きの材質(Flags.w が 0 以外)で、色の透明度がこの値より小さい所は描かない(glTF の MASK の既定と同じ)
static const float PNTAlphaCutoff = 0.5f;

struct PSPNTLitInput
{
	float4 position : SV_POSITION;
	float3 worldPos : TEXCOORD0;
	float3 worldNormal : TEXCOORD1;
	float2 tex : TEXCOORD2;
	float4 lightSpacePos : TEXCOORD3;
};

//--------------------------------------------------------------------------------------
// 頂点シェーダー用: ワールド位置とワールド法線から、ピクセルシェーダーへの入力を作る
//--------------------------------------------------------------------------------------
PSPNTLitInput PNTMakeLitOutput(float3 worldPos, float3 worldNormal, float2 tex)
{
	PSPNTLitInput result;
	float3 N = normalize(worldNormal);
	result.position = mul(mul(float4(worldPos, 1.0f), View), Projection);
	result.worldPos = worldPos;
	result.worldNormal = N;
	result.tex = tex * UvTransform.zw + UvTransform.xy;
	//影の判定用: 光に斜めの面ほど、法線の向きに少しずらして光から見た位置を求める(影のずれを防ぐ)
	float NdotL = saturate(dot(N, -LightDirection.xyz));
	float3 shadowPos = worldPos + N * (ShadowParams.z * (1.0f - NdotL));
	result.lightSpacePos = mul(float4(shadowPos, 1.0f), LightViewProjection);
	return result;
}

//--------------------------------------------------------------------------------------
// 影の係数(0=影の中、1=光が当たる)。影の地図は2x2のハードウェアのぼかしで比べる
//--------------------------------------------------------------------------------------
float PNTShadowFactor(float4 lightSpacePos, float NdotL)
{
	float result = 1.0f;
	if (Flags.y != 0) {
		float3 p = lightSpacePos.xyz / lightSpacePos.w;
		float2 uv = float2(0.5f + p.x * 0.5f, 0.5f - p.y * 0.5f);
		//影の地図の外は光が当たるとする
		if (all(uv == saturate(uv)) && p.z > 0.0f && p.z < 1.0f) {
			//光に斜めの面ほど、深度の比べ方を甘くする(tan が大きいほど)
			float tanTheta = sqrt(saturate(1.0f - NdotL * NdotL)) / max(NdotL, 0.1f);
			float bias = (ShadowParams.x + ShadowParams.y * min(tanTheta, 4.0f)) * ShadowParams.w;
			result = g_depthMap.SampleCmpLevelZero(g_depthSampler, uv, p.z - bias);
		}
	}
	return result;
}

//--------------------------------------------------------------------------------------
// 霧の係数(0=霧なし、1=霧の色)。カメラからの距離で決める
//--------------------------------------------------------------------------------------
float PNTFogFactor(float3 worldPos)
{
	float result = 0.0f;
	if (FogParams.z != 0.0f) {
		float dist = length(worldPos - EyePosition.xyz);
		float range = FogParams.y - FogParams.x;
		if (range > 0.0f) {
			result = saturate((dist - FogParams.x) / range);
		}
		else {
			result = dist >= FogParams.x ? 1.0f : 0.0f;
		}
	}
	return result;
}

//--------------------------------------------------------------------------------------
// ピクセルシェーダー用: 光・影・霧を計算した色
//--------------------------------------------------------------------------------------
float4 PNTComputeLitColor(PSPNTLitInput input)
{
	float3 N = normalize(input.worldNormal);
	float3 L = -normalize(LightDirection.xyz);
	float3 V = normalize(EyePosition.xyz - input.worldPos);
	//画像 x 材質の拡散(画像が無いときは読まない)
	float4 albedo = Diffuse;
	if (Flags.x) {
		albedo *= g_texture.Sample(g_sampler, input.tex);
	}
	//切り抜きの材質: 透明度が境目より小さい所は捨てる。描く所は不透明にする
	if (Flags.w != 0) {
		clip(albedo.a - PNTAlphaCutoff);
		albedo.a = 1.0f;
	}
	//拡散(ランバート)。光の当たらない面(NdotL が 0 以下)は、影の判定も鏡面もしない
	float NdotL = dot(N, L);
	float shadow = 0.0f;
	float3 direct = float3(0.0f, 0.0f, 0.0f);
	float3 specular = float3(0.0f, 0.0f, 0.0f);
	if (NdotL > 0.0f) {
		shadow = PNTShadowFactor(input.lightSpacePos, NdotL);
		direct = shadow * LightDiffuse.rgb * NdotL;
		//鏡面(ブリン・フォン)。光の当たる面だけ
		float3 H = normalize(L + V);
		float specularAmount = pow(saturate(dot(N, H)), Specular.w);
		specular = shadow * LightSpecular.rgb * Specular.rgb * specularAmount;
	}
	//半球の環境光: 法線の上向き成分で、地面の色から空の色へ混ぜる
	float3 ambient = lerp(AmbientGround.rgb, AmbientSky.rgb, N.y * 0.5f + 0.5f);
	float3 rgb = albedo.rgb * (ambient + direct) + specular + Emissive.rgb;
	rgb = saturate(rgb);
	//霧は最後に掛ける。加算で描くときは、遠いほど何も足さない(黒へ)
	float3 fogTarget = Flags.z ? float3(0.0f, 0.0f, 0.0f) : FogColor.rgb;
	rgb = lerp(rgb, fogTarget, PNTFogFactor(input.worldPos));
	return float4(rgb, albedo.a);
}
