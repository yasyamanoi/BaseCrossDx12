/*!
@file MazeCollision.cpp
@brief 迷路の当たり(地面と壁)を、1つの動かない物理のボディにまとめたオブジェクト 実体
*/

#include "stdafx.h"
#include "MazeCollision.h"
// 地図と、迷路の大きさの設定
#include "MazeMap.h"
#include "MazeSettings.h"

namespace basecross
{
	// コンストラクタ
	MazeCollision::MazeCollision(const std::shared_ptr<Stage>& stage) :
		GameObjectEx(stage)
	{
	}

	// 初期化処理
	void MazeCollision::OnCreate()
	{
		// ボディの位置は、地図の真ん中にする。最初のシェイプ(地面)は、ここを基準に置く
		SetPosition(MazeMap::MapCenter());
		SetupCollision();
	}

	// 更新処理
	void MazeCollision::OnUpdate(double delta)
	{
		// 当たりは動かず、毎フレームすることは無い
	}

	// 物理のボディを用意する
	void MazeCollision::SetupCollision()
	{
		// 動かない(Static)ボディにする
		auto body = AddComponent<PhysicsBody>(PhysicsBodyType::Static);

		// STEP1: 最初のシェイプは、地面の箱1枚。地図の全体の広さの、薄い箱にする。
		// 上面が床の高さ(FloorSetting::TopY)になるよう、箱の中心を、ボディの位置から厚さの半分だけ下げる(SetCenterOffset)。
		// 今までの床(Box)は、Transform の大きさがそのままシェイプの大きさだったが、ここは、シェイプの大きさを自分で決める(SetShapeBox)
		const Vec3 groundSize(
			static_cast<float>(MazeMap::Columns) * MazeSetting::CellSize,
			MazeSetting::TileThickness,
			static_cast<float>(MazeMap::Rows) * MazeSetting::CellSize);
		body->SetShapeBox(groundSize);
		body->SetCenterOffset(Vec3(0.0f, FloorSetting::TopY - MazeSetting::TileThickness / 2.0f, 0.0f));

		// STEP2: ここで、PhysX のアクター(物理の世界に置く物の本体)を作る。GetActor は、まだ作っていなければ、ここで作って返す。
		// 地面のシェイプの大きさ・中心(SetShapeBox・SetCenterOffset)は、アクターを作る前に決めておく。
		// 作ったあとに SetShapeBox・SetTrigger・SetMass などを呼ぶと、PhysicsBody がアクターを作り直す(Invalidate)。
		// 作り直されたアクターは、地面のシェイプしか持たないので、このあと足す壁のシェイプが、全部消えてしまう。
		// そのため、壁のシェイプを足したあとは、この種類の関数を呼ばない
		physx::PxRigidActor* const actor = body->GetActor();
		if (!actor)
		{
			throw BaseException(
				L"物理のアクターを作れませんでした。",
				L"if (!actor)",
				L"MazeCollision::SetupCollision()"
			);
		}
		AttachWallShapes(actor);
	}

	// STEP2: 地図の壁のマスごとに、箱のシェイプを足す
	void MazeCollision::AttachWallShapes(physx::PxRigidActor* actor)
	{
		physx::PxPhysics* const physics = BaseScene::Get()->GetPxPhysics();

		// 最初のシェイプ(地面)から、材質(摩擦・跳ね返り)とフィルター(どの物と当たるかの印)を写す。
		// ライブラリの PhysicsBody は、自分で作ったシェイプに、フィルターの印(Physics::FilterMark)を付けていて、
		// ライブラリは、印を付けた形だけ、接触とトリガーの通知を出す。足すシェイプにも、同じ印を付ける
		physx::PxShape* groundShape = nullptr;
		actor->getShapes(&groundShape, 1);
		physx::PxMaterial* material = nullptr;
		groundShape->getMaterials(&material, 1);
		const physx::PxFilterData filterData = groundShape->getSimulationFilterData();

		// 壁の箱の半分の大きさ(PhysX の箱は、中心から面までの距離で大きさを決める)
		const physx::PxBoxGeometry geometry(
			MazeSetting::CellSize / 2.0f,
			MazeSetting::WallHeight / 2.0f,
			MazeSetting::CellSize / 2.0f);
		const Vec3 bodyPosition = GetPosition();

		for (int row = 0; row < MazeMap::Rows; ++row)
		{
			for (int column = 0; column < MazeMap::Columns; ++column)
			{
				const char cell = MazeMap::At(column, row);
				// STEP7: 壊れる壁(B)は、MazeBreakWall が自分のボディを持つので、ここには足さない
				if (cell != '#')
				{
					continue;
				}
				// シェイプの位置は、ボディの位置からの差(ローカルの位置)で決める。壁の下の面が、地面の上面(y = 0)に着くよう、高さの半分だけ上げる
				const Vec3 center = MazeMap::CellCenter(column, row);
				const physx::PxTransform localPose(physx::PxVec3(
					center.x - bodyPosition.x,
					MazeSetting::WallHeight / 2.0f,
					center.z - bodyPosition.z));

				physx::PxShape* const shape = physics->createShape(geometry, *material, true);
				shape->setLocalPose(localPose);
				shape->setSimulationFilterData(filterData);
				actor->attachShape(*shape);
				// アクターがシェイプを持つので、こちらの参照は手放す
				shape->release();
			}
		}
	}

}
// end namespace basecross
