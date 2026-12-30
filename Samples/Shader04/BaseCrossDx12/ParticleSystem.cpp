/*!
@file ParticleSystem.cpp
@brief 粒(火花や爆発の板)をまとめて持って、1回の命令で描くオブジェクト 実体
*/

#include "stdafx.h"
#include "ParticleSystem.h"
// 描画コンポーネント
#include "PNTShaderDraw.h"
// メッシュとシェーダーのキー
#include "ResourceKeys.h"
// std::sqrt、std::cos、std::sin を使う
#include <cmath>

namespace basecross
{
	namespace
	{
		// 時間を測るための、今の刻みを返す
		LONGLONG GetTicks()
		{
			LARGE_INTEGER now;
			QueryPerformanceCounter(&now);
			return now.QuadPart;
		}
	}

	// コンストラクタ
	ParticleSystem::ParticleSystem(const std::shared_ptr<Stage>& stage, const ParticleSystemSetting& setting) :
		GameObjectEx(stage),
		m_setting(setting),
		// 乱数の種は std::random_device が毎回違う値で決める(第20回と同じ)
		m_random(std::random_device{}())
	{
	}

	// 初期化処理
	void ParticleSystem::OnCreate()
	{
		// 最大数ぶんを先に用意する。バッファを作るのは、この1回だけ
		m_particles.resize(m_setting.maxCount);
		// STEP3: 粒を出すたびに書き換えるので、動的なバッファにする
		m_buffer = InstanceBuffer::CreateDynamic(m_particles);
		SetupDraw();
	}

	// STEP1: 見た目(描画コンポーネント)を用意する
	void ParticleSystem::SetupDraw()
	{
		auto draw = AddComponent<PNTShaderDraw>();
		draw->SetBaseMesh(MeshKey::Particle);
		// 描く数は、バッファの要素の数(最大数)になる。終わった粒は、頂点シェーダーが大きさ 0 にする
		draw->SetInstanceBuffer(m_buffer);
		draw->SetCompiledVertexShader(ShaderFile::VSParticle);
		draw->SetCompiledPixelShader(ShaderFile::PSParticle);
		draw->SetTexture(0, m_setting.textureKey);
		// STEP2: 加算で描く。深度は調べるが、書かない
		draw->SetBlend(ShaderBlend::Additive);
		// 光の粒なので、影は落とさない
		draw->SetCastShadow(false);
		// STEP2: 不透明な物を描いたあとに描く。加算は、粒どうしの順番を変えても同じ色になるので、並べ替えは要らない
		SetAlphaActive(true);
	}

	// 更新処理。時計を進める
	void ParticleSystem::OnUpdate(double delta)
	{
		m_time += ToSeconds(delta);
	}

	// バッファと、シェーダーに渡す値を用意する
	void ParticleSystem::OnUpdateConstantBuffers()
	{
		// STEP4: バッファに渡すのは、粒を出したフレームだけ。同じフレームに何回出しても、ここで1回にまとめる
		if (m_isDirty)
		{
			const LONGLONG startTicks = GetTicks();
			m_buffer->SetData(m_particles);
			m_isDirty = false;
			m_pendingTicks += GetTicks() - startTicks;
		}
		m_updateTicks = m_pendingTicks;
		m_pendingTicks = 0;

		// STEP4: 粒の今の位置は、時刻から頂点シェーダーが計算する
		ParticleUserData data;
		data.time = m_time;
		data.gravityY = m_setting.gravityY;
		// STEP5: 飛ぶ向きに伸ばす値
		data.stretchPerSpeed = m_setting.stretchPerSpeed;
		data.maxStretch = m_setting.maxStretch;
		// STEP6: コマの数と、カメラの側へ寄せる距離
		data.columns = static_cast<float>(m_setting.columns);
		data.rows = static_cast<float>(m_setting.rows);
		data.towardCameraDistance = m_setting.towardCameraDistance;
		GetComponent<PNTShaderDraw>()->SetUserData(data);

		// STEP2: ステージは、後から描く物(SetAlphaActive の物)を、カメラから遠い順に描く。粒は深度を書かないので、
		// 粒のあとに手前の物(半透明の球など)が描かれると、粒が上から消されてしまう。
		// このオブジェクトをカメラの位置に置くと、距離が 0 になり、最後に描かれる。頂点シェーダーは World を使わないので、粒の位置は変わらない
		SetPosition(GetStage()->GetCamera()->GetEye());

		GameObjectEx::OnUpdateConstantBuffers();
	}

	// STEP3: 位置から、設定のとおりに粒を出す
	void ParticleSystem::Emit(const Vec3& position, const ParticleBurst& burst)
	{
		const LONGLONG startTicks = GetTicks();
		std::uniform_real_distribution<float> speedDistribution(burst.minSpeed, burst.maxSpeed);
		std::uniform_real_distribution<float> lifeDistribution(burst.minLifeSeconds, burst.maxLifeSeconds);

		for (int emitted = 0; emitted < burst.count; ++emitted)
		{
			// STEP3: 場所は順番に使う。最後まで行ったら先頭へ戻り、一番古い粒を上書きする
			ParticleData& particle = m_particles[m_nextIndex];
			m_nextIndex = (m_nextIndex + 1) % m_setting.maxCount;

			const Vec3 direction = CalculateRandomDirection();
			const float speed = speedDistribution(m_random);
			// STEP4: 書くのは、生まれたときの値だけ。このあと CPU は書き換えない
			particle.position = position;
			particle.birthTime = m_time;
			particle.velocity = direction * speed;
			particle.lifeSeconds = lifeDistribution(m_random);
			particle.color = burst.color;
			particle.size = burst.size;
		}
		m_isDirty = true;
		m_pendingTicks += GetTicks() - startTicks;
	}

	// 生きている粒を数える
	uint32_t ParticleSystem::CountAliveParticles() const
	{
		uint32_t count = 0;
		for (const ParticleData& particle : m_particles)
		{
			// まだ使っていない粒は寿命が 0 なので、数に入らない
			if (m_time - particle.birthTime < particle.lifeSeconds)
			{
				++count;
			}
		}
		return count;
	}

	// 刻みを、ミリ秒に直す
	double ParticleSystem::GetUpdateMilliseconds() const
	{
		LARGE_INTEGER frequency;
		QueryPerformanceFrequency(&frequency);
		return 1000.0 * static_cast<double>(m_updateTicks) / static_cast<double>(frequency.QuadPart);
	}

	// 全部の向きに偏りなく、ばらばらの向きを決める
	Vec3 ParticleSystem::CalculateRandomDirection()
	{
		// 球の表面は、高さ(Y)の同じ幅ごとに同じ面積になるので、高さと水平の角度を乱数で決める(第20回と同じ)
		std::uniform_real_distribution<float> heightDistribution(-1.0f, 1.0f);
		std::uniform_real_distribution<float> angleDistribution(0.0f, XM_2PI);

		const float y = heightDistribution(m_random);
		const float angleRadians = angleDistribution(m_random);
		const float horizontalLength = std::sqrt(1.0f - y * y);
		return Vec3(horizontalLength * std::cos(angleRadians), y, horizontalLength * std::sin(angleRadians));
	}

}
// end namespace basecross
