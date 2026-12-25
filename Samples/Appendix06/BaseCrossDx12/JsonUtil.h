/*!
@file JsonUtil.h
@brief JSON のファイルを読むときに、何度も使う関数
*/


#pragma once
#include "stdafx.h"
// JSON を読む(nlohmann/json)
#include "JsonInclude.h"
// ファイルの場所を表す(std::filesystem::path)
#include <filesystem>
#include <string>

namespace basecross
{
	// STEP6: ステージのファイル(StageLoader)と、武器のファイル(WeaponLoader)の両方が使うので、ここに出した。
	// 長い名前を短くする
	using Json = nlohmann::json;

	// 1つの要素の中身が間違っているときの知らせ。nlohmann の例外ではなく、こちらで見つけた間違いを運ぶ(メッセージは日本語)。
	// ForEachJsonElement の中で投げると、何番目の要素かを付けた BaseException になる
	struct JsonElementError
	{
		std::wstring what;
	};

	// JSON の間違いを、BaseException にして投げる。メッセージは3つの文字列に分ける(BaseException の形)。
	// where は「どこか」(例: placements の 3 番目の要素)、what は何がおかしいか、detail は元の文字(要素の JSON)か nlohmann のメッセージ、
	// functionName は投げた場所。必ず例外を投げて、呼び出し元に戻らない関数なので、[[noreturn]] を付ける
	[[noreturn]] void ThrowJsonError(const std::filesystem::path& filePath, const std::wstring& where, const std::wstring& what, const std::wstring& detail, const std::wstring& functionName);

	// ファイル全体を読んで JSON にする。開けないときと、書き方が間違っているときは BaseException を投げる
	Json ReadJsonFile(const std::filesystem::path& filePath, const std::wstring& functionName);

	// JSON の数値を float にする。float に収まらない大きさなら JsonElementError を投げる
	float ReadFloat(const Json& value);

	// オブジェクトの key の値(数値3つの配列)を Vec3 にする
	Vec3 ReadVec3(const Json& element, const char* key);

	// オブジェクトの key の値(文字列)を、std::wstring にする
	std::wstring ReadWString(const Json& element, const char* key);

	// root の key の配列の要素を、順に read に渡す。read が間違いを見つけたら(例外を投げたら)、
	// 何番目の要素かを付けた BaseException にする。nlohmann の例外は、ここで受け止めて、外へは出さない。
	// 外へ出すと、呼ぶ側が nlohmann の型を知らないと扱えず、ダイアログにも出ない(BaseException でないため)。
	// どんな関数でも受け取れるようにテンプレートにしたので、中身もヘッダに書く
	template<typename Function>
	void ForEachJsonElement(const std::filesystem::path& filePath, const Json& root, const std::string& key, const std::wstring& functionName, Function read)
	{
		const std::wstring keyName = Util::Utf8toRetWstring(key);
		// トップは { "key": [ ... ] }。キーが無い・配列でないときは、どこがおかしいかを示す
		if (!root.is_object() || !root.contains(key) || !root[key].is_array())
		{
			ThrowJsonError(filePath, L"全体", L"{ \"" + keyName + L"\": [ ... ] } の形で書いてください", L"", functionName);
		}

		const Json& elements = root[key];
		for (size_t index = 0; index < elements.size(); ++index)
		{
			const Json& element = elements[index];
			// 何番目の要素かは、1 から数える(エディタの行の番号と同じ数え方)
			const std::wstring where = keyName + L" の " + std::to_wstring(index + 1) + L" 番目の要素";
			// 要素の元の文字。メッセージの2つ目に付ける。dump() は、JSON として書けない文字があると例外を投げるので、replace で置き換える
			const std::wstring text = Util::Utf8toRetWstring(element.dump(-1, ' ', false, Json::error_handler_t::replace));
			try
			{
				if (!element.is_object())
				{
					throw JsonElementError{ L"要素は { } で囲んだオブジェクトで書いてください" };
				}
				read(element);
			}
			// キーが無い(例: "position" を "postion" と書いた)
			catch (const Json::out_of_range& e)
			{
				ThrowJsonError(filePath, where, L"必要なキーがありません(" + Util::Utf8toRetWstring(e.what()) + L")", text, functionName);
			}
			// 値の型が違う(例: 数値のところに文字列)
			catch (const Json::type_error& e)
			{
				ThrowJsonError(filePath, where, L"値の型が違います(" + Util::Utf8toRetWstring(e.what()) + L")", text, functionName);
			}
			// こちらで見つけた間違い(知らない種類・配列の長さなど)
			catch (const JsonElementError& e)
			{
				ThrowJsonError(filePath, where, e.what, text, functionName);
			}
		}
	}
}
// end namespace basecross
