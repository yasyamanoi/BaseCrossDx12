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
		std::shared_ptr<Camera> m_camera;
		std::shared_ptr<LightSet> m_lightSet;
	};

}
//end namespace basecross
