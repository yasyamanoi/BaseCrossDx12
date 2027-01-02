/*!
@file FollowCamera.cpp
@brief プレイヤーを追いかけるカメラ 実体
*/

#include "stdafx.h"
#include "FollowCamera.h"
// 補間の関数(Interpolation::Lerp)
#include "Interpolation.h"
// 相手のシェイプ(GetBodyCapsule)を聞き、描くかどうかを切り替える(SetBodyVisible)ために、Player のクラスを使う
#include "Player.h"
// cos, sin, fmod を使う
#include <cmath>
// std::min と std::max を使う
#include <algorithm>

namespace basecross
{
	// 注視点(At)の高さ(m)。相手の足元から、体の中心あたりを見る
	constexpr float AtHeight = 1.2f;
	// 相手からカメラまでの水平の距離(m)
	constexpr float EyeDistance = 8.0f;
	// カメラの高さ(m)。注視点から、どれだけ上に置くか
	constexpr float EyeHeight = 4.0f;
	// スティックを最大まで倒したときの、カメラが回る速さ(度/秒)
	constexpr float TurnSpeedDegrees = 120.0f;
	// STEP1: スティックを最大まで倒したときの、見上げる・戻す速さ(度/秒)。
	// いつもの向きからいちばん上まで約 102 度なので、1.1 秒ほどで届く。横に回る速さより少し遅くした
	constexpr float LookUpSpeedDegrees = 90.0f;
	// STEP1: 見上げるとき、カメラを下げる下限(水平から上への角度。度)。いつもの高さは水平から 26.6 度。
	// 0 度まで下げると、カメラが騎士の注視点(足元から 1.2m)と同じ高さになる。少し見下ろす形を残して 5 度にした
	constexpr float MinEyeElevationDegrees = 5.0f;
	// STEP1: 見る向きの上限(水平から上への角度。度)。真上(90 度)を向くと、カメラの上向きと重なって向きが決まらないので、手前で止める
	constexpr float MaxViewPitchDegrees = 75.0f;
	// カメラを表す球の半径(m)。カメラの近くの面(near)は 0.5m 先にある。
	// 半径が near より小さいと、球が壁に触れる前に、近くの面が壁に入り込むことがある(0.3m では、壁に背を向けて立つ場面で 2 フレーム入り込んだ)。
	// near と同じ 0.5m 以上なら、調べた場面では入り込まなかった。大きくしすぎると、低い物にも寄ってしまう(1.0m では、輪の箱(高さ 0.8m)のそば (0, 0.35) に立ってカメラを 180 度回すと、49 フレーム、カメラが騎士の背中の 0.3m まで寄った。0.7m 以下では 0 フレーム)。
	// そこで、near より少しだけ大きい 0.55m にした
	constexpr float CameraRadius = 0.55f;
	// 始めから壁に重なっているときに、代わりに使う小さい球の半径(m)。
	// 騎士のシェイプ(カプセル)の半径 0.4m より小さくすると、騎士が壁に付いて立っていても、始めから重ならない。
	// 小さいほど、近くの面(near)が壁に入りやすい。階段の面に沿って立つ 380 か所で、向きと角度を変えて約 33 万通り調べると、近くの面が壁に入ったのは、0.30m で 1829、0.35m で 759、0.38m で 259 だった。そこで 0.38m にした
	constexpr float NarrowRadius = 0.38f;
	// 当たった物を外して調べ直すときの、球を動かす回数の上限(回)。
	// 上限が無いと、調べ直しが終わらないことがある(FindFreeDistance のコメント)。
	// 小さい球に替えて調べ直す回数も、ここに数える。
	// 騎士の場所と向きをいろいろ変えて測ると、1回の FindFreeDistance で最大 22 回だった。
	// 16 回では、動く箱の壁ごしに、奥の高い壁を見落とす向きがあった。余裕を見て 40 回にした
	constexpr int MaxCastCount = 40;
	// 当たった物を外すとき、外した物の手前から調べ直さず、これだけ先(m)から調べ直す。
	// 手前から調べ直すと、外した物の隣の物にも球が重なっていて、その物を外すと、元の物に戻ってしまう(実測: 箱の壁で 調べる回数が 64 回とも行き来して、先へ進めなかった)。
	// 小さい球の半径(NarrowRadius)以下にする。それより大きいと、飛ばした間にある物に気づけない。0.1m で最大 21 回、0.25m で 10 回、0.5m で 6 回
	constexpr float RecastStep = 0.25f;
	// 注視点からカメラまで、これより近づけない距離(m)。0 にすると、カメラと注視点が同じ位置になり、向きが決まらない。
	// 騎士のシェイプ(カプセル)の半径は 0.4m なので、壁は注視点から 0.4m より近くにならない。置きたい位置へ向かう道は斜め上なので、その向きでは 0.45m 以上になる。0.3m は、それより手前。
	// 球で調べると、球の半径ぶん手前で止まるので、壁に向かう向きでは 0.3m より近くなることがある。そのときは、この距離まで切り上げる
	constexpr float MinDistance = 0.3f;
	// 壁から離れて、カメラが置きたい位置へ戻るときの速さ(1/秒)。
	// 1秒あたり、置きたい位置までの残りの距離の、この倍(1 なら全部)のぶんだけ詰める。大きいほど速く戻る。
	// 壁の端で回す向きを細かく入れ替える場面で、距離の変化の合計は、すぐ戻す場合の 90m に対し、4 で 26m(1 で 7m、8 で 47m)。1 フレームで増える量は最大 0.44m(16 では 1.35m、すぐ戻すと 3.8m)
	constexpr float ReturnSharpness = 4.0f;
	// 注視点からカメラまでの距離(m)が、これより近くなるとき、近づきすぎとして、カメラを上へ回して探し直す。
	// 近くの面(near)は 0.5m 先にあり、騎士のシェイプ(カプセル)の半径は 0.4m。近くの面が騎士に入り込まなくなる最小の距離は、上へ回すほど長くなる
	// (計算: いつもの高さ(水平から 26.6 度)で 1.06m・45 度で 1.28m・65 度で 1.72m・80 度で 1.84m)。
	// 上限まで回した高さでも入り込まない 1.84m に、余裕を足して 2.0m にした。
	// 門の柱の手前に立って、カメラを 1 周回す場面(260 フレーム)で、近くの面が騎士に入ったフレームは、1.2m で 49・1.5m で 32・1.8m で 1・2.0m で 0(角度をすぐ回す形で測った値。角度を補間する今の形では、2.0m で 11。RaiseUpSharpness のコメント)
	constexpr float NearDistance = 2.0f;
	// カメラを上へ回す角度の上限(度)。いつもの高さは水平から 26.6 度なので、55 度回すと 81.6 度になる。
	// 真上(90 度)まで回すと、カメラの上向きと見る向きが重なって、カメラの向きが決まらない。それより手前で止める。
	// 上限を変えて、同じ場面で入り込んだフレームを数えた(NearDistance 2.0m): 40 度で 48・50 度で 26・55 度で 0・60 度で 0(角度をすぐ回す形で測った値)。0 になる最小の 55 度にした
	constexpr float MaxRaiseDegrees = 55.0f;
	// 上へ回す角度を探すときの刻み(度)。細かいほど、ちょうどよい角度に近づくが、調べる回数が増える(1 フレームで、今の目標を調べる 1 回に、上へ探す回数が足される。最大 MaxRaiseDegrees / この値 + 1 回)
	constexpr float RaiseStepDegrees = 5.0f;
	// 上へ回すとき、今の角度が目標の角度へ近づく速さ(1/秒)。ReturnSharpness と同じ形で、大きいほど速い。
	// 速いほど、上げ終わるまでの間に近づきすぎて、近くの面が騎士に入るフレームが減る。遅いと、1 フレームで回る角度は小さい。
	// 門の柱の手前でカメラを 1 周回す場面(c_post)で、近くの面が騎士に入ったフレームと、1 フレームで回った角度の最大は、10 で 22 フレーム・7.5 度、12 で 17・9.0 度、20 で 11・15 度、40 で 9・30 度(下げる速さ 3 以下)。
	// 40 は、1 フレームで 30 度回って、動きが目立つ。入ったフレームがほとんど減らない 20 にした。上げた先では距離が 2m ほどなので、1 フレームで動くカメラは 0.5m ほど(距離の補間と同じ)
	constexpr float RaiseUpSharpness = 20.0f;
	// 上へ回した角度を下げるときの速さ(1/秒)。上へ回すより遅くする。
	// 速く下げると、壁から離れて下げた先で、また壁に寄って上げ直す。壁から離れる場面(c_pass)で、上げ下げが入れ替わった回数は、4 で 3 回・2 で 1 回・1 で 1 回。
	// 寄ったり離れたりを細かく繰り返す場面(c_wiggle)で、カメラが 1 フレームで 0.5m を超えて動いたフレームは、4 と 2 で 19・1 で 11。入れ替わりが少なく、いちばん動きが少ない 1 にした(90% 戻るのに約 2.3 秒)
	constexpr float RaiseDownSharpness = 1.0f;
	// 目標の角度を下げるときに、NearDistance にさらに足す余裕(m)。
	// 下げた先の距離が NearDistance ちょうどだと、騎士が少し動くだけで近づきすぎになり、また上げることになる。余裕を持たせて、上げ下げが入れ替わらないようにする。
	// 大きくしすぎると、壁から離れても下げ始めるのが遅れるので、0.3m にした
	constexpr float ReleaseMargin = 0.3f;
	// 今の角度が目標の角度に十分近づいたら、ぴったり合わせて終わりにする差(ラジアン)。
	// 補間は、いつまでも目標に届かないので、ここで切る(0.001 ラジアンは、距離 9m で 9mm)
	constexpr float RaiseSnapRadians = 0.001f;

