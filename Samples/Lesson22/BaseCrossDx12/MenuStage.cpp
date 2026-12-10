/*!
@file MenuStage.cpp
@brief 画像と「A ボタンで進む」だけでできた画面の、共通の親クラス　実体
*/

#include "stdafx.h"
#include "MenuStage.h"
// 画像を出す板
#include "ImageSprite.h"
// 画像のキー
#include "ResourceKeys.h"
// STEP4: 音の音量
#include "SoundSettings.h"

namespace basecross
{
	// 「A ボタンで始める」の案内の位置(中心。ピクセル)と、大きさの倍率(アトラスの1マスに対する倍率)。
	// タイトルも結果も、同じ場所に同じ案内を出す。画面の中心が (0, 0) で、x は右が正、y は上が正
	constexpr float PressACenterY = -260.0f;
	constexpr float PressAScale = 1.0f;

	// STEP4: コンストラクタ。デバイスは、親クラス(ステージ)へ渡す
	MenuStage::MenuStage(ID3D12Device* pDevice, float inputDelaySeconds) :
		Stage(pDevice),
		m_inputDelaySeconds(inputDelaySeconds)
	{
	}

	// 初期化処理
	void MenuStage::OnCreate()
	{
		// 画像だけの画面なので、カメラは動かさない。ステージには、使わなくてもカメラとライトが要る
		m_camera = ObjectFactory::Create<PerspecCamera>();
		m_lightSet = ObjectFactory::Create<LightSet>();
		// 子クラスの画像を並べる
		CreateSprites();
		// 案内の画像は、どちらの画面にも出す
		AddGameObject<ImageSprite>(UiCell::PressA, Vec2(0.0f, PressACenterY), PressAScale);
		// STEP4: BGM を鳴らし始める。ゲームのステージと同じく、止めるまで何度でもくり返し、止めるために覚えておく
		m_bgm = BaseScene::Get()->GetXAudio2Manager()->Start(SoundKey::MenuBgm, XAUDIO2_LOOP_INFINITE, SoundSetting::MenuBgmVolume);
	}

	// STEP4: ステージが消えるときの後片付け
	void MenuStage::OnDestroy()
	{
		// 作ったら片付ける。止めないと、次のステージ(ゲーム)の BGM に重なって鳴り続ける
		BaseScene::Get()->GetXAudio2Manager()->Stop(m_bgm);
		m_bgm.reset();
		// 親クラスの OnDestroy も呼ぶ(ゲームのステージと同じ。ステージの中の物の OnDestroy を呼んで回るのは、親クラスの仕事)
		Stage::OnDestroy();
	}

	// 毎フレーム、A ボタンが押されたかを調べる
	void MenuStage::OnUpdate(double elapsedTime)
	{
		// STEP4: 待ち時間が過ぎるまでは、A ボタンを受け付けない。
		// ゲームを遊んでいる最中に A ボタン(ジャンプ)を連打していても、結果の画面が出た瞬間に、結果を見ないまま次へ進んでしまわない
		m_elapsedSeconds += static_cast<float>(elapsedTime);
		if (m_elapsedSeconds < m_inputDelaySeconds)
		{
			return;
		}

		if (m_input.IsConfirmTriggered())
		{
			// どの画面へ切り替えるかは、子クラスが知っている
			OnConfirm();
		}
	}

}
// end namespace basecross
