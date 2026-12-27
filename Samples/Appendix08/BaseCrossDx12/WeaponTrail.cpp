/*!
@file WeaponTrail.cpp
@brief 剣閃(刃が通った跡の帯)1本ぶんのデータ 実体
*/

#include "stdafx.h"
#include "WeaponTrail.h"
// 刃の付け根と剣先の位置を聞く
#include "Weapon.h"
// STEP5: 記録の間を補う関数
#include "Interpolation.h"

namespace basecross
{
	// STEP4: 帯の透明度。透明度は、加算で後ろの色に足す割合になる。
	// 剣の通った跡は剣先が目立つように、付け根は薄く、剣先は濃くする。STEP7: 色は武器ごとに違う
	constexpr float TrailBaseAlpha = 0.15f;
	constexpr float TrailTipAlpha = 0.9f;

	// コンストラクタ
	WeaponTrail::WeaponTrail(const std::shared_ptr<Weapon>& weapon) :
		m_weapon(weapon),
		m_color(weapon->GetTrailColor()),
		m_seconds(weapon->GetTrailSeconds())
	{
	}

	// STEP1: 今の刃の位置を記録する
	void WeaponTrail::Update(float deltaSeconds)
	{
		// STEP2: 全部の記録の時間を進める。時間はフレームの経過時間を足して数えるので、フレームの間隔が違っても、残る秒数は同じになる。
		// End のあとも進めるので、残った帯は、古い側から消えていく
		for (Record& record : m_records)
		{
			record.ageSeconds += deltaSeconds;
		}
		// STEP2: 前にある物ほど古い。古くなった物を、前から外す
		while (!m_records.empty() && m_records.front().ageSeconds >= m_seconds)
		{
			m_records.pop_front();
		}

		const std::shared_ptr<Weapon> weapon = m_weapon.lock();
		if (m_isEnded || !weapon)
		{
			return;
		}

		Record record;
		record.blade.basePosition = weapon->GetBladeBasePosition();
		record.blade.tipPosition = weapon->GetTipPosition();
		m_records.push_back(record);
		if (m_records.size() > MaxRecordCount)
		{
			m_records.pop_front();
		}
	}

	// STEP1: 記録を終える
	void WeaponTrail::End()
	{
		m_isEnded = true;
	}

	// STEP2: 記録を終えていて、残りも消えたら、片付けてよい
	bool WeaponTrail::IsFinished() const
	{
		return m_isEnded && m_records.empty();
	}

	// STEP1: 帯の形を作る
	ColorMeshData WeaponTrail::CreateMesh() const
	{
		// STEP7: 覚えておいた色に、付け根と剣先の透明度を付ける
		const Col4 baseColor(m_color.x, m_color.y, m_color.z, TrailBaseAlpha);
		const Col4 tipColor(m_color.x, m_color.y, m_color.z, TrailTipAlpha);
		return MeshShapes::CreateBladeTrail(CreateBlades(), baseColor, tipColor);
	}

	// STEP5: 記録の間を補った刃の並びを作る。
	// 速く振ると、刃は1フレームで大きく動くので、記録をまっすぐ結ぶと、帯が角ばる
	std::vector<BladeSample> WeaponTrail::CreateBlades() const
	{
		std::vector<BladeSample> blades;
		for (size_t index = 0; index < m_records.size(); ++index)
		{
			const Record& current = m_records[index];
			BladeSample blade = current.blade;
			// STEP2: 記録したばかりは 1、残る秒数に近いほど 0 に近づく
			blade.strength = 1.0f - current.ageSeconds / m_seconds;

			// STEP5: 1つ前の記録から今の記録までの間を、先に足す。
			// 曲線には、間の両端(p1・p2)と、その外側の点(p0・p3)が要る。端の区間には外側の点が無いので、端の点で代わりにする
			if (index > 0)
			{
				const BladeSample& p0 = m_records[index >= 2 ? index - 2 : 0].blade;
				const BladeSample& p1 = m_records[index - 1].blade;
				const BladeSample& p2 = current.blade;
				const BladeSample& p3 = m_records[index + 1 < m_records.size() ? index + 1 : index].blade;
				const float previousStrength = blades.back().strength;
				// ratio が 1 の点は記録そのものなので、ここでは足さず、下の push_back で足す
				for (size_t step = 1; step < SubdivisionCount; ++step)
				{
					const float ratio = static_cast<float>(step) / static_cast<float>(SubdivisionCount);
					// 付け根と剣先は、別々に曲線で補う。濃さは、まっすぐ補う
					BladeSample middle;
					middle.basePosition = Interpolation::CatmullRom(p0.basePosition, p1.basePosition, p2.basePosition, p3.basePosition, ratio);
					middle.tipPosition = Interpolation::CatmullRom(p0.tipPosition, p1.tipPosition, p2.tipPosition, p3.tipPosition, ratio);
					middle.strength = Interpolation::Lerp(previousStrength, blade.strength, ratio);
					blades.push_back(middle);
				}
			}
			blades.push_back(blade);
		}
		return blades;
	}
}
// end namespace basecross
