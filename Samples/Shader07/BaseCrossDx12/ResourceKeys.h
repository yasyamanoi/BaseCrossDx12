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
		// 剣に貼る模様(weapons_bits_texture.png。KayKit の武器の素材が共通で使う1枚の画像)
		inline const std::wstring Weapons = L"WEAPONS_TX";
		// 樽に貼る模様(dungeon_texture.png。KayKit のダンジョンの素材が共通で使う1枚の画像)
		inline const std::wstring Dungeon = L"DUNGEON_TX";
		// 溶けて消える箱のノイズの画像(Noise.png)
		inline const std::wstring Noise = L"NOISE_TX";
		// 粒に貼る画像(火花。point.png)
		inline const std::wstring Spark = L"SPARK_TX";
		// 爆発のコマ送りの画像(explosion.png。4 x 4 コマ)
		inline const std::wstring Explosion = L"EXPLOSION_TX";
		// 跡の画像(decals.png。2 x 2 コマ: 焦げ跡・ひび・左足・右足)
		inline const std::wstring Decals = L"DECALS_TX";
		// 詠唱の魔法陣の画像(cast_circle.png。白黒で、白い所が光る)
		inline const std::wstring CastCircle = L"CAST_CIRCLE_TX";
	}

	// メッシュのキー(ライブラリが最初から登録している立方体と球と、Scene で作る板と粒の正方形)
	namespace MeshKey
	{
		inline const std::wstring Cube = L"DEFAULT_CUBE";
		inline const std::wstring Sphere = L"DEFAULT_SPHERE";
		// 板のメッシュ(Scene で作って RegisterMesh するときと、Board が SetBaseMesh で指定するときの名前)
		inline const std::wstring Board = L"BOARD_MESH";
		// 粒の板(一辺 1m の正方形)
		inline const std::wstring Particle = L"PARTICLE_MESH";
	}

	// シェーダーのファイル名(PNTShaderDraw に渡す)。
	// .cso は、ビルドで Shaders フォルダの .hlsl から作られるファイル(例: VSLit.hlsl から VSLit.cso)。
	// 置き場所は media/Shaders に決まっていて、PNTShaderDraw が App::GetShadersDir() を前に付けて読む。ここに書くのはファイル名だけ。
	// フォルダを固定にしたのは、ビルドで作られる .cso は、必ず media/Shaders に出るから。
	// フォルダをここに入れないのは、App::GetShadersDir() が実行時に決まる値で、ヘッダの定数には入れられないから。
	// ファイル名の文字列を直接あちこちに書くと、打ち間違えても実行するまで気づけない(テクスチャのキーと同じ)
	namespace ShaderFile
	{
		// 板の頂点シェーダーとピクセルシェーダー
		inline const std::wstring VSBoard = L"VSBoard.cso";
		inline const std::wstring PSBoard = L"PSBoard.cso";
		// 位置と法線を変換するだけの頂点シェーダー(Lit)。VS はいろいろな PS と組み合わせられる
		inline const std::wstring VSLit = L"VSLit.cso";
		// 材質の色だけで描くピクセルシェーダー(Lit)。画像・光・影・霧で描く
		inline const std::wstring PSLit = L"PSLit.cso";
		// ノイズで溶けるピクセルシェーダー(Dissolve)
		inline const std::wstring PSDissolve = L"PSDissolve.cso";
		// 影のパスで使う頂点シェーダー(どの物にも使える既定)と、UV も渡す頂点シェーダー、溶けた所を抜くピクセルシェーダー
		inline const std::wstring VSShadowBasic = L"VSShadowBasic.cso";
		inline const std::wstring VSShadowUV = L"VSShadowUV.cso";
		inline const std::wstring PSDissolveShadow = L"PSDissolveShadow.cso";
		// インスタンス描画の頂点シェーダー。箱ごとのデータ(バッファ)から、位置・法線を作る
		inline const std::wstring VSInstanceLit = L"VSInstanceLit.cso";
		// インスタンス描画の影用の頂点シェーダー
		inline const std::wstring VSInstanceShadow = L"VSInstanceShadow.cso";
		// 箱ごとの溶けるしきい値も渡す、影用の頂点シェーダー
		inline const std::wstring VSInstanceShadowUV = L"VSInstanceShadowUV.cso";
		// 粒の頂点シェーダーとピクセルシェーダー
		inline const std::wstring VSParticle = L"VSParticle.cso";
		inline const std::wstring PSParticle = L"PSParticle.cso";
		// 面に重ねる物を描くピクセルシェーダー
		inline const std::wstring PSSurface = L"PSSurface.cso";
		// 画面全体を覆う三角形を作る頂点シェーダーと、画面全体に霧を重ねるピクセルシェーダー
		inline const std::wstring VSFullScreen = L"VSFullScreen.cso";
		inline const std::wstring PSFog = L"PSFog.cso";
		// 半透明の球のピクセルシェーダー(Lit に、画面と同じ霧を足したもの)
		inline const std::wstring PSLitFog = L"PSLitFog.cso";
		// STEP2: 空の頂点シェーダーとピクセルシェーダー
		inline const std::wstring VSSky = L"VSSky.cso";
		inline const std::wstring PSSky = L"PSSky.cso";
	}

	// モデルのキー(Scene で RegisterModel するときと、モデルを使うときの名前)
	namespace ModelKey
	{
		// プレイヤーの騎士(Knight.fbx)
		inline const std::wstring Player = L"PLAYER_MODEL";
		// 剣(sword_B.fbx)
		inline const std::wstring Sword = L"SWORD_MODEL";
		// 樽(barrel_small.fbx)
		inline const std::wstring Barrel = L"BARREL_MODEL";
	}

	// ステージに名前を付けて登録しておく物の名前(第25回の SharedKey と同じ書き方)。
	// Stage::CreateSharedObjectGroup で作るときと、Stage::GetSharedObjectGroup で探すときの名前。
	// グループの名前は、共有オブジェクトの名前とは別の入れ物なので、同じ名前でも重ならない
	namespace SharedKey
	{
		// 拾える武器の集まり(グループ)。名前を Sword ではなく Weapons にしているのは、後の章で武器が増えても、そのまま使うため。
		// 武器は、自分でこのグループに入る(Sword::OnCreate)。探す側は、グループの中から選ぶ
		inline const std::wstring Weapons = L"WEAPONS_GROUP";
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
		// 付けるのは、物理で動く物(Dynamic の箱・樽)。騎士と球には付けない
		inline const std::wstring RemoveOnFall = L"REMOVE_ON_FALL";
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
		// 剣を片手で斜めに振り下ろす(Rig_Medium_CombatMelee.fbx。長さ 1.0 秒。1回だけ再生する)
		inline const std::wstring Attack = L"Melee_1H_Attack_Slice_Diagonal";
	}
}
// end namespace basecross
