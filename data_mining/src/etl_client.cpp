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

#define LOG_TAG "ETLClient"
#include "etl_client.h"

#include <nlohmann/json.hpp>

#include "data_mining_error_code.h"
#include "ikvstore_data_service.h"
#include "ipc_skeleton.h"
#include "iservice_registry.h"
#include "system_ability_definition.h"
#include "logger.h"

#include "etl_service_proxy.h"

using json = nlohmann::json;

namespace OHOS {
namespace DataMining {

namespace {
constexpr const char *DATA_MINING_FEATURE_NAME = "data_mining";
}

sptr<IRemoteObject> GetDataMiningService()
{
    auto samgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (samgr == nullptr) {
        LOG_ERROR(ETL_CLIENT, "get samgr fail");
        return nullptr;
    }

    auto remote = samgr->CheckSystemAbility(DISTRIBUTED_KV_DATA_SERVICE_ABILITY_ID);
    if (remote == nullptr) {
        LOG_ERROR(ETL_CLIENT, "get kv data service fail");
        return nullptr;
    }

    sptr<DistributedKv::IKvStoreDataService> kvService =
        iface_cast<DistributedKv::IKvStoreDataService>(remote);
    if (kvService == nullptr) {
        LOG_ERROR(ETL_CLIENT, "cast to kv service fail");
        return nullptr;
    }

    return kvService->GetFeatureInterface(DATA_MINING_FEATURE_NAME);
}

ETLClient &ETLClient::GetInstance()
{
    static ETLClient instance;
    return instance;
}

std::string ETLClient::SerializeRequest(const std::string &scene,
                                        const std::string &pipelineName,
                                        const std::string &sourceName,
                                        std::shared_ptr<Context> context)
{
    json req;
    req["scene"] = scene;
    req["pipelineName"] = pipelineName;
    req["sourceName"] = sourceName;

    if (context != nullptr) {
        req["contextData"] = context->GetData();
        req["contextParameters"] = context->GetParameters();
    }

    return req.dump();
}

Status ETLClient::SetSceneEnabled(const std::string &scene, bool enabled)
{
    if (scene.empty()) {
        LOG_ERROR(ETL_CLIENT, "scene is empty");
        return E_INVALID_PARAMETERS;
    }

    sptr<IRemoteObject> remote = GetDataMiningService();
    if (remote == nullptr) {
        LOG_ERROR(ETL_CLIENT, "get data mining service fail");
        return E_IPC;
    }

    EtlServiceProxy proxy(remote);
    int32_t result = proxy.SetSceneEnabled(scene, enabled);
    if (result != E_OK) {
        LOG_ERROR(ETL_CLIENT, "set scene enabled fail, result:%{public}d", result);
        return static_cast<Status>(result);
    }
    return E_OK;
}

Status ETLClient::TriggerPipeline(const std::string &scene,
                                   const std::string &pipelineName,
                                   const std::string &sourceName,
                                   std::shared_ptr<Context> context)
{
    if (scene.empty()) {
        LOG_ERROR(ETL_CLIENT, "scene is empty");
        return E_INVALID_PARAMETERS;
    }

    // Get the data mining service remote object
    sptr<IRemoteObject> remote = GetDataMiningService();
    if (remote == nullptr) {
        LOG_ERROR(ETL_CLIENT, "get data mining service fail");
        return E_IPC;
    }

    // Create proxy and send request
    EtlServiceProxy proxy(remote);
    std::string request = SerializeRequest(scene, pipelineName, sourceName, context);

    int32_t result = proxy.TriggerPipeline(request);
    if (result != E_OK) {
        LOG_ERROR(ETL_CLIENT, "trigger pipeline fail, result:%{public}d", result);
        return static_cast<Status>(result);
    }

    return E_OK;
}

} // namespace DataMining
} // namespace OHOS
