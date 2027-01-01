/*!
@file VSFullScreen.hlsl
@brief 画面全体を覆う三角形を1枚作る頂点シェーダー。頂点バッファは使わず、頂点の番号から角の位置を決める
*/

// ピクセルシェーダーへ渡す値(PSFog.hlsl の PSFogInput と合わせる)
struct PSFogInput
{
	float4 position : SV_POSITION;	// 画面上の位置
	float2 uv : TEXCOORD0;			// 画面の上の場所(左上が (0, 0)、右下が (1, 1))
};

PSFogInput main(uint vertexId : SV_VertexID)
{
	PSFogInput result;
	// STEP1: 番号 0・1・2 から、uv を (0, 0)・(2, 0)・(0, 2) にする
	result.uv = float2((vertexId << 1) & 2, vertexId & 2);
	// 画面の座標は、左上が (-1, 1)、右下が (1, -1)。uv は下が正、画面の座標は上が正なので、y の向きを逆にする。
	// 三角形は画面の2倍の大きさになり、はみ出した所は描かれないので、画面全体がすき間なく埋まる
	result.position = float4(result.uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
	return result;
}
