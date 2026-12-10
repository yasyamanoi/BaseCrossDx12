/*!
@file SparkSystem.cpp
@brief 火花の粒をまとめて飛ばす入れ物(オブジェクトプール) 実体
*/

#include "stdafx.h"
#include "SparkSystem.h"
// 光の板を作って、数字を写すので読み込む
#include "SparkBoard.h"
// STEP2: std::find_if、std::count_if を使う
#include <algorithm>
// STEP2: std::sqrt、std::cos、std::sin を使う
#include <cmath>

namespace basecross
{
	// STEP2: 火花に掛ける重力加速度(m/秒^2)。1秒たつごとに、縦の速さが何 m/秒 変わるか。下向きなので負。
	// 第12回の騎士(Player の GravityAcceleration)と同じ式で自分で計算する。騎士は動きをきびきびさせるために -20 にしたが、
	// 火花は本物の重力(-9.8)にして、ふわっと落ちるようにした
	constexpr float SparkGravity = -9.8f;

	// コンストラクタ
	SparkSystem::SparkSystem() :
		// 乱数の種(エンジンの最初の状態)は、std::random_device が毎回違う値で決める。
		// 種を決めずに作ると、毎回同じ並びの乱数が出て、起動するたびに同じ火花になる
		m_random(std::random_device{}())
	{
	}

	// 粒と光の板を count 個ずつ作る
	void SparkSystem::Create(const std::shared_ptr<Stage>& stage, int count)
	{
		// 全部、空きの粒(isActive が false)で始める。vector に入れる数が決まっているので、先に場所を確保しておく
		m_sparks.resize(static_cast<size_t>(count));
		m_boards.reserve(static_cast<size_t>(count));
		for (int index = 0; index < count; ++index)
		{
			// 板はステージに作ってもらう。作った板は隠れていて、粒が飛んだときに Show で出る
			m_boards.push_back(stage->AddGameObject<SparkBoard>());
		}
	}

	// STEP3: 位置から、設定のとおりに粒を飛び散らせる
	void SparkSystem::Emit(const Vec3& position, const SparkBurst& burst)
	{
		// 乱数の分布(どんな範囲の値を、どんな偏りで出すか)。エンジンが作る乱数を、この範囲の値に直してくれる。
		// uniform_real_distribution は、範囲の中のどの値も同じ確率で出す
		std::uniform_real_distribution<float> speedDistribution(burst.minSpeed, burst.maxSpeed);
		std::uniform_real_distribution<float> lifeDistribution(burst.minLifeSeconds, burst.maxLifeSeconds);

		for (int emitted = 0; emitted < burst.count; ++emitted)
		{
			// 空いている粒を探す(第16回の BulletPool::Fire と同じ。範囲 for で書いた「最初の1つを探す」を find_if に任せる)
			const auto freeSpark = std::find_if(m_sparks.begin(), m_sparks.end(),
				[](const Spark& spark)
				{
					return !spark.isActive;
				});

			// 全部使用中なら、これ以上は出さない。end() の先は何も無いので、使う前に必ず確かめる。
			// 出そうとした数より少なくなるが、足りない分を無理に出す(使用中の粒を奪う)と、飛んでいる粒が急に消えて不自然になる
			if (freeSpark == m_sparks.end())
			{
				break;
			}

			// 向きは偏りのない乱数、速さと寿命は範囲の中の乱数。同じ設定でも、粒ごとにばらばらの値になる
			const float lifeSeconds = lifeDistribution(m_random);
			freeSpark->position = position;
			freeSpark->velocity = CalculateRandomDirection() * speedDistribution(m_random);
			freeSpark->remainingSeconds = lifeSeconds;
			freeSpark->lifeSeconds = lifeSeconds;
			freeSpark->startSize = burst.size;
			freeSpark->color = burst.color;
			freeSpark->isActive = true;

			// 出した瞬間から見えるように、すぐ板に写す。次の Update まで待つと、弾が消えてから火花が出るまでに、1フレーム何も見えない時間ができる
			ShowSpark(static_cast<size_t>(freeSpark - m_sparks.begin()));
		}
	}

	// 全部の粒を進める
	void SparkSystem::Update(float deltaSeconds)
	{
		for (size_t index = 0; index < m_sparks.size(); ++index)
		{
			// 参照で受けると、コピーせずに、vector の中の粒そのものを書き換えられる(コピーを書き換えても、元の粒は変わらない)
			Spark& spark = m_sparks[index];
			if (!spark.isActive)
			{
				continue;
			}

			// 重力で縦の速さを変え、その速さで位置を進める(第12回の Player::Fall と同じ順番)
			spark.velocity.y += SparkGravity * deltaSeconds;
			spark.position += spark.velocity * deltaSeconds;

			// 残りの時間を減らして、なくなったら空きに戻し、板を隠す
			spark.remainingSeconds -= deltaSeconds;
			if (spark.remainingSeconds <= 0.0f)
			{
				spark.isActive = false;
				const std::shared_ptr<SparkBoard> board = m_boards[index].lock();
				if (board)
				{
					board->Hide();
				}
				continue;
			}

			ShowSpark(index);
		}
	}

	// 使用中の粒を数える
	int SparkSystem::GetActiveCount() const
	{
		const auto activeCount = std::count_if(m_sparks.begin(), m_sparks.end(),
			[](const Spark& spark)
			{
				return spark.isActive;
			});
		return static_cast<int>(activeCount);
	}

	// 用意した粒の数を返す
	int SparkSystem::GetCount() const
	{
		return static_cast<int>(m_sparks.size());
	}

	// 全部の向きに偏りなく、ばらばらの向きを決める
	Vec3 SparkSystem::CalculateRandomDirection()
	{
		// 角度を2つ乱数で決めると、真上と真下の近くに向きが集まってしまう。
		// 球の表面は、高さ(Y)が同じ幅ごとに、同じ面積になる。そこで、高さ(-1 から 1)と、水平の角度(0 から 2π)を乱数で決める
		std::uniform_real_distribution<float> heightDistribution(-1.0f, 1.0f);
		std::uniform_real_distribution<float> angleDistribution(0.0f, XM_2PI);

		const float y = heightDistribution(m_random);
		const float angleRadians = angleDistribution(m_random);
		// 長さ 1 の向きなので、高さが y なら、水平の長さは √(1 - y^2)
		const float horizontalLength = std::sqrt(1.0f - y * y);
		return Vec3(horizontalLength * std::cos(angleRadians), y, horizontalLength * std::sin(angleRadians));
	}

	// index 番目の粒の数字を、光の板に写す
	void SparkSystem::ShowSpark(size_t index) const
	{
		const std::shared_ptr<SparkBoard> board = m_boards[index].lock();
		if (!board)
		{
			return;
		}

		// 残りの時間が寿命の何割か(1 から 0)。生まれた直後は 1、消える直前は 0 に近い
		const Spark& spark = m_sparks[index];
		const float lifeRatio = spark.remainingSeconds / spark.lifeSeconds;
		// 割合を掛けて、消えるにつれて板を小さく、色を暗くする。加算で描くので、色が暗いほど背景に溶けて見えなくなる
		board->Show(spark.position, spark.startSize * lifeRatio, Col4(spark.color.x * lifeRatio, spark.color.y * lifeRatio, spark.color.z * lifeRatio, 1.0f));
	}

}
// end namespace basecross
