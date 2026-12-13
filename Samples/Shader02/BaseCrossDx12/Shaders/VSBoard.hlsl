/*!
@file VSBoard.hlsl
@brief 板の頂点シェーダー。波で頂点を動かし、頂点の位置を画面に出す位置へ変換する
*/

#include "INCBoard.hlsli"

PSInput main(VSInput input)
{
	// 波(旗のなびき)。位置と時間から、波の位相(sin に渡す角度)を求める。
	// 時間を引くと、波が +x(右)の向きへ進む。位置は、板の中心が原点で、横も縦も -0.5 から 0.5
	float phase = User.WaveNumberX * input.position.x + User.WaveNumberY * input.position.y - User.WaveSpeed * Time;
	float waveSin = sin(phase);
	float waveCos = cos(phase);
	// 左端(u = 0)は動かさず、右へ行くほど大きく揺らす。旗の竿に付いている側が動かない形
	float sway = input.uv.x;
	// 頂点を、板の面に垂直(Z)の向きへ動かす
	float3 localPosition = input.position;
	localPosition.z += User.WaveAmplitude * sway * waveSin;

	// 動かしたあとの面の向き(法線)も、波に合わせて直す。
	// 波の高さを x と y で微分した値(傾き)から、面に垂直な向きが求まる。表(-Z 側)を向く法線は (傾き x, 傾き y, -1)。
	// sway も x で変わる(u は x に 0.5 を足した値なので、x で微分すると 1)ので、sway の変化の分(waveSin)も足す。
	// 直さないと、波で面が傾いても、法線が動かす前のままで、光の当たり方が平らな板と変わらない
	float slopeX = User.WaveAmplitude * (waveSin + sway * User.WaveNumberX * waveCos);
	float slopeY = User.WaveAmplitude * sway * User.WaveNumberY * waveCos;
	float3 localNormal = normalize(float3(slopeX, slopeY, -1.0));

	// STEP3: 位置と法線を、世界の向きに直す変換は、共通ファイル(INCPNTShaderCommon.hlsli の TransformVertex)に任せる。
	// UV は、そのままピクセルシェーダーへ渡される(三角形の中の各画素では、3頂点の UV が画素の位置に合わせて混ぜられる)
	return TransformVertex(localPosition, localNormal, input.uv);
}
