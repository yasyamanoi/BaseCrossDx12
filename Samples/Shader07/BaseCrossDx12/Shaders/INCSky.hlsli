/*!
@file INCSky.hlsli
@brief 空の色の計算。向き(長さ 1)を渡すと、その向きの空の色を返す(CalculateSkyColor)。
空の値は t6、ノイズの画像は t1、サンプラーは s0。
PNTShaderDraw の共通ファイル(INCPNTShaderCommon.hlsli)を読むシェーダーは、そちらの Tex1・Samp0 を使う
(include の前に PNT_SLOT6_BUFFER を定義する)。読まないシェーダーは、include の前に SKY_STANDALONE を定義する。
.hlsli は単体ではコンパイルしないファイルなので、ビルドの対象にしない
*/

// 霧の共通ファイル(INCFog.hlsli)を FOG_STANDALONE で読んでいるときは、同じ2つがもう宣言されているので、書かない
#if defined(SKY_STANDALONE) && !defined(FOG_STANDALONE)
Texture2D Tex1 : register(t1);		// ノイズの画像
SamplerState Samp0 : register(s0);	// 繰り返して読むサンプラー(LinearWrap)
#endif

// STEP2: 空を描く深度。画面を消した値(1.0)よりわずかに手前にすると、何も描かれていない所だけに描ける。
// PSFog.hlsl は、この近くの深度を空とみなす(INCFog.hlsli の SkyDepthMin)
static const float SkyDepth = 0.99999;

// STEP3: 地平線から上の色の変わり方。大きいほど、地平線の近くで急に真上の色になる
static const float GradientSharpness = 3.0;

// STEP4: 太陽の円の、外側と内側の縁(太陽の向きとの角度の cos。約 2.0 度と約 1.6 度)。間はなめらかにつなぐ
static const float SunOuterCos = 0.99939;
static const float SunInnerCos = 0.99961;
// STEP4: 太陽のまわりのにじみ。内積を何乗するか(大きいほど狭い)と、強さ。狭くて強いものと、広くて弱いものを重ねる
static const float SunGlowSharpness = 220.0;
static const float SunGlowStrength = 0.6;
static const float SunHaloSharpness = 9.0;
static const float SunHaloStrength = 0.25;
// STEP4: この高さ(向きの y)より下では、にじみを弱くして、水平より下を地平線の色にする
static const float SunGlowFadeHeight = 0.2;
// STEP4: 円が水平線の所で切れる縁の、なめらかにする幅(向きの y)
static const float SunDiscFadeHeight = 0.004;

// STEP6: 雲を映すときの、向きの高さの下限。水平の近くで、割り算の結果が大きくなりすぎないようにする
static const float CloudMinHeight = 0.05;
// STEP6: 雲が消え始める高さと、そのまま見える高さ(向きの y)。遠くの雲は、模様が細かくつぶれるので消す
static const float CloudFadeStartHeight = 0.03;
static const float CloudFadeEndHeight = 0.3;
// STEP6: 雲の縁の、なめらかに薄くなる幅(ノイズの値の幅)
static const float CloudEdgeWidth = 0.17;
// STEP6: 2枚目と3枚目を回す行列(約 37 度)。回して重ねると、画像の繰り返しの並びがそろわない
static const float2x2 CloudRotation = float2x2(0.8, -0.6, 0.6, 0.8);
// STEP7: 陰を調べるときに、太陽の側へずらす長さと、濃さの差を明るさにする倍率
static const float CloudLightStep = 0.22;
static const float CloudShadeStrength = 4.0;
// STEP7: 太陽の近くの薄い雲の明るさ。内積を何乗するかと、強さ
static const float CloudGlowSharpness = 14.0;
static const float CloudGlowStrength = 0.6;

// STEP8: 太陽がこの深さ(向きの y)まで沈む間に、にじみと雲の明かりが消える(約 6 度)
static const float SunSetDepth = 0.1;
// STEP9: 月のにじみと雲の明かりの強さ(太陽を 1 とした割合)
static const float MoonGlowRate = 0.35;

