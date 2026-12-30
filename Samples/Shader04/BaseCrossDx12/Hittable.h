/*!
@file Hittable.h
@brief 剣で叩かれる物の共通の窓口
*/


#pragma once
#include "stdafx.h"
// std::fabs を使う
#include <cmath>

namespace basecross
{
	// 剣で叩かれる物(樽・壁の箱)が持つ、共通の窓口。
	// Player は、叩く相手が樽か箱かを知らなくてよい。ステージの一覧から、この窓口を持つ物だけを取り出して、同じ手順で調べる。
	// 「今の振りで叩いた物」の覚え方も、これで1つにまとまる。
	// 値を返す関数だけを持つ窓口(インターフェース)なので、GameObjectEx とは別に、もう1つの親として継承する
	class Hittable
	{
	public :
		virtual ~Hittable() = default;

		// 今、叩かれる物かどうかを返す。動かない箱(床・階段など)は false を返し、調べる対象から外れる
		virtual bool CanBeHit() const = 0;

		// 当たりを調べるときの、物の真ん中の位置(単位はm)を返す
		virtual Vec3 GetHitCenter() const = 0;

		// 当たりを調べるときの、物の大きさを表す半径(単位はm)を返す。真ん中からこの距離以内なら、物に届いたことにする
		virtual float GetHitRadius() const = 0;

		// STEP7: 真ん中から、direction(長さ1)の向きに何 m 進めば、物の外に出るかを返す。火花を、物の中に埋まらない所に出すのに使う
		virtual float GetSurfaceDistance(const Vec3& direction) const = 0;

		// 剣で叩かれたときに呼ばれる。direction は、叩いた側から物へ向かう水平の向き(長さ1。0でもよい)
		virtual void TakeHit(const Vec3& direction) = 0;
	};

	// STEP7: 大きさ size(m)で rotation だけ回った箱の、真ん中から direction(長さ1)の向きに測った、箱の端までの距離(m)を返す。
	// 箱の3つの軸(長さは一辺の半分)を、それぞれ direction の向きに写した長さを足す。この距離まで進めば、箱の向きがどうでも、箱の外になる
	inline float CalculateBoxSurfaceDistance(const Vec3& size, const Quat& rotation, const Vec3& direction)
	{
		const Vec3 axisX(XMVector3Rotate(Vec3(1.0f, 0.0f, 0.0f), rotation));
		const Vec3 axisY(XMVector3Rotate(Vec3(0.0f, 1.0f, 0.0f), rotation));
		const Vec3 axisZ(XMVector3Rotate(Vec3(0.0f, 0.0f, 1.0f), rotation));
		return (std::fabs(direction.dot(axisX)) * size.x
			+ std::fabs(direction.dot(axisY)) * size.y
			+ std::fabs(direction.dot(axisZ)) * size.z) / 2.0f;
	}
}
// end namespace basecross
