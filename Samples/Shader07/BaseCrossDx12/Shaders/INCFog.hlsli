/*!
@file INCFog.hlsli
@brief 霧の計算。画面全体の霧(PSFog)と、半透明の物のシェーダー(PSLitFog・VSParticle)が、同じ関数を使う。
霧の値は t4、ノイズの画像は t1、サンプラーは s0。
PNTShaderDraw の共通ファイル(INCPNTShaderCommon.hlsli)を読むシェーダーは、そちらの Tex1・Samp0 を使う。
読まないシェーダー(PSFog)は、include の前に FOG_STANDALONE を定義する。
.hlsli は単体ではコンパイルしないファイルなので、ビルドの対象にしない
*/

#ifdef FOG_STANDALONE
Texture2D Tex1 : register(t1);		// ノイズの画像
SamplerState Samp0 : register(s0);	// 繰り返して読むサンプラー(LinearWrap)
#endif

// 低い霧の中を調べる点の数。多いほどなめらかになり、そのぶん時間がかかる
static const int LowFogSampleCount = 8;
// 晴れる場所の数の上限(騎士の足元 1 + 詠唱中の範囲 1 + 爆発と魔法 16)。C++ 側の FogClearingCount と合わせる
static const uint FogClearingCount = 18;
// 晴れる場所の縁の、なめらかに薄くなる幅(m)
static const float ClearingEdgeWidth = 1.2;
// STEP5: 深度がこれより奥の画素は、空とみなす。空は SkyDepth(INCSky.hlsli。0.99999)で描き、
// ステージの中の物の深度は、いちばん遠くても 0.995 ほど
static const float SkyDepthMin = 0.9999;
// STEP5: 空の画素の霧を求めるときに、視線を伸ばす長さ(m)。カメラが見える奥の限界と同じ
static const float SkyViewDistance = 1000.0;

// 晴れる場所1つ。C++ 側の FogClearingData(ShaderUserData.h)と、並びを必ず合わせる
struct FogClearingData
{
	float2 center;		// 中心(x と z)
	float radius;		// 半径(m)
	float strength;		// 晴れる強さ(0 から 1)
};

// 霧の値。C++ 側の FogData(ShaderUserData.h)と、並びを必ず合わせる
struct FogData
{
	float4x4 inverseViewProjection;	// 画面の位置と深度から、ワールドの位置に戻す行列
	float3 cameraPosition;			// カメラの位置
	float3 color;					// 霧の色
	float farDensity;				// 遠くの霧の濃さ(1m あたり)
	float farStart;					// 遠くの霧が始まる距離(m)
	float lowDensity;				// 低い霧の濃さ(1m あたり)
	float lowTopY;					// 低い霧の上の高さ(m)
	float lowBottomY;				// 低い霧の床の高さ(m)
	float2 lowMinXZ;				// 低い霧の範囲の、x と z の小さい方(m)
	float2 lowMaxXZ;				// 低い霧の範囲の、x と z の大きい方(m)
	float time;						// 霧を流す時計(秒)
	float2 windVelocity;			// 霧が流れる速さ(m/秒。x と z)
	float noiseSize;				// ノイズの画像1枚ぶんの一辺(m)
	uint clearingCount;				// 晴れる場所の数
	float farTopY;					// STEP5: 空の画素に掛ける遠くの霧の、層の上の高さ(m)
	FogClearingData clearings[FogClearingCount];
};

StructuredBuffer<FogData> FogBuffer : register(t4);

//--------------------------------------------------------------------------------------
// 1つの軸(x・y・z のどれか)で、視線が下限と上限の間を通る区間を返す。
// start は視線の始まり(カメラ)の座標、change は終わり(相手)までに座標が変わる量。
// カメラを 0、相手を 1 とした割合で、x が入る所、y が出る所。通らないときは、出る所が入る所より後にならない
//--------------------------------------------------------------------------------------
float2 FindSpanInRange(float start, float change, float rangeMin, float rangeMax)
{
	float2 span = float2(1.0, 0.0);
	if (abs(change) < 0.001)
	{
		// この軸の向きに進まない視線は、範囲の中なら、全部が中。割り算はしない
		if (start >= rangeMin && start <= rangeMax)
		{
			span = float2(0.0, 1.0);
		}
	}
	else
	{
		// 下限と上限を通る所(割合)を求める。カメラがどちら側にあっても使えるよう、小さい方を入る所にする。
		// 視線の外(0 より前、1 より後)は、切り捨てる
		float toMin = (rangeMin - start) / change;
		float toMax = (rangeMax - start) / change;
		span.x = saturate(min(toMin, toMax));
		span.y = saturate(max(toMin, toMax));
	}
	return span;
}

//--------------------------------------------------------------------------------------
// 視線のうち、低い霧の中を通る区間を返す(割合。x が入る所、y が出る所)
//--------------------------------------------------------------------------------------
float2 FindLowFogSpan(FogData fog, float3 ray)
{
	float2 span = FindSpanInRange(fog.cameraPosition.y, ray.y, fog.lowBottomY, fog.lowTopY);

	// x と z でも区切って、低い霧を箱の形にする。3つの区間が重なる所だけが、箱の中。
	// 入る所はいちばん後のもの、出る所はいちばん前のものを使う
	float2 spanX = FindSpanInRange(fog.cameraPosition.x, ray.x, fog.lowMinXZ.x, fog.lowMaxXZ.x);
	float2 spanZ = FindSpanInRange(fog.cameraPosition.z, ray.z, fog.lowMinXZ.y, fog.lowMaxXZ.y);
	span.x = max(span.x, max(spanX.x, spanZ.x));
	span.y = min(span.y, min(spanX.y, spanZ.y));
	return span;
}

