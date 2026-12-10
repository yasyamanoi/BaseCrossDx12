/*!
@file GameStage.cpp
@brief ゲームステージクラス　実体
*/

#include "stdafx.h"
#include "GameStage.h"
// 使うクラスのヘッダを読み込む
#include "Box.h"
#include "Ball.h"
// 扉
#include "Door.h"
// 動く床
#include "MovingFloor.h"
// コイン
#include "Coin.h"
// 樽
#include "Barrel.h"
// プレイヤー
#include "Player.h"
// 敵
#include "Enemy.h"
// 自作のカメラ
#include "FollowCamera.h"
// ヘッダで前方宣言にした入れ物の、詳しい中身
#include "NumberDisplay.h"
#include "SparkSystem.h"
// 切り替える先のステージ(ゲームが終わったときの、結果の画面)
#include "ResultStage.h"
// 結果の画面へ渡す値(GameResult と GameEnding)
#include "GameResult.h"
// 残り時間の「TIME」の文字の板
#include "ImageSprite.h"
// 数字の幅と高さの比(DigitWidthPerHeight)を使う
#include "DigitSprite.h"
// テクスチャとタグのキー
#include "ResourceKeys.h"
// 床の大きさ(GameStage だけが読む)
#include "StageSettings.h"
// 音の音量
#include "SoundSettings.h"
// 点数の決め方(1つあたりの点)
#include "ScoreSettings.h"
// cos, sin, ceil を使う
#include <cmath>
// 範囲に収める std::clamp を使う
#include <algorithm>
// std::vector を使う
#include <vector>
// 文字列の組み立てに std::wstringstream を使う
#include <sstream>

namespace basecross
{
	// 壁の設定。箱は一辺 1m で、すき間なく並べる
	constexpr int WallColumns = 7;				// 横に並べる個数(個)
	constexpr int WallRows = 3;					// 縦に積む段数(段)
	constexpr float WallBoxSize = 1.0f;			// 箱の一辺(m)
	constexpr float WallBoxSpacing = 1.0f;		// 箱の中心どうしの間隔(m)
	constexpr float WallPositionZ = 5.0f;		// 壁の奥行き方向の位置(m)

	// 階段の設定
	constexpr int StairsStepCount = 5;			// 段数(段)
	constexpr float StairsStartX = -9.0f;		// 一番低い段の X 位置(m)
	constexpr float StairsPositionZ = 2.0f;		// 階段の奥行き方向の位置(m)
	constexpr float StairsStepWidth = 1.0f;		// 1段の幅(X方向。m)で、隣の段との間隔でもある
	constexpr float StairsStepHeight = 0.5f;	// 1段ぶんの高さ(m)
	constexpr float StairsStepDepth = 2.0f;		// 1段の奥行き(Z方向。m)

	// 輪の設定
	constexpr int RingBoxCount = 12;			// 輪を作る箱の個数(個)
	constexpr float RingRadius = 2.5f;			// 輪の半径(m)
	constexpr float RingCenterZ = -1.0f;		// 輪の中心の Z 位置(m)
	constexpr float RingBoxThickness = 0.3f;	// 箱の厚み(半径方向。m)
	constexpr float RingBoxHeight = 0.5f;		// 箱の高さ(m)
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

	// 壁の上面の高さ(m)。段数 × 箱の間隔(箱の一辺と同じ)
	constexpr float WallTopY = static_cast<float>(WallRows) * WallBoxSpacing;

	// 動く床の設定。壁の上面と同じ高さの板が、左右に往復する
	// 上面の高さ(m)。下を歩く騎士の身長(2.54m)より高く、頭がつかえない高さにした
	constexpr float MovingFloorTopY = 3.0f;
	constexpr float MovingFloorThickness = 0.3f;	// 厚さ(m)
	constexpr float MovingFloorWidthX = 3.0f;		// X方向の長さ(m)
	constexpr float MovingFloorDepthZ = 3.3f;		// Z方向の長さ(m)
	// 中心の Z 位置(m)。階段の最上段(Z 1 から 3)に Z が重なり、壁(Z 4.5 から 5.5)の手前に収まる
	constexpr float MovingFloorCenterZ = 2.65f;
	// 左端にいるときの中心の X 位置(m)。階段の最上段(X -5.5 から -4.5)から 0.2m 離れて、ジャンプで乗り移れる
	constexpr float MovingFloorLeftX = -2.8f;
	// 右端にいるときの中心の X 位置(m)。右端では、ジャンプしないと取れないコイン(3.5, 3.4, 3.0)が取れる位置に来る
	constexpr float MovingFloorRightX = 3.2f;

