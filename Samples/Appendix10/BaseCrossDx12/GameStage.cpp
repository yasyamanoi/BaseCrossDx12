/*!
@file GameStage.cpp
@brief ゲームステージクラス　実体
*/

#include "stdafx.h"
#include "GameStage.h"
// 使うクラスのヘッダを読み込む
#include "Box.h"
#include "Ball.h"
// 床の下の、落ちた物を片付ける領域
#include "FallZone.h"
// 武器と、武器の一覧
#include "Weapon.h"
// 武器のファイルを読む関数
#include "WeaponLoader.h"
// 樽
#include "Barrel.h"
// プレイヤー
#include "Player.h"
// 自作のカメラ
#include "FollowCamera.h"
// 矢印の看板
#include "ArrowBoard.h"
// 軌道のアーチ
#include "ThrowArc.h"
// 剣閃を描く物
#include "WeaponTrailRenderer.h"
// 筒の形のエフェクト
#include "TubeEffect.h"
// STEP2: 空の箱の面
#include "SkyboxFace.h"
// 広がり方の計算(Interpolation::EaseOut)
#include "Interpolation.h"
// std::min を使う
#include <algorithm>
// テクスチャのキー
#include "ResourceKeys.h"
// 床の大きさと重力
#include "StageSettings.h"
// ステージのファイルを読む関数
#include "StageLoader.h"
// cos, sin を使う
#include <cmath>
// std::vector を使う
#include <vector>

namespace basecross
{
	// 壁の設定。壁の大きさ(横 7m × 高さ 3m)は、箱を小さくしても変えない。箱は立方体で、すき間なく並べる。
	// 並べる個数は、壁の大きさを箱の一辺で割って決める。
	// 箱の一辺は、1m(横 7 個 × 縦 3 段 = 21 個)から 0.5m(横 14 個 × 縦 6 段 = 84 個)に小さくした。
	// 剣で1回振って測ったところ(同じ重さ 10kg・同じ飛ばす速さ)、1m の箱は、叩かれた4個を含む14個が動き、高さ 1.9m 以上にあった箱は 7 個から 6 個に減っただけだった(壁の外へ落ちたのは1個)。
	// 0.5m では、叩かれた9個を含む40個が動き、高さ 1.9m 以上にあった箱は 28 個から 20 個に減って(8個が崩れ落ち)、壁の外へ落ちたのは6個だった。
	// 箱が小さいほど、叩かれた箱が壁から外れやすく、壁が崩れる。
	// 0.25m(横 28 個 × 縦 12 段 = 336 個)も測ったが、物の数が増えて重すぎた(Debug ビルドの1フレームの時間: 1m で約 9ms、0.5m で約 20ms、0.25m で約 72ms)。
	// 0.5m は、騎士が登れる段差(Player の MaxStepHeight = 0.5m)と同じ高さなので、軽いと壁の箱の上へ歩いて登られてしまった。重さで止める(WallBoxMass)
	constexpr float WallWidth = 7.0f;			// 壁の横幅(m)
	constexpr float WallHeight = 3.0f;			// 壁の高さ(m)
	constexpr float WallBoxSize = 0.5f;			// 箱の一辺(m)。箱の中心どうしの間隔でもある(すき間なく並べる)
	// 並べる個数。float の割り算は誤差が出るので、0.5 を足して int にする(四捨五入)
	constexpr int WallColumns = static_cast<int>(WallWidth / WallBoxSize + 0.5f);	// 横に並べる個数(個)
	constexpr int WallRows = static_cast<int>(WallHeight / WallBoxSize + 0.5f);		// 縦に積む段数(段)
	constexpr float WallPositionZ = 5.0f;		// 壁の奥行き方向の位置(m)
	// 壁の箱 1 個の重さ(kg)。決めなければ、体積から決まる(0.5m の箱で 1.25kg)。
	// 実測(騎士が壁へ向かって、押す強さ 100 で歩き続ける): 1.25kg・2.5kg・5kg では、騎士が壁の箱の上に登って、壁を越えた。
	// 10kg では、騎士は壁の手前(z = 4.34)で止まった。1m の箱のときの 10kg を、0.5m の箱でも保った
	constexpr float WallBoxMass = 10.0f;

	// 階段の設定
	constexpr int StairsStepCount = 5;			// 段数(段)
	constexpr float StairsStartX = -9.0f;		// 一番低い段の X 位置(m)
	constexpr float StairsPositionZ = 2.0f;		// 階段の奥行き方向の位置(m)
	constexpr float StairsStepWidth = 1.0f;		// 1段の幅(X方向。m)で、隣の段との間隔でもある
	constexpr float StairsStepDepth = 2.0f;		// 1段の奥行き(Z方向。m)

