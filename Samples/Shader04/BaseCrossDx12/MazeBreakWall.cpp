/*!
@file MazeBreakWall.cpp
@brief 迷路の、剣で叩くと溶ける壁(地図の B)のオブジェクト 実体
*/

#include "stdafx.h"
#include "MazeBreakWall.h"
// 見た目の層(バッファの要素を書き換える)
#include "MazeDraw.h"
// 地図と、迷路の大きさ・溶け方の設定
#include "MazeMap.h"
#include "MazeSettings.h"
// 壁の大きさのいちばん長い辺を、std::max で求める
#include <algorithm>

namespace basecross
{
	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	MazeBreakWall::MazeBreakWall(const std::shared_ptr<Stage>& stage, int column, int row, const std::shared_ptr<MazeDraw>& walls) :
		GameObjectEx(stage),
		m_column(column),
		m_row(row),
		m_walls(walls)
	{
	}

	// 初期化処理
	void MazeBreakWall::OnCreate()
	{
		SetupTransform();
		SetupCollision();
		// 見た目の層のバッファの中での、自分の番号を聞いておく
		m_wallIndex = m_walls->FindWallIndex(m_column, m_row);
		// 最初の状態を、見た目に反映しておく
		ApplyDissolve();
	}

	// 更新処理
	void MazeBreakWall::OnUpdate(double delta)
	{
		// ボタンが押されたら、戻す
		if (m_input.IsRestoreTriggered())
		{
			Restore();
		}

		// 進み具合を動かす。経過時間(秒) ÷ 溶けるのにかかる時間(秒) = このフレームで進む割合
		const float progressStep = ToSeconds(delta) / MazeSetting::BreakDissolveSeconds;
		if (m_state == DissolveState::Dissolving)
		{
			m_progress += progressStep;
			if (m_progress >= 1.0f)
			{
				// 溶け切った。全部消えている(しきい値が、ノイズの最大値より大きい)ので、見た目の側は何も描かない。
				// 更新は続けるので、戻すボタンは効く
				m_progress = 1.0f;
				m_state = DissolveState::Gone;
			}
		}
		else if (m_state == DissolveState::Restoring)
		{
			m_progress -= progressStep;
			if (m_progress <= 0.0f)
			{
				m_progress = 0.0f;
				m_state = DissolveState::Solid;
			}
		}
		ApplyDissolve();
	}

	// 叩かれる物かどうかを返す。ふつうの壁のときだけ
	bool MazeBreakWall::CanBeHit() const
	{
		return m_state == DissolveState::Solid;
	}

	// 壁の真ん中の位置を返す。壁の原点は真ん中にある
	Vec3 MazeBreakWall::GetHitCenter() const
	{
		return GetPosition();
	}

	// STEP7: 表面までの距離は、大きさ(Transform の大きさ)の箱として求める
	float MazeBreakWall::GetSurfaceDistance(const Vec3& direction) const
	{
		return CalculateBoxSurfaceDistance(GetScale(), m_transform->GetQuaternion(), direction);
	}

	// 壁の大きさを表す半径を返す。大きさ(Transform の大きさ)の、いちばん長い辺の半分
	float MazeBreakWall::GetHitRadius() const
	{
		const Vec3 scale = GetScale();
		// Windows.h の max マクロに邪魔されないよう、std::max を括弧で包む
		return (std::max)({ scale.x, scale.y, scale.z }) / 2.0f;
	}

	// 叩かれたときの処理。溶け始める
	void MazeBreakWall::TakeHit(const Vec3& direction)
	{
		// ふつうの壁のときだけ始める(CanBeHit が false の壁は、剣の側が叩かない)
		if (m_state == DissolveState::Solid)
		{
			m_state = DissolveState::Dissolving;
		}
	}

	// 元の壁に戻す
	void MazeBreakWall::Restore()
	{
		// ふつうの壁は、戻すものが無い
		if (m_state == DissolveState::Solid)
		{
			return;
		}
		m_state = DissolveState::Restoring;
	}

	// 位置・大きさを設定する
	void MazeBreakWall::SetupTransform()
	{
		// 位置は、地図のマスの真ん中。下の面が地面(y = 0)に着くよう、高さの半分だけ上げる。
		// 大きさは、見た目(MazeDraw の壁)と同じ。これが、そのまま当たりの箱の大きさにもなる
		const Vec3 center = MazeMap::CellCenter(m_column, m_row);
		SetPosition(Vec3(center.x, MazeSetting::WallHeight / 2.0f, center.z));
		SetScale(Vec3(MazeSetting::CellSize, MazeSetting::WallHeight, MazeSetting::CellSize));
	}

	// 物理のボディを用意する
	void MazeBreakWall::SetupCollision()
	{
		// 壁は動かない物なので、Static のボディにする。
		// シェイプは指定しない。指定しなければ、Transform の大きさがそのまま箱のシェイプになる(DissolveBox と同じ)。
		// この壁は、MazeCollision の1つのボディには入れず、自分のボディを持つ。
		// 壁1つだけ当たりを止める(SetTrigger)には、そのボディを作り直す必要があり、MazeCollision のボディを作り直すと、全部の壁のシェイプが消えるため
		AddComponent<PhysicsBody>(PhysicsBodyType::Static);
	}

	// 進み具合から、しきい値を求める。
	// 進み具合が 0 のとき、縁も含めて何も光らないよう、しきい値は 0 より縁の幅だけ低い所から始める。
	// 進み具合が 1 のとき、縁も含めて全部消えるよう、1 より縁の幅だけ高い所で終える
	float MazeBreakWall::CalculateThreshold() const
	{
		return -MazeSetting::BreakEdgeWidth + m_progress * (1.0f + 2.0f * MazeSetting::BreakEdgeWidth);
	}

	// しきい値を見た目へ渡し、当たりを止めるか戻すかも決める
	void MazeBreakWall::ApplyDissolve()
	{
		const float threshold = CalculateThreshold();

		// バッファの、この壁の要素のしきい値を書き換える。見た目(PSDissolve)と影(PSDissolveShadow)は、同じ値を読む
		m_walls->SetWallThreshold(m_wallIndex, threshold);

		// しきい値が境目を超えている間は、当たりを止めて通り抜けられる。
		// 溶ける向きでも戻る向きでも同じ境目なので、戻るときは、半分を過ぎてから元の固い壁に戻る。
		// 毎フレーム同じ設定をし直さないよう、当たりが変わるときだけ SetCollisionActive を呼ぶ
		const bool shouldBeActive = threshold < MazeSetting::BreakCollisionOffThreshold;
		if (shouldBeActive != m_isCollisionActive)
		{
			SetCollisionActive(shouldBeActive);
		}
	}

	// 当たりを止める(false)か、戻す(true)。
	// トリガーにすると、押し返さなくなり、騎士が通り抜けられる。戻すとき(SetTrigger(false))は、固い壁に戻る
	void MazeBreakWall::SetCollisionActive(bool isActive)
	{
		m_isCollisionActive = isActive;
		GetComponent<PhysicsBody>()->SetTrigger(!isActive);
	}

}
// end namespace basecross
