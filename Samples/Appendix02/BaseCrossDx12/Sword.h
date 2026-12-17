/*!
@file Sword.h
@brief 剣(床に落ちていて、拾われると手に持たれる)
*/


#pragma once
#include "stdafx.h"
// STEP1: 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"

namespace basecross
{
	// STEP4: レビューの結果。持ち主(寿命を決める側)と、借りる側。
	// 持ち主: ステージ。ステージが持つゲームオブジェクトの一覧(shared_ptr)に入っている間、剣は生きている。樽も同じ。
	// 借りる側: 武器のグループ(GetGroupVector は weak_ptr の一覧)と、持っている剣を覚えている Player は weak_ptr で持つ
	// (Animator も、取り付けた物を weak_ptr で覚えている)。
	// 借りる側は、使うときに lock() で shared_ptr にして、nullptr でないか確かめる。借りる側が持ち主の寿命を延ばさないので、
	// 剣がステージから外れると、借りる側からは自然に見えなくなる
	class Sword : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		// 置く位置(剣の真下の床の点。単位はm)を受け取る
		Sword(const std::shared_ptr<Stage>& stage, const Vec3& position);
		~Sword() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP1: 手に持たれたかどうかを設定する。持たれている間は、床の上でのゆっくりした回転をやめる
		void SetHeld(bool isHeld);

		// STEP1: 床に置く。手から外された剣を、床の点(単位はm)に寝かせて、また床の上で回る状態に戻す
		void PutDown(const Vec3& floorPosition);

		// STEP1: 手のボーンに取り付けるときの、ボーンからの相対の位置と向きの行列を返す。
		// 「どのボーンで持つか」は持つ側(キャラクター)が決めるが、「ボーンからどれだけずらすと柄の真ん中が手に合うか」は、
		// 剣のモデルの形で決まる値なので、剣が持っている。別の武器を持たせるときも、持つ側は変えずに、武器ごとの値を使える
		Mat4x4 GetGripOffset() const;

		// STEP3: 剣先(刃の先)の今の位置(ワールド。単位はm)を返す。Transform が覚えている世界の行列から求める
		Vec3 GetTipPosition() const;

		// STEP3: 刃の付け根(鍔の上。刃が始まるところ)の今の位置(ワールド。単位はm)を返す。付け根から剣先までが、刃の長さ
		Vec3 GetBladeBasePosition() const;

	private:
		// STEP3: 剣のモデルの Y 軸の上の点(モデルの座標での Y の値)の今の位置を、世界の座標にして返す
		Vec3 GetBladePoint(float modelY) const;

		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 最初の位置と大きさを設定する
		void SetupTransform();

		// STEP1: 拾える武器のグループ(SharedKey::Weapons)に、自分を入れる。グループが無ければ、最初の1本が作る
		void SetupGroup();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// STEP1: 床の上でゆっくり回っている向き(Y軸まわり。単位は度)。拾える物だと見て分かるように回す
		float m_spinDegrees = 0.0f;

		// STEP1: 手に持たれているとき true。持たれている間の位置と向きは、Animator が毎フレーム決める
		bool m_isHeld = false;
	};
}
// end namespace basecross
