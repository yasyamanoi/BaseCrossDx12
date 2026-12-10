/*!
@file GameObjectEx.h
@brief すべてのゲームオブジェクトの共通の土台クラス
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	// STEP1: すべてのゲームオブジェクトの土台。入れるのは、どのクラスでも使う物だけにする。
	// 入力・アニメーション・重力・衝突など、一部のクラスしか使わない物は、入れない(入れると、使わないクラスにも付いてくる)。
	// STEP4: レビューの結果。
	// 入れた物: どのゲームオブジェクトにも当てはまる物。Transform・位置・大きさ・向き・経過時間の変換(今の Player・Box・Ball が使う)と、
	// ステージの型・Destroy(今は使われていない。どのゲームオブジェクトも、いるステージを知り、自分を消せるので入れた)。
	// 入れなかった物: 一部のクラスしか使わない物。入力・縦の速さ・接地(Player だけ)、回る速さ(Box だけ)、速度(Ball だけ)
	class GameObjectEx : public GameObject
	{
	public :
		// デストラクタ
		~GameObjectEx() override = default;

		// STEP1: 生成の直前に、1度だけ呼ばれる初期化用関数。OnCreate より先に呼ばれる
		void OnPreCreate() override;

		// STEP2: 位置(単位はm)
		Vec3 GetPosition() const;
		void SetPosition(const Vec3& position);

		// STEP2: 大きさ(各軸の倍率。1 が元の大きさ)
		Vec3 GetScale() const;
		void SetScale(const Vec3& scale);

		// STEP2: 3軸の向き(単位は度。x が X軸、y が Y軸、z が Z軸まわり)。回す順番は Z、X、Y の順で、Unity の eulerAngles と同じ。
		// ラジアンとの変換は、この中でする。X軸やZ軸にも回る物(物理で転がる物など)は、これで向きを読み書きする
		Vec3 GetEulerDegrees() const;
		void SetEulerDegrees(const Vec3& degrees);

		// STEP2: Y軸まわりの向き(単位は度)。SetYawDegrees は、X軸とZ軸の向きを今のまま残して、Y軸だけを変える。
		// 今の箱・球・プレイヤーは、Y軸まわりにしか回らないので、これで足りる
		float GetYawDegrees() const;
		void SetYawDegrees(float degrees);

		// STEP3: このゲームオブジェクトがいるステージを、T 型で返す。T 型のステージでなければ nullptr になる。
		// nullptr のまま -> で使うと落ちる(実測: 終了コード 3221226525)ので、型が違いうるときは、使う前に調べる。
		// 今の Lesson13 の続きには、ステージの型を使う場面が無いので、使われない。使い方の例として置いてある
		template<typename T>
		std::shared_ptr<T> GetTypedStage() const
		{
			return std::dynamic_pointer_cast<T>(GetStage());
		}

		// STEP3: 自分をステージから外す。呼んだフレームの更新は、最後まで続く(Destroy のあとの SetPosition も効く)。
		// ステージの一覧から外れるのは次のフレームの初めで、そのとき OnDestroy が呼ばれる。
		// 今の Lesson13 の続きには、ゲームオブジェクトを消す場面が無いので、使われない。使い方の例として置いてある
		void Destroy();

		// STEP3: OnUpdate が受け取る経過時間(double。単位は秒)を、float にして返す。
		// Scene::GetElapsedTime() も、更新の中では同じ値だった(実測: 300フレームで差0)。ただし、最初のステージを作るときの OnCreate では 0 だった。
		// 引数で受け取った delta を変換するだけにして、どの時間なのかを迷わないようにする
		static float ToSeconds(double delta);

	protected :
		// STEP1: コンストラクタ。protected にして、土台だけを直接作れないようにする(作るのは Player や Box などの派生クラス)
		GameObjectEx(const std::shared_ptr<Stage>& stage);

		// STEP1: OnPreCreate で覚えておく Transform。毎回 GetComponent で探さなくてよくなる。
		// 派生クラスが Transform だけの関数(ResetPosition など)を呼べるよう、protected にしている
		std::shared_ptr<Transform> m_transform;
	};
}
// end namespace basecross