// STEP9: 円周率
static const float Pi = 3.14159265;
// STEP9: 星の升の数。立方体の1つの面を、縦横それぞれ この2倍に分ける
static const float StarCellCount = 20.0;
// STEP9: 星の点の半径(面の端から中心までを 1 とした長さ。画面の中央で約 2.5 画素)
static const float StarRadius = 0.0036;
// STEP9: 星の中心を、升の端からどれだけ離すか(升の一辺を 1 とした割合)。点が升の外へはみ出さない値にする
static const float StarMargin = 0.1;
// STEP9: 明るさのでたらめな値を何乗するか。大きいほど、明るい星が少ない
static const float StarRarity = 6.0;
// STEP9: 星が地平線の近くで消える高さ(向きの y)
static const float StarFadeHeight = 0.1;

// STEP9: 太陽の向きの高さ(y)が 0 の近くでは、ずらす長さを短くする。太陽と月の入れ替わりで、明るい側が急に変わらない
static const float CloudLightSwapHeight = 0.17;

// STEP3: 空の値。C++ 側の SkyData(ShaderUserData.h)と、並びを必ず合わせる
struct SkyData
{
	float3 zenithColor;			// STEP3: 真上の色
	float3 horizonColor;		// STEP3: 地平線の色
	float3 sunDirection;		// STEP4: 地上から太陽へ向かう向き(長さ 1)
	float3 sunColor;			// STEP4: 太陽の色
	float3 cloudLitColor;		// STEP6: 雲の色(光が当たる側)
	float cloudCoverage;		// STEP6: 雲の量(0 から 1)
	float cloudOpacity;			// STEP6: 雲の不透明度
	float cloudScale;			// STEP6: 雲の大きさ(ノイズの画像の座標の倍率)
	float2 cloudWind;			// STEP7: 雲が流れる速さ
	float time;					// STEP7: 雲を流す時計(秒)
	float3 cloudShadeColor;		// STEP7: 雲の色(陰の側)
	float3 moonColor;			// STEP9: 月の色
	float starAmount;			// STEP9: 星の見える量(0 から 1)
};

StructuredBuffer<SkyData> SkyBuffer : register(t6);

// STEP2: 空の頂点シェーダー(VSSky)から、ピクセルシェーダー(PSSky)へ渡す値
struct PSSkyInput
{
	float4 position : SV_POSITION;	// 画面上の位置
	float3 direction : TEXCOORD0;	// カメラから見た向き(長さは 1 でない)
};

//--------------------------------------------------------------------------------------
// STEP3: 地平線の色と真上の色を、向きの高さで混ぜる。水平より下は、地平線の色
//--------------------------------------------------------------------------------------
float3 CalculateGradientColor(SkyData sky, float3 direction)
{
	// 地平線の近くで早く変わり、上の方はゆっくり変わる曲線
	float rate = 1.0 - pow(1.0 - saturate(direction.y), GradientSharpness);
	return lerp(sky.horizonColor, sky.zenithColor, rate);
}

//--------------------------------------------------------------------------------------
// STEP8: 太陽が空に出ている強さ。水平より上は 1 で、沈むと 0 になる。STEP9: 月にも使う
//--------------------------------------------------------------------------------------
float CalculateRiseAmount(float3 bodyDirection)
{
	return smoothstep(-SunSetDepth, 0.0, bodyDirection.y);
}

