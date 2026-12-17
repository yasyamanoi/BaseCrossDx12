/*!
@file BoardDraw.h
@brief 板を自作のシェーダーで描く描画コンポーネント
*/


#pragma once
#include "stdafx.h"
// offsetof を使う
#include <cstddef>

namespace basecross
{
	// シェーダー(INCBoard.hlsli の BoardBuffer)に渡す定数バッファの中身。
	// GPU は、メモリに並んだバイトの並びだけを見て、C++ の変数とシェーダーの変数を対応させる。
	// 変数の名前は関係ないので、順番・型・隙間を INCBoard.hlsli と必ず合わせる。
	// HLSL は、16バイト(float 4つぶん)を1つの区切りにして詰める。この区切りを「レジスタ」と呼び、
	// 下の c12 などは、0 から数えたレジスタの番号(INCBoard.hlsli の packoffset と同じ番号)
	struct BoardConstant
	{
		// STEP1: ワールド・ビュー・射影の行列(1つ64バイト)。c0 から c11
		Mat4x4 world;
		Mat4x4 view;
		Mat4x4 projection;
		// STEP1: 板の色(赤・緑・青・不透明度)。c12
		Col4 baseColor;
		// STEP2: 時間(秒)。c13 の x
		float time = 0.0f;
		// STEP2: 色が揺れる速さ(ラジアン/秒)。c13 の y
		float colorSpeed = 0.0f;
		// STEP3: しまの数(板の幅に、2色1組のしまがいくつ入るか)。c13 の z。STEP2 で埋めておいた残りに入れる
		float stripeCount = 0.0f;
		// STEP3: しまが流れる速さ(組/秒)。c13 の w
		float stripeSpeed = 0.0f;
		// STEP3: しまのもう1色(赤・緑・青・不透明度)。c14
		Col4 accentColor;
		// STEP4: 光が進む向き(ワールドの向き)。c15 の x・y・z
		Vec3 lightDirection;
		// STEP4: 環境光の強さ(0 から 1)。c15 の w。Vec3(12バイト)の次の4バイトで、c15 の残りにちょうど入る
		float ambient = 0.0f;
		// STEP4: 光の色(赤・緑・青)。c16
		Col4 lightColor;
		// STEP5: 波の高さ(板の一辺を 1 とした割合)。c17 の x
		float waveAmplitude = 0.0f;
		// STEP5: 波の細かさ。板の横方向と縦方向(板の一辺あたりのラジアン)。c17 の y と z
		float waveNumberX = 0.0f;
		float waveNumberY = 0.0f;
		// STEP5: 波が進む速さ(ラジアン/秒)。c17 の w
		float waveSpeed = 0.0f;
	};

	// 並びがずれたままビルドが通ると、画面がおかしくなる理由を探すのが大変なので、ビルドの時点で止める。
	// 全体の大きさは、16バイトの倍数でなければならない(定数バッファの大きさの決まり)
	static_assert(sizeof(BoardConstant) % 16 == 0, "BoardConstant の大きさは16バイトの倍数にする");
	// baseColor が c12(先頭から 12 × 16 バイトの位置)にあることを確かめる
	static_assert(offsetof(BoardConstant, baseColor) == 12 * 16, "baseColor は c12 に置く(INCBoard.hlsli と合わせる)");
	// time と colorSpeed が c13 の先頭から並んでいることを確かめる
	static_assert(offsetof(BoardConstant, time) == 13 * 16, "time は c13 の x に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardConstant, colorSpeed) == 13 * 16 + 4, "colorSpeed は c13 の y に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardConstant, stripeCount) == 13 * 16 + 8, "stripeCount は c13 の z に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardConstant, stripeSpeed) == 13 * 16 + 12, "stripeSpeed は c13 の w に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardConstant, accentColor) == 14 * 16, "accentColor は c14 に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardConstant, lightDirection) == 15 * 16, "lightDirection は c15 の xyz に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardConstant, ambient) == 15 * 16 + 12, "ambient は c15 の w に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardConstant, lightColor) == 16 * 16, "lightColor は c16 に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardConstant, waveAmplitude) == 17 * 16, "waveAmplitude は c17 の x に置く(INCBoard.hlsli と合わせる)");
	static_assert(offsetof(BoardConstant, waveSpeed) == 17 * 16 + 12, "waveSpeed は c17 の w に置く(INCBoard.hlsli と合わせる)");

	// 板を自作のシェーダー(VSBoard・PSBoard)で描く描画コンポーネント。
	// Component の派生クラスで、GameObject に AddComponent で付ける。描くメッシュは SetBaseMesh で指定する。
	// メッシュは、頂点に位置・法線・UV を持つ形(VertexPositionNormalTexture)にする
	class BoardDraw : public Component
	{
	public :
		// コンストラクタとデストラクタ
		explicit BoardDraw(const std::shared_ptr<GameObject>& gameObjectPtr);
		~BoardDraw() override = default;

		// 生成時に1度だけ呼ばれる初期化用関数。定数バッファとパイプラインステートを用意する
		void OnCreate() override;

		// STEP2: 毎フレーム呼ばれる更新用関数。時間を進める
		void OnUpdate(double elapsedTime) override;

		// 毎フレーム、シェーダーに渡す値を作る
		void OnUpdateConstantBuffers() override;

		// 作った値を、GPU から読める定数バッファへ書き込む
		void OnCommitConstantBuffers() override;

		// 描画する
		void OnSceneDraw(ID3D12GraphicsCommandList* pCommandList) override;

	private:
		// フレームごとの定数バッファを作る
		void CreateConstantBuffers();

		// パイプラインステート(どのシェーダーで、どんな設定で描くか)を用意する
		void CreatePipelineState();

		// このフレームの定数バッファの中身。OnUpdateConstantBuffers で作り、OnCommitConstantBuffers で GPU 側へ写す
		BoardConstant m_constant{};
		// フレームリソースの中の、このコンポーネントの定数バッファの番号
		size_t m_constantIndex = 0;
		// STEP2: このコンポーネントができてからの時間(秒)。シェーダーに渡して、色を変える元にする
		float m_time = 0.0f;
	};
}
// end namespace basecross
