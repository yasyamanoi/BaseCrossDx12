/*!
@file DigitSprite.h
@brief 数字1文字を画面に出す板(スプライト)
*/


#pragma once
#include "stdafx.h"
// 頂点を作る関数の戻り値に std::vector を使う
#include <vector>

namespace basecross
{
	// 数字1文字の板の、幅が高さの何倍か。number.png の1文字は 64 x 128 ピクセルなので 0.5 倍(単位は無い)。
	// 数字を横に並べる NumberDisplay も使うので、ヘッダに置く。ヘッダに置く定数には inline constexpr を付ける
	// (StageSettings.h と同じ理由)
	inline constexpr float DigitWidthPerHeight = 0.5f;

	// 数字の画像(number.png)から、数字を1文字だけ切り出して画面に出す板。
	// 画面の上に重ねて出す物(スプライト)なので、3D の物のような奥行きは使わず、位置も大きさもピクセルで決める
	class DigitSprite : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 板の中心の位置(ピクセル)と、板の高さ(ピクセル)を受け取る。
		// 画面の中心が (0, 0) で、x は右が正、y は上が正
		DigitSprite(const std::shared_ptr<Stage>& stage, const Vec2& position, float height);
		~DigitSprite() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数。数字は SetDigit で変えるので、毎フレームすることは無い(空)。
		// GameObject で決まっている関数なので、書かないと板を作れない
		void OnUpdate(double delta) override;

		// 表示する数字を変える。digit は 0 から 9
		void SetDigit(int digit);

		// 課題3: 数字の色を変える。画像の色に掛けられるので、白(1, 1, 1, 1)なら画像のまま
		void SetColor(const Col4& color);

	private:
		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置と大きさを設定する
		void SetupTransform();

		// digit の数字だけが貼られる、4つの頂点を作る。最初に作るときと、数字を変えるときの、両方で使う
		std::vector<VertexPositionColorTexture> CreateVertices(int digit) const;

		// 生成時に受け取った値を覚えておくメンバ変数
		// 板の中心の位置(ピクセル)
		Vec2 m_position;
		// 板の高さ(ピクセル)
		float m_height;

		// スプライトの描画コンポーネント。OnCreate で付けたときに、戻り値をここに覚えておく。
		// 数字を変えるたびに使うので、そのたびに GetComponent で探さなくてすむ。
		// GetComponent は、コンポーネントの入れ物(map)を端から1つずつ dynamic_pointer_cast で調べて探す(GameObject.h の SearchDynamicComponent)ので、
		// 毎フレームのように何度も呼ぶ所では、作ったときに1回だけ覚えておくほうがよい。
		// 自分のコンポーネントを shared_ptr で覚えても、お互いに持ち合う(循環参照)にはならない。コンポーネントは持ち主の GameObject を weak_ptr で見ているため(Component.h の m_gameObject)。
		// 注意: AddComponent より前には覚えられない。RemoveComponent でコンポーネントを外すと、ここに古いコンポーネントが残る
		std::shared_ptr<SpPCTSpriteDraw> m_draw;
	};
}
// end namespace basecross
