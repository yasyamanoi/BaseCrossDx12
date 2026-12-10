/*!
@file SparkSystem.h
@brief 火花の粒をまとめて飛ばす入れ物(オブジェクトプール)
*/


#pragma once
#include "stdafx.h"
// 粒1つぶんの状態(Spark)と、飛び散り方の設定(SparkBurst)を使う
#include "Spark.h"
// STEP2: 粒を並べて持つので vector を、乱数のエンジンを持つので random を使う
#include <vector>
#include <random>

namespace basecross
{
	// 光の板の型。詳しい中身は SparkSystem.cpp で読み込む
	class SparkBoard;

	// STEP2: 火花の粒を、あらかじめまとめて用意しておき、必要になったら空いている粒を使い回す入れ物(オブジェクトプール。第16回の BulletPool と同じ考え方)。
	// GameObject ではない普通のクラスで、GameStage が持つ。
	// 粒の数字(Spark)を std::vector にまとめて持ち、重力や寿命の計算を Update の1か所で全部の粒に行う。
	// 見た目の光の板(SparkBoard)は、粒と同じ数だけ作っておき、計算した結果を最後に写すだけにする
	class SparkSystem
	{
	public :
		// コンストラクタ。乱数のエンジンの種を決める
		SparkSystem();

		// 粒と光の板を、count 個ずつ作る。板はステージに作ってもらうので、ステージを受け取る
		void Create(const std::shared_ptr<Stage>& stage, int count);

		// STEP3: 位置(m)から、設定(burst)のとおりに粒を飛び散らせる。空いている粒が足りないときは、足りない分は出さない
		void Emit(const Vec3& position, const SparkBurst& burst);

		// 経過時間(秒)だけ、全部の粒を進める。重力、移動、寿命、縮小と減光を計算して、光の板に写す
		void Update(float deltaSeconds);

		// 使用中の粒の数(個)を返す
		int GetActiveCount() const;

		// 用意した粒の数(個)を返す
		int GetCount() const;

	private:
		// 全部の向きに偏りなく、ばらばらの向き(長さ1)を乱数で決めて返す
		Vec3 CalculateRandomDirection();

		// index 番目の粒の数字を、光の板に写す。出した直後と、進めたあとの両方で使う
		void ShowSpark(size_t index) const;

		// 乱数を作るエンジン(メルセンヌ・ツイスタ)。使うたびに中の状態が進むので、メンバ変数に持つ
		std::mt19937 m_random;

		// 粒の数字。vector の n 番目の粒は、m_boards の n 番目の板と組になる
		std::vector<Spark> m_sparks;

		// 粒の見た目になる光の板。持ち主はステージの一覧で、ここは写すために見ているだけなので weak_ptr にする
		// (HpGauge の m_background と同じ。BulletPool の弾のように、使い回す持ち主の1人ではない。板は消さないので、寿命はステージと同じ)
		std::vector<std::weak_ptr<SparkBoard>> m_boards;
	};
}
// end namespace basecross
