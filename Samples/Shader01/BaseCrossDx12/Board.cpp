/*!
@file Board.cpp
@brief 板のオブジェクト 実体
*/

#include "stdafx.h"
#include "Board.h"
// 板を自作のシェーダーで描く描画コンポーネント
#include "BoardDraw.h"
// メッシュのキー
#include "ResourceKeys.h"
// STEP4: 角度の折り返しに std::fmod を使う
#include <cmath>

namespace basecross
{
	// STEP1: 板の当たりの厚み(m)。見た目の板は厚みの無い1枚の面だが、物理のシェイプは厚みの無い形にできないので、薄い箱にする。
	// 厚みは見た目に出ないので、見た目の板に近い薄さの 0.2m にした
	constexpr float CollisionThickness = 0.2f;

	// STEP4: ボタンを押している間に板が回る速さ(度/秒)。1秒押し続けると、この角度だけ回る
	constexpr float TurnSpeedDegrees = 90.0f;
	// STEP4: 角度を折り返す1周の大きさ(度)
	constexpr float FullTurnDegrees = 360.0f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	Board::Board(const std::shared_ptr<Stage>& stage, const Vec3& position, float size) :
		GameObjectEx(stage),
		m_startPosition(position),
		m_size(size)
	{
	}

	// 初期化処理
	void Board::OnCreate()
	{
		SetupDraw();
		SetupTransform();
		SetupCollision();
	}

	// 更新処理
	void Board::OnUpdate(double delta)
	{
		// STEP4: 回したい向き(-1、0、1) × 回る速さ(度/秒) × 経過時間(秒) = このフレームで回る角度(度)。
		// 回して光の当たり方を変えると、板の明るさが変わる様子を見られる
		const float turn = m_input.GetBoardTurn();
		if (turn == 0.0f)
		{
			return;
		}
		m_rotationYDegrees += turn * TurnSpeedDegrees * ToSeconds(delta);
		// 角度が大きくなりすぎないよう、1周ごとに折り返す。fmod は負の値(逆回転)でも使える
		m_rotationYDegrees = std::fmod(m_rotationYDegrees, FullTurnDegrees);

		// 度のまま渡せる(ラジアンへの変換は、土台の SetYawDegrees がする)
		SetYawDegrees(m_rotationYDegrees);
	}

	// 見た目(自作の描画コンポーネント)を用意する
	void Board::SetupDraw()
	{
		// STEP1: 自作の描画コンポーネントを付けて、描くメッシュを指定する。
		// メッシュは Scene が登録したもの(キーは ResourceKeys.h)
		auto draw = AddComponent<BoardDraw>();
		draw->SetBaseMesh(MeshKey::Board);
	}

	// 位置と大きさを設定する
	void Board::SetupTransform()
	{
		// STEP1: 位置と大きさを設定する。板のメッシュは一辺 1m なので、倍率がそのまま板の一辺(m)になる。
		// 倍率は縦・横・奥行きとも同じにする。奥行きだけ違う倍率にすると、あとで法線(面の向き)を
		// 世界の向きに直すときに、傾きが狂うため
		SetPosition(m_startPosition);
		SetScale(Vec3(m_size, m_size, m_size));
	}

	// 物理のボディを用意する
	void Board::SetupCollision()
	{
		// STEP1: 板は、騎士や樽が通り抜けられない壁にする。土台の A3 が物理で動いているので、A3 の Box と同じ PhysicsBody を付けて、ほかの物と同じ扱いにした。
		// 種類は、STEP1 では動かない Static だった。
		// STEP4: ボタンで板を回すようになったので、Kinematic に変えた。
		// Static のボディは、置いたあとに Transform を動かしても物理の側が追いかけないので、見た目だけ回って、当たりは最初の向きのまま残ってしまう。
		// A3 の Box が回る箱をやめたのも、この理由。Kinematic は、Transform に書いた向きへ物理が動かしてくれる。
		// Dynamic にすると物理が向きを決めるので、コードで回すと喧嘩する。
		// 回るのはボタンを押している間だけなので、回らない間は、Static と同じ動かない壁になる。
		// 実測(板のすぐ前に騎士を立たせて、十字キーの右を 1.5 秒押し続けた): 回る板が騎士を押して、騎士の位置が (4.50, 0.97) から (3.27, 1.02) まで動いた(騎士は板にめり込まず、押しのけられる)。
		// STEP5: 波で見た目の板は前後に揺れるが、当たりの形は平らな薄い箱のまま変えない。
		// シェイプは、Transform の大きさ(倍率 m_size を縦・横・奥行きに掛けた立方体)にすると、奥行きまで m_size の厚い箱になってしまう。
		// 見た目は薄い面なので、SetShapeBox で、縦と横は板の大きさ、奥行きは薄い箱の大きさをメートルで指定する(Transform の倍率の影響は受けない)
		auto body = AddComponent<PhysicsBody>(PhysicsBodyType::Kinematic);
		body->SetShapeBox(Vec3(m_size, m_size, CollisionThickness));
	}

}
// end namespace basecross
