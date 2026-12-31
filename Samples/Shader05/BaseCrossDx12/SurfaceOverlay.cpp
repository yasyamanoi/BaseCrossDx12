/*!
@file SurfaceOverlay.cpp
@brief 床や動かない物に重ねる物(跡・詠唱の魔法陣・魔法の範囲)をまとめて持つオブジェクト 実体
*/

#include "stdafx.h"
#include "SurfaceOverlay.h"
// STEP1: 描画コンポーネント
#include "PNTShaderDraw.h"
// STEP1: テクスチャのキーと、シェーダーのファイル名
#include "ResourceKeys.h"
// STEP5: 当たった物が、動かない物かを調べる
#include "Box.h"
#include "DissolveBox.h"
#include "MazeBreakWall.h"
#include "MazeCollision.h"
// STEP2: 床の上面の高さ(FloorSetting::TopY)
#include "StageSettings.h"
// STEP2: std::cos、std::sin を使う
#include <cmath>

namespace basecross
{
	// STEP2: 跡の画像を置くスロット(シェーダーでは t2)。t1 は、溶けるシェーダーのノイズが使うので空けておく
	constexpr int DecalTextureSlot = 2;
	// STEP3: 同時に残せる跡の最大数(個)。重ねる相手の画素は、使った場所の数だけ繰り返して調べるので、増やすほど GPU の仕事が増える
	constexpr uint32_t MaxDecals = 64;
	// STEP3: 跡の寿命(秒)
	constexpr float BurnDecalSeconds = 12.0f;	// 焦げ跡とひび
	constexpr float FootprintSeconds = 8.0f;	// STEP4: 足跡
	// STEP4: 跡のデータのバッファを置くスロット(t7)
	constexpr int DecalBufferSlot = 7;
	// STEP5: 重ねる値のバッファを置くスロット(t6)
	constexpr int SurfaceBufferSlot = 6;
	// STEP5: 跡を付ける面を、下へ調べる距離(m)
	constexpr float BelowDistance = 6.0f;
	const Vec3 DownDirection(0.0f, -1.0f, 0.0f);
	const Vec3 UpDirection(0.0f, 1.0f, 0.0f);

	// STEP6: 爆発の跡を調べる距離(m)。下は、跳んで高い所で出しても床に届く長さ。横は、爆発が届きそうな近さ
	constexpr float BlastDownDistance = 6.0f;
	constexpr float BlastSideDistance = 1.5f;
	// STEP6: 水平に調べる線の高さ(爆発の下の面から。m)。輪の箱のような低い箱の側面にも当たる高さにする
	constexpr float BlastSideRayHeight = 0.4f;
	// STEP6: 足跡の面を調べる線の始まりの高さ(足元から。m)と長さ。足元から下へ 0.15m までの面に付く(階段の1段 0.5m より小さい)
	constexpr float FootRayStartHeight = 0.3f;
	constexpr float FootRayLength = 0.45f;
	// STEP6: 上を向いた面とみなす、法線の y の下限
	constexpr float UpNormalY = 0.5f;
	// STEP6: 2本の線が同じ面に当たったとみなす、法線の内積の下限と、面の間の距離(m)
	constexpr float SameFaceDot = 0.99f;
	constexpr float SameFaceDistance = 0.1f;

	// STEP7: 魔法陣の画像を置くスロット(t3)
	constexpr int CastCircleTextureSlot = 3;
	// STEP7: 詠唱の魔法陣の一辺(m)と、回る速さ(ラジアン/秒)
	constexpr float CastCircleSize = 3.0f;
	constexpr float CastCircleSpinSpeed = 0.8f;
	// STEP7: 魔法陣の光の強さ。ためている間と、満ちたあと(少し明るくして、満ちたことを知らせる)
	constexpr float CastCircleChargingStrength = 0.6f;
	constexpr float CastCircleFullStrength = 0.9f;
	// STEP7: 魔法陣の色(青から水色)。爆発の橙と見分けやすくする。床の色に足すので、赤を小さくして、白く飛ばないようにする
	const XMFLOAT4 CastCircleColor(0.1f, 0.55f, 1.0f, 1.0f);

	// STEP8: 範囲の色の濃さ(0 から 1)。縁では、この割合だけ、地の色を範囲の色に入れ替える
	constexpr float AreaStrength = 0.85f;
	// STEP8: 範囲の色(赤)。危ない所だと分かる色にする。爆発の橙と紛れないよう、緑をほとんど入れない
	const XMFLOAT4 AreaColor(0.9f, 0.03f, 0.06f, 1.0f);

	// STEP9: 動かない物の中にある点を、その上へ出すとき、上面を探し始める高さ(点から上へ。m)
	constexpr float BuriedSearchHeight = 3.0f;

