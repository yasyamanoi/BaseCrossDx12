/*!
@file ResultStage.cpp
@brief 結果ステージクラス　実体
*/

#include "stdafx.h"
#include "ResultStage.h"
// 画像を出す板
#include "ImageSprite.h"
// STEP3: 数字を出す入れ物
#include "NumberDisplay.h"
// 戻る先のステージ(ここ(.cpp)で読み込む理由は、TitleStage.cpp と同じ)
#include "TitleStage.h"
// 画像のキー
#include "ResourceKeys.h"

namespace basecross
{
	// 見出しの画像の位置(中心。ピクセル)と、大きさの倍率(アトラスの1マスに対する倍率)。画面の中心が (0, 0) で、x は右が正、y は上が正
	constexpr float HeadlineCenterY = 210.0f;
	constexpr float HeadlineScale = 1.0f;

	// STEP3: 集めた数と時間の表示の設定(ピクセル)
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

	// STEP4: A ボタンを受け付け始めるまでの待ち時間(秒)。結果を見る時間を取るため、少し待つ
	constexpr float InputDelaySeconds = 1.0f;

	// STEP3: 数 value を、左上の角が topLeft の位置に、ResultDigitCount 桁で出す。出した数字の全体の幅(ピクセル)を返す
	static float CreateNumber(const std::shared_ptr<Stage>& stage, const Vec2& topLeft, int value)
	{
		// NumberDisplay は、数字の板をステージに作って、数を渡すところまでが仕事。
		// 作った板はステージが持っているので、NumberDisplay 自身は覚えておかなくてよい(この関数の終わりで消えてよい)
		NumberDisplay display(stage, topLeft, ResultDigitCount, ResultDigitHeight);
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
		// STEP3: 見出しは、終わり方で、アトラスのどのマスを出すかを選ぶ
		const UiCell headlineCell = (m_result.ending == GameEnding::Cleared) ? UiCell::Clear : UiCell::TimeUp;
		AddGameObject<ImageSprite>(headlineCell, Vec2(0.0f, HeadlineCenterY), HeadlineScale);

		// STEP3: 集めた数と全部の数。「COINS」の文字の右に、「集めた数  全部の数」と並べる
		const std::shared_ptr<Stage> stage = GetThis<Stage>();
		AddGameObject<ImageSprite>(UiCell::CoinLabel, Vec2(LabelCenterX, CoinRowCenterY), LabelScale);
		const float coinTop = CoinRowCenterY + ResultDigitHeight / 2.0f;
		const float countWidth = CreateNumber(stage, Vec2(DigitsLeft, coinTop), m_result.coinCount);
		CreateNumber(stage, Vec2(DigitsLeft + countWidth + DigitsGap, coinTop), m_result.coinTotal);

		// STEP3: かかった時間(秒)。小数点以下は切り捨てて、整数の秒で出す
		AddGameObject<ImageSprite>(UiCell::TimeLabel, Vec2(LabelCenterX, TimeRowCenterY), LabelScale);
		const float timeTop = TimeRowCenterY + ResultDigitHeight / 2.0f;
		CreateNumber(stage, Vec2(DigitsLeft, timeTop), static_cast<int>(m_result.elapsedSeconds));
	}

	// A ボタンが押されたら、タイトルのステージへ戻る
	void ResultStage::OnConfirm()
	{
		BaseScene::Get()->ResetActiveStage<TitleStage>(m_pDevice);
	}

}
// end namespace basecross