//--------------------------------------------------------------------------------------
// その場所の霧の濃淡(平均が約 1)。大きさと流れる向きの違う2枚のノイズを掛け合わせると、形が変わり続ける
//--------------------------------------------------------------------------------------
float CalculateFogNoise(FogData fog, float3 position)
{
	// ワールドの x と z で読むので、カメラを回しても模様は地面に残る。高さでも少しずらすと、板のように見えにくい
	float2 flow = fog.windVelocity * fog.time;
	float2 uv1 = (position.xz + position.y * float2(0.8, 0.6) - flow) / fog.noiseSize;
	// 2枚目は、x と z を入れ替えて、細かくして、別の向きへ流す
	float2 uv2 = (position.zx - position.y * float2(0.5, 0.7) + flow.yx * 0.6) / (fog.noiseSize * 0.43);
	// ピクセルの周りを使わない SampleLevel で読む(繰り返しの中や、頂点シェーダーでも使える)
	float noise1 = Tex1.SampleLevel(Samp0, uv1, 0).r;
	float noise2 = Tex1.SampleLevel(Samp0, uv2, 0).r;
	// どちらも平均が 0.5 なので、掛けると平均が約 0.25。4倍して平均を 1 にする
	return noise1 * noise2 * 4.0;
}

//--------------------------------------------------------------------------------------
// その場所に残る低い霧の割合(1 ならそのまま、0 なら全部晴れる)
//--------------------------------------------------------------------------------------
float CalculateClearingRemain(FogData fog, float2 positionXZ)
{
	float remain = 1.0;
	[loop]
	for (uint index = 0; index < fog.clearingCount; index++)
	{
		FogClearingData clearing = fog.clearings[index];
		float distanceToCenter = length(positionXZ - clearing.center);
		float amount = clearing.strength * (1.0 - smoothstep(clearing.radius - ClearingEdgeWidth, clearing.radius, distanceToCenter));
		// 重なった所は、残る割合を掛け合わせる。強さを足すと 1 を超えてしまう
		remain *= 1.0 - amount;
	}
	return remain;
}

//--------------------------------------------------------------------------------------
// 視線の上にある低い霧の濃さの合計
//--------------------------------------------------------------------------------------
float CalculateLowFogThickness(FogData fog, float3 worldPosition)
{
	float thickness = 0.0;
	float3 ray = worldPosition - fog.cameraPosition;
	float rayLength = length(ray);
	float2 span = FindLowFogSpan(fog, ray);
	// 重ならないときは、出る所が入る所より前になるので、長さは 0 にする
	float insideLength = max(0.0, span.y - span.x) * rayLength;
	if (fog.lowDensity > 0.0 && insideLength > 0.0)
	{
		// 区間を同じ長さに分けて、それぞれの真ん中を調べる(レイマーチング)
		float stepLength = insideLength / LowFogSampleCount;
		float3 direction = ray / rayLength;
		float3 enterPosition = fog.cameraPosition + ray * span.x;
		for (int i = 0; i < LowFogSampleCount; i++)
		{
			float3 position = enterPosition + direction * (stepLength * (i + 0.5));
			// 床に近いほど濃く、上の高さで 0 になる
			float heightFade = saturate((fog.lowTopY - position.y) / (fog.lowTopY - fog.lowBottomY));
			thickness += heightFade * CalculateFogNoise(fog, position) * CalculateClearingRemain(fog, position.xz);
		}
		thickness *= fog.lowDensity * stepLength;
	}
	return thickness;
}

//--------------------------------------------------------------------------------------
// 霧の量(0 なら霧なし、1 なら霧の色だけ)。worldPosition は、見えている物の位置
//--------------------------------------------------------------------------------------
float CalculateFogAmount(float3 worldPosition)
{
	FogData fog = FogBuffer[0];
	float distanceToCamera = length(worldPosition - fog.cameraPosition);
	float farThickness = fog.farDensity * max(0.0, distanceToCamera - fog.farStart);
	// 霧を通り抜けて残る光の割合は、exp(-濃さの合計)。2つの霧は、指数の中の足し算でまとまる
	return 1.0 - exp(-(farThickness + CalculateLowFogThickness(fog, worldPosition)));
}

//--------------------------------------------------------------------------------------
// STEP5: 空の画素の霧の量。worldPosition は、その画素の視線の先(ずっと遠く)の位置。
// 空までの距離で決めると、空が全部霧の色になる。遠くの霧は地面から farTopY の高さまでの層にあるとして、
// 視線がその層の中を通る長さで決める。上を向くほど短いので、上の空は晴れる
//--------------------------------------------------------------------------------------
float CalculateSkyFogAmount(float3 worldPosition)
{
	FogData fog = FogBuffer[0];
	float3 ray = normalize(worldPosition - fog.cameraPosition) * SkyViewDistance;
	// 層の下は区切らない。水平より下を向く視線は、全部が層の中になって、霧に溶ける
	float2 span = FindSpanInRange(fog.cameraPosition.y, ray.y, -SkyViewDistance, fog.farTopY);
	float insideLength = max(0.0, span.y - span.x) * SkyViewDistance;
	float farThickness = fog.farDensity * max(0.0, insideLength - fog.farStart);
	return 1.0 - exp(-(farThickness + CalculateLowFogThickness(fog, worldPosition)));
}
