/*!
@file StageLoader.cpp
@brief ステージのファイルを読んで、置く物のデータの並びにする関数 実体
*/

#include "stdafx.h"
#include "StageLoader.h"
// STEP5: JSON を読む(nlohmann/json)
#include "JsonInclude.h"
// ファイルを1行ずつ読む(std::ifstream)
#include <fstream>
// ファイルの場所を表す(std::filesystem::path)
#include <filesystem>
// STEP3: 数値に読めないときの例外(std::invalid_argument・std::out_of_range)
#include <stdexcept>
// STEP3: 有限の数かを調べる(std::isfinite)
#include <cmath>

namespace basecross
{
	// このファイルの中だけで使う関数は、無名の名前空間に入れる(ほかの .cpp から見えない)
	namespace
	{
		// 列を区切る文字
		constexpr char Delimiter = ',';
		// STEP3: 例外のメッセージに書く、投げた場所の名前
		const std::wstring FunctionName = L"LoadPlacementsFromCsv()";
		// STEP3: 列の名前(0 始まりの列の番号で引く)。メッセージで、どの列がおかしいかを示すのに使う
		const char* const ColumnNames[] = { "kind", "x", "y", "z", "vx", "vy", "vz" };
		// STEP3: 球(Ball)の列の数(kind,x,y,z,vx,vy,vz)と、そのほかの種類の列の数(kind,x,y,z)
		constexpr size_t BallColumnCount = 7;
		constexpr size_t OtherColumnCount = 4;

		// 文字列の前後の、空白・タブ・改行を取り除く。
		// 行の最後に '\r' が残るのは、Windows の改行(\r\n)のファイルを、std::getline が '\n' だけで切るため
		std::string Trim(const std::string& text)
		{
			const char* spaces = " \t\r\n";
			const size_t begin = text.find_first_not_of(spaces);
			if (begin == std::string::npos)
			{
				return std::string();
			}
			const size_t end = text.find_last_not_of(spaces);
			return text.substr(begin, end - begin + 1);
		}

		// 1行を、Delimiter で列に分ける。空の列も、1つの列として数える("a,,b" は3列)
		std::vector<std::string> SplitCells(const std::string& line)
		{
			std::vector<std::string> cells;
			size_t begin = 0;
			while (true)
			{
				const size_t delimiter = line.find(Delimiter, begin);
				if (delimiter == std::string::npos)
				{
					// 最後の列
					cells.push_back(Trim(line.substr(begin)));
					break;
				}
				cells.push_back(Trim(line.substr(begin, delimiter - begin)));
				begin = delimiter + 1;
			}
			return cells;
		}

		// STEP3: 文字列を、数値(float)として最後まで読む。読めたら true を返して value に入れる。
		// std::stof だけでは足りない。"1.5abc" のように、数値のあとに文字が続いても、読めたところまで(1.5)を返して、残りを黙って捨てる。
		// 第2引数で、何文字読めたかを受け取って、文字列の長さと比べる。
		// "nan" や "inf" も stof は読むので、有限の数かどうかも調べる(位置が無限大だと、物理が壊れる)
		bool TryParseFloat(const std::string& text, float& value)
		{
			try
			{
				size_t usedCount = 0;
				const float parsed = std::stof(text, &usedCount);
				if (usedCount != text.size() || !std::isfinite(parsed))
				{
					return false;
				}
				value = parsed;
				return true;
			}
			// 数値として読めない文字列(空の列を含む)
			catch (const std::invalid_argument&)
			{
				return false;
			}
			// float に収まらない大きさ
			catch (const std::out_of_range&)
			{
				return false;
			}
		}

