/*!
@file ThrowArc.h
@brief 投げる物の軌道を表すアーチ
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// std::vector を使う
#include <vector>

namespace basecross
{
	// STEP3: 軌道のアーチ。矢印の模様を貼った帯を、放物線(投げた物がたどる、山なりの線)に沿って曲げる。
	// STEP4: 狙っている間、毎フレーム形を作り直す。狙う側(Player)が Show と Hide を呼ぶ
	class ThrowArc : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		ThrowArc(const std::shared_ptr<Stage>& stage);
		~ThrowArc() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP4: 投げ始めの位置 startPosition(m)から、速度 velocity(m/秒)で投げたときのアーチを描く。
		// STEP6: アーチは、球が最初に何かに当たる所で終わる。thrower(投げる人)には当たらないことにする
		void Show(const Vec3& startPosition, const Vec3& velocity, const std::shared_ptr<GameObject>& thrower);

		// STEP4: アーチを描かない
		void Hide();

		// STEP6: 投げる球を from から to(m)まで動かして、何かに当たれば true を返し、hit に結果を入れる。
		// ignore には当たらない。投げた球(ThrownBall)は、当たった物に数えない
		static bool CastBall(const Vec3& from, const Vec3& to, const std::shared_ptr<GameObject>& ignore, PhysicsHit& hit);

	private:
		// startPosition から速度 velocity(m/秒)で投げた物が通る点を、時間の順に並べて返す。点は、投げ始めの位置からの差(m)。
		// STEP6: 何かに当たる所で終わる。何にも当たらなければ、床より下の点が1つ出たら終わる(床の外へ飛ぶ場合)
		static std::vector<Vec3> CalculatePoints(const Vec3& startPosition, const Vec3& velocity, const std::shared_ptr<GameObject>& thrower);

		// STEP4: 毎フレーム書き換えられるメッシュを用意する
		void SetupMesh();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// STEP5: 矢印の模様を流した量(画像の縦の長さを 1 とする。0 以上 1 未満)
		float m_scrollV = 0.0f;

		// STEP4: アーチのメッシュ。描画コンポーネントはメッシュを weak_ptr で借りるだけなので、持ち主のこのクラスが shared_ptr で持ち続ける
		std::shared_ptr<BaseMesh> m_arcMesh;
	};
}
// end namespace basecross
