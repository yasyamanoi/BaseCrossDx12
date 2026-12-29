/*!
@file TubeEffect.cpp
@brief 筒の形のエフェクト 実体
*/

#include "stdafx.h"
#include "TubeEffect.h"
// STEP1: std::cos, std::sin を使う。STEP2: std::fmod も使う。STEP7: std::atan2 も使う
#include <cmath>
// STEP1: std::max を使う。STEP5: std::min も使う
#include <algorithm>
// STEP1: std::vector を使う
#include <vector>

namespace basecross
{
	// STEP7: このファイルの中だけで使う関数は、無名の名前空間に入れる
	namespace
	{
		// STEP7: 上向き(0, 1, 0)を、向き normal(長さ1)に合わせる回転を作る
		Quat MakeRotationFromUp(const Vec3& normal)
		{
			const Vec3 up(0.0f, 1.0f, 0.0f);
			// 外積は、2つの向きの両方に直角な向きを作る計算。これが回す軸になる。長さは、2つの向きの間の角度の sin
			Vec3 axis = bsmUtil::cross(up, normal);
			const float sinAngle = axis.length();
			// 内積は、2つの向きがどれだけ同じ方を向くかの数。長さ1どうしなら、間の角度の cos(同じ向きで 1、直角で 0、反対で -1)
			const float cosAngle = bsmUtil::dot(up, normal);

			// クォータニオン(Quat)は、回転を表す値。identity は「回さない」
			Quat rotation;
			rotation.identity();
			// 同じ向きか真反対のときは、外積がほぼ 0 になり、軸が決まらない
			if (sinAngle < 0.0001f)
			{
				// 真下を向く面では、横向きの軸(X 軸)まわりに半回転(π ラジアン)する。同じ向きなら、回さない
				if (cosAngle < 0.0f)
				{
					rotation.rotationAxis(Vec3(1.0f, 0.0f, 0.0f), XM_PI);
				}
				return rotation;
			}
			axis.normalize();
			// atan2 は、sin と cos から角度(ラジアン)を求める
			rotation.rotationAxis(axis, std::atan2(sinAngle, cosAngle));
			return rotation;
		}
	}

	// STEP1: コンストラクタ
	// STEP5: 動きが無いエフェクトは、始めから濃さ 1 で出る。動きがあるエフェクトは、0 から始めて、濃さも動きが決める
	TubeEffect::TubeEffect(const std::shared_ptr<Stage>& stage, const Vec3& position, const InitParams& params, const Vec3& normal) :
		GameObjectEx(stage),
		m_startPosition(position),
		m_params(params),
		m_normal(normal),
		m_strength(params.motion ? 0.0f : 1.0f)
	{
	}

	// 初期化処理
	void TubeEffect::OnCreate()
	{
		SetupDraw();
		// STEP1: メッシュは下の輪の中心が原点なので、受け取った点にそのまま置ける
		SetPosition(m_startPosition);
		// STEP7: 筒の軸(上向き)を、受け取った向きに合わせて回す。大きさは回す前の筒に掛かるので、壁でも半径と高さの意味は変わらない
		m_transform->SetQuaternion(MakeRotationFromUp(m_normal));
		ApplyColor();
	}

	// 更新処理
	void TubeEffect::OnUpdate(double delta)
	{
		// STEP2: 模様は、ほかの物の状態を見ずに経過時間だけで流れるので、ここで流す
		FlowPattern(ToSeconds(delta));
	}

	// STEP5: 更新後の処理。
	// 騎士は OnUpdate で動く(Start で最初の位置に戻るのも、その中)。その前に位置を読むと、1フレーム遅れて付いていく
	void TubeEffect::OnUpdate2(double delta)
	{
		const float deltaSeconds = ToSeconds(delta);
		// STEP6: 出てからの時間を足す
		m_ageSeconds += deltaSeconds;
		// STEP5: 描くことにしてから動きを呼ぶ。動きは、SetDrawActive(false) で、このフレームだけ描かないようにできる
		SetDrawActive(true);
		if (m_params.motion)
		{
			// 動きの中で Destroy を呼んでも、ステージの一覧から外れるのは次のフレームの初めなので、この後の処理はそのまま続けられる
			m_params.motion(*this, deltaSeconds);
		}
		ApplyColor();
	}

	// STEP8: 全体に掛ける色を覚える
	void TubeEffect::SetColor(const Vec3& color)
	{
		m_color = color;
	}

	// STEP6: 濃さを決める
	void TubeEffect::SetStrength(float strength)
	{
		m_strength = strength;
	}

	// STEP5: 濃さを近づける
	void TubeEffect::FadeStrength(bool visible, float deltaSeconds, float fadeSeconds)
	{
		// 経過時間で変える量を決めるので、フレームの間隔が違っても、かかる秒数は同じになる
		const float change = deltaSeconds / fadeSeconds;
		// (std::min) とかっこで囲むのは、Windows のヘッダにある min という名前のマクロに置き換えられないようにするため
		m_strength = visible ? (std::min)(m_strength + change, 1.0f) : (std::max)(m_strength - change, 0.0f);
	}

	// STEP6: 出てからの秒数を返す
	float TubeEffect::GetAgeSeconds() const
	{
		return m_ageSeconds;
	}

