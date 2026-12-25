/*!
@file ArrowBoard.cpp
@brief 矢印の看板 実体
*/

#include "stdafx.h"
#include "ArrowBoard.h"
// メッシュとテクスチャのキー
#include "ResourceKeys.h"

namespace basecross
{
	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる
	ArrowBoard::ArrowBoard(const std::shared_ptr<Stage>& stage, const Vec3& position) :
		GameObjectEx(stage),
		m_startPosition(position)
	{
	}

	// 初期化処理
	void ArrowBoard::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
	}

	// 更新処理
	void ArrowBoard::OnUpdate(double delta)
	{
		// 看板は動かないので、毎フレームすることは無い
	}

	// STEP2: 影(シャドウマップ)を用意する
	void ArrowBoard::SetupShadow()
	{
		// 影の形は、頂点が作る四角形のまま。影の描き方は画像を読まないので、矢印の形の影にはならない。
		// また、影は、光の側を向いた表の面だけで作られる(SetDrawFace の指定は影に効かない)
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(MeshKey::ArrowBoard);
	}

	// 見た目(描画コンポーネント)を用意する
	void ArrowBoard::SetupDraw()
	{
		// STEP1: 箱や球と同じ描画コンポーネントに、自分で作ったメッシュを指定する
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(MeshKey::ArrowBoard);
		// STEP2: 矢印の画像を貼る。画像の透明な所が透けるように、半透明で描く
		draw->SetBaseTexture(TextureKey::Arrow);
		SetAlphaActive(true);
		// STEP2: 看板は裏からも見える物なので、両面を描く(DrawFace::Both。何も指定しないときと同じ)。
		// 裏から見ると、矢印は左右が逆になる(上を向いた矢印は左右対称なので、違いは分からない)。
		// 明るさは表と同じ。法線は「面がどちらを向いているか」を光の計算に教える値で、裏から見ても変わらないため
		draw->SetDrawFace(DrawFace::Both);
	}

	// 位置を設定する
	void ArrowBoard::SetupTransform()
	{
		SetPosition(m_startPosition);
	}

}
// end namespace basecross
