/*!
@file Spark.cpp
@brief 火花を頼む関数 実体
*/

#include "stdafx.h"
#include "Spark.h"
// 火花を持っているステージ(GameStage)に頼むので読み込む。GameStage を知っているのは、この .cpp だけでよい
#include "GameStage.h"

namespace basecross
{
	// ステージに、火花を飛び散らせてほしいと頼む
	void RequestSparks(const std::shared_ptr<Stage>& stage, const Vec3& position, const SparkBurst& burst)
	{
		// 火花を持っているのは GameStage。引数は Stage 型なので、dynamic_pointer_cast で GameStage 型に直して頼む。
		// 別のステージ(タイトルなど)だったら nullptr になるので、使う前に確かめる(Scene::UpdateUI と同じ)
		const std::shared_ptr<GameStage> gameStage = std::dynamic_pointer_cast<GameStage>(stage);
		if (!gameStage)
		{
			return;
		}
		gameStage->EmitSparks(position, burst);
	}

}
// end namespace basecross
