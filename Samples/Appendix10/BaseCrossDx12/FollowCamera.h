/*!
@file FollowCamera.h
@brief プレイヤーを追いかけるカメラ
*/


#pragma once
#include "stdafx.h"
// PlayerInput をメンバ変数の型に使うので、ヘッダで読み込む
#include "PlayerInput.h"

namespace basecross
{
	// PerspecCamera を継承したカメラ。追いかける相手を覚えて、毎フレーム、その周りを回りながら付いていく
	class FollowCamera : public PerspecCamera
	{
	public :
		// 追いかける相手を覚える。最初のフレームから相手を映せるよう、すぐにカメラの位置も決める
		void SetTarget(const std::shared_ptr<GameObject>& target);

		// 毎フレーム呼ばれる更新用関数。親の OnUpdate を上書きして、相手に付いていく
		void OnUpdate(double elapsedTime) override;

	private:
		// 右スティックの入力に合わせて、カメラが相手の周りを回る角度を進める
		void Turn(float deltaSeconds);

		// STEP1: 右スティックの上下の入力に合わせて、見上げた角度を進める
		void LookUp(float deltaSeconds);

		// STEP1: 見上げた角度のうち、カメラを下げるのに使うぶん(ラジアン)を返す。残りは、注視点を上げるのに使う
		float CalculateLowerRadians() const;

		// 相手の位置から、カメラの位置(Eye)と注視点(At)を決める。相手がいなければ何もしない。
		// 戻るときの補間に、経過時間(秒)を使う
		void FollowTarget(float deltaSeconds);

		// 回った角度から、注視点(At)に対する、置きたいカメラの位置(Eye)の差を求める。
		// Eye そのものではなく差を返すのは、壁に寄せるとき、この差の長さだけを縮めて使うため。
		// raiseRadians は、カメラを縦に上へ回す角度(ラジアン。0 なら、これまでと同じ位置)。差の長さは変えずに、注視点を中心に上へ回す
		Vec3 CalculateEyeOffset(float raiseRadians) const;

		// 注視点から置きたい位置へ向かう道に壁があるか調べて、壁にぶつからずに離れられる距離(m)を返す。
		// 線ではなく、カメラの大きさを持たせた球で調べる。
		// 壁(Static のボディ)だけを避ける。動く物にぶつかっても、それを外して、その先を調べ直す。
		// 壁が無ければ、置きたい距離(wantedDistance)をそのまま返す。target は、調べるときに外す相手(騎士自身)
		float FindFreeDistance(const std::shared_ptr<GameObject>& target, const Vec3& at, const Vec3& direction, float wantedDistance) const;

		// 壁を調べた結果(freeRatio。1 なら壁が無い)を受け取り、今のカメラの位置の割合(m_distanceRatio)を進めて返す。
		// 壁に寄るときはすぐに、離れるときはなめらかに進める
		float SmoothDistanceRatio(float freeRatio, float deltaSeconds);

		// 置きたい位置を、縦に raiseRadians だけ上へ回した道について、FindFreeDistance の結果(m)を返す。
		// 上へ回した道も、壁にぶつからないか、同じ調べ方で確かめるために使う
		float FindFreeDistanceAt(const std::shared_ptr<GameObject>& target, const Vec3& at, float raiseRadians) const;

		// 上へ回す角度の「目標」を決めて、その番号(刻みの何個ぶんか)を返す。今の目標の番号は m_raiseIndex に覚えてある。
		// 今の目標の角度で注視点から近づきすぎるときだけ、もっと上の角度へ移す。近づきすぎないときは、余裕のある下の角度があれば下げる。
		// どの角度でも近づきすぎないとき(門の下など)は、今の目標のままにする
		int SearchRaiseIndex(const std::shared_ptr<GameObject>& target, const Vec3& at) const;

		// 今の角度 m_raiseRadians を、目標の角度へ近づける。上へ回すときは速く、下げるときはゆっくり
		void MoveRaise(float targetRaise, float deltaSeconds);

		// カメラの近くの面が相手のシェイプ(カプセル)に入るときだけ、相手(と持っている武器)を描かないようにする。
		// 見下ろしても離れられないとき(門の下・壁際・柱のそば)の、最後の手段。当たり判定・物理・入力は変えず、描くかどうかだけを切り替える。
		// 相手がシェイプを答えられる Player でなければ、何もしない
		void UpdateTargetVisibility(const std::shared_ptr<GameObject>& target);

		// 追いかける相手。カメラは相手を「持っている」のではなく「見ているだけ」なので、weak_ptr にする
		// (相手が消えても、カメラが相手を生かし続けないようにするため)
		std::weak_ptr<GameObject> m_target;

		// カメラが相手の周りを回った角度(ラジアン)。0 のとき、相手の真後ろ(-Z 側)から +Z を向く
		float m_angleYRadians = 0.0f;

		// STEP1: 見上げた角度(ラジアン)。いつもの見る向きから、どれだけ上を向くか。0 なら、いつもの高さと向き(0 より小さくはしない)
		float m_lookUpRadians = 0.0f;

		// 置きたい位置までの距離のうち、今のカメラがどれだけ離れているかの割合(0 から 1)。
		// 1 なら置きたい位置にいる(壁に寄っていない)。前のフレームの値から続けて動かすので、メンバ変数に覚えておく
		float m_distanceRatio = 1.0f;

		// カメラを縦に上へ回している、今の角度(ラジアン)。0 なら、いつもの高さ。
		// 目標の角度へ少しずつ近づけるので、前のフレームの値を覚えておく
		float m_raiseRadians = 0.0f;

		// 上へ回す目標の角度を、刻み(RaiseStepDegrees)の何個ぶんかで覚える(0 なら回さない)。
		// 角度そのものではなく番号で覚えると、刻みに合っているかを、誤差を気にせず比べられる。
		// 前のフレームの目標を覚えておくのは、近づきすぎないうちは目標を変えず、上げ下げが細かく入れ替わらないようにするため
		int m_raiseIndex = 0;

		// 相手を描かない状態にしているとき true。描かない・描くの境で点滅しないよう、描かないようにした側と、描くように戻す側で、
		// 判定の幅を変える(RevealMargin)。そのために、前のフレームの状態を覚えておく
		bool m_targetHidden = false;

		// 右スティックの入力を読むクラス。PlayerInput は状態を持たないので、Player とカメラが別々に持ってよい
		PlayerInput m_input;
	};
}
// end namespace basecross
