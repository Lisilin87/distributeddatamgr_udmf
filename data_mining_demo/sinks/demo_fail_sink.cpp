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

#define LOG_TAG "DmDemoFailSink"

#include "hilog/log.h"
#include "plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_ERROR = -1;
constexpr OHOS::HiviewDFX::HiLogLabel LABEL = { LOG_CORE, 0xD001611, "DmDemoFailSink" };
}

class DemoFailSink final : public Sink {
public:
    std::string GetName() const override
    {
        return "demo_fail_sink";
    }

    int32_t Save(std::shared_ptr<Context> context, std::shared_ptr<RecordBatch> data) override
    {
        (void)context;
        (void)data;
        OHOS::HiviewDFX::HiLog::Error(LABEL, "data_mining_demo fail sink returns error intentionally");
        return E_ERROR;
    }
};

std::shared_ptr<PluginModule> BuildFailSinkModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libdemo_fail_sink_plugin.so";
    module->AddSink("demo_fail_sink", []() { return std::make_shared<DemoFailSink>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildFailSinkModule)
