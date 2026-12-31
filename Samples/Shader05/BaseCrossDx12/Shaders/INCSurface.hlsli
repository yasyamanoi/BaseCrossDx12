/*!
@file INCSurface.hlsli
@brief 面に重ねる物(跡・詠唱の魔法陣・魔法の範囲)をまとめた関数。PSSurface.hlsl と PSDissolve.hlsl が include して、ApplySurfaceOverlay を呼ぶ。
自由な欄(UserData)は使わない。値はバッファ(t6・t7)で受け取るので、include する側のシェーダーは、自由な欄を自分の値に使える。
include する側は、共通ファイルより前に PNT_SLOT6_BUFFER と PNT_SLOT7_BUFFER を定義して、この .hlsli は共通ファイルより後に読む。
テクスチャは、t2 が跡の画像(2 x 2 コマ)、t3 が魔法陣の画像(白黒)。
.hlsli は単体ではコンパイルしないファイルなので、ビルドの対象にしない
*/

//--------------------------------------------------------------------------------------
// STEP2: 跡1つぶんのデータ。STEP5: 立体で扱うので 64 バイト。C++ 側の DecalData(ShaderUserData.h)と、並びを必ず合わせる。
// StructuredBuffer には 16 バイトの区切りが無いので、大きさは 16 の倍数でなくても動く。
// ただし、このサンプルでは 16 の倍数にそろえた方が、跡を読むのが速かったので、空きを足している
//--------------------------------------------------------------------------------------
struct DecalData
{
	float3 position;		// 中心の位置(面の上の点。ワールド)
	float size;				// 跡の一辺(m)
	float3 normal;			// 付けた面の向き(法線。長さ 1)
	float birthTime;		// 付けた時刻(秒)
	float3 upDirection;		// 絵の上が向く向き(面に沿う。長さ 1)
	float lifeSeconds;		// 寿命(秒)。0 は、まだ使っていない場所
	uint kind;				// 種類(0 焦げ跡、1 ひび、2 左足、3 右足)。画像の 2 x 2 のコマの番号
	float3 padding;			// 全体を 16 の倍数にするための空き
};

// STEP4: 跡のデータの並び。t7 に、InstanceBuffer の SRV を置く(PNTShaderDraw の SetBuffer)
StructuredBuffer<DecalData> Decals : register(t7);

// STEP7: 詠唱の魔法陣。C++ 側の CastCircleData と合わせる
struct CastCircleData
{
	float3 center;			// 中心(足元の高さ)
	float size;				// 一辺(m)
	float3 upDirection;		// 回った向き(絵の上が向く向き。水平。長さ 1)
	float progress;			// 満ち具合(0 から 1)
	float strength;			// 光の強さ。0 なら出さない
	float4 color;			// 光の色。StructuredBuffer には 16 バイトの区切りが無いので、前に空きは要らない
};

// STEP8: 魔法の範囲。C++ 側の AreaData と合わせる
struct AreaData
{
	float2 center;			// 中心(x と z)
	float2 direction;		// 扇の真ん中の向き(x と z。長さ 1)
	float radius;			// 半径(m)
	float halfAngleCos;		// 扇の半分の角度の cos。円は -1(半分の角度が 180 度の扇)
	float progress;			// 満ち具合(0 から 1)
	float strength;			// 色の濃さ(0 から 1)。0 なら出さない
	float4 color;			// 範囲の色
};

// STEP5: 重ねる物全体の値。C++ 側の SurfaceData(ShaderUserData.h)と合わせる
struct SurfaceData
{
	float time;						// 跡の時計(秒)
	uint decalCount;				// 調べる跡の数(使ったことのある場所の数)
	CastCircleData castCircle;		// 詠唱の魔法陣
	AreaData area;					// 魔法の範囲
	float padding;					// 全体を 16 の倍数にするための空き
};

// STEP5: 要素は1つだけ。C++ が毎フレーム1回書き換える。自由な欄と違い、重ねる相手の全部が、同じ1つのバッファを読む
StructuredBuffer<SurfaceData> SurfaceValues : register(t6);

// STEP1: 上を向いた面とみなす、法線の y の下限
static const float UpNormalY = 0.5;
// STEP3: 跡が、寿命の終わりの何秒で薄くなって消えるか(秒)
static const float DecalFadeSeconds = 3.0;
// STEP5: 跡の面から、この距離(m)までの画素に出す。大きいと、下の床の跡が低い箱の上にも出る
static const float DecalThickness = 0.1;
// STEP6: 画素の面の向きと、跡の面の向きの内積が、これより大きいときに出す。
// 内積は、2つの向きが同じなら 1、直角なら 0。0.5 は、角度の差が 60 度より小さい面
static const float SameFacingDot = 0.5;
// STEP7: 魔法陣が描かれていく先端の、ぼかしの幅(1周を 1 とした割合)
static const float CastFrontSoftness = 0.02;
// STEP8: 範囲の縁の太さと、なめらかにする幅(m)。割合ではなく m で決めるので、半径を変えても太さは変わらない。
// 太さは、なめらかにする幅の2倍以上にする(それより細いと、内と外のぼかしが重なって、縁が一番濃くならない)
static const float AreaEdgeWidth = 0.05;
static const float AreaSoftness = 0.02;
// STEP8: 範囲の内側の濃さ。まだ満ちていない所と、中心から満ちた所
static const float AreaThinFill = 0.2;
static const float AreaFilledFill = 0.5;

