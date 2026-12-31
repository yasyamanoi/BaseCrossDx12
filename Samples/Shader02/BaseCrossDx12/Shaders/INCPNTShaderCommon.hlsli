/*!
@file INCPNTShaderCommon.hlsli
@brief PNTShaderDraw で描く全シェーダーに共通の部分(定数バッファ b0、テクスチャ・サンプラーのスロット、頂点の受け渡し)
.hlsli は単体ではコンパイルしないファイルなので、ビルドの対象にしない

使い方: 各シェーダーは、この .hlsli を include する「前」に、自分専用の値の構造体 struct UserData を書く
(例は INCDissolve.hlsli。シェーダーごとに INC<名前>.hlsli を作り、使うシェーダーの .hlsl から include する)。
UserData を書かずに include すると、「UserData が未定義」というエラーでコンパイルが止まる。
自由な欄が要らないシェーダーは、include の前に #define PNT_NO_USER_DATA と書くと、中身の無い UserData を置いてくれる
*/

// STEP3: 自由な欄を使わないシェーダー用の、中身の無い UserData
#ifdef PNT_NO_USER_DATA
struct UserData
{
	float4 unused;
};
#endif

//--------------------------------------------------------------------------------------
// STEP1: 定数バッファ b0。C++ 側の PNTShaderConstant(PNTShaderDraw.h)と、並びを必ず合わせる。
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
	float4 Diffuse : packoffset(c12);					// STEP1: 材質の拡散の色(a は不透明度)
	float3 LightDirection : packoffset(c13);			// STEP3: 光が進む向き(ワールド)。c13 の xyz
	float Time : packoffset(c13.w);						// STEP3: PNTShaderDraw ができてからの時間(秒)。float3 のあとの空きに入る
	float4 LightDiffuse : packoffset(c14);				// STEP3: 光の拡散の色(a は使わない)
	float4x4 WorldInverseTranspose : packoffset(c15);	// STEP4: 法線用の行列(c15~c18)。mul(法線, (float3x3)これ) で、ワールド行列の逆転置と同じ向きに回る
	float4 Emissive : packoffset(c19);					// STEP4: 発光の色
	float4 Specular : packoffset(c20);					// STEP4: xyz が鏡面の色、w が鋭さ
	float4 LightSpecular : packoffset(c21);				// STEP4: 光の鏡面の色
	float4 AmbientSky : packoffset(c22);				// STEP4: 半球の環境光の、空の色
	float4 AmbientGround : packoffset(c23);				// STEP4: 半球の環境光の、地面の色
	float4 FogColor : packoffset(c24);					// STEP4: 霧の色
	float4 FogParams : packoffset(c25);					// STEP4: x が霧の開始距離、y が終了距離(m)
	float4 CameraPosition : packoffset(c26);			// STEP4: カメラの位置(ワールド)。xyz
	uint4 Flags : packoffset(c27);						// STEP4: y が霧を使うか、x が影を受けるか
	float4x4 LightViewProjection : packoffset(c28);		// STEP5: 光から見たビュー×射影(c28~c31)。シャドウマップの上の位置を求める
	float4 ShadowParams : packoffset(c32);				// STEP5: x が定数のバイアス、y が傾きのバイアス、z が法線方向のずらし(m)、w が 1/(far-near)
	float4 ShadowCaster : packoffset(c33);				// STEP8: x が、シャドウマップに描くとき、光の進む向きへずらす距離(m)
	UserData User : packoffset(c34);					// STEP3: シェーダーごとに自由な欄
};

//--------------------------------------------------------------------------------------
// STEP2: テクスチャ t0~t7 とサンプラー s0~s3。ライブラリ既定のルートシグネチャが、この番号でスロットを用意している(頂点シェーダーからも読める)。
// SetTexture で渡していないスロットは、全部 0 を返す「空のスロット」(null SRV)になる。使わないスロットは、書かなくてよい
//--------------------------------------------------------------------------------------
Texture2D Tex0 : register(t0);
Texture2D Tex1 : register(t1);
Texture2D Tex2 : register(t2);
Texture2D Tex3 : register(t3);
Texture2D Tex4 : register(t4);
Texture2D Tex5 : register(t5);
Texture2D Tex6 : register(t6);
Texture2D Tex7 : register(t7);
SamplerState Samp0 : register(s0);	// 既定は LinearWrap
SamplerState Samp1 : register(s1);	// 既定は LinearClamp
SamplerState Samp2 : register(s2);	// 既定は PointClamp
SamplerState Samp3 : register(s3);	// 既定は LinearWrap(ライブラリのサンプラーは3種類なので、s0 と同じ)