	// 輪の設定
	constexpr int RingBoxCount = 12;			// 輪を作る箱の個数(個)
	constexpr float RingRadius = 2.5f;			// 輪の半径(m)
	constexpr float RingCenterZ = -1.0f;		// 輪の中心の Z 位置(m)
	constexpr float RingBoxThickness = 0.3f;	// 箱の厚み(半径方向。m)
	// 箱の高さ(m)。登れる段差(StairsSetting::StepHeight = 0.5m)より高くして、歩いては乗り越えられないようにする。
	// 0.5m のままだと、段差と同じ高さなので、輪の箱も歩いて乗り越えてしまった(実測)。0.8m にすると、歩いては止められ、跳べば上に乗れる(実測: 跳んだ最高点の足の高さは 0.98m)
	constexpr float RingBoxHeight = 0.8f;
	constexpr float RingBoxLength = 0.8f;		// 箱の長さ(円周方向。m)

	// 門の設定。2本の柱と、その上に渡した横木でできる。下は歩いてくぐれるが、下でジャンプすると横木に頭が当たる
	constexpr float GatePositionX = 7.0f;		// 門の X 位置(m)
	constexpr float GatePositionZ = -1.0f;		// 門の中心の Z 位置(m)。プレイヤーの最初の位置と同じ Z
	constexpr float GatePostSpacing = 3.0f;		// 2本の柱の中心どうしの間隔(Z方向。m)
	constexpr float GatePostSize = 0.5f;		// 柱の太さ(X方向とZ方向。m)
	// 横木の下面の高さ(m)。柱の高さでもある。
	// 身長 2.54m より高ければ歩いてくぐれ、ジャンプの最高点 2.54 + 1.0 = 3.54m より低ければ、ジャンプで頭が当たる
	constexpr float GateBeamBottomY = 3.0f;
	constexpr float GateBeamHeight = 0.5f;		// 横木の厚み(Y方向。m)

	// カメラの動きを確かめるための、背の高い壁(Static のボディ)の設定。
	// 位置: 床の奥(+Z 側)の端で、階段の後ろにした。これまでの動きの通り道(球・樽・剣・階段・輪・門・箱の壁)から離れていて、
	// これまでの動きの記録(騎士・剣・物の位置)は、壁を足しても変わらなかった(実測: 29 の場面で、物の動きの差 0)。
	// 高さ: カメラが一番高くなるのは、床に立つ騎士の注視点(足元 + 1.2m)の EyeHeight(4m)上で、足元から 5.2m。
	// それに球の半径(0.55m)を足した 5.75m より高い 6m にして、騎士が壁の近くにいるかぎり、カメラが壁の上を越えて向こう側へ出られないようにした
	constexpr float CameraWallCenterX = -6.5f;	// 壁の中心の X 位置(m)
	constexpr float CameraWallCenterZ = 6.25f;	// 壁の中心の Z 位置(m)。壁の手前の面は Z = 6.0、床の端(Z = 7)の手前
	constexpr float CameraWallWidth = 6.0f;		// 壁の横幅(X方向。m)。X = -9.5 から -3.5
	constexpr float CameraWallThickness = 0.5f;	// 壁の厚み(Z方向。m)
	constexpr float CameraWallHeight = 6.0f;	// 壁の高さ(m)

	// 床の武器のエフェクト(光の柱と魔法陣)が、出るとき・消えるときにかかる秒数
	constexpr float FloorEffectFadeSeconds = 0.3f;
	// 床の武器のエフェクトを、床の点から浮かせる高さ(m)。円盤を床と同じ高さに置くと、どちらが手前か決まらず、ちらつく
	constexpr float FloorEffectLift = 0.025f;

	// 衝撃波が出てから消えるまでの秒数
	constexpr float ShockwaveSeconds = 0.4f;
	// 衝撃波の下の端の半径(m)。始まりと終わり。大きさが 0 の軸があると形がつぶれるので、始まりも正の値にする
	constexpr float ShockwaveStartRadius = 0.15f;
	constexpr float ShockwaveEndRadius = 1.2f;
	// 衝撃波の高さ(m)。広がるにつれて低くする。終わりも正の値にする
	constexpr float ShockwaveStartHeight = 0.4f;
	constexpr float ShockwaveEndHeight = 0.1f;

	// オーラが、出るとき・消えるときにかかる秒数
	constexpr float AuraFadeSeconds = 0.25f;

	// STEP6: 空の箱全体を、Y 軸まわりに回す角度(度)。
	// 画像の太陽は、箱を回す前は (-0.77, 0.44, 0.46) の向き(左の面 000_270_000.bmp)にある。高さは約 26 度。
	// そのままだと太陽が最初の画面の奥になり、騎士の顔が陰になるので、箱を -90 度回して、太陽を最初のカメラの後ろへ移す
	constexpr float SkyYawDegrees = -90.0f;
	// STEP6: 主の光が進む向き。空の画像の太陽に合わせる。箱を -90 度回すと、太陽は (-0.46, 0.44, -0.77) の向きに来る。
	// 光は太陽から来るので、進む向きは符号を逆にした値になる
	const Vec3 SunLightDirection(0.46f, -0.44f, 0.77f);

