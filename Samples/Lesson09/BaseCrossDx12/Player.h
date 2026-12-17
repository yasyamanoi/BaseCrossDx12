/*!
@file Player.h
@brief プレイヤー(コントローラで動かす球)
*/


#pragma once
#include "stdafx.h"
// STEP4: PlayerInput をメンバ変数の型に使うので、ヘッダで読み込む
#include "PlayerInput.h"

namespace basecross
{
	class Player : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 最初の位置(単位はm)を受け取る
		Player(const std::shared_ptr<Stage>& stage, const Vec3& position);
		~Player() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 最初の位置を設定する
		void SetupTransform();

		// 移動方向と速さから、経過時間(秒)ぶんだけ位置を動かす
		void Move(float deltaSeconds);

		// STEP4: 見た目を、通常ともう1つの模様で交互に切り替える
		void ToggleLook();

		// STEP4: 最初の位置に戻す
		void ResetPosition();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// 通常ではない見た目(もう1つのテクスチャ)にしているとき true。最初は通常の見た目
		bool m_isAlternateLook = false;

		// STEP4: プレイヤーが何をしたいか(移動・ダッシュ・見た目の切り替え・リセット)を答えてくれるクラス。
		// Player だけが使い、寿命も Player と同じなので、ポインタではなく、そのまま持つ
		PlayerInput m_input;
	};
}
// end namespace basecross
