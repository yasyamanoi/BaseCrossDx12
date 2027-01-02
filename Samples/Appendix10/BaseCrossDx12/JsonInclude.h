/*!
@file JsonInclude.h
@brief JSON ライブラリ(nlohmann/json)を取り込む入口
*/


#pragma once
// nlohmann/json は、ヘッダ1つ(json.hpp)のライブラリ(MIT ライセンス。ライセンスの文は ThirdParty/nlohmann/LICENSE.MIT)。
// 自分で書いたコードではないので、中身は直さない。取り込むのは、このヘッダ1つだけにして、使う .cpp はこのヘッダを読む。
// 取り込む場所を1つにしておくと、ライブラリを入れ替える・警告を抑える、といった変更が、ここだけで済む。
// パスは、このヘッダのあるフォルダからの相対にした。プロジェクトの設定(追加のインクルードのフォルダ)を変えなくて済み、
// フォルダごとコピーしても動く。
// 取り込む量が多い(約 2 万 5 千行)ので、stdafx.h ではなく、使う .cpp(StageLoader.cpp)だけが読むようにした
#include "ThirdParty/nlohmann/json.hpp"
