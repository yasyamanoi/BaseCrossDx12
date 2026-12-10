/*!
@file ResultStage.h
@brief 結果ステージクラス
*/


#pragma once
#include "stdafx.h"
// 親クラスのヘッダは、ヘッダで読み込む(継承するには、親クラスの中身が要る)
#include "MenuStage.h"
// STEP3: 受け取った結果を、値のままメンバ変数に持つので、型の中身(大きさ)が要り、ヘッダで読み込む
#include "GameResult.h"

namespace basecross
{
	// 結果の画面。STEP3: ゲームから渡された結果(終わり方、集めた数、かかった時間)を出し、A ボタンが押されたら、タイトルのステージへ戻る。
	// タイトルのステージ(TitleStage)のことは、ここ(ヘッダ)では何も知らなくてよい。戻る処理を書く ResultStage.cpp だけが知っている
	class ResultStage : public MenuStage
	{
	public :
		// STEP3: ゲームの結果(result)を受け取る。値で覚えるので、渡した側(GameStage)が消えても、この結果は残る
		ResultStage(ID3D12Device* pDevice, const GameResult& result);
		~ResultStage() override = default;

	protected :
		// 見出しの画像を並べる
		void CreateSprites() override;

		// A ボタンが押されたら、タイトルのステージへ戻る
		void OnConfirm() override;

	private :
		// STEP3: 受け取った結果。あとから変わらないので const にする
		const GameResult m_result;
	};
}
//end namespace basecross
