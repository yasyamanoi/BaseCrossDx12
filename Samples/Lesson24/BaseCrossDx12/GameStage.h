/*!
@file GameStage.h
@brief ゲームステージクラス
*/


#pragma once
#include "stdafx.h"


namespace basecross {

	// 画面の数字を出す入れ物と、火花の粒の入れ物。unique_ptr で持つだけなので、名前だけを伝える前方宣言にした。
	// (以前は NumberDisplay.h と SparkSystem.h をここで読み込んでいたので、それらを直すたびに、GameStage.h を読む .cpp がすべて作り直しになっていた)
	// 詳しい中身は GameStage.cpp で読み込む
	class NumberDisplay;
	class SparkSystem;
	// 火花の飛び散り方の設定。EmitSparks の引数に参照で使うだけなので、これも前方宣言でよい。詳しい中身は GameStage.cpp で読み込む
	struct SparkBurst;

	// 集めたコインの数を聞くために持つ。詳しい中身は GameStage.cpp で読み込む
	class Player;
	// 扉を作る関数の戻り値に使う。詳しい中身は GameStage.cpp で読み込む
	class Door;
	// STEP4: 敵を覚える入れ物(weak_ptr の vector)の型に使う。詳しい中身は GameStage.cpp で読み込む
	class Enemy;
	// ゲームの終わり方(クリアか時間切れか)。FinishGame の引数に使う。詳しい中身は GameStage.cpp で読み込む。
	// 値(Cleared など)を使わず、名前だけを使うので、enum class も前方宣言できる
	enum class GameEnding;

	//--------------------------------------------------------------------------------------
	// ゲームステージ
	//--------------------------------------------------------------------------------------
	class GameStage : public Stage
	{
	public:
		// コンストラクタとデストラクタは、GameStage.cpp に書く。
		// unique_ptr は、消すときに中身の型の大きさが要る。ここ(ヘッダ)に書くと、NumberDisplay と SparkSystem の中身を、この .h でも読み込まなければならなくなる
		GameStage(ID3D12Device* pDevice);

		virtual ~GameStage();

		//構築時処理
		virtual void OnCreate()override;

		// ステージが消えるときに呼ばれる。鳴らし始めた BGM を止める
		virtual void OnDestroy()override;

		//カメラをを得る
		virtual std::shared_ptr<Camera> GetCamera() const override
		{
			return m_camera;
		}

		//ライトセットを得る
		virtual std::shared_ptr<LightSet> GetLightSet() const override
		{
			return m_lightSet;
		}

		//カメラとライト更新
		virtual void UpdateCameraLight(double elapsedTime)override
		{
			m_camera->OnUpdate(elapsedTime);
			m_lightSet->OnUpdate(elapsedTime);
		}

		// 毎フレーム、火花の粒を進める
		virtual void OnUpdate(double elapsedTime)override;

		// 毎フレーム、集めたコインの数を、画面の数字に渡す。STEP4: 敵に捕まったかも、ここで確かめる
		virtual void OnUpdate2(double elapsedTime)override;

		// 集めたコインの数を、画面に出す文字列にして返す(例: "Coins: 3 / 10")。Scene が呼ぶ
		std::wstring GetCoinText() const;

		// 使用中の弾の数を、画面に出す文字列にして返す(例: "Bullets: 3 / 16")。Scene が呼ぶ
		std::wstring GetBulletText() const;

		// 位置(m)から、設定(burst)のとおりに火花を飛び散らせる。弾が何かに当たったときと、樽が壊れたときに、Bullet と Barrel が呼ぶ
		void EmitSparks(const Vec3& position, const SparkBurst& burst);

		// 使用中の火花の粒の数を、画面に出す文字列にして返す(例: "Sparks: 12 / 128")。Scene が呼ぶ
		std::wstring GetSparkText() const;

	private :
		// ゲームの進み具合。遊んでいる間は Playing、終わって結果のステージへ切り替えたあとは Finished。
		// 切り替えは、Playing のときの1回だけにする(Finished になったら、もう切り替えない)
		enum class GamePhase
		{
			Playing,
			Finished,
		};

