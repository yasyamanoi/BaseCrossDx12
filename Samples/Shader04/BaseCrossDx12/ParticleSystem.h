/*!
@file ParticleSystem.h
@brief 粒(火花や爆発の板)をまとめて持って、1回の命令で描くオブジェクト
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// 粒のデータ(ParticleData)をメンバ変数の型に使うので、ヘッダで読み込む
#include "ShaderUserData.h"
// 粒のデータを入れるバッファ
#include "InstanceBuffer.h"
// uint32_t、乱数、vector を使う
#include <cstdint>
#include <random>
#include <vector>

namespace basecross
{
	// STEP3: 粒の集まりの種類を決める値。火花と爆発は、同じクラスを、この値だけ変えて使う
	struct ParticleSystemSetting
	{
		// 粒に貼る画像のキー
		std::wstring textureKey;
		// 同時に出しておける粒の最大数(個)
		uint32_t maxCount = 0;
		// 重力加速度(m/秒^2)。下向きは負。0 なら落ちない
		float gravityY = 0.0f;
		// STEP5: 板を飛ぶ向きに伸ばす割合。画面に見える速さ 1m/秒 につき、長さを何倍ぶん足すか。0 なら伸ばさない
		float stretchPerSpeed = 0.0f;
		// STEP5: 伸ばして足す長さの上限(もとの一辺の何倍ぶんか)
		float maxStretch = 0.0f;
		// STEP6: 画像の中に並んだコマの、列と行の数。1 と 1 なら、コマ送りをしない
		uint32_t columns = 1;
		uint32_t rows = 1;
		// STEP6: 板を、カメラの側へ寄せて描く距離(m)。0 なら寄せない
		float towardCameraDistance = 0.0f;
	};

	// STEP3: 1回の飛び散り方を決める値(第20回の SparkBurst と同じ考え方)。
	// 速さと寿命は範囲で持ち、粒ごとに範囲の中から乱数で選ぶ
	struct ParticleBurst
	{
		// 一度に出す粒の数(個)
		int count = 0;
		// 粒の速さの範囲(m/秒)
		float minSpeed = 0.0f;
		float maxSpeed = 0.0f;
		// 粒の寿命の範囲(秒)
		float minLifeSeconds = 0.0f;
		float maxLifeSeconds = 0.0f;
		// 生まれたときの板の一辺の長さ(m)
		float size = 0.0f;
		// 生まれたときの色(画像の色に掛ける)
		XMFLOAT4 color = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	};

	// STEP1: 粒は GameObject ではなく、ParticleData の並びの1要素。このオブジェクトが、全部の粒を1つのバッファにして描く。
	// STEP4: 粒を動かすのは頂点シェーダー。CPU は、生まれたときの値を書くだけ
	class ParticleSystem : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		ParticleSystem(const std::shared_ptr<Stage>& stage, const ParticleSystemSetting& setting);
		~ParticleSystem() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数。時計を進める
		void OnUpdate(double delta) override;

		// 全部のオブジェクトの更新のあと、描く前に呼ばれる。バッファと、シェーダーに渡す値を用意する
		void OnUpdateConstantBuffers() override;

		// STEP3: 位置(m)から、設定(burst)のとおりに粒を出す。最大数を超えたら、一番古い粒から上書きする
		void Emit(const Vec3& position, const ParticleBurst& burst);

		// 生きている粒の数(個)を返す。画面に出すためだけに使う
		uint32_t CountAliveParticles() const;

		// 直前のフレームで、CPU が粒の更新とデータを送るのにかかった時間(ミリ秒)を返す
		double GetUpdateMilliseconds() const;

	private:
		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 全部の向きに偏りなく、ばらばらの向き(長さ1)を乱数で決めて返す
		Vec3 CalculateRandomDirection();

		// このオブジェクトの種類を決める値
		ParticleSystemSetting m_setting;

		// 乱数を作るエンジン(メルセンヌ・ツイスタ)
		std::mt19937 m_random;

		// 粒のデータ。最大数ぶんを先に用意して、使い回す。最初は寿命が 0 なので、どれも描かれない
		std::vector<ParticleData> m_particles;

		// m_particles を GPU に送るバッファ
		std::shared_ptr<InstanceBuffer> m_buffer;

		// 次に使う場所の番号
		uint32_t m_nextIndex = 0;

		// このオブジェクトができてからの時間(秒)。粒の生まれた時刻と、描く時刻に、同じ時計を使う
		float m_time = 0.0f;

		// 粒を書き換えて、まだバッファに渡していないとき true
		bool m_isDirty = false;

		// 今のフレームで数えている時間と、直前のフレームの時間(QueryPerformanceCounter の刻み)
		LONGLONG m_pendingTicks = 0;
		LONGLONG m_updateTicks = 0;
	};
}
// end namespace basecross
