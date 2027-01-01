/*!
@file Fog.h
@brief 描き終わった画面に重ねる霧(遠くの霧・地面にたまる低い霧・晴れる場所)
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// STEP2: 霧の値の構造体を、メンバ変数の型に使うので、ヘッダで読み込む
#include "ShaderUserData.h"
// STEP2: 霧の値を入れるバッファ
#include "InstanceBuffer.h"
// STEP2: std::vector を使う
#include <vector>
// STEP9: 魔法の範囲(SpellArea)
#include "SpellCaster.h"

namespace basecross
{
	// STEP3: 霧の種類。切り替えると、この順に進む
	enum class FogMode
	{
		Both,		// 遠くの霧と低い霧
		FarOnly,	// 遠くの霧だけ
		LowOnly,	// 低い霧だけ
		Off,		// 霧なし
	};

	// STEP1: 描き終わった画面に重ねる霧。描画コンポーネントは付けないので、ステージの普通の描画では何も描かれない。
	// 画面全体の霧は、シーンが不透明な物を描いたあとに Draw を呼んで描く。
	// STEP5: 半透明の物は、同じ値のバッファを受け取って、自分のシェーダーで霧を計算する
	class Fog : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ。
		// STEP5: transparentObjects は、自分で霧を計算する半透明の物(PNTShaderDraw で描くオブジェクト)
		Fog(const std::shared_ptr<Stage>& stage, const std::vector<std::shared_ptr<GameObject>>& transparentObjects);
		~Fog() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// STEP1: 毎フレーム呼ばれる更新用関数。STEP8: 時計を進める。STEP9: 晴れる場所の広がりと強さも進める
		void OnUpdate(double delta) override;

		// STEP1: 画面全体に霧を重ねる。描き先(色だけ)は、呼ぶ側が設定しておく
		void Draw(ID3D12GraphicsCommandList* pCommandList) const;

		// STEP2: カメラが決まったあとに呼ばれる。霧の値を作ってバッファに書く
		void OnUpdateConstantBuffers() override;

		// STEP3: 霧の種類を次へ切り替える
		void ToggleMode();

		// STEP3: 画面に出す、今の霧の種類
		std::wstring GetModeName() const;

		// STEP9: center(m)のまわりの半径 radius(m)を、strength(0 から 1)の強さで丸く晴らす。すぐに広がり、seconds(秒)で戻る
		void AddClearing(const Vec3& center, float radius, float strength, float seconds);

		// STEP9: 騎士の足元(m)。ここの低い霧は、いつも薄い
		void SetFollow(const Vec3& position);

		// STEP9: 詠唱中の範囲を晴らす。詠唱している間、毎フレーム呼ぶ。呼ばなくなると、短い時間で戻る
		void SetCastClearing(const SpellArea& area);

	private:
		// STEP1: 画面全体を描くパイプラインステートを作る
		void CreatePipelineState();

		// STEP5: 半透明の物に、霧の値のバッファを渡す。STEP8: ノイズの画像も渡す
		void SetupTransparentDraw() const;

		// STEP9: 晴れた場所の、今の半径と強さを、バッファの中身に書く
		void WriteClearings(FogData& data) const;

		// STEP9: 詠唱中の範囲の強さを、目標へ少しずつ近づける
		void UpdateCastClearing(float deltaSeconds);

		// STEP1: 画面全体を描くパイプラインステート
		ComPtr<ID3D12PipelineState> m_pipelineState;

		// STEP2: バッファに渡すので、要素が1つの配列にする
		std::vector<FogData> m_data = std::vector<FogData>(1);
		std::shared_ptr<InstanceBuffer> m_buffer;

		// STEP3: 今の霧の種類
		FogMode m_mode = FogMode::Both;

		// STEP5: 半透明の物。持ち主はステージなので、借りるだけにする
		std::vector<std::weak_ptr<GameObject>> m_transparentObjects;

		// STEP8: 霧を流す時計(秒)
		float m_time = 0.0f;

		// STEP9: 騎士の足元
		Vec3 m_followPosition = Vec3(0.0f, 0.0f, 0.0f);
		// STEP9: 詠唱中の範囲。爆発と魔法の場所とは別に持つので、爆発を何回出しても上書きされない
		Vec3 m_castCenter = Vec3(0.0f, 0.0f, 0.0f);
		float m_castRadius = 0.0f;
		float m_castStrength = 0.0f;
		// このフレームに SetCastClearing が呼ばれたら true
		bool m_isCasting = false;

		// STEP9: 爆発や魔法で晴れた場所1つぶんの、時間で変わる前の値
		struct EffectClearing
		{
			Vec3 center = Vec3(0.0f, 0.0f, 0.0f);
			float radius = 0.0f;		// 広がりきったときの半径(m)
			float strength = 0.0f;		// 戻り始める前の強さ(0 から 1)
			float seconds = 0.0f;		// 戻りきるまでの時間(秒)。0 は、まだ使っていない場所
			float ageSeconds = 0.0f;	// 晴らしてからの時間(秒)
		};
		// STEP9: 爆発と魔法で晴れた場所。順番に使い回す
		std::vector<EffectClearing> m_effectClearings = std::vector<EffectClearing>(FogEffectClearingCount);
		// 次に使う場所の番号
		size_t m_nextClearingIndex = 0;
	};
}
// end namespace basecross
