/*!
@file Stage.cpp
@brief 親ステージクラス　実体
*/

#include "stdafx.h"

namespace basecross {

	void Stage::OnUpdateConstantBuffers()
	{
		for (auto& v : m_gameObjectVec) {
			v->OnUpdateConstantBuffers();
		}
	}

	void Stage::OnCommitConstantBuffers()
	{
		for (auto& v : m_gameObjectVec) {
			v->OnCommitConstantBuffers();
		}
	}

	//ステージ内の更新（シーンからよばれる）
	void Stage::UpdateStage(double elapsedTime) {
		//追加・削除まちオブジェクトの追加と削除
		SetWaitToObjectVec();
		//Transformコンポーネントの値をバックアップにコピー
		for (auto& ptr : GetGameObjectVec()) {
			if (ptr->IsUpdateActive()) {
				auto ptr2 = ptr->GetComponent<Transform>();
				ptr2->SetToBefore();
			}
		}
		//配置オブジェクトの更新処理
		for (auto& ptr : GetGameObjectVec()) {
			if (ptr->IsUpdateActive()) {
				ptr->OnUpdate(elapsedTime);
			}
		}
		if (m_destroyFlg) {
			return;
		}
		//自身の更新処理
		if (IsUpdateActive()) {
			OnUpdate(elapsedTime);
		}
		if (m_destroyFlg) {
			return;
		}


		//配置オブジェクトのコンポーネント更新
		for (auto& ptr : GetGameObjectVec()) {
			if (ptr->IsUpdateActive()) {
				ptr->ComponentUpdate();
			}
		}
		//PhysXの更新（SetPhysicsActive(true)のステージだけ）
		if (m_physicsActive) {
			UpdatePhysics(elapsedTime);
		}
		////衝突判定
		UpdateCollision();
		//配置オブジェクトの更新後処理
		for (auto& ptr : GetGameObjectVec()) {
			if (ptr->IsUpdateActive()) {
				ptr->OnUpdate2(elapsedTime);
			}
		}
		//自身の更新後処理
		if (IsUpdateActive()) {
			OnUpdate2(elapsedTime);
		}
		//カメラとライト更新
		UpdateCameraLight(elapsedTime);
	}

	//衝突判定の更新（ステージから呼ぶ）
	//衝突判定をカスタマイズするためには
	//この関数を多重定義する
	void Stage::UpdateCollision() {
		//衝突判定管理者のUpdate(判定)
		m_collisionManager->OnUpdate(Scene::GetElapsedTime());
	}


	//PhysXの更新（ステージから呼ぶ）
	void Stage::UpdatePhysics(double elapsedTime) {
		if (m_destroyFlg) {
			return;
		}
		Physics::StepStage(this, elapsedTime, m_physicsAccumulator, m_physicsGravity);
	}


	void Stage::OnPreCreate() {
		//コリジョン管理者の作成
		m_collisionManager = ObjectFactory::Create<CollisionManager>(GetThis<Stage>());
		//パーティクル管理者の作成
		m_particleManager = ObjectFactory::Create<ParticleManager>(GetThis<Stage>());
	}

