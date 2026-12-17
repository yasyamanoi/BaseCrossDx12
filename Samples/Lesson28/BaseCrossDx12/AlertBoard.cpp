/*!
@file AlertBoard.cpp
@brief 敵が騎士を追っているとき、頭上に出す「!」の板 実体
*/

#include "stdafx.h"
#include "AlertBoard.h"
// テクスチャとメッシュのキー
#include "ResourceKeys.h"
// カメラの視線の反対へ向ける計算(体力ゲージと同じ関数を使う)
#include "Billboard.h"

namespace basecross
{
	// 板の一辺の長さ(m)。板のメッシュは一辺 1m なので、この値がそのまま大きさ(倍率)になる。
	// 敵の身長(2.17m)の約 3 分の 1。遠くからでも見えて、頭を隠しすぎない大きさにした
	constexpr float BoardSize = 0.7f;

	// 板の厚み方向(Z)の拡大。板は平らなので何でもよいが、0 にすると行列がつぶれるので 1 にしておく
	constexpr float BoardDepthScale = 1.0f;

	// コンストラクタ
	AlertBoard::AlertBoard(const std::shared_ptr<Stage>& stage) :
		GameObject(stage)
	{
	}

	// 初期化処理
	void AlertBoard::OnCreate()
	{
		SetupDraw();
		SetupTransform();
		// 作った直後の板は、敵が追い始めるまで使わない。隠して、更新も止めておく
		SetActive(false);
	}

	// 更新処理
	void AlertBoard::OnUpdate(double delta)
	{
		// 位置は Show で渡されるので、板が自分ですることは無い
	}

	// 板をカメラの視線の反対へ向ける
	void AlertBoard::OnUpdate2(double delta)
	{
		// 向きを決めるのが OnUpdate2 の理由は Bullet::OnUpdate2 に書いた(カメラの更新は、このあと)。
		// 立っている敵の頭上の板なので、縦軸(Y 軸まわり)だけ回す。上下には倒さない。
		// 向きは体力ゲージと同じく、カメラの視線の反対で決める(どの敵の板も同じ角度になり、ゲージと平行にそろう)
		const std::shared_ptr<Camera> camera = GetStage()->GetCamera();
		m_yawRadians = Billboard::CalculateViewYawRadians(camera->GetEye(), camera->GetAt(), m_yawRadians);
		m_transform->SetRotation(0.0f, m_yawRadians, 0.0f);
	}

	// 板を出す
	void AlertBoard::Show(const Vec3& position)
	{
		m_transform->SetPosition(position);
		SetActive(true);
	}

	// 板を隠す
	void AlertBoard::Hide()
	{
		SetActive(false);
	}

	// 見た目(描画コンポーネント)を用意する
	void AlertBoard::SetupDraw()
	{
		// 頂点の色が白の正方形の板のメッシュに、「!」の画像を貼る。
		// 光を受けないコンポーネントなので、色は何も付けなくても、画像の色がそのまま出る(画像のアルファ(「!」の外は 0)もそのまま効く)
		const std::shared_ptr<PCTStaticDraw> draw = AddComponent<PCTStaticDraw>();
		draw->SetBaseMesh(MeshKey::ColorSquare);
		draw->SetBaseTexture(TextureKey::Alert);
		// 画像のまわりは透明なので、半透明の物として、不透明な物を描いたあとに描く(ImageSprite と同じ)
		SetAlphaActive(true);
	}

	// 大きさを決めて、Transform のコンポーネントを覚える
	void AlertBoard::SetupTransform()
	{
		// Transform は最初から付いているので、GetComponent で取り出してメンバ変数に覚える。位置は、Show で渡される
		m_transform = GetComponent<Transform>();
		m_transform->SetScale(BoardSize, BoardSize, BoardDepthScale);
	}

	// 使用中か隠れているかを切り替える
	void AlertBoard::SetActive(bool isActive)
	{
		// SetUpdateActive は OnUpdate2 を、SetDrawActive は描画を止める。別々のフラグなので、両方そろえて切り替える。
		// 隠れている板の向きを毎フレーム計算するのは無駄なので、更新も止める
		SetUpdateActive(isActive);
		SetDrawActive(isActive);
	}

}
// end namespace basecross
