/*!
@file MazeDraw.cpp
@brief 迷路の見た目(地面のタイル、または壁)を、インスタンス描画で、1回の命令でまとめて描くオブジェクト 実体
*/

#include "stdafx.h"
#include "MazeDraw.h"
// 描画コンポーネントと、シェーダーごとの自由な欄の構造体
#include "PNTShaderDraw.h"
// 地図と、迷路の大きさの設定
#include "MazeMap.h"
#include "MazeSettings.h"
// テクスチャ・メッシュのキーと、シェーダーのファイル名
#include "ResourceKeys.h"
// 床の上面の高さ(FloorSetting::TopY)
#include "StageSettings.h"
// sin を使う
#include <cmath>

namespace basecross
{
	// STEP3: 箱ごとの色。タイルは、市松模様に、明るさを交互に変える(1.0 と 0.8)
	constexpr float TileBrightnessLight = 1.0f;
	constexpr float TileBrightnessDark = 0.8f;
	// STEP3: 壁の明るさ。マスの位置から、表の値を引いて決める。乱数を使わないので、起動のたびに同じ並びになる
	constexpr float WallBrightnessTable[] = { 1.0f, 0.9f, 0.82f, 0.95f, 0.86f };
	constexpr int WallBrightnessCount = static_cast<int>(sizeof(WallBrightnessTable) / sizeof(WallBrightnessTable[0]));
	// STEP3: 壊れる壁(B)の色。暖かい橙色に寄せて、ふつうの壁と見分けがつくようにする
	const XMFLOAT4 BreakWallBaseColor(1.0f, 0.7f, 0.5f, 1.0f);
	// STEP6: 壊れる壁(B)の、波の2色。この間を、時間に合わせて行き来する
	const XMFLOAT4 BreakWaveColorA(0.55f, 0.75f, 1.0f, 1.0f);
	const XMFLOAT4 BreakWaveColorB(1.0f, 0.55f, 0.25f, 1.0f);

	namespace
	{
		// STEP1: 箱1つぶんのデータを作る。中心の位置と大きさ(縦・横・奥行き)から、ワールド行列を作って入れる
		InstanceData MakeInstance(const Vec3& center, const Vec3& size)
		{
			InstanceData data;
			// 先に大きさを掛けて(拡大して)から、位置へ動かす。順番を逆にすると、位置まで拡大されてしまう
			const XMMATRIX world = XMMatrixScaling(size.x, size.y, size.z) * XMMatrixTranslation(center.x, center.y, center.z);
			// C++ の行列は、メモリに行ごとに並ぶ。HLSL のバッファは、既定では列ごとに並んでいると読むので、書く前に転置する(定数バッファの行列と同じ)
			XMStoreFloat4x4(&data.world, XMMatrixTranspose(world));
			// STEP7: 溶けていない壁のしきい値。縁も光らない値にしておく
			data.threshold = MazeSetting::RestThreshold;
			return data;
		}

		// STEP3: 色(赤・緑・青が同じ値の灰色)を作る
		XMFLOAT4 MakeGray(float brightness)
		{
			return XMFLOAT4(brightness, brightness, brightness, 1.0f);
		}
	}

	// コンストラクタ
	// 受け取った値を、初期化子リストでメンバ変数に入れる(初期化の順番は、ヘッダでの宣言の順番にそろえる)
	MazeDraw::MazeDraw(const std::shared_ptr<Stage>& stage, MazeLayer layer) :
		GameObjectEx(stage),
		m_layer(layer)
	{
	}

	// 初期化処理
	void MazeDraw::OnCreate()
	{
		BuildInstances();
		SetupDraw();
	}

	// 更新処理
	void MazeDraw::OnUpdate(double delta)
	{
		// STEP5: 十字キーの上で、描き方(1個ずつ・まとめて)を入れ替える。
		// タイルと壁は、別々のオブジェクトだが、同じボタンで同時に入れ替えるので、いつも同じ描き方になる
		if (m_input.IsDrawModeTriggered())
		{
			m_drawOneByOne = !m_drawOneByOne;
			GetComponent<PNTShaderDraw>()->SetDrawOneByOne(m_drawOneByOne);
		}
		// STEP6: 壁の色を、時間に合わせて書き換える(タイルは変えない)
		if (m_layer == MazeLayer::Walls)
		{
			m_time += ToSeconds(delta);
			UpdateBreakWallColors();
		}
	}