		// ステージを役割ごとに分けた関数(OnCreate から順に呼ぶ)
		// 床を作る
		void CreateFloor();
		// 箱の壁を作る
		void CreateWall();
		// 階段を作る
		void CreateStairs();
		// 円周上に並ぶ箱の輪を作る
		void CreateRing();
		// 2本の柱と横木でできた門を作る
		void CreateGate();
		// 門の柱のあいだに、近づくと開く扉を置く。近づいたかを調べる相手(プレイヤー)を後から教えるため、作った扉を返す
		std::shared_ptr<Door> CreateDoor();
		// 球を置く
		void CreateBalls();
		// コインを置く
		void CreateCoins();
		// 階段の stepNumber 段目(1 から数える)の上に置くコインの位置(m)を返す
		Vec3 CalculateStairsCoinPosition(int stepNumber) const;
		// 樽を置く
		void CreateBarrels();
		// 左右に往復する動く床を作る。プレイヤーより前に作る必要がある
		void CreateMovingFloor();
		// プレイヤーを置く。カメラに追いかけさせるため、作ったプレイヤーを返す
		std::shared_ptr<GameObject> CreatePlayer();
		// STEP1: 敵を置く
		void CreateEnemies();
		// 画面の左上に、コインの数を画像の数字で出す
		void CreateCoinDisplay();
		// 火花の粒と光の板を、まとめて用意する
		void CreateSparks();
		// 画面の右上に、残り時間を出す
		void CreateTimeDisplay();

		// 壊した樽の数(個)を数える
		int CountBrokenBarrels() const;

		// STEP4: 騎士と、全部の敵を、最初の位置に戻す(敵に捕まったときに呼ぶ)
		void ResetCharacters(const std::shared_ptr<Player>& player);

		// 残り時間の数字を更新する。残りが少なくなったら、数字の色も変える。毎フレーム、OnUpdate2 から呼ぶ
		void UpdateTimeDisplay();

		// 経過時間を進めて、ゲームが終わったかを調べる。毎フレーム、OnUpdate から呼ぶ
		void UpdateProgress(float deltaSeconds);
		// ゲームを終えて、結果のステージへ切り替える。
		// どう終わったか(ending)と、集めた数(coinCount)を、結果のステージへ渡す
		void FinishGame(GameEnding ending, int coinCount);

		std::shared_ptr<Camera> m_camera;
		std::shared_ptr<LightSet> m_lightSet;

		// 集めた数を聞くために覚えておく。プレイヤーの持ち主はステージの一覧で、GameStage は見ているだけなので weak_ptr にする
		// (以前は shared_ptr で、一覧と同じものを指して持っていた)
		std::weak_ptr<Player> m_player;

		// STEP4: 置いた敵。全員を最初の位置に戻すために覚えておく。m_player と同じ理由で、持ち主はステージの一覧なので weak_ptr にする
		std::vector<std::weak_ptr<Enemy>> m_enemies;

		// 置いたコインの枚数(枚)
		int m_coinTotal = 0;

		// 置いた樽の個数(個)。壊した数を数えるときの元になる
		int m_barrelTotal = 0;

		// 集めた数を出す、画像の数字。NumberDisplay は作るときにステージが要るが、GameStage のコンストラクタの時点では、
		// ステージはまだ使える状態でない。そのため、BulletPool のように値で持たず、OnCreate で作る unique_ptr で持つ。
		// 持ち主は GameStage だけなので、shared_ptr ではなく unique_ptr にする
		std::unique_ptr<NumberDisplay> m_coinCountDisplay;
		// 全部の数を出す、画像の数字
		std::unique_ptr<NumberDisplay> m_coinTotalDisplay;

		// 火花の粒をまとめて飛ばす入れ物。板をステージに作ってもらうので、GameStage のコンストラクタの時点では作れない。
		// NumberDisplay と同じ理由で、OnCreate で作る unique_ptr で持つ。持ち主は GameStage だけ
		std::unique_ptr<SparkSystem> m_sparkSystem;

		// 鳴らしている BGM。止めるときに、どの音かを Stop に教えるために覚えておく
		std::shared_ptr<SoundItem> m_bgm;

		// ゲームの進み具合。最初は遊んでいる
		GamePhase m_phase = GamePhase::Playing;

		// ゲームを始めてからの経過時間(秒)
		float m_elapsedSeconds = 0.0f;

		// 残り時間を出す、画像の数字。NumberDisplay と同じ理由で、OnCreate で作る unique_ptr で持つ
		std::unique_ptr<NumberDisplay> m_timeDisplay;
	};

}
//end namespace basecross