// STEP5: 影の専用のスロット。自由に使えるスロット(t0~t7・s0~s3)とは別に、既定のルートシグネチャが用意している
Texture2D ShadowMap : register(t8);						// シャドウマップ(光から見た深度)
SamplerComparisonState ShadowSampler : register(s4);	// 影を比べるサンプラー(比べた結果を返す)

//--------------------------------------------------------------------------------------
// STEP1: 頂点シェーダーへの入力(C++ の VertexPositionNormalTexture と同じ並び)
//--------------------------------------------------------------------------------------
struct VSInput
{
	float3 position : POSITION;	// 位置
	float3 normal : NORMAL;		// 法線(面の向き)
	float2 uv : TEXCOORD;		// 絵の上の場所(左上が (0, 0)、右下が (1, 1))
};

//--------------------------------------------------------------------------------------
// STEP1: 頂点シェーダーから、ピクセルシェーダーへ渡す値。
// 頂点シェーダーが渡す値と、ピクセルシェーダーが受け取る値は、形(順番・型・意味を表す名前)を合わせる。
// 合わない組み合わせは、パイプラインステートを作るところでエラーになる。
// 段階が進むと、受け渡す値が増える(ここでは、画面上の位置だけ)
//--------------------------------------------------------------------------------------
struct PSInput
{
	float4 position : SV_POSITION;		// 画面上の位置(射影変換のあと)
	float2 uv : TEXCOORD0;				// STEP2: 絵の上の場所(三角形の中では、画素の位置に合わせて混ぜられる)
	float3 worldNormal : TEXCOORD1;		// STEP3: 面の向き(ワールド)
	float3 worldPosition : TEXCOORD2;	// STEP4: 位置(ワールド)
	float4 lightSpacePosition : TEXCOORD3;	// STEP5: 光から見た位置(シャドウマップの上の場所を求めるのに使う)
};

//--------------------------------------------------------------------------------------
// STEP8: 影のパスで、頂点シェーダーからピクセルシェーダーへ渡す値(VSShadowUV と PSDissolveShadow が同じ形を見る)。
// ピクセルシェーダーで画像(ノイズ)を読んで clip するために、UV が要る
//--------------------------------------------------------------------------------------
struct ShadowPSInput
{
	float4 position : SV_POSITION;
	float2 uv : TEXCOORD0;
};

//--------------------------------------------------------------------------------------
// STEP1: 頂点シェーダーの共通の仕事: 位置(ローカル)を、世界 → カメラから見た位置 → 画面の位置の順に変換する。
// 位置は float3 なので、行列と掛けるために、4つ目の値(w)に 1 を足して float4 にする。
// 法線と UV は、段階が進むと使う(STEP1 では、まだ渡さない)。
// 法線は、向きだけを回したいので、行列の左上 3x3 だけで変換する(位置の移動は使わない)
//--------------------------------------------------------------------------------------
PSInput TransformVertex(float3 localPosition, float3 localNormal, float2 uv)
{
	PSInput result;
	float4 world = mul(float4(localPosition, 1.0), World);
	result.position = mul(mul(world, View), Projection);
	result.uv = uv;
	result.worldPosition = world.xyz;
	// STEP4: 法線は、ワールド行列ではなく、法線用の行列(逆転置)で回す。
	// 倍率が縦・横・奥行きで違う物(縦に伸ばした球など)をワールド行列で回すと、法線が面に垂直でなくなり、光がずれる
	result.worldNormal = normalize(mul(localNormal, (float3x3)WorldInverseTranspose));
	// STEP5: 影を比べる位置。光に斜めの面ほど、法線の向きに少しずらして、光から見た位置を求める(影のずれを防ぐ)。
	// 面が光に正対している(NdotL が 1)ときは、ずらさない
	float NdotL = saturate(dot(result.worldNormal, -normalize(LightDirection)));
	float3 shadowPosition = world.xyz + result.worldNormal * (ShadowParams.z * (1.0 - NdotL));
	result.lightSpacePosition = mul(float4(shadowPosition, 1.0), LightViewProjection);
	return result;
}
