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
}

class BehaviorParserOperator final : public Operator {
public:
    std::string GetName() const override
    {
        return "behavior_parser_operator";
    }

    int32_t Process(std::shared_ptr<Context> context, std::shared_ptr<DataValue> input,
        std::shared_ptr<AsyncNotifier> notifier) override
    {
        if (notifier == nullptr) {
            return E_ERROR;
        }
        auto text = QueryInterface<StringValue>(input);
        std::string message = text == nullptr ? "" : text->GetValue();
        std::string parsed = "intent=observe;destination=";
        if (message.find("hongqiao_station") != std::string::npos) {
            parsed = "intent=one_touch_taxi;destination=hongqiao_station";
        }
        parsed += ";message=" + message;
        notifier->Notify(context, "behavior.parsed", std::make_shared<StringValue>(std::move(parsed)));
        return E_OK;
    }
};

std::shared_ptr<PluginModule> BuildModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libbehavior_parser_operator_plugin.so";
    module->AddOperator("behavior_parser_operator", []() { return std::make_shared<BehaviorParserOperator>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildModule)