//--------------------------------------------------------------------------------------
// STEP4: 太陽の円と、まわりのにじみを重ねる。STEP9: 向き・色・にじみの強さを受け取って、月にも使う
//--------------------------------------------------------------------------------------
float3 AddSunOrMoon(float3 color, float3 direction, float3 bodyDirection, float3 bodyColor, float glowStrength)
{
	// 向きどうしの内積は、間の角度の cos。太陽の方を向くほど 1 に近い
	float cosAngle = dot(direction, bodyDirection);
	float glow = pow(saturate(cosAngle), SunGlowSharpness) * SunGlowStrength
		+ pow(saturate(cosAngle), SunHaloSharpness) * SunHaloStrength;
	// 色を足すと、青い空では青が先に 1 で頭打ちになり、にじみが水色の輪になる。太陽の色へ混ぜると、そうならない
	color = lerp(color, bodyColor, glow * glowStrength * smoothstep(0.0, SunGlowFadeHeight, direction.y));
	// 円の中は、太陽の色を白に寄せた、明るい色にする。水平より下の部分は見せない
	float disc = smoothstep(SunOuterCos, SunInnerCos, cosAngle) * smoothstep(0.0, SunDiscFadeHeight, direction.y);
	return lerp(color, lerp(bodyColor, float3(1.0, 1.0, 1.0), 0.6), disc);
}

//--------------------------------------------------------------------------------------
// STEP6: 雲の層の上の位置の、ノイズの値(0 から 1)。大きさの違う3枚を重ねる。
// STEP7: 3枚を違う速さで流すので、流れながら形が変わる
//--------------------------------------------------------------------------------------
float CalculateCloudNoise(SkyData sky, float2 position)
{
	float2 flow = sky.cloudWind * sky.time;
	float2 uv1 = (position + flow) * sky.cloudScale;
	float2 uv2 = mul(position + flow * 1.6, CloudRotation) * (sky.cloudScale * 2.3);
	float2 uv3 = mul(CloudRotation, position + flow * 2.2) * (sky.cloudScale * 6.1);
	return Tex1.SampleLevel(Samp0, uv1, 0).r * 0.55
		+ Tex1.SampleLevel(Samp0, uv2, 0).r * 0.30
		+ Tex1.SampleLevel(Samp0, uv3, 0).r * 0.15;
}

//--------------------------------------------------------------------------------------
// STEP7: 雲の色。太陽の側へ少しずらした所より濃い所は、太陽の側の縁なので明るく、薄い所は陰にする。
// STEP9: 夜は、月の側が明るい
//--------------------------------------------------------------------------------------
float3 CalculateCloudColor(SkyData sky, float2 position, float noise, float amount, float3 direction)
{
	// STEP9: 太陽が水平より上なら 1、下なら -1(月の側)。水平の近くは、間の値
	float side = clamp(sky.sunDirection.y / CloudLightSwapHeight, -1.0, 1.0);
	float2 toSun = normalize(sky.sunDirection.xz) * (CloudLightStep * side);
	float lit = saturate(0.5 + (noise - CalculateCloudNoise(sky, position + toSun)) * CloudShadeStrength);
	float3 color = lerp(sky.cloudShadeColor, sky.cloudLitColor, lit);
	// 太陽の近くの薄い雲は、光が透けて明るい。STEP9: 月の近くは、弱く明るい
	float sunGlow = pow(saturate(dot(direction, sky.sunDirection)), CloudGlowSharpness)
		* CalculateRiseAmount(sky.sunDirection);
	float moonGlow = pow(saturate(dot(direction, -sky.sunDirection)), CloudGlowSharpness)
		* CalculateRiseAmount(-sky.sunDirection) * MoonGlowRate;
	float3 glowColor = sky.sunColor * sunGlow + sky.moonColor * moonGlow;
	return color + glowColor * ((1.0 - amount) * CloudGlowStrength);
}