	// コインの設定
	// 床の上のコインの中心の高さ(m)。歩いてきたプレイヤーの体(高さ 0 から 2.54m)に触れる高さにする
	constexpr float CoinGroundY = 1.0f;
	// ジャンプしないと取れないコインの中心の高さ(m)。立ったままの頭の高さ 2.54m にコインの触れる半径 0.4m を足した 2.94m より高く、
	// ジャンプの最高点(約 0.95m 上がる)で届く 2.54 + 0.95 + 0.4 = 3.89m より低い値にする
	constexpr float CoinJumpY = 3.4f;
	// 階段の上のコインの、段の上面からの高さ(m)
	constexpr float CoinAboveStepY = 0.6f;
	// 壁の上のコインの、壁の上面からの高さ(m)
	constexpr float CoinAboveWallY = 0.6f;
	// 壁の上のコインの、壁の中心から奥(+Z)へのずらし(m)。動く床の端(Z 4.3)に立つと、コインとの水平の距離が、
	// 騎士とコインの半径の合計(0.8m)より遠くなるので、床の上からは取れず、壁の上へ渡る必要がある
	constexpr float WallCoinOffsetZ = 0.3f;

	// プレイヤーの最初の高さ(m)。床より高い所から始めて、起動のたびに落ちて着地する様子が見えるようにする。
	// 高すぎると着地まで待たされるので、3m にした
	constexpr float PlayerStartY = 3.0f;

	// 画面に出す数字の設定。単位はピクセルで、画面の中心が (0, 0)、x は右が正、y は上が正
	// ウィンドウの大きさ(ピクセル)。WinMain の BaseDevice(1280, 720, ...) と同じ値にする。
	// 左上の角の位置 (-ScreenWidth / 2, ScreenHeight / 2) を求めるのに使う。ウィンドウの大きさを変えるときは、ここも直す
	constexpr float ScreenWidth = 1280.0f;
	constexpr float ScreenHeight = 720.0f;
	// 数字の左端の、画面の左端からの余白(ピクセル)
	constexpr float CoinDisplayMarginLeft = 24.0f;
	// 数字の上端の、画面の上端からの余白(ピクセル)。画面の左上には、Scene が文字(FPS や Coins など)を出している。
	// 重ならないよう、その文字の下から始める。
	// 文字が6行から7行(Sounds の行が増えた)になった。1行は約 24 ピクセル(フォントの大きさが 20)なので、7行で約 168 ピクセル。170 のままだと重なるので 195 にした(計算で決めた。画面での見え方は未確認)
	constexpr float CoinDisplayMarginTop = 195.0f;
	// 数字1文字の高さ(ピクセル)。幅は高さの半分
	constexpr float CoinDigitHeight = 48.0f;
	// 数字の桁数。集めた数も全部の数も、2桁(99 まで)
	constexpr int CoinDigitCount = 2;

	// 集めた数と全部の数のあいだの間隔(ピクセル)。「/」の画像は無いので、あけた間隔で区切る
	constexpr float CoinDisplayGap = 36.0f;

	// 用意しておく火花の粒の数(個)。粒は使い回すので、同時に飛べる数の上限になる。
	// 足りなくなると、足りない分は出ない(SparkSystem::Emit)。実測: 樽に向かって撃ち続け、樽を壊しても、同時に使われたのは最大 76 粒か 77 粒だった。余裕を見て 128 にした
	constexpr int SparkPoolSize = 128;

	// 制限時間(秒)。経過時間がこれに届いたら、時間切れ
	constexpr float TimeLimitSeconds = 60.0f;

	// 残り時間の表示の設定。単位はピクセルで、座標は数字の表示と同じ(画面の中心が (0, 0)、x は右が正、y は上が正)
	// 数字の右端の、画面の右端からの余白(ピクセル)
	constexpr float TimeDisplayMarginRight = 24.0f;
	// 数字の上端の、画面の上端からの余白(ピクセル)。右上には Scene の文字が来ないので、小さくてよい
	constexpr float TimeDisplayMarginTop = 24.0f;
	// 数字1文字の高さ(ピクセル)
	constexpr float TimeDigitHeight = 48.0f;
	// 数字の桁数。制限時間が 60 秒なので、2桁(99 まで)
	constexpr int TimeDigitCount = 2;
	// 「TIME」の文字の板の大きさの倍率(アトラスの1マスに対する倍率)。画像(256 x 64)を、3/4 に縮めて出す
	constexpr float TimeLabelScale = 0.75f;
	// 「TIME」の画像そのものの幅(ピクセル)。アトラスのマスの中の、画像が占める幅(板は、マス全体の大きさなので、画像の幅とは違う)
	constexpr float TimeLabelImageWidth = 256.0f;
	// 「TIME」の文字と数字のあいだの間隔(ピクセル)
	constexpr float TimeLabelGap = 12.0f;
	// 残り時間がこの秒数以下になったら、数字を赤くして知らせる(秒)
	constexpr int TimeWarningSeconds = 10;
	// 残り時間の数字の色。画像の色に掛けられる。普通は白(画像のまま)で、知らせるときは緑と青を弱めて、黄色い数字を赤くする
	const Col4 TimeNormalColor(1.0f, 1.0f, 1.0f, 1.0f);
	const Col4 TimeWarningColor(1.0f, 0.2f, 0.2f, 1.0f);

	// 球1個ぶんの設定(位置と速度)
	struct BallParam
	{
		Vec3 position;	// 最初の位置(m)
		Vec3 velocity;	// 速度(m/秒)
	};

