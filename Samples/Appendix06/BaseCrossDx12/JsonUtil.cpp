/*!
@file JsonUtil.cpp
@brief JSON のファイルを読むときに、何度も使う関数 実体
*/

#include "stdafx.h"
#include "JsonUtil.h"
// ファイルを読む(std::ifstream)
#include <fstream>
// 有限の数かを調べる(std::isfinite)
#include <cmath>

namespace basecross
{
	// STEP6: JSON の間違いを、BaseException にして投げる
	void ThrowJsonError(const std::filesystem::path& filePath, const std::wstring& where, const std::wstring& what, const std::wstring& detail, const std::wstring& functionName)
	{
		throw BaseException(
			filePath.filename().wstring() + L" の " + where + L": " + what,
			detail,
			functionName
		);
	}

	// ファイル全体を読んで JSON にする
	Json ReadJsonFile(const std::filesystem::path& filePath, const std::wstring& functionName)
	{
		std::ifstream file{ filePath };
		if (!file)
		{
			throw BaseException(L"ファイルを開けません", filePath.wstring(), functionName);
		}

		// 書き方が間違っている(カンマ忘れ・括弧の閉じ忘れなど)と、parse_error が投げられる。
		// メッセージに、間違いの位置(行・列)が入っている
		try
		{
			return Json::parse(file);
		}
		catch (const Json::parse_error& e)
		{
			ThrowJsonError(filePath, L"全体", L"JSON の書き方が間違っています", Util::Utf8toRetWstring(e.what()), functionName);
		}
	}

	// JSON の数値を float にする。
	// JSON は 3 でも 3.0 でも数値なので、get<float>() で足りる。文字列("1")は、nlohmann が型の例外(type_error)を投げる。
	// 数値でも、float に収まらない大きさ(1e300)は無限大になる(位置が無限大だと、物理が壊れる)ので、有限かどうかを調べる
	float ReadFloat(const Json& value)
	{
		const float result = value.get<float>();
		if (!std::isfinite(result))
		{
			throw JsonElementError{ L"float に収まらない大きさの数値です" };
		}
		return result;
	}

	// オブジェクトの key の値(数値3つの配列)を Vec3 にする。
	// at() は、キーが無いと out_of_range を投げる(operator[] は、キーが無いと黙って null を足すので使わない)
	Vec3 ReadVec3(const Json& element, const char* key)
	{
		const Json& array = element.at(key);
		if (!array.is_array() || array.size() != 3)
		{
			throw JsonElementError{ Util::Utf8toRetWstring(key) + L" は、数値3つの配列 [x, y, z] で書いてください" };
		}
		// 引数の中で ReadFloat を3回呼ぶと、呼ぶ順番が決まっていない(C++ の決まり)ので、x・y・z は順に文に分ける
		const float x = ReadFloat(array[0]);
		const float y = ReadFloat(array[1]);
		const float z = ReadFloat(array[2]);
		return Vec3(x, y, z);
	}

	// オブジェクトの key の値(文字列)を std::wstring にする。ファイルは UTF-8 なので、変換する
	std::wstring ReadWString(const Json& element, const char* key)
	{
		return Util::Utf8toRetWstring(element.at(key).get<std::string>());
	}
}
// end namespace basecross
