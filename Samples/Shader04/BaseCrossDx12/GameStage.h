/*!
@file GameStage.h
@brief ゲームステージクラス
*/


#pragma once
#include "stdafx.h"
// uint32_t を使う
#include <cstdint>


namespace basecross {

	// 火花と爆発の粒の集まり。ヘッダでは名前の宣言だけにする
	class ParticleSystem;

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

		// STEP3: 位置(m)に、ボタンで出す火花と爆発を出す
		void EmitButtonEffect(const Vec3& position);
		// STEP7: 剣が当たった位置(m)に、火花を出す。withExplosion が true なら、爆発も出す
		void EmitHitEffect(const Vec3& position, bool withExplosion);

		// 生きている粒の数(個)と、直前のフレームの粒の更新の時間(ミリ秒)。画面に出すのに使う
		uint32_t CountAliveParticles() const;
		double GetParticleUpdateMilliseconds() const;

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
		// 迷路(地面・壁)を作る。今までの床(CreateFloor)の代わり
		void CreateMaze();
		// 箱の壁を作る
		void CreateWall();
		// 階段を作る
		void CreateStairs();
		// 円周上に並ぶ箱の輪を作る
		void CreateRing();
		// 2本の柱と横木でできた門を作る
		void CreateGate();
		// 球を置く
		void CreateBalls();
		// 床の下に、落ちた物を片付ける領域を置く
		void CreateFallZone();

		// 剣を置く。置いた剣は、自分で武器のグループに入るので、ステージは覚えない
		void CreateSword();
		// 樽を置く
		void CreateBarrels();
		// プレイヤーを置く。カメラに追いかけさせるため、作ったプレイヤーを返す
		std::shared_ptr<GameObject> CreatePlayer();
		// 自作のシェーダーで描く板を置く
		void CreateBoard();
		// 溶けて消える箱を並べる
		void CreateDissolveBoxes();
		// STEP1: 粒の集まりを作る
		void CreateParticleSystems();

		std::shared_ptr<Camera> m_camera;
		std::shared_ptr<LightSet> m_lightSet;
		// STEP3: 火花と爆発の粒の集まり
		std::shared_ptr<ParticleSystem> m_sparks;
		std::shared_ptr<ParticleSystem> m_explosions;
	};

}
//end namespace basecross