	// 重力(物理で動く物にかかる)は、StageSettings.h の PhysicsSetting::GravityY。
	// 値の決め方: 樽を剣で叩いて飛ばすと(重さ 15kg、力積は横 80・上 45)、-9.8 では空中に約 0.58 秒いて、最高 0.43m まで浮き、4.7m 先で止まった。
	// -15 では約 0.37 秒・0.28m・3.1m、-20 では約 0.27 秒・0.20m・2.3m で、浮く時間が短く、飛んだことが見分けにくい。
	// そこで、現実の重力に近い -9.8 にした

	// 床の下の、落ちた物を片付ける領域の設定。
	// 領域の上の面は、床の下面(FloorSetting::TopY - Thickness = -0.2m)より十分下にして、床に乗っている物が触れないようにする。
	// 床の端から落ちた物は、そこから横にも動くので、領域は床より広くする
	constexpr float FallZoneCenterY = -3.0f;	// 領域の中心の高さ(m)
	constexpr float FallZoneThickness = 1.0f;	// 領域の厚さ(m)。落ちる速さ(約 8m/秒)が1回の物理の更新(1/60 秒)で進む距離(約 0.13m)より十分厚くして、すり抜けないようにする
	constexpr float FallZoneWidth = 60.0f;		// 領域の広さ(X と Z。m)。床(20m × 14m)より広い

	// 看板を立てる位置(看板の真ん中。m)。開始位置のカメラから見える、右奥寄りの空いた場所。
	// 壁の箱(X は -3.5 から 3.5)、門の柱(X = 7)、輪(X は 2.5 まで)、球の通り道(Z は -4.5 より手前)と重ならず、裏へも歩いて回れる
	const Vec3 ArrowBoardPosition(4.5f, 1.1f, 2.0f);

	// 1つずつ置く物(騎士・武器・樽・球)は、コードの中ではなく、データ(StagePlacement の並び)で持つ。
	// そのデータを、media/Stages/stage.json のファイルに出した。置き場所を変えたいだけのとき、コードを直してビルドし直さずに、ファイルを書き換えればよい。
	// 積んだ壁・階段・輪・門は、規則(個数・間隔・角度)から形が決まるので、ファイルにせず、これまでどおり関数のループで作る。
	// 規則で並ぶ物は、全部の位置をファイルに書くと、個数や間隔を変えるたびに書き直す行が増え、書き間違いも増える
	namespace
	{
		// データの並びから、種類が kind の物だけを、並びの順のまま取り出す。
		// 「種類ごとに関数を分けて、決まった順に作る」ために使う。作る順(物の並び)を、データの並び順に左右されないようにできる
		std::vector<StagePlacement> FilterByKind(const std::vector<StagePlacement>& placements, PlacementKind kind)
		{
			std::vector<StagePlacement> result;
			for (const StagePlacement& placement : placements)
			{
				if (placement.kind == kind)
				{
					result.push_back(placement);
				}
			}
			return result;
		}

		// 床の武器のエフェクトを置く位置(床の点から少し浮かせる)
		// 作るときと、動きの中の両方で、同じ決め方を使う
		Vec3 GetFloorEffectPosition(const Weapon& weapon)
		{
			return weapon.GetFloorPosition() + Vec3(0.0f, FloorEffectLift, 0.0f);
		}

		// STEP7: 空の画像のファイル名(拡張子なし。例 090_000_000)から、面の向き(度)を読む
		Vec3 ReadRotationFromName(const std::wstring& name)
		{
			// substr(何文字目から, 何文字) は、文字列の一部を取り出す(最初の文字は 0 文字目)。std::stof は、文字列を float の数にする
			const float x = std::stof(name.substr(0, 3));
			const float y = std::stof(name.substr(4, 3));
			const float z = std::stof(name.substr(8, 3));
			// ファイル名の X は上を向く角度が正、ライブラリの X まわりの回転は下を向くほうが正なので、X だけ符号を逆にする。
			// 270 は -270 度になるが、90 度と同じ向き(下)
			return Vec3(-x, y, z);
		}
	}

	// 衝撃波の値を返す
	const TubeEffect::InitParams& GameStage::GetShockwaveParams() const
	{
		return m_shockwaveParams;
	}

