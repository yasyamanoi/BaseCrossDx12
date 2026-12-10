/*!
@file Light.h
@brief ライトクラス
@copyright WiZ Tamura Hiroki,Yamanoi Yasushi MIT License (MIT).
 MIT License URL: https://opensource.org/license/mit
*/


#pragma once
#include "stdafx.h"

namespace basecross {

	//--------------------------------------------------------------------------------------
	//	ライト
	//--------------------------------------------------------------------------------------
	struct Light {
		Vec3 m_directional;	//ライトの向き
		Vec4 m_diffuseColor;	//ディフューズ色
		Vec4 m_specularColor;	//スペキュラー色
		Vec3 m_position;	//位置（使用しない場合あり）
		Vec3 m_at;		//指している場所（使用しない場合あり）

		//--------------------------------------------------------------------------------------
		/*!
		@brief	デフォルトコンストラクタ
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		Light() :
			m_directional(0, -1.0f, 0),
			m_diffuseColor(1.0f, 1.0f, 1.0f, 1.0f),
			m_specularColor(0.2f, 0.2f, 0.2f, 1.0f),
			m_position(0.0f, 0.0f, 0.0f),
			m_at(0.0f, 0.0f, 0.0f)
		{
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	コンストラクタ
		@param[in]	dir　ディレクショナル
		@param[in]	def　ディフューズ色
		@param[in]	sp スペキュラー色
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		Light(const Vec3& dir, const Vec4& def, const Vec4& sp) :
			m_directional(dir),
			m_diffuseColor(def),
			m_specularColor(sp),
			m_position(0.0f, 0.0f, 0.0f),
			m_at(0.0f, 0.0f, 0.0f)
		{
			//ライト位置の仮設定
			m_position = m_at - dir;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	コピーコンストラクタ
		@param[in]	other　コピー元ライト
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		Light(const Light& other) :
			m_directional(other.m_directional),
			m_diffuseColor(other.m_diffuseColor),
			m_specularColor(other.m_specularColor),
			m_position(other.m_position),
			m_at(other.m_at)
		{
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	代入
		@param[in]	other　代入元ライト
		@return	ライトオブジェクト
		*/
		//--------------------------------------------------------------------------------------
		Light& operator=(const Light& other) {
			if (this != &other) {
				m_directional = other.m_directional;
				m_diffuseColor = other.m_diffuseColor;
				m_specularColor = other.m_specularColor;
				m_position = other.m_position;
				m_at = other.m_at;
			}
			return *this;
		}
		~Light() {}
		//--------------------------------------------------------------------------------------
		/*!
		@brief	ライトの位置指す位置から、ディレクショナルライトを作る
		@param[in]	pos　ライト位置
		@param[in]	at　ライトの指す位置
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		void SetPositionToDirectional(const Vec3& pos, const Vec3& at) {
			m_position = pos;
			m_at = at;
			auto dir = XMVectorSubtract(XMLoadFloat3(&at), XMLoadFloat3(&pos));
			dir = XMVector3Normalize(dir);
			m_directional = Vec3(dir);
		}
	};

	//--------------------------------------------------------------------------------------
	//	ライトのセット
	//--------------------------------------------------------------------------------------
	class LightSet :public ObjectInterface {
		const size_t m_maxLights = 3;
		std::vector<Light> m_lights;
		Vec4 m_ambient;
		size_t m_mainIndex;
		//半球の環境光(空の色と地面の色)。PNTStaticDraw などが使う。Bc の部品は使わない
		Vec4 m_hemisphereSky;
		Vec4 m_hemisphereGround;
	public:
		LightSet();
		virtual ~LightSet() {}
		//--------------------------------------------------------------------------------------
		/*!
		@brief ライトの取得
		@param[in]	index	インデックス
		@return	指定のインデックスのライトを返す
		*/
		//--------------------------------------------------------------------------------------
		virtual Light GetLight(size_t index) const;
		//--------------------------------------------------------------------------------------
		/*!
		@brief ライト数の取得
		@return	ライト数
		*/
		//--------------------------------------------------------------------------------------
		virtual size_t GetNumLights() const {
			return m_lights.size();
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief ライトの設定
		@param[in]	index	インデックス
		@param[in]	light	設定するライト
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		virtual void SetLight(size_t index, const Light& light);
		//--------------------------------------------------------------------------------------
		/*!
		@brief ライトの追加
		@param[in]	light	追加するライト
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		virtual void AddLight(const Light& light);
		//--------------------------------------------------------------------------------------
		/*!
		@brief アンビエントの取得
		@return	アンビエント
		*/
		//--------------------------------------------------------------------------------------
		virtual const Vec4 GetAmbient() const { return m_ambient; }
		//--------------------------------------------------------------------------------------
		/*!
		@brief アンビエントの設定
		@param[in]	a	設定するアンビエント
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		virtual void SetAmbient(const Vec4& a) { m_ambient = a; }
		//--------------------------------------------------------------------------------------
		/*!
		@brief 半球の環境光の設定。法線の上向き成分で、地面の色から空の色へ混ぜる
		@param[in]	sky	空の色(真上を向く面の環境光)
		@param[in]	ground	地面の色(真下を向く面の環境光)
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		virtual void SetHemisphereAmbient(const Vec4& sky, const Vec4& ground) {
			m_hemisphereSky = sky;
			m_hemisphereGround = ground;
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief 半球の環境光の空の色の取得
		@return	空の色
		*/
		//--------------------------------------------------------------------------------------
		virtual const Vec4 GetHemisphereSkyColor() const { return m_hemisphereSky; }
		//--------------------------------------------------------------------------------------
		/*!
		@brief 半球の環境光の地面の色の取得
		@return	地面の色
		*/
		//--------------------------------------------------------------------------------------
		virtual const Vec4 GetHemisphereGroundColor() const { return m_hemisphereGround; }
		//--------------------------------------------------------------------------------------
		/*!
		@brief メインライトインデックスの取得
		@return	メインライトインデックス
		*/
		//--------------------------------------------------------------------------------------
		virtual size_t GetMainIndex() const { return m_mainIndex; }
		//--------------------------------------------------------------------------------------
		/*!
		@brief メインライトインデックスの設定
		@param[in]	index	設定するインデックス
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		virtual void SetMainIndex(size_t index) { m_mainIndex = index; }
		//--------------------------------------------------------------------------------------
		/*!
		@brief メインライトの取得
		@return	メインライト
		*/
		//--------------------------------------------------------------------------------------
		virtual Light GetMainBaseLight() const {
			return GetLight(GetMainIndex());
		}
		//--------------------------------------------------------------------------------------
		/*!
		@brief 初期化を行う（デフォルトのライトを作成する）
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		virtual void OnCreate();
		//--------------------------------------------------------------------------------------
		/*!
		@brief 更新処理
		@param[in]	elapsedTime 前のターンからの時間
		@return	なし
		*/
		//--------------------------------------------------------------------------------------
		virtual void OnUpdate(double elapsedTime) {}
	};




}
// end namespace basecross
