/*!
@file MazeDraw.h
@brief 迷路の見た目(地面のタイル、または壁)を、インスタンス描画で、1回の命令でまとめて描くオブジェクト
*/


#pragma once
#include "stdafx.h"
// 土台のクラスを継承するので、ヘッダで読み込む
#include "GameObjectEx.h"
// 箱ごとのデータを入れるバッファと、そのデータの型
#include "InstanceBuffer.h"
#include "ShaderUserData.h"
// STEP5: PlayerInput をメンバ変数の型に使うので、ヘッダで読み込む
#include "PlayerInput.h"
// std::vector を使う
#include <vector>

namespace basecross
{
	// STEP1: 何を描くか。地面のタイルと壁は、貼る画像が違う(1回の描画では、画像は1組しか使えない)ので、別々のオブジェクトにする
	enum class MazeLayer
	{
		Tiles,	// 地面。全部のマスに敷く
		Walls,	// STEP2: 壁。# と B のマスに置く(壊れる壁 B も、見た目はここで描く)
	};

	// STEP1: 地図(MazeMap)から、箱ごとの位置(ワールド行列)を作り、バッファに入れて、PNTShaderDraw に渡す。
	// 1つの箱のメッシュ(立方体)を、数千個の位置に、1回の描く命令(DrawIndexedInstanced)で描く。
	// 箱1つ1つは、GameObject ではなく、バッファの中の1つの要素にすぎない
	class MazeDraw : public GameObjectEx
	{
	public :
		// コンストラクタとデストラクタ
		MazeDraw(const std::shared_ptr<Stage>& stage, MazeLayer layer);
		~MazeDraw() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数
		void OnCreate() override;

		// 毎フレーム呼ばれる更新用関数
		void OnUpdate(double delta) override;

		// STEP6: 更新のあと、描く前に呼ばれる。書き換えた箱ごとのデータを、バッファに渡す
		void OnUpdateConstantBuffers() override;

		// STEP7: 地図の column 列・row 行目の壁(# か B)が、バッファの何番目の要素かを返す。壁でないマスは、UINT_MAX を返す
		UINT FindWallIndex(int column, int row) const;

		// STEP7: 壁 index 番目の、溶ける進み具合から決めたしきい値を書き換える。バッファへの書き込みは、このフレームの更新のあとに、まとめて行う
		void SetWallThreshold(UINT index, float threshold);

	private:
		// 地図から、箱ごとのデータ(m_instances)を作る
		void BuildInstances();

		// 見た目(描画コンポーネント)を用意する
		void SetupDraw();

		// STEP6: 壊れる壁(B)の色を、時間に合わせて波のように変える
		void UpdateBreakWallColors();

		// どの層を描くか
		MazeLayer m_layer;
		// 箱ごとのデータ。バッファの中身と同じ並び
		std::vector<InstanceData> m_instances;
		// 箱ごとのデータを入れる、GPU のバッファ
		std::shared_ptr<InstanceBuffer> m_buffer;

		// STEP5: 描き方の切り替えを聞くクラスと、今の描き方(true なら1個ずつ描く)
		PlayerInput m_input;
		bool m_drawOneByOne = false;

		// STEP6: 壊れる壁(B)の、バッファの中の番号と、波のずれ(ラジアン)の組
		struct BreakWallColor
		{
			UINT index;
			float phase;
		};
		std::vector<BreakWallColor> m_breakWalls;
		// STEP6: 経過時間(秒)。色の波に使う
		float m_time = 0.0f;
		// STEP6: 箱ごとのデータを書き換えたら true。バッファへは、更新のあとに1回だけ渡す
		bool m_dirty = false;

		// STEP7: 地図のマスごとの、壁の番号(壁でないマスは -1)。行ごとに並べた1本の配列
		std::vector<int> m_wallIndexByCell;
	};
}
// end namespace basecross
