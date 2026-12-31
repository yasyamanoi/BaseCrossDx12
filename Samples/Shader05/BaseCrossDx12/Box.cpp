/*!
@file Box.cpp
@brief 箱のオブジェクト 実体
*/

#include "stdafx.h"
#include "Box.h"
// テクスチャとメッシュのキー
#include "ResourceKeys.h"
// STEP5: 動かない箱は、自分で選んだシェーダーで描く
#include "PNTShaderDraw.h"

namespace basecross
{
	// 剣で叩かれたとき、箱に飛ばす速さ(m/秒)。横向き(叩いた側から箱へ)と、上向きに分ける。
	// 力積(N*s)は、この速さに箱の重さを掛けて決める。力積を固定にすると、箱の重さを変えたときに、飛び方まで変わってしまう。
	// 樽(Barrel)は、重さ 15kg に合わせて力積を 80・45 と決めたので、速さにすると、横が約 5.3、上が 3.0。箱も同じ速さにして、同じ振りで、樽と箱が同じように飛ぶようにした(上は横の約 0.56 倍)。
	// 実測(m_wallhit: 重さ 10kg の箱を 14 列 × 6 段に積んだ壁を、剣で1回振る。振り始めから 70 フレーム後に、動いた箱の数 / 高さ 1.9m 以上にある箱の数(最初は 28) / 箱が飛んだ最も奥の z(m。床の端は 7)):
	// 横 3・上 2 では 36 / 25 / 6.4、横 5.3・上 3(これ)では 52 / 24 / 8.6、横 8・上 4 では 50 / 19 / 10.8、横 12・上 5 では 64 / 16 / 14.0。
	// 速いほど崩れるが、箱がばらばらに遠くまで飛ぶ。樽と同じ速さで、壁が崩れて上の段の箱が落ちたので、これにした
	constexpr float LaunchSpeedHorizontal = 5.3f;
	constexpr float LaunchSpeedUpward = 3.0f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	Box::Box(const std::shared_ptr<Stage>& stage, const std::wstring& textureKey, const Vec3& position, const Vec3& scale, float rotationYDegrees, PhysicsBodyType bodyType, float mass) :
		GameObjectEx(stage),
		m_textureKey(textureKey),
		m_startPosition(position),
		m_startScale(scale),
		m_startRotationYDegrees(rotationYDegrees),
		m_bodyType(bodyType),
		m_mass(mass)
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
		// 箱は、自分では動かない。Static の箱は動かず、Dynamic の箱は、物理が位置と向きを Transform に書き戻す。
		// 純粋仮想関数なので、中身が空でも書く必要がある
	}

	// 叩かれる物かどうかを返す。物理で動く(Dynamic の)箱だけ
	bool Box::CanBeHit() const
	{
		return m_bodyType == PhysicsBodyType::Dynamic;
	}

	// 箱の真ん中の位置を返す。箱の原点は真ん中にある(樽と違い、ずらさなくてよい)
	Vec3 Box::GetHitCenter() const
	{
		return GetPosition();
	}

	// 表面までの距離は、大きさ(Transform の大きさ)の箱として求める
	float Box::GetSurfaceDistance(const Vec3& direction) const
	{
		return CalculateBoxSurfaceDistance(GetScale(), m_transform->GetQuaternion(), direction);
	}

	// 箱の大きさを表す半径を返す。大きさ(Transform の大きさ)の、いちばん長い辺の半分
	float Box::GetHitRadius() const
	{
		const Vec3 scale = GetScale();
		float longest = scale.x;
		if (scale.y > longest)
		{
			longest = scale.y;
		}
		if (scale.z > longest)
		{
			longest = scale.z;
		}
		return longest / 2.0f;
	}

	// 叩かれたときの処理。箱は壊さず、力積を1度だけ加えて飛ばす
	void Box::TakeHit(const Vec3& direction)
	{
		// 叩いた側から離れる向き(横)に、少し上向きを足す。樽(Barrel::TakeHit)と同じ向きの決め方で、
		// 力積 = 速さ × 重さ。重さは、決めたとき(コンストラクタ)の値でなく、ボディに聞く(省略したときは、大きさから決まった値になっている)
		const auto body = GetComponent<PhysicsBody>();
		const Vec3 speed = direction * LaunchSpeedHorizontal + Vec3(0.0f, LaunchSpeedUpward, 0.0f);
		body->AddImpulse(speed * body->GetMass());
	}

	// 影(シャドウマップ)を用意する
	void Box::SetupShadow()
	{
		// この箱の影を作る。影の形に使うメッシュは、見た目と同じ立方体にする
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(MeshKey::Cube);
	}

	// 見た目(描画コンポーネント)を用意する。
	// STEP5: 箱の種類で、描画コンポーネントを選ぶ。跡はワールドの位置に付くので、動く箱に付けると、箱が動いたあとに跡だけが残る。
	// そこで、跡を重ねるシェーダーを使えるコンポーネント(PNTShaderDraw)は動かない箱だけにして、動く箱は、ライブラリの PNTStaticDraw のままにする。
	// 違うのはここだけなので、クラスは分けない
	void Box::SetupDraw()
	{
		if (IsStatic())
		{
			auto draw = AddComponent<PNTShaderDraw>();
			draw->SetBaseMesh(MeshKey::Cube);
			// ここでは PNTStaticDraw と同じ見た目になるシェーダーを選んでおく。跡を重ねるシェーダーには、SurfaceOverlay が差し替える
			draw->SetCompiledVertexShader(ShaderFile::VSLit);
			draw->SetCompiledPixelShader(ShaderFile::PSLit);
			draw->SetTexture(0, m_textureKey);
			draw->SetOwnShadowActive(true);
			// 影は、今までどおりライブラリの Shadowmap が落とす(SetupShadow)。二重に描かないよう、こちらでは落とさない
			draw->SetCastShadow(false);
		}
		else
		{
			// 描画コンポーネントを付けて、立方体のメッシュを指定する
			auto draw = AddComponent<PNTStaticDraw>();
			draw->SetBaseMesh(MeshKey::Cube);
			// 模様(テクスチャ)を貼る。キーは、生成時に受け取って覚えておいたもの
			draw->SetBaseTexture(m_textureKey);
			// 他の箱や球が落とした影が、この箱の表面にも映るようにする
			draw->SetOwnShadowActive(true);
		}
	}

	// 位置・大きさ・向きを設定する
	void Box::SetupTransform()
	{
		// 土台の SetPosition と SetScale で設定する
		SetPosition(m_startPosition);
		// 大きさと向きも設定する。度のまま渡せる(ラジアンへの変換は、土台の SetYawDegrees がする)
		SetScale(m_startScale);
		SetYawDegrees(m_startRotationYDegrees);
	}

	// 物理のボディを用意する
	void Box::SetupCollision()
	{
		// ボディの種類は、作る側(GameStage)が決めて渡す。箱のシェイプは、どの種類でも同じ「Transform の大きさの直方体」なので、
		// 箱が持つのは種類だけにして、Static の箱と Dynamic の箱を別のクラスに分けない(コンストラクタの引数を1つ足すだけで済む)。
		// シェイプは指定しない。指定しなければ、Transform の大きさと向きがそのまま箱のシェイプになる。
		// シェイプやボディの設定は、物理が最初に進む前(ここ)で済ませる。あとから変えると、ボディが作り直されて速さが 0 に戻る。
		// 回る速さの引数をやめた理由: Static のボディは、置いたあとに Transform を動かしても物理の側が追いかけない。
		// 回すなら Kinematic にする必要があり、Dynamic の箱は物理が向きを決めるので、コードで回すと物理と喧嘩する。
		// 今の箱はどれも回らず、回る箱を足す予定も無いので、回るコードごと外した
		auto body = AddComponent<PhysicsBody>(m_bodyType);
		// 重さを決める(Dynamic のときだけ。0 のままなら、大きさから決まる)
		if (m_bodyType == PhysicsBodyType::Dynamic && m_mass > 0.0f)
		{
			body->SetMass(m_mass);
		}

		// 物理で動く(Dynamic の)箱には、落ちたら片付ける物の印(タグ)を付ける。
		// 動かない箱(Static。床・階段など)は、落ちることが無いので付けない
		if (m_bodyType == PhysicsBodyType::Dynamic)
		{
			AddTag(TagKey::RemoveOnFall);
		}
	}

}
// end namespace basecross