	// STEP5: 跡を付けてよい、動かない物なら true。動く物(物理の箱・樽・球・板)は、跡だけがその場に残るので付けない。
	// 迷路の当たり(MazeCollision)は、床と壁をまとめた1つの物。STEP6: 迷路の壊れる壁と溶ける箱も、動かないので付ける。
	// 溶けて当たりが無くなった物(トリガー)には、面を調べる線が当たらないので、ここに来ない
	static bool IsStaticObject(const std::shared_ptr<GameObject>& object)
	{
		const std::shared_ptr<Box> box = std::dynamic_pointer_cast<Box>(object);
		if (box)
		{
			return box->IsStatic();
		}
		return std::dynamic_pointer_cast<MazeCollision>(object)
			|| std::dynamic_pointer_cast<MazeBreakWall>(object)
			|| std::dynamic_pointer_cast<DissolveBox>(object);
	}

	// STEP6: hit の面が、faces のどれかと同じ面なら true。同じ面に跡が2つ重ならないようにする
	static bool IsSameFaceMarked(const std::vector<PhysicsHit>& faces, const PhysicsHit& hit)
	{
		for (const PhysicsHit& face : faces)
		{
			Vec3 offset = hit.point - face.point;
			if (face.normal.dot(hit.normal) > SameFaceDot && std::fabs(offset.dot(face.normal)) < SameFaceDistance)
			{
				return true;
			}
		}
		return false;
	}

	// コンストラクタ
	SurfaceOverlay::SurfaceOverlay(const std::shared_ptr<Stage>& stage, const std::vector<std::shared_ptr<GameObject>>& surfaces) :
		GameObjectEx(stage),
		m_surfaces(surfaces.begin(), surfaces.end()),
		// STEP2: 乱数の種は std::random_device が毎回違う値で決める
		m_random(std::random_device{}())
	{
	}

	// 初期化処理
	void SurfaceOverlay::OnCreate()
	{
		// STEP4: 最大数ぶんを先に用意する。最初は寿命が 0 なので、どれも描かれない
		m_decals.resize(MaxDecals);
		m_buffer = InstanceBuffer::CreateDynamic(m_decals);
		// STEP5: 重ねる値は、要素が1つのバッファにする
		m_surfaceBuffer = InstanceBuffer::CreateDynamic(m_surfaceData);
		SetupDraw();
	}

	// STEP1: 相手の描画コンポーネントを設定する
	void SurfaceOverlay::SetupDraw()
	{
		for (const std::weak_ptr<GameObject>& surface : m_surfaces)
		{
			const std::shared_ptr<GameObject> object = surface.lock();
			if (!object)
			{
				continue;
			}
			// 頂点シェーダーはそのままで、ピクセルシェーダーだけを替える。どの VS もワールド座標を渡しているので、直さなくてよい。
			// STEP6: 溶ける壁と箱の PSDissolve は、自分で重ねる計算をするので、替えない
			const auto draw = object->GetComponent<PNTShaderDraw>();
			if (draw->GetCompiledPixelShader() == ShaderFile::PSLit)
			{
				draw->SetCompiledPixelShader(ShaderFile::PSSurface);
			}
			draw->SetTexture(DecalTextureSlot, TextureKey::Decals);
			draw->SetTexture(CastCircleTextureSlot, TextureKey::CastCircle);
			draw->SetBuffer(SurfaceBufferSlot, m_surfaceBuffer);
			draw->SetBuffer(DecalBufferSlot, m_buffer);
		}
	}

	// STEP3: 更新処理。このオブジェクトは Player より後に追加するので、ここに来るときには、このフレームの跡などがそろっている
	void SurfaceOverlay::OnUpdate(double delta)
	{
		SurfaceData& data = m_surfaceData.front();
		data.time += ToSeconds(delta);

		// STEP4: 跡が全部消えたら、調べる数と、次に使う場所を最初に戻す。
		// 戻さないと、画素が、期限の切れた場所を、この先もずっと調べ続ける
		if (data.decalCount > 0 && CountAliveDecals() == 0)
		{
			data.decalCount = 0;
			m_nextIndex = 0;
		}

		// STEP4: 跡を足したフレームだけ、バッファに渡す
		if (m_isDirty)
		{
			m_buffer->SetData(m_decals);
			m_isDirty = false;
		}

		// STEP5: 重ねる値は、毎フレーム1回だけ書き換える。相手は全部が同じバッファを読むので、相手ごとに渡さなくてよい
		m_surfaceBuffer->SetData(m_surfaceData);
	}

