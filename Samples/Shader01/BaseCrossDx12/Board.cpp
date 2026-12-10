/*!
@file Board.cpp
@brief 板のオブジェクト 実体
*/

#include "stdafx.h"
#include "Board.h"
// 板を自作のシェーダーで描く描画部品
#include "BoardDraw.h"
// メッシュのキー
#include "ResourceKeys.h"
// STEP4: 角度の折り返しに std::fmod を使う
#include <cmath>

namespace basecross
{
	// STEP4: ボタンを押している間に板が回る速さ(度/秒)。1秒押し続けると、この角度だけ回る
	constexpr float TurnSpeedDegrees = 90.0f;
	// STEP4: 角度を折り返す1周の大きさ(度)
	constexpr float FullTurnDegrees = 360.0f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	Board::Board(const std::shared_ptr<Stage>& stage, const Vec3& position, float size) :
		GameObject(stage),
		m_startPosition(position),
		m_size(size)
	{
	}

	// 初期化処理
	void Board::OnCreate()
	{
		// STEP1: 位置と大きさを設定する。板のメッシュは一辺 1m なので、倍率がそのまま板の一辺(m)になる。
		// 倍率は縦・横・奥行きとも同じにする。奥行きだけ違う倍率にすると、あとで法線(面の向き)を
		// 世界の向きに直すときに、傾きが狂うため
		auto transform = GetComponent<Transform>();
		transform->SetPosition(m_startPosition);
		transform->SetScale(Vec3(m_size, m_size, m_size));

		// STEP1: 自作の描画部品を付けて、描くメッシュを指定する。
		// メッシュは Scene が登録したもの(キーは ResourceKeys.h)
		auto draw = AddComponent<BoardDraw>();
		draw->SetBaseMesh(MeshKey::Board);

		// 衝突判定(CollisionObb など)は付けない。この板はシェーダーの練習用で、
		// 騎士は板を通り抜ける。板に近づいて、色や模様を見やすくするため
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
		m_rotationYDegrees += turn * TurnSpeedDegrees * static_cast<float>(delta);
		// 角度が大きくなりすぎないよう、1周ごとに折り返す。fmod は負の値(逆回転)でも使える
		m_rotationYDegrees = std::fmod(m_rotationYDegrees, FullTurnDegrees);

		// SetRotation は角度をラジアンで受け取るので、度から変換する
		GetComponent<Transform>()->SetRotation(Vec3(0.0f, XMConvertToRadians(m_rotationYDegrees), 0.0f));
	}

}
// end namespace basecross
