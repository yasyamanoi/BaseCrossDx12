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
// 迷路の当たりと見た目
#include "MazeCollision.h"
#include "MazeDraw.h"
// 迷路の、剣で叩くと溶ける壁
#include "MazeBreakWall.h"
// 剣
#include "Sword.h"
// 樽
#include "Barrel.h"
// 板
#include "Board.h"
// 溶けて消える箱
#include "DissolveBox.h"
// プレイヤー
#include "Player.h"
// 粒の集まり
#include "ParticleSystem.h"
// 床などに重ねる物
#include "SurfaceOverlay.h"
// 画面に重ねる霧
#include "Fog.h"
// STEP2: 空
#include "Sky.h"
// ライブラリの霧を切るコンポーネント
#include "PNTShaderDraw.h"
// 剣と同じく、魔法でも叩かれる物を叩く
#include "Hittable.h"
// 魔法の範囲(SpellArea)
#include "SpellCaster.h"
// 自作のカメラ
#include "FollowCamera.h"
// テクスチャのキー
#include "ResourceKeys.h"
// 床の大きさ(GameStage だけが読む)
#include "StageSettings.h"
// 迷路の地図と設定
#include "MazeMap.h"
#include "MazeSettings.h"
// cos, sin を使う
#include <cmath>
// std::vector を使う
#include <vector>
// std::sort を使う
#include <algorithm>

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

	// 板の設定。最初のカメラ(騎士の8m後ろ・4m上から見下ろす。縦の画角45度・画面は16:9)の画面で、騎士の右奥に見えるよう置く。
	// 位置は、ほかの物と重ならず、最初の画面(1280x720)に4隅とも入ることを、カメラの行列で計算して決めた。
	// 輪(中心 X=0。外側の端は X=2.65)の外側、門(X=7)の手前に当たる。
	// A3 から引き継いだ物(壁 Z=5・樽 (8.5, 3)・剣 (8, 5.5))や、動く球の通り道とも重ならない。
	// 板は物理のボディを持つので、重なると騎士や樽の動きが変わってしまうため、この位置を選んだ(板の中心から物までの距離を、板が回ったときに届く 1.8m と比べて確かめた)。
	// 板の下端が床にめり込まず、騎士の背丈(2.54m)に近い高さまで立つようにして、中心の高さを決める
	constexpr float BoardSize = 2.5f;			// 板の一辺(m)
	constexpr float BoardPositionX = 4.5f;		// 板の中心の X 位置(m)
	constexpr float BoardPositionZ = 1.5f;		// 板の中心の Z 位置(m)
	constexpr float BoardBottomY = 0.5f;		// 板の下端の高さ(m)

	// 溶けて消える箱(DissolveBox)の設定。最初のカメラ(騎士の8m後ろ・4m上から見下ろす。縦の画角45度・画面は16:9)の画面に、
	// 3個とも、角の8点とも入ることを、カメラの行列で計算して決めた。
	// 騎士が最初にいる輪(中心 X=0、Z=-1、外側の端は Z=1.65)の奥、壁(Z=4.75 から)の手前に、横に並べる。
	// 輪・壁・階段・板(X=3.25 から、Z=2.75 まで)・樽(X=-6 と 8.5)・剣のどれとも重ならない。
	// 箱は、縦・横・奥行きの倍率が違う大きさにする(法線を直す行列は、倍率が違う物のために要る。ただし、この箱は回さないので、見た目は行列を替えても変わらない)
	constexpr int DissolveBoxCount = 3;				// 並べる個数(個)
	constexpr float DissolveBoxFirstX = -3.0f;		// 一番左の箱の中心の X 位置(m)
	constexpr float DissolveBoxSpacingX = 2.0f;		// 箱の中心どうしの間隔(X方向。m)
	constexpr float DissolveBoxPositionZ = 3.6f;	// 箱の中心の Z 位置(m)
	constexpr float DissolveBoxWidth = 1.2f;		// 箱の横幅(X方向。m)
	constexpr float DissolveBoxHeight = 2.0f;		// 箱の高さ(Y方向。m)
	constexpr float DissolveBoxDepth = 1.0f;		// 箱の奥行き(Z方向。m)

	// プレイヤーの最初の高さ(m)。床より高い所から始めて、起動のたびに落ちて着地する様子が見えるようにする。
	// 高すぎると着地まで待たされるので、3m にした
	constexpr float PlayerStartY = 3.0f;

	// 剣を置く位置(m)。床の点で、Player の通り道から離れた奥の右の角にした
	const Vec3 SwordPosition(8.0f, 0.0f, 5.5f);

	// 物理で動く物(Dynamic のボディ)にかかる重力加速度(m/秒^2)。下向きなので負。
	// 騎士の重力(Player の GravityAcceleration = -20)とは別の値にする。騎士のコンポーネント(物理のキャラクター)は世界の重力を受けないので、
	// 騎士は自分の -20 で跳び、跳び方が変わらない。こちらは、箱や樽の落ち方と飛び方を決める。
	// 実測(樽を剣で叩いて飛ばす。重さ 15kg、力積は横 80・上 45): -9.8 では空中に約 0.58 秒いて、最高 0.43m まで浮き、4.7m 先で止まった。
	// -15 では約 0.37 秒・0.28m・3.1m、-20 では約 0.27 秒・0.20m・2.3m で、浮く時間が短く、飛んだことが見分けにくい。
	// そこで、現実の重力に近い -9.8 にした
	constexpr float PhysicsGravityY = -9.8f;

	// 床の下の、落ちた物を片付ける領域の設定。
	// 領域の上の面は、床の下面(FloorSetting::TopY - Thickness = -0.2m)より十分下にして、床に乗っている物が触れないようにする。
	// 床の端から落ちた物は、そこから横にも動くので、領域は床より広くする
	constexpr float FallZoneCenterY = -3.0f;	// 領域の中心の高さ(m)
	constexpr float FallZoneThickness = 1.0f;	// 領域の厚さ(m)。落ちる速さ(約 8m/秒)が1回の物理の更新(1/60 秒)で進む距離(約 0.13m)より十分厚くして、すり抜けないようにする
	constexpr float FallZoneWidth = 60.0f;		// 領域の広さ(X と Z。m)。迷路(58m × 58m)より広い

	// 火花の粒の集まり。画像・最大数(個)・重力(第20回と同じ。単位は m/秒^2)
	// 最後の2つは、飛ぶ向きに伸ばす割合(画面での速さ 1m/秒 につき何倍ぶんか)と、伸ばして足す長さの上限(一辺の何倍ぶんか)
	const ParticleSystemSetting SparkSystemSetting = { TextureKey::Spark, 16384, -9.8f, 0.4f, 4.0f };
	// 爆発の集まり。落ちず、伸ばさない(0 が3つ)。続く値はコマの列と行で、4 x 4 = 16 コマの画像。
	// 最後は、板をカメラの側へ寄せる距離(1m)
	const ParticleSystemSetting ExplosionSystemSetting = { TextureKey::Explosion, 32, 0.0f, 0.0f, 0.0f, 4, 4, 1.0f };

	// 飛び散り方。粒の数(個)、速さの範囲(m/秒)、寿命の範囲(秒)、板の一辺(m)、色
	// ボタンで出す火花
	// 派手に見えるように、数を多くし、速さと寿命の幅を広げ、粒は細くして、色を 1 より大きくする
	const ParticleBurst ButtonSparkBurst = { 1000, 2.0f, 16.0f, 0.4f, 1.6f, 0.12f, XMFLOAT4(2.0f, 0.8f, 0.2f, 1.0f) };
	// 剣が当たった火花。1回の振りで何個も叩くので、叩いた物1個あたりの数は、ボタンの火花より少なくする
	const ParticleBurst HitSparkBurst = { 150, 2.0f, 12.0f, 0.25f, 0.9f, 0.12f, XMFLOAT4(2.0f, 1.3f, 0.4f, 1.0f) };
	// 爆発。動かない大きな板を1枚、0.6 秒でコマ送りする。色は画像のまま
	const ParticleBurst ExplosionBurst = { 1, 0.0f, 0.0f, 0.6f, 0.6f, 2.0f, XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f) };

	// 焦げ跡の一辺(m)
	constexpr float ScorchSize = 2.5f;
	// 剣のひびの一辺(m)
	constexpr float HitCrackSize = 1.8f;
	// 横を向いた面(箱や壁の側面)に付く焦げ跡の一辺(m)。側面は低いので、床より小さくする
	constexpr float ScorchSideSize = 1.2f;
	// 魔法のひびの一辺(m)
	constexpr float SpellCrackSize = 3.0f;
	// 魔法の爆発と火花を出す高さ(m)と、扇で出す位置(中心からの距離の、半径に対する割合)
	constexpr float SpellEffectHeight = 0.8f;
	constexpr float SectorEffectDistanceRate = 0.6f;

	// 低い霧が丸く晴れる半径(m)・強さ(0 から 1)・戻りきるまでの時間(秒)。
	// ボタンで出す爆発
	constexpr float ButtonClearingRadius = 4.0f;
	constexpr float ButtonClearingStrength = 1.0f;
	constexpr float ButtonClearingSeconds = 4.0f;
	// 魔法の円と扇。半径は、魔法の範囲の半径にこの長さ(m)を足す
	constexpr float SpellClearingMargin = 2.0f;
	constexpr float SpellClearingStrength = 1.0f;
	constexpr float SpellClearingSeconds = 5.0f;
	// 剣が当たった爆発。何度も出すので、小さく、早く戻す
	constexpr float HitClearingRadius = 2.5f;
	constexpr float HitClearingStrength = 0.8f;
	constexpr float HitClearingSeconds = 2.5f;

	// 球1個ぶんの設定(位置と速度)
	struct BallParam
	{
		Vec3 position;	// 最初の位置(m)
		Vec3 velocity;	// 速度(m/秒)
	};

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

		// このステージで、物理(PhysX)を進める。物理は、既定では止まっている(止まっていれば、ボディを付けても何も動かない)。
		// 物理を進める処理は、1フレームの中の「各オブジェクトの更新」のあとに行われるので、ここで1度だけ指定すればよい
		SetPhysicsActive(true);
		// 物理の重力を決める。決めなければ -9.0 になる(ライブラリの既定)
		SetPhysicsGravity(Vec3(0.0f, PhysicsGravityY, 0.0f));

		// ステージの中身を、役割ごとの関数で順に作る
		CreateMaze();
		CreateWall();
		CreateStairs();
		CreateRing();
		CreateGate();
		CreateBalls();
		// 剣を置く
		CreateSword();
		// 樽を置く
		CreateBarrels();
		// 床の下に、落ちた物を片付ける領域を置く
		CreateFallZone();
		// プレイヤーを置く
		const std::shared_ptr<GameObject> player = CreatePlayer();
		// カメラに、プレイヤーを追いかけさせる
		camera->SetTarget(player);
		// 板を置く。ほかの物の並びが変わらないよう、最後に作る
		CreateBoard();
		// 溶けて消える箱を置く。これも、ほかの物の並びが変わらないよう、最後に作る
		CreateDissolveBoxes();
		// 粒の集まりを作る。これも最後に作る
		CreateParticleSystems();
		// 床や箱に重ねる物を作る。Player より後に更新されるよう、最後に作る(そのフレームの位置で描くため)
		CreateSurfaceOverlay();
		// 霧を作る。これも、半透明の物を全部作ったあとで作る
		CreateFog();
		// STEP2: 空を作る
		CreateSky();
		// 前の霧を切る。全部の物を作ったあとで呼ぶ
		DisableLibraryFog();
	}

	// 霧を作る
	void GameStage::CreateFog()
	{
		// 半透明の物(球と粒の集まり)は、画面の霧が掛からないので、霧の値を渡して、自分で計算してもらう
		std::vector<std::shared_ptr<GameObject>> transparentObjects = { m_sparks, m_explosions };
		for (const std::shared_ptr<GameObject>& object : GetGameObjectVec())
		{
			if (std::dynamic_pointer_cast<Ball>(object))
			{
				transparentObjects.push_back(object);
			}
		}
		m_fog = AddGameObject<Fog>(transparentObjects);
	}

	// STEP2: 空を作る
	void GameStage::CreateSky()
	{
		m_sky = AddGameObject<Sky>();
	}

	// 画面に霧を重ねる
	void GameStage::DrawFog(ID3D12GraphicsCommandList* pCommandList)
	{
		m_fog->Draw(pCommandList);
	}

	// ライブラリの霧(カメラから 25~40m で灰色にする)を切る
	void GameStage::DisableLibraryFog()
	{
		// GetComponent に false を渡すと、そのコンポーネントが無い物では nullptr が返る
		for (const std::shared_ptr<GameObject>& object : GetGameObjectVec())
		{
			if (const auto draw = object->GetComponent<PNTStaticDraw>(false))
			{
				draw->SetFogEnabled(false);
			}
			if (const auto draw = object->GetComponent<PNTModelDraw>(false))
			{
				draw->SetFogEnabled(false);
			}
			if (const auto draw = object->GetComponent<PNTShaderDraw>(false))
			{
				draw->SetFogEnabled(false);
			}
		}
	}

	// 不透明な物だけを描く。
	// ライブラリの Stage::OnSceneDraw は、続けて半透明の物も描く。半透明の物は深度を書かないので、
	// そのあとに霧を重ねると、手前の火花にも、奥の壁までの霧が掛かって消えてしまう。そこで、分けて描く
	void GameStage::OnSceneDraw(ID3D12GraphicsCommandList* pCommandList)
	{
		for (const std::shared_ptr<GameObject>& object : GetGameObjectVec())
		{
			if (object->IsDrawActive() && !object->IsAlphaActive() && object != m_sky)
			{
				object->OnSceneDraw(pCommandList);
			}
		}
		// STEP2: 空は、不透明な物の最後に描く。物が描かれた画素は、深度の比べで空の色の計算を省ける
		m_sky->OnSceneDraw(pCommandList);
	}

	// 半透明の物を描く
	void GameStage::DrawTransparent(ID3D12GraphicsCommandList* pCommandList)
	{
		std::vector<std::shared_ptr<GameObject>> objects;
		for (const std::shared_ptr<GameObject>& object : GetGameObjectVec())
		{
			if (object->IsDrawActive() && object->IsAlphaActive())
			{
				objects.push_back(object);
			}
		}
		// ライブラリの Stage::OnSceneDraw と同じく、カメラから遠い順に並べる。手前の物をあとから重ねるため
		const Vec3 eye = m_camera->GetEye();
		std::sort(objects.begin(), objects.end(), [&eye](const std::shared_ptr<GameObject>& left, const std::shared_ptr<GameObject>& right)
		{
			const Vec3 leftPosition = left->GetComponent<Transform>()->GetWorldMatrix().transInMatrix();
			const Vec3 rightPosition = right->GetComponent<Transform>()->GetWorldMatrix().transInMatrix();
			return (leftPosition - eye).length() > (rightPosition - eye).length();
		});
		for (const std::shared_ptr<GameObject>& object : objects)
		{
			object->OnSceneDraw(pCommandList);
		}
		// ライブラリの ParticleManager の粒は、この教材では使っていないので、描かない(火花と爆発は ParticleSystem が描く)
	}

	// 床などに重ねる物を作る
	void GameStage::CreateSurfaceOverlay()
	{
		// 重ねる相手は、床(迷路のタイル)と、動かない箱(階段・輪・門・見本の箱)。
		// 迷路の壁(壊れる壁も、見た目は MazeDraw が描く)と、溶ける箱も足す
		std::vector<std::shared_ptr<GameObject>> surfaces = { m_floorTiles, m_mazeWalls };
		for (const std::shared_ptr<GameObject>& object : GetGameObjectVec())
		{
			const std::shared_ptr<Box> box = std::dynamic_pointer_cast<Box>(object);
			if (std::dynamic_pointer_cast<DissolveBox>(object) || (box && box->IsStatic()))
			{
				surfaces.push_back(object);
			}
		}
		m_surfaceOverlay = AddGameObject<SurfaceOverlay>(surfaces);
	}

	// 火花と爆発の粒の集まりを、1つずつ作る。同じクラスを、値だけ変えて使う
	void GameStage::CreateParticleSystems()
	{
		m_sparks = AddGameObject<ParticleSystem>(SparkSystemSetting);
		m_explosions = AddGameObject<ParticleSystem>(ExplosionSystemSetting);
	}

	// ボタンで出す火花と爆発
	void GameStage::EmitButtonEffect(const Vec3& position, const std::shared_ptr<GameObject>& ignore)
	{
		EmitBlast(position, ignore);
		// 爆発のまわりの低い霧を晴らす
		m_fog->AddClearing(position, ButtonClearingRadius, ButtonClearingStrength, ButtonClearingSeconds);
	}

	// 火花と爆発と焦げ跡
	void GameStage::EmitBlast(const Vec3& position, const std::shared_ptr<GameObject>& ignore)
	{
		m_sparks->Emit(position, ButtonSparkBurst);
		m_explosions->Emit(position, ExplosionBurst);
		// 爆発の下の床に、焦げ跡を残す
		// 下の面だけでなく、横にある動かない物(箱・迷路の壁・溶ける箱)の側面にも残す
		m_surfaceOverlay->AddBlastDecals(DecalKind::Scorch, position, ScorchSize, ScorchSideSize, ignore);
	}

	// 剣が当たった所の火花。爆発は、頼まれたときだけ出す
	void GameStage::EmitHitEffect(const Vec3& position, bool withExplosion, const std::shared_ptr<GameObject>& ignore)
	{
		m_sparks->Emit(position, HitSparkBurst);
		if (withExplosion)
		{
			m_explosions->Emit(position, ExplosionBurst);
			// 小さく晴らす
			m_fog->AddClearing(position, HitClearingRadius, HitClearingStrength, HitClearingSeconds);
			// 爆発を出すとき(1回の振りで1回)、叩いた所の下の床に、ひびを残す
			m_surfaceOverlay->AddDecalBelow(DecalKind::Crack, position, HitCrackSize, ignore);
		}
	}

	// 魔法を発動する
	void GameStage::CastSpell(const SpellArea& area, SpellShape shape, const std::shared_ptr<GameObject>& caster)
	{
		// 一覧を回している間に物が消えても困らないよう、当たる物を先に集めてから、叩く
		std::vector<std::shared_ptr<Hittable>> targets;
		for (const std::shared_ptr<GameObject>& object : GetGameObjectVec())
		{
			const std::shared_ptr<Hittable> hittable = std::dynamic_pointer_cast<Hittable>(object);
			if (hittable && hittable->CanBeHit() && area.Contains(hittable->GetHitCenter()))
			{
				targets.push_back(hittable);
			}
		}

		for (const std::shared_ptr<Hittable>& target : targets)
		{
			// 叩く向きは、範囲の中心から物へ向かう水平の向き(円は円の中心から、扇は騎士から)
			Vec3 direction = target->GetHitCenter() - area.center;
			direction.y = 0.0f;
			if (direction.length() > 0.0f)
			{
				direction.normalize();
			}
			target->TakeHit(direction);
		}

		if (shape == SpellShape::Circle)
		{
			// 範囲の中心は、階段や迷路の壁などの、動かない物の中になることがある。そのままだと爆発が埋まるので、その上へ出す
			const Vec3 position = m_surfaceOverlay->CalculatePointOutsideStaticObject(area.center + Vec3(0.0f, SpellEffectHeight, 0.0f), SpellEffectHeight, caster);
			// 爆発と焦げ跡(EmitBlast)に、ひびを足す
			EmitBlast(position, caster);
			m_surfaceOverlay->AddDecalBelow(DecalKind::Crack, position, SpellCrackSize, caster);
		}
		else
		{
			const Vec3 front = area.center + area.direction * (area.radius * SectorEffectDistanceRate);
			const Vec3 position = m_surfaceOverlay->CalculatePointOutsideStaticObject(front + Vec3(0.0f, SpellEffectHeight, 0.0f), SpellEffectHeight, caster);
			m_sparks->Emit(position, ButtonSparkBurst);
			m_surfaceOverlay->AddDecalBelow(DecalKind::Crack, position, SpellCrackSize, caster);
		}
		// 魔法の範囲のまわりの低い霧を晴らす。扇のときも、中心(騎士)のまわりを丸く晴らす
		m_fog->AddClearing(area.center, area.radius + SpellClearingMargin, SpellClearingStrength, SpellClearingSeconds);
	}

	// 画面に出す、消えていない跡の数
	uint32_t GameStage::CountAliveDecals() const
	{
		return m_surfaceOverlay->CountAliveDecals();
	}

	// 画面に出す、生きている粒の数
	uint32_t GameStage::CountAliveParticles() const
	{
		return m_sparks->CountAliveParticles() + m_explosions->CountAliveParticles();
	}

	// 画面に出す、粒の更新の時間
	double GameStage::GetParticleUpdateMilliseconds() const
	{
		return m_sparks->GetUpdateMilliseconds() + m_explosions->GetUpdateMilliseconds();
	}

	// 迷路を作る。S2 までは、床を、薄くて大きな箱(Box)1つで作っていた。
	// 迷路は、当たり(MazeCollision)と見た目(MazeDraw)を、別のオブジェクトにして、同じ地図(MazeMap)から作る。
	// 見た目は、地面のタイル(全部のマスに1枚ずつ)と、壁の2つの層に分けて、それぞれ1回の描く命令でまとめて描く
	void GameStage::CreateMaze()
	{
		// 当たり。動かない物理のボディ1つに、地面(と壁)のシェイプを付ける
		AddGameObject<MazeCollision>();
		// 地面のタイル。中心の部屋(20m × 14m)の床と同じ高さ・同じ画像で、マスごとに1つの箱を、まとめて描く
		// 地面のタイルには、あとで SurfaceOverlay が、跡を重ねるピクセルシェーダーを設定するので、覚えておく
		m_floorTiles = AddGameObject<MazeDraw>(MazeLayer::Tiles);
		// 壁。# と B のマスに置く箱を、まとめて描く。画像は壁の画像
		const std::shared_ptr<MazeDraw> walls = AddGameObject<MazeDraw>(MazeLayer::Walls);
		// 壁にも跡を重ねるので、覚えておく
		m_mazeWalls = walls;

		// 壊れる壁(B)は、1つずつ GameObject を作る。見た目は、上の壁の層の、バッファの中の1つの要素で、
		// それぞれが、自分の溶ける進み具合から決めたしきい値を、その要素へ書く。
		// 数は 24 個で、地図の壁(約 1000 個)の、ごく一部だけにしてある
		for (int row = 0; row < MazeMap::Rows; ++row)
		{
			for (int column = 0; column < MazeMap::Columns; ++column)
			{
				if (MazeMap::At(column, row) == 'B')
				{
					AddGameObject<MazeBreakWall>(column, row, walls);
				}
			}
		}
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

	// 球を置く。位置と速度の組を vector に入れておき、範囲 for で順に取り出して作る
	void GameStage::CreateBalls()
	{
		// 球の直径は1なので、床に乗せるには中心の Y を0.5にする
		const std::vector<BallParam> ballParams =
		{
			{ Vec3(0.0f, 0.5f, -4.5f), Vec3(2.0f, 0.0f, 0.0f) },
			{ Vec3(-3.0f, 0.5f, -5.5f), Vec3(-1.5f, 0.0f, 0.0f) },
			{ Vec3(2.0f, 0.5f, -6.5f), Vec3(1.0f, 0.0f, 0.0f) },
		};

		// const 参照で受けると、コピーせずに読み取り専用で使える
		for (const BallParam& param : ballParams)
		{
			AddGameObject<Ball>(param.position, param.velocity);
		}
	}

	// 樽を置く
	void GameStage::CreateBarrels()
	{
		// 樽の原点は底なので、Y は床の上面の高さにする。
		// どれも、これまでの動きの通り道や、動く球の通り道から離してある
		const std::vector<Vec3> barrelPositions =
		{
			Vec3(-8.0f, FloorSetting::TopY, -5.0f),
			Vec3(8.0f, FloorSetting::TopY, -5.0f),
			Vec3(-6.0f, FloorSetting::TopY, 4.0f),
			Vec3(8.5f, FloorSetting::TopY, 3.0f),
		};

		// const 参照で受けると、コピーせずに読み取り専用で使える
		for (const Vec3& position : barrelPositions)
		{
			AddGameObject<Barrel>(position);
		}
	}

	// 床の下に、落ちた物を片付ける領域(トリガー)を置く
	void GameStage::CreateFallZone()
	{
		// 領域は、Static のボディで、見た目は無い。入った物の片付けは、領域自身(FallZone)が決める
		AddGameObject<FallZone>(Vec3(0.0f, FallZoneCenterY, 0.0f), Vec3(FallZoneWidth, FallZoneThickness, FallZoneWidth));
	}

	// 剣を置く
	void GameStage::CreateSword()
	{
		// 置くだけ。剣は、自分で武器のグループに入る(剣の OnCreate)ので、ここで覚えなくてよい。
		// 持ち主は、ステージの一覧のまま。剣が何本に増えても、このステージは変わらない
		AddGameObject<Sword>(SwordPosition);
	}

	// 板を置く
	void GameStage::CreateBoard()
	{
		// 板の下端が BoardBottomY になるよう、中心の Y は板の一辺の半分だけ上げる
		const float centerY = BoardBottomY + BoardSize / 2.0f;
		AddGameObject<Board>(Vec3(BoardPositionX, centerY, BoardPositionZ), BoardSize);
	}

	// 溶けて消える箱を横に並べ、その隣に、ライブラリの描画コンポーネント(PNTStaticDraw)で描いた同じ大きさの箱を1個置く
	void GameStage::CreateDissolveBoxes()
	{
		// 箱の中心の高さは、箱の高さの半分。下の面が床(Y=0)に着く
		const float centerY = DissolveBoxHeight / 2.0f;
		const Vec3 size(DissolveBoxWidth, DissolveBoxHeight, DissolveBoxDepth);
		for (int index = 0; index < DissolveBoxCount; ++index)
		{
			// int のままだと整数の計算になるので、float に変換してから掛ける
			const float x = DissolveBoxFirstX + static_cast<float>(index) * DissolveBoxSpacingX;
			AddGameObject<DissolveBox>(Vec3(x, centerY, DissolveBoxPositionZ), size);
		}

		// 見比べるための箱。ライブラリの Box(PNTStaticDraw で描く)を、同じ大きさ・同じ画像で、右に並べる。
		// 自作のシェーダーで描いた箱が、この箱と見分けがつかなければ、光・影・霧の計算が同じになっている
		// 見比べるだけの箱なので、動かない(Static)箱にする
		const float referenceX = DissolveBoxFirstX + static_cast<float>(DissolveBoxCount) * DissolveBoxSpacingX;
		AddGameObject<Box>(TextureKey::Wall, Vec3(referenceX, centerY, DissolveBoxPositionZ), size, 0.0f, PhysicsBodyType::Static);
	}

	// プレイヤーを置いて、置いたプレイヤーを返す
	std::shared_ptr<GameObject> GameStage::CreatePlayer()
	{
		// モデルの原点は足元なので、床に立たせるときは Y を0にする。
		// 今回は床より高い所から落とすので、PlayerStartY の高さに置く。
		// 輪の中心(X=0、Z=-1)に置くと、輪の箱や動く球と重ならない
		return AddGameObject<Player>(Vec3(0.0f, PlayerStartY, RingCenterZ));
	}

}
// end namespace basecross
