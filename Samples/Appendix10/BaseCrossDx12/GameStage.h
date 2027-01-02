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
// 衝撃波の値(TubeEffect::InitParams)をメンバに持つ
#include "TubeEffect.h"
// std::vector を使う
#include <vector>


namespace basecross {

	// 引数で使うだけなので、ヘッダでは名前の宣言だけにする
	class Weapon;
	// 作ったプレイヤーを返すのに使う
	class Player;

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

		// 衝撃波を出すときの値。出す側は、AddGameObject<TubeEffect> に場所と一緒に渡す
		const TubeEffect::InitParams& GetShockwaveParams() const;

	private :
		// ステージを役割ごとに分けた関数(OnCreate から順に呼ぶ)
		// STEP2: 空の箱を作る
		void CreateSkybox();
		// STEP6: 主の光の向きを、空の画像の太陽に合わせる
		void SetupSunLight();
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
		// 衝撃波の値を詰める
		void SetupShockwaveParams();
		// 床の武器の場所にエフェクトを置く(光の柱と魔法陣)
		void CreateWeaponEffects(const std::shared_ptr<Weapon>& weapon);
		// プレイヤーを囲むオーラを置く
		void CreatePlayerAura(const std::shared_ptr<Player>& player);
		// 剣閃を描く物を置く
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
		std::shared_ptr<Player> CreatePlayer(const std::vector<StagePlacement>& placements);

		std::shared_ptr<Camera> m_camera;
		std::shared_ptr<LightSet> m_lightSet;
		// 衝撃波の値。何度も出すので、1度だけ詰めて使い回す
		TubeEffect::InitParams m_shockwaveParams;
	};

}
//end namespace basecross
