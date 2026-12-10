/*!
@file NumberDisplay.cpp
@brief 決まった桁数の数を、数字の画像を並べて画面に出す入れ物 実体
*/

#include "stdafx.h"
#include "NumberDisplay.h"
// 数字の板を作って、数字を渡すので読み込む
#include "DigitSprite.h"
// 数を範囲に収める std::clamp を使う
#include <algorithm>
// 桁数の範囲を確かめる assert を使う
#include <cassert>

namespace basecross
{
	// 表示できる桁数の最大(9桁)。10桁の 9999999999 は、int で表せる最大(約21億)を超えてしまう
	constexpr int MaxDigitCount = 9;
	// 10進数の基数。1桁ずつ取り出すときの割る数でもあり、桁が1つ上がるごとの倍率でもある
	constexpr int DecimalBase = 10;
	// 1桁の数字の最大(9)
	constexpr int MaxDigit = DecimalBase - 1;

	// 桁数から、表示できる一番大きい数を求める(2桁なら 99)
	static int CalculateMaxValue(int digitCount)
	{
		int maxValue = 0;
		for (int index = 0; index < digitCount; ++index)
		{
			// 桁を1つ上げて(10倍して)、一の位に 9 を足す
			maxValue = maxValue * DecimalBase + MaxDigit;
		}
		return maxValue;
	}

	// コンストラクタ。桁の数だけ、数字の板をステージに作る
	NumberDisplay::NumberDisplay(const std::shared_ptr<Stage>& stage, const Vec2& topLeftPosition, int digitCount, float digitHeight) :
		m_maxValue(CalculateMaxValue(digitCount)),
		m_width(static_cast<float>(digitCount) * digitHeight * DigitWidthPerHeight)
	{
		// 桁数が 0 以下や大きすぎるのは、呼ぶ側の間違い。Debug のときは止めて気づかせる
		assert(digitCount >= 1 && digitCount <= MaxDigitCount);

		const float digitWidth = digitHeight * DigitWidthPerHeight;
		// 板の中心の高さは、上端から高さの半分だけ下(y は上が正なので引く)
		const float centerY = topLeftPosition.y - digitHeight / 2.0f;

		m_digits.reserve(static_cast<size_t>(digitCount));
		// 一の位から順に作る(m_digits の先頭が一の位)。一の位は一番右に置くので、左から数えると digitCount - 1 番目になる
		for (int index = 0; index < digitCount; ++index)
		{
			const int positionFromLeft = digitCount - 1 - index;
			const float centerX = topLeftPosition.x + (static_cast<float>(positionFromLeft) + 0.5f) * digitWidth;
			m_digits.push_back(stage->AddGameObject<DigitSprite>(Vec2(centerX, centerY), digitHeight));
		}

		// 作った直後も、0 が1つ出ている状態にそろえておく
		SetValue(0);
	}

	// 表示する数を決める
	void NumberDisplay::SetValue(int value)
	{
		// 桁に収まらない数は、範囲に収める。負の数は 0、大きすぎる数は全部の桁が 9 にする。
		// 収めずに桁に分けると、200 が「00」になるなど、小さい数に見えて間違いに気づけない
		int rest = std::clamp(value, 0, m_maxValue);

		// 一の位から順に、1桁ずつ取り出す
		for (size_t index = 0; index < m_digits.size(); ++index)
		{
			// 10 で割った余りが、いちばん下の桁の数字。割った商が、その桁を取り除いた残り
			const int digit = rest % DecimalBase;
			rest /= DecimalBase;

			// 板が消えていたら何もしない(weak_ptr は lock() で取り出し、相手がいなければ空になる)
			const std::shared_ptr<DigitSprite> sprite = m_digits[index].lock();
			if (!sprite)
			{
				continue;
			}
			sprite->SetDigit(digit);

			// 上の桁の 0 は隠す(「03」ではなく「3」と出す)。この桁が 0 で、上にもう数が残っていなければ、上の桁の 0。
			// 一の位は、数が 0 のときも出す(全部隠すと何も見えなくなる)。
			// 隠している間も頂点は写されるので、あとで数が増えて見せるときに、数字は合っている
			const bool isLeadingZero = (index > 0) && (digit == 0) && (rest == 0);
			sprite->SetDrawActive(!isLeadingZero);
		}
	}

	// 課題3: 全部の桁の数字の色を変える
	void NumberDisplay::SetColor(const Col4& color)
	{
		for (const std::weak_ptr<DigitSprite>& digit : m_digits)
		{
			// 板が消えていたら何もしない(SetValue と同じ)
			const std::shared_ptr<DigitSprite> sprite = digit.lock();
			if (sprite)
			{
				sprite->SetColor(color);
			}
		}
	}

	// 全体の幅を返す
	float NumberDisplay::GetWidth() const
	{
		return m_width;
	}

}
// end namespace basecross
