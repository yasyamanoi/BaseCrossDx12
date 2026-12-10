/*!
@file PSBoard.hlsl
@brief 板のピクセルシェーダー。画面の1画素ごとに、色を決める
*/

#include "INCBoard.hlsli"

// STEP2: 明るさの下限(0 から 1)。明るさは、この値から 1 の間で揺れる
static const float MinBrightness = 0.4;

// STEP3: しまの縁をぼかす幅(しま1組を 1 としたときの割合)。ぼかさないと、縁がギザギザに見える
static const float StripeEdge = 0.03;

// STEP3: UV から、しま模様の濃さ(0 なら BaseColor、1 なら AccentColor)を求める
float StripeMask(float2 uv)
{
	// 斜めのしま。u と v を足した値を StripeCount 倍すると、値が 1 増えるごとに、2色1組のしまが進む。
	// Time を引くと、板の上でしまが動く(時間が進むほど、同じ模様が右下へずれていく)
	float phase = (uv.x + uv.y) * StripeCount - Time * StripeSpeed;
	// frac は小数部分(0 以上 1 未満)。0.5 を引いて abs を取ると、0.5 から 0 を通って 0.5 へ、山形に変わる。
	// その真ん中(0.25)を境にすると、2色が半分ずつになる
	float distanceFromCenter = abs(frac(phase) - 0.5);
	return smoothstep(0.25 - StripeEdge, 0.25 + StripeEdge, distanceFromCenter);
}

// STEP4: 第2引数の isFrontFace は、今描いているのが三角形の表か裏かを、GPU が教えてくれる値(表なら true)
float4 main(PSBoardInput input, bool isFrontFace : SV_IsFrontFace) : SV_TARGET
{
	// STEP3: しま模様の色。mask が 0 なら BaseColor、1 なら AccentColor
	float mask = StripeMask(input.uv);
	float3 color = lerp(BaseColor.rgb, AccentColor.rgb, mask);

	// STEP2: 時間に合わせて、0 から 1 の間を行き来する値を作る。
	// sin は -1 から 1 の間を行き来するので、0.5 倍して 0.5 を足すと、0 から 1 になる
	float wave = sin(Time * ColorSpeed) * 0.5 + 0.5;
	// lerp(a, b, t) は、t が 0 なら a、1 なら b、その間なら混ぜた値。明るさを MinBrightness から 1 の間で変える
	float brightness = lerp(MinBrightness, 1.0, wave);

	// STEP4: 光の計算。面の向き(法線)を長さ 1 に直す。頂点から画素へ混ぜられる間に、長さが 1 より短くなることがある
	float3 normal = normalize(input.worldNormal);
	// 板の裏側を描いているときは、法線を逆向きにする。法線は表を向いたままなので、
	// 裏でもそのまま計算すると、表に光が当たっているときは、裏にも当たっているように見えてしまう
	normal = isFrontFace ? normal : -normal;
	// LightDirection は「光が進む向き」。面から光源へ向かう向きは、その逆なので、符号を逆にする
	float3 toLight = -normalize(LightDirection);
	// 面が光源のほうを向いているほど明るい(ランバートの拡散光)。dot は2つの向きの近さで、
	// 同じ向きなら 1、直角なら 0、逆向きなら -1。光源と反対側(負の値)は、光が当たらないので 0 にする
	float diffuse = saturate(dot(normal, toLight));
	// 環境光は、どの向きの面にも届く最低限の明るさ。拡散光は、その残りの分だけを足す(足しても 1 を超えない)
	float3 lighting = Ambient + (1.0 - Ambient) * diffuse * LightColor.rgb;

	return float4(color * brightness * lighting, BaseColor.a);
}
