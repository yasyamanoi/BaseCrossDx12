/*!
@file ImageSprite.cpp
@brief UI の画像(アトラスの1マス)を、画面にそのまま出す板(スプライト) 実体
*/

#include "stdafx.h"
#include "ImageSprite.h"
// アトラスのテクスチャのキー
#include "ResourceKeys.h"
// 頂点とインデックスを並べる std::vector を使う
#include <vector>

namespace basecross
{
	// 板の半分の大きさ。頂点は原点を中心にした 1 x 1 の板にして(-0.5 から 0.5)、実際の大きさは Transform の拡大で決める
	constexpr float HalfSize = 0.5f;
	// スプライトの Z の位置。スプライトは奥行きを使わない(Z は 0 から 1 に収められる)ので、0 にしておく
	constexpr float SpriteZ = 0.0f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	ImageSprite::ImageSprite(const std::shared_ptr<Stage>& stage, UiCell cell, const Vec2& position, float scale) :
		GameObject(stage),
		m_cell(cell),
		m_position(position),
		m_scale(scale)
	{
	}

	// 初期化処理
	void ImageSprite::OnCreate()
	{
		SetupDraw();
		SetupTransform();
	}

	// 更新処理
	void ImageSprite::OnUpdate(double delta)
	{

	}

	// 見た目(描画コンポーネント)を用意する
	void ImageSprite::SetupDraw()
	{
		// アトラスの中の、このマスの UV(画像の中の位置。0 から 1)を求める。
		// マスの番号を、列と行に直す(2 列なので、番号を 2 で割った余りが列、商が行)。
		// int どうしで割ると、小数点以下が切り捨てられて 1 / 2 が 0 になってしまう。float に直してから割る
		const int cellIndex = static_cast<int>(m_cell);
		const int column = cellIndex % UiAtlasColumns;
		const int row = cellIndex / UiAtlasColumns;
		const float leftU = static_cast<float>(column) / static_cast<float>(UiAtlasColumns);
		const float rightU = static_cast<float>(column + 1) / static_cast<float>(UiAtlasColumns);
		// v は、画像の上端が 0、下端が 1(位置の y とは逆で、下向きが正)
		const float topV = static_cast<float>(row) / static_cast<float>(UiAtlasRows);
		const float bottomV = static_cast<float>(row + 1) / static_cast<float>(UiAtlasRows);

		// 頂点の色は画像の色に掛けられる。白(1, 1, 1, 1)なら、画像の色のまま
		const Col4 white(1.0f, 1.0f, 1.0f, 1.0f);
		// 左上、右上、左下、右下の順
		std::vector<VertexPositionColorTexture> vertices =
		{
			VertexPositionColorTexture(Vec3(-HalfSize, HalfSize, 0.0f), white, Vec2(leftU, topV)),
			VertexPositionColorTexture(Vec3(HalfSize, HalfSize, 0.0f), white, Vec2(rightU, topV)),
			VertexPositionColorTexture(Vec3(-HalfSize, -HalfSize, 0.0f), white, Vec2(leftU, bottomV)),
			VertexPositionColorTexture(Vec3(HalfSize, -HalfSize, 0.0f), white, Vec2(rightU, bottomV)),
		};
		// 四角形は三角形2つ(0, 1, 2 と 1, 3, 2)で作る。時計回りに選んだ面が表になる
		std::vector<uint32_t> indices = { 0, 1, 2, 1, 3, 2 };

		const std::shared_ptr<SpPCTSpriteDraw> draw = AddComponent<SpPCTSpriteDraw>(vertices, indices);
		draw->SetBaseTexture(TextureKey::UiAtlas);
		// ロゴや文字の画像は、まわりが透明。透明を生かすため、半透明の物として描く(3D の物より後に描かれる)
		SetAlphaActive(true);
	}

	// 位置と大きさを設定する
	void ImageSprite::SetupTransform()
	{
		auto transform = GetComponent<Transform>();
		// 頂点は 1 x 1 の板なので、拡大の値がそのままピクセルの大きさになる(1 マスの大きさの scale 倍)。
		// 忘れると 1 x 1 ピクセルのままで、画面では見えない
		transform->SetScale(UiCellWidth * m_scale, UiCellHeight * m_scale, 1.0f);
		transform->SetPosition(m_position.x, m_position.y, SpriteZ);
	}

}
// end namespace basecross
