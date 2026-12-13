/*!
@file Box.cpp
@brief 箱のオブジェクト 実体
*/

#include "stdafx.h"
#include "Box.h"
// テクスチャとメッシュのキー
#include "ResourceKeys.h"
// 角度の折り返しに std::fmod を使う
#include <cmath>

namespace basecross
{
	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	Box::Box(const std::shared_ptr<Stage>& stage, const std::wstring& textureKey, const Vec3& position, const Vec3& scale, float rotationYDegrees, float spinSpeedDegrees) :
		GameObject(stage),
		m_textureKey(textureKey),
		m_startPosition(position),
		m_startScale(scale),
		m_spinSpeedDegrees(spinSpeedDegrees),
		m_rotationYDegrees(rotationYDegrees)
	{
	}

	// 初期化処理
	void Box::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
		SetupCollision();
	}

	// 更新処理
	void Box::OnUpdate(double delta)
	{
		// 回らない箱は、毎フレーム向きを設定し直しても何も変わらないので何もしない
		// (0 を代入したものを 0 と比べるのは、計算誤差が混ざらないので問題ない)
		if (m_spinSpeedDegrees == 0.0f)
		{
			return;
		}

		// delta は前のフレームからの経過時間(単位は秒)。float に合わせて型変換する
		const float deltaSeconds = static_cast<float>(delta);
		// 1秒あたりの回転量 × 経過時間。FPS が違っても、1秒間に回る角度は同じになる
		m_rotationYDegrees += m_spinSpeedDegrees * deltaSeconds;

		// 角度が増え続けないよう、1周(360度)ごとに折り返す。fmod は負の値(逆回転)でも使える
		constexpr float FullTurnDegrees = 360.0f;
		m_rotationYDegrees = std::fmod(m_rotationYDegrees, FullTurnDegrees);

		ApplyRotation();
	}

	// 影(シャドウマップ)を用意する
	void Box::SetupShadow()
	{
		// この箱の影を作る。影の形に使うメッシュは、見た目と同じ立方体にする
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(MeshKey::Cube);
	}

	// 見た目(描画コンポーネント)を用意する
	void Box::SetupDraw()
	{
		// 描画コンポーネントを付けて、立方体のメッシュを指定する
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(MeshKey::Cube);
		// 模様(テクスチャ)を貼る。キーは、生成時に受け取って覚えておいたもの
		draw->SetBaseTexture(m_textureKey);
		// 他の箱や球が落とした影が、この箱の表面にも映るようにする
		draw->SetOwnShadowActive(true);
	}

	// 位置・大きさ・向きを設定する
	void Box::SetupTransform()
	{
		// STEP4: Transform は最初から付いているので、GetComponent で取り出してメンバ変数に覚える。ApplyRotation が使うので、呼ぶより前に覚える
		m_transform = GetComponent<Transform>();
		m_transform->SetPosition(m_startPosition);
		// 大きさと向きも設定する
		m_transform->SetScale(m_startScale);
		ApplyRotation();
	}

	// 衝突判定を用意する
	void Box::SetupCollision()
	{
		// 箱の形の衝突判定を付ける。形の大きさと向きは、Transform の大きさと向きがそのまま使われる
		auto collision = AddComponent<CollisionObb>();
		// 箱は動かない側なので Fixed(固定)にする。Fixed の箱は押されず、ぶつかった相手だけが押し戻される
		collision->SetFixed(true);
	}

	// 今の向きを Transform に設定する
	void Box::ApplyRotation()
	{
		// STEP4: 回る箱は毎フレーム呼ばれるので、GetComponent で探さず、覚えておいたコンポーネントを使う
		// SetRotation は角度をラジアンで受け取るので、度から変換する
		m_transform->SetRotation(Vec3(0.0f, XMConvertToRadians(m_rotationYDegrees), 0.0f));
	}

}
// end namespace basecross