	// 敵1体ぶんの設定(最初の位置と、動きの設定)。BallParam と同じ形
	struct EnemyParam
	{
		Vec3 position;						// 最初の位置(m)
		EnemyMovementSettings settings;		// 動きの設定
		std::vector<Vec3> waypoints;		// STEP1: 巡回点(m)。空なら、巡回せずに待つ敵
	};

	// 回さない箱に指定する回転速度(度/秒)
	constexpr float NoSpin = 0.0f;

	// コンストラクタ。デバイスは、親クラス(ステージ)へ渡す
	GameStage::GameStage(ID3D12Device* pDevice) :
		Stage(pDevice)
	{
	}

	// デストラクタ。ここなら、NumberDisplay と SparkSystem の中身が見えるので、unique_ptr が消せる
	GameStage::~GameStage()
	{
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

		// ステージの中身を、役割ごとの関数で順に作る
		CreateFloor();
		CreateWall();
		CreateStairs();
		CreateRing();
		CreateGate();
		// 門の柱のあいだに、扉を置く
		const std::shared_ptr<Door> door = CreateDoor();
		CreateBalls();
		CreateCoins();
		CreateBarrels();
		// 動く床を作る。プレイヤーより前に作ること(理由は CreateMovingFloor に書いた)
		CreateMovingFloor();
		// プレイヤーを置く
		const std::shared_ptr<GameObject> player = CreatePlayer();
		// プレイヤーを、共有オブジェクトとして登録する。敵が、この名前(SharedKey::Player)で探せるようになる。
		// 同じ名前を2回登録すると例外になる。カメラや扉のように「作るときに相手を渡す」(SetTarget)形と違い、
		// 渡す相手を知らない物(敵)も、ステージに聞けば見つけられる
		SetSharedGameObject(SharedKey::Player, player);
		// カメラに、プレイヤーを追いかけさせる
		camera->SetTarget(player);
		// 扉に、近づいたかどうかを調べる相手を教える。カメラと同じく、プレイヤーを作ったあとで教える
		door->SetTarget(player);
		// 敵を置く
		CreateEnemies();
		// 画面の左上に、コインの数を画像の数字で出す(コインを置いたあとに作る。全部の数を使うため)
		CreateCoinDisplay();
		// 画面の右上に、残り時間を出す
		CreateTimeDisplay();
		// 火花の粒と光の板を用意する。板は、他の物の描かれ方に関わらないので、最後に作ってよい
		CreateSparks();
		// BGM を鳴らし始める。第2引数はくり返す回数で、XAUDIO2_LOOP_INFINITE なら、止めるまで何度でもくり返す。
		// 戻り値(鳴らしている音)は、OnDestroy で止めるために m_bgm に覚えておく
		m_bgm = BaseScene::Get()->GetXAudio2Manager()->Start(SoundKey::Bgm, XAUDIO2_LOOP_INFINITE, SoundSetting::BgmVolume);
	}

	// ステージが消えるときの後片付け
	void GameStage::OnDestroy()
	{
		// 作ったら片付ける。Start で鳴らし始めた BGM は、Stop で止めないと、ステージが消えたあとも鳴り続ける
		BaseScene::Get()->GetXAudio2Manager()->Stop(m_bgm);
		m_bgm.reset();
		// 親クラスの OnDestroy も呼ぶ。上書きすると親クラスの OnDestroy は呼ばれなくなる。
		// ステージの中の物たちの OnDestroy を呼んで回り、ステージを「消えた」状態にするのは親クラスの仕事なので、呼ばないとそれらが飛ばされる
		Stage::OnDestroy();
	}

	// 床を作る(同じ Box クラスで、薄くて大きな箱を置く)
	void GameStage::CreateFloor()
	{
		// 第1引数は箱に貼るテクスチャのキー。床には床用の模様を貼る。
		// 大きさは StageSettings.h の値。上面が FloorSetting::TopY になるよう、中心の Y は厚さの半分だけ下げる
		const float centerY = FloorSetting::TopY - FloorSetting::Thickness / 2.0f;
		AddGameObject<Box>(TextureKey::Floor, Vec3(0.0f, centerY, 0.0f), Vec3(FloorSetting::Width, FloorSetting::Thickness, FloorSetting::Depth), 0.0f, NoSpin);
	}

	// 箱を縦横に並べて壁を作る(二重ループ)
	void GameStage::CreateWall()
	{
		// 横列の真ん中が X=0 になるよう、一番左の箱の X を求める
		const float startX = -static_cast<float>(WallColumns - 1) * WallBoxSpacing / 2.0f;

		for (int row = 0; row < WallRows; ++row)
		{
			for (int column = 0; column < WallColumns; ++column)
			{
				// int のままだと整数の計算になるので、float に変換してから掛ける
				const float x = startX + static_cast<float>(column) * WallBoxSpacing;
				// 一番下の段の箱が床(Y=0)に乗るよう、箱の高さの半分を足す
				const float y = WallBoxSize / 2.0f + static_cast<float>(row) * WallBoxSpacing;
				AddGameObject<Box>(TextureKey::Wall, Vec3(x, y, WallPositionZ), Vec3(WallBoxSize, WallBoxSize, WallBoxSize), 0.0f, NoSpin);
			}
		}
	}

