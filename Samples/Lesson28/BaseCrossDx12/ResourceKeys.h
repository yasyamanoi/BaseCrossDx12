/*!
@file ResourceKeys.h
@brief リソース(テクスチャ・メッシュ・モデル・アニメーション)のキーをまとめたヘッダ
*/


#pragma once
#include <string>

namespace basecross
{
	// テクスチャのキー(Scene で登録するときと、SetBaseTexture で使うときの名前)
	// 文字列を直接あちこちに書くと、打ち間違えても実行するまで気づけない。
	// 名前付き定数にしておけば、打ち間違えはコンパイルエラーになる
	// 文字列の定数は std::wstring にする。ヘッダに置く変数には inline を付ける(C++17)。
	// inline が無いと、このヘッダを読み込んだ .cpp ごとに別々の変数ができてしまう。
	// inline を付ければ、プログラム全体で1つの変数にまとまる
	namespace TextureKey
	{
		inline const std::wstring Wall = L"WALL_TX";
		inline const std::wstring Floor = L"FLOOR_TX";
		inline const std::wstring Ball = L"BALL_TX";
		// プレイヤー(騎士のモデル)に貼る模様(knight_texture.png)
		inline const std::wstring Player = L"PLAYER_TX";
		// コインと樽に貼る模様(dungeon_texture.png)。2つが同じ画像を使うので、名前は画像の中身に合わせた
		inline const std::wstring Dungeon = L"DUNGEON_TX";
		// 画面に出す数字の画像(number.png)。0 から 9 までの数字が、左から順に並んでいる
		inline const std::wstring Number = L"NUMBER_TX";
		// 弾の光の画像(point.png)。中心が白く、外へ向かって黒くなる円形のグラデーション。media/Textures に置いてある
		inline const std::wstring Point = L"POINT_TX";
		// STEP4: 敵が騎士を追っているとき、頭上に出す「!」の画像(alert.png。64 x 64。背景は透明で、赤い「!」)。media/Textures に置いてある
		inline const std::wstring Alert = L"ALERT_TX";
		// UI の画像(タイトルのロゴ、案内、結果の見出しなど)を1枚にまとめたアトラス(ui_atlas.png。2048 x 768)。media/Textures に置いてある
		inline const std::wstring UiAtlas = L"UI_ATLAS_TX";
		// 敵(スケルトン)のモデルに貼る模様(skeleton_texture.png)。media/Models に置いてある
		inline const std::wstring Skeleton = L"SKELETON_TX";
	}

	// メッシュのキー(立方体と球はライブラリが最初から登録している。正方形の板は Scene で作って登録する)
	namespace MeshKey
	{
		inline const std::wstring Cube = L"DEFAULT_CUBE";
		inline const std::wstring Sphere = L"DEFAULT_SPHERE";
		// 一辺 1m の正方形の板(頂点の色は白)。弾の光・火花・体力ゲージ・「!」の板に使う
		inline const std::wstring ColorSquare = L"COLOR_SQUARE_MESH";
	}

	// モデルのキー(Scene で RegisterModel するときと、モデルを使うときの名前)
	namespace ModelKey
	{
		// プレイヤーの騎士(Knight.fbx)
		inline const std::wstring Player = L"PLAYER_MODEL";
		// コイン(coin.fbx)
		inline const std::wstring Coin = L"COIN_MODEL";
		// 樽(barrel_small.fbx)
		inline const std::wstring Barrel = L"BARREL_MODEL";
		// 敵のスケルトン(Skeleton_Minion.fbx)
		inline const std::wstring Enemy = L"ENEMY_MODEL";
	}

	// 共有オブジェクト(ステージに名前を付けて登録しておく物)の名前。
	// Stage::SetSharedGameObject で登録するときと、Stage::GetSharedGameObject で探すときの名前。
	// 文字列なので、打ち間違えると実行するまで気づけない。名前付き定数にしておく
	namespace SharedKey
	{
		// プレイヤー(騎士)。敵が、追いかける相手を探すときに使う
		inline const std::wstring Player = L"PLAYER_SHARED";
		// 敵の全員のグループ(Stage::CreateSharedObjectGroup で作る、同じ種類の物の一覧)。敵が、仲間を探すときに使う。
		// グループの名前の置き場は、共有オブジェクトとは別の入れ物なので、同じ名前でも重ならない(今回は、文字列も変えてある)
		inline const std::wstring Enemies = L"ENEMIES_GROUP";
	}

	// 音(wav)のキー(Scene で RegisterWav するときと、Start で鳴らすときの名前)。
	// テクスチャやモデルと同じく、文字列を直接あちこちに書くと、打ち間違えても実行するまで気づけない。名前付き定数にしておく。
	// 効果音は SE(Sound Effect)と略す
	namespace SoundKey
	{
		// 弾を撃つ音(shot.wav)
		inline const std::wstring Shot = L"SHOT_SE";
		// 跳ぶ音(jump.wav)
		inline const std::wstring Jump = L"JUMP_SE";
		// 弾が何かに当たった音(hit.wav)
		inline const std::wstring Hit = L"HIT_SE";
		// 樽が壊れる音(break.wav)
		inline const std::wstring Break = L"BREAK_SE";
		// コインを拾う音(coin.wav)
		inline const std::wstring Coin = L"COIN_SE";
		// 扉が開くときと閉まるときの音(open.wav。同じ音を使う)
		inline const std::wstring Door = L"DOOR_SE";
		// ステージの BGM(bgm1.wav)。効果音ではないので、SE ではなく BGM と付ける
		inline const std::wstring Bgm = L"STAGE_BGM";
		// タイトルと結果の BGM(bgm2.wav)。2つの画面で同じ曲を使う
		inline const std::wstring MenuBgm = L"MENU_BGM";
	}

	// タグ(オブジェクトの種類を表す名前)。GameObject::AddTag で付け、FindTag で調べる。
	// タグも文字列なので、書き間違えると実行するまで気づけない。名前付き定数にしておけば、打ち間違えはコンパイルエラーになる
	namespace TagKey
	{
		inline const std::wstring Coin = L"Coin";
	}

	// アニメーションのキー。テクスチャやモデルのキーと違い、Scene で付けた名前ではなく、
	// アニメーションのファイルの中に入っている名前(クリップ名)そのもの。
	// 書き間違えるとコンパイルは通り、実行したときに例外になる。そこで、名前を書くのはここだけにして、
	// 動きを差し替えたいときも、ここの1行を直すだけで済むようにする
	namespace AnimationKey
	{
		// 待機
		inline const std::wstring Idle = L"Idle_A";
		// 歩き
		inline const std::wstring Walk = L"Walking_A";
		// 走り
		inline const std::wstring Run = L"Running_A";
		// 空中にいるときの姿勢(跳んでいるときも、落ちているときも使う。繰り返し再生する)
		inline const std::wstring Air = L"Jump_Idle";
	}
}
// end namespace basecross