//--------------------------------------------------------------------------------------
// STEP6: 雲を重ねる。見る向きを、頭の上の平らな面(高さ 1)に映した位置で、雲の量を決める
//--------------------------------------------------------------------------------------
float3 AddClouds(SkyData sky, float3 color, float3 direction)
{
	float fade = smoothstep(CloudFadeStartHeight, CloudFadeEndHeight, direction.y);
	if (fade > 0.0)
	{
		float2 position = direction.xz / max(direction.y, CloudMinHeight);
		float noise = CalculateCloudNoise(sky, position);
		// ノイズの値がしきい値を超えた所が雲。雲の量が多いほど、しきい値が下がる
		float threshold = 1.0 - sky.cloudCoverage;
		float amount = smoothstep(threshold, threshold + CloudEdgeWidth, noise);
		if (amount > 0.0)
		{
			float3 cloudColor = CalculateCloudColor(sky, position, noise, amount, direction);
			color = lerp(color, cloudColor, amount * sky.cloudOpacity * fade);
		}
	}
	return color;
}

//--------------------------------------------------------------------------------------
// STEP9: seed ごとに決まる、でたらめな3つの値(0 から 1)。小数の部分だけを残しながら混ぜ合わせると、隣の升とつながりのない値になる
//--------------------------------------------------------------------------------------
float3 CalculateRandom(float3 seed)
{
	float3 p = frac(seed * float3(0.1031, 0.1137, 0.1379));
	p += dot(p, p.yzx + 19.19);
	return frac(float3((p.x + p.y) * p.z, (p.x + p.z) * p.y, (p.y + p.z) * p.x));
}

//--------------------------------------------------------------------------------------
// STEP9: 星の明るさ(0 から 1)。見る向きを細かい升に分けて、升1つに星を1つ置く
//--------------------------------------------------------------------------------------
float CalculateStarLight(float3 direction)
{
	// 向きを、立方体の6つの面に分ける。face は、その面の向き(x, y, z のどれか1つが 1 か -1)
	float3 size = abs(direction);
	float major = max(size.x, max(size.y, size.z));
	float3 face = sign(direction) * step(major, size);
	// 面の上の位置(-1 から 1)。角度で等間隔にすると、升の大きさが面のどこでもほぼ同じになる
	float3 onFace = atan(direction / major) * (4.0 / Pi);
	float2 uv = face.x != 0.0 ? onFace.yz : (face.y != 0.0 ? onFace.xz : onFace.xy);
	float2 position = uv * StarCellCount;
	float2 cell = floor(position);
	// 升と面の番号から、星の位置(x と y)と明るさ(z)を決める
	float3 random = CalculateRandom(float3(cell, dot(face, float3(1.0, 2.0, 3.0))));
	float2 star = cell + lerp(StarMargin, 1.0 - StarMargin, random.xy);
	float distanceToStar = length(position - star) / StarCellCount;
	return smoothstep(StarRadius, 0.0, distanceToStar) * pow(random.z, StarRarity);
}

//--------------------------------------------------------------------------------------
// STEP9: 星を足す。水平より下には出さない
//--------------------------------------------------------------------------------------
float3 AddStars(SkyData sky, float3 color, float3 direction)
{
	if (sky.starAmount > 0.0 && direction.y > 0.0)
	{
		float light = CalculateStarLight(direction) * sky.starAmount;
		color += light * smoothstep(0.0, StarFadeHeight, direction.y);
	}
	return color;
}

//--------------------------------------------------------------------------------------
// STEP3: その向きの空の色。direction は長さ 1
//--------------------------------------------------------------------------------------
float3 CalculateSkyColor(float3 direction)
{
	SkyData sky = SkyBuffer[0];
	float3 color = CalculateGradientColor(sky, direction);
	// STEP9: 星は、月と雲の向こうにあるので、先に足して、月と雲を重ねる
	color = AddStars(sky, color, direction);
	color = AddSunOrMoon(color, direction, sky.sunDirection, sky.sunColor, CalculateRiseAmount(sky.sunDirection));
	// STEP9: 月は、太陽の反対側
	float3 moonDirection = -sky.sunDirection;
	color = AddSunOrMoon(color, direction, moonDirection, sky.moonColor, CalculateRiseAmount(moonDirection) * MoonGlowRate);
	color = AddClouds(sky, color, direction);
	return saturate(color);
}
