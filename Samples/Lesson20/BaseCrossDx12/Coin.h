/*!
@file Coin.h
@brief コインのオブジェクト
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	class Coin : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// コインの中心の位置(単位はm)を受け取る
		Coin(const std::shared_ptr<Stage>& stage, const Vec3& position);
		~Coin() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// プレイヤーに集められたときに呼ぶ。自分を消す
		void Collect();

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置・大きさ・向きを設定する
		void SetupTransform();

		// 衝突判定を用意する
		void SetupCollision();

		// 今の回転角(m_spinDegrees)を Transform に設定する。SetupTransform と OnUpdate の両方から呼ぶ
		void ApplyRotation();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// 縦の軸まわりの回転角(単位は度)。前のフレームの値を覚えておくのでメンバ変数にする
		float m_spinDegrees = 0.0f;

		// STEP4: Transform のコンポーネント。毎フレーム使うので、作ったときに1回だけ覚える(Player の m_transform と同じ。理由は Player.h に書いた)。
		// 覚えるのは GetComponent のあと(SetupTransform の中)
		std::shared_ptr<Transform> m_transform;
	};
}
// end namespace basecross
