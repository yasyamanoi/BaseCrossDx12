/*!
@file SpellCaster.h
@brief 魔法の詠唱(ためる・離す)の状態と、魔法の範囲
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// STEP8: 魔法の範囲の形
	enum class SpellShape
	{
		Circle,	// 前の地点の円
		Sector,	// 前に広がる扇
	};

	// STEP8: 魔法の範囲。床や箱に描く見た目と、叩く判定の両方が、この同じ値を使う
	struct SpellArea
	{
		Vec3 center = Vec3(0.0f, 0.0f, 0.0f);		// 中心(m)
		Vec3 direction = Vec3(0.0f, 0.0f, 1.0f);	// 扇の真ん中の向き(水平。長さ 1)
		float radius = 0.0f;						// 半径(m)
		float halfAngleCos = -1.0f;					// 扇の半分の角度の cos。円は -1

		// STEP9: position が範囲の中なら true。高さは見ない(水平の距離と、向きの内積で調べる。INCSurface.hlsli の CalculateAreaAmount と同じ条件)
		bool Contains(const Vec3& position) const;
	};

	// STEP7: 詠唱の状態を持つクラス。Player が、毎フレーム「ボタンを引いているか」を渡して、離したときに満ちていたかを受け取る
	class SpellCaster
	{
	public :
		// 詠唱を進める。isHeld は、詠唱のボタンを引いている間 true。STEP9: 満ちた状態で離したフレームだけ true を返す
		bool Update(bool isHeld, float deltaSeconds);

		// 詠唱をやめる。ボタンを引いたままでも、いったん離すまで、次の詠唱は始まらない
		void Cancel();

		// 詠唱している間 true
		bool IsCasting() const
		{
			return m_isCasting;
		}

		// 満ち具合(0 から 1)
		float GetProgress() const;

		// STEP8: 範囲の形を、円と扇で入れ替える
		void ToggleShape();

		// STEP8: 詠唱する人の位置(m)と向き(水平。長さ 1)から、今の形の範囲を作る。範囲の値を作るのは、ここだけ
		SpellArea CalculateArea(const Vec3& casterPosition, const Vec3& forward) const;

		// STEP9: 今の範囲の形
		SpellShape GetShape() const
		{
			return m_shape;
		}

	private:
		// 詠唱を始めてからの時間(秒)
		float m_chargeSeconds = 0.0f;
		bool m_isCasting = false;
		// Cancel のあと、ボタンを離すのを待っている間 true
		bool m_isWaitingForRelease = false;
		// STEP8: 今の範囲の形
		SpellShape m_shape = SpellShape::Circle;
	};
}
// end namespace basecross