	// ゲームステージの初期化処理
	void GameStage::OnCreate()
	{
		//カメラとライトの設定
		// PerspecCamera の代わりに、それを継承した FollowCamera を作る。
		// FollowCamera は Camera の一種なので、Camera 型の m_camera に入れてよい。
		// 追いかける相手はプレイヤーなので、プレイヤーを作ったあとで教える
		const std::shared_ptr<FollowCamera> camera = ObjectFactory::Create<FollowCamera>();
		m_camera = camera;
		m_lightSet = ObjectFactory::Create<LightSet>();
		// STEP6: 影の向きを、空の太陽にそろえる
		SetupSunLight();

		// このステージで、物理(PhysX)を進める。物理は、既定では止まっている(止まっていれば、ボディを付けても何も動かない)。
		// 物理を進める処理は、1フレームの中の「各オブジェクトの更新」のあとに行われるので、ここで1度だけ指定すればよい
		SetPhysicsActive(true);
		// 物理の重力を決める。決めなければ -9.0 になる(ライブラリの既定)
		SetPhysicsGravity(Vec3(0.0f, PhysicsSetting::GravityY, 0.0f));

		// ステージの中身を、役割ごとの関数で順に作る
		// STEP5: 空は、いちばん先に作る。不透明な物はステージに足した順に描かれ、空は深度を見ずに描くので、
		// あとから描くと、先に描いた物の上に空が塗られてしまう
		CreateSkybox();
		CreateFloor();
		CreateWall();
		CreateStairs();
		CreateRing();
		CreateGate();
		// カメラの動きを確かめるための壁
		CreateCameraWall();
		// 看板を立てる
		CreateArrowBoard();
		// 軌道のアーチを置く
		CreateThrowArc();
		// 衝撃波の値は、衝撃波を出すプレイヤーや球より先に詰める
		SetupShockwaveParams();
		// 剣閃を描く物を置く
		CreateWeaponTrailRenderer();
		// 1つずつ置く物のデータを、ファイルから読む。
		// ファイルは、実行ファイルのそばの media フォルダの中(モデルや画像と同じ場所)にある。
		const std::wstring jsonPath = App::GetMediaDir() + L"Stages\\stage.json";
		const std::vector<StagePlacement> placements = LoadPlacementsFromJson(jsonPath);
		CreateBalls(placements);
		// 武器を置く
		// 武器の値は、ステージを作るたびにファイルから読む。weapons.json を書き換えて Back を押せば、すぐに試せる
		const WeaponCatalog catalog = LoadWeaponCatalog();
		CreateWeapons(placements, catalog);
		// 樽を置く
		CreateBarrels(placements);
		// 床の下に、落ちた物を片付ける領域を置く
		CreateFallZone();
		// プレイヤーを置く
		const std::shared_ptr<Player> player = CreatePlayer(placements);
		// プレイヤーを囲むオーラを置く
		CreatePlayerAura(player);
		// カメラに、プレイヤーを追いかけさせる
		camera->SetTarget(player);
		// 動きの名前は、プレイヤーのモデルに聞くので、プレイヤーを作ったあとで調べる
		CheckWeaponClips(catalog, player);
	}

	// STEP3: 6枚の板で、空の箱を作る
	void GameStage::CreateSkybox()
	{
		// STEP7: 面ごとに、画像のキー(ファイル名)と、ファイル名から読んだ向きを組にする。
		// 板は、この向きに回した前(+Z)の先に置かれる
		for (const std::wstring& name : SkyboxFile::FaceNames)
		{
			SkyboxFaceInfo face{ name, ReadRotationFromName(name) };
			// STEP6: 箱全体を回す。回転は X → Y の順に掛かるので、Y の角度に足すだけで、上と下の面も一緒に回る
			face.rotationDegrees.y += SkyYawDegrees;
			AddGameObject<SkyboxFace>(face);
		}
	}

	// STEP6: 主の光の向きだけを変える。色はライブラリの既定のままにする
	void GameStage::SetupSunLight()
	{
		Light sunLight = m_lightSet->GetMainBaseLight();
		sunLight.m_directional = SunLightDirection;
		m_lightSet->SetLight(m_lightSet->GetMainIndex(), sunLight);
	}

	// 床を作る(同じ Box クラスで、薄くて大きな箱を置く)
	void GameStage::CreateFloor()
	{
		// 第1引数は箱に貼るテクスチャのキー。床には床用の模様を貼る。
		// 大きさは StageSettings.h の値。上面が FloorSetting::TopY になるよう、中心の Y は厚さの半分だけ下げる
		const float centerY = FloorSetting::TopY - FloorSetting::Thickness / 2.0f;
		AddGameObject<Box>(TextureKey::Floor, Vec3(0.0f, centerY, 0.0f), Vec3(FloorSetting::Width, FloorSetting::Thickness, FloorSetting::Depth), 0.0f, PhysicsBodyType::Static);
	}

