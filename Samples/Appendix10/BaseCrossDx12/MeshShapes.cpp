/*!
@file MeshShapes.cpp
@brief 形(頂点とインデックス)を作る関数 実体
*/

#include "stdafx.h"
#include "MeshShapes.h"

namespace basecross
{
	namespace MeshShapes
	{
		// 四角形は、2枚の三角形でできる。
		// 頂点は4つだけ作り、斜めの辺の2つ(0 と 2)は、インデックスで2回指して使い回す
		NormalMeshData CreateQuad(float width, float height)
		{
			const float halfWidth = width / 2.0f;
			const float halfHeight = height / 2.0f;
			// 4つの頂点は、同じ向き(手前)を向く
			const XMFLOAT3 normal(0.0f, 0.0f, -1.0f);

			// 1--2   手前から見た並び
			// | /|   UV は画像の上の位置。左上が (0, 0)、右下が (1, 1)
			// |/ |
			// 0--3
			NormalMeshData mesh;
			mesh.vertices =
			{
				VertexPositionNormalTexture(XMFLOAT3(-halfWidth, -halfHeight, 0.0f), normal, XMFLOAT2(0.0f, 1.0f)),	// 0: 左下
				VertexPositionNormalTexture(XMFLOAT3(-halfWidth, halfHeight, 0.0f), normal, XMFLOAT2(0.0f, 0.0f)),	// 1: 左上
				VertexPositionNormalTexture(XMFLOAT3(halfWidth, halfHeight, 0.0f), normal, XMFLOAT2(1.0f, 0.0f)),	// 2: 右上
				VertexPositionNormalTexture(XMFLOAT3(halfWidth, -halfHeight, 0.0f), normal, XMFLOAT2(1.0f, 1.0f)),	// 3: 右下
			};
			// どちらの三角形も、手前から見て時計回り
			mesh.indices =
			{
				0, 1, 2,	// 左上の三角形(左下 → 左上 → 右上)
				0, 2, 3,	// 右下の三角形(左下 → 右上 → 右下)
			};
			return mesh;
		}

		// STEP2: 色を持つ頂点の四角形。頂点の並びとインデックスは、CreateQuad と同じ。法線の代わりに色を持つ
		ColorMeshData CreateColorQuad(float width, float height, const Col4& color)
		{
			const float halfWidth = width / 2.0f;
			const float halfHeight = height / 2.0f;
			const XMFLOAT4 vertexColor(color.x, color.y, color.z, color.w);

			ColorMeshData mesh;
			mesh.vertices =
			{
				VertexPositionColorTexture(XMFLOAT3(-halfWidth, -halfHeight, 0.0f), vertexColor, XMFLOAT2(0.0f, 1.0f)),	// 0: 左下
				VertexPositionColorTexture(XMFLOAT3(-halfWidth, halfHeight, 0.0f), vertexColor, XMFLOAT2(0.0f, 0.0f)),	// 1: 左上
				VertexPositionColorTexture(XMFLOAT3(halfWidth, halfHeight, 0.0f), vertexColor, XMFLOAT2(1.0f, 0.0f)),	// 2: 右上
				VertexPositionColorTexture(XMFLOAT3(halfWidth, -halfHeight, 0.0f), vertexColor, XMFLOAT2(1.0f, 1.0f)),	// 3: 右下
			};
			mesh.indices =
			{
				0, 1, 2,	// 左上の三角形
				0, 2, 3,	// 右下の三角形
			};
			return mesh;
		}