	// STEP1: 筒のメッシュを作る。上の輪と下の輪の頂点を1組ずつ周に沿って置き、隣の組との間を2枚の三角形で結ぶ
	std::shared_ptr<BaseMesh> TubeEffect::CreateMesh() const
	{
		// 3 より少ないと面ができないので、3 にする
		const int sides = (std::max)(m_params.sides, 3);
		const XMFLOAT4 topColor(m_params.topColor.x, m_params.topColor.y, m_params.topColor.z, m_params.topColor.w);
		const XMFLOAT4 bottomColor(m_params.bottomColor.x, m_params.bottomColor.y, m_params.bottomColor.z, m_params.bottomColor.w);

		std::vector<VertexPositionColorTexture> vertices;
		// STEP2: 分割数より1組多く置く。最後の組は、最初の組と同じ場所で、U だけが違う。
		// 共有すると、最後の1区間の U が終わりの値から 0 へもどり、そこに画像全体が逆向きに詰まって貼られる
		for (int column = 0; column <= sides; ++column)
		{
			// 1周(2π ラジアン)を分割数で割った角度ずつ進める。輪は水平(XZ 平面)に置くので、sin は Z に使う。
			// STEP2: 最後の組は % で 0 にもどして、最初の組とまったく同じ位置にする
			const float angle = XM_2PI * static_cast<float>(column % sides) / static_cast<float>(sides);
			const float cosAngle = std::cos(angle);
			const float sinAngle = std::sin(angle);
			// STEP2: 画像は左上が (0, 0)。上の輪の V を 0 にすると、画像の上下がそのままになる
			const float u = m_params.textureLoops.x * static_cast<float>(column) / static_cast<float>(sides);
			// 偶数番が上の輪、奇数番が下の輪
			vertices.push_back(VertexPositionColorTexture(
				XMFLOAT3(m_params.topRadius * cosAngle, m_params.height, m_params.topRadius * sinAngle), topColor, XMFLOAT2(u, 0.0f)));
			vertices.push_back(VertexPositionColorTexture(
				XMFLOAT3(m_params.bottomRadius * cosAngle, 0.0f, m_params.bottomRadius * sinAngle), bottomColor, XMFLOAT2(u, m_params.textureLoops.y)));
		}

		std::vector<uint32_t> indices;
		for (uint32_t column = 0; column < static_cast<uint32_t>(sides); ++column)
		{
			const uint32_t top = column * 2;
			const uint32_t bottom = top + 1;
			const uint32_t nextTop = top + 2;
			const uint32_t nextBottom = top + 3;
			// 外から見て時計回りの2枚
			indices.insert(indices.end(), { bottom, top, nextTop, bottom, nextTop, nextBottom });
		}

		// 動かないメッシュ(CreateBaseMesh)を作るにはコマンドリストが要り、ゲームの途中やステージを作るときには使えない。
		// 動的なメッシュはコマンドリストが要らないので、これを使う。中身を入れるのは、作るときの1回だけ
		return BaseMesh::CreateDynamicMesh<VertexPositionColorTexture>(vertices.size(), indices.size(), vertices, indices);
	}

	// STEP1: 見た目を用意する
	void TubeEffect::SetupDraw()
	{
		// エフェクトは物ではないので、光の影響を受けず、影を落とさない描画コンポーネントを使う。物理のボディも付けないので、通り抜けられる。
		// PCTStaticDraw は、何も指定しなければ三角形の両面を描くので、筒の内側も見える
		m_mesh = CreateMesh();
		auto draw = AddComponent<PCTStaticDraw>();
		draw->SetBaseMesh(m_mesh);
		// STEP2: 模様を貼る。画像の色は、頂点の色に掛け合わされる。キーが空なら貼らず、頂点の色だけで描く
		if (!m_params.textureKey.empty())
		{
			draw->SetBaseTexture(m_params.textureKey);
		}
		// UV が 0 から 1 の外になっても、画像を繰り返して貼る。指定しないと、端の画素の色が伸びる
		draw->SetTextureWrapEnabled(true);
		// STEP3: 加算で描く。「色 × 透明度」を後ろの色に足すので、重なるほど明るくなる。画像の黒い所は何も足さない
		draw->SetBlendAdditive(true);
		// STEP3: 半透明の物は、不透明な物を全部描いた後に描かれる。加算でも true にする。
		// false だと不透明な物と同じ順番で描かれ、後から描かれた物が、奥にあってもエフェクトの上に重なる(エフェクトは奥行きを書き込まないため)
		SetAlphaActive(true);
	}

	// STEP2: 模様を流す。正の値を足すと、模様は U や V の小さいほうへ動いて見える(y が正なら、下の輪から上の輪へ)
	void TubeEffect::FlowPattern(float deltaSeconds)
	{
		// 画像は繰り返して貼っているので、1 増えると同じ見た目にもどる。そこで、1 を超えた分だけを残し、値が大きくなり続けないようにする
		m_scroll.x = std::fmod(m_scroll.x + m_params.flowSpeed.x * deltaSeconds, 1.0f);
		m_scroll.y = std::fmod(m_scroll.y + m_params.flowSpeed.y * deltaSeconds, 1.0f);
		GetComponent<PCTStaticDraw>()->SetUVOffset(m_scroll);
	}

	// STEP5: 色と濃さを渡す
	void TubeEffect::ApplyColor()
	{
		GetComponent<PCTStaticDraw>()->SetDiffuse(Col4(m_color.x, m_color.y, m_color.z, m_strength));
		if (m_strength <= 0.0f)
		{
			SetDrawActive(false);
		}
	}

}
// end namespace basecross
