/*!
@file VSParticle.hlsl
@brief 粒の頂点シェーダー。時刻から粒の今の位置を求め、板をカメラに向けて置く
*/

#include "INCParticle.hlsli"

PSInput main(VSInput input, uint instanceId : SV_InstanceID)
{
	ParticleData particle = Particles[instanceId];

	// 生まれてからの時間
	float age = User.time - particle.birthTime;

	// 使っていない粒(寿命 0)、生まれる前、寿命を過ぎた粒は、大きさ 0 にする。
	// 4つの角が1点に集まるので、何も描かれない。割り算は、寿命が 0 より大きいときだけする
	float size = 0.0;
	float brightness = 0.0;
	float progress = 0.0;	// 寿命のうち、どこまで進んだか(0 から 1)
	if (particle.lifeSeconds > 0.0 && age >= 0.0 && age < particle.lifeSeconds)
	{
		progress = age / particle.lifeSeconds;
		size = particle.size;
		brightness = 1.0;
	}

	// コマが1つだけの画像(火花)は、時間がたつと小さくして、消していく。
	// コマ送りをする画像(爆発)は、絵そのものが消えていくので、大きさも明るさも変えない
	float frameCount = User.columns * User.rows;
	if (frameCount <= 1.0)
	{
		size *= 1.0 - progress;
		// 明るさは寿命の前半は保ち、後半で消す
		brightness *= saturate((1.0 - progress) * 2.0);
	}

	// 位置 = 生まれた位置 + 速度 × t + 重力 × t × t ÷ 2
	float3 center = particle.position + particle.velocity * age;
	center.y += User.gravityY * age * age * 0.5;

	// 大きな爆発の板が、そばの騎士や壁に隠れるのを減らすため、中心をカメラの側へ寄せる。
	// カメラを通り越さないように、長くてもカメラまでの距離で止める。距離が 0 のときは向きが決まらないので、動かさない(0 で割らない)
	float3 toCamera = CameraPosition.xyz - center;
	float cameraDistance = length(toCamera);
	if (cameraDistance > 0.0)
	{
		center += toCamera / cameraDistance * min(User.towardCameraDistance, cameraDistance);
	}

	// ビュー行列から、カメラの右と上の向き(ワールド)を取り出す。
	// ビュー行列は、ワールドの位置を「カメラの右・上・前」の成分に分ける行列で、0 列目が右、1 列目が上の向きになる(番号は 0 から数える)。
	// _m00_m10_m20 は、成分 _m00・_m10・_m20 を続けて書いたもの。_m10 は、1 行目の 0 列目
	float3 cameraRight = View._m00_m10_m20;
	float3 cameraUp = View._m01_m11_m21;

	// 今の速度(生まれた速度 + 重力 × 時間)を、画面の右と上の成分に分ける
	float3 velocity = particle.velocity;
	velocity.y += User.gravityY * age;
	float2 onScreen = float2(dot(velocity, cameraRight), dot(velocity, cameraUp));
	float screenSpeed = length(onScreen);

	// 板の横と縦の軸。伸ばすときは、縦の軸を画面での飛ぶ向きに合わせる。
	// カメラへまっすぐ向かう粒は、画面での速さがほぼ 0 で向きが決まらないので、伸ばさない(0 で割らない)
	float3 axisRight = cameraRight;
	float3 axisUp = cameraUp;
	float stretch = 1.0;
	if (User.stretchPerSpeed > 0.0 && screenSpeed > 0.001)
	{
		float2 direction = onScreen / screenSpeed;
		axisRight = cameraRight * direction.y - cameraUp * direction.x;
		axisUp = cameraRight * direction.x + cameraUp * direction.y;
		stretch += min(screenSpeed * User.stretchPerSpeed, User.maxStretch);
	}

	// 板の角を「中心 + 横の軸 × x + 縦の軸 × y」に置く。メッシュは一辺 1m の正方形(x と y は -0.5 から 0.5)
	// 縦の長さだけを stretch 倍にする
	float3 world = center
		+ axisRight * (input.position.x * size)
		+ axisUp * (input.position.y * size * stretch);

	// 今のコマの番号。左上から右へ数えて、右端まで行ったら下の段へ進む
	float frame = min(floor(progress * frameCount), frameCount - 1.0);
	float row = floor(frame / User.columns);
	float column = frame - row * User.columns;
	// 画像の中の、そのコマの場所だけを貼る
	float2 uv = (input.uv + float2(column, row)) / float2(User.columns, User.rows);

	// 画面の位置などは、共通の関数に任せる。粒は光を受けないので、法線は使わない
	PSInput result = TransformWorldVertex(float4(world, 1.0), float3(0.0, 0.0, 0.0), uv);
	// STEP5: 霧は、板の4つの角で同じになるよう、中心の位置で調べる。重なる粒はとても多いので、ピクセルごとではなく頂点で計算する。
	// 加算で描くので、霧の色に近づけると霧の色を足すことになり、遠くの粒が明るくなってしまう。霧が濃いほど、足す量を減らす。
	// 描かない粒(大きさ 0)では、計算しない
	if (size > 0.0)
	{
		brightness *= 1.0 - CalculateFogAmount(center);
	}
	// 色に明るさを掛けて渡す
	result.instanceColor = float4(particle.color.rgb * brightness, particle.color.a);
	return result;
}
