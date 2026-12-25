/*!
@file StageLoader.cpp
@brief ステージのファイルを読んで、置く物のデータの並びにする関数 実体
*/

#include "stdafx.h"
#include "StageLoader.h"
// STEP6: JSON を読むときに使う関数
#include "JsonUtil.h"

namespace basecross
{
	// このファイルの中だけで使う関数は、無名の名前空間に入れる(ほかの .cpp から見えない)
	namespace
	{
		// 例外のメッセージに書く、投げた場所の名前
		const std::wstring FunctionName = L"LoadPlacementsFromJson()";

		// 種類の名前("Ball" など)から、種類を求める。知らない名前なら false を返す
		bool TryParsePlacementKind(const std::string& name, PlacementKind& kind)
		{
			if (name == "Player")
			{
				kind = PlacementKind::Player;
			}
			else if (name == "Weapon")
			{
				kind = PlacementKind::Weapon;
			}
			else if (name == "Barrel")
			{
				kind = PlacementKind::Barrel;
			}
			else if (name == "Ball")
			{
				kind = PlacementKind::Ball;
			}
			else
			{
				return false;
			}
			return true;
		}

		// 要素1つ({ "kind": ..., "position": [...] })を、StagePlacement にする。
		// 種類の名前は、TryParsePlacementKind で決める
		StagePlacement ReadPlacement(const Json& element)
		{
			const std::string kindName = element.at("kind").get<std::string>();
			PlacementKind kind;
			if (!TryParsePlacementKind(kindName, kind))
			{
				throw JsonElementError{ L"知らない種類です: " + Util::Utf8toRetWstring(kindName) + L"(Player・Weapon・Barrel・Ball のどれか)" };
			}
			StagePlacement placement{ kind, ReadVec3(element, "position") };
			// STEP2: どの武器かは "weapon" に名前で書く。名前があるかは、武器の一覧を持つ側(GameStage)が調べる
			if (kind == PlacementKind::Weapon)
			{
				placement.weaponName = ReadWString(element, "weapon");
			}
			// 速さを持つのは球だけ。球以外の要素に velocity があっても、読まない(球以外は、省略できる)
			if (kind == PlacementKind::Ball)
			{
				placement.velocity = ReadVec3(element, "velocity");
			}
			return placement;
		}
	}

	// JSON のファイルを読む。形は { "placements": [ { "kind": "Ball", "position": [x, y, z], "velocity": [vx, vy, vz] }, ... ] }。
	// トップを配列([ ... ])ではなく、"placements" を持つオブジェクトにしたのは、あとで項目(例: ステージの名前・床の大きさ)を足せるようにするため。
	// 配列にしてしまうと、項目を足すときに、ファイルの形そのものを変えることになる。
	// 間違いは、BaseException にして投げる(JsonUtil の関数が受け持つ)
	std::vector<StagePlacement> LoadPlacementsFromJson(const std::wstring& path)
	{
		const std::filesystem::path filePath(path);
		const Json root = ReadJsonFile(filePath, FunctionName);

		std::vector<StagePlacement> placements;
		ForEachJsonElement(filePath, root, "placements", FunctionName, [&](const Json& element)
		{
			placements.push_back(ReadPlacement(element));
		});
		return placements;
	}
}
// end namespace basecross
