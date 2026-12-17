/*!
@file Board.cpp
@brief 板のオブジェクト 実体
*/

#include "stdafx.h"
#include "Board.h"
// STEP3: 描画コンポーネント(PNTShaderDraw)と、板のシェーダーに渡す値の構造体
#include "PNTShaderDraw.h"
#include "ShaderUserData.h"
// メッシュのキーと、シェーダーのファイル名
#include "ResourceKeys.h"
// 角度の折り返しに std::fmod を使う
#include <cmath>

namespace basecross
{
	// 板の当たりの厚み(m)。見た目の板は厚みの無い1枚の面だが、物理のシェイプは厚みの無い形にできないので、薄い箱にする。
	// 厚みは見た目に出ないので、見た目の板に近い薄さの 0.2m にした
	constexpr float CollisionThickness = 0.2f;

	// ボタンを押している間に板が回る速さ(度/秒)。1秒押し続けると、この角度だけ回る
	constexpr float TurnSpeedDegrees = 90.0f;
	// 角度を折り返す1周の大きさ(度)
	constexpr float FullTurnDegrees = 360.0f;

	// STEP3: 板の色(赤・緑・青・不透明度)
	const Col4 BoardColor(0.25f, 0.55f, 0.90f, 1.0f);
	// STEP3: 色が揺れる速さ(ラジアン/秒)。sin は 2π(約 6.28)ラジアンで1周するので、π なら2秒で1周する
	constexpr float ColorSpeed = XM_PI;
	// STEP3: しまの数。板の幅(u が 0 から 1)に、2色1組のしまがいくつ入るか(組)
	constexpr float StripeCount = 4.0f;
	// STEP3: しまが流れる速さ(組/秒)。1秒に、この組数ぶんだけ模様が進む
	constexpr float StripeSpeed = 0.5f;
	// STEP3: しまのもう1色(赤・緑・青・不透明度)
	const Col4 AccentColor(1.0f, 0.85f, 0.30f, 1.0f);
	// STEP3: 環境光の強さ(0 から 1)。光が全く当たらない面でも、この割合の明るさは残る。
	// この板だけの値で、ライブラリのライトの環境光(空と地面の2色)は使わない(Shader01 のときと同じ見た目にするため)
	constexpr float AmbientStrength = 0.25f;
	// STEP3: 波の高さ(板の一辺を 1 とした割合)。板は一辺 2.5m なので、0.05 なら、波の山と谷の差が片側で約 0.13m
	constexpr float WaveAmplitude = 0.05f;
	// STEP3: 波の細かさ(板の一辺あたりのラジアン)。2π(約 6.28)で波が1個。横は 1.5 個、縦は 0.5 個入る
	constexpr float WaveNumberX = XM_2PI * 1.5f;
	constexpr float WaveNumberY = XM_2PI * 0.5f;
	// STEP3: 波が進む速さ(ラジアン/秒)。2π の 0.6 倍なので、約 1.7 秒で波1個ぶん進む
	constexpr float WaveSpeed = XM_2PI * 0.6f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	Board::Board(const std::shared_ptr<Stage>& stage, const Vec3& position, float size) :
		GameObjectEx(stage),
		m_startPosition(position),
		m_size(size)
	{
	}

	// 初期化処理
	void Board::OnCreate()
	{
		SetupDraw();
		SetupTransform();
		SetupCollision();
	}

	// 更新処理
	void Board::OnUpdate(double delta)
	{
		// 回したい向き(-1、0、1) × 回る速さ(度/秒) × 経過時間(秒) = このフレームで回る角度(度)。
		// 回して光の当たり方を変えると、板の明るさが変わる様子を見られる
		const float turn = m_input.GetBoardTurn();
		if (turn == 0.0f)
		{
			return;
		}
		m_rotationYDegrees += turn * TurnSpeedDegrees * ToSeconds(delta);
		// 角度が大きくなりすぎないよう、1周ごとに折り返す。fmod は負の値(逆回転)でも使える
		m_rotationYDegrees = std::fmod(m_rotationYDegrees, FullTurnDegrees);

		// 度のまま渡せる(ラジアンへの変換は、土台の SetYawDegrees がする)
		SetYawDegrees(m_rotationYDegrees);
	}

