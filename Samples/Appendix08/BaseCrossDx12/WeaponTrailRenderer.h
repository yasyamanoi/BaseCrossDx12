/*!
@file WeaponTrailRenderer.h
@brief 剣閃を描くゲームオブジェクト
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// STEP3: 何本もの剣閃を入れる(std::vector)
#include <vector>

namespace basecross
{
	class Weapon;
	class WeaponTrail;

	// STEP1: 剣閃を持ち、描くゲームオブジェクト。剣閃を出す側(Player)は、StartTrail で始め、返された剣閃の End で終える
	class WeaponTrailRenderer : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		WeaponTrailRenderer(const std::shared_ptr<Stage>& stage);
		~WeaponTrailRenderer() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP1: 全部のゲームオブジェクトの更新(コンポーネントと物理を含む)のあとに呼ばれる更新用関数
		void OnUpdate2(double delta) override;

		// STEP1: weapon の剣閃を始める。持ち主はこのクラスなので、呼んだ側は weak_ptr で覚える
		std::shared_ptr<WeaponTrail> StartTrail(const std::shared_ptr<Weapon>& weapon);

		// STEP1: 出ている剣閃を、すぐに全部消す
		void ClearTrails();

	private:
		// STEP1: 毎フレーム書き換えられるメッシュを用意する
		void SetupMesh();

		// STEP1: 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// STEP3: 全部の剣閃の形をつなげて、メッシュに入れる
		void UpdateMesh();

		// STEP3: 出ている剣閃。古い順に並ぶ
		std::vector<std::shared_ptr<WeaponTrail>> m_trails;

		// STEP1: 帯のメッシュ。描画コンポーネントはメッシュを weak_ptr で借りるだけなので、持ち主のこのクラスが持ち続ける
		std::shared_ptr<BaseMesh> m_trailMesh;
	};
}
// end namespace basecross
