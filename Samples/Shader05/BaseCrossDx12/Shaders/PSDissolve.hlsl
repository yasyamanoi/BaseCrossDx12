/*!
@file PSDissolve.hlsl
@brief Dissolve のピクセルシェーダー。t1 のノイズの値が User.threshold より小さい画素を、clip で捨てる(消える)。
消える所の縁は、発光(extraEmissive)に足して光らせる。光・霧の計算は、Lit と同じ共通ファイル。
頂点シェーダーは VSLit をそのまま使う(PSLit と同じ PSInput を受け取るので、VS を作り直さなくてよい)。
STEP6: 残った所には、床と同じ計算(INCSurface.hlsli)で、跡・詠唱の魔法陣・魔法の範囲を重ねる。自由な欄は、Dissolve の値のまま
*/

// t6 と t7 は、画像ではなく、重ねる値と跡のデータのバッファにする
#define PNT_SLOT6_BUFFER
#define PNT_SLOT7_BUFFER
#include "INCDissolve.hlsli"
#include "INCSurface.hlsli"

float4 main(PSInput input, bool isFrontFace : SV_IsFrontFace) : SV_TARGET
{
	// ノイズの値(0 から 1)。画像の赤だけを見る(灰色の画像なので、赤・緑・青は同じ値)。
	// ノイズは、値の大きさの順位を均してあるので、しきい値 0.3 なら、画素の約 3 割が消える
	float noise = Tex1.Sample(Samp0, input.uv).r;
	// しきい値は、自由な欄(User.threshold)に、箱ごとのしきい値を足したもの。
	// 1つの箱(DissolveBox)は、自由な欄だけを使い、箱ごとのしきい値は 0。インスタンスの壁は、自由な欄を 0 にして、箱ごとのしきい値だけを使う
	float threshold = User.threshold + input.instanceThreshold;
	// clip は、引数が負のとき、この画素を描かずに捨てる。しきい値より小さい所が捨てられる
	clip(noise - threshold);

	// 捨てられる境目(noise がしきい値に近い)ほど 1、縁の幅より内側は 0 になる値
	float edge = 1.0 - saturate((noise - threshold) / max(User.edgeWidth, 0.0001));

	// 画像(t0)に、材質の拡散の色を掛ける(Lit と同じ)。
	// 箱ごとの色も掛ける(壁の明るさと、壊れる壁の色)
	float4 albedo = Diffuse * input.instanceColor * Tex0.Sample(Samp1, input.uv);
	// 裏を向いた面は、法線を逆向きにして光を当てる。この回の箱は裏の面を描かない(カリングは既定のまま)ので、ここは表の面だけが通る
	// 穴から内側も見せたいときは、SetCull(ShaderCull::None) にすると、この行が働く
	float3 normal = isFrontFace ? input.worldNormal : -input.worldNormal;
	// STEP6: 跡などを重ねる。clip のあとなので、溶けて捨てた所には、跡も残らない
	float3 markedAlbedo = albedo.rgb;
	float3 glow;
	ApplySurfaceOverlay(input.worldPosition, normalize(normal), markedAlbedo, glow);
	// 溶けている縁(edge が 1 に近い所)では、重ねる前の色と縁の色を優先する。跡で縁が暗くならない
	albedo.rgb = lerp(markedAlbedo, albedo.rgb, edge);
	// 縁は、光に関係なく光らせる(発光に足す)。光の計算を通すと、暗い所では縁も暗くなってしまう
	return ComputeLitColor(input, albedo, normal, lerp(glow, User.edgeColor.rgb, edge));
}
