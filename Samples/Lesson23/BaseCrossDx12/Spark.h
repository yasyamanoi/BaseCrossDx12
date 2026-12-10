/*!
@file Spark.h
@brief 火花の粒1つぶんの状態(データ)と、1回の飛び散り方の設定、火花を頼む関数
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// 火花の粒1つぶんの状態をまとめた構造体。
	// 持つのは数字(データ)だけで、動かす処理(重力を掛ける、位置を進める)は持たない。
	// 見た目の光の板(SparkBoard)も持たない。数字を動かしておいて、板には最後に写すだけにする。
	// こうしておくと、粒が100個あっても、動かす処理は1か所に書けばよい
	struct Spark
	{
		// 今の位置(m)
		Vec3 position = Vec3(0.0f, 0.0f, 0.0f);
		// 今の速度(m/秒)
		Vec3 velocity = Vec3(0.0f, 0.0f, 0.0f);
		// 消えるまでの残りの時間(秒)
		float remainingSeconds = 0.0f;
		// 飛び始めたときの寿命(秒)。「残り ÷ 寿命」で、あとどれだけ生きているかの割合(1 から 0)が出る
		float lifeSeconds = 0.0f;
		// 飛び始めたときの、板の一辺の長さ(m)。割合を掛けて、だんだん縮める
		float startSize = 0.0f;
		// 一番明るいときの色(赤・緑・青の明るさ)。割合を掛けて、だんだん暗くする
		Col4 color = Col4(0.0f, 0.0f, 0.0f, 1.0f);
		// 使用中(飛んでいる)なら true、空きなら false
		bool isActive = false;
	};

	// 1回の飛び散り方の設定をまとめた構造体。粒の数、速さ、寿命、大きさ、色。
	// 「当たった」と「壊れた」で数字だけを変えたいので、数字をひとまとめにして、Emit に渡す。
	// 粒が飛ぶ処理は1つのまま、渡す設定を変えるだけで、飛び散り方を変えられる。
	// 速さと寿命は、最小と最大の範囲を決めておき、粒ごとに範囲の中から乱数で選ぶ(同じ値ばかりだと、粒が揃いすぎて不自然になる)
	struct SparkBurst
	{
		// 一度に出す粒の数(個)
		int count = 0;
		// 粒の速さの範囲(m/秒)
		float minSpeed = 0.0f;
		float maxSpeed = 0.0f;
		// 粒の寿命の範囲(秒)
		float minLifeSeconds = 0.0f;
		float maxLifeSeconds = 0.0f;
		// 飛び始めたときの、板の一辺の長さ(m)
		float size = 0.0f;
		// 一番明るいときの色(赤・緑・青の明るさ。4つ目(アルファ)は 1)
		Col4 color = Col4(0.0f, 0.0f, 0.0f, 1.0f);
	};

	// 飛び散り方の設定の例。使う側は SparkPreset::Hit のように書く。
	// ヘッダに置く変数には inline を付ける(ResourceKeys.h と同じ理由)。値は変えないので const
	namespace SparkPreset
	{
		// 弾が何かに当たったときの、小さな火花
		inline const SparkBurst Hit =
		{
			8,								// 粒の数(個)
			2.0f, 5.0f,						// 速さの範囲(m/秒)
			0.3f, 0.6f,						// 寿命の範囲(秒)
			0.2f,							// 板の一辺(m)。弾(0.3m)より小さい
			Col4(1.0f, 0.8f, 0.3f, 1.0f)	// 色。黄色がかったオレンジ
		};

		// 樽が壊れたときの、大きな飛び散り。粒が多く、速く、長く生き、大きい
		inline const SparkBurst Break =
		{
			40,								// 粒の数(個)
			3.0f, 8.0f,						// 速さの範囲(m/秒)
			0.6f, 1.2f,						// 寿命の範囲(秒)
			0.35f,							// 板の一辺(m)
			Col4(1.0f, 0.5f, 0.15f, 1.0f)	// 色。赤みのあるオレンジ
		};

		// 課題1: コインを拾ったときの、小さな金色の火花。弾が当たったときより、粒が少なく、ゆっくり飛ぶ
		inline const SparkBurst Collect =
		{
			6,								// 粒の数(個)
			1.5f, 3.5f,						// 速さの範囲(m/秒)
			0.3f, 0.6f,						// 寿命の範囲(秒)
			0.15f,							// 板の一辺(m)。コイン(0.8m)よりずっと小さい
			Col4(1.0f, 0.85f, 0.2f, 1.0f)	// 色。金色
		};
	}

	// レビュー2: ステージに、位置(m)から、設定(burst)のとおりに火花を飛び散らせてほしいと頼む。弾・樽・コインが使う。
	// 以前は、この3つのクラスが、それぞれ「GameStage を取り出して頼む」同じ処理を書いていた。
	// stage が GameStage でなければ(火花を持たないステージなら)、何もしない。
	// 定義は Spark.cpp。GameStage を知っているのは Spark.cpp だけなので、使う側は GameStage.h を読み込まなくてよい
	void RequestSparks(const std::shared_ptr<Stage>& stage, const Vec3& position, const SparkBurst& burst);
}
// end namespace basecross
