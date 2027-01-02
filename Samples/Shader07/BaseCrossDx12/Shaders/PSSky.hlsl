/*!
@file PSSky.hlsl
@brief 空のピクセルシェーダー。見ている向きから、空の色を計算する
*/

#define PNT_NO_USER_DATA
// t6 を、画像ではなく、空の値のバッファにする印
#define PNT_SLOT6_BUFFER
#include "INCPNTShaderCommon.hlsli"
#include "INCSky.hlsli"

float4 main(PSSkyInput input) : SV_TARGET
{
	// STEP2: 三角形の中で混ぜた向きは、長さが 1 より短くなるので、画素ごとに 1 にする
	float3 direction = normalize(input.direction);
	return float4(CalculateSkyColor(direction), 1.0);
}
