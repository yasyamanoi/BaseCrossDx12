/*!
@file GameStage.cpp
@brief ゲームステージクラス　実体
*/

#include "stdafx.h"
#include "GameStage.h"
// STEP2: 使うクラスのヘッダを読み込む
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

		// STEP2: 箱を1つ、ステージに追加する
		AddGameObject<Box>();
	}


}
// end namespace basecross