	// 段ごとに高い箱を並べて、階段を作る
	void GameStage::CreateStairs()
	{
		for (int step = 0; step < StairsStepCount; ++step)
		{
			// 何段目かに比例して高くする(0段目でも高さ0にならないよう +1 する)
			const float height = static_cast<float>(step + 1) * StairsStepHeight;
			const float x = StairsStartX + static_cast<float>(step) * StairsStepWidth;
			// 箱の中心は高さの半分なので、どの段も下の面が床(Y=0)に着く
			AddGameObject<Box>(TextureKey::Wall, Vec3(x, height / 2.0f, StairsPositionZ), Vec3(StairsStepWidth, height, StairsStepDepth), 0.0f, NoSpin);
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
			AddGameObject<Box>(TextureKey::Wall, Vec3(x, RingBoxHeight / 2.0f, z), Vec3(RingBoxThickness, RingBoxHeight, RingBoxLength), rotationYDegrees, NoSpin);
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
			AddGameObject<Box>(TextureKey::Wall, Vec3(GatePositionX, postCenterY, postZ), Vec3(GatePostSize, GateBeamBottomY, GatePostSize), 0.0f, NoSpin);
		}

		// 横木は、2本の柱の外側の端から端まで渡す。下面が GateBeamBottomY になるよう、中心は厚みの半分だけ上げる
		const float beamCenterY = GateBeamBottomY + GateBeamHeight / 2.0f;
		const float beamLength = GatePostSpacing + GatePostSize;
		AddGameObject<Box>(TextureKey::Wall, Vec3(GatePositionX, beamCenterY, GatePositionZ), Vec3(GatePostSize, GateBeamHeight, beamLength), 0.0f, NoSpin);
	}

