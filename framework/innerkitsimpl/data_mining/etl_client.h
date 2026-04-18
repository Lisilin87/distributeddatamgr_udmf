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

#ifndef OHOS_DATA_MINING_ETL_CLIENT_H
#define OHOS_DATA_MINING_ETL_CLIENT_H

#include <memory>
#include <string>

#include "context.h"
#include "data_mining_error_code.h"
#include "visibility.h"

namespace OHOS {
namespace DataMining {

struct TriggerRequest {
    std::string scene;
    std::string pipelineName;
    std::string sourceName;
    std::shared_ptr<Context> context;
};

class ETLClient {
public:
    static ETLClient &GetInstance();

    // 主动触发 pipeline 运行
    // @param scene 场景标签（必填，精确匹配）
    // @param pipelineName pipeline名称（可选，为空则触发该scene下所有pipeline）
    // @param sourceName source节点名称（可选，为空则触发pipeline首个source）
    // @param context 上下文数据（由客户端传入）
    // @return 状态码
    Status API_EXPORT TriggerPipeline(const std::string &scene,
                                     const std::string &pipelineName,
                                     const std::string &sourceName,
                                     std::shared_ptr<Context> context);

    // 设置 scene 是否开启
    // @param scene 场景标签（必填）
    // @param enabled true=开启，false=关闭
    // @return 状态码
    Status API_EXPORT SetSceneEnabled(const std::string &scene, bool enabled);

private:
    ETLClient() = default;
    ~ETLClient() = default;
    ETLClient(const ETLClient &obj) = delete;
    ETLClient &operator=(const ETLClient &obj) = delete;

    std::string SerializeRequest(const std::string &scene,
                                 const std::string &pipelineName,
                                 const std::string &sourceName,
                                 std::shared_ptr<Context> context);
};

} // namespace DataMining
} // namespace OHOS

#endif // OHOS_DATA_MINING_ETL_CLIENT_H
