/*!
@file VSBoard.hlsl
@brief 板の頂点シェーダー。頂点の位置を、画面に出す位置へ変換する
*/

#include "INCBoard.hlsli"

PSBoardInput main(VSBoardInput input)
{
	PSBoardInput result;

	// STEP5: 波(旗のなびき)。位置と時間から、波の位相(sin に渡す角度)を求める。
	// 時間を引くと、波が +x(右)の向きへ進む。位置は、板の中心が原点で、横も縦も -0.5 から 0.5
	float phase = WaveNumberX * input.position.x + WaveNumberY * input.position.y - WaveSpeed * Time;
	float waveSin = sin(phase);
	float waveCos = cos(phase);
	// 左端(u = 0)は動かさず、右へ行くほど大きく揺らす。旗の竿に付いている側が動かない形
	float sway = input.uv.x;
	// 頂点を、板の面に垂直(Z)の向きへ動かす
	float3 localPosition = input.position;
	localPosition.z += WaveAmplitude * sway * waveSin;

	// STEP5: 動かしたあとの面の向き(法線)も、波に合わせて直す。
	// 波の高さを x と y で微分した値(傾き)から、面に垂直な向きが求まる。表(-Z 側)を向く法線は (傾き x, 傾き y, -1)。
	// sway も x で変わる(u は x に 0.5 を足した値なので、x で微分すると 1)ので、sway の変化の分(waveSin)も足す。
	// 直さないと、波で面が傾いても、法線が動かす前のままで、光の当たり方が平らな板と変わらない
	float slopeX = WaveAmplitude * (waveSin + sway * WaveNumberX * waveCos);
	float slopeY = WaveAmplitude * sway * WaveNumberY * waveCos;
	float3 localNormal = normalize(float3(slopeX, slopeY, -1.0));

	// STEP1: 頂点の位置を、世界 → カメラから見た位置 → 画面の位置の順に変換する。
	// 位置は float3 なので、行列と掛けるために、4つ目の値(w)に 1 を足して float4 にする
	float4 position = mul(float4(localPosition, 1.0), World);
	position = mul(position, View);
	position = mul(position, Projection);
	result.position = position;

	// STEP3: UV は、そのままピクセルシェーダーへ渡す。
	// 三角形の中の各画素に届くときは、3つの頂点の UV が画素の位置に合わせて自動的に混ぜられる(補間)
	result.uv = input.uv;

	// STEP4: 法線(面の向き)を、ワールドの向きに直す。向きだけを回したいので、位置の移動(4つ目の値)は使わず、
	// 行列の左上 3x3(回転と拡大)だけで変換する。板の拡大は縦・横・奥行きとも同じ倍率なので、向きは狂わない
	result.worldNormal = mul(localNormal, (float3x3)World);

	return result;
}