	// 門の柱のあいだに、扉を置く
	std::shared_ptr<Door> GameStage::CreateDoor()
	{
		// 扉の大きさ。X(厚み)は柱と同じ。Y(高さ)は柱と同じで、横木の下面まで。
		// Z(幅)は、柱の中心どうしの間隔から、柱の太さを引いた長さ=柱と柱のあいだのすき間にちょうど入る長さ
		const float gapLength = GatePostSpacing - GatePostSize;
		const Vec3 size(GatePostSize, GateBeamBottomY, gapLength);
		// 閉じているときの中心。床に立つので、中心の高さは高さの半分。門の中心の位置に置く
		const Vec3 closedPosition(GatePositionX, GateBeamBottomY / 2.0f, GatePositionZ);
		return AddGameObject<Door>(closedPosition, size);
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

	// 階段の stepNumber 段目(1 から数える)の上に置くコインの位置(m)を返す
	Vec3 GameStage::CalculateStairsCoinPosition(int stepNumber) const
	{
		// X は、1段目が StairsStartX で、1段ごとに StairsStepWidth ずつ進む。
		// Y は、段の上面(何段目か × 1段の高さ)から CoinAboveStepY だけ上げる
		const float x = StairsStartX + static_cast<float>(stepNumber - 1) * StairsStepWidth;
		const float y = static_cast<float>(stepNumber) * StairsStepHeight + CoinAboveStepY;
		return Vec3(x, y, StairsPositionZ);
	}

	// コインを置く。位置を vector に入れておき、範囲 for で順に取り出して作る
	void GameStage::CreateCoins()
	{
		const std::vector<Vec3> coinPositions =
		{
			// 床の上
			Vec3(4.0f, CoinGroundY, -1.0f),		// 輪の外(東)
			Vec3(-4.0f, CoinGroundY, -1.0f),	// 輪の外(西)
			Vec3(0.0f, CoinGroundY, 3.2f),		// 輪と壁のあいだ
			Vec3(0.0f, CoinGroundY, 6.2f),		// 壁の裏側(まわりこむ)
			// 門の向こう側。扉が開くまでは、扉に阻まれて、門の手前からは取れない(門の下にあると、閉じた扉越しに取れてしまった)
			Vec3(8.0f, CoinGroundY, -1.0f),
			// 階段の1段目・3段目・5段目の上
			CalculateStairsCoinPosition(1),
			CalculateStairsCoinPosition(3),
			CalculateStairsCoinPosition(5),
			// ジャンプしないと取れない高さ
			Vec3(3.5f, CoinJumpY, 3.0f),		// 動く床の右端に乗ると取れる
			Vec3(-5.0f, CoinJumpY, -3.0f),
			// 壁の上。壁の奥寄りに置いて、動く床の端からは手が届かないようにした。動く床から壁の上へ歩いて渡ると取れる
			Vec3(0.0f, WallTopY + CoinAboveWallY, WallPositionZ + WallCoinOffsetZ),
		};

		// const 参照で受けると、コピーせずに読み取り専用で使える
		for (const Vec3& position : coinPositions)
		{
			AddGameObject<Coin>(position);
		}

		// 置いた枚数は、タグ(コインの印)を頼りに、ステージに探してもらって数える。
		// 上の vector の長さで数えると、別の場所で足したコインが数に入らない。タグで数えれば、数はいつも実際の枚数と合う
		std::vector<std::shared_ptr<GameObject>> coins;
		GetUsedTagObjectVec(TagKey::Coin, coins);
		m_coinTotal = static_cast<int>(coins.size());
	}

	// 左右に往復する動く床を作る
	void GameStage::CreateMovingFloor()
	{
		// 床は、プレイヤーより前に作る(OnCreate で CreatePlayer より前に呼ぶ)。
		// 1フレームの中では、ステージの一覧の前にある物から OnUpdate が呼ばれる。
		// 床が先に動けば、プレイヤーは、そのフレームの床の動きをすぐ読んで一緒に動ける。
		// 床が後だと、1フレーム前の動きを読むことになり、運ぶのが1フレーム遅れる(遅れは、1フレームに床が動く量=最大でも約 0.04m。実測では、どちらの順でも落ちなかった)。
		// 順番に頼る作りは、あとで物を足したときに壊れやすい。先に作るのは、遅れを最小にするため
		const float centerY = MovingFloorTopY - MovingFloorThickness / 2.0f;
		const Vec3 leftPosition(MovingFloorLeftX, centerY, MovingFloorCenterZ);
		const Vec3 rightPosition(MovingFloorRightX, centerY, MovingFloorCenterZ);
		const Vec3 size(MovingFloorWidthX, MovingFloorThickness, MovingFloorDepthZ);
		AddGameObject<MovingFloor>(leftPosition, rightPosition, size);
	}

	// 樽を置く。位置(底の中心。m)を vector に入れておき、範囲 for で順に取り出して作る
	void GameStage::CreateBarrels()
	{
		// 樽の原点は底なので、Y は床の上面の高さにする
		const std::vector<Vec3> barrelPositions =
		{
			Vec3(0.0f, FloorSetting::TopY, -2.6f),		// 輪の中。プレイヤーの最初の向き(-Z)の正面
			Vec3(2.0f, FloorSetting::TopY, 3.8f),		// 壁の手前
			Vec3(-8.0f, FloorSetting::TopY, -1.5f),		// 階段の近く
			Vec3(9.0f, FloorSetting::TopY, -1.0f),		// 門の向こう。扉が閉じていると弾が扉に止められ、開いていると弾が通って壊せる
		};

		// const 参照で受けると、コピーせずに読み取り専用で使える
		for (const Vec3& position : barrelPositions)
		{
			AddGameObject<Barrel>(position);
		}

		// 置いた個数を覚えておく。壊した数は、ここから「まだ壊れていない数」を引いて求める(CountBrokenBarrels)
		m_barrelTotal = static_cast<int>(barrelPositions.size());
	}

	// 集めたコインの数を、画面に出す文字列にして返す
	std::wstring GameStage::GetCoinText() const
	{
		// プレイヤーを置く前や、消えたあとは、聞く相手がいない(早期リターン)。
		// weak_ptr は、そのままでは使えない。lock() で shared_ptr を取り出し、相手がいなければ空になる
		const std::shared_ptr<Player> player = m_player.lock();
		if (!player)
		{
			return L"";
		}

		const int coinCount = player->GetCoinCount();
		std::wstringstream text;
		text << L"Coins: " << coinCount << L" / " << m_coinTotal;
		// 全部集めたら、文字を足して知らせる
		if (coinCount == m_coinTotal)
		{
			text << L"  ALL CLEAR!";
		}
		return text.str();
	}

	// 使用中の弾の数を、画面に出す文字列にして返す
	std::wstring GameStage::GetBulletText() const
	{
		// GetCoinText と同じ。プレイヤーを置く前や、消えたあとは、聞く相手がいない(早期リターン)
		const std::shared_ptr<Player> player = m_player.lock();
		if (!player)
		{
			return L"";
		}

		std::wstringstream text;
		text << L"Bullets: " << player->GetActiveBulletCount() << L" / " << player->GetBulletCount();
		return text.str();
	}

	// 敵の今の状態を、画面に出す文字列にして返す
	std::wstring GameStage::GetEnemyStateText() const
	{
		// GetCoinText と同じ。グループを作る前は、聞く相手がいない(早期リターン)。
		// 第2引数の false は「見つからなくても例外にしない」という意味(見つからなければ nullptr が返る)
		const std::shared_ptr<GameObjectGroup> enemyGroup = GetSharedObjectGroup(SharedKey::Enemies, false);
		if (!enemyGroup)
		{
			return L"";
		}

		// グループは weak_ptr の一覧。ResetCharacters と同じく、範囲 for で順に取り出し、lock() と dynamic_pointer_cast で Enemy にする
		std::wstringstream text;
		text << L"Enemies:";
		for (const std::weak_ptr<GameObject>& weakObject : enemyGroup->GetGroupVector())
		{
			const std::shared_ptr<Enemy> enemy = std::dynamic_pointer_cast<Enemy>(weakObject.lock());
			if (enemy)
			{
				text << L" " << enemy->GetStateName();
			}
		}
		return text.str();
	}

	// 位置から、火花を飛び散らせる
	void GameStage::EmitSparks(const Vec3& position, const SparkBurst& burst)
	{
		// 飛ばし方は SparkSystem が知っている。GameStage は、Bullet や Barrel の頼みを取り次ぐだけ
		m_sparkSystem->Emit(position, burst);
	}

	// 使用中の火花の粒の数を、画面に出す文字列にして返す
	std::wstring GameStage::GetSparkText() const
	{
		std::wstringstream text;
		text << L"Sparks: " << m_sparkSystem->GetActiveCount() << L" / " << m_sparkSystem->GetCount();
		return text.str();
	}

	// 毎フレーム、火花の粒を進める
	void GameStage::OnUpdate(double elapsedTime)
	{
		// 火花を進めるのは、板の OnUpdate2(カメラのほうへ向ける)より前でなければならない。
		// 1フレームの順番は、全オブジェクトの OnUpdate → ステージの OnUpdate(ここ) → 衝突判定 → 全オブジェクトの OnUpdate2 → ステージの OnUpdate2。
		// ステージの OnUpdate2 で進めると、板は進める前の位置を基準に向きを決めてしまい、向きが1フレーム遅れる(実測は カメラを動かさずに壁へ撃つと、板の向きとカメラのずれは最大 0.03 度が 0.4 度になった)
		m_sparkSystem->Update(static_cast<float>(elapsedTime));
		// 時間を進めて、ゲームが終わったかを調べる
		UpdateProgress(static_cast<float>(elapsedTime));
	}

	// 毎フレーム、集めたコインの数を、画面の数字に渡す
	void GameStage::OnUpdate2(double elapsedTime)
	{
		// 数(データ)は Player が持っていて、GameStage はそれを NumberDisplay に渡すだけ。NumberDisplay は、コインのことを知らない。
		// 表示のしかたを変えても(文字、画像、ほかの見た目)、数の持ち方(Player::GetCoinCount)は変えなくてよい。
		// OnUpdate2 で渡す理由は、1フレームの順番にある。
		// 全オブジェクトの OnUpdate → ステージの OnUpdate → 衝突判定(コインを拾うのはここ) → 全オブジェクトの OnUpdate2 → ステージの OnUpdate2。
		// OnUpdate で渡すと、コインを拾う前の数を渡すことになり、表示が1フレーム遅れる
		const std::shared_ptr<Player> player = m_player.lock();
		if (!player)
		{
			return;
		}
		// 敵に捕まっていたら、騎士も敵も最初の位置に戻す。
		// 捕まったかどうかは、衝突判定(コインを拾うのと同じ)で決まるので、そのあとのここで確かめると、そのフレームのうちに戻せる
		if (player->IsCaught())
		{
			ResetCharacters(player);
		}
		m_coinCountDisplay->SetValue(player->GetCoinCount());
		// 残り時間も渡す(色も、残りに合わせて変える)
		UpdateTimeDisplay();
	}

	// 騎士と、全部の敵を、最初の位置に戻す
	void GameStage::ResetCharacters(const std::shared_ptr<Player>& player)
	{
		player->ResetPosition();

		// 敵は、グループに入っている。グループは GameObject の weak_ptr の一覧なので、lock() で取り出し、
		// もう無ければ飛ばす。Enemy として扱うために dynamic_pointer_cast する(Enemy でなければ nullptr)
		const std::shared_ptr<GameObjectGroup> enemyGroup = GetSharedObjectGroup(SharedKey::Enemies);
		for (const std::weak_ptr<GameObject>& weakObject : enemyGroup->GetGroupVector())
		{
			const std::shared_ptr<Enemy> enemy = std::dynamic_pointer_cast<Enemy>(weakObject.lock());
			if (enemy)
			{
				enemy->ResetPosition();
			}
		}
	}

	// 残り時間の数字を更新する。残りが少なくなったら、数字の色も変える
	void GameStage::UpdateTimeDisplay()
	{
		// 切り上げて渡すので、0.5 秒残っていれば「1」と出る(0 になる前に、時間切れで結果へ移る)
		const int remainingSeconds = static_cast<int>(std::ceil(TimeLimitSeconds - m_elapsedSeconds));
		m_timeDisplay->SetValue(remainingSeconds);
		// 残りが TimeWarningSeconds 以下なら赤、そうでなければ白
		m_timeDisplay->SetColor(remainingSeconds <= TimeWarningSeconds ? TimeWarningColor : TimeNormalColor);
	}

	// 画面の左上に、コインの数を画像の数字で出す。集めた数と、全部の数を並べる
	void GameStage::CreateCoinDisplay()
	{
		// 左上の角 (-ScreenWidth / 2, ScreenHeight / 2) から、余白だけ内側に入った位置が、集めた数の左上。
		// y は上が正なので、上端から下へ離すときは引き算になる
		const float left = -ScreenWidth / 2.0f + CoinDisplayMarginLeft;
		const float top = ScreenHeight / 2.0f - CoinDisplayMarginTop;
		m_coinCountDisplay = std::make_unique<NumberDisplay>(GetThis<Stage>(), Vec2(left, top), CoinDigitCount, CoinDigitHeight);

		// 全部の数は、集めた数の右どなりに、間隔をあけて置く
		const float totalLeft = left + m_coinCountDisplay->GetWidth() + CoinDisplayGap;
		m_coinTotalDisplay = std::make_unique<NumberDisplay>(GetThis<Stage>(), Vec2(totalLeft, top), CoinDigitCount, CoinDigitHeight);
		// 全部の数は、コインを置いたあとで決まり、ゲーム中は変わらない。ここで1回だけ渡す
		m_coinTotalDisplay->SetValue(m_coinTotal);
	}

	// 火花の粒と光の板を、まとめて用意する
	void GameStage::CreateSparks()
	{
		// 板をステージに作ってもらうので、ステージ(自分)を渡す。OnCreate の中なので、GetThis が使える
		m_sparkSystem = std::make_unique<SparkSystem>();
		m_sparkSystem->Create(GetThis<Stage>(), SparkPoolSize);
	}

	// プレイヤーを置いて、置いたプレイヤーを返す
	std::shared_ptr<GameObject> GameStage::CreatePlayer()
	{
		// モデルの原点は足元なので、床に立たせるときは Y を0にする。
		// 今回は床より高い所から落とすので、PlayerStartY の高さに置く。
		// 輪の中心(X=0、Z=-1)に置くと、輪の箱や動く球と重ならない
		const std::shared_ptr<Player> player = AddGameObject<Player>(Vec3(0.0f, PlayerStartY, RingCenterZ));
		m_player = player;
		return player;
	}

	// 敵を置く。位置と設定を vector に入れておき、範囲 for で順に取り出して作る。6体に増やして、グループに入れる
	void GameStage::CreateEnemies()
	{
		// 敵のグループを作る。ステージに、SharedKey::Enemies の名前で登録される(同じ名前を2回作ると例外)。
		// 敵を作る前に作っておく。入れる先が無いと、IntoGroup できない
		const std::shared_ptr<GameObjectGroup> enemyGroup = CreateSharedObjectGroup(SharedKey::Enemies);

		// 敵の動きの設定。メンバの既定値が「ふつうの敵」なので、何も書き換えなければ、それがそのまま入る。
		// 速い敵と遅い敵は、ふつうの敵の設定をコピーして、変えたい値だけ書き換える
		const EnemyMovementSettings normalSettings;
		EnemyMovementSettings fastSettings = normalSettings;
		fastSettings.maxSpeed = 1.8f;
		EnemyMovementSettings slowSettings = normalSettings;
		slowSettings.maxSpeed = 1.0f;

		// STEP1: 巡回の道筋。6 体のうち 2 体だけが巡回する。どちらも 4 点のループで、最後の点の次は最初の点に戻る。
		// 壁・階段・門・樽・動く球と重ならない場所にした。最初の点は、その敵の出発点
		const std::vector<Vec3> westRoute =
		{
			Vec3(-7.5f, FloorSetting::TopY, -3.0f),
			Vec3(-4.5f, FloorSetting::TopY, -3.0f),
			Vec3(-4.5f, FloorSetting::TopY, -0.5f),
			Vec3(-6.5f, FloorSetting::TopY, -0.5f),
		};
		const std::vector<Vec3> eastRoute =
		{
			Vec3(5.5f, FloorSetting::TopY, 4.0f),
			Vec3(7.0f, FloorSetting::TopY, 4.0f),
			Vec3(7.0f, FloorSetting::TopY, 1.5f),
			Vec3(5.5f, FloorSetting::TopY, 1.5f),
		};

		// 敵の原点は足元なので、Y は床の上面の高さにする。
		// 騎士の出発点(輪の中心 X=0, Z=-1)から 7m 以上離した。壁・階段・門・樽・動く球とも重ならない場所にした
		const std::vector<EnemyParam> enemyParams =
		{
			{ Vec3(-7.5f, FloorSetting::TopY, -3.0f), normalSettings, westRoute },		// 階段の手前(西)。巡回する
			{ Vec3(5.5f, FloorSetting::TopY, 4.0f), normalSettings, eastRoute },		// 壁の東の外側。巡回する
			{ Vec3(-6.0f, FloorSetting::TopY, 5.5f), normalSettings },		// 壁の西の外側
			{ Vec3(8.5f, FloorSetting::TopY, 3.0f), normalSettings },		// 門の向こう(東)の奥
			{ Vec3(5.0f, FloorSetting::TopY, 6.0f), fastSettings },		// 壁の東の外側の、さらに奥(速い敵)
			{ Vec3(8.5f, FloorSetting::TopY, -3.8f), slowSettings },		// 門の向こう(東)の手前(遅い敵)
		};

		// const 参照で受けると、コピーせずに読み取り専用で使える
		for (const EnemyParam& param : enemyParams)
		{
			// 位置と一緒に、その敵の設定も渡す(引数が増えても、構造体 1 つで済む)。
			// 作った敵を、グループに入れる(グループの持ち物は weak_ptr なので、敵の持ち主はステージの一覧のまま)。
			// 捕まったときに全員を戻すためにも、仲間を避けるためにも、このグループを使う
			enemyGroup->IntoGroup(AddGameObject<Enemy>(param.position, param.settings, param.waypoints));
		}
	}

	// 画面の右上に、残り時間を「TIME 60」のように出す
	void GameStage::CreateTimeDisplay()
	{
		// 数字の幅は高さの半分。右端から余白と数字の幅だけ内側に入った所が、数字の左端
		const float digitsWidth = static_cast<float>(TimeDigitCount) * TimeDigitHeight * DigitWidthPerHeight;
		const float digitsLeft = ScreenWidth / 2.0f - TimeDisplayMarginRight - digitsWidth;
		const float top = ScreenHeight / 2.0f - TimeDisplayMarginTop;
		m_timeDisplay = std::make_unique<NumberDisplay>(GetThis<Stage>(), Vec2(digitsLeft, top), TimeDigitCount, TimeDigitHeight);

		// 「TIME」の文字は、数字の左どなりに置く。板の中心は、数字の左端から間隔と幅の半分だけ左で、数字の中心と同じ高さ
		const float labelWidth = TimeLabelImageWidth * TimeLabelScale;
		const float labelCenterX = digitsLeft - TimeLabelGap - labelWidth / 2.0f;
		const float labelCenterY = top - TimeDigitHeight / 2.0f;
		AddGameObject<ImageSprite>(UiCell::TimeLabel, Vec2(labelCenterX, labelCenterY), TimeLabelScale);

		// 最初の表示は、制限時間いっぱい
		m_timeDisplay->SetValue(static_cast<int>(TimeLimitSeconds));
	}

	// 経過時間を進めて、ゲームが終わったかを調べる
	void GameStage::UpdateProgress(float deltaSeconds)
	{
		// 終わったあとは、何もしない(早期リターン)。結果のステージへ切り替えるのは、1回だけにする
		if (m_phase != GamePhase::Playing)
		{
			return;
		}

		m_elapsedSeconds += deltaSeconds;

		// プレイヤーがいなければ、集めた数が分からない(GetCoinText と同じ早期リターン)
		const std::shared_ptr<Player> player = m_player.lock();
		if (!player)
		{
			return;
		}

		// 全部集めたらクリア、そうでなくて時間が尽きたら時間切れ。同じフレームに両方が起きたら、クリアにする(先に調べるので)
		const int coinCount = player->GetCoinCount();
		if (coinCount >= m_coinTotal)
		{
			FinishGame(GameEnding::Cleared, coinCount);
		}
		else if (m_elapsedSeconds >= TimeLimitSeconds)
		{
			FinishGame(GameEnding::TimeUp, coinCount);
		}
	}

	// 壊した樽の数(個)を数える
	int GameStage::CountBrokenBarrels() const
	{
		// 壊れた樽は、次のフレームの最初にステージの一覧から消える(RemoveGameObject)。
		// 一覧の中の「壊れている樽」を数えると、もう消えた分が数えられない。
		// そこで、一覧に残っている「まだ壊れていない樽」を数え、置いた個数から引く
		int aliveCount = 0;
		for (const std::shared_ptr<GameObject>& object : GetGameObjectVec())
		{
			// 本当に樽なら dynamic_pointer_cast が成功し、箱やコインなら nullptr になる
			const std::shared_ptr<Barrel> barrel = std::dynamic_pointer_cast<Barrel>(object);
			if (barrel && !barrel->IsBroken())
			{
				++aliveCount;
			}
		}
		return m_barrelTotal - aliveCount;
	}

	// 点数を計算する。コインと壊した樽の点に、クリアしたときだけ、残り時間の点を足す。1つあたりの点は ScoreSettings.h
	static int CalculateScore(GameEnding ending, int coinCount, int barrelCount, float remainingSeconds)
	{
		int score = coinCount * ScoreSetting::CoinPoints + barrelCount * ScoreSetting::BarrelPoints;
		if (ending == GameEnding::Cleared)
		{
			// 残り時間は小数なので、切り捨てて整数の秒にしてから掛ける
			score += static_cast<int>(remainingSeconds) * ScoreSetting::TimeBonusPerSecond;
		}
		return score;
	}

	// ゲームを終えて、結果のステージへ切り替える
	void GameStage::FinishGame(GameEnding ending, int coinCount)
	{
		// 先に「終わった」状態にしてから切り替える
		m_phase = GamePhase::Finished;

		// 結果のステージへ渡す値をまとめる。かかった時間は、制限時間を超えた分(最後のフレームの端数)を切り捨てる
		GameResult result;
		result.ending = ending;
		result.coinCount = coinCount;
		result.coinTotal = m_coinTotal;
		result.elapsedSeconds = std::clamp(m_elapsedSeconds, 0.0f, TimeLimitSeconds);
		// 壊した樽の数と、点数も渡す。残り時間は、制限時間からかかった時間を引いて求める
		result.barrelCount = CountBrokenBarrels();
		result.score = CalculateScore(ending, coinCount, result.barrelCount, TimeLimitSeconds - result.elapsedSeconds);

		// タイトルからゲームへ切り替えたときと同じ。古いステージ(このゲーム)の OnDestroy が呼ばれ、結果のステージが作られる。
		// 追加の引数(result)は、結果のステージのコンストラクタに渡る。グローバル変数に置かずに、次のステージへ値を渡せる
		BaseScene::Get()->ResetActiveStage<ResultStage>(m_pDevice, result);
	}

}
// end namespace basecross
