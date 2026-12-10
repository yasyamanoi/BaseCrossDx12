/*!
@file GameStage.h
@brief ゲームステージクラス
*/


#pragma once
#include "stdafx.h"
// NumberDisplay をメンバ変数の型に使うので、ヘッダで読み込む
#include "NumberDisplay.h"


namespace basecross {

	// 集めたコインの数を聞くために持つ。詳しい中身は GameStage.cpp で読み込む
	class Player;
	// 扉を作る関数の戻り値に使う。詳しい中身は GameStage.cpp で読み込む
	class Door;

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

		// STEP4: 毎フレーム、集めたコインの数を、画面の数字に渡す
		virtual void OnUpdate2(double elapsedTime)override;

		// 集めたコインの数を、画面に出す文字列にして返す(例: "Coins: 3 / 10")。Scene が呼ぶ
		std::wstring GetCoinText() const;

		// 使用中の弾の数を、画面に出す文字列にして返す(例: "Bullets: 3 / 16")。Scene が呼ぶ
		std::wstring GetBulletText() const;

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
		// 門の柱のあいだに、近づくと開く扉を置く。近づいたかを調べる相手(プレイヤー)を後から教えるため、作った扉を返す
		std::shared_ptr<Door> CreateDoor();
		// 球を置く
		void CreateBalls();
		// コインを置く
		void CreateCoins();
		// 階段の stepNumber 段目(1 から数える)の上に置くコインの位置(m)を返す
		Vec3 CalculateStairsCoinPosition(int stepNumber) const;
		// 樽を置く
		void CreateBarrels();
		// 左右に往復する動く床を作る。プレイヤーより前に作る必要がある
		void CreateMovingFloor();
		// プレイヤーを置く。カメラに追いかけさせるため、作ったプレイヤーを返す
		std::shared_ptr<GameObject> CreatePlayer();
		// STEP3: 画面の左上に、コインの数を画像の数字で出す
		void CreateCoinDisplay();

		std::shared_ptr<Camera> m_camera;
		std::shared_ptr<LightSet> m_lightSet;

		// 集めた数を聞くために覚えておく。プレイヤーの持ち主はステージの一覧で、GameStage は見ているだけなので weak_ptr にする
		// (以前は shared_ptr で、一覧と同じものを指して持っていた)
		std::weak_ptr<Player> m_player;

		// 置いたコインの枚数(枚)
		int m_coinTotal = 0;

		// STEP3: 集めた数を出す、画像の数字。NumberDisplay は作るときにステージが要るが、GameStage のコンストラクタの時点では、
		// ステージはまだ使える状態でない。そのため、BulletPool のように値で持たず、OnCreate で作る unique_ptr で持つ。
		// 持ち主は GameStage だけなので、shared_ptr ではなく unique_ptr にする
		std::unique_ptr<NumberDisplay> m_coinCountDisplay;
		// STEP4: 全部の数を出す、画像の数字
		std::unique_ptr<NumberDisplay> m_coinTotalDisplay;
	};

}
//end namespace basecross
