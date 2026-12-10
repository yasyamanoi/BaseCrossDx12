/*!
@file INCBoard.hlsli
@brief 板のシェーダーの共通部分(定数バッファと、シェーダーの間でやりとりする構造体)
VSBoard.hlsl と PSBoard.hlsl が #include する。.hlsli は単体ではコンパイルしないファイルなので、ビルドの対象にしない
*/

//--------------------------------------------------------------------------------------
// STEP1: 定数バッファ(C++ 側の BoardConstant(BoardDraw.h)と同じ並びにする)
// register(b0) は、ルートシグネチャ "BaseCrossDefault" の b0。
// HLSL の定数バッファは、16 バイト(float 4つぶん)を1つの区切り(レジスタ)として詰める。
// 1つの変数は、レジスタの区切りをまたげない。並べ方によっては、C++ の並びとずれる。
// ずれないよう、packoffset でレジスタの番号を書いておく(番号は 0 から数える。c12 は先頭から 13 番目のレジスタ)
//--------------------------------------------------------------------------------------
cbuffer BoardBuffer : register(b0)
{
	float4x4 World : packoffset(c0);		// ワールド行列(c0 から c3)
	float4x4 View : packoffset(c4);			// ビュー行列(c4 から c7)
	float4x4 Projection : packoffset(c8);	// 射影行列(c8 から c11)
	float4 BaseColor : packoffset(c12);		// 板の色
	float Time : packoffset(c13.x);			// STEP2: 時間(秒)
	float ColorSpeed : packoffset(c13.y);	// STEP2: 色が揺れる速さ(ラジアン/秒)
	float StripeCount : packoffset(c13.z);	// STEP3: しまの数(板の幅に、2色1組がいくつ入るか)
	float StripeSpeed : packoffset(c13.w);	// STEP3: しまが流れる速さ(組/秒)
	float4 AccentColor : packoffset(c14);	// STEP3: しまのもう1色
	float3 LightDirection : packoffset(c15);	// STEP4: 光が進む向き(ワールド)
	float Ambient : packoffset(c15.w);		// STEP4: 環境光の強さ。float3 のあとの空きに入る
	float4 LightColor : packoffset(c16);	// STEP4: 光の色
	float WaveAmplitude : packoffset(c17.x);	// STEP5: 波の高さ(板の一辺を 1 とした割合)
	float WaveNumberX : packoffset(c17.y);	// STEP5: 波の細かさ(横)
	float WaveNumberY : packoffset(c17.z);	// STEP5: 波の細かさ(縦)
	float WaveSpeed : packoffset(c17.w);	// STEP5: 波が進む速さ(ラジアン/秒)
};

//--------------------------------------------------------------------------------------
// 頂点シェーダーへの入力(C++ の VertexPositionNormalTexture と同じ並び)
//--------------------------------------------------------------------------------------
struct VSBoardInput
{
	float3 position : POSITION;	// 位置(板の中心が原点)
	float3 normal : NORMAL;		// 法線(面の向き)
	float2 uv : TEXCOORD;		// 板の上の場所(左上が (0, 0)、右下が (1, 1))
};

//--------------------------------------------------------------------------------------
// 頂点シェーダーから、ピクセルシェーダーへ渡す値
//--------------------------------------------------------------------------------------
struct PSBoardInput
{
	float4 position : SV_POSITION;	// 画面上の位置(射影変換のあと)
	float2 uv : TEXCOORD0;			// STEP3: 板の上の場所(頂点の UV。三角形の中では、画素の位置に合わせて混ぜられた値になる)
	float3 worldNormal : TEXCOORD1;	// STEP4: 面の向き(法線)。ワールドの向きに直した値
};
