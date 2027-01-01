/*!
@file INCPNTShaderCommon.hlsli
@brief PNTShaderDraw で描く全シェーダーに共通の部分(定数バッファ b0、テクスチャ・サンプラーのスロット、頂点の受け渡し)
.hlsli は単体ではコンパイルしないファイルなので、ビルドの対象にしない

使い方: 各シェーダーは、この .hlsli を include する「前」に、自分専用の値の構造体 struct UserData を書く
(例は INCDissolve.hlsli。シェーダーごとに INC<名前>.hlsli を作り、使うシェーダーの .hlsl から include する)。
UserData を書かずに include すると、「UserData が未定義」というエラーでコンパイルが止まる。
自由な欄が要らないシェーダーは、include の前に #define PNT_NO_USER_DATA と書くと、中身の無い UserData を置いてくれる
*/

// 自由な欄を使わないシェーダー用の、中身の無い UserData
#ifdef PNT_NO_USER_DATA
struct UserData
{
	float4 unused;
};
#endif

//--------------------------------------------------------------------------------------
// 定数バッファ b0。C++ 側の PNTShaderConstant(PNTShaderDraw.h)と、並びを必ず合わせる。
// HLSL の定数バッファは、16 バイト(float 4つぶん)を1つの区切り(レジスタ)として詰める。
// 1つの変数は、レジスタの区切りをまたげない。ずれないよう、packoffset でレジスタの番号を書く(c0 から数える)。
// 前半は、PNTShaderDraw が毎フレーム入れる共通の欄。
// 後半(User)は、シェーダーごとに自由な欄(1024 バイト = 64 レジスタ)で、SetUserData で渡した値が入る
//--------------------------------------------------------------------------------------
cbuffer PNTShaderBuffer : register(b0)
{
	float4x4 World : packoffset(c0);					// ワールド行列(c0~c3)
	float4x4 View : packoffset(c4);						// ビュー行列(c4~c7)
	float4x4 Projection : packoffset(c8);				// 射影行列(c8~c11)
	float4 Diffuse : packoffset(c12);					// 材質の拡散の色(a は不透明度)
	float3 LightDirection : packoffset(c13);			// 光が進む向き(ワールド)。c13 の xyz
	float Time : packoffset(c13.w);						// PNTShaderDraw ができてからの時間(秒)。float3 のあとの空きに入る
	float4 LightDiffuse : packoffset(c14);				// 光の拡散の色(a は使わない)
	float4x4 WorldInverseTranspose : packoffset(c15);	// 法線用の行列(c15~c18)。mul(法線, (float3x3)これ) で、ワールド行列の逆転置と同じ向きに回る
	float4 Emissive : packoffset(c19);					// 発光の色
	float4 Specular : packoffset(c20);					// xyz が鏡面の色、w が鋭さ
	float4 LightSpecular : packoffset(c21);				// 光の鏡面の色
	float4 AmbientSky : packoffset(c22);				// 半球の環境光の、空の色
	float4 AmbientGround : packoffset(c23);				// 半球の環境光の、地面の色
	float4 FogColor : packoffset(c24);					// 霧の色
	float4 FogParams : packoffset(c25);					// x が霧の開始距離、y が終了距離(m)
	float4 CameraPosition : packoffset(c26);			// カメラの位置(ワールド)。xyz
	uint4 Flags : packoffset(c27);						// y が霧を使うか、x が影を受けるか
	float4x4 LightViewProjection : packoffset(c28);		// 光から見たビュー×射影(c28~c31)。シャドウマップの上の位置を求める
	float4 ShadowParams : packoffset(c32);				// x が定数のバイアス、y が傾きのバイアス、z が法線方向のずらし(m)、w が 1/(far-near)
	float4 ShadowCaster : packoffset(c33);				// x が、シャドウマップに描くとき、光の進む向きへずらす距離(m)
	UserData User : packoffset(c34);					// シェーダーごとに自由な欄
};

//--------------------------------------------------------------------------------------
// テクスチャ t0~t7 とサンプラー s0~s3。ライブラリ既定のルートシグネチャが、この番号でスロットを用意している(頂点シェーダーからも読める)。
// SetTexture で渡していないスロットは、全部 0 を返す「空のスロット」(null SRV)になる。使わないスロットは、書かなくてよい
//--------------------------------------------------------------------------------------
Texture2D Tex0 : register(t0);
Texture2D Tex1 : register(t1);
Texture2D Tex2 : register(t2);
Texture2D Tex3 : register(t3);
// STEP5: t4 を、画像ではなく、霧の値のバッファにするシェーダー(INCFog.hlsli を使うもの)は、PNT_SLOT4_BUFFER を定義してから読む
#ifndef PNT_SLOT4_BUFFER
Texture2D Tex4 : register(t4);
#endif
// t5 を、画像ではなく、箱ごとのデータのバッファにするシェーダー(INCInstance.hlsli)は、PNT_INSTANCE_BUFFER を定義してから、この共通ファイルを読む。
// 同じ t5 に、画像(Texture2D)とバッファ(StructuredBuffer)の2つは宣言できないので、そのときは、Tex5 を宣言しない
#ifndef PNT_INSTANCE_BUFFER
Texture2D Tex5 : register(t5);
#endif
// t6 と t7 を、画像ではなく、データのバッファにするシェーダー(INCSurface.hlsli を使うもの)も同じ。
// PNT_SLOT6_BUFFER・PNT_SLOT7_BUFFER を定義してから読むと、Tex6・Tex7 を宣言しない
#ifndef PNT_SLOT6_BUFFER
Texture2D Tex6 : register(t6);
#endif
#ifndef PNT_SLOT7_BUFFER
Texture2D Tex7 : register(t7);
#endif
SamplerState Samp0 : register(s0);	// 既定は LinearWrap
SamplerState Samp1 : register(s1);	// 既定は LinearClamp
SamplerState Samp2 : register(s2);	// 既定は PointClamp
SamplerState Samp3 : register(s3);	// 既定は LinearWrap(ライブラリのサンプラーは3種類なので、s0 と同じ)

