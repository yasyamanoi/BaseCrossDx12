/*!
@file GameStage.h
@brief ゲームステージクラス
*/


#pragma once
#include "stdafx.h"
// ステージに置く物のデータ(種類・位置・速さ)
#include "StagePlacement.h"
// 武器の一覧を引数に使う
#include "WeaponData.h"
// std::vector を使う
#include <vector>


namespace basecross {

	//--------------------------------------------------------------------------------------
	// ゲームステージ
	//--------------------------------------------------------------------------------------
	class GameStage : public Stage
	{
	public:
		GameStage(ID3D12Device* pDevice) :
			Stage(pDevice)
		{
		}

		virtual ~GameStage() {}

		//構築時処理
		virtual void OnCreate()override;

		//カメラをを得る
		virtual std::shared_ptr<Camera> GetCamera() const override
		{
			return m_camera;
		}

		//ライトセットを得る
		virtual std::shared_ptr<LightSet> GetLightSet() const override
		{
			return m_lightSet;
		}

		//カメラとライト更新
		virtual void UpdateCameraLight(double elapsedTime)override
		{
			m_camera->OnUpdate(elapsedTime);
			m_lightSet->OnUpdate(elapsedTime);
		}

	private :
		// ステージを役割ごとに分けた関数(OnCreate から順に呼ぶ)
		// 床を作る
		void CreateFloor();
		// 箱の壁を作る
		void CreateWall();
		// 階段を作る
		void CreateStairs();
		// 円周上に並ぶ箱の輪を作る
		void CreateRing();
		// 2本の柱と横木でできた門を作る
		void CreateGate();
		// カメラの動きを確かめるための、背の高い壁を置く
		void CreateCameraWall();
		// 置く物のデータ(placements)から、球を作る
		void CreateBalls(const std::vector<StagePlacement>& placements);
		// 床の下に、落ちた物を片付ける領域を置く
		void CreateFallZone();
		// 自分で作った形の看板を立てる
		void CreateArrowBoard();
		// 軌道のアーチを置く
		void CreateThrowArc();
		// STEP1: 剣閃を描く物を置く
		void CreateWeaponTrailRenderer();

		// 武器のファイル(weapons.json)を読んで、一覧を返す。モデルが登録されていない武器があれば例外にする
		WeaponCatalog LoadWeaponCatalog() const;
		// 置く物のデータから、武器を作る。置いた武器は、自分で武器のグループに入るので、ステージは覚えない
		void CreateWeapons(const std::vector<StagePlacement>& placements, const WeaponCatalog& catalog);
		// 武器種の動きの名前が、プレイヤーのモデルにあるかを調べる。無ければ例外にする
		void CheckWeaponClips(const WeaponCatalog& catalog, const std::shared_ptr<GameObject>& player) const;
		// 置く物のデータから、樽を作る
		void CreateBarrels(const std::vector<StagePlacement>& placements);
		// 置く物のデータから、プレイヤーを作る。カメラに追いかけさせるため、作ったプレイヤーを返す
		std::shared_ptr<GameObject> CreatePlayer(const std::vector<StagePlacement>& placements);

		std::shared_ptr<Camera> m_camera;
		std::shared_ptr<LightSet> m_lightSet;
	};

}
//end namespace basecross