		// STEP3: CSV の間違いを、ファイル名と行の番号つきの例外にして投げる。
		// メッセージは3つの文字列に分ける(BaseException の形)。1つ目は何が起きたか(ファイル名・行の番号・間違いの内容)、
		// 2つ目はその行の文字、3つ目は投げた場所。ライブラリの例外の書き方に合わせた。
		// 必ず例外を投げて、呼び出し元に戻らない関数なので、[[noreturn]] を付けて、そのことを伝える
		[[noreturn]] void ThrowCsvError(const std::filesystem::path& filePath, int lineNumber, const std::wstring& what, const std::string& lineText)
		{
			throw BaseException(
				filePath.filename().wstring() + L" の " + std::to_wstring(lineNumber) + L" 行目: " + what,
				Util::Utf8toRetWstring(lineText),
				FunctionName
			);
		}
	}

	// STEP5: JSON を読むための、このファイルの中だけで使う道具
	namespace
	{
		// 長い名前を短くする
		using Json = nlohmann::json;
		// STEP5: 例外のメッセージに書く、投げた場所の名前
		const std::wstring JsonFunctionName = L"LoadPlacementsFromJson()";

		// STEP5: 1つの要素の中身が間違っているときの知らせ。nlohmann の例外ではなく、こちらで見つけた間違いを運ぶ(メッセージは日本語)。
		// 要素ごとの try の中で投げて、すぐ下の catch で、何番目の要素かを付けて BaseException にする
		struct ElementError
		{
			std::wstring what;
		};

		// STEP5: JSON の間違いを、BaseException にして投げる(STEP3 の ThrowCsvError と同じ3つの文字列の形)。
		// where は「どこか」(例: placements の 3 番目の要素)、what は何がおかしいか、detail は元の文字(要素の JSON)か nlohmann のメッセージ
		[[noreturn]] void ThrowJsonError(const std::filesystem::path& filePath, const std::wstring& where, const std::wstring& what, const std::wstring& detail)
		{
			throw BaseException(
				filePath.filename().wstring() + L" の " + where + L": " + what,
				detail,
				JsonFunctionName
			);
		}

		// STEP5: JSON の数値を float にする。
		// JSON は 3 でも 3.0 でも数値なので、get<float>() で足りる。文字列("1")は、nlohmann が型の例外(type_error)を投げる。
		// 数値でも、float に収まらない大きさ(1e300)は無限大になるので、有限かどうかを調べる(CSV の TryParseFloat と同じ理由)
		float ReadFloat(const Json& value)
		{
			const float result = value.get<float>();
			if (!std::isfinite(result))
			{
				throw ElementError{ L"float に収まらない大きさの数値です" };
			}
			return result;
		}

		// STEP5: オブジェクトの key の値(数値3つの配列)を Vec3 にする。
		// at() は、キーが無いと out_of_range を投げる(operator[] は、キーが無いと黙って null を足すので使わない)
		Vec3 ReadVec3(const Json& element, const char* key)
		{
			const Json& array = element.at(key);
			if (!array.is_array() || array.size() != 3)
			{
				throw ElementError{ Util::Utf8toRetWstring(key) + L" は、数値3つの配列 [x, y, z] で書いてください" };
			}
			// 引数の中で ReadFloat を3回呼ぶと、呼ぶ順番が決まっていない(C++ の決まり)ので、x・y・z は順に文に分ける
			const float x = ReadFloat(array[0]);
			const float y = ReadFloat(array[1]);
			const float z = ReadFloat(array[2]);
			return Vec3(x, y, z);
		}

		// STEP5: 要素1つ({ "kind": ..., "position": [...] })を、StagePlacement にする。
		// 種類の名前は、CSV と同じ TryParsePlacementKind で決める(ファイルの形式が違っても、名前は同じ)
		StagePlacement ReadPlacement(const Json& element)
		{
			if (!element.is_object())
			{
				throw ElementError{ L"要素は { } で囲んだオブジェクトで書いてください" };
			}
			const std::string kindName = element.at("kind").get<std::string>();
			PlacementKind kind;
			if (!TryParsePlacementKind(kindName, kind))
			{
				throw ElementError{ L"知らない種類です: " + Util::Utf8toRetWstring(kindName) + L"(Player・Sword・Barrel・Ball のどれか)" };
			}
			StagePlacement placement{ kind, ReadVec3(element, "position") };
			// 速さを持つのは球だけ。球以外の要素に velocity があっても、読まない(球以外は、省略できる)
			if (kind == PlacementKind::Ball)
			{
				placement.velocity = ReadVec3(element, "velocity");
			}
			return placement;
		}
	}

