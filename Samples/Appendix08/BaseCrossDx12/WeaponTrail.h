/*!
@file WeaponTrail.h
@brief 剣閃(刃が通った跡の帯)1本ぶんのデータ
*/


#pragma once
#include "stdafx.h"
// 帯の形(ColorMeshData・BladeSample)を使う
#include "MeshShapes.h"
// 刃の記録を入れる(std::deque)
#include <deque>
// STEP5: 間を補った刃の並びを返す(std::vector)
#include <vector>

namespace basecross
{
	// 刃の位置を読む相手。weak_ptr で借りるだけなので、ヘッダでは名前の宣言だけにする
	class Weapon;

	// STEP1: 剣閃1本。毎フレームの刃の位置を覚えておき、帯の形にする。
	// 画面に置く物ではないので、GameObject にはしない。描くのは WeaponTrailRenderer
	class WeaponTrail
	{
	public :
		// STEP1: 覚えておく刃の数の上限。超えたら古い物から外す。
		// フレームの間隔が短いほど、同じ時間に覚える数が増えるので、上限が無いと、メッシュに入りきらなくなる
		static constexpr size_t MaxRecordCount = 256;
		// STEP5: 記録と記録の間を、この数に分けて刃を足す。大きいほどなめらかになり、頂点が増える。
		// 当たりを調べる側の分ける数(Player の BladeSweepDivisions)とは別の、見た目だけの値
		static constexpr size_t SubdivisionCount = 4;
		// STEP5: 帯にする刃の最大数。記録の間(記録の数 - 1)を分けた数に、最初の1つを足す
		static constexpr size_t MaxBladeCount = (MaxRecordCount - 1) * SubdivisionCount + 1;
		// STEP1: 1本の帯が使う、頂点とインデックスの最大数。刃1つに頂点が2つ、隣の刃との間に三角形2枚(インデックス6つ)
		static constexpr size_t MaxVertexCount = MaxBladeCount * 2;
		static constexpr size_t MaxIndexCount = (MaxBladeCount - 1) * 6;

		explicit WeaponTrail(const std::shared_ptr<Weapon>& weapon);

		// STEP2: 記録の時間を deltaSeconds(秒)進め、古い物を外してから、今の刃の位置を記録する。End のあとは、記録を足さない
		void Update(float deltaSeconds);

		// STEP1: 記録を終える(振り終わったときに呼ぶ)
		void End();

		// STEP1: もう描く物が無く、片付けてよいときに true。STEP2: End のあと、残った記録が全部古くなったとき
		bool IsFinished() const;

		// STEP1: 記録した刃を結んだ帯を作る。記録が2つ未満なら、空の形。STEP5: 記録の間は、曲線で補う
		ColorMeshData CreateMesh() const;

	private:
		// STEP2: 1回の記録。刃の位置と、記録してからたった時間(秒)
		struct Record
		{
			BladeSample blade;
			float ageSeconds = 0.0f;
		};

		// STEP5: 記録した刃の間を曲線で補って、帯にする刃の並びを作る
		std::vector<BladeSample> CreateBlades() const;

		// 武器の持ち主はステージなので、weak_ptr で借りるだけにする
		std::weak_ptr<Weapon> m_weapon;

		// STEP7: この剣閃の色と、記録が残る秒数。始めるときに武器から聞いて覚えるので、後で持ち替えても、残っている帯は変わらない
		const Vec3 m_color;
		const float m_seconds;

		// STEP1: 刃の記録。新しい物を後ろへ足し、古い物を前から外す。
		// std::deque は、std::vector と違い、前から外すのも速い入れ物
		std::deque<Record> m_records;

		bool m_isEnded = false;
	};
}
// end namespace basecross
