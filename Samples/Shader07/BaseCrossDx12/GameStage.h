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
	// 迷路の床と壁の見た目
	class MazeDraw;
	// 床などに重ねる物
	class SurfaceOverlay;
	// 描き終わった画面に重ねる霧
	class Fog;
	// STEP2: 空(スカイドーム)
	class Sky;
	// 魔法の範囲と形。中身は SpellCaster.h
	struct SpellArea;
	enum class SpellShape;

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

		// 位置(m)に、ボタンで出す火花と爆発を出す。
		// ignore は、跡を付ける面を調べる線が、当たらないことにする物(出した騎士)
		void EmitButtonEffect(const Vec3& position, const std::shared_ptr<GameObject>& ignore);
		// 剣が当たった位置(m)に、火花を出す。withExplosion が true なら、爆発も出す
		void EmitHitEffect(const Vec3& position, bool withExplosion, const std::shared_ptr<GameObject>& ignore);

		// 消えていない跡の数。画面に出すのに使う
		uint32_t CountAliveDecals() const;

		// 床や箱に重ねる物を返す
		std::shared_ptr<SurfaceOverlay> GetSurfaceOverlay() const
		{
			return m_surfaceOverlay;
		}

		// 魔法を発動する。範囲に真ん中が入っている物を叩き、火花・爆発と跡を出す
		void CastSpell(const SpellArea& area, SpellShape shape, const std::shared_ptr<GameObject>& caster);

		// 生きている粒の数(個)と、直前のフレームの粒の更新の時間(ミリ秒)。画面に出すのに使う
		uint32_t CountAliveParticles() const;
		double GetParticleUpdateMilliseconds() const;

		// 描き終わった画面に霧を重ねる
		void DrawFog(ID3D12GraphicsCommandList* pCommandList);

		// 霧の種類を切り替えたり、画面に出したりするために、霧を返す。足元や詠唱の範囲も、ここから渡す
		std::shared_ptr<Fog> GetFog() const
		{
			return m_fog;
		}

		// STEP8: 画面に時刻を出すために、空を返す
		std::shared_ptr<Sky> GetSky() const
		{
			return m_sky;
		}

		// 不透明な物だけを描く。半透明の物は、霧のあとに DrawTransparent で描く
		virtual void OnSceneDraw(ID3D12GraphicsCommandList* pCommandList) override;
		// 半透明の物を、カメラから遠い順に描く
		void DrawTransparent(ID3D12GraphicsCommandList* pCommandList);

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
		// 粒の集まりを作る
		void CreateParticleSystems();
		// 床などに重ねる物を作る。
		// 重ねる相手をステージの中から探すので、相手を全部作ったあとで呼ぶ
		void CreateSurfaceOverlay();
		// 霧を作る。半透明の物に霧の値を渡すので、相手を全部作ったあとで呼ぶ
		void CreateFog();
		// STEP2: 空を作る。空は霧の色を霧に渡すので、霧のあとで呼ぶ
		void CreateSky();
		// ライブラリの霧を、全部の物で切る。画面の霧と二重にならないようにする
		void DisableLibraryFog();
		// 火花と爆発と焦げ跡を出す(ボタンと、魔法の円が使う)
		void EmitBlast(const Vec3& position, const std::shared_ptr<GameObject>& ignore);

		std::shared_ptr<Camera> m_camera;
		std::shared_ptr<LightSet> m_lightSet;
		// 火花と爆発の粒の集まり
		std::shared_ptr<ParticleSystem> m_sparks;
		std::shared_ptr<ParticleSystem> m_explosions;
		// 床などに重ねる物
		std::shared_ptr<SurfaceOverlay> m_surfaceOverlay;
		// 画面に重ねる霧
		std::shared_ptr<Fog> m_fog;
		// STEP2: 空
		std::shared_ptr<Sky> m_sky;
		// 重ねる相手の床(地面のタイル)と、迷路の壁
		std::shared_ptr<MazeDraw> m_floorTiles;
		std::shared_ptr<MazeDraw> m_mazeWalls;
	};

}
//end namespace basecross