	bool TryParsePlacementKind(const std::string& name, PlacementKind& kind)
	{
		if (name == "Player")
		{
			kind = PlacementKind::Player;
		}
		else if (name == "Sword")
		{
			kind = PlacementKind::Sword;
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

	// CSV のファイルを読む。
	// 1行目は見出し。'#' で始まる行はコメント、空の行と一緒に読み飛ばす。
	// 列は kind,x,y,z で、球(Ball)だけ vx,vy,vz の3列が続く。
	// STEP3: ファイルの書き間違いは、例外にして知らせる。例外のメッセージには、ファイル名と行の番号と、何がおかしいかを入れる
	std::vector<StagePlacement> LoadPlacementsFromCsv(const std::wstring& path)
	{
		// ファイルを開く。パスは wstring(UTF-16)なので、std::filesystem::path に包んで渡す。
		// こうすれば、日本語を含むパスでも、標準の書き方のまま開ける
		const std::filesystem::path filePath(path);
		std::ifstream file{ filePath };
		// STEP3: 開けなかったとき(ファイルが無い・名前が違う)は、ここで例外にする。
		// 黙って空の並びを返すと、あとで「プレイヤーが無い」という別のエラーになり、原因がファイル名だと気づけない
		if (!file)
		{
			throw BaseException(L"ステージのファイルを開けません", path, FunctionName);
		}

		std::vector<StagePlacement> placements;
		std::string line;
		bool isHeader = true;
		// STEP3: 今読んでいる行の番号(1 から)。コメントや空の行も数える(エディタの行の番号と合わせる)
		int lineNumber = 0;
		// 1行ずつ読む。読めなくなったら(最後の行まで読んだら)、ループが終わる
		while (std::getline(file, line))
		{
			++lineNumber;
			// 1行目は、列の名前を書いた見出しなので使わない
			if (isHeader)
			{
				isHeader = false;
				continue;
			}

			const std::string text = Trim(line);
			if (text.empty() || text[0] == '#')
			{
				continue;
			}

			// STEP3: この行の間違いを、行の番号つきで投げる(以降の判定で使う)
			const auto fail = [&](const std::wstring& what)
			{
				ThrowCsvError(filePath, lineNumber, what, text);
			};

			const std::vector<std::string> cells = SplitCells(text);
			PlacementKind kind;
			// STEP3: 知らない種類は、読み飛ばさずに例外にする(綴りの間違いに気づけるように)
			if (!TryParsePlacementKind(cells[0], kind))
			{
				fail(L"知らない種類です: " + Util::Utf8toRetWstring(cells[0]) + L"(Player・Sword・Barrel・Ball のどれか)");
			}

			// STEP3: 列の数は、種類で決まる。足りないまま読むと範囲の外を見る。多いと、書き間違いを黙って捨てることになる
			const size_t expectedCount = (kind == PlacementKind::Ball) ? BallColumnCount : OtherColumnCount;
			if (cells.size() != expectedCount)
			{
				fail(L"列の数が違います(" + Util::Utf8toRetWstring(cells[0]) + L" は " + std::to_wstring(expectedCount) + L" 列のはずですが、この行は " + std::to_wstring(cells.size()) + L" 列)");
			}

			// STEP3: 番号の列を数値にする。読めなければ、どの列の何という値かを示して例外にする
			const auto number = [&](size_t index)
			{
				float value = 0.0f;
				if (!TryParseFloat(cells[index], value))
				{
					fail(L"数値に読めない値があります(" + Util::Utf8toRetWstring(ColumnNames[index]) + L" の列: \"" + Util::Utf8toRetWstring(cells[index]) + L"\")");
				}
				return value;
			};

			// 引数の中で number を3回呼ぶと、呼ぶ順番が決まっていない(C++ の決まり)ので、x・y・z は順に文に分ける
			const float x = number(1);
			const float y = number(2);
			const float z = number(3);
			StagePlacement placement{ kind, Vec3(x, y, z) };
			if (kind == PlacementKind::Ball)
			{
				const float vx = number(4);
				const float vy = number(5);
				const float vz = number(6);
				placement.velocity = Vec3(vx, vy, vz);
			}
			placements.push_back(placement);
		}
		return placements;
	}

	// STEP5: JSON のファイルを読む。形は { "placements": [ { "kind": "Ball", "position": [x, y, z], "velocity": [vx, vy, vz] }, ... ] }。
	// トップを配列([ ... ])ではなく、"placements" を持つオブジェクトにしたのは、あとで項目(例: ステージの名前・床の大きさ)を足せるようにするため。
	// 配列にしてしまうと、項目を足すときに、ファイルの形そのものを変えることになる。
	// 間違いは、STEP3 と同じく BaseException にして投げる。nlohmann の例外(json::exception)は、ここで受け止めて、外へは出さない。
	// 外へ出すと、呼ぶ側が nlohmann の型を知らないと扱えず、ダイアログにも出ない(BaseException でないため)
	std::vector<StagePlacement> LoadPlacementsFromJson(const std::wstring& path)
	{
		const std::filesystem::path filePath(path);
		std::ifstream file{ filePath };
		if (!file)
		{
			throw BaseException(L"ステージのファイルを開けません", path, JsonFunctionName);
		}

		// ファイル全体を読んで JSON にする。書き方が間違っている(カンマ忘れ・括弧の閉じ忘れなど)と、parse_error が投げられる。
		// メッセージに、間違いの位置(行・列)が入っている
		Json root;
		try
		{
			root = Json::parse(file);
		}
		catch (const Json::parse_error& e)
		{
			ThrowJsonError(filePath, L"全体", L"JSON の書き方が間違っています", Util::Utf8toRetWstring(e.what()));
		}

		// トップは { "placements": [ ... ] }。キーが無い・配列でないときは、どこがおかしいかを示す
		if (!root.is_object() || !root.contains("placements") || !root["placements"].is_array())
		{
			ThrowJsonError(filePath, L"全体", L"{ \"placements\": [ ... ] } の形で書いてください", L"");
		}

		std::vector<StagePlacement> placements;
		const Json& elements = root["placements"];
		for (size_t index = 0; index < elements.size(); ++index)
		{
			const Json& element = elements[index];
			// 何番目の要素かは、1 から数える(エディタの行の番号と同じ数え方)
			const std::wstring where = L"placements の " + std::to_wstring(index + 1) + L" 番目の要素";
			// 要素の元の文字。メッセージの2つ目に付ける。dump() は、JSON として書けない文字があると例外を投げるので、replace で置き換える
			const std::wstring text = Util::Utf8toRetWstring(element.dump(-1, ' ', false, Json::error_handler_t::replace));
			try
			{
				placements.push_back(ReadPlacement(element));
			}
			// キーが無い(例: "position" を "postion" と書いた)
			catch (const Json::out_of_range& e)
			{
				ThrowJsonError(filePath, where, L"必要なキーがありません(" + Util::Utf8toRetWstring(e.what()) + L")", text);
			}
			// 値の型が違う(例: 数値のところに文字列)
			catch (const Json::type_error& e)
			{
				ThrowJsonError(filePath, where, L"値の型が違います(" + Util::Utf8toRetWstring(e.what()) + L")", text);
			}
			// こちらで見つけた間違い(知らない種類・配列の長さなど)
			catch (const ElementError& e)
			{
				ThrowJsonError(filePath, where, e.what, text);
			}
		}
		return placements;
	}
}
// end namespace basecross
