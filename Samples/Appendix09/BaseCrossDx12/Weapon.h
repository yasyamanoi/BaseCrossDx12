/*!
@file Weapon.h
@brief 武器(床に刺さっていて、拾われると手に持たれる)
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// 武器の値(WeaponData・WeaponStyle)をメンバ変数の型に使う
#include "WeaponData.h"

namespace basecross
{
	// レビューの結果。持ち主(寿命を決める側)と、借りる側。
	// 持ち主: ステージ。ステージが持つゲームオブジェクトの一覧(shared_ptr)に入っている間、武器は生きている。樽も同じ。
	// 借りる側: 武器のグループ(GetGroupVector は weak_ptr の一覧)と、持っている武器を覚えている Player は weak_ptr で持つ
	// (Animator も、取り付けた物を weak_ptr で覚えている)。
	// 借りる側は、使うときに lock() で shared_ptr にして、nullptr でないか確かめる。借りる側が持ち主の寿命を延ばさないので、
	// 武器がステージから外れると、借りる側からは自然に見えなくなる
	// 武器のクラスは1つだけ。片手剣も、ほかの武器も、このクラスに違う値を渡して作る
	class Weapon : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		// 置く位置(武器を刺す床の点。単位はm)と、武器の値・武器種の値を受け取る
		Weapon(const std::shared_ptr<Stage>& stage, const Vec3& position, const WeaponData& data, const WeaponStyle& style);
		~Weapon() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP3: 手に持たれたかどうかを設定する。持たれている間の位置と向きは、Animator が決める。床に戻すときは PutDown を使う
		void SetHeld(bool isHeld);

		// STEP5: 手に持たれているとき true
		bool IsHeld() const;

		// STEP3: 床に置く。手から外された武器を、床の点(単位はm)に、剣先を下にして少し傾けて刺す
		void PutDown(const Vec3& floorPosition);

		// STEP3: 床に刺さっている武器の、床の点(刃が床の面を通る点。単位はm)を返す。傾けて刺すと、Transform の位置は床の点の真上からずれるので、この関数で聞く。
		// 手に持たれている間は、床の点にならないので使わない
		Vec3 GetFloorPosition() const;

		// この武器の武器種(振る動きと、攻撃が当たる時間)を返す
		const WeaponStyle& GetStyle() const;

		// この武器の当たりの余裕(m)を返す
		float GetHitMargin() const;

		// この武器の剣閃の色(赤・緑・青)と、残る秒数を返す
		Vec3 GetTrailColor() const;
		float GetTrailSeconds() const;

		// STEP4: この武器の魔法陣の角の数を返す
		int GetCircleSides() const;

		// 手のボーンに取り付けるときの、ボーンからの相対の位置と向きの行列を返す。
		// 「どのボーンで持つか」は持つ側(キャラクター)が決めるが、「ボーンからどれだけずらすと柄が手に合うか」は、
		// 武器のモデルの形で決まる値なので、武器が持っている。別の武器を持たせるときも、持つ側は変えずに、武器ごとの値を使える
		Mat4x4 GetGripOffset() const;

		// 剣先(刃の先)の今の位置(ワールド。単位はm)を返す。Transform が覚えている世界の行列から求める
		Vec3 GetTipPosition() const;

		// 刃の付け根(鍔の上。刃が始まるところ)の今の位置(ワールド。単位はm)を返す。付け根から剣先までが、刃の長さ
		Vec3 GetBladeBasePosition() const;

	private:
		// 武器のモデルの Y 軸の上の点(モデルの座標での Y の値)の今の位置を、世界の座標にして返す
		Vec3 GetBladePoint(float modelY) const;

		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 最初の位置と大きさを設定する
		void SetupTransform();

		// STEP3: 剣先を下にして、刃が floorPosition で床の面を通るように、位置と向きを決める。床の点も覚える
		void PlaceOnFloor(const Vec3& floorPosition);

		// 拾える武器のグループ(SharedKey::Weapons)に、自分を入れる。グループが無ければ、最初の1本が作る
		void SetupGroup();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;

		// この武器の値と、武器種の値。参照ではなくコピーを持つので、渡した側の一覧が消えても使える
		const WeaponData m_data;
		const WeaponStyle m_style;

		// STEP3: 刺している床の点。持たれている間は、最後に刺していた点が残る
		Vec3 m_floorPosition = Vec3(0.0f, 0.0f, 0.0f);

		// 手に持たれているとき true。持たれている間の位置と向きは、Animator が毎フレーム決める
		bool m_isHeld = false;
	};
}
// end namespace basecross