	// 箱を縦横に並べて壁を作る(二重ループ)
	void GameStage::CreateWall()
	{
		// 横列の真ん中が X=0 になるよう、一番左の箱の X を求める
		const float startX = -static_cast<float>(WallColumns - 1) * WallBoxSize / 2.0f;

		for (int row = 0; row < WallRows; ++row)
		{
			for (int column = 0; column < WallColumns; ++column)
			{
				// int のままだと整数の計算になるので、float に変換してから掛ける
				const float x = startX + static_cast<float>(column) * WallBoxSize;
				// 一番下の段の箱が床(Y=0)に乗るよう、箱の高さの半分を足す
				const float y = WallBoxSize / 2.0f + static_cast<float>(row) * WallBoxSize;
				// 壁の箱は Dynamic(物理で動く)にする。積んだ箱は、ぶつかられると崩れる
				AddGameObject<Box>(TextureKey::Wall, Vec3(x, y, WallPositionZ), Vec3(WallBoxSize, WallBoxSize, WallBoxSize), 0.0f, PhysicsBodyType::Dynamic, WallBoxMass);
			}
		}
	}

	// 段ごとに高い箱を並べて、階段を作る
	void GameStage::CreateStairs()
	{
		for (int step = 0; step < StairsStepCount; ++step)
		{
			// 何段目かに比例して高くする(0段目でも高さ0にならないよう +1 する)
			const float height = static_cast<float>(step + 1) * StairsSetting::StepHeight;
			const float x = StairsStartX + static_cast<float>(step) * StairsStepWidth;
			// 箱の中心は高さの半分なので、どの段も下の面が床(Y=0)に着く
			AddGameObject<Box>(TextureKey::Wall, Vec3(x, height / 2.0f, StairsPositionZ), Vec3(StairsStepWidth, height, StairsStepDepth), 0.0f, PhysicsBodyType::Static);
		}
	}

	// 円周上に箱を並べて、輪を作る
	void GameStage::CreateRing()
	{
		for (int index = 0; index < RingBoxCount; ++index)
		{
			// 1周(2π ラジアン)を個数で割った角度ずつ進める
			const float angleRadians = XM_2PI * static_cast<float>(index) / static_cast<float>(RingBoxCount);
			// 円周上の点: 中心 + 半径 × (cos, sin)。XZ 平面に並べるので sin は Z に使う
			const float x = RingRadius * std::cos(angleRadians);
			const float z = RingCenterZ + RingRadius * std::sin(angleRadians);
			// 箱の X 軸(厚み)を円の中心へ向ける。Y軸まわりの回転は X 軸を Z のマイナス側へ回すので、符号を逆にする
			// Box のコンストラクタは度で受け取るので、ラジアンから度に変換する
			const float rotationYDegrees = -XMConvertToDegrees(angleRadians);
			AddGameObject<Box>(TextureKey::Wall, Vec3(x, RingBoxHeight / 2.0f, z), Vec3(RingBoxThickness, RingBoxHeight, RingBoxLength), rotationYDegrees, PhysicsBodyType::Static);
		}
	}

	// 2本の柱と横木で、門を作る
	void GameStage::CreateGate()
	{
		// 2本の柱を、門の中心から前後(Z方向)に、間隔の半分ずつ離して置く。柱の高さは横木の下面まで(中心は高さの半分)
		const float postCenterY = GateBeamBottomY / 2.0f;
		for (const float direction : { -1.0f, 1.0f })
		{
			const float postZ = GatePositionZ + direction * GatePostSpacing / 2.0f;
			AddGameObject<Box>(TextureKey::Wall, Vec3(GatePositionX, postCenterY, postZ), Vec3(GatePostSize, GateBeamBottomY, GatePostSize), 0.0f, PhysicsBodyType::Static);
		}

		// 横木は、2本の柱の外側の端から端まで渡す。下面が GateBeamBottomY になるよう、中心は厚みの半分だけ上げる
		const float beamCenterY = GateBeamBottomY + GateBeamHeight / 2.0f;
		const float beamLength = GatePostSpacing + GatePostSize;
		AddGameObject<Box>(TextureKey::Wall, Vec3(GatePositionX, beamCenterY, GatePositionZ), Vec3(GatePostSize, GateBeamHeight, beamLength), 0.0f, PhysicsBodyType::Static);
	}

	// 背の高い壁を1枚置く。カメラが壁の向こうへ回り込まないかを確かめるための物
	void GameStage::CreateCameraWall()
	{
		// 一番下が床(Y=0)に着くよう、中心の高さは壁の高さの半分にする
		AddGameObject<Box>(TextureKey::Wall, Vec3(CameraWallCenterX, CameraWallHeight / 2.0f, CameraWallCenterZ), Vec3(CameraWallWidth, CameraWallHeight, CameraWallThickness), 0.0f, PhysicsBodyType::Static);
	}

