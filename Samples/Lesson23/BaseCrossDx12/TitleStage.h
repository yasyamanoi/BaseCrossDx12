/*!
@file TitleStage.h
@brief タイトルステージクラス
*/


#pragma once
#include "stdafx.h"
// 親クラスのヘッダは、ヘッダで読み込む(継承するには、親クラスの中身が要る)
#include "MenuStage.h"

namespace basecross
{
	// タイトル画面。ロゴの画像を出し、A ボタンが押されたら、ゲームのステージへ切り替える。
	// ゲームのステージ(GameStage)のことは、ここ(ヘッダ)では何も知らなくてよい。切り替えを書く TitleStage.cpp だけが知っている
	class TitleStage : public MenuStage
	{
	public :
		TitleStage(ID3D12Device* pDevice);
		~TitleStage() override = default;

	protected :
		// ロゴの画像を並べる
		void CreateSprites() override;

		// A ボタンが押されたら、ゲームのステージへ切り替える
		void OnConfirm() override;
	};
}
//end namespace basecross
