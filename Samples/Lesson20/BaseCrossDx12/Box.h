/*!
@file Box.h
@brief 箱のオブジェクト
*/


#pragma once
#include "stdafx.h"

namespace basecross
{
	class Box : public GameObject
	{
	public :
		// コンストラクタとデストラクタ
		// 見た目(テクスチャのキー)・位置・大きさ・向き(Y軸まわりの角度。単位は度)・回る速さ(単位は度/秒。0なら回らない)を受け取る
		Box(const std::shared_ptr<Stage>& stage, const std::wstring& textureKey, const Vec3& position, const Vec3& scale, float rotationYDegrees, float spinSpeedDegrees);
		~Box() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

	private:
		// 影(シャドウマップ)を用意する
		void SetupShadow();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// 位置・大きさ・向きを設定する
		void SetupTransform();

		// 衝突判定を用意する
		void SetupCollision();

		// 今の向き(m_rotationYDegrees)を Transform に設定する。SetupTransform と OnUpdate の両方から呼ぶ
		void ApplyRotation();

		// 生成時に受け取った値を覚えておくメンバ変数
		// 貼るテクスチャのキー(SetupDraw で使う)
		std::wstring m_textureKey;
		Vec3 m_startPosition;
		Vec3 m_startScale;
		// Y軸まわりに回る速さ(単位は度/秒。負の値なら逆回転)
		float m_spinSpeedDegrees;

		// 今の向き(Y軸まわりの角度。単位は度)。前のフレームの値を覚えておくのでメンバ変数にする
		float m_rotationYDegrees;

		// STEP4: Transform のコンポーネント。毎フレーム使うので、作ったときに1回だけ覚える(Player の m_transform と同じ。理由は Player.h に書いた)。
		// 覚えるのは GetComponent のあと(SetupTransform の中)
		std::shared_ptr<Transform> m_transform;
	};
}
// end namespace basecross