	// STEP2: 下の面に付ける
	void SurfaceOverlay::AddDecalBelow(DecalKind kind, const Vec3& position, float size, const std::shared_ptr<GameObject>& ignore)
	{
		PhysicsHit hit;
		if (!FindMarkableSurface(position, DownDirection, BelowDistance, ignore, hit))
		{
			// 下が動く物などのときは、その下の床に付ける
			hit.point = Vec3(position.x, FloorSetting::TopY, position.z);
			hit.normal = UpDirection;
		}
		AddDecal(kind, hit.point, hit.normal, CalculateRandomUpDirection(hit.normal), size);
	}

	// STEP2: 跡を1つ足す
	void SurfaceOverlay::AddDecal(DecalKind kind, const Vec3& position, const Vec3& normal, const Vec3& upDirection, float size)
	{
		// STEP3: 場所は順番に使う。最後まで行ったら先頭へ戻り、一番古い跡を上書きする
		DecalData& decal = m_decals[m_nextIndex];
		decal.position = XMFLOAT3(position.x, position.y, position.z);
		decal.size = size;
		decal.normal = XMFLOAT3(normal.x, normal.y, normal.z);
		decal.birthTime = m_surfaceData.front().time;
		decal.upDirection = XMFLOAT3(upDirection.x, upDirection.y, upDirection.z);
		const bool isFootprint = kind == DecalKind::LeftFoot || kind == DecalKind::RightFoot;
		decal.lifeSeconds = isFootprint ? FootprintSeconds : BurnDecalSeconds;
		decal.kind = static_cast<uint32_t>(kind);

		// STEP3: シェーダーが調べるのは、使ったことのある場所まででよい
		uint32_t& decalCount = m_surfaceData.front().decalCount;
		decalCount = (std::max)(decalCount, m_nextIndex + 1);
		m_nextIndex = (m_nextIndex + 1) % MaxDecals;
		m_isDirty = true;
	}

	// STEP2: 面に沿った向きを乱数で決める。STEP6: 側面にも使えるように、面の向き(normal)から作る
	Vec3 SurfaceOverlay::CalculateRandomUpDirection(const Vec3& normal)
	{
		// 角度 0 のときの向き。床のように上下を向いた面は +z、側面は真上
		const Vec3 reference = (std::fabs(normal.y) > UpNormalY) ? Vec3(0.0f, 0.0f, 1.0f) : UpDirection;
		// 斜めの面でも面に沿うように、法線の向きの成分を引く
		Vec3 baseUp = reference - normal * reference.dot(normal);
		baseUp.normalize();
		// 面の上で baseUp に直角な向き(右)。cross は自分を書き換えるので、写しに対して呼ぶ
		Vec3 baseRight = normal;
		baseRight.cross(baseUp);

		std::uniform_real_distribution<float> angleDistribution(0.0f, XM_2PI);
		const float angleRadians = angleDistribution(m_random);
		return baseRight * std::sin(angleRadians) + baseUp * std::cos(angleRadians);
	}

	// STEP3: 消えていない跡を数える
	uint32_t SurfaceOverlay::CountAliveDecals() const
	{
		uint32_t count = 0;
		for (const DecalData& decal : m_decals)
		{
			if (m_surfaceData.front().time - decal.birthTime < decal.lifeSeconds)
			{
				++count;
			}
		}
		return count;
	}

	// STEP4: 足跡を付ける
	void SurfaceOverlay::AddFootprint(DecalKind kind, const Vec3& footPosition, const Vec3& direction, float size, const std::shared_ptr<GameObject>& ignore)
	{
		// STEP6: 足の少し上から下へ調べる。段の角で足の下に面が無ければ、付けない(宙に浮いた跡にしない)
		const Vec3 origin = footPosition + Vec3(0.0f, FootRayStartHeight, 0.0f);
		PhysicsHit hit;
		if (!FindMarkableSurface(origin, DownDirection, FootRayLength, ignore, hit) || hit.normal.y <= UpNormalY)
		{
			return;
		}
		// つま先の向きを、面に沿わせる(法線の向きの成分を引く)
		Vec3 upDirection = direction - hit.normal * direction.dot(hit.normal);
		upDirection.normalize();
		AddDecal(kind, hit.point, hit.normal, upDirection, size);
	}

	// STEP5: 付けてよい面を調べる
	bool SurfaceOverlay::FindMarkableSurface(const Vec3& origin, const Vec3& direction, float maxDistance, const std::shared_ptr<GameObject>& ignore, PhysicsHit& hit) const
	{
		// 当たった点(point)と面の向き(normal)は、物理が返す。自分では計算しない。
		// 距離が 0 の当たりは、始まりが物の中にある。面の位置が分からないので、使わない
		if (!Physics::Raycast(origin, direction, maxDistance, hit, ignore) || hit.distance <= 0.0f)
		{
			return false;
		}
		return IsStaticObject(hit.object);
	}

