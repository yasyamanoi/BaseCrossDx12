/*!
@file NumberDisplay.h
@brief 決まった桁数の数を、数字の画像を並べて画面に出す入れ物
*/


#pragma once
#include "stdafx.h"
// 桁ごとの数字の板を並べて持つので、vector を使う
#include <vector>

namespace basecross
{
	// 数字1文字の板の型。詳しい中身は NumberDisplay.cpp で読み込む
	class DigitSprite;

	// 数を桁に分けて、桁の数だけ並べた DigitSprite に1桁ずつ渡す入れ物。
	// GameObject ではない普通のクラスで、GameStage が持つ(BulletPool を Player が持ったのと同じ立場)。
	// 何の数かは知らない(コインの数でも、弾の数でもよい)。数を受け取って出すだけで、数を持つ(数える)のは別の仕事
	class NumberDisplay
	{
	public :
		// 左上の角の位置(ピクセル。画面の中心が (0, 0)、x は右が正、y は上が正)から右へ、digitCount 桁ぶんの板を作る。
		// digitHeight は1桁の高さ(ピクセル)。digitCount は 1 から 9 まで(int に収まる桁数)
		NumberDisplay(const std::shared_ptr<Stage>& stage, const Vec2& topLeftPosition, int digitCount, float digitHeight);

		// 表示する数を決める。桁に収まらない数は、範囲(0 から全部の桁が 9 の数)に収める
		void SetValue(int value);

		// 課題3: 全部の桁の数字の色を変える。白(1, 1, 1, 1)なら画像のまま
		void SetColor(const Col4& color);

		// 全体の幅(ピクセル)を返す。次の表示を右どなりに並べるときに使う
		float GetWidth() const;

	private:
		// 桁ごとの数字の板。一の位が先頭で、桁が上がるほど後ろ。
		// 板の持ち主はステージの一覧で、ここは数字を書き換えるために見ているだけなので weak_ptr にする
		// (弾を使い回す持ち主の1人だった BulletPool の shared_ptr とは違う)
		std::vector<std::weak_ptr<DigitSprite>> m_digits;

		// 表示できる一番大きい数(桁数が 2 なら 99)
		int m_maxValue;

		// 全体の幅(ピクセル)
		float m_width;
	};
}
// end namespace basecross
