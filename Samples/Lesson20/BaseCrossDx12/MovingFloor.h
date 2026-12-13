/*!
@file MovingFloor.h
@brief 2つの端のあいだを往復する動く床
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	class MovingFloor : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 往復する2つの端の位置(中心。単位はm)と、大きさ(m)を受け取る
		MovingFloor(const std::shared_ptr<Stage>& stage, const Vec3& startPosition, const Vec3& endPosition, const Vec3& size);
		~MovingFloor() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// 前のフレームから、このフレームまでに動いた量(m)を返す。床に乗っている物を、一緒に運ぶために使う
		Vec3 GetMovement() const;

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置と大きさを設定する
		void SetupTransform();

		// 衝突判定を用意する
		void SetupCollision();

		// 経過時間から、往復のどこにいるかの割合(0 から 1。0 が startPosition、1 が endPosition)を返す。
		// 端では止まるので、止まっている間は 0 か 1 のまま変わらない
		float CalculateRatio() const;

		// 生成時に受け取った値を覚えておくメンバ変数
		// 往復の片方の端の位置(m)。最初はここにいる
		Vec3 m_startPosition;
		// 往復のもう片方の端の位置(m)
		Vec3 m_endPosition;
		// 大きさ(m)
		Vec3 m_size;

		// 動き始めてからの経過時間(秒)。往復1回分(CycleSeconds)で 0 に戻る
		float m_elapsedSeconds = 0.0f;

		// このフレームに動いた量(m)。毎フレーム、OnUpdate で動かす前の位置との差を覚える
		Vec3 m_movement = Vec3(0.0f, 0.0f, 0.0f);

		// STEP4: Transform のコンポーネント。毎フレーム使うので、作ったときに1回だけ覚える(Player の m_transform と同じ。理由は Player.h に書いた)。
		// 覚えるのは GetComponent のあと(SetupTransform の中)
		std::shared_ptr<Transform> m_transform;
	};
}
// end namespace basecross