	// 看板を立てる。当たり判定は持たないので、騎士は通り抜けられる
	void GameStage::CreateArrowBoard()
	{
		AddGameObject<ArrowBoard>(ArrowBoardPosition);
	}

	// アーチを置く。位置は、狙うたびに ThrowArc が決める
	void GameStage::CreateThrowArc()
	{
		AddGameObject<ThrowArc>();
	}

	// 剣閃を描く物を置く。帯の頂点は世界の座標で作るので、置く場所は決めない(原点のまま)
	void GameStage::CreateWeaponTrailRenderer()
	{
		AddGameObject<WeaponTrailRenderer>();
	}

	// 武器の場所に、筒を立てる。光の柱にする。足元には魔法陣を出す
	void GameStage::CreateWeaponEffects(const std::shared_ptr<Weapon>& weapon)
	{
		// 色は、武器の剣閃の色
		const Vec3 color = weapon->GetTrailColor();

		// 光の柱。細く高い筒で、下から上へ薄くする
		TubeEffect::InitParams pillar;
		pillar.textureKey = TextureKey::Energy;
		pillar.sides = 24;
		pillar.height = 4.0f;
		pillar.topRadius = pillar.bottomRadius = 0.35f;
		pillar.topColor = Col4(color.x, color.y, color.z, 0.0f);
		// 加算で描くので、透明度が大きいほど明るい。筒は手前の面と奥の面が重なるので、床の上で白くなりすぎない値にする
		pillar.bottomColor = Col4(color.x, color.y, color.z, 0.6f);
		pillar.flowSpeed = Vec2(0.0f, 0.4f);
		pillar.textureLoops = Vec2(2.0f, 1.0f);

		// 魔法陣は、柱の値を写して、違う所だけを書き換える
		TubeEffect::InitParams circle = pillar;
		circle.textureKey = TextureKey::LinePattern;
		circle.sides = weapon->GetCircleSides();	// 角の数
		circle.height = 0.0f;						// 高さを 0 にすると、円盤になる
		circle.topRadius = 1.0f;					// 上の輪が、円盤の外側になる
		circle.bottomRadius = 0.2f;					// 下の輪が、円盤の内側になる
		// 上の輪の色は柱から写したまま(透明)。外側が透明なので、外へ流れた線が、端で急に消えずに薄れて消える。
		// 下の輪は柱より少し濃くする。外側へ薄くなるので、外の線まで見えるように
		circle.bottomColor = Col4(color.x, color.y, color.z, 0.8f);
		circle.flowSpeed = Vec2(0.0f, 0.25f);		// 下の輪から上の輪へ流れるので、中心から外へ動いて見える
		circle.textureLoops = Vec2(1.0f, 1.0f);		// 内側の輪から外側の輪までに、画像1枚分を貼る

		// 床の武器のエフェクトの動き。武器が床にある間はその場所に出て、持たれている間は最後の場所で薄れる。
		// ラムダ式は覚えておいて毎フレーム呼ぶので、この関数の変数は、必ず値で捕まえる([&] では、もう無くなった変数を見てしまう)。
		// 武器や騎士の持ち主はステージなので、weak_ptr にして捕まえる
		const std::weak_ptr<Weapon> weakWeapon = weapon;
		const auto followFloorWeapon = [weakWeapon](TubeEffect& effect, float deltaSeconds)
		{
			const std::shared_ptr<Weapon> floorWeapon = weakWeapon.lock();
			const bool isOnFloor = floorWeapon && !floorWeapon->IsHeld();
			if (isOnFloor)
			{
				// 毎フレーム聞くので、前と違う場所に置かれても、そこへ移る
				effect.SetPosition(GetFloorEffectPosition(*floorWeapon));
			}
			effect.FadeStrength(isOnFloor, deltaSeconds, FloorEffectFadeSeconds);
		};
		// 柱と魔法陣は、同じ動き
		pillar.motion = followFloorWeapon;
		circle.motion = followFloorWeapon;

		AddGameObject<TubeEffect>(GetFloorEffectPosition(*weapon), pillar);
		AddGameObject<TubeEffect>(GetFloorEffectPosition(*weapon), circle);
	}

