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
#include "interfaces/payload.h"
#include "plugin/plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr int32_t E_ERROR = -1;

std::vector<std::shared_ptr<DataValue>> GetInputItems(const std::shared_ptr<DataValue> &input)
{
    auto batch = QueryInterface<IRecordBatchView>(input);
    if (batch == nullptr) {
        return { input };
    }
    return batch->GetItems();
}

std::string ReadJsonString(const Json &node, const std::string &key, const std::string &defaultValue = "")
{
    auto it = node.find(key);
    if (it == node.end() || !it->is_string()) {
        return defaultValue;
    }
    return it->get<std::string>();
}

std::string ReadField(const std::string &text, const std::string &key)
{
    const std::string token = key + "=";
    auto begin = text.find(token);
    if (begin == std::string::npos) {
        return "";
    }
    begin += token.size();
    auto end = text.find(';', begin);
    return end == std::string::npos ? text.substr(begin) : text.substr(begin, end - begin);
}
}

class TravelEntityExtractOperator final : public Operator {
public:
    std::string GetName() const override
    {
        return "travel_entity_extract_operator";
    }

    int32_t Process(std::shared_ptr<Context> context, std::shared_ptr<DataValue> input,
        std::shared_ptr<AsyncNotifier> notifier) override
    {
        if (notifier == nullptr) {
            return E_ERROR;
        }
        auto items = GetInputItems(input);
        std::string destination = "hongqiao_station";
        std::string departureTime = "2026-03-08T08:30:00+08:00";
        for (const auto &item : items) {
            if (auto text = QueryInterface<StringValue>(item); text != nullptr) {
                auto hint = ReadField(text->GetValue(), "destination");
                if (!hint.empty()) {
                    destination = hint;
                }
            }
            if (auto json = QueryInterface<JsonValue>(item); json != nullptr) {
                destination = ReadJsonString(json->GetValue(), "destination", destination);
                departureTime = ReadJsonString(json->GetValue(), "startTime", departureTime);
            }
        }

        Json output = {
            { "destination", destination },
            { "departureTime", departureTime },
            { "evidenceCount", static_cast<int32_t>(items.size()) }
        };
        notifier->Notify(context, "travel.entities", std::make_shared<JsonValue>(std::move(output)));
        return E_OK;
    }
};

std::shared_ptr<PluginModule> BuildModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libtravel_entity_extract_operator_plugin.so";
    module->AddOperator("travel_entity_extract_operator",
        []() { return std::make_shared<TravelEntityExtractOperator>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildModule)
