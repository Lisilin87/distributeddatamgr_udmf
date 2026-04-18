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

#define LOG_TAG "DmDemoSink"

#include "hilog/log.h"
#include "plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr OHOS::HiviewDFX::HiLogLabel LABEL = { LOG_CORE, 0xD001611, "DmDemoSink" };
} // namespace

class DemoLogSink final : public Sink {
public:
    std::string GetName() const override
    {
        return "demo_log_sink";
    }

    int32_t Save(std::shared_ptr<Context> context, std::shared_ptr<RecordBatch> data) override
    {
        (void)context;
        if (data == nullptr || data->IsEmpty()) {
            OHOS::HiviewDFX::HiLog::Info(LABEL, "data_mining_demo sink: no data");
            return E_OK;
        }

        OHOS::HiviewDFX::HiLog::Info(LABEL, "data_mining_demo sink received %{public}d rows", data->Count());

        for (int32_t i = 0; i < data->Count(); i++) {
            auto row = data->Get(i);
            if (row == nullptr) {
                continue;
            }

            /*
             * 这里故意不写死字段名，而是直接调用 ToString()。
             * 这样这个 Sink 就能同时打印 DeviceInfo、NormResult、SubscribeEvent 等不同 Schema，
             * 非常适合做教学演示和调试观察。
             */
            OHOS::HiviewDFX::HiLog::Info(LABEL,
                "  row[%{public}d]: %{public}s", i, row->ToString().c_str());
        }
        return E_OK;
    }
};

std::shared_ptr<PluginModule> BuildLogSinkModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libdemo_log_sink_plugin.so";
    module->AddSink("demo_log_sink", []() { return std::make_shared<DemoLogSink>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildLogSinkModule)
