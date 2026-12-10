/*!
@file GameStage.cpp
@brief ゲームステージクラス　実体
*/

#include "stdafx.h"
#include "GameStage.h"
// 使うクラスのヘッダを読み込む
#include "Box.h"

namespace basecross
{
	// ゲームステージの初期化処理
	void GameStage::OnCreate()
	{
		//カメラとライトの設定
		m_camera = ObjectFactory::Create<PerspecCamera>();
		m_camera->SetEye(Vec3(0, 3.43f, -6.37f));
		m_camera->SetAt(Vec3(0, 0.0f, 0));
		m_lightSet = ObjectFactory::Create<LightSet>();

		// STEP4: 箱を3つ置く(位置、大きさ、Y軸まわりの角度)
		AddGameObject<Box>(Vec3(-2.0f, 0.5f, 0.0f), Vec3(1.0f, 1.0f, 1.0f), 0.0f);
		AddGameObject<Box>(Vec3(0.0f, 1.0f, 0.0f), Vec3(1.0f, 2.0f, 1.0f), 45.0f);
		AddGameObject<Box>(Vec3(2.0f, 0.25f, 0.0f), Vec3(0.5f, 0.5f, 0.5f), 20.0f);

		// STEP5: 同じ Box クラスで、床も置く(平たく大きな箱)
		AddGameObject<Box>(Vec3(0.0f, -0.1f, 0.0f), Vec3(10.0f, 0.2f, 10.0f), 0.0f);
	}


}
// end namespace basecross
