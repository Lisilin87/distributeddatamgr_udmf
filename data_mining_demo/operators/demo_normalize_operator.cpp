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

#define LOG_TAG "DmDemoOp"

#include "hilog/log.h"
#include "plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr int32_t E_ERROR = -1;
constexpr OHOS::HiviewDFX::HiLogLabel LABEL = { LOG_CORE, 0xD001611, "DmDemoOp" };

}

class DemoNormalizeOperator final : public Operator {
public:
    std::string GetName() const override
    {
        return "demo_normalize_operator";
    }

    int32_t Process(std::shared_ptr<Context> context, const std::vector<OperatorInput> &inputs,
        std::shared_ptr<AsyncNotifier> notifier) override
    {
        (void)inputs;
        if (notifier == nullptr) {
            return E_ERROR;
        }
        OHOS::HiviewDFX::HiLog::Info(LABEL, "data_mining_demo operator processed");
        notifier->Notify(context, "demo.normalized", std::make_shared<DataValue>());
        return E_OK;
    }
};

std::shared_ptr<PluginModule> BuildNormalizeOperatorModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libdemo_normalize_operator_plugin.so";
    module->AddOperator("demo_normalize_operator", []() { return std::make_shared<DemoNormalizeOperator>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildNormalizeOperatorModule)
