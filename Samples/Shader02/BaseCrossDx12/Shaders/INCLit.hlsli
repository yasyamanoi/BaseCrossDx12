/*!
@file INCLit.hlsli
@brief Lit シェーダー(VSLit.hlsl・PSLit.hlsl)の共通部分
.hlsli は単体ではコンパイルしないファイルなので、ビルドの対象にしない
*/

// STEP3: Lit は、PNTShaderDraw の共通の欄だけで色が決まるので、自由な欄は要らない。
// 自由な欄を使わないシェーダーは、include の前に PNT_NO_USER_DATA を定義しておく
#define PNT_NO_USER_DATA

// STEP4: 光と霧の計算(INCPNTShaderLighting.hlsli)も使う。中で、共通ファイル(INCPNTShaderCommon.hlsli)も読み込まれる
#include "INCPNTShaderLighting.hlsli"
