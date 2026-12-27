/*!
@file WeaponData.h
@brief 武器のデータ(武器種の振り方と、武器1本ぶんの値)
*/


#pragma once
#include "stdafx.h"
#include <string>
#include <vector>

namespace basecross
{
	// 値は media/Stages/weapons.json に書き、WeaponLoader が読み込む。JSON にはコメントを書けないので、値の決め方をここに残す。
	// ・hitWindowStart / hitWindowEnd(攻撃が当たる時間)は、経過時間を 1/60 秒に固定して、剣先の位置を1フレームずつ記録して決めた。
	//   片手剣(OneHanded): 0.33 まで振り上げて構え、0.47 までの8フレームで一気に振り下ろす(剣先は1フレームに最大 0.69m)。そのあとは 0.05m 以下しか動かない。
	//   両手剣(TwoHanded): 0.37 まで振りかぶり、0.54 で剣先が床まで下がる(1フレームに最大約 1.2m)。そのあとは 0.1m 以下しか動かない
	// ・tipModelY / bladeBaseModelY は、モデルの頂点の Y(倍率を掛ける前)。片手剣の鍔は Y=8 から 23.43 まで。
	//   両手剣は、柄が -43 から 25、鍔が 26 から 44、その上に刃の無い部分があって、刃は 79 から始まる
	// ・hitMargin は刃の幅の半分ほど、restHeight は厚みの半分
	// ・片手剣の gripPosition は、柄の真ん中あたりが手に合うように、手のボーンの Y 軸(剣の長い向き)に沿って 0.08m ずらした値。
	//   両手剣は、右手を柄の真ん中に合わせ、両手の構え(Melee_2H_Idle)の左手が鍔の上の刃の無い部分に来る位置にして、
	//   剣の長い向きが左手を通るように、約 15 度傾けた
	// ・STEP7: trailColor は剣閃の色(赤・緑・青。0 以上)。加算で描くので、後ろの色に足される。片手剣は青白、両手剣はだいだいにした。
	//   透明度は、ファイルには書かず、WeaponTrail が決める
	// ・STEP7: trailSeconds は剣閃が残る秒数(0 より大きく MaxTrailSeconds 以下)。長いほど帯が長く残る。
	//   片手剣は 0.15、大きく振る両手剣は 0.25 にした

	// STEP7: 剣閃が残る秒数の上限。刃は毎フレーム1つ覚えるので、長くするほど、覚える数が増える。
	// 覚える数は WeaponTrail::MaxRecordCount(256)までで、超えた分は古い物から外す。毎秒 256 フレームを超えると、
	// 1.0 秒ぶんは覚えきれず、帯の古い側が、残る秒数より早く切れる(例外にはならない)
	inline constexpr float MaxTrailSeconds = 1.0f;

	// 武器種(振り方)。同じ武器種の武器は、振る動きと、攻撃が当たる時間を共有する
	struct WeaponStyle
	{
		std::wstring name;				// 武器種の名前。武器は、この名前で武器種を指す
		std::wstring attackClip;		// 振る動き(アニメーションのファイルの中の名前)
		double hitWindowStart = 0.0;	// 攻撃が当たり始める時刻(振る動き全体を 0 から 1 とした値)
		double hitWindowEnd = 0.0;		// 攻撃が当たり終わる時刻(同じ)
		std::wstring idleClip;			// 持っている間、上半身に重ねる構えの動き。空なら、構えは無い
	};

	// 武器1本ぶんの値。武器ごとにクラスを分けず、違いはこの値だけで表す
	struct WeaponData
	{
		std::wstring name;				// 武器の名前。ステージのファイルは、この名前で武器を指す
		std::wstring styleName;			// 使う武器種の名前
		std::wstring modelFile;			// media/Models の中のモデルのファイル名。モデルを登録するキーにも使う
		float scale = 1.0f;				// モデルを縮める倍率
		float tipModelY = 0.0f;			// 剣先の Y(モデルの座標。倍率を掛ける前)
		float bladeBaseModelY = 0.0f;	// 刃の付け根の Y(同じ)
		float hitMargin = 0.0f;			// 当たりの余裕(m)
		float restHeight = 0.0f;		// 床に置くときに、中心を床から浮かせる高さ(m)
		Vec3 gripPosition;				// 手に持たせるときの、手のボーンからの位置(m。ボーンの向きに沿った軸で測る)
		Vec3 gripRotationDegrees;		// 同じく向き(度。X・Y・Z軸まわり)
		Vec3 trailColor;				// STEP7: 剣閃の色(赤・緑・青)
		float trailSeconds = 0.0f;		// STEP7: 剣閃が残る秒数
	};

	// 武器種と武器の一覧
	struct WeaponCatalog
	{
		std::vector<WeaponStyle> styles;
		std::vector<WeaponData> weapons;

		// 名前が name の武器を返す。無ければ nullptr
		const WeaponData* FindWeapon(const std::wstring& name) const
		{
			for (const WeaponData& data : weapons)
			{
				if (data.name == name)
				{
					return &data;
				}
			}
			return nullptr;
		}

		// 名前が name の武器種を返す。無ければ nullptr
		const WeaponStyle* FindStyle(const std::wstring& name) const
		{
			for (const WeaponStyle& style : styles)
			{
				if (style.name == name)
				{
					return &style;
				}
			}
			return nullptr;
		}
	};
}
// end namespace basecross