	// 衝撃波の値を詰める。低い筒が広がりながら薄れる。見た目だけで、物は動かさない
	void GameStage::SetupShockwaveParams()
	{
		TubeEffect::InitParams& params = m_shockwaveParams;
		params.textureKey = TextureKey::Energy;
		params.sides = 48;
		// 大きさは動きの中で Transform の倍率で変えるので、下の端の半径と高さを 1m にして作る。そうすると、倍率がそのまま m になる
		params.height = 1.0f;
		params.topRadius = 1.2f;		// 上を少し広げる
		params.bottomRadius = 1.0f;
		params.topColor = Col4(1.0f, 0.85f, 0.5f, 0.0f);
		params.bottomColor = Col4(1.0f, 0.85f, 0.5f, 0.9f);
		params.flowSpeed = Vec2(0.0f, 1.5f);
		params.textureLoops = Vec2(4.0f, 1.0f);
		// 何も捕まえないので、この1つを全部の衝撃波で使える。出てからの秒数は、衝撃波ごとに effect に聞く
		params.motion = [](TubeEffect& effect, float deltaSeconds)
		{
			// 経過時間で割合を決めるので、フレームの間隔が違っても、消えるまでの秒数は同じになる
			const float progress = (std::min)(effect.GetAgeSeconds() / ShockwaveSeconds, 1.0f);
			// EaseOut は、始めが速く、終わりにかけてゆっくりになる。勢いよく広がって見える
			const float radius = Interpolation::Lerp(ShockwaveStartRadius, ShockwaveEndRadius, Interpolation::EaseOut(progress));
			const float height = Interpolation::Lerp(ShockwaveStartHeight, ShockwaveEndHeight, progress);
			effect.SetScale(Vec3(radius, height, radius));
			effect.SetStrength(1.0f - progress);
			if (progress >= 1.0f)
			{
				effect.Destroy();
			}
		};
	}

	// プレイヤーを囲むオーラを置く。同じ筒を2枚重ね、速さと高さを変えて逆向きに回すと、揺らいで見える
	void GameStage::CreatePlayerAura(const std::shared_ptr<Player>& player)
	{
		TubeEffect::InitParams aura;
		aura.textureKey = TextureKey::Aura;
		aura.sides = 30;
		aura.height = 2.0f;
		aura.topRadius = 1.3f;			// 上へ開いた形
		aura.bottomRadius = 0.9f;		// 騎士の体より外を囲む
		// 色は、持っている武器で変わるので白にしておき、動きの中で SetColor で掛ける。
		// 画像は上へ行くほど黒くなり、加算の黒は何も足さないので、上の輪は透明にしなくてよい。上を薄くしないほうが、炎の先まで見える
		aura.topColor = Col4(1.0f, 1.0f, 1.0f, 1.0f);
		aura.bottomColor = Col4(1.0f, 1.0f, 1.0f, 0.45f);		// 2枚が重なるので、床の上で白くならないように薄くする
		aura.flowSpeed = Vec2(0.1f, 0.0f);	// U だけを流すので、筒の周りを回って見える
		aura.textureLoops = Vec2(3.0f, 1.0f);	// 周に3回繰り返して、炎のすじを増やす

		// 「どの武器で出すか」は武器のデータ(weapons.json の aura)が決めるので、武器種を足しても、ここは変わらない
		const std::weak_ptr<Player> weakPlayer = player;
		aura.motion = [weakPlayer](TubeEffect& effect, float deltaSeconds)
		{
			const std::shared_ptr<Player> owner = weakPlayer.lock();
			if (!owner)
			{
				return;
			}
			effect.SetPosition(owner->GetPosition());

			const std::shared_ptr<Weapon> weapon = owner->GetHeldWeapon();
			const bool hasAura = weapon && weapon->GetStyle().hasAura;
			if (hasAura)
			{
				// 手放した後は色を変えないので、最後の色のまま薄れる
				effect.SetColor(weapon->GetTrailColor());
			}
			effect.FadeStrength(hasAura, deltaSeconds, AuraFadeSeconds);
			// 騎士を描かないときは、オーラも描かない。濃さは変えないので、騎士が見えればすぐに出る
			if (!owner->IsDrawActive())
			{
				effect.SetDrawActive(false);
			}
		};
		AddGameObject<TubeEffect>(player->GetPosition(), aura);

		// 2枚目は、少し低く、ゆっくり逆向きに回す
		aura.height = 1.6f;
		aura.flowSpeed.x = -0.01f;
		AddGameObject<TubeEffect>(player->GetPosition(), aura);
	}

	// 球を置く。データの並びのうち、種類が球の物を、範囲 for で順に取り出して作る
	void GameStage::CreateBalls(const std::vector<StagePlacement>& placements)
	{
		// const 参照で受けると、コピーせずに読み取り専用で使える
		for (const StagePlacement& placement : FilterByKind(placements, PlacementKind::Ball))
		{
			AddGameObject<Ball>(placement.position, placement.velocity);
		}
	}

	// 樽を置く。データの並びのうち、種類が樽の物を作る
	void GameStage::CreateBarrels(const std::vector<StagePlacement>& placements)
	{
		for (const StagePlacement& placement : FilterByKind(placements, PlacementKind::Barrel))
		{
			AddGameObject<Barrel>(placement.position);
		}
	}

	// 床の下に、落ちた物を片付ける領域(トリガー)を置く
	void GameStage::CreateFallZone()
	{
		// 領域は、Static のボディで、見た目は無い。入った物の片付けは、領域自身(FallZone)が決める
		AddGameObject<FallZone>(Vec3(0.0f, FallZoneCenterY, 0.0f), Vec3(FallZoneWidth, FallZoneThickness, FallZoneWidth));
	}