// 影の専用のスロット。自由に使えるスロット(t0~t7・s0~s3)とは別に、既定のルートシグネチャが用意している
Texture2D ShadowMap : register(t8);						// シャドウマップ(光から見た深度)
SamplerComparisonState ShadowSampler : register(s4);	// 影を比べるサンプラー(比べた結果を返す)

//--------------------------------------------------------------------------------------
// 頂点シェーダーへの入力(C++ の VertexPositionNormalTexture と同じ並び)
//--------------------------------------------------------------------------------------
struct VSInput
{
	float3 position : POSITION;	// 位置
	float3 normal : NORMAL;		// 法線(面の向き)
	float2 uv : TEXCOORD;		// 絵の上の場所(左上が (0, 0)、右下が (1, 1))
};

//--------------------------------------------------------------------------------------
// 頂点シェーダーから、ピクセルシェーダーへ渡す値。
// 頂点シェーダーが渡す値と、ピクセルシェーダーが受け取る値は、形(順番・型・意味を表す名前)を合わせる。
// 合わない組み合わせは、パイプラインステートを作るところでエラーになる。
// 段階が進むと、受け渡す値が増える(ここでは、画面上の位置だけ)
//--------------------------------------------------------------------------------------
struct PSInput
{
	float4 position : SV_POSITION;		// 画面上の位置(射影変換のあと)
	float2 uv : TEXCOORD0;				// 絵の上の場所(三角形の中では、画素の位置に合わせて混ぜられる)
	float3 worldNormal : TEXCOORD1;		// 面の向き(ワールド)
	float3 worldPosition : TEXCOORD2;	// 位置(ワールド)
	float4 lightSpacePosition : TEXCOORD3;	// 光から見た位置(シャドウマップの上の場所を求めるのに使う)
	float4 instanceColor : TEXCOORD4;	// 箱ごとの色(箱ごとのデータを使わない頂点シェーダーは、白を入れる)
	float instanceThreshold : TEXCOORD5;	// 箱ごとの溶けるしきい値(箱ごとのデータを使わない頂点シェーダーは、0 を入れる)
};

//--------------------------------------------------------------------------------------
// 影のパスで、頂点シェーダーからピクセルシェーダーへ渡す値(VSShadowUV と PSDissolveShadow が同じ形を見る)。
// ピクセルシェーダーで画像(ノイズ)を読んで clip するために、UV が要る
//--------------------------------------------------------------------------------------
struct ShadowPSInput
{
	float4 position : SV_POSITION;
	float2 uv : TEXCOORD0;
	float threshold : TEXCOORD1;	// 箱ごとの溶けるしきい値(PSDissolveShadow が、自由な欄のしきい値に足す)
};

//--------------------------------------------------------------------------------------
// 頂点シェーダーの共通の仕事(後半): 世界の位置・法線から、画面の位置と、影を比べる位置を求めて、ピクセルシェーダーへ渡す値を作る。
// ワールド行列と法線を、定数バッファの World から作るか(TransformVertex)、箱ごとのデータから作るか(INCInstance.hlsli)だけが違うので、
// そのあとの仕事を、この関数にまとめた
//--------------------------------------------------------------------------------------
PSInput TransformWorldVertex(float4 world, float3 worldNormal, float2 uv)
{
	PSInput result;
	result.position = mul(mul(world, View), Projection);
	result.uv = uv;
	result.worldPosition = world.xyz;
	result.worldNormal = worldNormal;
	// 影を比べる位置。光に斜めの面ほど、法線の向きに少しずらして、光から見た位置を求める(影のずれを防ぐ)。
	// 面が光に正対している(NdotL が 1)ときは、ずらさない
	float NdotL = saturate(dot(result.worldNormal, -normalize(LightDirection)));
	float3 shadowPosition = world.xyz + result.worldNormal * (ShadowParams.z * (1.0 - NdotL));
	result.lightSpacePosition = mul(float4(shadowPosition, 1.0), LightViewProjection);
	// 箱ごとのデータを使わない頂点シェーダーは、色を白にする(掛けても変わらない)
	result.instanceColor = float4(1.0, 1.0, 1.0, 1.0);
	// 箱ごとのデータを使わない頂点シェーダーは、しきい値を 0 にする(自由な欄のしきい値に足しても変わらない)
	result.instanceThreshold = 0.0;
	return result;
}

//--------------------------------------------------------------------------------------
// 頂点シェーダーの共通の仕事: 位置(ローカル)を、世界 → カメラから見た位置 → 画面の位置の順に変換する。
// 位置は float3 なので、行列と掛けるために、4つ目の値(w)に 1 を足して float4 にする。
// 法線と UV も、ここで渡す。
// 法線は、向きだけを回したいので、行列の左上 3x3 だけで変換する(位置の移動は使わない)
//--------------------------------------------------------------------------------------
PSInput TransformVertex(float3 localPosition, float3 localNormal, float2 uv)
{
	float4 world = mul(float4(localPosition, 1.0), World);
	// 法線は、ワールド行列ではなく、法線用の行列(逆転置)で回す。
	// 倍率が縦・横・奥行きで違う物(縦に伸ばした球など)をワールド行列で回すと、法線が面に垂直でなくなり、光がずれる
	float3 worldNormal = normalize(mul(localNormal, (float3x3)WorldInverseTranspose));
	return TransformWorldVertex(world, worldNormal, uv);
}