	// 描かない状態から描くように戻すとき、近くの面の点とシェイプの距離が、シェイプの半径より、これだけ(m)離れるまで待つ。
	// 0 だと、境の上を行き来する場面で点滅する(柱の脇を歩く場面 c_walkpost で、距離が半径を 0.009m だけ超えた 1 フレームだけ描いて、すぐ描かなくなった)。0.05m 以上で、点滅は無くなった。
	// 大きくするほど、離れても騎士が現れるのが遅れる(同じ場面で描かないフレームは、0m で 61・0.05m で 64・0.1m で 66・0.2m で 71・0.5m で 75)。余裕を見て、0.05m の倍の 0.1m にした
	constexpr float RevealMargin = 0.1f;
	// 近くの面の上に並べて調べる点の数(横 × 縦)。面の四隅と、そのあいだを等間隔に分ける。
	// 面の幅は ±0.33m・高さは ±0.2m。縦横とも、シェイプの半径(0.4m)より十分細かい間隔になる
	constexpr int NearFaceColumns = 7;
	constexpr int NearFaceRows = 5;

	// 当たった物が壁として避ける物かどうかを調べる小さな関数は、この FollowCamera.cpp の中だけで使うので、無名名前空間に入れる
	namespace
	{
		// 当たった物が Static のボディ(動かない物)なら true。
		// ボディ(PhysicsBody)を持たない物(騎士など、物理のキャラクターだけを持つ物)や、物が分からない(空の)ときは false にする。
		// このステージの壁は、どれも Static のボディで作ってあるので、ボディを持たない物は、壁ではない
		bool IsStaticBody(const std::shared_ptr<GameObject>& object)
		{
			if (!object)
			{
				return false;
			}
			// ボディが無いときに例外を投げないよう、false を渡す
			const std::shared_ptr<PhysicsBody> body = object->GetComponent<PhysicsBody>(false);
			return body && body->GetBodyType() == PhysicsBodyType::Static;
		}

