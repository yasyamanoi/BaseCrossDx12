/*!
@file ImageSprite.h
@brief UI の画像(アトラスの1マス)を、画面にそのまま出す板(スプライト)
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// UI の画像を1枚にまとめたアトラス(ui_atlas.png)の、どのマスか。
	// アトラスは 2048 x 768 ピクセルで、1 マス 1024 x 256 ピクセル(縦横比 4:1)を、2 列 x 3 行に並べてある。
	// マスの番号は、ここに書いた並びの順(0 から。左上から右へ、次の行へ)。画像を差し替えるときも、この並びを守る。
	// number.png(数字が 10 等分で並ぶ)と同じ考え方で、DigitSprite が数字1文字を切り出したように、ImageSprite は1マスを切り出す
	enum class UiCell
	{
		Title,		// 0: タイトルのロゴ
		PressA,		// 1: 「A ボタンで始める」の案内
		Clear,		// 2: 結果の見出し(クリア)
		TimeUp,		// 3: 結果の見出し(時間切れ)
		CoinLabel,	// 4: 「COINS」の文字
		TimeLabel,	// 5: 「TIME」の文字
	};

	// アトラスのマスの並び(列の数と行の数)。UV を求めるときに使う
	inline constexpr int UiAtlasColumns = 2;
	inline constexpr int UiAtlasRows = 3;
	// 1 マスの大きさ(ピクセル)。画面に1倍で出したときの大きさでもある
	inline constexpr float UiCellWidth = 1024.0f;
	inline constexpr float UiCellHeight = 256.0f;

	// アトラスの1マスを、画面の決まった位置に出す板。タイトルのロゴや、結果の見出しなどに使う。
	// 画面の上に重ねて出す物(スプライト)なので、3D の物のような奥行きは使わず、位置も大きさもピクセルで決める
	class ImageSprite : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 出すマス(cell)、板の中心の位置(ピクセル)、大きさの倍率(scale)を受け取る。
		// 板の大きさは 1 マスの大きさ(UiCellWidth x UiCellHeight)の scale 倍で、いつも 4:1 なので、画像がゆがまない。
		// 画面の中心が (0, 0) で、x は右が正、y は上が正
		ImageSprite(const std::shared_ptr<Stage>& stage, UiCell cell, const Vec2& position, float scale);
		~ImageSprite() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数。画像は動かさないので、することは無い(空)。
		// GameObject で決まっている関数なので、書かないと板を作れない
		void OnUpdate(double delta) override;

	private:
		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置と大きさを設定する
		void SetupTransform();

		// 生成時に受け取った値を覚えておくメンバ変数
		// 出すマス
		UiCell m_cell;
		// 板の中心の位置(ピクセル)
		Vec2 m_position;
		// 1 マスの大きさに対する倍率
		float m_scale;
	};
}
// end namespace basecross