	// 武器のファイルを読んで、一覧を返す
	WeaponCatalog GameStage::LoadWeaponCatalog() const
	{
		const WeaponCatalog catalog = LoadWeaponsFromJson(App::GetMediaDir() + WeaponsFileName);
		// モデルは起動時に Scene が登録する。動かしたまま新しいモデルの武器を足すと、まだ登録されていない。
		// GetModel は無いキーで例外を投げるので、受け止めて、何をすればよいか分かるメッセージにして投げ直す
		for (size_t index = 0; index < catalog.weapons.size(); ++index)
		{
			const std::wstring& modelFile = catalog.weapons[index].modelFile;
			try
			{
				BaseScene::Get()->GetModel(modelFile);
			}
			catch (const BaseException&)
			{
				throw BaseException(
					L"weapons.json の weapons の " + std::to_wstring(index + 1) + L" 番目の要素: モデルが登録されていません(新しいモデルを足したときは、起動し直してください)",
					modelFile,
					L"GameStage::LoadWeaponCatalog()"
				);
			}
		}
		return catalog;
	}

	// 武器種の動きの名前が、プレイヤーのモデルにあるかを調べる
	void GameStage::CheckWeaponClips(const WeaponCatalog& catalog, const std::shared_ptr<GameObject>& player) const
	{
		const std::shared_ptr<Animator> animator = player->GetComponent<Animator>();
		for (size_t index = 0; index < catalog.styles.size(); ++index)
		{
			const WeaponStyle& style = catalog.styles[index];
			// 振る動きと構えの動きを、同じように調べる。構えは、書かなければ空なので飛ばす
			for (const std::wstring& clip : { style.attackClip, style.idleClip })
			{
				// Play は無い名前で例外を投げるが、それは振ったとき・持ったときなので、ステージを作るときに知らせる
				if (!clip.empty() && !animator->HasClip(clip))
				{
					throw BaseException(
						L"weapons.json の styles の " + std::to_wstring(index + 1) + L" 番目の要素: モデルに無い動きの名前です",
						clip,
						L"GameStage::CheckWeaponClips()"
					);
				}
			}
		}
	}

	// 武器を置く。データの並びのうち、種類が武器の物を作る
	void GameStage::CreateWeapons(const std::vector<StagePlacement>& placements, const WeaponCatalog& catalog)
	{
		// 並びの順は、ファイルの placements の順と同じ。間違いを、何番目の要素かで知らせるために、番号で回す
		for (size_t index = 0; index < placements.size(); ++index)
		{
			const StagePlacement& placement = placements[index];
			if (placement.kind != PlacementKind::Weapon)
			{
				continue;
			}
			// 名前から、武器の値と武器種の値を探す。武器種の名前は、読み込むときに調べてあるので、必ず見つかる
			const WeaponData* data = catalog.FindWeapon(placement.weaponName);
			if (!data)
			{
				throw BaseException(
					L"stage.json の placements の " + std::to_wstring(index + 1) + L" 番目の要素: weapons.json に無い武器の名前です",
					placement.weaponName,
					L"GameStage::CreateWeapons()"
				);
			}
			// 置くだけ。武器は、自分で武器のグループに入る(Weapon の OnCreate)ので、ここで覚えなくてよい。
			// 持ち主は、ステージの一覧のまま。武器が何本に増えても、このステージは変わらない
			// 作った武器を、エフェクトを置く関数に渡す
			const std::shared_ptr<Weapon> weapon = AddGameObject<Weapon>(placement.position, *data, *catalog.FindStyle(data->styleName));
			// 武器の場所に、エフェクトを置く
			CreateWeaponEffects(weapon);
		}
	}

	// プレイヤーを置いて、置いたプレイヤーを返す
	std::shared_ptr<Player> GameStage::CreatePlayer(const std::vector<StagePlacement>& placements)
	{
		// プレイヤーは、カメラが追いかける相手なので、ちょうど1人いなければ、ステージを作れない。
		// データの書き間違い(0人や2人)は、ここで例外にする
		const std::vector<StagePlacement> players = FilterByKind(placements, PlacementKind::Player);
		if (players.size() != 1)
		{
			throw BaseException(
				L"プレイヤーの置き場所は、ちょうど1つ必要です",
				L"見つかった数: " + std::to_wstring(players.size()),
				L"GameStage::CreatePlayer()"
			);
		}
		// モデルの原点は足元なので、床に立たせるときは Y を0にする。
		// 今回は床より高い所から落とすので、データの Y(3m)の高さに置く
		return AddGameObject<Player>(players[0].position);
	}

}
// end namespace basecross
