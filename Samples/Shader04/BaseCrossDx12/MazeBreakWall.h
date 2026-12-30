/*!
@file MazeBreakWall.h
@brief 迷路の、剣で叩くと溶ける壁(地図の B)のオブジェクト
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// 剣で叩かれる物の共通の窓口
#include "Hittable.h"
// PlayerInput をメンバ変数の型に使うので、ヘッダで読み込む
#include "PlayerInput.h"

namespace basecross
{
	// 見た目を描く層(MazeDraw)を、ポインタで持つだけなので、ヘッダでは名前の宣言だけにする
	class MazeDraw;

	// 見た目の無い GameObject。壁1つぶんの、当たり(PhysicsBody の Static)と、叩かれる窓口(Hittable)と、溶ける進み具合を受け持つ。
	// 見た目は、MazeDraw が描くバッファの中の、壁1つぶんの要素。このオブジェクトは、進み具合から決めたしきい値を、その要素に書くだけ。
	// 溶ける時間・当たりの止め方・戻し方は、S2 の DissolveBox と同じ決まり
	class MazeBreakWall : public GameObjectEx, public Hittable
	{
	public :
		// コンストラクタとデストラクタ
		// 地図の位置(列と行)と、見た目を描く層(壁の MazeDraw)を受け取る。バッファの中の番号は、層に聞いて覚える
		MazeBreakWall(const std::shared_ptr<Stage>& stage, int column, int row, const std::shared_ptr<MazeDraw>& walls);
		~MazeBreakWall() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// 叩かれる物かどうか。ふつうの壁のときだけ true(溶けている途中・溶け切った・戻っている途中は、叩かれない)
		bool CanBeHit() const override;

		// 壁の真ん中の位置(単位はm)を返す
		Vec3 GetHitCenter() const override;

		// 壁の大きさを表す半径(単位はm)を返す。いちばん長い辺(高さ 2m)の半分
		float GetHitRadius() const override;

		// STEP7: 真ん中から direction の向きに、表面の外に出るまでの距離(m)を返す
		float GetSurfaceDistance(const Vec3& direction) const override;

		// 剣で叩かれたときに呼ぶ。溶け始める。direction は、壁が動かないので使わない
		void TakeHit(const Vec3& direction) override;

	private:
		// 位置・大きさを設定する
		void SetupTransform();

		// 物理のボディを用意する
		void SetupCollision();

		// 今の進み具合から、しきい値を求める
		float CalculateThreshold() const;

		// しきい値を、見た目の層(バッファの要素)へ渡し、当たりを止めるか戻すかも決める
		void ApplyDissolve();

		// 逆の向きに溶かして、元の壁に戻す。溶け切った壁も戻る
		void Restore();

		// 当たりを止める(false)か、戻す(true)
		void SetCollisionActive(bool isActive);

		// 生成時に受け取った値を覚えておくメンバ変数
		int m_column;
		int m_row;
		std::shared_ptr<MazeDraw> m_walls;
		// 見た目の層のバッファの中での、この壁の番号
		UINT m_wallIndex = 0;

		// 溶け方の状態。はじめは Solid(ふつうの壁)
		enum class DissolveState
		{
			Solid,		// ふつうの壁
			Dissolving,	// 溶けている途中
			Gone,		// 溶け切った
			Restoring,	// 戻っている途中
		};

		// 溶ける状態と、進み具合(0 のとき元の壁、1 のとき全部消える)
		DissolveState m_state = DissolveState::Solid;
		float m_progress = 0.0f;

		// 当たりが有効なとき true。はじめは有効。止めたり戻したりするのは、値が変わったときだけにする
		bool m_isCollisionActive = true;

		// 戻したいことを答えてもらうクラス(ボタンの割り当ては、PlayerInput だけが知っている)
		PlayerInput m_input;
	};
}
// end namespace basecross