	// STEP6: 爆発の跡を付ける
	void SurfaceOverlay::AddBlastDecals(DecalKind kind, const Vec3& center, float topSize, float sideSize, const std::shared_ptr<GameObject>& ignore)
	{
		// 調べる線(始まり、向き、長さ)。下と、水平の4方向
		const Vec3 sideOrigin = CalculateSideRayOrigin(center, ignore);
		struct BlastRay
		{
			Vec3 origin;
			Vec3 direction;
			float distance;
		};
		const BlastRay rays[] =
		{
			{ center, DownDirection, BlastDownDistance },
			{ sideOrigin, Vec3(1.0f, 0.0f, 0.0f), BlastSideDistance },
			{ sideOrigin, Vec3(-1.0f, 0.0f, 0.0f), BlastSideDistance },
			{ sideOrigin, Vec3(0.0f, 0.0f, 1.0f), BlastSideDistance },
			{ sideOrigin, Vec3(0.0f, 0.0f, -1.0f), BlastSideDistance },
		};

		std::vector<PhysicsHit> markedFaces;
		for (const BlastRay& ray : rays)
		{
			PhysicsHit hit;
			if (!FindMarkableSurface(ray.origin, ray.direction, ray.distance, ignore, hit) || IsSameFaceMarked(markedFaces, hit))
			{
				continue;
			}
			markedFaces.push_back(hit);
			// 一辺は、当たった面の向きで選ぶ
			const float size = (hit.normal.y > UpNormalY) ? topSize : sideSize;
			AddDecal(kind, hit.point, hit.normal, CalculateRandomUpDirection(hit.normal), size);
		}
	}

	// STEP6: 水平の線の始まりを決める
	Vec3 SurfaceOverlay::CalculateSideRayOrigin(const Vec3& center, const std::shared_ptr<GameObject>& ignore) const
	{
		PhysicsHit hit;
		// 下に何も無いときと、center が物の中のとき(距離 0)は、center のまま
		if (!Physics::Raycast(center, DownDirection, BlastDownDistance, hit, ignore) || hit.distance <= 0.0f)
		{
			return center;
		}
		// center より高くはしない。下の線が通った所の中なら、始まりが物の中にならない
		return Vec3(center.x, (std::min)(hit.point.y + BlastSideRayHeight, center.y), center.z);
	}

	// STEP7: 魔法陣を出す
	void SurfaceOverlay::ShowCastCircle(const Vec3& center, float progress)
	{
		// 回すには、向き(絵の上が向く向き)を時間で変えて渡す。跡と同じ UV の計算が、そのまま使える
		SurfaceData& values = m_surfaceData.front();
		const float angleRadians = values.time * CastCircleSpinSpeed;
		CastCircleData& castCircle = values.castCircle;
		castCircle.center = XMFLOAT3(center.x, center.y, center.z);
		castCircle.upDirection = XMFLOAT3(std::sin(angleRadians), 0.0f, std::cos(angleRadians));
		castCircle.size = CastCircleSize;
		castCircle.progress = progress;
		castCircle.strength = (progress >= 1.0f) ? CastCircleFullStrength : CastCircleChargingStrength;
		castCircle.color = CastCircleColor;
	}

	// STEP7: 消すには、強さを 0 にする
	void SurfaceOverlay::HideCast()
	{
		m_surfaceData.front().castCircle.strength = 0.0f;
		m_surfaceData.front().area.strength = 0.0f;
	}

	// STEP8: 範囲を出す
	void SurfaceOverlay::ShowArea(const SpellArea& area, float progress)
	{
		AreaData& data = m_surfaceData.front().area;
		data.center = XMFLOAT2(area.center.x, area.center.z);
		data.direction = XMFLOAT2(area.direction.x, area.direction.z);
		data.radius = area.radius;
		data.halfAngleCos = area.halfAngleCos;
		data.progress = progress;
		data.strength = AreaStrength;
		data.color = AreaColor;
	}

	// STEP9: 動かない物の中の点を、その上へ出す
	Vec3 SurfaceOverlay::CalculatePointOutsideStaticObject(const Vec3& position, float height, const std::shared_ptr<GameObject>& ignore) const
	{
		Vec3 result = position;
		// 線の始まりが物の中にあると、距離 0 で当たる
		PhysicsHit hit;
		if (Physics::Raycast(position, DownDirection, BelowDistance, hit, ignore) && hit.distance <= 0.0f)
		{
			const Vec3 above = position + Vec3(0.0f, BuriedSearchHeight, 0.0f);
			if (IsStaticObject(hit.object) && FindMarkableSurface(above, DownDirection, BuriedSearchHeight, ignore, hit))
			{
				result.y = hit.point.y + height;
			}
		}
		return result;
	}

}
// end namespace basecross
