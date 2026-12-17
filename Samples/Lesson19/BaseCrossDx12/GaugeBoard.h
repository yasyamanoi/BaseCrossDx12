/*!
@file GaugeBoard.h
@brief 体力ゲージの板1枚(縦軸だけカメラの視線の反対を向く板)
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// STEP3: 体力ゲージを作る板1枚。背景の板と、残りを表す板の両方に使う。
	// 樽の上のように、立っている物の上に出すので、Y 軸まわりだけ回してカメラの視線の反対へ向ける(上下には倒さない)
	class GaugeBoard : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// ゲージ全体の中心の位置(m)、満タンのときの幅(m)、高さ(m)、カメラ側へ出す距離(m)、色を受け取る
		GaugeBoard(const std::shared_ptr<Stage>& stage, const Vec3& gaugeCenter, float fullWidth, float height, float frontOffset, const Col4& color);
		~GaugeBoard() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数。板の向きと位置は OnUpdate2 で決めるので、ここですることは無い(空)。
		// GameObject で決まっている関数なので、書かないと板を作れない
		void OnUpdate(double delta) override;

		// 毎フレーム、全部の OnUpdate と衝突判定が終わったあとに呼ばれる関数。ここでカメラの視線の反対へ向ける
		void OnUpdate2(double delta) override;

		// 満タンの幅に対する、板の幅の割合を決める(0 から 1。範囲の外は収める)
		void SetRatio(float ratio);

		// 板の色を決める
		void SetColor(const Col4& color);

	private:
		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 最初の位置と大きさを設定する
		void SetupTransform();

		// カメラの視線の反対へ向け、割合に合わせた大きさと位置にする
		void Place();

		// 生成時に受け取った値を覚えておくメンバ変数
		// ゲージ全体の中心の位置(m)
		Vec3 m_gaugeCenter;
		// 満タンのときの幅(m)
		float m_fullWidth;
		// 高さ(m)
		float m_height;
		// カメラ側へ出す距離(m)
		float m_frontOffset;
		// 最初の色
		Col4 m_color;

		// 満タンの幅に対する、板の幅の割合(0 から 1)
		float m_ratio = 1.0f;

		// 今の向き(Y軸まわりの角度。ラジアン)。Transform から読み戻すことはできないので、自分で覚える(Player の m_yawRadians と同じ理由)
		float m_yawRadians = 0.0f;

		// Transform と描画のコンポーネント。毎フレーム使うので、作ったときに1回だけ覚える
		std::shared_ptr<Transform> m_transform;
		std::shared_ptr<PCTStaticDraw> m_draw;
	};
}
// end namespace basecross
