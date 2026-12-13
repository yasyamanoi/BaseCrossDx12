/*!
@file AlertBoard.h
@brief 敵が騎士を追っているとき、頭上に出す「!」の板
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// 敵の頭上に出す「!」の板1枚。体力ゲージ(GaugeBoard)と同じく、板をカメラの視線の反対へ向ける(第19回の Billboard。弾(Bullet)はカメラの位置へ向けるので、向け方が違う)。
	// 立っている敵の頭上なので、Y 軸まわりだけ回してカメラの視線の反対へ向ける(上下には倒さない)。
	// 「いつ出すか」は自分では決めない。出す位置を Show で渡され、渡されたとおりに出すだけ(SparkBoard と同じ)。
	// 出す・隠すの判断は持ち主の敵がする。見せ方(この板)と、判定・行動(敵と状態)を、別のクラスに分けておく
	class AlertBoard : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		AlertBoard(const std::shared_ptr<Stage>& stage);
		~AlertBoard() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数。位置は Show で渡されるので、ここですることは無い(空)
		void OnUpdate(double delta) override;

		// 毎フレーム、全部の OnUpdate と衝突判定が終わったあとに呼ばれる関数。ここで板をカメラの視線の反対へ向ける
		void OnUpdate2(double delta) override;

		// 板の中心の位置(m)を渡して、板を出す。出している間は、敵が動くので、毎フレーム呼んで位置を更新する
		void Show(const Vec3& position);

		// 板を隠す。更新も止まる
		void Hide();

	private:
		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 大きさを決めて、Transform のコンポーネントを覚える
		void SetupTransform();

		// 使用中か隠れているかを切り替える。更新と描画をそろえて切り替える(SparkBoard と同じ)
		void SetActive(bool isActive);

		// 今の向き(Y軸まわりの角度。ラジアン)。Transform から読み戻すことはできないので、自分で覚える(GaugeBoard の m_yawRadians と同じ理由)
		float m_yawRadians = 0.0f;

		// Transform のコンポーネント。毎フレーム使うので、作ったときに1回だけ覚える
		std::shared_ptr<Transform> m_transform;
	};
}
// end namespace basecross
