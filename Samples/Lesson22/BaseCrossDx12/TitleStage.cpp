/*!
@file TitleStage.cpp
@brief タイトルステージクラス　実体
*/

#include "stdafx.h"
#include "TitleStage.h"
// 画像を出す板
#include "ImageSprite.h"
// 切り替える先のステージ。ResetActiveStage<GameStage> は、GameStage の中身が分かっていないと使えない。
// ヘッダ(TitleStage.h)ではなく、ここ(.cpp)で読み込む。TitleStage.h を読み込んだだけの所へ、GameStage.h の中身が付いてこないようにするため
#include "GameStage.h"
// 画像のキー
#include "ResourceKeys.h"

namespace basecross
{
	// ロゴの画像の位置(中心。ピクセル)と、大きさの倍率(アトラスの1マスに対する倍率。1 倍なら、画像が画面でも同じ大きさで出る)。
	// 画面の中心が (0, 0) で、x は右が正、y は上が正
	constexpr float TitleCenterY = 160.0f;
	constexpr float TitleScale = 1.0f;

	// STEP4: A ボタンを受け付け始めるまでの待ち時間(秒)。
	// 結果の画面から戻ってきた直後に A ボタンを連打していても、すぐにゲームが始まってしまわないようにする
	constexpr float InputDelaySeconds = 0.5f;

	// コンストラクタ。デバイスは、親クラス(ステージ)へ渡す
	TitleStage::TitleStage(ID3D12Device* pDevice) :
		MenuStage(pDevice, InputDelaySeconds)
	{
	}

	// 画面に並べる画像を作る(「A ボタンで始める」の案内は、親クラスが並べる)
	void TitleStage::CreateSprites()
	{
		AddGameObject<ImageSprite>(UiCell::Title, Vec2(0.0f, TitleCenterY), TitleScale);
	}

	// A ボタンが押されたら、ゲームのステージへ切り替える
	void TitleStage::OnConfirm()
	{
		// ステージを切り替える。追加の引数(ここでは m_pDevice)は、新しいステージのコンストラクタに渡る。
		// 古いステージ(このタイトル)の OnDestroy が呼ばれ、新しいステージ(ゲーム)が作られる
		BaseScene::Get()->ResetActiveStage<GameStage>(m_pDevice);
	}

}
// end namespace basecross
