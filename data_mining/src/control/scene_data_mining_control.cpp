/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "SceneDataMiningCtrl"
#include "scene_data_mining_control.h"

#include <mutex>

#include "hilog/log.h"
#include "if_system_ability_manager.h"
#include "ikvstore_data_service.h"
#include "iservice_registry.h"
#include "message_option.h"
#include "message_parcel.h"
#include "runtime/transport_types.h"
#include "system_ability_definition.h"

namespace OHOS::DataMining {
namespace {
constexpr int32_t LOAD_SA_TIMEOUT = 5000;
constexpr int32_t IPC_SUCCESS = 0;
constexpr const char *FEATURE_NAME = "data_mining";
constexpr char16_t FEATURE_DESCRIPTOR[] = u"OHOS.DistributedData.ServiceProxy";
constexpr OHOS::HiviewDFX::HiLogLabel DATA_MINING_LABEL = { LOG_CORE, 0xD001614, "UDMF" };

#define DATA_MINING_LOGE(fmt, ...)                                                   \
    do {                                                                             \
        if (HiLogIsLoggable(DATA_MINING_LABEL.domain, LOG_TAG, LOG_ERROR)) {         \
            ((void)HILOG_IMPL(DATA_MINING_LABEL.type, LOG_ERROR, DATA_MINING_LABEL.domain, LOG_TAG, \
                "%{public}s: " fmt, __FUNCTION__, ##__VA_ARGS__));                   \
        }                                                                            \
    } while (0)

class SceneDataMiningController final {
public:
    int32_t EnableScene(const std::string &scene)
    {
        return SendRequest(SceneDataMiningRequestCode::ENABLE_SCENE, scene);
    }

    int32_t DisableScene(const std::string &scene)
    {
        return SendRequest(SceneDataMiningRequestCode::DISABLE_SCENE, scene);
    }

private:
    sptr<OHOS::DistributedKv::IKvStoreDataService> GetDataServiceLocked()
    {
        if (service_ != nullptr) {
            return service_;
        }

        auto manager = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
        if (manager == nullptr) {
            DATA_MINING_LOGE("system ability manager is null");
            return nullptr;
        }

        auto remote = manager->CheckSystemAbility(DISTRIBUTED_KV_DATA_SERVICE_ABILITY_ID);
        if (remote == nullptr) {
            remote = manager->LoadSystemAbility(DISTRIBUTED_KV_DATA_SERVICE_ABILITY_ID, LOAD_SA_TIMEOUT);
        }
        if (remote == nullptr) {
            DATA_MINING_LOGE("load ddms sa failed");
            return nullptr;
        }

        service_ = iface_cast<OHOS::DistributedKv::IKvStoreDataService>(remote);
        return service_;
    }

    sptr<IRemoteObject> GetFeatureRemoteLocked()
    {
        if (featureRemote_ != nullptr) {
            return featureRemote_;
        }

        auto service = GetDataServiceLocked();
        if (service == nullptr) {
            return nullptr;
        }

        featureRemote_ = service->GetFeatureInterface(FEATURE_NAME);
        if (featureRemote_ == nullptr) {
            DATA_MINING_LOGE("get data_mining feature remote failed");
        }
        return featureRemote_;
    }

    int32_t SendRequestInnerLocked(SceneDataMiningRequestCode code, const std::string &scene)
    {
        auto remote = GetFeatureRemoteLocked();
        if (remote == nullptr) {
            return DATA_MINING_ERROR;
        }

        MessageParcel data;
        MessageParcel reply;
        MessageOption option(MessageOption::TF_SYNC);
        if (!data.WriteInterfaceToken(FEATURE_DESCRIPTOR) || !data.WriteString(scene)) {
            return DATA_MINING_ERROR;
        }

        int32_t status = remote->SendRequest(static_cast<uint32_t>(code), data, reply, option);
        if (status != IPC_SUCCESS) {
            DATA_MINING_LOGE("send scene request failed, code:%{public}u, status:%{public}d",
                static_cast<uint32_t>(code), status);
            return DATA_MINING_ERROR;
        }
        return reply.ReadInt32();
    }

    int32_t SendRequest(SceneDataMiningRequestCode code, const std::string &scene)
    {
        if (scene.empty()) {
            return DATA_MINING_ERROR;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        int32_t status = SendRequestInnerLocked(code, scene);
        if (status == DATA_MINING_SUCCESS) {
            return status;
        }

        featureRemote_ = nullptr;
        service_ = nullptr;
        return SendRequestInnerLocked(code, scene);
    }

    std::mutex mutex_;
    sptr<OHOS::DistributedKv::IKvStoreDataService> service_;
    sptr<IRemoteObject> featureRemote_;
};
} // namespace

int32_t EnableSceneDataMining(const std::string &scene)
{
    static SceneDataMiningController controller;
    return controller.EnableScene(scene);
}

int32_t DisableSceneDataMining(const std::string &scene)
{
    static SceneDataMiningController controller;
    return controller.DisableScene(scene);
}
} // namespace OHOS::DataMining

#undef DATA_MINING_LOGE
