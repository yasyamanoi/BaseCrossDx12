/*!
@file INCParticle.hlsli
@brief 粒を描くシェーダー(VSParticle・PSParticle)の共通部分。
粒のデータを StructuredBuffer で読む。
.hlsli は単体ではコンパイルしないファイルなので、ビルドの対象にしない
*/

// 自由な欄。C++ 側の ParticleUserData(ShaderUserData.h)と、並びを必ず合わせる
struct UserData
{
	float time;			// STEP4: ParticleSystem の時計(秒)
	float gravityY;		// STEP4: 重力加速度(m/秒^2)
	float stretchPerSpeed;	// STEP5: 飛ぶ向きに伸ばす割合。0 なら伸ばさない
	float maxStretch;	// STEP5: 伸ばして足す長さの上限(一辺の何倍ぶんか)
	float columns;		// STEP6: コマの列の数
	float rows;			// STEP6: コマの行の数
	float towardCameraDistance;	// STEP6: 板をカメラの側へ寄せる距離(m)
	float padding;		// 使わない。C++ 側と大きさ(32 バイト)を合わせるための空き
};

// t5 を、画像ではなく、粒のデータのバッファにする印(INCInstance.hlsli と同じ)
#define PNT_INSTANCE_BUFFER

// 霧の計算(FogFactor)を使う。この中で、共通ファイル(INCPNTShaderCommon.hlsli)も読み込まれる
#include "INCPNTShaderLighting.hlsli"

// 粒1つぶんのデータ。C++ 側の ParticleData(ShaderUserData.h)と、並びを必ず合わせる。
// StructuredBuffer には 16 バイトの区切りが無いので、宣言した順に、すき間なく並ぶ(52 バイト)
struct ParticleData
{
	float3 position;	// 生まれた位置(m)
	float birthTime;	// 生まれた時刻(秒)
	float3 velocity;	// 生まれたときの速度(m/秒)
	float lifeSeconds;	// 寿命(秒)。0 は、まだ使っていない粒
	float4 color;		// 色
	float size;			// 生まれたときの板の一辺(m)
};

StructuredBuffer<ParticleData> Particles : register(t5);
