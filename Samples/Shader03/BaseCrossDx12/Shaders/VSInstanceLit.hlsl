/*!
@file VSInstanceLit.hlsl
@brief Lit のインスタンス描画版の頂点シェーダー。SV_InstanceID の箱のデータ(バッファ)を読んで、位置と法線をワールドへ変換する。
VSLit と同じ PSInput を渡すので、PSLit・PSDissolve など、今までのピクセルシェーダーと、そのまま組み合わせられる
*/

#include "INCInstance.hlsli"

// SV_InstanceID は、頂点そのものではなく、描いている箱の番号。入力の頂点(VSInput)とは別の引数で受け取る
PSInput main(VSInput input, uint instanceId : SV_InstanceID)
{
	return TransformInstanceVertex(instanceId, input.position, input.normal, input.uv);
}
