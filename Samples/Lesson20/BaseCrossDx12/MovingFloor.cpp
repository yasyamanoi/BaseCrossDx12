/*!
@file MovingFloor.cpp
@brief 2つの端のあいだを往復する動く床 実体
*/

#include "stdafx.h"
#include "MovingFloor.h"
// テクスチャとメッシュのキー
#include "ResourceKeys.h"
// 補間の関数
#include "Interpolation.h"
// 経過時間の折り返しに std::fmod を、割合を 1 までに収めるのに std::min を使う
#include <cmath>
#include <algorithm>

namespace basecross
{
	// 片道で、動いている時間(秒)。端から端まで、この時間でなめらかに動く
	constexpr float MoveSeconds = 4.0f;
	// 端に着いたあと、止まっている時間(秒)。端で止まらずに往復し続けると、乗れる時間が短すぎるので、止める
	constexpr float PauseSeconds = 1.0f;
	// 片道ぶん(動く + 止まる)の秒数(秒)
	constexpr float LegSeconds = MoveSeconds + PauseSeconds;
	// 往復1回(行って、帰ってくる)にかかる秒数(秒)
	constexpr float CycleSeconds = LegSeconds * 2.0f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	MovingFloor::MovingFloor(const std::shared_ptr<Stage>& stage, const Vec3& startPosition, const Vec3& endPosition, const Vec3& size) :
		GameObject(stage),
		m_startPosition(startPosition),
		m_endPosition(endPosition),
		m_size(size)
	{
	}

	// 初期化処理
	void MovingFloor::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
		SetupCollision();
	}

	// 更新処理
	void MovingFloor::OnUpdate(double delta)
	{
		// 経過時間を進めて、往復のどこにいるかを求め、位置を決める。
		// 「前の位置に速さを足す」のではなく、経過時間から位置を直接求める(第12回の、時刻から位置を決める考え方と同じ)。
		// フレームごとの誤差が積み重ならないので、何往復しても、同じ場所を同じように往復する。
		// 経過時間は、往復1回ぶんで折り返す。増え続けると、float の細かい数が足りなくなり、動きが粗くなるため
		const float deltaSeconds = static_cast<float>(delta);
		m_elapsedSeconds = std::fmod(m_elapsedSeconds + deltaSeconds, CycleSeconds);

		// STEP4: 毎フレーム呼ばれるので、GetComponent で探さず、覚えておいたコンポーネントを使う
		const Vec3 previousPosition = m_transform->GetPosition();
		const Vec3 position = Interpolation::Lerp(m_startPosition, m_endPosition, CalculateRatio());
		// SetPosition は1フレームに1回だけ呼ぶ。フレームの最初の位置と、ここで決めた位置の差が、そのフレームでの床の速さになり、衝突判定が使う
		m_transform->SetPosition(position);
		// このフレームに動いた量を覚える。乗っている物が、あとでこれを読んで、一緒に動く
		m_movement = position - previousPosition;
	}

	// 前のフレームから、このフレームまでに動いた量を返す
	Vec3 MovingFloor::GetMovement() const
	{
		return m_movement;
	}

	// 影(シャドウマップ)を用意する
	void MovingFloor::SetupShadow()
	{
		// この床の影を作る。影の形に使うメッシュは、見た目と同じ立方体にする
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(MeshKey::Cube);
	}

	// 見た目(描画コンポーネント)を用意する
	void MovingFloor::SetupDraw()
	{
		// 描画コンポーネントを付けて、立方体のメッシュと、床と同じ模様を指定する
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(MeshKey::Cube);
		draw->SetBaseTexture(TextureKey::Floor);
		// 他の箱や球が落とした影が、この床の表面にも映るようにする
		draw->SetOwnShadowActive(true);
	}

	// 位置と大きさを設定する
	void MovingFloor::SetupTransform()
	{
		// STEP4: Transform は最初から付いているので、GetComponent で取り出してメンバ変数に覚える
		m_transform = GetComponent<Transform>();
		m_transform->SetPosition(m_startPosition);
		m_transform->SetScale(m_size);
	}

	// 衝突判定を用意する
	void MovingFloor::SetupCollision()
	{
		// 箱の形の衝突判定を付ける。床は、乗った騎士に押される物ではないので Fixed(固定)にする。
		// 位置は毎フレーム自分で変えるが、押し戻される側にはならず、ぶつかった相手だけが押し戻される
		auto collision = AddComponent<CollisionObb>();
		collision->SetFixed(true);
	}

	// 経過時間から、往復のどこにいるかの割合を求める
	float MovingFloor::CalculateRatio() const
	{
		// 往復1回のうち、どこにいるか。前半(0 から LegSeconds)は行き、後半は帰り
		const bool isReturning = m_elapsedSeconds >= LegSeconds;
		const float legElapsedSeconds = isReturning ? m_elapsedSeconds - LegSeconds : m_elapsedSeconds;

		// 動く時間(MoveSeconds)を使い切ったら、割合は 1 のまま変わらない。これが端で止まっている間。
		// std::min で 1 に収めるだけで、止まる処理になる
		const float moveRatio = std::min(1.0f, legElapsedSeconds / MoveSeconds);
		// 動き出しと止まるときをゆっくりにする
		const float easedRatio = Interpolation::EaseInOut(moveRatio);

		// 帰りは、行きの逆向きに進む
		return isReturning ? 1.0f - easedRatio : easedRatio;
	}

}
// end namespace basecross
