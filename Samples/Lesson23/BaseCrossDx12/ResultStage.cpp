/*!
@file ResultStage.cpp
@brief 結果ステージクラス　実体
*/

#include "stdafx.h"
#include "ResultStage.h"
// 画像を出す板
#include "ImageSprite.h"
// 数字を出す入れ物
#include "NumberDisplay.h"
// 課題2: 数字の幅と高さの比(DigitWidthPerHeight)を使う
#include "DigitSprite.h"
// 戻る先のステージ(ここ(.cpp)で読み込む理由は、TitleStage.cpp と同じ)
#include "TitleStage.h"
// 画像のキー
#include "ResourceKeys.h"

namespace basecross
{
	// 見出しの画像の位置(中心。ピクセル)と、大きさの倍率(アトラスの1マスに対する倍率)。画面の中心が (0, 0) で、x は右が正、y は上が正
	constexpr float HeadlineCenterY = 210.0f;
	constexpr float HeadlineScale = 1.0f;

	// 集めた数と時間の表示の設定(ピクセル)
	// 行の中心の高さ(集めた数の行と、かかった時間の行)
	constexpr float CoinRowCenterY = 80.0f;
	constexpr float TimeRowCenterY = -30.0f;
	// 「COINS」「TIME」の文字の板の、中心の x と、大きさの倍率(アトラスの1マスに対する倍率。1 倍で、画像(256 x 64)がそのままの大きさで出る)
	constexpr float LabelCenterX = -250.0f;
	constexpr float LabelScale = 1.0f;
	// 数字の左端の x(集めた数。全部の数は、その右どなりに置く)
	constexpr float DigitsLeft = -90.0f;
	// 数字1文字の高さ(ピクセル)と桁数(2桁で 99 まで)
	constexpr float ResultDigitHeight = 64.0f;
	constexpr int ResultDigitCount = 2;
	// 集めた数と全部の数のあいだの間隔(ピクセル)。ゲーム中の表示(GameStage)と同じく、「/」の画像は無いので、あけた間隔で区切る
	constexpr float DigitsGap = 36.0f;

	// 課題2: 点数の表示の設定(ピクセル)。集めた数と時間の下に、大きく出す
	constexpr float ScoreRowCenterY = -150.0f;
	constexpr float ScoreDigitHeight = 80.0f;
	// 点数の桁数。最大の点数は 3000 点に届かないので、5桁(99999 まで)あれば足りる
	constexpr int ScoreDigitCount = 5;

	// A ボタンを受け付け始めるまでの待ち時間(秒)。結果を見る時間を取るため、少し待つ
	constexpr float InputDelaySeconds = 1.0f;

	// 数 value を、左上の角が topLeft の位置に、digitCount 桁・1桁の高さ digitHeight(ピクセル)で出す。出した数字の全体の幅(ピクセル)を返す
	static float CreateNumber(const std::shared_ptr<Stage>& stage, const Vec2& topLeft, int value, int digitCount, float digitHeight)
	{
		// NumberDisplay は、数字の板をステージに作って、数を渡すところまでが仕事。
		// 作った板はステージが持っているので、NumberDisplay 自身は覚えておかなくてよい(この関数の終わりで消えてよい)
		NumberDisplay display(stage, topLeft, digitCount, digitHeight);
		display.SetValue(value);
		return display.GetWidth();
	}

	// コンストラクタ。デバイスは、親クラス(ステージ)へ渡す
	ResultStage::ResultStage(ID3D12Device* pDevice, const GameResult& result) :
		MenuStage(pDevice, InputDelaySeconds),
		m_result(result)
	{
	}

	// 画面に並べる画像を作る(「A ボタンで始める」の案内は、親クラスが並べる)
	void ResultStage::CreateSprites()
	{
		// 見出しは、終わり方で、アトラスのどのマスを出すかを選ぶ
		const UiCell headlineCell = (m_result.ending == GameEnding::Cleared) ? UiCell::Clear : UiCell::TimeUp;
		AddGameObject<ImageSprite>(headlineCell, Vec2(0.0f, HeadlineCenterY), HeadlineScale);

		// 集めた数と全部の数。「COINS」の文字の右に、「集めた数  全部の数」と並べる
		const std::shared_ptr<Stage> stage = GetThis<Stage>();
		AddGameObject<ImageSprite>(UiCell::CoinLabel, Vec2(LabelCenterX, CoinRowCenterY), LabelScale);
		const float coinTop = CoinRowCenterY + ResultDigitHeight / 2.0f;
		const float countWidth = CreateNumber(stage, Vec2(DigitsLeft, coinTop), m_result.coinCount, ResultDigitCount, ResultDigitHeight);
		CreateNumber(stage, Vec2(DigitsLeft + countWidth + DigitsGap, coinTop), m_result.coinTotal, ResultDigitCount, ResultDigitHeight);

		// かかった時間(秒)。小数点以下は切り捨てて、整数の秒で出す
		AddGameObject<ImageSprite>(UiCell::TimeLabel, Vec2(LabelCenterX, TimeRowCenterY), LabelScale);
		const float timeTop = TimeRowCenterY + ResultDigitHeight / 2.0f;
		CreateNumber(stage, Vec2(DigitsLeft, timeTop), static_cast<int>(m_result.elapsedSeconds), ResultDigitCount, ResultDigitHeight);

		// 課題2: 点数。「SCORE」の文字の画像は無いので、数字だけを、画面の真ん中に、大きく出す。
		// 真ん中に置くには、数字全体の幅が要る。数字1文字の幅は、高さの DigitWidthPerHeight 倍
		const float scoreWidth = static_cast<float>(ScoreDigitCount) * ScoreDigitHeight * DigitWidthPerHeight;
		const float scoreTop = ScoreRowCenterY + ScoreDigitHeight / 2.0f;
		CreateNumber(stage, Vec2(-scoreWidth / 2.0f, scoreTop), m_result.score, ScoreDigitCount, ScoreDigitHeight);
	}

	// A ボタンが押されたら、タイトルのステージへ戻る
	void ResultStage::OnConfirm()
	{
		BaseScene::Get()->ResetActiveStage<TitleStage>(m_pDevice);
	}

}
// end namespace basecross
