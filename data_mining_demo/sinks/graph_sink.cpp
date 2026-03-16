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

#include <iostream>
#include <vector>

#include "interfaces/basic_value.h"
#include "plugin/plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
}

class GraphSink final : public Sink {
public:
    std::string GetName() const override
    {
        return "graph_sink";
    }

    int32_t Save(std::shared_ptr<Context> context, std::shared_ptr<DataValue> data) override
    {
        if (auto text = QueryInterface<StringValue>(data); text != nullptr) {
            savedRecords_.push_back(text->GetValue());
            std::cout << "[graph_sink] save record: " << savedRecords_.back() << std::endl;
        } else if (auto json = QueryInterface<JsonValue>(data); json != nullptr) {
            savedRecords_.push_back(json->GetValue().dump());
            std::cout << "[graph_sink] save record: " << savedRecords_.back() << std::endl;
        }
        if (context != nullptr && !context->GetParameters().empty()) {
            std::cout << "[graph_sink] trigger parameters: " << context->GetParameters() << std::endl;
        }
        return E_OK;
    }

private:
    std::vector<std::string> savedRecords_;
};

std::shared_ptr<PluginModule> BuildModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libgraph_sink_plugin.so";
    module->AddSink("graph_sink", []() { return std::make_shared<GraphSink>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildModule)
