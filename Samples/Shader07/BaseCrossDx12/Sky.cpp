/*!
@file Sky.cpp
@brief スカイドーム(空) 実体
*/

#include "stdafx.h"
#include "Sky.h"
// STEP2: 自分の好きなシェーダーで描く描画コンポーネント
#include "PNTShaderDraw.h"
// STEP2: 球のメッシュ・テクスチャ・シェーダーのキー
#include "ResourceKeys.h"
// STEP5: 霧の色を渡す
#include "Fog.h"
#include "GameStage.h"
// STEP4: cos, sin を使う。STEP9: fabs も使う
#include <cmath>
// STEP8: std::min を使う
#include <algorithm>
// STEP8: 画面に出す時刻の文字列を組み立てる
#include <sstream>
#include <iomanip>

namespace basecross
{
	// STEP4: 太陽が昇る方角(度)。+X(東)が 0 で、-Z(南)の側が正。一番高くなる方角は、ここから 90 度進んだ向き
	// STEP8: 東から少し南へ回すと、夕方の太陽が +Z の側に寄り、最初の向き(+Z)のカメラを左へ 75 度ほど回して見上げると、夕日が見える
	constexpr float SunRiseAzimuthDegrees = 25.0f;
	// STEP4: 太陽が一番高くなるときの高さ(度)。STEP8: 12 時にこの高さになる
	constexpr float SunMaxElevationDegrees = 55.0f;

	// STEP6: 雲の量(0 から 1。大きいほど多い)・不透明度・大きさ(小さい値ほど、大きな雲)
	constexpr float CloudCoverage = 0.45f;
	constexpr float CloudOpacity = 0.93f;
	constexpr float CloudScale = 0.26f;
	// STEP7: 雲が流れる速さ(雲の層の高さを 1 とした長さ/秒。x と z)
	const XMFLOAT2 CloudWindVelocity(0.025f, 0.012f);

	// STEP8: 1日の長さ(時間)と、太陽が昇る時刻(時)
	constexpr float HoursPerDay = 24.0f;
	constexpr float SunriseHours = 6.0f;
	// STEP8: RT を引き続けて、1日が過ぎるのにかかる時間(秒)
	constexpr float DayLengthSeconds = 24.0f;
	// STEP8: 最初の時刻(時)。7.25 は 7:15 で、太陽の高さが約 15 度の朝
	constexpr float StartHours = 7.25f;

	// STEP8: 影を作る光の高さの下限(度)。低いほど影が長くなり、影を描ける範囲からはみ出すので、15 度で止める
	constexpr float LightMinElevationDegrees = 15.0f;
	// STEP8: 太陽や月の向きの高さ(y)がこれより低いと、主の光を弱める。水平で 0 になる(約 10 度)
	constexpr float LightFadeHeight = 0.17f;

	// STEP8: ある時刻の色の組
	struct SkyColorSet
	{
		XMFLOAT3 zenith;		// 真上の空
		XMFLOAT3 horizon;		// 地平線の空。霧の色にも使う
		XMFLOAT3 sun;			// 太陽と、まわりのにじみ。STEP9: 夜の組では、月の色
		XMFLOAT3 light;			// 主の光。STEP9: 夜の組では、月明かり
		XMFLOAT3 ambientSky;	// 環境光の、空の色
		XMFLOAT3 ambientGround;	// 環境光の、地面の色
		XMFLOAT3 cloudLit;		// 雲の、光が当たる側
		XMFLOAT3 cloudShade;	// 雲の、陰の側
		float starAmount;		// STEP9: 星の見える量(0 から 1)
	};

