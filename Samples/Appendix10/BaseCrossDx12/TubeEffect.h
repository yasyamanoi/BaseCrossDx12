/*!
@file TubeEffect.h
@brief 筒の形のエフェクト
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// std::function を使う
#include <functional>

namespace basecross
{
	// 上下が開いた筒の形のエフェクト。
	// 何に見えるかは InitParams の値で決まるので、値を変えれば、同じクラスで別のエフェクトになる。
	// 値だけでは表せない動き(拾われたら消える、広がって消える、騎士に付いて動く)は、使う側がラムダ式で渡す。
	// そのため、エフェクトの種類を増やしても、このクラスは変わらない
	class TubeEffect : public GameObjectEx
	{
	public :
		// 筒の形と見た目を決める値。始まりの値を持つので、使う側は変えたい所だけを書き換える
		struct InitParams
		{
			std::wstring textureKey;							// 画像のキー
			int sides = 24;										// 周の分割数(角の数)。3 未満のときは 3 として作る
			float height = 1.0f;								// 高さ(m)。0 なら円盤
			float topRadius = 1.0f;								// 上の輪の半径(m)
			float bottomRadius = 1.0f;							// 下の輪の半径(m)
			Col4 topColor = Col4(1.0f, 1.0f, 1.0f, 0.0f);		// 上の輪の色と透明度
			Col4 bottomColor = Col4(1.0f, 1.0f, 1.0f, 1.0f);	// 下の輪の色と透明度
			Vec2 flowSpeed = Vec2(0.0f, 0.0f);					// 模様を流す速さ(1秒あたり。画像の横と縦の長さを 1 とする)
			Vec2 textureLoops = Vec2(1.0f, 1.0f);				// 画像を繰り返す回数(x は周。整数にすると、つなぎ目で模様がずれない)
			std::function<void(TubeEffect&, float)> motion;		// 毎フレームの動き(自分と経過秒を受け取る)。空なら、その場に出続ける
		};

		// コンストラクタとデストラクタ
		// 下の輪の中心を置く点(単位はm)と、値を受け取る。
		// normal は、筒を立てる向き(長さ1)。省くと上向き
		TubeEffect(const std::shared_ptr<Stage>& stage, const Vec3& position, const InitParams& params,
			const Vec3& normal = Vec3(0.0f, 1.0f, 0.0f));
		~TubeEffect() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// 全部のゲームオブジェクトの更新(コンポーネントと物理を含む)のあとに呼ばれる更新用関数
		void OnUpdate2(double delta) override;

		// ここから下は、動きのラムダ式が使う関数

		// 全体に掛ける色(赤・緑・青)。上と下の色に掛け合わされる
		void SetColor(const Vec3& color);

		// 濃さ(0 で見えない、1 で上と下の色の透明度そのまま)
		void SetStrength(float strength);

		// 濃さを、visible なら 1 へ、そうでなければ 0 へ、fadeSeconds 秒で端から端まで変わる速さで近づける
		void FadeStrength(bool visible, float deltaSeconds, float fadeSeconds);

		// 出てからの秒数
		float GetAgeSeconds() const;

	private:
		// 値のとおりの筒のメッシュを作る
		std::shared_ptr<BaseMesh> CreateMesh() const;

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 経過時間の分だけ、模様を流す
		void FlowPattern(float deltaSeconds);

		// 色と濃さを描画コンポーネントに渡す。濃さが 0 のときは描かない
		void ApplyColor();

		// 生成時に受け取った値を覚えておくメンバ変数
		Vec3 m_startPosition;
		InitParams m_params;
		// 筒を立てる向き
		Vec3 m_normal;

		// 使っているメッシュ。描画コンポーネントは weak_ptr で借りるだけなので、ここでも持っておく
		std::shared_ptr<BaseMesh> m_mesh;

		// 模様を流した量
		Vec2 m_scroll = Vec2(0.0f, 0.0f);

		// 全体に掛ける色
		Vec3 m_color = Vec3(1.0f, 1.0f, 1.0f);

		// 濃さ。始まりの値はコンストラクタで決める
		float m_strength;

		// 出てからの秒数
		float m_ageSeconds = 0.0f;
	};
}
// end namespace basecross
