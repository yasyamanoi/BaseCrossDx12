/*!
@file SkyboxFace.cpp
@brief 空の箱(スカイボックス)の面 実体
*/

#include "stdafx.h"
#include "SkyboxFace.h"
// メッシュのキー
#include "ResourceKeys.h"

namespace basecross
{
	// STEP2: 空の箱の一辺(m)。カメラは 1000m より遠い物を描かない(far)。
	// 一辺 700m なら、箱の中心からいちばん遠い角まで約 606m で、1000m より手前に収まる。
	// STEP4: 大きいほど、箱の位置が少しずれても、画面の上では目立たない
	constexpr float SkyboxSize = 700.0f;

	// STEP3: 板の大きさは、箱の一辺にこの倍率を掛けて、となりの板と少しだけ重ねる。
	// 一辺とぴったり同じ大きさにすると、画面のどの画素を塗るかの計算のわずかな誤差で、板と板の境目に、どの板にも塗られない画素ができることがある。
	// そこは後ろの黒が見えて、空に黒い点が出る。大きくするのは板だけで、箱の中心から面までの距離は変えない
	constexpr float SkyboxFaceOverlapScale = 1.001f;

	// コンストラクタ
	SkyboxFace::SkyboxFace(const std::shared_ptr<Stage>& stage, const SkyboxFaceInfo& info) :
		GameObjectEx(stage),
		m_info(info)
	{
	}

	// 初期化処理
	void SkyboxFace::OnCreate()
	{
		SetupTransform();
		SetupDraw();
	}

	// 更新処理
	void SkyboxFace::OnUpdate(double delta)
	{
		// 面は自分では動かない。カメラに合わせるのは OnUpdate2 で行う
	}

	// STEP4: 更新後の処理
	void SkyboxFace::OnUpdate2(double delta)
	{
		// カメラは OnUpdate2 よりあとで動くので、ここで使うのは1フレーム前のカメラの位置になる。
		// 面は遠くにあるので、1フレームぶんのずれは、画面の上では小さい
		FollowCameraEye();
	}

	// 大きさと向きを決める
	void SkyboxFace::SetupTransform()
	{
		// STEP3: 板だけを少し大きくする(下で置く位置は、一辺の大きさのままで決める)
		const float faceSize = SkyboxSize * SkyboxFaceOverlapScale;
		SetScale(Vec3(faceSize, faceSize, 1.0f));
		SetEulerDegrees(m_info.rotationDegrees);

		// STEP3: 面は、回した前(+Z)の向きに、一辺の半分だけ離して置く。板の表は手前(-Z)を向くので、中心の側から表が見える
		const Quat rotation = m_transform->GetQuaternion();
		const Vec3 forward(XMVector3Rotate(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), XMLoadFloat4(&rotation)));
		m_offsetFromCenter = forward * (SkyboxSize / 2.0f);
		SetPosition(m_offsetFromCenter);
	}

	// 見た目(描画コンポーネント)を用意する
	void SkyboxFace::SetupDraw()
	{
		// STEP2: 空の画像は、明るさも影も描き込まれた景色なので、光を当てずに画像の色のまま描く。
		// PNTStaticDraw は光と霧の計算をするので、画像の色のままにならない。霧は何もしなくても効いていて、カメラから 40m より遠い所は霧の色だけになる
		auto draw = AddComponent<PCTStaticDraw>();
		draw->SetBaseMesh(MeshKey::SkyboxFace);
		draw->SetBaseTexture(m_info.textureKey);
		// STEP3: 画像の端より外側は、端の色をそのまま伸ばす(CLAMP。ライブラリでは LinearClamp)。
		// true(繰り返し。WRAP)にすると、面の端の画素に、画像の反対側の端の色が混ざって、つなぎ目に線が見える。
		// false は既定の値だが、空では大事な設定なので、はっきり書いておく
		draw->SetTextureWrapEnabled(false);
		// STEP5: 深度を見ない(書き込みもしない)。空をいちばん先に描くので、箱の大きさに関係なく、あとから描くステージの物が必ず上に描かれる
		draw->SetDepthTestEnabled(false);
	}

	// STEP4: カメラの位置を中心にして、面を置く
	void SkyboxFace::FollowCameraEye()
	{
		SetPosition(GetStage()->GetCamera()->GetEye() + m_offsetFromCenter);
	}

}
// end namespace basecross
