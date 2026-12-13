/*!
@file Player.h
@brief プレイヤー(コントローラで動かす球)
*/


#pragma once
#include "stdafx.h"
// STEP5: InputHandler をメンバ変数の型に使うので、ヘッダで読み込む
#include "ProjectUtil.h"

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

		// STEP5: A ボタンを押した瞬間に InputHandler から呼ばれる。見た目を通常ともう1つで切り替える
		// InputHandler は Player の外側のクラスなので、public にしないと呼べない
		void OnPushA();

		// STEP5: B ボタンを押した瞬間に InputHandler から呼ばれる。最初の位置に戻る
		void OnPushB();

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 最初の位置を設定する
		void SetupTransform();

		// STEP4: 動かすコントローラの状態を返す。接続されていなくても返すので、使う側が bConnected を確かめる
		const CONTROLLER_STATE& GetController() const;

		// STEP4: ボタンを押している間 true を返す。コントローラが無ければ false
		bool IsButtonDown(WORD button) const;

		// 左スティックの入力を、XZ平面の移動方向(長さ0から1)にして返す。コントローラが無ければ長さ0
		Vec3 GetMoveInput() const;

		// 移動方向と速さから、経過時間(秒)ぶんだけ位置を動かす
		void Move(float deltaSeconds);

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// STEP3: 通常ではない見た目(もう1つのテクスチャ)にしているとき true。最初は通常の見た目
		bool m_isAlternateLook = false;

		// STEP5: A と B を押した瞬間を調べて、OnPushA / OnPushB を呼んでくれるクラス
		InputHandler<Player> m_inputHandler;
	};
}
// end namespace basecross
