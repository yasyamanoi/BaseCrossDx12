/*!
@file SpellCaster.cpp
@brief 魔法の詠唱(ためる・離す)の状態と、魔法の範囲 実体
*/

#include "stdafx.h"
#include "SpellCaster.h"

namespace basecross
{
	// STEP7: 詠唱が満ちるまでの時間(秒)
	constexpr float CastSeconds = 1.0f;
	// STEP8: 円: 中心は詠唱する人の前の CircleDistance(m)。足元の魔法陣(一辺 3m)と重ならない距離にする
	constexpr float CircleDistance = 5.0f;
	constexpr float CircleRadius = 3.0f;
	// STEP8: 扇: 中心は詠唱する人の位置。半径(m)と、真ん中から左右への角度(度)
	constexpr float SectorRadius = 5.0f;
	constexpr float SectorHalfAngleDegrees = 35.0f;
	// STEP8: 円は「半分の角度が 180 度の扇」。cos 180 度 = -1
	constexpr float CircleHalfAngleCos = -1.0f;

	// STEP7: 詠唱を進める
	bool SpellCaster::Update(bool isHeld, float deltaSeconds)
	{
		if (!isHeld)
		{
			// STEP9: 離した。満ちていれば発動する。満ちる前なら、何も起きない
			const bool isReleasedFull = m_isCasting && GetProgress() >= 1.0f;
			m_isCasting = false;
			m_chargeSeconds = 0.0f;
			m_isWaitingForRelease = false;
			return isReleasedFull;
		}

		if (!m_isWaitingForRelease)
		{
			m_isCasting = true;
			m_chargeSeconds += deltaSeconds;
		}
		return false;
	}

	// STEP7: 詠唱をやめる
	void SpellCaster::Cancel()
	{
		m_isCasting = false;
		m_chargeSeconds = 0.0f;
		m_isWaitingForRelease = true;
	}

	// STEP7: 満ち具合
	float SpellCaster::GetProgress() const
	{
		return (std::min)(m_chargeSeconds / CastSeconds, 1.0f);
	}

	// STEP8: 形を入れ替える
	void SpellCaster::ToggleShape()
	{
		m_shape = (m_shape == SpellShape::Circle) ? SpellShape::Sector : SpellShape::Circle;
	}

	// STEP8: 今の形の範囲を作る
	SpellArea SpellCaster::CalculateArea(const Vec3& casterPosition, const Vec3& forward) const
	{
		SpellArea area;
		area.direction = forward;
		if (m_shape == SpellShape::Circle)
		{
			area.center = casterPosition + forward * CircleDistance;
			area.radius = CircleRadius;
			area.halfAngleCos = CircleHalfAngleCos;
		}
		else
		{
			area.center = casterPosition;
			area.radius = SectorRadius;
			// シェーダーにも C++ の判定にも、角度ではなく cos を渡す
			area.halfAngleCos = XMScalarCos(XMConvertToRadians(SectorHalfAngleDegrees));
		}
		return area;
	}

	// STEP9: 水平の距離と、向きの内積で調べる
	bool SpellArea::Contains(const Vec3& position) const
	{
		Vec3 offset = position - center;
		offset.y = 0.0f;
		const float distance = offset.length();
		if (distance > radius)
		{
			return false;
		}
		// 向きとの角度が半分の角度以内なら、内積(距離 x cos 角度)は、距離 x cos 半分の角度以上になる。
		// 角度のまま比べないので、角度を求める計算が要らない。円は、どの向きも中(誤差で外れないよう、比べない)
		return halfAngleCos <= -1.0f || offset.dot(direction) >= distance * halfAngleCos;
	}
}
// end namespace basecross
