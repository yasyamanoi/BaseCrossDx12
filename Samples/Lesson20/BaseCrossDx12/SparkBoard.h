/*!
@file SparkBoard.h
@brief 火花の粒1つぶんの見た目になる光の板
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// STEP1: 火花の粒1つぶんの見た目になる、光の板。弾(Bullet)と同じ光の画像(point.png)を、加算で描く。
	// この板は自分では動かない。位置・大きさ・色は外から Show で渡され、渡されたとおりに出すだけ。
	// 粒の動き(重力や寿命)は、Spark の数字として別の所で計算する。見た目と動きを分けておくと、動きを変えるときに板のクラスを触らなくてよい
	class SparkBoard : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		SparkBoard(const std::shared_ptr<Stage>& stage);
		~SparkBoard() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数。位置・大きさ・色は Show で渡されるので、ここですることは無い(空)。
		// GameObject で決まっている関数なので、書かないと板を作れない
		void OnUpdate(double delta) override;

		// 毎フレーム、全部の OnUpdate と衝突判定が終わったあとに呼ばれる関数。ここで板をカメラのほうへ向ける
		void OnUpdate2(double delta) override;

		// 位置(m)・一辺の長さ(m)・色(赤・緑・青の明るさ)を渡して、板を出す。出している間は、毎フレーム呼んで更新する
		void Show(const Vec3& position, float size, const Col4& color);

		// 板を隠す。更新も止まる
		void Hide();

	private:
		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// Transform のコンポーネントを覚える
		void SetupTransform();

		// 使用中か空きかを切り替える。更新と描画をそろえて切り替える(Bullet::SetActive と同じ)
		void SetActive(bool isActive);

		// 今の向き(x がピッチ、y がヨー、z がロール。ラジアン)。Transform から読み戻すことはできないので、自分で覚える(Bullet の m_rotationRadians と同じ理由)
		Vec3 m_rotationRadians = Vec3(0.0f, 0.0f, 0.0f);

		// Transform と描画のコンポーネント。粒は100個以上になり、毎フレーム全部が Show と OnUpdate2 で使うので、作ったときに1回だけ覚える(Bullet と同じ)。
		// 覚えるのは AddComponent / GetComponent のあと(SetupDraw と SetupTransform の中)。
		// STEP4: 覚える効果を測った。Debug ビルドで、1フレームの更新(UpdateStage)の時間を測った(3回の中央値)。
		// 粒の板を 1024 枚用意して約 940 粒を同時に飛ばすと、毎回 GetComponent で探す形が 15.7ms、覚える形が 10.9ms。
		// 板 128 枚で約 120 粒なら、探す形が 4.4ms、覚える形が 3.8ms。
		// 板の更新(Update と OnUpdate2)だけを測ると、約 940 粒で、探す形が 4.3 から 5.0ms、覚える形が 1.2 から 1.5ms。
		// 板が少ないうちは差が小さく、増えるほど差が開く
		std::shared_ptr<Transform> m_transform;
		std::shared_ptr<PCTStaticDraw> m_draw;
	};
}
// end namespace basecross
