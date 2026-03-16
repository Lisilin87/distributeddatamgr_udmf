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

#include "interfaces/basic_value.h"
#include "plugin/plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr int32_t E_ERROR = -1;

std::string ReadJsonString(const Json &node, const std::string &key, const std::string &defaultValue = "")
{
    auto it = node.find(key);
    if (it == node.end() || !it->is_string()) {
        return defaultValue;
    }
    return it->get<std::string>();
}

int32_t ReadJsonInt(const Json &node, const std::string &key, int32_t defaultValue = 0)
{
    auto it = node.find(key);
    if (it == node.end() || !it->is_number_integer()) {
        return defaultValue;
    }
    return it->get<int32_t>();
}
}

class ConfidenceOperator final : public Operator {
public:
    std::string GetName() const override
    {
        return "confidence_operator";
    }

    int32_t Process(std::shared_ptr<Context> context, std::shared_ptr<DataValue> input,
        std::shared_ptr<AsyncNotifier> notifier) override
    {
        if (notifier == nullptr) {
            return E_ERROR;
        }
        auto json = QueryInterface<JsonValue>(input);
        if (json == nullptr) {
            notifier->Notify(context, "scene.confidence",
                std::make_shared<StringValue>("score=0.45;decision=observe;summary=no_context"));
            return E_OK;
        }

        const auto &scene = json->GetValue();
        double score = 0.45;
        std::string decision = "observe";
        if (ReadJsonInt(scene, "supportSignals") >= 4 && !ReadJsonString(scene, "destination").empty()) {
            score = 0.92;
            decision = "recommend_taxi";
        } else if (ReadJsonInt(scene, "supportSignals") >= 2) {
            score = 0.72;
            decision = "soft_prompt";
        }

        std::string output = "score=" + std::to_string(score) + ";decision=" + decision +
            ";summary=" + ReadJsonString(scene, "recommendation");
        notifier->Notify(context, "scene.confidence", std::make_shared<StringValue>(std::move(output)));
        return E_OK;
    }
};

std::shared_ptr<PluginModule> BuildModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libconfidence_operator_plugin.so";
    module->AddOperator("confidence_operator", []() { return std::make_shared<ConfidenceOperator>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildModule)
