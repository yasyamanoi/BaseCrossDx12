/*!
@file SkyboxFace.h
@brief 空の箱(スカイボックス)の面
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// std::wstring を使う
#include <string>

namespace basecross
{
	// STEP3: 空の箱の、1つの面の情報
	struct SkyboxFaceInfo
	{
		// 面に貼る画像のキー
		std::wstring textureKey;
		// 面の向き(度。x が X軸、y が Y軸、z が Z軸まわり)。この向きに回した前(+Z)に、面を置く
		Vec3 rotationDegrees;
	};

	// STEP2: 空の箱の面。画像を貼った大きな板で、1面を1つのゲームオブジェクトにする
	// (同じ型のコンポーネントは1つしか持てないので、1つのゲームオブジェクトに6枚の見た目は持たせられない)。
	// 6枚でカメラを囲み、カメラと一緒に動くので、どれだけ歩いても近づかない
	class SkyboxFace : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		SkyboxFace(const std::shared_ptr<Stage>& stage, const SkyboxFaceInfo& info);
		~SkyboxFace() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP4: すべてのゲームオブジェクトの更新と物理のあとに呼ばれる更新用関数
		void OnUpdate2(double delta) override;

	private:
		// 大きさと向きを決めて、箱の中心から見た面の位置を覚える
		void SetupTransform();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// STEP4: 箱の中心がカメラの位置になるように、面を置く
		void FollowCameraEye();

		// 生成時に受け取った面の情報
		SkyboxFaceInfo m_info;

		// STEP4: 箱の中心から面の中心までのずれ(m)
		Vec3 m_offsetFromCenter;
	};
}
// end namespace basecross
