/*!
@file GaugeBoard.cpp
@brief 体力ゲージの板1枚(縦軸だけカメラの視線の反対を向く板) 実体
*/

#include "stdafx.h"
#include "GaugeBoard.h"
// テクスチャとメッシュのキー
#include "ResourceKeys.h"
// STEP3: カメラの視線の反対へ向ける計算(Billboard.h。弾と同じヘッダにある)
#include "Billboard.h"
// cos, sin を使う
#include <cmath>
// std::clamp を使う
#include <algorithm>

namespace basecross
{
	// 板の厚み方向(Z)の拡大。板は平らなので何でもよいが、0 にすると行列がつぶれるので 1 にしておく
	constexpr float BoardDepthScale = 1.0f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	GaugeBoard::GaugeBoard(const std::shared_ptr<Stage>& stage, const Vec3& gaugeCenter, float fullWidth, float height, float frontOffset, const Col4& color) :
		GameObject(stage),
		m_gaugeCenter(gaugeCenter),
		m_fullWidth(fullWidth),
		m_height(height),
		m_frontOffset(frontOffset),
		m_color(color)
	{
	}

	// 初期化処理
	void GaugeBoard::OnCreate()
	{
		SetupDraw();
		SetupTransform();
	}

	// 更新処理
	void GaugeBoard::OnUpdate(double delta)
	{

	}

	// カメラの視線の反対へ向ける
	void GaugeBoard::OnUpdate2(double delta)
	{
		// 向きを決めるのが OnUpdate2 の理由は Bullet::OnUpdate2 に書いた(カメラの更新は、このあと)
		Place();
	}

	// 満タンの幅に対する、板の幅の割合を決める
	void GaugeBoard::SetRatio(float ratio)
	{
		// 割合は 0 から 1 に収める。範囲の外のまま掛けると、幅がマイナスになったり、満タンより長くなったりする
		m_ratio = std::clamp(ratio, 0.0f, 1.0f);
	}

	// 板の色を決める
	void GaugeBoard::SetColor(const Col4& color)
	{
		// 色は SetDiffuse で付ける。光を受けないコンポーネントなので、光の向きに左右されず、いつも同じ色で見える。
		// 4つ目(アルファ)は 1 にして渡す(ゲージは不透明な板)
		m_draw->SetDiffuse(color);
	}

	// 見た目(描画コンポーネント)を用意する
	void GaugeBoard::SetupDraw()
	{
		// 付けたコンポーネントはメンバ変数に覚える。メッシュは頂点の色が白の正方形の板。画像は貼らない(色は SetColor で付ける)
		m_draw = AddComponent<PCTStaticDraw>();
		m_draw->SetBaseMesh(MeshKey::ColorSquare);
		SetColor(m_color);
		// ゲージは不透明な板なので、SetAlphaActive(true) は付けない(弾は、加算の物を「あとで描く」組に入れるために付けた)
	}

	// 最初の位置と大きさを設定する
	void GaugeBoard::SetupTransform()
	{
		// Transform は最初から付いているので、GetComponent で取り出してメンバ変数に覚える
		m_transform = GetComponent<Transform>();
		Place();
	}

	// カメラの視線の反対へ向け、割合に合わせた大きさと位置にする
	void GaugeBoard::Place()
	{
		// 立っている物の上のゲージなので、縦軸(Y 軸まわり)だけ回す。上下には倒さない。
		// 向きは、板ごとのカメラの位置への向きではなく、カメラの視線の反対で決める。位置への向きで決めると、画面の端の板ほどカメラの方へ斜めに回り、
		// 並んだゲージがハの字に見える。視線の反対なら、どのゲージも同じ角度になり、そろって画面と平行になる
		const std::shared_ptr<Camera> camera = GetStage()->GetCamera();
		m_yawRadians = Billboard::CalculateViewYawRadians(camera->GetEye(), camera->GetAt(), m_yawRadians);
		m_transform->SetRotation(0.0f, m_yawRadians, 0.0f);

		// Y 軸まわりに θ 回した板の、表の向き(-Z 軸の行き先)は (-sinθ, 0, -cosθ)。右向き(X 軸の行き先)は (cosθ, 0, -sinθ)
		const Vec3 normal(-std::sin(m_yawRadians), 0.0f, -std::cos(m_yawRadians));
		const Vec3 right(std::cos(m_yawRadians), 0.0f, -std::sin(m_yawRadians));

		// 幅は、満タンの幅 × 割合。高さは変えない
		m_transform->SetScale(m_fullWidth * m_ratio, m_height, BoardDepthScale);

		// STEP4: 板の中心を動かさずに幅だけ縮めると、左右の両側から縮む。ゲージは左端を動かさず、右端だけが縮んでほしい。
		// 縮んだ長さ(満タンの幅 - 今の幅)の半分だけ、板の中心を左(右向きの逆)へずらすと、左端が元の場所に残る。
		// 右向きは板の向きで変わるので、「左へ」はワールドの X ではなく、板の右向きのベクトルを使って表す
		const float shrunkLength = m_fullWidth * (1.0f - m_ratio);
		const Vec3 center = m_gaugeCenter - right * (shrunkLength / 2.0f);
		// カメラ側(板の表の向き。視線の反対)へ、frontOffset だけ出す。背景の板と同じ面に重ねると、どちらが手前か深度の誤差で決まり、ちらつく
		m_transform->SetPosition(center + normal * m_frontOffset);
	}

}
// end namespace basecross
