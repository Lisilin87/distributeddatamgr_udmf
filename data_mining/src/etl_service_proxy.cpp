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

#define LOG_TAG "EtlServiceProxy"
#include "etl_service_proxy.h"

#include "data_mining_error_code.h"
#include "ipc_skeleton.h"
#include "message_option.h"

namespace OHOS {
namespace DataMining {

EtlServiceProxy::EtlServiceProxy(const sptr<IRemoteObject> &object) : IRemoteProxy<IEtlService>(object)
{
}

int32_t EtlServiceProxy::TriggerPipeline(const std::string &triggerRequest)
{
    MessageParcel data;
    MessageParcel reply;
    MessageOption option(MessageOption::TF_SYNC);

    // Write the trigger request as string
    if (!data.WriteString(triggerRequest)) {
        return E_INVALID_PARAMETERS;
    }

    int32_t result = SendRequest(EtlIpcCode::TRIGGER_PIPELINE, data, reply, option);
    if (result != E_OK) {
        return result;
    }

    return reply.ReadInt32();
}

int32_t EtlServiceProxy::SetSceneEnabled(const std::string &scene, bool enabled)
{
    if (scene.empty()) {
        return E_INVALID_PARAMETERS;
    }

    MessageParcel data;
    MessageParcel reply;
    MessageOption option(MessageOption::TF_SYNC);

    if (!data.WriteString(scene)) {
        return E_INVALID_PARAMETERS;
    }
    if (!data.WriteBool(enabled)) {
        return E_INVALID_PARAMETERS;
    }

    int32_t result = SendRequest(EtlIpcCode::SET_SCENE_ENABLED, data, reply, option);
    if (result != E_OK) {
        return result;
    }
    return reply.ReadInt32();
}

int32_t EtlServiceProxy::SendRequest(EtlIpcCode code, MessageParcel &data, MessageParcel &reply, MessageOption &option)
{
    sptr<IRemoteObject> remote = Remote();
    if (remote == nullptr) {
        return E_INVALID_STATE;
    }

    // Send request using the feature code for data_mining
    int32_t ret = remote->SendRequest(static_cast<uint32_t>(code), data, reply, option);
    return ret;
}

} // namespace DataMining
} // namespace OHOS
