/*!
@file TubeEffect.h
@brief 筒の形のエフェクト
*/


#pragma once
#include "stdafx.h"
// STEP1: 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// STEP5: std::function を使う
#include <functional>

namespace basecross
{
	// STEP1: 上下が開いた筒の形のエフェクト。
	// 何に見えるかは InitParams の値で決まるので、値を変えれば、同じクラスで別のエフェクトになる。
	// STEP5: 値だけでは表せない動き(拾われたら消える、広がって消える、騎士に付いて動く)は、使う側がラムダ式で渡す。
	// そのため、エフェクトの種類を増やしても、このクラスは変わらない
	class TubeEffect : public GameObjectEx
	{
	public :
		// STEP1: 筒の形と見た目を決める値。始まりの値を持つので、使う側は変えたい所だけを書き換える
		struct InitParams
		{
			std::wstring textureKey;							// STEP2: 画像のキー
			int sides = 24;										// STEP1: 周の分割数(角の数)。3 未満のときは 3 として作る
			float height = 1.0f;								// STEP1: 高さ(m)。0 なら円盤
			float topRadius = 1.0f;								// STEP1: 上の輪の半径(m)
			float bottomRadius = 1.0f;							// STEP1: 下の輪の半径(m)
			Col4 topColor = Col4(1.0f, 1.0f, 1.0f, 0.0f);		// STEP3: 上の輪の色と透明度
			Col4 bottomColor = Col4(1.0f, 1.0f, 1.0f, 1.0f);	// STEP3: 下の輪の色と透明度
			Vec2 flowSpeed = Vec2(0.0f, 0.0f);					// STEP2: 模様を流す速さ(1秒あたり。画像の横と縦の長さを 1 とする)
			Vec2 textureLoops = Vec2(1.0f, 1.0f);				// STEP2: 画像を繰り返す回数(x は周。整数にすると、つなぎ目で模様がずれない)
			std::function<void(TubeEffect&, float)> motion;		// STEP5: 毎フレームの動き(自分と経過秒を受け取る)。空なら、その場に出続ける
		};

		// コンストラクタとデストラクタ
		// STEP1: 下の輪の中心を置く点(単位はm)と、値を受け取る。
		// STEP7: normal は、筒を立てる向き(長さ1)。省くと上向き
		TubeEffect(const std::shared_ptr<Stage>& stage, const Vec3& position, const InitParams& params,
			const Vec3& normal = Vec3(0.0f, 1.0f, 0.0f));
		~TubeEffect() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP5: 全部のゲームオブジェクトの更新(コンポーネントと物理を含む)のあとに呼ばれる更新用関数
		void OnUpdate2(double delta) override;

		// ここから下は、動きのラムダ式が使う関数

		// STEP8: 全体に掛ける色(赤・緑・青)。上と下の色に掛け合わされる
		void SetColor(const Vec3& color);

		// STEP6: 濃さ(0 で見えない、1 で上と下の色の透明度そのまま)
		void SetStrength(float strength);

		// STEP5: 濃さを、visible なら 1 へ、そうでなければ 0 へ、fadeSeconds 秒で端から端まで変わる速さで近づける
		void FadeStrength(bool visible, float deltaSeconds, float fadeSeconds);

		// STEP6: 出てからの秒数
		float GetAgeSeconds() const;

	private:
		// STEP1: 値のとおりの筒のメッシュを作る
		std::shared_ptr<BaseMesh> CreateMesh() const;

		// STEP1: 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// STEP2: 経過時間の分だけ、模様を流す
		void FlowPattern(float deltaSeconds);

		// STEP5: 色と濃さを描画コンポーネントに渡す。濃さが 0 のときは描かない
		void ApplyColor();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;
		InitParams m_params;
		// STEP7: 筒を立てる向き
		Vec3 m_normal;

		// STEP1: 使っているメッシュ。描画コンポーネントは weak_ptr で借りるだけなので、ここでも持っておく
		std::shared_ptr<BaseMesh> m_mesh;

		// STEP2: 模様を流した量
		Vec2 m_scroll = Vec2(0.0f, 0.0f);

		// STEP8: 全体に掛ける色
		Vec3 m_color = Vec3(1.0f, 1.0f, 1.0f);

		// STEP5: 濃さ。始まりの値はコンストラクタで決める
		float m_strength;

		// STEP6: 出てからの秒数
		float m_ageSeconds = 0.0f;
	};
}
// end namespace basecross
