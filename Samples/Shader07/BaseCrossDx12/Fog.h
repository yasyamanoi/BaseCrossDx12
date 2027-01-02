/*!
@file Fog.h
@brief 描き終わった画面に重ねる霧(遠くの霧・地面にたまる低い霧・晴れる場所)
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// 霧の値の構造体を、メンバ変数の型に使うので、ヘッダで読み込む
#include "ShaderUserData.h"
// 霧の値を入れるバッファ
#include "InstanceBuffer.h"
// std::vector を使う
#include <vector>
// 魔法の範囲(SpellArea)
#include "SpellCaster.h"

namespace basecross
{
	// 霧の種類。切り替えると、この順に進む
	enum class FogMode
	{
		Both,		// 遠くの霧と低い霧
		FarOnly,	// 遠くの霧だけ
		LowOnly,	// 低い霧だけ
		Off,		// 霧なし
	};

	// 描き終わった画面に重ねる霧。描画コンポーネントは付けないので、ステージの普通の描画では何も描かれない。
	// 画面全体の霧は、シーンが不透明な物を描いたあとに Draw を呼んで描く。
	// 半透明の物は、同じ値のバッファを受け取って、自分のシェーダーで霧を計算する
	class Fog : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ。
		// transparentObjects は、自分で霧を計算する半透明の物(PNTShaderDraw で描くオブジェクト)
		Fog(const std::shared_ptr<Stage>& stage, const std::vector<std::shared_ptr<GameObject>>& transparentObjects);
		~Fog() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数。時計を進める。晴れる場所の広がりと強さも進める
		void OnUpdate(double delta) override;

		// 画面全体に霧を重ねる。描き先(色だけ)は、呼ぶ側が設定しておく
		void Draw(ID3D12GraphicsCommandList* pCommandList) const;

		// カメラが決まったあとに呼ばれる。霧の値を作ってバッファに書く
		void OnUpdateConstantBuffers() override;

		// 霧の種類を次へ切り替える
		void ToggleMode();

		// 画面に出す、今の霧の種類
		std::wstring GetModeName() const;

		// center(m)のまわりの半径 radius(m)を、strength(0 から 1)の強さで丸く晴らす。すぐに広がり、seconds(秒)で戻る
		void AddClearing(const Vec3& center, float radius, float strength, float seconds);

		// 騎士の足元(m)。ここの低い霧は、いつも薄い
		void SetFollow(const Vec3& position);

		// 詠唱中の範囲を晴らす。詠唱している間、毎フレーム呼ぶ。呼ばなくなると、短い時間で戻る
		void SetCastClearing(const SpellArea& area);

		// STEP5: 霧の色を受け取る。空を描く Sky が、地平線の色を渡す
		void SetColor(const XMFLOAT3& color);

	private:
		// 画面全体を描くパイプラインステートを作る
		void CreatePipelineState();

		// 半透明の物に、霧の値のバッファを渡す。ノイズの画像も渡す
		void SetupTransparentDraw() const;

		// 晴れた場所の、今の半径と強さを、バッファの中身に書く
		void WriteClearings(FogData& data) const;

		// 詠唱中の範囲の強さを、目標へ少しずつ近づける
		void UpdateCastClearing(float deltaSeconds);

		// 画面全体を描くパイプラインステート
		ComPtr<ID3D12PipelineState> m_pipelineState;

		// バッファに渡すので、要素が1つの配列にする
		std::vector<FogData> m_data = std::vector<FogData>(1);
		std::shared_ptr<InstanceBuffer> m_buffer;

		// 今の霧の種類
		FogMode m_mode = FogMode::Both;

		// 半透明の物。持ち主はステージなので、借りるだけにする
		std::vector<std::weak_ptr<GameObject>> m_transparentObjects;

		// 霧を流す時計(秒)
		float m_time = 0.0f;

		// STEP5: 霧の色。Sky が毎フレーム渡す
		XMFLOAT3 m_color = XMFLOAT3(0.0f, 0.0f, 0.0f);

		// 騎士の足元
		Vec3 m_followPosition = Vec3(0.0f, 0.0f, 0.0f);
		// 詠唱中の範囲。爆発と魔法の場所とは別に持つので、爆発を何回出しても上書きされない
		Vec3 m_castCenter = Vec3(0.0f, 0.0f, 0.0f);
		float m_castRadius = 0.0f;
		float m_castStrength = 0.0f;
		// このフレームに SetCastClearing が呼ばれたら true
		bool m_isCasting = false;

		// 爆発や魔法で晴れた場所1つぶんの、時間で変わる前の値
		struct EffectClearing
		{
			Vec3 center = Vec3(0.0f, 0.0f, 0.0f);
			float radius = 0.0f;		// 広がりきったときの半径(m)
			float strength = 0.0f;		// 戻り始める前の強さ(0 から 1)
			float seconds = 0.0f;		// 戻りきるまでの時間(秒)。0 は、まだ使っていない場所
			float ageSeconds = 0.0f;	// 晴らしてからの時間(秒)
		};
		// 爆発と魔法で晴れた場所。順番に使い回す
		std::vector<EffectClearing> m_effectClearings = std::vector<EffectClearing>(FogEffectClearingCount);
		// 次に使う場所の番号
		size_t m_nextClearingIndex = 0;
	};
}
// end namespace basecross