		// STEP1: いつもの高さのときの、注視点から見たカメラの角度(水平から上へ。ラジアン)。
		// いつもの見る向きは、この角度だけ下向き
		float GetNormalElevationRadians()
		{
			return std::atan2(EyeHeight, EyeDistance);
		}

		// STEP1: 位置 eye から見た注視点 at を、eye を中心に、縦に raiseRadians だけ上へ回した位置を返す。
		// eye から at までの距離と、水平の向きは変わらない。at は、eye の真上や真下ではないこと(水平の向きが決まらない)
		Vec3 RotateAtUp(const Vec3& eye, const Vec3& at, float raiseRadians)
		{
			const Vec3 toAt = at - eye;
			// 水平の距離と高さに分けて、2 次元の回転の式で回す
			const float horizontal = std::sqrt(toAt.x * toAt.x + toAt.z * toAt.z);
			const float newHorizontal = horizontal * std::cos(raiseRadians) - toAt.y * std::sin(raiseRadians);
			const float newHeight = toAt.y * std::cos(raiseRadians) + horizontal * std::sin(raiseRadians);
			// 水平の向きは同じまま、長さだけを新しい水平の距離にする
			const float horizontalScale = newHorizontal / horizontal;
			return eye + Vec3(toAt.x * horizontalScale, newHeight, toAt.z * horizontalScale);
		}

