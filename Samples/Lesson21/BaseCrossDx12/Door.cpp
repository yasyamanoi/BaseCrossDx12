/*!
@file Door.cpp
@brief 近づくと開き、離れると閉じる扉 実体
*/

#include "stdafx.h"
#include "Door.h"
// テクスチャとメッシュのキー
#include "ResourceKeys.h"
// 補間の関数
#include "Interpolation.h"
// 床の厚さ(扉を床の下のどこまで沈めるかに使う)
#include "StageSettings.h"
// 開き具合を 0 から 1 に収める std::clamp を使う
#include <algorithm>
// STEP4: 音の音量
#include "SoundSettings.h"

namespace basecross
{
	// 扉が閉じきった状態から開ききるまで(開ききった状態から閉じきるまで)にかかる秒数
	constexpr float OpenSeconds = 0.7f;
	// 騎士が扉の中心からこの距離(m)より近づくと、扉が開く。水平(XZ平面)の距離で測る。
	// 高さまで入れて測ると、ジャンプしただけで距離が変わってしまうため。
	// 騎士はダッシュで 4 m/秒。ダッシュで走ってきても、扉に着くまでに開ききって、止まらずに通れる距離にした(実測: 扉に触れる前に開ききった)
	constexpr float OpenDistance = 4.0f;

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)。
	// 開いたときの位置は、閉じた位置から「扉の高さ + 床の厚さ」だけ下げる。こうすると、扉の上面が床の板の下面と同じ高さまで沈む。
	// 上面を床の上面と同じ高さまでしか沈めないと、騎士が扉の縁に触れて少し浮くことがあった(調査で確認)
	Door::Door(const std::shared_ptr<Stage>& stage, const Vec3& closedPosition, const Vec3& size) :
		GameObject(stage),
		m_closedPosition(closedPosition),
		m_openPosition(closedPosition - Vec3(0.0f, size.y + FloorSetting::Thickness, 0.0f)),
		m_size(size)
	{
	}

	// 初期化処理
	void Door::OnCreate()
	{
		SetupShadow();
		SetupDraw();
		SetupTransform();
		SetupCollision();
	}

	// 更新処理
	void Door::OnUpdate(double delta)
	{
		// 状態に合わせて開き具合を進め、その開き具合で位置を決める
		const float deltaSeconds = static_cast<float>(delta);
		UpdateState(deltaSeconds);
		ApplyPosition();
	}

	// 近づいたかどうかを調べる相手を覚える
	void Door::SetTarget(const std::shared_ptr<GameObject>& target)
	{
		m_target = target;
	}

	// 影(シャドウマップ)を用意する
	void Door::SetupShadow()
	{
		// この扉の影を作る。影の形に使うメッシュは、見た目と同じ立方体にする
		auto shadow = AddComponent<Shadowmap>();
		shadow->SetBaseMesh(MeshKey::Cube);
	}

	// 見た目(描画コンポーネント)を用意する
	void Door::SetupDraw()
	{
		// 描画コンポーネントを付けて、立方体のメッシュと、壁と同じ模様を指定する
		auto draw = AddComponent<PNTStaticDraw>();
		draw->SetBaseMesh(MeshKey::Cube);
		draw->SetBaseTexture(TextureKey::Wall);
		// 他の箱や球が落とした影が、この扉の表面にも映るようにする
		draw->SetOwnShadowActive(true);
	}

	// 位置と大きさを設定する
	void Door::SetupTransform()
	{
		// Transform は最初から付いているので、GetComponent で取り出してメンバ変数に覚える
		m_transform = GetComponent<Transform>();
		m_transform->SetPosition(m_closedPosition);
		m_transform->SetScale(m_size);
	}

	// 衝突判定を用意する
	void Door::SetupCollision()
	{
		// 箱の形の衝突判定を付ける。扉は、騎士に押されて動く物ではないので Fixed(固定)にする。
		// 位置は毎フレーム自分で変えるが、押し戻される側にはならず、ぶつかった相手だけが押し戻される(Box が毎フレーム回るのと同じ)
		auto collision = AddComponent<CollisionObb>();
		collision->SetFixed(true);
	}

	// 相手が、扉の近くにいれば true を返す
	bool Door::IsTargetNear() const
	{
		// weak_ptr は lock() で shared_ptr にして使う。相手がもう消えていたら空になるので、近くにいない扱いにする
		const std::shared_ptr<GameObject> target = m_target.lock();
		if (!target)
		{
			return false;
		}

		// 相手(騎士)の Transform は、覚えずに、使うたびに lock() した相手から GetComponent で取り出す。
		// 相手のコンポーネントを shared_ptr で覚えると、相手が消えてもコンポーネントが残り続けて、消えたことに気づけない。自分のコンポーネントなら、自分と寿命が同じなので覚えてよい
		// 扉の中心から相手までの向きと距離。高さ(Y)は入れず、水平の距離だけで測る
		Vec3 toTarget = target->GetComponent<Transform>()->GetPosition() - m_closedPosition;
		toTarget.y = 0.0f;
		return toTarget.length() < OpenDistance;
	}

	// 状態を見て、開き具合を進め、次の状態を決める。
	// 閉じきっている・開ききっているときは、近づいた・離れたかどうかだけを見る。
	// 動いている途中のときは、開き具合を進め、端に着いたか、向きが変わったかを見る
	void Door::UpdateState(float deltaSeconds)
	{
		// STEP3: 状態が変わったかどうかを調べるために、変える前の状態を覚えておく
		const DoorState previousState = m_state;
		const bool isTargetNear = IsTargetNear();
		// 1フレームで進む開き具合。開き具合は 0 から 1 まで OpenSeconds かけて変わるので、経過時間を OpenSeconds で割る
		const float ratioStep = deltaSeconds / OpenSeconds;

		switch (m_state)
		{
		case DoorState::Closed:
			if (isTargetNear)
			{
				m_state = DoorState::Opening;
			}
			break;
		case DoorState::Opening:
			m_openRatio += ratioStep;
			if (m_openRatio >= 1.0f)
			{
				m_state = DoorState::Open;
			}
			else if (!isTargetNear)
			{
				// 開いている途中で離れた。今の開き具合のまま、閉じ始める
				m_state = DoorState::Closing;
			}
			break;
		case DoorState::Open:
			if (!isTargetNear)
			{
				m_state = DoorState::Closing;
			}
			break;
		case DoorState::Closing:
			m_openRatio -= ratioStep;
			if (m_openRatio <= 0.0f)
			{
				m_state = DoorState::Closed;
			}
			else if (isTargetNear)
			{
				// 閉じている途中で近づいた。今の開き具合のまま、開き始める
				m_state = DoorState::Opening;
			}
			break;
		}

		// 開き具合を 0 から 1 に収める。端に着いたフレームで、端を少し越えた分を、ここで切り捨てる。
		// 収めないと、扉が閉じきった位置より上や、開ききった位置より下まで動いてしまう
		m_openRatio = std::clamp(m_openRatio, 0.0f, 1.0f);

		// STEP3: 状態が変わっていたら、音も変える
		UpdateSound(previousState);
	}

	// STEP3: 状態が変わったフレームだけ、扉の音を止めたり鳴らしたりする
	void Door::UpdateSound(DoorState previousState)
	{
		// 状態が同じなら、鳴らすことも止めることも無い(毎フレーム鳴らし直さない)
		if (m_state == previousState)
		{
			return;
		}

		// 状態が変わったので、まず、鳴らしていた音を止める(開ききった、閉じきった、または、開く途中で閉じ始めた・閉じる途中で開き始めた)。
		// 止めてから次を鳴らすので、向きが変わっても、開く音と閉まる音が重ならない。
		// 音は同時に 1 つしか鳴らさないので、覚えておく入れ物も 1 つで足りる(m_doorSound)。
		// 止めた音は、もう使わないので忘れる。覚えたままにすると、ライブラリが空いた SoundItem を別の音に使い回すので、
		// あとで Stop を呼んだときに、関係のない別の音を止めてしまうことがある。鳴らしていないときは nullptr で、Stop は何もしない
		BaseScene::Get()->GetXAudio2Manager()->Stop(m_doorSound);
		m_doorSound.reset();

		// 動き始めた(開き始めた、または、閉まり始めた)ときだけ、音を鳴らす。開いたままや閉じたままのときは鳴らさない。
		// 閉まるときも、開くときと同じ音を使う。open.wav は 2.0 秒の音で、扉の動き(0.7 秒)より長い。
		// 開き終わり・閉じ終わりで状態が変わるので、そこで音を止める。止められるように、鳴らした音を覚えておく
		if (m_state == DoorState::Opening || m_state == DoorState::Closing)
		{
			m_doorSound = BaseScene::Get()->GetXAudio2Manager()->Start(SoundKey::Door, SoundSetting::PlayOnce, SoundSetting::DoorVolume);
		}
	}

	// 開き具合から、扉の位置を決める
	void Door::ApplyPosition()
	{
		// 開き具合(時間に比例)をそのまま補間に渡さず、EaseInOut を通してから渡す。
		// 動き出しと止まるときがゆっくりになる。開き具合 m_openRatio 自体は、時間に比例して増減させたままにしておく。
		// こうすると、開いている途中で離れても、その場所から同じ道すじで閉じ始められる(位置を、開き具合から毎回計算し直しているため)
		const float easedRatio = Interpolation::EaseInOut(m_openRatio);
		// 閉じた位置と開いた位置のあいだを、補間する
		const Vec3 position = Interpolation::Lerp(m_closedPosition, m_openPosition, easedRatio);
		// 毎フレーム呼ばれるので、GetComponent で探さず、覚えておいたコンポーネントを使う
		m_transform->SetPosition(position);
	}

}
// end namespace basecross