	void Stage::OnShadowDraw(ID3D12GraphicsCommandList* pCommandList) {
		for (auto& v : m_gameObjectVec) {
			//描画が無効のオブジェクトは、影も描かない
			if (!v->IsDrawActive()) {
				continue;
			}
			v->OnShadowDraw(pCommandList);
		}
	}
	void Stage::OnSceneDraw(ID3D12GraphicsCommandList* pCommandList) {
		std::vector<std::shared_ptr<GameObject>> alphaVec;
		std::vector<std::shared_ptr<GameObject>> normalVec;
		for (auto& v : m_gameObjectVec) {
			//描画が無効のオブジェクトは描かない
			if (!v->IsDrawActive()) {
				continue;
			}
			if (v->IsAlphaActive()) {
				alphaVec.push_back(v);
			}
			else {
				normalVec.push_back(v);
			}
		}
		//カメラの位置
		Vec3 CameraEye = GetCamera()->GetEye();
		//透明の3Dオブジェクトをカメラからの距離でソート
		//以下は、オブジェクトを引数に取りboolを返すラムダ式
		//--------------------------------------------------------
		auto func = [&](std::shared_ptr<GameObject>& Left, std::shared_ptr<GameObject>& Right)->bool {
			auto PtrLeftTrans = Left->GetComponent<Transform>();
			auto PtrRightTrans = Right->GetComponent<Transform>();

			auto LeftPos = PtrLeftTrans->GetWorldMatrix().transInMatrix();
			auto RightPos = PtrRightTrans->GetWorldMatrix().transInMatrix();

			auto LeftLen = bsmUtil::length(LeftPos - CameraEye);
			auto RightLen = bsmUtil::length(RightPos - CameraEye);

			return (LeftLen > RightLen);
			};
		std::sort(alphaVec.begin(), alphaVec.end(), func);
		for (auto& v : normalVec) {
			v->OnSceneDraw(pCommandList);
		}
		for (auto& v : alphaVec) {
			v->OnSceneDraw(pCommandList);
		}
		//パーティクルの描画
		m_particleManager->OnSceneDraw(pCommandList);

	}

	void Stage::OnDestroy() {
		for (auto& v : m_gameObjectVec) {
			v->OnDestroy();
		}
		//PhysXの体は、そのフレームの更新が終わるまで古いステージが残っても、新しいステージと当たらないよう、ここで世界から外す
		Physics::ReleaseStage(this);
		m_particleManager->OnDestroy();
		m_destroyFlg = true;
	}

	void Stage::SetToBefore() {
		for (auto& v : m_gameObjectVec) {
			v->SetToBefore();
		}
	}


	void Stage::PushBackGameObject(const std::shared_ptr<GameObject>& Ptr) {
		//このステージはクリエイト後である
		if (IsCreated()) {
			m_waitAddObjectVec.push_back(Ptr);
		}
		else {
			//クリエイト前
			m_gameObjectVec.push_back(Ptr);
		}
		Ptr->TransformInit();
	}

	//削除オブジェクトの設定
	void Stage::RemoveBackGameObject(const std::shared_ptr<GameObject>& Ptr) {
		m_waitRemoveObjectVec.push_back(Ptr);
	}

	void Stage::RemoveTargetGameObject(const std::shared_ptr<GameObject>& targetobj) {
		auto it = m_gameObjectVec.begin();
		while (it != m_gameObjectVec.end()) {
			if (*it == targetobj) {
				//削除されることをオブジェクトに伝える
				targetobj->ComponentDestroy();
				targetobj->OnDestroy();
				m_gameObjectVec.erase(it);
				return;
			}
			it++;
		}
	}


	void Stage::SetWaitToObjectVec() {
		//OnDestroy の中から RemoveGameObject されても壊れないように、別の変数へ移してから処理する(その分は次のフレーム)
		std::vector<std::shared_ptr<GameObject>> removeObjects;
		removeObjects.swap(m_waitRemoveObjectVec);
		for (auto& Ptr : removeObjects) {
			RemoveTargetGameObject(Ptr);
			//追加を待っている(作った直後の)オブジェクトは、追加せずに削除する
			auto it = std::find(m_waitAddObjectVec.begin(), m_waitAddObjectVec.end(), Ptr);
			if (it != m_waitAddObjectVec.end()) {
				//OnDestroy で追加待ちが増えてもよいように、先に外す
				m_waitAddObjectVec.erase(it);
				Ptr->ComponentDestroy();
				Ptr->OnDestroy();
			}
		}
		if (!m_waitAddObjectVec.empty()) {
			for (auto Ptr : m_waitAddObjectVec) {
				m_gameObjectVec.push_back(Ptr);
			}
		}
		m_waitAddObjectVec.clear();
	}
	std::shared_ptr<GameObject> Stage::GetSharedGameObject(const std::wstring& key, bool exceptionActive)const {
		std::map<const std::wstring, std::weak_ptr<GameObject> >::const_iterator it;
		//重複キーの検査
		it = m_SharedMap.find(key);
		if (it != m_SharedMap.end()) {
			auto shptr = it->second.lock();
			if (shptr) {
				return shptr;
			}
			else {
				//すでに無効
				if (exceptionActive) {
					//例外発生
					std::wstring keyerr = key;
					throw BaseException(
						L"オブジェクトが無効です",
						keyerr,
						L"Stage::GetSharedGameObject()"
					);
				}
			}
		}
		else {
			//指定の名前が見つからなかった
			if (exceptionActive) {
				//例外発生
				std::wstring keyerr = key;
				throw BaseException(
					L"オブジェクトが見つかりません",
					keyerr,
					L"Stage::GetSharedGameObject()"
				);
			}
		}
		return nullptr;
	}