		// 点 point と、線分(bottom から top)との距離(m)を返す。線分の上で、点にいちばん近い所を探す
		float DistanceToSegment(const Vec3& point, const Vec3& bottom, const Vec3& top)
		{
			const Vec3 segment = top - bottom;
			const float lengthSqr = segment.lengthSqr();
			// 線分の上での位置(0 で bottom・1 で top)。端の外へ出ないよう、0 から 1 に収める
			float t = 0.0f;
			if (lengthSqr > 0.0f)
			{
				t = (point - bottom).dot(segment) / lengthSqr;
				t = (t < 0.0f) ? 0.0f : ((t > 1.0f) ? 1.0f : t);
			}
			return (point - (bottom + segment * t)).length();
		}
	}

	// 追いかける相手を覚える
	void FollowCamera::SetTarget(const std::shared_ptr<GameObject>& target)
	{
		m_target = target;
		// 最初の OnUpdate を待たずに、ここで一度カメラの位置を決めておく(時間は進んでいないので 0 秒)
		FollowTarget(0.0f);
	}

	// 毎フレーム、相手の位置に合わせてカメラを動かす
	void FollowCamera::OnUpdate(double elapsedTime)
	{
		const float deltaSeconds = static_cast<float>(elapsedTime);
		Turn(deltaSeconds);
		// STEP1: 見上げた角度を進める。カメラの位置を決める前に行う
		LookUp(deltaSeconds);
		FollowTarget(deltaSeconds);

		// 上書きすると、親の OnUpdate は呼ばれなくなる。親がしていた処理(行列の計算)も残すため、自分で呼ぶ。
		// SetEye / SetAt も行列を計算し直すので、呼ばなくても今は結果が同じだが、上書きしたら親の処理をどうするか決めておく
		PerspecCamera::OnUpdate(elapsedTime);
	}

	// 右スティックの入力に合わせて、角度を進める
	void FollowCamera::Turn(float deltaSeconds)
	{
		// 回したい向きと強さ(-1から1) × 回る速さ(ラジアン/秒) × 経過時間(秒) = このフレームで回る角度(ラジアン)
		m_angleYRadians += m_input.GetCameraTurn() * XMConvertToRadians(TurnSpeedDegrees) * deltaSeconds;

		// 角度が大きくなりすぎないよう、1周(2π)ごとに折り返す。fmod は負の値(逆回転)でも使える
		m_angleYRadians = std::fmod(m_angleYRadians, XM_2PI);
	}

	// STEP1: 右スティックの上下の入力に合わせて、見上げた角度を進める
	void FollowCamera::LookUp(float deltaSeconds)
	{
		// 見上げたい向きと強さ(-1から1) × 速さ(ラジアン/秒) × 経過時間(秒) を足す。倒すのをやめると、足す値が 0 になり、その角度で止まる
		m_lookUpRadians += m_input.GetCameraLookUp() * XMConvertToRadians(LookUpSpeedDegrees) * deltaSeconds;

		// 0(いつもの高さ)より下へは行かず、見る向きが MaxViewPitchDegrees になる角度より上へも行かない
		const float maxLookUp = XMConvertToRadians(MaxViewPitchDegrees) + GetNormalElevationRadians();
		// (std::max) とかっこで囲むのは、Windows のヘッダにある max という名前のマクロに置き換えられないようにするため
		m_lookUpRadians = (std::max)(0.0f, std::min(m_lookUpRadians, maxLookUp));
	}

