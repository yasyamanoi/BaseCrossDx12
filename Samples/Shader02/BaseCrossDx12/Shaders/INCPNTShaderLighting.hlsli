/*!
@file INCPNTShaderLighting.hlsli
@brief PNTShaderDraw で描くシェーダー共通の、光・影・霧の計算。
ライブラリの PNTStaticDraw(INCPNTLighting.hlsli)と同じ式にして、ライブラリの箱と見分けがつかない見た目にする。
色 = 画像 x 材質の拡散 x (環境光 + 影の係数 x 拡散の光) + 影の係数 x 鏡面 + 発光 を saturate して、そのあとに霧。
ピクセルシェーダーは、画像から求めた albedo(地の色)と法線を渡して、ComputeLitColor を呼ぶ。
.hlsli は単体ではコンパイルしないファイルなので、ビルドの対象にしない
*/

#include "INCPNTShaderCommon.hlsli"

//--------------------------------------------------------------------------------------
// STEP4: 霧の係数(0 なら霧なし、1 なら霧の色になる)。カメラからの距離で、開始から終了にかけて 0 から 1 に増える
//--------------------------------------------------------------------------------------
float FogFactor(float3 worldPosition)
{
	// 戻す値は、いくつかの場合分けで決まるので、先に 0(霧なし)で用意しておく
	float result = 0.0;
	if (Flags.y != 0)
	{
		float distanceToCamera = length(worldPosition - CameraPosition.xyz);
		float range = FogParams.y - FogParams.x;
		if (range > 0.0)
		{
			result = saturate((distanceToCamera - FogParams.x) / range);
		}
		else
		{
			// 終了が開始より手前(range が 0 以下)のときは、割り算ができないので、開始を越えたら全部霧にする
			result = distanceToCamera >= FogParams.x ? 1.0 : 0.0;
		}
	}
	return result;
}

//--------------------------------------------------------------------------------------
// STEP5: 影の係数(0 なら影の中、1 なら光が当たる)。
// 光から見た位置(lightSpacePosition)を、シャドウマップの上の場所と深度に直し、シャドウマップに書かれた深度と比べる。
// シャドウマップの深度より奥にあれば、手前に何かがあって、光が遮られている(影の中)。
//--------------------------------------------------------------------------------------
float ShadowFactor(float4 lightSpacePosition, float NdotL)
{
	// 影を受けない物と、シャドウマップの外の物は、いつも光が当たる(1)。先に 1 で用意しておく
	float result = 1.0;
	if (Flags.x != 0)
	{
		// 射影した位置を w で割ると、-1~1 の座標(x・y)と、0~1 の深度(z)になる。
		// シャドウマップの場所(uv)は、0~1 で、上が 0。y の向きが逆なので、符号を逆にする
		float3 p = lightSpacePosition.xyz / lightSpacePosition.w;
		float2 uv = float2(0.5 + p.x * 0.5, 0.5 - p.y * 0.5);
		// シャドウマップの外(uv が 0~1 の外)や、光の届く範囲の外(深度が 0~1 の外)は、光が当たるとする
		if (all(uv == saturate(uv)) && p.z > 0.0 && p.z < 1.0)
		{
			// 光に斜めの面ほど、深度の比べ方を甘くする。tan は、法線と光のなす角の正接(NdotL は cos)。
			// 面が光とほぼ平行(NdotL が 0 に近い)と tan が無限大になるので、NdotL の下限と tan の上限を決めておく
			float tanTheta = sqrt(saturate(1.0 - NdotL * NdotL)) / max(NdotL, 0.1);
			float bias = (ShadowParams.x + ShadowParams.y * min(tanTheta, 4.0)) * ShadowParams.w;
			// 比べるのは、サンプラー(SamplerComparisonState)に任せる。周りの4画素を比べて混ぜるので、影の縁が少しぼける
			result = ShadowMap.SampleCmpLevelZero(ShadowSampler, uv, p.z - bias);
		}
	}
	return result;
}

//--------------------------------------------------------------------------------------
// STEP4: 光・霧を計算した色を返す(STEP5 から影も)。
// albedo は、画像 x 材質の拡散。normal はワールドの向きで、長さ 1(裏を描いているときは、呼ぶ側で逆向きにしておく)。
// extraEmissive は、シェーダーが足す発光(ディゾルブの縁など)。材質の発光に足して、光に関係なく光らせる
//--------------------------------------------------------------------------------------
float4 ComputeLitColor(PSInput input, float4 albedo, float3 normal, float3 extraEmissive)
{
	float3 N = normalize(normal);
	// LightDirection は「光が進む向き」。面から光源へ向かう向きは、その逆なので、符号を逆にする
	float3 L = -normalize(LightDirection);
	float3 V = normalize(CameraPosition.xyz - input.worldPosition);

	// 拡散(ランバート)。光源と反対側(NdotL が 0 以下)は光が当たらないので、影の判定も鏡面もしない
	float NdotL = dot(N, L);
	float3 direct = float3(0.0, 0.0, 0.0);
	float3 specular = float3(0.0, 0.0, 0.0);
	if (NdotL > 0.0)
	{
		float shadow = ShadowFactor(input.lightSpacePosition, NdotL);
		direct = shadow * LightDiffuse.rgb * NdotL;
		// 鏡面(ブリン・フォン)。光と視線の真ん中の向き H が、法線に近いほど強い。光の当たる面だけ
		float3 H = normalize(L + V);
		float specularAmount = pow(saturate(dot(N, H)), Specular.w);
		specular = shadow * LightSpecular.rgb * Specular.rgb * specularAmount;
	}

	// 半球の環境光: 法線の上向き成分で、地面の色から空の色へ混ぜる(真上を向く面は空の色、真下は地面の色)
	float3 ambient = lerp(AmbientGround.rgb, AmbientSky.rgb, N.y * 0.5 + 0.5);

	float3 rgb = albedo.rgb * (ambient + direct) + specular + Emissive.rgb + extraEmissive;
	rgb = saturate(rgb);

	// 霧は最後に掛ける。遠いほど霧の色に近づく
	rgb = lerp(rgb, FogColor.rgb, FogFactor(input.worldPosition));
	return float4(rgb, albedo.a);
}
