/*!
@file Box.h
@brief 箱のオブジェクト
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// 剣で叩かれる物の共通の窓口
#include "Hittable.h"

namespace basecross
{
	// Dynamic の箱は剣で叩かれて飛ぶので、Hittable も継承する(親が2つになる。Hittable は関数だけの窓口)
	class Box : public GameObjectEx, public Hittable
	{
	public :
		// コンストラクタとデストラクタ
		// 見た目(テクスチャのキー)・位置・大きさ・向き(Y軸まわりの角度。単位は度)・物理のボディの種類・重さ(kg)を受け取る。
		// 回る速さ(spinSpeedDegrees)の引数は、ボディの種類に置き換えた。理由は Box.cpp の SetupCollision に書いた。
		// 重さは、Dynamic の箱だけが使う。省略(0)すると、大きさから決まる。省略できるので、Static の箱を作る側は書かなくてよい
		Box(const std::shared_ptr<Stage>& stage, const std::wstring& textureKey, const Vec3& position, const Vec3& scale, float rotationYDegrees, PhysicsBodyType bodyType, float mass = 0.0f);
		~Box() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// 叩かれる物かどうか。Dynamic の箱だけが、剣で叩かれて飛ぶ(Static の箱は動かないので、調べる対象から外す)
		bool CanBeHit() const override;

		// 箱の真ん中の位置(単位はm)を返す
		Vec3 GetHitCenter() const override;

		// 箱の大きさを表す半径(単位はm)を返す。いちばん長い辺の半分
		float GetHitRadius() const override;

		// 真ん中から direction の向きに、表面の外に出るまでの距離(m)を返す
		float GetSurfaceDistance(const Vec3& direction) const override;

		// 剣で叩かれたときに呼ぶ。箱は壊さず、押し飛ばすだけ。
		// direction は、叩いた側から箱へ向かう水平の向き(長さ1。0でもよい)。飛ぶ向きは、これに上向きの成分を足して決まる
		void TakeHit(const Vec3& direction) override;

		// STEP5: 動かない(Static の)箱なら true。跡は、動かない箱には付けて、動く箱には付けない
		bool IsStatic() const
		{
			return m_bodyType == PhysicsBodyType::Static;
		}

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置・大きさ・向きを設定する
		void SetupTransform();

		// 物理のボディを用意する
		void SetupCollision();

		// 生成時に受け取った値を覚えておくメンバ変数
		// 貼るテクスチャのキー(SetupDraw で使う)
		std::wstring m_textureKey;
		Vec3 m_startPosition;
		Vec3 m_startScale;
		// 最初の向き(Y軸まわりの角度。単位は度)。置いたあとは、物理(Dynamic のとき)が向きを決める
		float m_startRotationYDegrees;
		// 物理のボディの種類(Static は動かない、Dynamic は物理で動く)
		PhysicsBodyType m_bodyType;
		// 箱の重さ(kg)。0 なら、大きさから決まる(Dynamic のときだけ使う)
		float m_mass;
	};
}
// end namespace basecross