	// STEP1: 見上げた角度のうち、カメラを下げるぶん。まずカメラを下げ、下限まで下げたら、残りは注視点を上げる
	float FollowCamera::CalculateLowerRadians() const
	{
		const float maxLower = GetNormalElevationRadians() - XMConvertToRadians(MinEyeElevationDegrees);
		return std::min(m_lookUpRadians, maxLower);
	}

	// 相手の位置から、カメラの位置(Eye)と注視点(At)を決める
	void FollowCamera::FollowTarget(float deltaSeconds)
	{
		// weak_ptr は lock() で shared_ptr にして使う。相手がもう消えていたら空になるので、何もしない
		const std::shared_ptr<GameObject> target = m_target.lock();
		if (!target)
		{
			return;
		}

		// 注視点は、相手の足元から AtHeight だけ上(体の中心あたり)
		const Vec3 at = target->GetComponent<Transform>()->GetPosition() + Vec3(0.0f, AtHeight, 0.0f);
		SetAt(at);

		// 壁に寄りすぎるときは、カメラを縦に上へ回して、騎士の頭の上から見下ろす位置を探す。
		// 目標の角度を決めて、今の角度を目標へ近づける(上へは速く、下へはゆっくり)。壁が無ければ、角度はいつも 0 のままで、上へ回す前と同じ位置になる
		m_raiseIndex = SearchRaiseIndex(target, at);
		MoveRaise(XMConvertToRadians(RaiseStepDegrees) * static_cast<float>(m_raiseIndex), deltaSeconds);

		// 置きたい位置までの差を、距離と向きに分ける。
		// 位置は、差(eyeOffset)を縮める割合(0 から 1)で決める。壁が無ければ割合は 1 で、置きたい位置がそのまま使われる(Appendix03 と同じ位置になる)
		const Vec3 eyeOffset = CalculateEyeOffset(m_raiseRadians);
		// 壁までの距離は、毎フレーム、今の(補間の途中の)角度で調べる。距離だけを別に動かすと、角度が追いつくまでの間、壁の中を通ることがある
		const float freeRatio = FindFreeDistanceAt(target, at, m_raiseRadians) / eyeOffset.length();
		// 壁に寄るときはすぐに、戻るときはなめらかに、割合を動かす
		SetEye(at + eyeOffset * SmoothDistanceRatio(freeRatio, deltaSeconds));

		// STEP1: 見上げた角度の残り(下げるのに使わなかったぶん)は、カメラの位置が決まったあとで、注視点を上へ回して作る。
		// 壁を調べる注視点(騎士の体)は変えたくないので、位置を決めたあとにする。
		// 見上げていないときは残りが 0 なので、注視点は騎士のままにする
		const float tiltRadians = m_lookUpRadians - CalculateLowerRadians();
		if (tiltRadians > 0.0f)
		{
			SetAt(RotateAtUp(GetEye(), at, tiltRadians));
		}

		// 見下ろしても離れられないときは、相手を描かない。カメラの位置が決まったあとで、その位置から調べる
		UpdateTargetVisibility(target);
	}

