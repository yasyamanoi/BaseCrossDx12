/*!
@file SparkBoard.cpp
@brief 火花の粒1つぶんの見た目になる光の板 実体
*/

#include "stdafx.h"
#include "SparkBoard.h"
// テクスチャとメッシュのキー
#include "ResourceKeys.h"
// STEP1: カメラのほうへ向ける計算(弾と同じ関数を使う)
#include "Billboard.h"

namespace basecross
{
	// コンストラクタ
	SparkBoard::SparkBoard(const std::shared_ptr<Stage>& stage) :
		GameObject(stage)
	{
	}

	// 初期化処理
	void SparkBoard::OnCreate()
	{
		SetupDraw();
		SetupTransform();
		// 作った直後の板は、粒が飛んでくるまで使わない。隠して、更新も止めておく
		SetActive(false);
	}

	// 更新処理
	void SparkBoard::OnUpdate(double delta)
	{
		// 位置・大きさ・色は Show で渡されるので、板が自分ですることは無い
	}

	// STEP1: 板をカメラのほうへ向ける
	void SparkBoard::OnUpdate2(double delta)
	{
		// 向きの決め方は Bullet::OnUpdate2 と同じ(光の粒なので、上下も含めた全部の向き)。
		// 位置は、この回の更新で Show が渡した位置なので、「動き終わった位置」を基準に向きを決められる。
		// カメラの位置が1フレーム前になるずれ(最大でも数度)は、Bullet::OnUpdate2 に書いたとおり
		const Vec3 cameraPosition = GetStage()->GetCamera()->GetEye();
		m_rotationRadians = Billboard::CalculateRotationRadians(m_transform->GetPosition(), cameraPosition, m_rotationRadians);
		m_transform->SetRotation(m_rotationRadians);
	}

	// STEP1: 位置・大きさ・色を渡して、板を出す
	void SparkBoard::Show(const Vec3& position, float size, const Col4& color)
	{
		m_transform->SetPosition(position);
		// 板のメッシュは一辺 1m なので、一辺の長さをそのまま大きさ(倍率)にする
		m_transform->SetScale(Vec3(size, size, size));
		// 色は SetDiffuse で付ける。光を受けないコンポーネントなので、色がそのまま出る。
		// 4つ目(アルファ)は、加算では色に掛けられるので、渡す側で 1 にする
		m_draw->SetDiffuse(color);
		SetActive(true);
	}

	// 板を隠す
	void SparkBoard::Hide()
	{
		SetActive(false);
	}

	// STEP1: 見た目(描画コンポーネント)を用意する
	void SparkBoard::SetupDraw()
	{
		// 弾と同じ作り方の光の板: 頂点の色を持つ正方形の板のメッシュに光の画像を貼り、加算で描く。影は付けない。
		// 色の付け方、加算にする理由、SetAlphaActive(true) が要る理由は Bullet::SetupDraw に書いてあるので、ここでは繰り返さない。
		// (同じ設定が Bullet と2か所にある。直すときは両方を直す。まとめるやり方は応用編で扱う)
		m_draw = AddComponent<PCTStaticDraw>();
		m_draw->SetBaseMesh(MeshKey::ColorSquare);
		m_draw->SetBaseTexture(TextureKey::Point);
		m_draw->SetBlendAdditive(true);
		SetAlphaActive(true);
	}

	// Transform のコンポーネントを覚える
	void SparkBoard::SetupTransform()
	{
		// Transform は最初から付いているので、GetComponent で取り出してメンバ変数に覚える。大きさと位置は、Show で渡される
		m_transform = GetComponent<Transform>();
	}

	// 使用中か空きかを切り替える
	void SparkBoard::SetActive(bool isActive)
	{
		// SetUpdateActive は OnUpdate2 を、SetDrawActive は描画を止める。別々のフラグなので、両方そろえて切り替える。
		// 隠れている板まで毎フレーム向きを計算するのは無駄なので、更新も止める
		SetUpdateActive(isActive);
		SetDrawActive(isActive);
	}

}
// end namespace basecross
