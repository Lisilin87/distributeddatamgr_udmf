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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_MODEL_PIPELINE_DESCRIPTION_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_MODEL_PIPELINE_DESCRIPTION_H

#include <cstdint>
#include <string>
#include <vector>

#include "serializable/serializable.h"

namespace OHOS::DataMining {
// 订阅型 source 的静态配置。DDMS 侧据此完成 topic 订阅，并把数据回调转发给 ETL SA。
struct SourceSubscription final : public OHOS::DistributedData::Serializable {
    std::string sourceName;
    std::string topic;
    std::string parameters;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};

// 定时/手动触发型 source 的静态配置。interval 由 DDMS 侧定时器消费，parameters 会透传到 Context。
struct SourceTimer final : public OHOS::DistributedData::Serializable {
    std::string sourceName;
    int32_t interval = 0;
    std::string parameters;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};

// pipeline 根触发信息。
// - subscriptions: 订阅类 source 的显式配置
// - timers: 定时类 source 的显式配置
// - 其余字段保留给历史/manual/hybrid 场景做兼容
struct TriggerInfo final : public OHOS::DistributedData::Serializable {
    std::string type;
    int32_t interval = 0;
    int32_t eventType = 0;
    std::string nextOrAnd;
    std::vector<SourceSubscription> subscriptions;
    std::vector<SourceTimer> timers;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};

// 有向图中的一个节点。tree 从 source 出发，最终流向 operator/sink。
struct OpNode final : public OHOS::DistributedData::Serializable {
    std::string opName;
    std::string mode;
    std::string topic;
    std::vector<OpNode> children;
    std::vector<std::string> output;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};

// pipeline 的完整描述。DDMS 负责解析和触发，ETL SA 负责根据 tree 做运行时执行。
struct PipelineDescription final : public OHOS::DistributedData::Serializable {
    std::string name;
    std::vector<std::string> scene;
    TriggerInfo trigger;
    OpNode tree;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_MODEL_PIPELINE_DESCRIPTION_H
