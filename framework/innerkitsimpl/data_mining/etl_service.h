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

#ifndef OHOS_DATA_MINING_ETL_SERVICE_H
#define OHOS_DATA_MINING_ETL_SERVICE_H

#include <string>

#include "iremote_broker.h"

namespace OHOS {
namespace DataMining {

class IEtlService : public IRemoteBroker {
public:
    DECLARE_INTERFACE_DESCRIPTOR(u"OHOS.DataMining.IEtlService");
    IEtlService() = default;
    ~IEtlService() override = default;

    // 触发 pipeline 运行
    // @param triggerRequest JSON 格式的触发请求，包含 scene, pipelineName, sourceName, context
    // @return 状态码
    virtual int32_t TriggerPipeline(const std::string &triggerRequest) = 0;

    // 设置 scene 是否开启，按调用者用户隔离持久化到 meta 数据库
    // @param scene 场景名（必填）
    // @param enabled true=开启，false=关闭
    // @return 状态码
    virtual int32_t SetSceneEnabled(const std::string &scene, bool enabled) = 0;
};

} // namespace DataMining
} // namespace OHOS

#endif // OHOS_DATA_MINING_ETL_SERVICE_H
