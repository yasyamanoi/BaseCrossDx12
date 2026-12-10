/*!
@file MenuStage.h
@brief 画像と「A ボタンで進む」だけでできた画面(タイトルと結果)の、共通の親クラス
*/


#pragma once
#include "stdafx.h"
// PlayerInput をメンバ変数の型に使うので、ヘッダで読み込む
#include "PlayerInput.h"

namespace basecross
{
	// タイトルと結果は、画像を並べて、A ボタンが押されたら次の画面へ進むだけの画面で、カメラとライトの用意も、入力の見張りも同じ。
	// 同じ処理を2つのクラスに書かないよう、共通の部分をこのクラスにまとめた。
	// 違う部分(どんな画像を並べるか、A ボタンで何が起きるか)は、子クラスが CreateSprites と OnConfirm に書く
	class MenuStage : public Stage
	{
	public :
		// STEP4: 画面を出してから、A ボタンを受け付け始めるまでの待ち時間(秒)を受け取る
		MenuStage(ID3D12Device* pDevice, float inputDelaySeconds);

		~MenuStage() override = default;

		//構築時処理
		void OnCreate() override;

		// STEP4: ステージが消えるときに呼ばれる。鳴らし始めた BGM を止める
		void OnDestroy() override;

		// 毎フレーム、A ボタンが押されたかを調べる
		void OnUpdate(double elapsedTime) override;

		//カメラをを得る
		std::shared_ptr<Camera> GetCamera() const override
		{
			return m_camera;
		}

		//ライトセットを得る
		std::shared_ptr<LightSet> GetLightSet() const override
		{
			return m_lightSet;
		}

		//カメラとライト更新
		void UpdateCameraLight(double elapsedTime) override
		{
			m_camera->OnUpdate(elapsedTime);
			m_lightSet->OnUpdate(elapsedTime);
		}

	protected :
		// 画面に並べる画像(スプライト)を作る。子クラスが決める(= 0 は、ここでは作らない、という意味)
		virtual void CreateSprites() = 0;

		// A ボタンが押されたときの動き(次の画面へ切り替える)。子クラスが決める
		virtual void OnConfirm() = 0;

	private :
		std::shared_ptr<Camera> m_camera;
		std::shared_ptr<LightSet> m_lightSet;

		// A ボタンが押されたかを聞く
		PlayerInput m_input;

		// STEP4: A ボタンを受け付け始めるまでの待ち時間(秒)
		const float m_inputDelaySeconds;

		// STEP4: 画面を出してからの経過時間(秒)
		float m_elapsedSeconds = 0.0f;

		// STEP4: 鳴らしている BGM。止めるときに、どの音かを Stop に教えるために覚えておく
		std::shared_ptr<SoundItem> m_bgm;
	};
}
//end namespace basecross
