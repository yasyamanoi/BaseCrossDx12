/*!
@file ResourceKeys.h
@brief リソース(テクスチャ・メッシュ・モデル・アニメーション)のキーをまとめたヘッダ
*/


#pragma once
#include <string>
// std::vector を使う
#include <vector>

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
		// 武器に貼る模様(weapons_bits_texture.png。KayKit の武器の素材が共通で使う1枚の画像)
		inline const std::wstring Weapons = L"WEAPONS_TX";
		// 樽に貼る模様(dungeon_texture.png。KayKit のダンジョンの素材が共通で使う1枚の画像)
		inline const std::wstring Dungeon = L"DUNGEON_TX";
		// 矢印の模様(arrow.png。画像の上が矢印の先。背景は透明)
		inline const std::wstring Arrow = L"ARROW_TX";
		// 剣閃の模様(trail.png。黒い背景に、横へ流れる筋。左が新しい側、上が刃の付け根)
		inline const std::wstring Trail = L"TRAIL_TX";
		// 縦に流れる筋(energy.png。黒い背景。上下も左右もつながる)
		inline const std::wstring Energy = L"ENERGY_TX";
		// ふちをぼかした横線が1本(line.png。黒い背景)。魔法陣の画像をこれに替え、V に何回も繰り返すと、同じ太さの線が並ぶ
		inline const std::wstring Line = L"LINE_TX";
		// 太さと間隔の違う横線が並ぶ模様(line_pattern.png。黒い背景。上下がつながる)
		inline const std::wstring LinePattern = L"LINE_PATTERN_TX";
		// 下が明るく、上へ炎のすじが薄くなる模様(aura.png。黒い背景。左右がつながる)
		inline const std::wstring Aura = L"AURA_TX";
	}

	// STEP7: 空の箱の6面の画像ファイル(media/Textures の中の Skybox フォルダ)。
	// ファイル名は、面の向きを表す X, Y, Z まわりの角度(度)を3けたずつ書き、_ でつないでいる。
	// X は上を向く角度が正で、090_000_000 が上(空)、270_000_000 が下(地面)。
	// X が 000 の4枚は横の面で、Y の 000, 090, 180, 270 が、順に前・右・後ろ・左。これは箱を回す前の、画像の中での向き(前が +Z、右が +X、上が +Y)で、
	// ステージの中では、箱全体を Y 軸まわりに -90 度回している(GameStage.cpp の SkyYawDegrees。STEP6)ので、前の面は左(-X)に来る。
	// 名前(拡張子なし)は、テクスチャのキーにもそのまま使う
	namespace SkyboxFile
	{
		// 画像を入れているフォルダ
		inline const std::wstring Folder = L"Skybox\\";
		// 6面のファイル名(拡張子なし)
		inline const std::vector<std::wstring> FaceNames =
		{
			L"000_000_000",
			L"000_090_000",
			L"000_180_000",
			L"000_270_000",
			L"090_000_000",
			L"270_000_000",
		};
	}

	// メッシュのキー。立方体と球は、ライブラリが最初から登録している
	namespace MeshKey
	{
		inline const std::wstring Cube = L"DEFAULT_CUBE";
		inline const std::wstring Sphere = L"DEFAULT_SPHERE";
		// 自分で頂点を並べて作る、看板のメッシュ(Scene で RegisterMesh する)
		inline const std::wstring ArrowBoard = L"ARROW_BOARD";
		// STEP2: 空の箱の面に使う四角形(Scene で RegisterMesh して、6枚で使い回す)
		inline const std::wstring SkyboxFace = L"SKYBOX_FACE";
	}

	// モデルのキー(Scene で RegisterModel するときと、モデルを使うときの名前)。
	// 武器のモデルは、キーをここに書かず、ファイル名(WeaponData の modelFile)をキーにする
	namespace ModelKey
	{
		// プレイヤーの騎士(Knight.fbx)
		inline const std::wstring Player = L"PLAYER_MODEL";
		// 樽(barrel_small.fbx)
		inline const std::wstring Barrel = L"BARREL_MODEL";
	}

	// ステージに名前を付けて登録しておく物の名前(第25回の SharedKey と同じ書き方)。
	// Stage::CreateSharedObjectGroup で作るときと、Stage::GetSharedObjectGroup で探すときの名前。
	// グループの名前は、共有オブジェクトの名前とは別の入れ物なので、同じ名前でも重ならない
	namespace SharedKey
	{
		// 拾える武器の集まり(グループ)。名前を Sword ではなく Weapons にしているのは、片手剣も両手剣も、同じグループに入れるため。
		// 武器は、自分でこのグループに入る(Weapon::OnCreate)。探す側は、グループの中から選ぶ
		inline const std::wstring Weapons = L"WEAPONS_GROUP";
		// 軌道のアーチ(1つだけなので、グループではなくオブジェクトとして登録する)。ThrowArc が自分で登録し、Player が探す
		inline const std::wstring ThrowArc = L"THROW_ARC";
		// 剣閃を描くゲームオブジェクト(1つだけ)。WeaponTrailRenderer が自分で登録し、Player が探す
		inline const std::wstring WeaponTrails = L"WEAPON_TRAILS";
	}

	// ボーンの名前。モデルのファイルの中に入っている名前そのもの。
	// アニメーションのキーと同じく、書き間違えると実行したときに例外になるので、名前を書くのはここだけにする
	namespace BoneKey
	{
		// 右手に物を持たせるための、手の位置にあるボーン
		inline const std::wstring RightHand = L"handslot.r";
		// 上半身の根もとのボーン。このボーンとその先(胸・両腕・頭)が上半身で、腰と両脚は含まれない
		inline const std::wstring UpperBody = L"spine";
	}

	// タグの名前(GameObject::AddTag で付けて、FindTag で見分ける)。
	// 文字列を直接書くと、打ち間違えても実行するまで気づけないので、ここにまとめる
	namespace TagKey
	{
		// 落ちたら片付ける物の印。床の下の領域(FallZone)は、この印が付いた物だけをステージから外す。
		// 付けるのは、物理で動く物(Dynamic の箱・樽。投げた球)。騎士と、転がっている球(Ball)には付けない
		inline const std::wstring RemoveOnFall = L"REMOVE_ON_FALL";
		// 騎士の印。投げた球が、当たった相手が騎士かどうかを見分ける
		inline const std::wstring Player = L"PLAYER";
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
