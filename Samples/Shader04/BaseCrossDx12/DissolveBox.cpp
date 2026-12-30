/*!
@file DissolveBox.cpp
@brief 溶けて消える箱のオブジェクト 実体
*/

#include "stdafx.h"
#include "DissolveBox.h"
// 描画コンポーネントと、シェーダーごとの自由な欄の構造体
#include "PNTShaderDraw.h"
#include "ShaderUserData.h"
// テクスチャ・メッシュのキーと、シェーダーのファイル名
#include "ResourceKeys.h"
// 箱の大きさのいちばん長い辺を、std::max で求める
#include <algorithm>

namespace basecross
{
	// 溶けるのにかかる時間(秒)。進み具合が 0 から 1 になるまで。短いと一瞬で終わって、縁が光りながら消える様子が見えない。
	// 長いと、待つ間が長くなる(叩かれたとき、何も起きないように見える)。1.5 秒なら、ノイズの穴が広がる様子を目で追える
	constexpr float DissolveSeconds = 1.5f;
	// 縁で光る幅(ノイズの値の幅)。ノイズは値の順位を均してあるので、幅 0.08 は、表面の約 8% が縁として光る
	constexpr float EdgeWidth = 0.08f;
	// 縁の色(赤・緑・青・不透明度)。燃えるような橙
	const Col4 EdgeColor(1.0f, 0.45f, 0.1f, 1.0f);
	// しきい値がこの値に届いたら、当たりを止める(戻るときは、この値を下回ったら戻す)。ノイズの順位を均してあるので、しきい値 0.5 は、半分が消えた状態。
	// 半分も消えれば、騎士が通れる穴ができているので、見た目に合わせて通れるようにする
	constexpr float CollisionOffThreshold = 0.5f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	DissolveBox::DissolveBox(const std::shared_ptr<Stage>& stage, const Vec3& position, const Vec3& scale) :
		GameObjectEx(stage),
		m_startPosition(position),
		m_startScale(scale)
	{
	}

	// 初期化処理
	void DissolveBox::OnCreate()
	{
		// 影は描画コンポーネントが落とすので、ライブラリの Shadowmap を付ける SetupShadow は呼ばない
		SetupDraw();
		SetupTransform();
		SetupCollision();
		// 最初の状態を、描画コンポーネントに反映しておく
		ApplyDissolve();
	}

	// 更新処理
	void DissolveBox::OnUpdate(double delta)
	{
		// ボタンが押されたら、戻す
		if (m_input.IsRestoreTriggered())
		{
			Restore();
		}

		// 進み具合を動かす。経過時間(秒) ÷ 溶けるのにかかる時間(秒) = このフレームで進む割合
		const float progressStep = ToSeconds(delta) / DissolveSeconds;
		if (m_state == DissolveState::Dissolving)
		{
			m_progress += progressStep;
			if (m_progress >= 1.0f)
			{
				// 溶け切った。全部消えているので、描くのをやめる(影も描かない)。更新は続けるので、戻すボタンは効く
				m_progress = 1.0f;
				m_state = DissolveState::Gone;
				SetDrawActive(false);
			}
		}
		else if (m_state == DissolveState::Restoring)
		{
			m_progress -= progressStep;
			if (m_progress <= 0.0f)
			{
				m_progress = 0.0f;
				m_state = DissolveState::Solid;
			}
		}
		ApplyDissolve();
	}

	// 叩かれる物かどうかを返す。ふつうの箱のときだけ
	bool DissolveBox::CanBeHit() const
	{
		return m_state == DissolveState::Solid;
	}

	// 箱の真ん中の位置を返す。箱の原点は真ん中にある
	Vec3 DissolveBox::GetHitCenter() const
	{
		return GetPosition();
	}

	// STEP7: 表面までの距離は、大きさ(Transform の大きさ)の箱として求める
	float DissolveBox::GetSurfaceDistance(const Vec3& direction) const
	{
		return CalculateBoxSurfaceDistance(GetScale(), m_transform->GetQuaternion(), direction);
	}

	// 箱の大きさを表す半径を返す。大きさ(Transform の大きさ)の、いちばん長い辺の半分
	float DissolveBox::GetHitRadius() const
	{
		const Vec3 scale = GetScale();
		// Windows.h の max マクロに邪魔されないよう、std::max を括弧で包む
		return (std::max)({ scale.x, scale.y, scale.z }) / 2.0f;
	}

	// 叩かれたときの処理。溶け始める
	void DissolveBox::TakeHit(const Vec3& direction)
	{
		// ふつうの箱のときだけ始める(CanBeHit が false の箱は、剣の側が叩かない)。
		// 溶けている途中に、何度叩かれても、進み具合は変わらない
		if (m_state == DissolveState::Solid)
		{
			m_state = DissolveState::Dissolving;
		}
	}