//--------------------------------------------------------------------------------------
// STEP2: 跡の中心からのずれ offset が、一辺 size の正方形の、絵のどこに当たるか(UV)を返す。
// STEP5: normal は面の向き、upDirection は絵の上が向く向き(面に沿う。どちらも長さ 1)。
// 絵の上(v が小さい方)が upDirection の向き、絵の右(u が大きい方)は、2つの外積で求める。
// 外積は、2つの向きの両方に直角な向きを作る計算。このライブラリの左手座標系では、cross(法線, 上) の順にすると、
// 面を正面から見たときの右になる(順番を逆にすると、絵が左右に裏返る)。正方形の外は、UV が 0~1 の外になる
//--------------------------------------------------------------------------------------
float2 CalculateDecalUV(float3 offset, float3 normal, float3 upDirection, float size)
{
	float3 right = cross(normal, upDirection);
	// 内積 dot(offset, right) は、ずれを右の向きに測った長さ。v は下向きが正なので、上へ進んだ分は引く
	return float2(dot(offset, right), -dot(offset, upDirection)) / size + 0.5;
}

//--------------------------------------------------------------------------------------
// STEP5: この画素が、跡の面の上にあるか。面の近くにあって、面の向きも近いとき true
//--------------------------------------------------------------------------------------
bool IsOnDecalSurface(float3 offset, float3 pixelNormal, float3 decalNormal)
{
	// ずれと法線の内積は、跡の面から、どれだけ浮いているか(沈んでいるか)の距離
	bool isNear = abs(dot(offset, decalNormal)) <= DecalThickness;
	// STEP6: 向きを調べないと、床の跡が、隣の箱の側面に筋になって伸びる
	bool isSameFacing = dot(pixelNormal, decalNormal) > SameFacingDot;
	return isNear && isSameFacing;
}

//--------------------------------------------------------------------------------------
// STEP3: 地の色に、跡を順に掛ける。掛け算は順番を入れ替えても同じ色になるので、跡の並べ替えは要らない
//--------------------------------------------------------------------------------------
float3 MultiplyDecals(float3 albedo, float3 worldPosition, float3 normal, float time, uint decalCount)
{
	for (uint index = 0; index < decalCount; ++index)
	{
		DecalData decal = Decals[index];
		// STEP4: 跡の中心から遠い画素は、ここで先に飛ばす。画素のほとんどは、どの跡からも遠いので、下の判定をせずに済み、GPU の時間が大きく減る。
		// 跡が出る画素は、面に沿って正方形の角(対角線の半分)まで、面から厚みまでしか離れない。
		// dot(offset, offset) は距離の2乗。2乗のまま比べれば、平方根を計算しなくてよい
		float3 offset = worldPosition - decal.position;
		float reachSquared = decal.size * decal.size * 0.5 + DecalThickness * DecalThickness;
		if (dot(offset, offset) > reachSquared)
		{
			continue;
		}
		float age = time - decal.birthTime;
		// 寿命が過ぎた跡と、まだ使っていない場所(寿命 0)は飛ばす
		if (age >= decal.lifeSeconds)
		{
			continue;
		}
		// STEP5: この画素の面に付いた跡でなければ飛ばす
		if (!IsOnDecalSurface(offset, normal, decal.normal))
		{
			continue;
		}
		// 範囲の外は、画像を読む前に飛ばす。読むと、隣のコマや、端の色が出る
		float2 uv = CalculateDecalUV(offset, decal.normal, decal.upDirection, decal.size);
		if (any(uv != saturate(uv)))
		{
			continue;
		}
		// 画像は 2 x 2 コマ。kind の番号は、左上から右へ、次の段へと数える
		float2 cell = float2(decal.kind % 2, decal.kind / 2);
		// Sample は、隣の画素との UV の差から、画像の細かさの段階を選ぶ。繰り返しや分岐の中では、隣の画素が同じ所を
		// 実行しているとは限らず、差を求められない(コンパイルできない)。画像にミップは無いので、段階 0 を指定して読む
		float4 texel = Tex2.SampleLevel(Samp1, (cell + uv) * 0.5, 0);
		float fade = saturate((decal.lifeSeconds - age) / DecalFadeSeconds);
		// 濃さが 0 なら 1 を掛ける(変わらない)。濃いほど、跡の色を掛ける
		albedo *= lerp(float3(1.0, 1.0, 1.0), texel.rgb, texel.a * fade);
	}
	return albedo;
}

