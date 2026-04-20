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

#ifndef OHOS_DATA_MINING_ETL_SERVICE_PROXY_H
#define OHOS_DATA_MINING_ETL_SERVICE_PROXY_H

#include <string>

#include "iremote_broker.h"
#include "iremote_proxy.h"

#include "etl_ipc_interface_code.h"
#include "etl_service.h"

namespace OHOS {
namespace DataMining {

class EtlServiceProxy : public IRemoteProxy<IEtlService> {
public:
    explicit EtlServiceProxy(const sptr<IRemoteObject> &object);

    int32_t TriggerPipeline(const std::string &triggerRequest) override;
    int32_t SetSceneEnabled(const std::string &scene, bool enabled) override;

private:
    static inline BrokerDelegator<EtlServiceProxy> delegator_;
    int32_t SendRequest(EtlIpcCode code, MessageParcel &data, MessageParcel &reply, MessageOption &option);
};

} // namespace DataMining
} // namespace OHOS

#endif // OHOS_DATA_MINING_ETL_SERVICE_PROXY_H