	// カメラの近くの面が相手のシェイプに入るときだけ、相手を描かない
	void FollowCamera::UpdateTargetVisibility(const std::shared_ptr<GameObject>& target)
	{
		// シェイプの位置と大きさ、描くかどうかの切り替えは、Player だけができる。Player でなければ、何もしない
		const std::shared_ptr<Player> player = std::dynamic_pointer_cast<Player>(target);
		if (!player)
		{
			return;
		}
		const Player::BodyCapsule capsule = player->GetBodyCapsule();

		// 近くの面(カメラの near だけ先にある四角い面)の上の点と、カメラの位置(Eye)のうち、シェイプにいちばん近い点の距離を調べる。
		// 面の大きさは、視野の角度(FovY)・縦横の比(Aspect)・near から決まる。面の向きは、見る向き(forward)・右(right)・上(up)で決める。
		// 右は、上と見る向きの外積(左手系)。見る向きが真下か真上(カメラの上向きと重なる向き)になると 0 になるが、見下ろす側は MaxRaiseDegrees、見上げる側は MaxViewPitchDegrees で、真下・真上の手前で止めてあるので、ならない
		const Vec3 eye = GetEye();
		const Vec3 forward = bsmUtil::normalize(GetAt() - eye);
		const Vec3 right = bsmUtil::normalize(bsmUtil::cross(GetUp(), forward));
		const Vec3 up = bsmUtil::cross(forward, right);
		const float halfHeight = GetNear() * std::tan(GetFovY() / 2.0f);
		const float halfWidth = halfHeight * GetAspect();

		float nearestDistance = DistanceToSegment(eye, capsule.bottom, capsule.top);
		for (int column = 0; column < NearFaceColumns; ++column)
		{
			// -1 から 1 まで等間隔。これを面の幅・高さの半分に掛けると、面の上の位置になる
			const float x = -1.0f + 2.0f * static_cast<float>(column) / static_cast<float>(NearFaceColumns - 1);
			for (int row = 0; row < NearFaceRows; ++row)
			{
				const float y = -1.0f + 2.0f * static_cast<float>(row) / static_cast<float>(NearFaceRows - 1);
				const Vec3 point = eye + forward * GetNear() + right * (x * halfWidth) + up * (y * halfHeight);
				nearestDistance = std::min(nearestDistance, DistanceToSegment(point, capsule.bottom, capsule.top));
			}
		}

		// 描かない側へ変えるのは、シェイプの中に入ったとき(距離が半径より小さい)。描くように戻すのは、半径に RevealMargin を足した距離まで離れたとき。
		// 同じ境の値で両方を決めると、境の上で細かく入れ替わって点滅する
		const float limit = m_targetHidden ? capsule.radius + RevealMargin : capsule.radius;
		m_targetHidden = nearestDistance < limit;

		// 毎フレーム渡す。持っている武器は、拾ったり置いたりで変わるので、変わったときだけ渡すと、取り残される武器が出る
		player->SetBodyVisible(!m_targetHidden);
	}

	// 置きたい位置を縦に上へ回した道について、壁にぶつからずに離れられる距離(m)を返す
	float FollowCamera::FindFreeDistanceAt(const std::shared_ptr<GameObject>& target, const Vec3& at, float raiseRadians) const
	{
		// 置きたい位置までの差を、距離と向きに分ける。向きは長さ 1 にそろえる(壁を調べるときに、長さではなく向きだけが要るため)
		const Vec3 eyeOffset = CalculateEyeOffset(raiseRadians);
		const float wantedDistance = eyeOffset.length();
		return FindFreeDistance(target, at, eyeOffset / wantedDistance, wantedDistance);
	}

	// 上へ回す目標の角度を決める
	int FollowCamera::SearchRaiseIndex(const std::shared_ptr<GameObject>& target, const Vec3& at) const
	{
		const float step = XMConvertToRadians(RaiseStepDegrees);
		const int maxIndex = static_cast<int>(MaxRaiseDegrees / RaiseStepDegrees + 0.5f);

		// 今の目標の角度で、近づきすぎるか。近づきすぎるなら、もっと上の角度を、低い順に探す。
		// 上げて、いちばん遠くまで離れられる角度を選ぶ案も試したが、上げるほど、近くの面が騎士に入らない最小の距離が長くなるので、入り込むフレームが増えた(門の下で 148 → 166)。
		// そこで、近づきすぎない最初の角度を選ぶ。梁のように上にも壁があれば、その道は短くなるので、選ばれない
		if (FindFreeDistanceAt(target, at, step * static_cast<float>(m_raiseIndex)) < NearDistance)
		{
			for (int index = m_raiseIndex + 1; index <= maxIndex; ++index)
			{
				if (FindFreeDistanceAt(target, at, step * static_cast<float>(index)) >= NearDistance)
				{
					return index;
				}
			}
			// どの角度でも近づきすぎるとき(門の下のように、後ろにも上にも物があるとき)は、目標を変えない。
			// 0 へ戻す案も試したが、入り込んだフレームの数はほとんど同じだった(待つ形と戻す形で、門の下 148 と 148・壁に寄り添う場面 86 と 89・門の脇を歩く場面 61 と 61)。
			// 角度を捨てずに待てば、門の下を抜けたとき、上げ直さずにすむ
			return m_raiseIndex;
		}

		// 今の目標で足りているとき。もっと低い角度で、余裕を持って離れられるなら、そこまで下げる。
		// NearDistance ちょうどで下げないのは、ReleaseMargin のコメントのとおり
		for (int index = 0; index < m_raiseIndex; ++index)
		{
			if (FindFreeDistanceAt(target, at, step * static_cast<float>(index)) >= NearDistance + ReleaseMargin)
			{
				return index;
			}
		}
		return m_raiseIndex;
	}