	// STEP6: 更新のあと、描く前に、書き換えた箱ごとのデータを、バッファに渡す
	void MazeDraw::OnUpdateConstantBuffers()
	{
		// 書き換えていなければ渡さない。渡した中身は、描くとき(GetSrvIndex の中)に、今のフレームのバッファへ書かれる
		if (m_dirty)
		{
			m_buffer->SetData(m_instances);
			m_dirty = false;
		}
		GameObjectEx::OnUpdateConstantBuffers();
	}

	// STEP7: 地図のマスから、壁の番号を返す
	UINT MazeDraw::FindWallIndex(int column, int row) const
	{
		if (column < 0 || column >= MazeMap::Columns || row < 0 || row >= MazeMap::Rows)
		{
			return UINT_MAX;
		}
		const int index = m_wallIndexByCell[static_cast<size_t>(row) * MazeMap::Columns + column];
		return index < 0 ? UINT_MAX : static_cast<UINT>(index);
	}

	// STEP7: 壁1つぶんのしきい値を書き換える
	void MazeDraw::SetWallThreshold(UINT index, float threshold)
	{
		if (index >= m_instances.size())
		{
			return;
		}
		m_instances[index].threshold = threshold;
		m_dirty = true;
	}

	// 地図から、箱ごとのデータを作る
	void MazeDraw::BuildInstances()
	{
		const float cellSize = MazeSetting::CellSize;
		m_wallIndexByCell.assign(static_cast<size_t>(MazeMap::Columns) * MazeMap::Rows, -1);
		for (int row = 0; row < MazeMap::Rows; ++row)
		{
			for (int column = 0; column < MazeMap::Columns; ++column)
			{
				const char symbol = MazeMap::At(column, row);
				const Vec3 center = MazeMap::CellCenter(column, row);
				if (m_layer == MazeLayer::Tiles)
				{
					// STEP1: タイルは、全部のマスに敷く(壁の下にも)。上面が床の高さ(FloorSetting::TopY)になるよう、中心を厚さの半分だけ下げる。
					// 1マスに1つの箱を、薄く(厚さ TileThickness)して使う
					const Vec3 tileCenter(center.x, FloorSetting::TopY - MazeSetting::TileThickness / 2.0f, center.z);
					InstanceData data = MakeInstance(tileCenter, Vec3(cellSize, MazeSetting::TileThickness, cellSize));
					// STEP3: 市松模様。列と行の番号を足した値が、偶数か奇数かで、明るさを変える
					data.color = MakeGray(((column + row) % 2 == 0) ? TileBrightnessLight : TileBrightnessDark);
					m_instances.push_back(data);
				}
				else if (symbol == '#' || symbol == 'B')
				{
					// STEP2: 壁は、# と B のマスに置く。下の面が地面(y = 0)に着くよう、中心を高さの半分だけ上げる
					const Vec3 wallCenter(center.x, MazeSetting::WallHeight / 2.0f, center.z);
					InstanceData data = MakeInstance(wallCenter, Vec3(cellSize, MazeSetting::WallHeight, cellSize));
					// STEP3: 壊れる壁(B)は橙色、ふつうの壁は、位置から決めた明るさの灰色にする
					if (symbol == 'B')
					{
						data.color = BreakWallBaseColor;
					}
					else
					{
						data.color = MakeGray(WallBrightnessTable[(column * 7 + row * 13) % WallBrightnessCount]);
					}
					// STEP6: 壊れる壁(B)の、バッファの中の番号と、隣のマスとの波のずれを覚えておく
					if (symbol == 'B')
					{
						m_breakWalls.push_back({ static_cast<UINT>(m_instances.size()), static_cast<float>(column + row) * MazeSetting::BreakWavePhasePerCell });
					}
					// STEP7: マスごとの壁の番号を覚える(壊れる壁が、自分の番号を探すのに使う)
					m_wallIndexByCell[static_cast<size_t>(row) * MazeMap::Columns + column] = static_cast<int>(m_instances.size());
					m_instances.push_back(data);
				}
			}
		}
	}

