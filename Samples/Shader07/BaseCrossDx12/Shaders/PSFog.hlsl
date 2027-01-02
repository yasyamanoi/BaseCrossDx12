/*!
@file PSFog.hlsl
@brief 画面全体に霧を重ねるピクセルシェーダー。深度からワールドの位置を求めて、霧の量を計算する。
画面の色は読まない。(霧の色 × 量, 量) を返し、今の色と混ぜるのは、ブレンドの設定に任せる
*/

// PNTShaderDraw の共通ファイルを読まないので、ノイズの画像とサンプラーは INCFog.hlsli で宣言する
#define FOG_STANDALONE
#include "INCFog.hlsli"

Texture2D Tex0 : register(t0);	// 画面の深度

// 頂点シェーダーから受け取る値(VSFullScreen.hlsl と合わせる)
struct PSFogInput
{
	float4 position : SV_POSITION;	// 画面上の位置(ピクセルの番号 + 0.5)
	float2 uv : TEXCOORD0;			// 画面の上の場所(左上が (0, 0)、右下が (1, 1))
};

// 画面の場所(uv)と深度から、ワールドの位置を求める
float3 ReconstructWorldPosition(float2 uv, float depth)
{
	// 画面の座標は -1~1 で、上が正。uv は下が正なので、y の向きを逆にする
	float4 clipPosition = float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, depth, 1.0);
	float4 world = mul(clipPosition, FogBuffer[0].inverseViewProjection);
	// 射影するときに w で割っているので、戻すときも w で割る
	return world.xyz / world.w;
}

float4 main(PSFogInput input) : SV_TARGET
{
	// このピクセルの深度を、番号を指定してそのまま読む(混ぜ合わせないので、サンプラーは使わない)。
	// 空の所は一番奥の近くで、同じ式で遠くの位置になる
	float depth = Tex0.Load(int3(input.position.xy, 0)).r;
	float3 worldPosition = ReconstructWorldPosition(input.uv, depth);
	float amount;
	// STEP5: 空の画素とほかの画素で、霧の量の求め方を分ける。
	// [branch] を付けた if は、当てはまる側だけを計算する。?: で書くと、全部の画素で両方を計算する
	[branch]
	if (depth >= SkyDepthMin)
	{
		amount = CalculateSkyFogAmount(worldPosition);
	}
	else
	{
		amount = CalculateFogAmount(worldPosition);
	}
	// このブレンドは、色に不透明度を掛けてから渡す形
	return float4(FogBuffer[0].color * amount, amount);
}