	// 見た目(自作の描画コンポーネント)を用意する
	void Board::SetupDraw()
	{
		// STEP3: Shader01 では、板専用の描画コンポーネント(BoardDraw)を作っていた。
		// 今回は、シェーダーを .cso のファイル名で選べる汎用の描画コンポーネント(PNTShaderDraw)を付けて、描くメッシュとシェーダーを指定する。
		// メッシュは Scene が登録したもの(キーは ResourceKeys.h)。シェーダーのファイル名も ResourceKeys.h の ShaderFile の定数で、
		// 頂点シェーダー(VSBoard.cso)とピクセルシェーダー(PSBoard.cso)を、別々に渡す
		auto draw = AddComponent<PNTShaderDraw>();
		draw->SetBaseMesh(MeshKey::Board);
		draw->SetCompiledVertexShader(ShaderFile::VSBoard);
		draw->SetCompiledPixelShader(ShaderFile::PSBoard);
		// STEP3: 板は裏からも見えるようにする。既定(Back)では、裏を向いた面は描かれず、板を回り込むと消えて見える
		draw->SetCull(ShaderCull::None);

		// STEP3: 板専用の値を、自由な欄に渡す。値は変わらないので、1回渡せばよい(毎フレームの時間は、描画コンポーネントが共通の欄に入れる)
		BoardUserData data;
		data.baseColor = BoardColor;
		data.accentColor = AccentColor;
		data.colorSpeed = ColorSpeed;
		data.stripeCount = StripeCount;
		data.stripeSpeed = StripeSpeed;
		data.ambient = AmbientStrength;
		data.waveAmplitude = WaveAmplitude;
		data.waveNumberX = WaveNumberX;
		data.waveNumberY = WaveNumberY;
		data.waveSpeed = WaveSpeed;
		draw->SetUserData(data);

		// STEP5: 他の物が落とした影が、板の表面にも映るようにする
		draw->SetOwnShadowActive(true);

		// STEP8: 板は影を落とさない。板は薄い1枚で、波で形も変わるので、影は平らな板の形のままでは合わない。
		// 描画コンポーネントの既定は「影を落とす」なので、落とさないことを書く
		draw->SetCastShadow(false);
	}

	// 位置と大きさを設定する
	void Board::SetupTransform()
	{
		// 位置と大きさを設定する。板のメッシュは一辺 1m なので、倍率がそのまま板の一辺(m)になる。
		// 倍率は縦・横・奥行きとも同じにする。奥行きだけ違う倍率にすると、あとで法線(面の向き)を
		// 世界の向きに直すときに、傾きが狂うため
		SetPosition(m_startPosition);
		SetScale(Vec3(m_size, m_size, m_size));
	}

	// 物理のボディを用意する
	void Board::SetupCollision()
	{
		// 板は、騎士や樽が通り抜けられない壁にする。土台の A3 が物理で動いているので、A3 の Box と同じ PhysicsBody を付けて、ほかの物と同じ扱いにした。
		// 種類は、最初は動かない Static だった。
		// ボタンで板を回すようになったので、Kinematic に変えた。
		// Static のボディは、置いたあとに Transform を動かしても物理の側が追いかけないので、見た目だけ回って、当たりは最初の向きのまま残ってしまう。
		// A3 の Box が回る箱をやめたのも、この理由。Kinematic は、Transform に書いた向きへ物理が動かしてくれる。
		// Dynamic にすると物理が向きを決めるので、コードで回すと喧嘩する。
		// 回るのはボタンを押している間だけなので、回らない間は、Static と同じ動かない壁になる。
		// 実測(板のすぐ前に騎士を立たせて、十字キーの右を 1.5 秒押し続けた): 回る板が騎士を押して、騎士の位置が (4.50, 0.97) から (3.27, 1.02) まで動いた(騎士は板にめり込まず、押しのけられる)。
		// 波で見た目の板は前後に揺れるが、当たりの形は平らな薄い箱のまま変えない。
		// シェイプは、Transform の大きさ(倍率 m_size を縦・横・奥行きに掛けた立方体)にすると、奥行きまで m_size の厚い箱になってしまう。
		// 見た目は薄い面なので、SetShapeBox で、縦と横は板の大きさ、奥行きは薄い箱の大きさをメートルで指定する(Transform の倍率の影響は受けない)
		auto body = AddComponent<PhysicsBody>(PhysicsBodyType::Kinematic);
		body->SetShapeBox(Vec3(m_size, m_size, CollisionThickness));
	}

}
// end namespace basecross