		// 帯。点ごとに、左右に1つずつ頂点を置き、隣どうしの4頂点を2枚の三角形で結ぶ
		ColorMeshData CreateRibbon(const std::vector<Vec3>& points, float width, float repeatLength, const Col4& color)
		{
			ColorMeshData mesh;
			if (points.size() < 2)
			{
				return mesh;
			}

			const XMFLOAT4 vertexColor(color.x, color.y, color.z, color.w);
			const Vec3 up(0.0f, 1.0f, 0.0f);
			// 帯の横の向き(長さ1)。進む向きが真上や真下で決まらない点では、直前の値を使う
			Vec3 side(1.0f, 0.0f, 0.0f);
			// 始まりからの道のり(m)
			float distance = 0.0f;
			for (size_t index = 0; index < points.size(); ++index)
			{
				if (index > 0)
				{
					distance += (points[index] - points[index - 1]).length();
				}

				// 進む向きは、次の点への向き。最後の点には次が無いので、直前の点からの向きを使う
				const size_t from = (index + 1 < points.size()) ? index : index - 1;
				Vec3 forward = points[from + 1] - points[from];
				forward.y = 0.0f;
				if (forward.length() > 0.0f)
				{
					forward.normalize();
					// 外積は、2つのベクトルの両方に直角なベクトルを作る計算。上向きと進む向き(水平)の外積は、水平の右向きになる
					side = bsmUtil::cross(up, forward);
				}

				// U は帯の左端が 0、右端が 1。V は道のりで決めるので、点の間隔が違っても、矢印の長さがそろう。
				// 画像は上が V の小さいほうなので、V を進むほど小さくすると、矢印の先が進む向きになる
				const float v = -distance / repeatLength;
				const Vec3 left = points[index] - side * (width / 2.0f);
				const Vec3 right = points[index] + side * (width / 2.0f);
				mesh.vertices.push_back(VertexPositionColorTexture(XMFLOAT3(left.x, left.y, left.z), vertexColor, XMFLOAT2(0.0f, v)));
				mesh.vertices.push_back(VertexPositionColorTexture(XMFLOAT3(right.x, right.y, right.z), vertexColor, XMFLOAT2(1.0f, v)));
			}

			// 点 i の頂点は、左が i × 2 番、右が i × 2 + 1 番。区間の数は、点の数より1つ少ない
			for (size_t index = 0; index + 1 < points.size(); ++index)
			{
				const uint32_t left = static_cast<uint32_t>(index) * 2;
				const uint32_t right = left + 1;
				const uint32_t nextLeft = left + 2;
				const uint32_t nextRight = left + 3;
				// 上から見て時計回りの2枚
				mesh.indices.insert(mesh.indices.end(), { left, nextLeft, right, right, nextLeft, nextRight });
			}
			return mesh;
		}

		// 剣閃の帯。刃 i の頂点は、付け根が i × 2 番、剣先が i × 2 + 1 番
		ColorMeshData CreateBladeTrail(const std::vector<BladeSample>& blades, const Col4& baseColor, const Col4& tipColor)
		{
			ColorMeshData mesh;
			if (blades.size() < 2)
			{
				return mesh;
			}

			for (const BladeSample& blade : blades)
			{
				// 古い刃ほど薄くする
				// 付け根と剣先で、別の色にする
				const XMFLOAT4 baseVertexColor(baseColor.x, baseColor.y, baseColor.z, baseColor.w * blade.strength);
				const XMFLOAT4 tipVertexColor(tipColor.x, tipColor.y, tipColor.z, tipColor.w * blade.strength);
				// 画像は左上が (0, 0)。画像の左が新しい側、右が古い側になり、上が付け根、下が剣先になる
				const float u = 1.0f - blade.strength;
				mesh.vertices.push_back(VertexPositionColorTexture(XMFLOAT3(blade.basePosition.x, blade.basePosition.y, blade.basePosition.z), baseVertexColor, XMFLOAT2(u, 0.0f)));
				mesh.vertices.push_back(VertexPositionColorTexture(XMFLOAT3(blade.tipPosition.x, blade.tipPosition.y, blade.tipPosition.z), tipVertexColor, XMFLOAT2(u, 1.0f)));
			}

			for (size_t index = 0; index + 1 < blades.size(); ++index)
			{
				const uint32_t base = static_cast<uint32_t>(index) * 2;
				const uint32_t tip = base + 1;
				const uint32_t nextBase = base + 2;
				const uint32_t nextTip = base + 3;
				// 帯は両面を描くので、回る向きは、表裏のどちらでもよい
				mesh.indices.insert(mesh.indices.end(), { base, tip, nextBase, nextBase, tip, nextTip });
			}
			return mesh;
		}

		// 形をつなげる
		void AppendMesh(ColorMeshData& mesh, const ColorMeshData& added)
		{
			// added のインデックスは、added の中の 0 番から数えた番号。つなげると、頂点は前にある数だけ後ろにずれるので、番号も同じだけずらす。
			// 頂点を足す前に、今の数を覚える
			const uint32_t firstIndex = static_cast<uint32_t>(mesh.vertices.size());
			mesh.vertices.insert(mesh.vertices.end(), added.vertices.begin(), added.vertices.end());
			for (const uint32_t index : added.indices)
			{
				mesh.indices.push_back(firstIndex + index);
			}
		}
	}
}
// end namespace basecross
