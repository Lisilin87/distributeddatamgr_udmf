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

/*
 * 这是一个最基础的 Source 示例。
 * 它负责定时产出一条设备电量数据，并把这条数据包装成 RecordBatch 发给下游。
 *
 * 这段代码主要想让内部同学记住三件事：
 * 1. Source 先定义输出 Schema，明确自己会产出哪些字段。
 * 2. 每一条数据都写进 Record，再由 RecordBatch 作为统一载体对外传递。
 * 3. 下游看到的不是某个自定义 C++ 对象，而是一批“带 Schema 的行数据”。
 */

#define LOG_TAG "DmDemoTimerSrc"

#include "hilog/log.h"
#include "plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr int32_t E_ERROR = -1;
constexpr OHOS::HiviewDFX::HiLogLabel LABEL = { LOG_CORE, 0xD001611, "DmDemoTimerSrc" };

std::shared_ptr<Schema> GetOutputSchema()
{
    static auto schema = Schema::Create({
        {"device_id", FieldType::STRING},
        {"battery",   FieldType::INT32},
        {"timestamp", FieldType::INT64},
    });
    return schema;
}
} // namespace

class DemoTimerSource final : public Source {
public:
    std::string GetName() const override
    {
        return "demo_timer_source";
    }

    int32_t OnInitialize() override
    {
        return E_OK;
    }

    int32_t Trigger(std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override
    {
        if (notifier == nullptr) {
            return E_ERROR;
        }
        OHOS::HiviewDFX::HiLog::Info(LABEL, "data_mining_demo timer source fired");

        /* 先拿到输出 Schema，再按照字段名写入一条演示数据。 */
        auto schema = GetOutputSchema();
        auto record = Record::Create(schema);
        record->SetString("device_id", "phone_001");
        record->SetInt32("battery", 85);
        record->SetInt64("timestamp", static_cast<int64_t>(1234567890));

        /* 框架内部统一传递 RecordBatch，即使这里只有一条数据也一样。 */
        auto batch = RecordBatch::FromRecord(record);
        notifier->Notify(context, "demo.timer.tick", batch);
        return E_OK;
    }

    int32_t Subscribe(
        const std::string &topic, std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override
    {
        (void)topic;
        (void)context;
        (void)notifier;
        return E_ERROR;
    }

    int32_t Unsubscribe(const std::string &topic, std::shared_ptr<Context> context) override
    {
        (void)topic;
        (void)context;
        return E_OK;
    }

    int32_t OnStop() override
    {
        return E_OK;
    }
};

std::shared_ptr<PluginModule> BuildTimerSourceModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libdemo_timer_source_plugin.so";
    module->AddSource("demo_timer_source", []() { return std::make_shared<DemoTimerSource>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildTimerSourceModule)
