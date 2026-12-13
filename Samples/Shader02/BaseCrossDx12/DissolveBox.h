/*!
@file DissolveBox.h
@brief 溶けて消える箱のオブジェクト
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// STEP7: 剣で叩かれる物の共通の窓口
#include "Hittable.h"
// STEP7: PlayerInput をメンバ変数の型に使うので、ヘッダで読み込む
#include "PlayerInput.h"

namespace basecross
{
	// STEP7: 剣で叩かれる物なので、Hittable も継承する(親が2つになる。Hittable は関数だけの窓口)
	class DissolveBox : public GameObjectEx, public Hittable
	{
	public :
		// コンストラクタとデストラクタ
		// 位置(箱の中心。単位はm)と、大きさ(縦・横・奥行き。単位はm)を受け取る
		DissolveBox(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& scale);
		~DissolveBox() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP7: 叩かれる物かどうか。ふつうの箱のときだけ true(溶けている途中・消えている・戻っている途中は、叩かれない)
		bool CanBeHit() const override;

		// STEP7: 箱の真ん中の位置(単位はm)を返す
		Vec3 GetHitCenter() const override;

		// STEP7: 箱の大きさを表す半径(単位はm)を返す。いちばん長い辺の半分
		float GetHitRadius() const override;

		// STEP7: 剣で叩かれたときに呼ぶ。溶け始める。direction(叩いた側から箱へ向かう水平の向き)は、箱が動かないので使わない
		void TakeHit(const Vec3& direction) override;

	private:
		// STEP8: 影は、描画コンポーネント(PNTShaderDraw)が落とすので、ライブラリの Shadowmap を付ける関数(SetupShadow)は無くした

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置・大きさを設定する
		void SetupTransform();

		// 物理のボディを用意する
		void SetupCollision();

		// STEP6: 今の進み具合から、しきい値を求める(消える割合の元になる値)
		float CalculateThreshold() const;

		// STEP6: しきい値を描画コンポーネントへ渡す(STEP7 からは、当たりを止めるか戻すかも決める)
		void ApplyDissolve();

		// STEP7: 逆の向きに溶かして、元の箱に戻す。溶け切った箱も戻る
		void Restore();

		// STEP7: 当たりを止める(false)か、戻す(true)。溶けている途中の箱に、騎士がぶつからず、通り抜けられるようにする
		void SetCollisionActive(bool isActive);

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;
		Vec3 m_startScale;

		// STEP7: 溶け方の状態。はじめは Solid(ふつうの箱)
		enum class DissolveState
		{
			Solid,		// ふつうの箱
			Dissolving,	// 溶けている途中
			Gone,		// 溶け切って、描かなくなった
			Restoring,	// 戻っている途中
		};

		// STEP7: 溶ける状態と、進み具合(0 のとき元の箱、1 のとき全部消える)。前のフレームの値を覚えておくのでメンバ変数にする
		DissolveState m_state = DissolveState::Solid;
		float m_progress = 0.0f;

		// STEP7: 当たりが有効なとき true。はじめは有効。止めたり戻したりするのは、値が変わったときだけにする
		bool m_isCollisionActive = true;

		// STEP7: 戻したいことを答えてもらうクラス(ボタンの割り当ては、PlayerInput だけが知っている)
		PlayerInput m_input;
	};
}
// end namespace basecross
