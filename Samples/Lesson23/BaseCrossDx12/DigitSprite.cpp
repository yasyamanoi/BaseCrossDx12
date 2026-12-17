/*!
@file DigitSprite.cpp
@brief 数字1文字を画面に出す板(スプライト) 実体
*/

#include "stdafx.h"
#include "DigitSprite.h"
// テクスチャのキー
#include "ResourceKeys.h"
// 頂点とインデックスを並べる std::vector を使う
#include <vector>
// 数字の範囲を確かめる assert を使う
#include <cassert>

namespace basecross
{
	// number.png に並んでいる数字の種類(0 から 9 の 10 種類)。画像を 10 等分して、1文字ぶんの UV を求めるのに使う
	constexpr int DigitKinds = 10;
	// 板の半分の大きさ。頂点は原点を中心にした 1 x 1 の板にして(-0.5 から 0.5)、実際の大きさは Transform の拡大で決める
	constexpr float HalfSize = 0.5f;
	// スプライトの Z の位置。スプライトは奥行きを使わない(Z は 0 から 1 に収められる)ので、0 にしておく
	constexpr float SpriteZ = 0.0f;
	// 最初に貼る数字
	constexpr int InitialDigit = 0;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	DigitSprite::DigitSprite(const std::shared_ptr<Stage>& stage, const Vec2& position, float height) :
		GameObject(stage),
		m_position(position),
		m_height(height)
	{
	}

	// 初期化処理
	void DigitSprite::OnCreate()
	{
		SetupDraw();
		SetupTransform();
	}

	// 更新処理
	void DigitSprite::OnUpdate(double delta)
	{

	}

	// 表示する数字を変える
	void DigitSprite::SetDigit(int digit)
	{
		// 0 から 9 以外が来るのは、呼ぶ側の間違い。画像の外の UV を指してしまうので、Debug のときは止めて気づかせる。
		// (Release では assert は何もしない。NumberDisplay は、% 10 で必ず 0 から 9 にして渡す)
		assert(digit >= 0 && digit < DigitKinds);

		// 頂点の数は、作ったときと同じでなければならない(違うと例外になる)。CreateVertices は、いつも4つ作る
		m_draw->SetVertices(CreateVertices(digit));
	}

	// 課題3: 数字の色を変える
	void DigitSprite::SetColor(const Col4& color)
	{
		// ディフューズの色が、画像の色に掛けられる。白なら画像のまま、赤みの強い色なら、黄色い数字が赤みを帯びる
		m_draw->SetDiffuse(color);
	}

	// 見た目(描画コンポーネント)を用意する
	void DigitSprite::SetupDraw()
	{
		// 頂点は、数字を変えるときと同じ関数で作る。インデックスは、頂点を3つずつ選んで三角形を作る番号。
		// 四角形は三角形2つ(0, 1, 2 と 1, 3, 2)で作る。時計回りに選んだ面が表になる(反時計回りだと裏面とみなされて描かれない)
		std::vector<VertexPositionColorTexture> vertices = CreateVertices(InitialDigit);
		std::vector<uint32_t> indices = { 0, 1, 2, 1, 3, 2 };

		// 頂点とインデックスを渡して、スプライトの描画コンポーネントを付ける。貼る画像は、Scene に登録した数字の画像
		// 付けたコンポーネントはメンバ変数に覚える(SetDigit で使う)
		m_draw = AddComponent<SpPCTSpriteDraw>(vertices, indices);
		m_draw->SetBaseTexture(TextureKey::Number);
		// 数字の画像は、文字のまわりが透明。透明を生かすため、半透明の物として描く(3D の物より後に描かれる)
		SetAlphaActive(true);
	}

	// 位置と大きさを設定する
	void DigitSprite::SetupTransform()
	{
		auto transform = GetComponent<Transform>();
		// 頂点は 1 x 1 の板なので、拡大の値がそのままピクセルの大きさになる。
		// 忘れると 1 x 1 ピクセルのままで、画面では見えない
		transform->SetScale(m_height * DigitWidthPerHeight, m_height, 1.0f);
		transform->SetPosition(m_position.x, m_position.y, SpriteZ);
	}

	// digit の数字だけが貼られる、4つの頂点を作る
	std::vector<VertexPositionColorTexture> DigitSprite::CreateVertices(int digit) const
	{
		// 画像を DigitKinds 等分したうちの、digit 番目の左端と右端の u(0 から 1)。
		// int どうしで割ると、小数点以下が切り捨てられて 1 / 10 が 0 になってしまう。float に直してから割る
		const float leftU = static_cast<float>(digit) / static_cast<float>(DigitKinds);
		const float rightU = static_cast<float>(digit + 1) / static_cast<float>(DigitKinds);
		// v は、画像の上端が 0、下端が 1(位置の y とは逆で、下向きが正)。数字は画像の高さいっぱいに描いてあるので、いつも 0 から 1
		constexpr float TopV = 0.0f;
		constexpr float BottomV = 1.0f;

		// 頂点の色は画像の色に掛けられる。白(1, 1, 1, 1)なら、画像の色のまま
		const Col4 white(1.0f, 1.0f, 1.0f, 1.0f);
		// 左上、右上、左下、右下の順(インデックスの番号と対応する)
		return
		{
			VertexPositionColorTexture(Vec3(-HalfSize, HalfSize, 0.0f), white, Vec2(leftU, TopV)),
			VertexPositionColorTexture(Vec3(HalfSize, HalfSize, 0.0f), white, Vec2(rightU, TopV)),
			VertexPositionColorTexture(Vec3(-HalfSize, -HalfSize, 0.0f), white, Vec2(leftU, BottomV)),
			VertexPositionColorTexture(Vec3(HalfSize, -HalfSize, 0.0f), white, Vec2(rightU, BottomV)),
		};
	}

}
// end namespace basecross
