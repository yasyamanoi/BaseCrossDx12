/*!
@file GameStage.cpp
@brief ゲームステージクラス　実体
*/

#include "stdafx.h"
#include "GameStage.h"
// 使うクラスのヘッダを読み込む
#include "Box.h"
// STEP5: 球のクラスを使う
#include "Ball.h"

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

		// STEP4: 箱を3つ置く(位置、大きさ、Y軸まわりの角度、回る速さ[度/秒])。右の箱は負の値で逆回転
		AddGameObject<Box>(Vec3(-2.0f, 0.5f, 0.0f), Vec3(1.0f, 1.0f, 1.0f), 0.0f, 0.0f);
		AddGameObject<Box>(Vec3(0.0f, 1.0f, 0.0f), Vec3(1.0f, 2.0f, 1.0f), 45.0f, 90.0f);
		AddGameObject<Box>(Vec3(2.0f, 0.25f, 0.0f), Vec3(0.5f, 0.5f, 0.5f), 20.0f, -180.0f);

		// 同じ Box クラスで、床も置く(平たく大きな箱。回らないので速さは0)
		AddGameObject<Box>(Vec3(0.0f, -0.1f, 0.0f), Vec3(10.0f, 0.2f, 10.0f), 0.0f, 0.0f);

		// STEP5: 床の上、箱の手前に球を置く(位置、速度[m/秒])。球の直径は1なので、中心の Y は0.5
		AddGameObject<Ball>(Vec3(0.0f, 0.5f, -2.0f), Vec3(2.0f, 0.0f, 0.0f));
	}


}
// end namespace basecross