	// 今の角度を、目標の角度へ近づける
	void FollowCamera::MoveRaise(float targetRaise, float deltaSeconds)
	{
		// 上へ回すときは速く、下げるときはゆっくり。距離の補間と同じ形で、残りの一部だけ近づける(1 を超えると目標を行き過ぎるので、1 までに収める)
		const float sharpness = (targetRaise > m_raiseRadians) ? RaiseUpSharpness : RaiseDownSharpness;
		const float ratio = std::min(1.0f, sharpness * deltaSeconds);
		m_raiseRadians = Interpolation::Lerp(m_raiseRadians, targetRaise, ratio);
		if (std::fabs(m_raiseRadians - targetRaise) < RaiseSnapRadians)
		{
			m_raiseRadians = targetRaise;
		}
	}

	// 注視点から置きたい位置へ向かって、最初にぶつかった物の手前までの距離を返す
	float FollowCamera::FindFreeDistance(const std::shared_ptr<GameObject>& target, const Vec3& at, const Vec3& direction, float wantedDistance) const
	{
		// 線(Raycast)は太さが無いので、壁の角をかすめると当たらず、カメラの近くの面が壁に入り込む。
		// 太さのある球を動かして(SphereCast)調べると、カメラの大きさ(CameraRadius)ぶんだけ、壁から離れた所で止まる。
		// 球は注視点(騎士の中)から動かすので、騎士自身を外さないと、いつも騎士に当たってしまう。外せるのは1つだけ。
		//
		// 外せるのが1つだけなので、動く物(球・樽・箱)に当たったら、次はその物を外して、当たった所から先を調べ直す。
		// そのとき、騎士は外せなくなる(当たった所が騎士のすぐそばだと、騎士に当たり、次はそれまでの物に当たり…と、行き来してしまう)。
		// 行き来が終わらないと、このループは永久に続くので、調べる回数に上限(MaxCastCount)を付ける
		std::shared_ptr<GameObject> ignore = target;
		// 球を動かし始める位置の、注視点からの距離(m)
		float startDistance = 0.0f;
		// 球の半径は、小さい球に替えることがあるので、変数にしておく
		float radius = CameraRadius;
		for (int castCount = 0; castCount < MaxCastCount; ++castCount)
		{
			PhysicsHit hit;
			const Vec3 origin = at + direction * startDistance;
			if (!Physics::SphereCast(origin, radius, direction, wantedDistance - startDistance, hit, ignore))
			{
				return wantedDistance;
			}

			// 注視点から、球が止まった所までの距離
			const float hitDistance = startDistance + hit.distance;

			// 壁(Static のボディ)なら、そこで止める
			if (IsStaticBody(hit.object))
			{
				// 始めから球が壁に重なっている(壁が注視点の近くにある)ときは、hit.distance が 0 になる。
				// 騎士が壁のそばに立つだけで重なるので、0 をそのまま使うと、壁から離れる向きにカメラを置くときまで、カメラが騎士の背中まで寄ってしまう。
				// そこで、騎士のシェイプより小さい球に替えて、同じ所から調べ直す。
				// 替えるのは1回だけ(radius > NarrowRadius のとき)。条件が無いと、小さい球でも重なったときに、同じ所を何度も調べてしまう
				if (hit.startedOverlapping && radius > NarrowRadius)
				{
					radius = NarrowRadius;
					continue;
				}

				// 球が壁に触れた所まで進んだ距離が hitDistance。球の半径が、壁との余白になる。
				// 小さい球で当たったときは、余白が小さいので、小さくしたぶん(CameraRadius - radius)を余分に引く(大きい球のままなら 0)。
				// 引かないと、階段の面に沿って調べた場面で、近くの面が壁に入る向きが、259 から 558 に増えた
				const float freeDistance = hitDistance - (CameraRadius - radius);
				// 壁がすぐ近くにあると、引いた後の距離が 0 より小さくなることもある。
				// 短すぎるとカメラが注視点と同じ位置になり、向きが決まらないので、MinDistance まで切り上げる
				if (freeDistance < MinDistance)
				{
					return MinDistance;
				}
				return freeDistance;
			}

			// 壁ではない(動く物。ボディを持たない物も)ので、避けない。その物を外して、当たった所から RecastStep だけ先を調べ直す
			startDistance = hitDistance + RecastStep;
			ignore = hit.object;
		}

		// 上限まで調べても壁が見つからなかったときは、壁は無いものとして、置きたい位置へ置く
		return wantedDistance;
	}

