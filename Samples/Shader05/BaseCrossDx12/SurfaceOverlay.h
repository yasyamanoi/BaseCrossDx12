/*!
@file SurfaceOverlay.h
@brief 床や動かない物に重ねる物(跡・詠唱の魔法陣・魔法の範囲)をまとめて持つオブジェクト
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// 跡のデータと重ねる値の構造体を、メンバ変数の型に使うので、ヘッダで読み込む
#include "ShaderUserData.h"
// STEP4: 跡のデータと重ねる値を入れるバッファ
#include "InstanceBuffer.h"
// STEP8: 魔法の範囲(SpellArea)
#include "SpellCaster.h"
// uint32_t、乱数、vector を使う
#include <cstdint>
#include <random>
#include <vector>

namespace basecross
{
	// STEP2: 跡の種類。番号は、跡の画像(decals.png)の 2 x 2 コマの番号
	enum class DecalKind : uint32_t
	{
		Scorch,		// 焦げ跡
		Crack,		// STEP3: ひび
		LeftFoot,	// STEP4: 左足の跡
		RightFoot,	// STEP4: 右足の跡
	};

	// STEP1: 自分では何も描かない。跡のデータと、魔法陣・範囲の値を2つのバッファに入れて持ち、重ねる相手のピクセルシェーダー
	// (PSSurface か PSDissolve)に、面の色と一緒に描いてもらう
	class SurfaceOverlay : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		// STEP5: 重ねる相手(床・動かない箱・迷路の壁・溶ける箱。PNTShaderDraw で描くオブジェクト)の一覧を受け取る
		SurfaceOverlay(const std::shared_ptr<Stage>& stage, const std::vector<std::shared_ptr<GameObject>>& surfaces);
		~SurfaceOverlay() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数。時計を進めて、バッファを書き換える
		void OnUpdate(double delta) override;

		// STEP2: position の下の面に、跡を1つ付ける。下が動く物などで付けられないときは、床に付ける。
		// ここから下の ignore は、面を調べる線が当たらないことにする物(跡を付けた騎士)
		void AddDecalBelow(DecalKind kind, const Vec3& position, float size, const std::shared_ptr<GameObject>& ignore);

		// STEP3: 消えていない跡の数。画面に出すためだけに使う
		uint32_t CountAliveDecals() const;

		// STEP4: 足跡を1つ付ける。footPosition は足を置く所、direction はつま先の向き(水平。長さ 1)。
		// STEP6: 足の下に、上を向いた動かない面が無ければ付けない
		void AddFootprint(DecalKind kind, const Vec3& footPosition, const Vec3& direction, float size, const std::shared_ptr<GameObject>& ignore);

		// STEP6: 爆発の跡。center から下と、下の面の少し上から水平の4方向を調べて、当たった面ごとに1つ付ける。
		// 跡の一辺(m)は、上を向いた面なら topSize、横を向いた面なら sideSize
		void AddBlastDecals(DecalKind kind, const Vec3& center, float topSize, float sideSize, const std::shared_ptr<GameObject>& ignore);

		// STEP7: 詠唱の魔法陣を、center(足元)を中心に出す。progress は満ち具合(0 から 1)
		void ShowCastCircle(const Vec3& center, float progress);

		// STEP7: 魔法陣と範囲を消す
		void HideCast();

		// STEP8: 魔法の範囲を出す
		void ShowArea(const SpellArea& area, float progress);

		// STEP9: position が動かない物(箱・迷路の壁・溶ける箱)の中なら、その上面から height(m)の高さに移した位置を返す。
		// それ以外は position のまま
		Vec3 CalculatePointOutsideStaticObject(const Vec3& position, float height, const std::shared_ptr<GameObject>& ignore) const;

	private:
		// STEP1: 重ねる相手の描画コンポーネントに、シェーダー・画像・バッファを設定する
		void SetupDraw();

		// STEP2: 跡を1つ足す。position は面の上の点、normal は面の向き、upDirection は絵の上が向く向き(面に沿う)、
		// size は一辺(m)。STEP3: 最大数を超えたら、一番古い跡を上書きする
		void AddDecal(DecalKind kind, const Vec3& position, const Vec3& normal, const Vec3& upDirection, float size);

		// STEP2: 面に沿った向きを、乱数で決める
		Vec3 CalculateRandomUpDirection(const Vec3& normal);

		// STEP5: 線を飛ばして、跡を付けてよい面に当たったら true。付けてよいのは、動かない物の面
		bool FindMarkableSurface(const Vec3& origin, const Vec3& direction, float maxDistance, const std::shared_ptr<GameObject>& ignore, PhysicsHit& hit) const;

		// STEP6: 爆発の跡を調べる、水平の線の始まり。爆発の下の面の少し上の高さにして、低い箱の側面にも届くようにする
		Vec3 CalculateSideRayOrigin(const Vec3& center, const std::shared_ptr<GameObject>& ignore) const;

		// STEP5: 重ねる相手。持ち主はステージなので、借りるだけにする
		std::vector<std::weak_ptr<GameObject>> m_surfaces;
		// STEP2: 跡の向きを決める乱数
		std::mt19937 m_random;
		// STEP3: 次に使う場所の番号
		uint32_t m_nextIndex = 0;

		// STEP4: 跡のデータ。最大数ぶんを先に用意して、使い回す
		std::vector<DecalData> m_decals;
		// STEP4: m_decals を GPU に送るバッファ
		std::shared_ptr<InstanceBuffer> m_buffer;
		// STEP4: 跡を足して、まだバッファに渡していないとき true
		bool m_isDirty = false;

		// STEP5: 重ねる値。時計(time)と、調べる跡の数も、この中に持つ。バッファに渡すので、要素が1つの配列にする
		std::vector<SurfaceData> m_surfaceData = std::vector<SurfaceData>(1);
		// STEP5: m_surfaceData を GPU に送るバッファ
		std::shared_ptr<InstanceBuffer> m_surfaceBuffer;
	};
}
// end namespace basecross
