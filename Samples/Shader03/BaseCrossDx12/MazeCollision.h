/*!
@file MazeCollision.h
@brief 迷路の当たり(地面と壁)を、1つの動かない物理のボディにまとめたオブジェクト
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"

namespace basecross
{
	// STEP1: 迷路の当たりを受け持つ、見た目の無いオブジェクト。
	// 壁の1つ1つに GameObject と PhysicsBody を付けると、物の数が壁の数(約 1000)だけ増えて、更新も重くなる。
	// そこで、動かない(Static)ボディを1つだけ作り、その1つのボディに、地面の形(シェイプ)と、マスごとの壁のシェイプを付ける。
	// 見た目は MazeDraw が描く。当たりと見た目は、同じ地図(MazeMap)から作るので、位置がずれない
	class MazeCollision : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		MazeCollision(const std::shared_ptr<Stage>& stage);
		~MazeCollision() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

	private:
		// 物理のボディを用意する。最初のシェイプ(地面)を決めて、アクターを作る
		void SetupCollision();

		// STEP2: 地図の壁(#)のマスごとに、箱のシェイプを足す。
		// アクターを作ったあとで呼ぶ。最初のシェイプ(地面)の材質とフィルターを写して使う
		void AttachWallShapes(physx::PxRigidActor* actor);
	};
}
// end namespace basecross
