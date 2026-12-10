/*!
@file GameStage.h
@brief ゲームステージクラス
*/


#pragma once
#include "stdafx.h"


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
		// STEP2: ステージを役割ごとに分けた関数(OnCreate から順に呼ぶ)
		// 床を作る
		void CreateFloor();
		// STEP3: 箱の壁を作る
		void CreateWall();
		// STEP4: 階段を作る
		void CreateStairs();
		// STEP5: 円周上に並ぶ箱の輪を作る
		void CreateRing();
		// STEP6: 球を置く
		void CreateBalls();

		std::shared_ptr<Camera> m_camera;
		std::shared_ptr<LightSet> m_lightSet;
	};

}
//end namespace basecross