	// STEP8: 朝・昼・夕・夜の色
	const SkyColorSet SkyColorSets[] =
	{
		// 朝
		{
			XMFLOAT3(0.32f, 0.50f, 0.84f), XMFLOAT3(0.92f, 0.84f, 0.82f), XMFLOAT3(1.00f, 0.84f, 0.60f),
			XMFLOAT3(1.00f, 0.86f, 0.70f), XMFLOAT3(0.27f, 0.29f, 0.39f), XMFLOAT3(0.19f, 0.16f, 0.15f),
			XMFLOAT3(1.00f, 0.93f, 0.87f), XMFLOAT3(0.64f, 0.64f, 0.80f), 0.0f,
		},
		// 昼
		{
			XMFLOAT3(0.16f, 0.42f, 0.85f), XMFLOAT3(0.72f, 0.85f, 0.96f), XMFLOAT3(1.00f, 0.95f, 0.82f),
			XMFLOAT3(1.00f, 0.96f, 0.86f), XMFLOAT3(0.24f, 0.28f, 0.38f), XMFLOAT3(0.17f, 0.16f, 0.13f),
			XMFLOAT3(1.00f, 1.00f, 0.98f), XMFLOAT3(0.64f, 0.72f, 0.87f), 0.0f,
		},
		// 夕方
		{
			XMFLOAT3(0.26f, 0.27f, 0.58f), XMFLOAT3(0.97f, 0.64f, 0.46f), XMFLOAT3(1.00f, 0.64f, 0.28f),
			XMFLOAT3(1.00f, 0.68f, 0.44f), XMFLOAT3(0.42f, 0.34f, 0.48f), XMFLOAT3(0.29f, 0.22f, 0.19f),
			XMFLOAT3(1.00f, 0.74f, 0.52f), XMFLOAT3(0.52f, 0.35f, 0.53f), 0.0f,
		},
		// 夜
		{
			XMFLOAT3(0.02f, 0.03f, 0.10f), XMFLOAT3(0.11f, 0.15f, 0.27f), XMFLOAT3(0.82f, 0.87f, 1.00f),
			XMFLOAT3(0.34f, 0.42f, 0.66f), XMFLOAT3(0.20f, 0.24f, 0.40f), XMFLOAT3(0.12f, 0.12f, 0.18f),
			XMFLOAT3(0.28f, 0.33f, 0.48f), XMFLOAT3(0.08f, 0.10f, 0.19f), 1.0f,
		},
	};
	// STEP8: 色の組の番号(SkyColorSets の並びの順)
	constexpr int MorningColors = 0;
	constexpr int NoonColors = 1;
	constexpr int EveningColors = 2;
	constexpr int NightColors = 3;

	// STEP8: 時刻と色の組の対応
	struct SkyTimeKey
	{
		float hours;	// 時刻(時)
		int colors;		// その時刻の色の組の番号
	};

	// STEP8: 時刻の順に並べる。間の時刻は、前後の2組を混ぜて作る。同じ組が続く間は、色が変わらない
	const SkyTimeKey SkyTimeKeys[] =
	{
		{ 0.0f, NightColors },
		{ 4.5f, NightColors },
		{ 6.0f, MorningColors },
		{ 7.25f, MorningColors },
		{ 12.0f, NoonColors },
		{ 16.75f, EveningColors },
		{ 18.0f, EveningColors },
		{ 19.5f, NightColors },
		{ HoursPerDay, NightColors },
	};
	constexpr int SkyTimeKeyCount = _countof(SkyTimeKeys);

	namespace
	{
		// STEP4: 太陽の向き(地上から太陽へ向かう、長さ 1 の向き)。STEP8: 時刻に合わせて、傾いた円の上を1日で1周する
		Vec3 CalculateSunDirection(float hours)
		{
			// 円の上の角度。昇る時刻が 0 で、6時間ごとに 90 度進む
			const float angle = XM_2PI * (hours - SunriseHours) / HoursPerDay;
			const float azimuth = XMConvertToRadians(SunRiseAzimuthDegrees);
			const float elevation = XMConvertToRadians(SunMaxElevationDegrees);
			// 円を決める2本の向き。昇る向き(水平)と、そこから 90 度進んだ、一番高い向き
			const Vec3 rise(std::cos(azimuth), 0.0f, -std::sin(azimuth));
			const Vec3 highest(
				-std::cos(elevation) * std::sin(azimuth),
				std::sin(elevation),
				-std::cos(elevation) * std::cos(azimuth));
			return rise * std::cos(angle) + highest * std::sin(angle);
		}