	// 見た目(描画コンポーネント)を用意する
	void MazeDraw::SetupDraw()
	{
		// 自作のシェーダーで描く、汎用の描画コンポーネントを付けて、立方体のメッシュを指定する。
		// タイルも壁も、同じ立方体のメッシュ。違うのは、箱ごとのデータ(位置・大きさ)だけ
		auto draw = AddComponent<PNTShaderDraw>();
		draw->SetBaseMesh(MeshKey::Cube);

		// STEP1: 箱ごとのデータを、バッファに入れて、描画コンポーネントに渡す。
		// 描く数(インスタンスの数)は、バッファの要素の数になる
		// STEP6: 壁は、色を毎フレーム書き換えるので、フレームの数だけバッファを持つ動的なバッファにする。タイルは書き換えないので、静的なバッファのまま
		if (m_layer == MazeLayer::Walls)
		{
			m_buffer = InstanceBuffer::CreateDynamic(m_instances);
		}
		else
		{
			m_buffer = InstanceBuffer::CreateStatic(m_instances);
		}
		draw->SetInstanceBuffer(m_buffer);

		// STEP1: インスタンス描画の頂点シェーダー(SV_InstanceID で、バッファから自分の分を読む)。ピクセルシェーダーは、今までのものをそのまま使う
		draw->SetCompiledVertexShader(ShaderFile::VSInstanceLit);
		// STEP7: 壁は、溶ける PSDissolve で描く。ふつうの壁は、しきい値が溶けない値なので、何も消えない
		if (m_layer == MazeLayer::Walls)
		{
			draw->SetCompiledPixelShader(ShaderFile::PSDissolve);
		}
		else
		{
			draw->SetCompiledPixelShader(ShaderFile::PSLit);
		}
		// 画像は t0 に置く。タイルは床の画像、壁は壁の画像
		draw->SetTexture(0, (m_layer == MazeLayer::Tiles) ? TextureKey::Floor : TextureKey::Wall);

		// STEP7: 壁だけ、ノイズの画像を t1 に置き、溶けるときの縁の幅と色を渡す(DissolveBox と同じ)。
		// 溶けるしきい値は、自由な欄ではなく、箱ごとのデータ(threshold)から読むので、ここでは 0 にしておく
		if (m_layer == MazeLayer::Walls)
		{
			draw->SetTexture(1, TextureKey::Noise);
			DissolveUserData userData;
			userData.threshold = 0.0f;
			userData.edgeWidth = MazeSetting::BreakEdgeWidth;
			userData.edgeColor = MazeSetting::BreakEdgeColor;
			draw->SetUserData(userData);
		}

		// STEP4: 壁も、他の物が落とした影を受ける。タイルは、STEP1 から受けている
		draw->SetOwnShadowActive(true);
		// STEP4: 壁は、影を落とす。影のパスでも、箱ごとのデータで位置を決める頂点シェーダー(VSInstanceShadow)を使う。
		// 既定の影用の頂点シェーダー(VSShadowBasic)は、箱ごとのデータを読まないので、全部の箱が1か所に重なって描かれてしまう。
		// タイルは薄い板で、他の物に影を落とす必要が無いので、影のパスでは描かない
		if (m_layer == MazeLayer::Walls)
		{
			// STEP7: 溶けた所の影も抜く(S2 の DissolveBox の影と同じ)。箱ごとのしきい値を渡す VSInstanceShadowUV と、ノイズで clip する PSDissolveShadow
			draw->SetCompiledShadowVertexShader(ShaderFile::VSInstanceShadowUV);
			draw->SetCompiledShadowPixelShader(ShaderFile::PSDissolveShadow);
		}
		else
		{
			draw->SetCastShadow(false);
		}
	}

	// STEP6: 壊れる壁(B)の色を、2色の間で行き来させる。隣のマスと位相をずらして、波のように流す
	void MazeDraw::UpdateBreakWallColors()
	{
		for (const BreakWallColor& breakWall : m_breakWalls)
		{
			// sin は -1 から 1 の間を行き来する。0.5 倍して 0.5 を足すと、0 から 1 になる
			const float wave = std::sin(m_time * MazeSetting::BreakWaveSpeed + breakWall.phase) * 0.5f + 0.5f;
			XMFLOAT4& color = m_instances[breakWall.index].color;
			color.x = BreakWaveColorA.x + (BreakWaveColorB.x - BreakWaveColorA.x) * wave;
			color.y = BreakWaveColorA.y + (BreakWaveColorB.y - BreakWaveColorA.y) * wave;
			color.z = BreakWaveColorA.z + (BreakWaveColorB.z - BreakWaveColorA.z) * wave;
			color.w = 1.0f;
		}
		m_dirty = true;
	}

}
// end namespace basecross
