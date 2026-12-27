/*!
@file WeaponLoader.cpp
@brief 武器のファイル(weapons.json)を読んで、武器の一覧にする関数 実体
*/

#include "stdafx.h"
#include "WeaponLoader.h"
// JSON を読むときに使う関数
#include "JsonUtil.h"

namespace basecross
{
	// このファイルの中だけで使う関数は、無名の名前空間に入れる(ほかの .cpp から見えない)
	namespace
	{
		// 例外のメッセージに書く、投げた場所の名前
		const std::wstring FunctionName = L"LoadWeaponsFromJson()";

		// 武器種1つ分を読む。idleClip(構えの動き)は、書かなくてもよい
		WeaponStyle ReadStyle(const Json& element)
		{
			WeaponStyle style;
			style.name = ReadWString(element, "name");
			style.attackClip = ReadWString(element, "attackClip");
			style.hitWindowStart = element.at("hitWindowStart").get<double>();
			style.hitWindowEnd = element.at("hitWindowEnd").get<double>();
			// 逆に書くと、どの時刻も当てはまらず、何にも当たらない武器になって、原因に気づきにくい
			if (style.hitWindowStart >= style.hitWindowEnd)
			{
				throw JsonElementError{ L"hitWindowStart は hitWindowEnd より小さくしてください" };
			}
			if (element.contains("idleClip"))
			{
				style.idleClip = ReadWString(element, "idleClip");
			}
			return style;
		}

		// 武器1本分を読む
		WeaponData ReadWeapon(const Json& element)
		{
			WeaponData data;
			data.name = ReadWString(element, "name");
			data.modelFile = ReadWString(element, "model");
			data.styleName = ReadWString(element, "style");
			data.scale = ReadFloat(element.at("scale"));
			data.tipModelY = ReadFloat(element.at("tipModelY"));
			data.bladeBaseModelY = ReadFloat(element.at("bladeBaseModelY"));
			data.hitMargin = ReadFloat(element.at("hitMargin"));
			data.restHeight = ReadFloat(element.at("restHeight"));
			data.gripPosition = ReadVec3(element, "gripPosition");
			data.gripRotationDegrees = ReadVec3(element, "gripRotationDegrees");
			// STEP7: 剣閃の色と、残る秒数
			data.trailColor = ReadVec3(element, "trailColor");
			// 負の色を加算で描くと、後ろの色を足す計算が成り立たないので、受け付けない
			if (data.trailColor.x < 0.0f || data.trailColor.y < 0.0f || data.trailColor.z < 0.0f)
			{
				throw JsonElementError{ L"trailColor の値は 0 以上にしてください" };
			}
			data.trailSeconds = ReadFloat(element.at("trailSeconds"));
			// 0 以下では帯が出ず、濃さの計算(時間 ÷ 残る秒数)も成り立たない
			if (data.trailSeconds <= 0.0f || data.trailSeconds > MaxTrailSeconds)
			{
				throw JsonElementError{ L"trailSeconds は 0 より大きく、1.0 以下にしてください" };
			}
			return data;
		}
	}

	// 武器のファイルを読む。形は { "styles": [ ... ], "weapons": [ ... ] }
	WeaponCatalog LoadWeaponsFromJson(const std::wstring& path)
	{
		const std::filesystem::path filePath(path);
		const Json root = ReadJsonFile(filePath, FunctionName);

		WeaponCatalog catalog;
		// 武器は武器種を名前で指すので、武器種を先に読む
		ForEachJsonElement(filePath, root, "styles", FunctionName, [&](const Json& element)
		{
			const WeaponStyle style = ReadStyle(element);
			// 同じ名前が2つあると、後ろの方は使われないまま、気づけない
			if (catalog.FindStyle(style.name))
			{
				throw JsonElementError{ L"同じ名前の武器種があります: " + style.name };
			}
			catalog.styles.push_back(style);
		});
		ForEachJsonElement(filePath, root, "weapons", FunctionName, [&](const Json& element)
		{
			const WeaponData data = ReadWeapon(element);
			if (catalog.FindWeapon(data.name))
			{
				throw JsonElementError{ L"同じ名前の武器があります: " + data.name };
			}
			if (!catalog.FindStyle(data.styleName))
			{
				throw JsonElementError{ L"知らない武器種です: " + data.styleName };
			}
			catalog.weapons.push_back(data);
		});
		return catalog;
	}
}
// end namespace basecross
