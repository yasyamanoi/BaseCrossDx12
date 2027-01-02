/*!
@file Sky.h
@brief スカイドーム(空)。時刻を持ち、空の色・太陽・光・環境光・霧の色を、まとめて決めて配る
*/


#pragma once
#include "stdafx.h"
// STEP2: 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// STEP3: 空の値の構造体を、メンバ変数の型に使うので、ヘッダで読み込む
#include "ShaderUserData.h"
// STEP3: 空の値を入れるバッファ
#include "InstanceBuffer.h"
// STEP3: std::vector を使う
#include <vector>
// STEP8: 時刻を進める入力
#include "PlayerInput.h"

namespace basecross
{
	class Sky : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		Sky(const std::shared_ptr<Stage>& stage);
		~Sky() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// STEP7: 毎フレーム呼ばれる更新用関数。雲を流す時計を進める。STEP8: 時刻も進める
		void OnUpdate(double delta) override;

		// STEP3: 空の値をバッファに書く
		void OnUpdateConstantBuffers() override;

		// STEP8: 画面に出す、今の時刻(例 07:15)
		std::wstring GetTimeText() const;

	private:
		// STEP2: 球を空として描く、描画コンポーネントを用意する
		void SetupDraw();

		// STEP3: 空の色と太陽の向きを決めて、空・光・環境光・霧に配る。値を決める所は、ここだけ
		void ApplySkyValues();

		// STEP3: バッファに渡すので、要素が1つの配列にする
		std::vector<SkyData> m_data = std::vector<SkyData>(1);
		std::shared_ptr<InstanceBuffer> m_buffer;

		// STEP7: 雲を流す時計(秒)
		float m_cloudSeconds = 0.0f;

		// STEP8: 時刻(時。0 から 24)。最初の時刻は、コンストラクタの初期化子リストで入れる
		float m_hours;
		// STEP8: 時刻を進める入力を読むクラス
		PlayerInput m_input;
	};
}
// end namespace basecross