	// 壁に寄るときはすぐ寄り、戻るときは補間でゆっくり戻す
	float FollowCamera::SmoothDistanceRatio(float freeRatio, float deltaSeconds)
	{
		if (freeRatio < m_distanceRatio)
		{
			// 寄るときは、すぐに寄る。遅らせると、その間は壁の向こう側がカメラに映ってしまう
			m_distanceRatio = freeRatio;
		}
		else
		{
			// 戻るときは、今の割合から目標の割合へ、残りの一部だけ近づける。1 フレームで詰める割合は、経過時間が長いほど大きい。
			// 1 を超えると目標を行き過ぎるので、1 までに収める(第17回の向きの補間と同じ形)
			const float returnRatio = std::min(1.0f, ReturnSharpness * deltaSeconds);
			m_distanceRatio = Interpolation::Lerp(m_distanceRatio, freeRatio, returnRatio);
		}
		return m_distanceRatio;
	}

	// 角度から、注視点に対するカメラの位置の差を求める
	Vec3 FollowCamera::CalculateEyeOffset(float raiseRadians) const
	{
		// 注視点から見て、カメラが(水平の距離 EyeDistance, 高さ EyeHeight)の所にいる。
		// これを、注視点を中心に、縦の面の中で elevationRadians だけ上へ回す(2 次元の回転の式。負なら下へ回る)。長さ(注視点からカメラまでの距離)は変わらず、横の角度も変わらない。
		// 角度 0 のときは、cos が 1・sin が 0 なので、回さないときと同じ値になる
		// STEP1: 見上げているときは、そのぶん下へ回す。見上げていないときは 0 を引くので、raiseRadians と同じ値になる
		const float elevationRadians = raiseRadians - CalculateLowerRadians();
		const float cosRaise = std::cos(elevationRadians);
		const float sinRaise = std::sin(elevationRadians);
		const float horizontal = EyeDistance * cosRaise - EyeHeight * sinRaise;
		const float height = EyeHeight * cosRaise + EyeDistance * sinRaise;

		// 注視点から水平に horizontal だけ離れた、円周上の点を求める(第5回の輪と同じ cos / sin)。
		// 角度 0 のときに真後ろ(-Z 側)になるよう、x に -sin、z に -cos を使っている。
		// 角度が増えると(右スティックを右に倒すと)、カメラは -X 側(最初の画面の左側)へ回り込み、見る向きは右へ回る
		const float offsetX = -horizontal * std::sin(m_angleYRadians);
		const float offsetZ = -horizontal * std::cos(m_angleYRadians);

		// 高さは、横の角度に関係なく、回した後の height
		return Vec3(offsetX, height, offsetZ);
	}

}
// end namespace basecross