	void Stage::SetSharedGameObject(const std::wstring& key, const std::shared_ptr<GameObject>& ptr) {
		std::map<const std::wstring, std::weak_ptr<GameObject> >::iterator it;
		//重複キーの検査
		it = m_SharedMap.find(key);
		if (it != m_SharedMap.end()) {
			//既に存在した
			//例外発生
			std::wstring keyerr = key;
			throw BaseException(
				L"同名のシェアオブジェクトがあります",
				keyerr,
				L"Stage::SetSharedGameObject()"
			);
		}
		else {
			m_SharedMap[key] = ptr;
		}
	}


	std::shared_ptr<GameObjectGroup> Stage::CreateSharedObjectGroup(const std::wstring& Key) {
		try {
			std::map<const std::wstring, std::shared_ptr<GameObjectGroup> >::iterator it;
			//重複キーの検査
			it = m_SharedGroupMap.find(Key);
			if (it != m_SharedGroupMap.end()) {
				//既に存在した
				//例外発生
				std::wstring keyerr = Key;
				throw BaseException(
					L"同名のシェアオブジェクト配列があります",
					keyerr,
					L"Stage::CreateSharedObjectGroup()"
				);
			}
			else {
				auto Ptr = ObjectFactory::Create<GameObjectGroup>();
				m_SharedGroupMap[Key] = Ptr;
				return Ptr;
			}
		}
		catch (...) {
			throw;
		}
	}

	std::shared_ptr<GameObjectGroup> Stage::GetSharedObjectGroup(const std::wstring& Key, bool ExceptionActive)const {
		//重複キーの検査
		auto it = m_SharedGroupMap.find(Key);
		if (it != m_SharedGroupMap.end()) {
			//ペアのsecondを返す
			return it->second;
		}
		else {
			//指定の名前が見つからなかった
			if (ExceptionActive) {
				//例外発生
				std::wstring keyerr = Key;
				throw BaseException(
					L"指定のキーが見つかりません",
					keyerr,
					L"Stage::GetSharedObjectGroup() const"
				);
			}
		}
		return nullptr;
	}

	void Stage::SetSharedObjectGroup(const std::wstring& Key, const std::shared_ptr<GameObjectGroup>& NewPtr) {
		//重複キーの検査
		auto it = m_SharedGroupMap.find(Key);
		if (it != m_SharedGroupMap.end()) {
			//例外発生
			std::wstring keyerr = Key;
			throw BaseException(
				L"同名のシェアオブジェクト配列があります",
				keyerr,
				L"Stage::SetSharedObjectGroup()"
			);
		}
		else {
			//指定の名前が見つからなかった
			//登録できる
			m_SharedGroupMap[Key] = NewPtr;
		}
	}


	void Stage::RemoveGameObject(const std::shared_ptr<GameObject>& Obj) {
		for (auto ptr : GetGameObjectVec()) {
			if (Obj == ptr) {
				RemoveBackGameObject(Obj);
				return;
			}
		}
		//作った直後で、まだ追加を待っているオブジェクト
		for (auto ptr : m_waitAddObjectVec) {
			if (Obj == ptr) {
				RemoveBackGameObject(Obj);
				return;
			}
		}
		//存在しなくても何もしない
	}






}
// end namespace basecross
