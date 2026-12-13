/*!
@file INCBoard.hlsli
@brief 板のシェーダーの共通部分(板専用の値 UserData)
VSBoard.hlsl と PSBoard.hlsl が #include する。.hlsli は単体ではコンパイルしないファイルなので、ビルドの対象にしない
*/

//--------------------------------------------------------------------------------------
// STEP3: 板専用の値。C++ 側の BoardUserData(ShaderUserData.h)と同じ並びにする。
// 定数バッファの後半(自由な欄)に入る値で、Board が SetUserData で渡す。
// 前の Shader01 では、この値も、ワールド行列などと一緒に1つの cbuffer に並べていた。
// 今回は、行列・光・時間(共通の欄)を INCPNTShaderCommon.hlsli が受け持ち、ここは板専用の値だけを書く。
// 16 バイトの区切りをまたげないので、float を4つずつ並べると、ちょうど1つの区切りになる
//--------------------------------------------------------------------------------------
struct UserData
{
	float4 BaseColor;		// c0: 板の色
	float4 AccentColor;		// c1: しまのもう1色
	float ColorSpeed;		// c2 の x: 色が揺れる速さ(ラジアン/秒)
	float StripeCount;		// c2 の y: しまの数(板の幅に、2色1組がいくつ入るか)
	float StripeSpeed;		// c2 の z: しまが流れる速さ(組/秒)
	float Ambient;			// c2 の w: 環境光の強さ(0 から 1)。この板だけの値
	float WaveAmplitude;	// c3 の x: 波の高さ(板の一辺を 1 とした割合)
	float WaveNumberX;		// c3 の y: 波の細かさ(横)
	float WaveNumberY;		// c3 の z: 波の細かさ(縦)
	float WaveSpeed;		// c3 の w: 波が進む速さ(ラジアン/秒)
};

// 行列・光・時間・テクスチャのスロット・頂点の受け渡しは、PNTShaderDraw のシェーダーに共通のファイルを使う。
// UserData を、この include より前に書いておくのが決まり
// STEP5: 板も影を受けるので、影の係数を求める関数(ShadowFactor)が入っている、光の計算の共通ファイルを使う
#include "INCPNTShaderLighting.hlsli"
