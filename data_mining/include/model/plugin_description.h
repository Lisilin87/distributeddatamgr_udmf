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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_MODEL_PLUGIN_DESCRIPTION_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_MODEL_PLUGIN_DESCRIPTION_H

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#include "serializable/serializable.h"

namespace OHOS::DataMining {
using ElementValue = std::variant<std::string, int32_t, int64_t, bool, double>;

struct Element final : public OHOS::DistributedData::Serializable {
    std::string key;
    ElementValue value;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};

struct TypeDescription final : public OHOS::DistributedData::Serializable {
    std::string typeName;
    std::vector<Element> elements;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};

struct OPDescription final : public OHOS::DistributedData::Serializable {
    std::string name;
    std::string type;
    TypeDescription input;
    TypeDescription output;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};

struct LibInfo final : public OHOS::DistributedData::Serializable {
    std::string path;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};

struct SAInfo final : public OHOS::DistributedData::Serializable {
    int32_t said = 0;
    int32_t code = 0;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};

struct ExtensionInfo final : public OHOS::DistributedData::Serializable {
    std::string uri;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};

struct PluginDescription final : public OHOS::DistributedData::Serializable {
    std::vector<OPDescription> ops;
    LibInfo libs;
    ExtensionInfo extension;
    SAInfo sa;

    bool Marshal(json &node) const override;
    bool Unmarshal(const json &node) override;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_MODEL_PLUGIN_DESCRIPTION_H