		// STEP8: 2つの値を混ぜる。rate が 0 なら from、1 なら to
		float MixValue(float from, float to, float rate)
		{
			return from + (to - from) * rate;
		}

		// STEP8: 2つの色を混ぜる
		XMFLOAT3 MixColor(const XMFLOAT3& from, const XMFLOAT3& to, float rate)
		{
			return XMFLOAT3(
				MixValue(from.x, to.x, rate),
				MixValue(from.y, to.y, rate),
				MixValue(from.z, to.z, rate));
		}

		// STEP8: 時刻(時)の色の組を作る
		SkyColorSet CalculateColorSet(float hours)
		{
			// 今の時刻をはさむ、表の2行を探す
			int index = 0;
			while (index < SkyTimeKeyCount - 2 && hours >= SkyTimeKeys[index + 1].hours)
			{
				++index;
			}
			const SkyTimeKey& fromKey = SkyTimeKeys[index];
			const SkyTimeKey& toKey = SkyTimeKeys[index + 1];
			const float rate = (hours - fromKey.hours) / (toKey.hours - fromKey.hours);
			const SkyColorSet& from = SkyColorSets[fromKey.colors];
			const SkyColorSet& to = SkyColorSets[toKey.colors];
			return
			{
				MixColor(from.zenith, to.zenith, rate),
				MixColor(from.horizon, to.horizon, rate),
				MixColor(from.sun, to.sun, rate),
				MixColor(from.light, to.light, rate),
				MixColor(from.ambientSky, to.ambientSky, rate),
				MixColor(from.ambientGround, to.ambientGround, rate),
				MixColor(from.cloudLit, to.cloudLit, rate),
				MixColor(from.cloudShade, to.cloudShade, rate),
				MixValue(from.starAmount, to.starAmount, rate),
			};
		}

		// STEP8: 影を作る光の向き。低すぎるときは、方角はそのままで、高さだけを下限まで上げる
		Vec3 RaiseToLightHeight(const Vec3& direction)
		{
			const float minElevation = XMConvertToRadians(LightMinElevationDegrees);
			if (direction.y >= std::sin(minElevation))
			{
				return direction;
			}
			Vec3 flat(direction.x, 0.0f, direction.z);
			flat.normalize();
			return flat * std::cos(minElevation) + Vec3(0.0f, std::sin(minElevation), 0.0f);
		}
	}

	// コンストラクタ
	Sky::Sky(const std::shared_ptr<Stage>& stage) :
		GameObjectEx(stage),
		m_hours(StartHours)
	{
	}

	// 初期化処理
	void Sky::OnCreate()
	{
		// STEP3: 毎フレーム書き換えるので、動的なバッファにする
		m_buffer = InstanceBuffer::CreateDynamic(m_data);
		SetupDraw();
		// STEP3: 空の値は、最初のフレームの前に一度決めておく
		ApplySkyValues();
	}

	// STEP2: 球を空として描く
	void Sky::SetupDraw()
	{
		auto draw = AddComponent<PNTShaderDraw>();
		// 使うのは頂点の向きだけなので、大きさや位置は決めない(VSSky.hlsl が、カメラを中心にする)
		draw->SetBaseMesh(MeshKey::Sphere);
		draw->SetCompiledVertexShader(ShaderFile::VSSky);
		draw->SetCompiledPixelShader(ShaderFile::PSSky);
		// 球を内側から見るので、裏を向いた面も描く
		draw->SetCull(ShaderCull::None);
		// STEP6: 雲の形に使うノイズの画像(t1)
		draw->SetTexture(1, TextureKey::Noise);
		// STEP3: 空の値は t6(INCSky.hlsli の番号と合わせる)
		draw->SetBuffer(6, m_buffer);
		// 空は、影を落とさないし、受けない
		draw->SetCastShadow(false);
		draw->SetOwnShadowActive(false);
	}

	// STEP7: 時計を進める
	void Sky::OnUpdate(double delta)
	{
		const float deltaSeconds = ToSeconds(delta);
		m_cloudSeconds += deltaSeconds;

		// STEP8: RT を引いている間だけ時刻を進める。24 時を過ぎたら、0 時から続ける
		if (m_input.IsTimeAdvanceHeld())
		{
			m_hours += deltaSeconds * HoursPerDay / DayLengthSeconds;
			if (m_hours >= HoursPerDay)
			{
				m_hours -= HoursPerDay;
			}
		}
		ApplySkyValues();
	}

