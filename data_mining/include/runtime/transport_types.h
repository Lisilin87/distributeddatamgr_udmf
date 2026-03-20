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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_RUNTIME_TRANSPORT_TYPES_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_RUNTIME_TRANSPORT_TYPES_H

#include <string>
#include <vector>

#include "interfaces/basic_value.h"
#include "model/pipeline_description.h"
#include "model/plugin_description.h"
#include "serializable/serializable.h"

namespace OHOS::DataMining {
inline constexpr int32_t DATA_MINING_SUCCESS = 0;
inline constexpr int32_t DATA_MINING_ERROR = -1;

enum class TransportValueType : int32_t {
    NONE = 0,
    STRING = 1,
    JSON = 2,
    BYTES = 3,
};

struct TransportValue final : public OHOS::DistributedData::Serializable {
    int32_t type = static_cast<int32_t>(TransportValueType::NONE);
    std::string text;
    std::vector<uint8_t> bytes;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};

struct DispatchRequest final : public OHOS::DistributedData::Serializable {
    std::string pipelineName;
    std::string fromNode;
    std::string topic;
    std::string contextData;
    std::string contextParameters;
    TransportValue value;
    std::vector<PluginDescription> plugins;
    PipelineDescription pipeline;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};

int32_t ConvertToTransportValue(const std::shared_ptr<DataValue> &data, TransportValue &value);
std::shared_ptr<DataValue> ConvertFromTransportValue(const TransportValue &value);
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_RUNTIME_TRANSPORT_TYPES_H
