/*!
@file GameResult.h
@brief ゲームの結果(終わり方と、集めた数など)をまとめたヘッダ
*/


#pragma once

namespace basecross
{
	// ゲームの終わり方
	enum class GameEnding
	{
		// 全部のコインを集めた
		Cleared,
		// 制限時間が尽きた
		TimeUp,
	};

	// ゲームのステージ(GameStage)が終わるときに、結果のステージ(ResultStage)へ渡す値をまとめた構造体。
	// グローバル変数に置かず、ResetActiveStage の引数に入れて、次のステージのコンストラクタへ渡す。
	// ヘッダに置くのは、渡す側(GameStage.cpp)と受け取る側(ResultStage.h)の両方が型を知る必要があるため
	struct GameResult
	{
		// 終わり方
		GameEnding ending = GameEnding::Cleared;
		// 集めたコインの数(枚)
		int coinCount = 0;
		// 置いてあったコインの数(枚)
		int coinTotal = 0;
		// かかった時間(秒)。時間切れのときは制限時間と同じ
		float elapsedSeconds = 0.0f;
		// 課題2: 壊した樽の数(個)
		int barrelCount = 0;
		// 課題2: 点数(点)。決め方は ScoreSettings.h
		int score = 0;
	};
}
// end namespace basecross
