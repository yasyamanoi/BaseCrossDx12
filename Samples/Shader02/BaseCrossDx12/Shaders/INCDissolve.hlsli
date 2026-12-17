/*!
@file INCDissolve.hlsli
@brief Dissolve の共通部分(Dissolve 専用の値 UserData)。
PSDissolve.hlsl と、STEP8 の PSDissolveShadow.hlsl が include する(ピクセルシェーダーだけが、この自由な欄を読む)。
頂点シェーダー(VSLit・VSShadowUV)は、自由な欄を読まない。定数バッファの共通の欄は、どの .hlsli で作っても同じ並びなので、
頂点シェーダーが UserData の違う .hlsli で作られていても、ピクセルシェーダーと組み合わせて問題ない。
.hlsli は単体ではコンパイルしないファイルなので、ビルドの対象にしない
*/

// STEP6: Dissolve 専用の値。SetUserData で渡す。C++ 側は DissolveUserData(ShaderUserData.h)で、並びを必ず合わせる。
// テクスチャは、t0 が箱の画像、t1 がノイズの画像
struct UserData
{
	float Threshold;	// c0 の x: しきい値。ノイズの値がこれより小さい所が消える。大きいほど、たくさん消える
	float EdgeWidth;	// c0 の y: 消える所の縁で光る幅(ノイズの値の幅)
	float2 Padding;		// c0 の zw: float4 を次の区切りの先頭に置くための空き
	float4 EdgeColor;	// c1: 縁の色
};

#include "INCPNTShaderLighting.hlsli"