//--------------------------------------------------------------------------------------
// STEP7: 詠唱の魔法陣の光。焦げ跡と同じ CalculateDecalUV で UV を求め、満ち具合の角度まで、円周に沿って出す
//--------------------------------------------------------------------------------------
float3 CalculateCastCircleGlow(CastCircleData castCircle, float3 worldPosition, float3 normal)
{
	float3 glow = float3(0.0, 0.0, 0.0);
	// 魔法陣は、足元の高さの、上を向いた面に出す
	float3 up = float3(0.0, 1.0, 0.0);
	float3 offset = worldPosition - castCircle.center;
	if (castCircle.strength > 0.0 && IsOnDecalSurface(offset, normal, up))
	{
		float2 uv = CalculateDecalUV(offset, up, castCircle.upDirection, castCircle.size);
		if (all(uv == saturate(uv)))
		{
			// 絵の中心から見た角度を、絵の上を 0 にして、右回りに 0~1 で表す
			float2 fromCenter = uv - 0.5;
			float turn = frac(atan2(fromCenter.x, -fromCenter.y) / 6.2831853);
			// 満ち具合より手前の角度だけを出す。progress が 1 なら、全部の角度が出る
			float drawn = saturate((castCircle.progress * (1.0 + CastFrontSoftness) - turn) / CastFrontSoftness);
			float mask = Tex3.SampleLevel(Samp1, uv, 0).r;
			glow = castCircle.color.rgb * (mask * drawn * castCircle.strength);
		}
	}
	return glow;
}

//--------------------------------------------------------------------------------------
// STEP8: 魔法の範囲の濃さ(0 から 1)。画像を使わず、式だけで描く。中にいるかの判定は、C++ の SpellArea::Contains と同じ条件
// (水平の距離が半径以内で、向きとの角度が半分の角度以内)
//--------------------------------------------------------------------------------------
float CalculateAreaAmount(AreaData area, float2 worldPosition)
{
	float amount = 0.0;
	if (area.strength > 0.0)
	{
		float2 offset = worldPosition - area.center;
		float distanceFromCenter = length(offset);
		// 縁までの距離(m)。内側が正
		float insideDistance = area.radius - distanceFromCenter;
		// 扇には、横の縁もある。円(cos が -1)には無いので調べない(調べると、後ろ向きに線が出る)
		if (area.halfAngleCos > -1.0)
		{
			float forward = dot(offset, area.direction);
			// 横のずれは絶対値にする(左右は同じ形なので、片側の縁だけ考えればよい)
			float side = abs(offset.x * area.direction.y - offset.y * area.direction.x);
			float halfAngleSin = sqrt(1.0 - area.halfAngleCos * area.halfAngleCos);
			// 横の縁の直線までの距離(m)。角度ではなく距離なので、中心の近くでも遠くでも、同じ太さの縁になる
			float sideDistance = forward * halfAngleSin - side * area.halfAngleCos;
			insideDistance = min(insideDistance, sideDistance);
		}
		// 内側なら 1。境目は smoothstep でなめらかにする
		float coverage = smoothstep(-AreaSoftness, AreaSoftness, insideDistance);
		float edge = coverage * (1.0 - smoothstep(AreaEdgeWidth - AreaSoftness, AreaEdgeWidth + AreaSoftness, insideDistance));
		// 中心から、満ち具合の距離までを濃くする
		float filled = 1.0 - smoothstep(-AreaSoftness, AreaSoftness, distanceFromCenter - area.radius * area.progress);
		float inner = coverage * lerp(AreaThinFill, AreaFilledFill, filled);
		amount = max(edge, inner) * area.strength;
	}
	return amount;
}

//--------------------------------------------------------------------------------------
// STEP1: 面の色に、重ねる物を全部重ねる。albedo(地の色)は書き換え、光らせる色は glow で返す。
// normal はワールドの向きで、長さ 1。呼ぶ側は、このあと ComputeLitColor に albedo と glow を渡す
//--------------------------------------------------------------------------------------
void ApplySurfaceOverlay(float3 worldPosition, float3 normal, inout float3 albedo, out float3 glow)
{
	SurfaceData values = SurfaceValues[0];
	albedo = MultiplyDecals(albedo, worldPosition, normal, values.time, values.decalCount);
	glow = CalculateCastCircleGlow(values.castCircle, worldPosition, normal);
	// STEP8: 範囲は、高さを見ないで、上を向いた面すべてに出す(叩く判定も高さを見ないので、見た目と合う)
	if (normal.y > UpNormalY)
	{
		// 範囲の色は、足すだけにせず、地の色を減らしたぶんと入れ替える。足すだけだと、床の色の緑の成分が残って、爆発のような橙に見える。
		// 魔法陣の線の上(青の光が強い所)では、範囲の色を引っ込める(赤と青が混ざると、紫やピンクになる)
		float areaAmount = CalculateAreaAmount(values.area, worldPosition.xz) * (1.0 - saturate(glow.b));
		albedo *= 1.0 - areaAmount;
		glow += values.area.color.rgb * areaAmount;
	}
}