	// STEP3: 空の値を決めて配る。STEP8: 今の時刻の値にする
	void Sky::ApplySkyValues()
	{
		const SkyColorSet colors = CalculateColorSet(m_hours);
		const Vec3 sunDirection = CalculateSunDirection(m_hours);

		// STEP9: 主の光は、太陽が水平より上なら太陽、下なら月。月は、いつも太陽の反対側にある
		const bool isSunUp = sunDirection.y > 0.0f;
		const Vec3 bodyDirection = isSunUp ? sunDirection : -sunDirection;
		const XMFLOAT3 bodyLight = isSunUp ? colors.light : SkyColorSets[NightColors].light;
		// STEP8: 水平の近くでは光を弱めて、0 にする。STEP9: 0 の所で太陽と月が入れ替わるので、影の向きが急に変わって見えない
		const float strength = (std::min)(std::fabs(bodyDirection.y) / LightFadeHeight, 1.0f);

		// STEP4: 主の光。光が進む向きは、太陽(月)へ向かう向きの逆。太陽の向きは、ここで決めた1つだけを使う
		const std::shared_ptr<LightSet> lightSet = GetStage()->GetLightSet();
		Light light = lightSet->GetMainBaseLight();
		light.m_directional = -RaiseToLightHeight(bodyDirection);
		light.m_diffuseColor = Vec4(bodyLight.x * strength, bodyLight.y * strength, bodyLight.z * strength, 0.0f);
		light.m_specularColor = light.m_diffuseColor;
		lightSet->SetLight(lightSet->GetMainIndex(), light);
		// 環境光(空と地面の2色)
		lightSet->SetHemisphereAmbient(
			Vec4(colors.ambientSky.x, colors.ambientSky.y, colors.ambientSky.z, 1.0f),
			Vec4(colors.ambientGround.x, colors.ambientGround.y, colors.ambientGround.z, 1.0f));

		// STEP5: 霧の色は、地平線の空の色にする。遠くの物が、そのまま空に溶ける
		GetTypedStage<GameStage>()->GetFog()->SetColor(colors.horizon);

		// STEP3: シェーダーに渡す値
		SkyData& data = m_data[0];
		data.zenithColor = colors.zenith;
		data.horizonColor = colors.horizon;
		data.sunDirection = XMFLOAT3(sunDirection.x, sunDirection.y, sunDirection.z);
		data.sunColor = colors.sun;
		data.cloudLitColor = colors.cloudLit;
		data.cloudShadeColor = colors.cloudShade;
		// STEP9: 月の色と、星の見える量
		data.moonColor = SkyColorSets[NightColors].sun;
		data.starAmount = colors.starAmount;
	}

	// STEP3: 空の値を書く
	void Sky::OnUpdateConstantBuffers()
	{
		SkyData& data = m_data[0];
		// STEP6: 雲の値
		data.cloudCoverage = CloudCoverage;
		data.cloudOpacity = CloudOpacity;
		data.cloudScale = CloudScale;
		data.cloudWind = CloudWindVelocity;
		// STEP7: 雲を流す時計
		data.time = m_cloudSeconds;
		m_buffer->SetData(m_data);

		// 描画コンポーネントの値の用意は、土台のクラスの関数がする
		GameObjectEx::OnUpdateConstantBuffers();
	}

	// STEP8: 時刻を「時:分」の文字列にする(例 07:15)
	std::wstring Sky::GetTimeText() const
	{
		const int hour = static_cast<int>(m_hours);
		const int minute = static_cast<int>((m_hours - static_cast<float>(hour)) * 60.0f);
		std::wstringstream text;
		// 1桁のときは、前に 0 を足して2桁にする
		text << std::setfill(L'0') << std::setw(2) << hour << L":" << std::setw(2) << minute;
		return text.str();
	}

}
// end namespace basecross