	// 元の箱に戻す
	void DissolveBox::Restore()
	{
		// ふつうの箱は、戻すものが無い
		if (m_state == DissolveState::Solid)
		{
			return;
		}
		// 溶け切って描かなくなった箱も、戻り始める最初のフレームから描く(進み具合が 1 なので、最初は全部消えている)
		SetDrawActive(true);
		m_state = DissolveState::Restoring;
	}


	// 見た目(描画コンポーネント)を用意する
	void DissolveBox::SetupDraw()
	{
		// 自作のシェーダーで描く、汎用の描画コンポーネントを付けて、立方体のメッシュを指定する
		auto draw = AddComponent<PNTShaderDraw>();
		draw->SetBaseMesh(MeshKey::Cube);
		// 描くシェーダーを、.cso のファイル名で選ぶ。頂点シェーダーとピクセルシェーダーは、別々に渡す。
		// ファイル名は、ResourceKeys.h の ShaderFile の定数(media/Shaders の中の、ビルドでできた .cso)
		draw->SetCompiledVertexShader(ShaderFile::VSLit);
		// ピクセルシェーダーだけを、ノイズで消える PSDissolve に替える。頂点シェーダーは、VSLit をそのまま使い回す
		draw->SetCompiledPixelShader(ShaderFile::PSDissolve);
		// 画像を t0 に置く(壁の画像)
		draw->SetTexture(0, TextureKey::Wall);
		// ノイズの画像を t1 に置く(PSDissolve が読む)
		draw->SetTexture(1, TextureKey::Noise);
		// 他の物が落とした影が、この箱の表面にも映るようにする
		draw->SetOwnShadowActive(true);
		// 溶けた所の影も抜く影用のシェーダー(VSShadowUV・PSDissolveShadow)。
		// 影は、このあと描画コンポーネントが落とす(ライブラリの Shadowmap は付けない。付けると、溶けない影が二重に出る)。
		// 影のパスでも、見た目と同じ t1 のノイズと、同じしきい値(自由な欄)を使う。ノイズを読むには UV が要るので、UV も渡す VSShadowUV にする
		draw->SetCompiledShadowVertexShader(ShaderFile::VSShadowUV);
		draw->SetCompiledShadowPixelShader(ShaderFile::PSDissolveShadow);
	}

	// 位置・大きさを設定する
	void DissolveBox::SetupTransform()
	{
		// 土台の SetPosition と SetScale で設定する
		SetPosition(m_startPosition);
		SetScale(m_startScale);
	}

	// 物理のボディを用意する
	void DissolveBox::SetupCollision()
	{
		// 箱は動かない物なので、Static のボディにする。
		// シェイプは指定しない。指定しなければ、Transform の大きさと向きがそのまま箱のシェイプになる(ライブラリの Box と同じ)。
		// シェイプやボディの設定は、物理が最初に進む前(ここ)で済ませる
		AddComponent<PhysicsBody>(PhysicsBodyType::Static);
	}

	// 進み具合から、しきい値を求める。
	// 進み具合が 0 のとき、縁も含めて何も光らないよう、しきい値は 0 より EdgeWidth だけ低い所から始める
	// (しきい値が 0 だと、ノイズの値が 0 から EdgeWidth の画素が、始めから縁として光ってしまう)。
	// 進み具合が 1 のとき、縁も含めて全部消えるよう、1 より EdgeWidth だけ高い所で終える
	float DissolveBox::CalculateThreshold() const
	{
		return -EdgeWidth + m_progress * (1.0f + 2.0f * EdgeWidth);
	}

	// しきい値を描画コンポーネントへ渡す(当たりを止めるか戻すかも決める)
	void DissolveBox::ApplyDissolve()
	{
		const float threshold = CalculateThreshold();

		// シェーダーの自由な欄へ渡す。見た目(PSDissolve)と影(PSDissolveShadow)は、同じ値を読む
		DissolveUserData data;
		data.threshold = threshold;
		data.edgeWidth = EdgeWidth;
		data.edgeColor = EdgeColor;
		GetComponent<PNTShaderDraw>()->SetUserData(data);

		// しきい値が境目を超えている間は、当たりを止めて通り抜けられる。
		// 溶ける向きでも戻る向きでも同じ境目なので、戻るときは、半分を過ぎてから元の固い箱に戻る。
		// 毎フレーム同じ設定をし直さないよう、当たりが変わるときだけ SetCollisionActive を呼ぶ
		const bool shouldBeActive = threshold < CollisionOffThreshold;
		if (shouldBeActive != m_isCollisionActive)
		{
			SetCollisionActive(shouldBeActive);
		}
	}

	// 当たりを止める(false)か、戻す(true)。
	// トリガーにすると、押し返さなくなり、騎士が通り抜けられる。
	// 戻すとき(SetTrigger(false))は、固い箱に戻る
	void DissolveBox::SetCollisionActive(bool isActive)
	{
		m_isCollisionActive = isActive;
		GetComponent<PhysicsBody>()->SetTrigger(!isActive);
	}

}
// end namespace basecross
