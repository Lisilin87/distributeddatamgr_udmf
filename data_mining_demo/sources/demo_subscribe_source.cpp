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
 * 这是一个订阅型 Source 示例。
 *
 * 它和 timer source 的区别只在“触发方式”：
 * 1. timer source 由定时器触发。
 * 2. subscribe source 由订阅事件触发。
 *
 * 但对框架内部来说，两者最终都会产出同一种统一数据载体：
 * 也就是带 Schema 的 RecordBatch。
 */

#define LOG_TAG "DmDemoSubSrc"

#include "hilog/log.h"
#include "plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr int32_t E_ERROR = -1;
constexpr OHOS::HiviewDFX::HiLogLabel LABEL = { LOG_CORE, 0xD001611, "DmDemoSubSrc" };

std::shared_ptr<Schema> GetOutputSchema()
{
    static auto schema = Schema::Create({
        {"event_name", FieldType::STRING},
        {"event_time", FieldType::INT64},
    });
    return schema;
}
} // namespace

class DemoSubscribeSource final : public Source {
public:
    std::string GetName() const override
    {
        return "demo_subscribe_source";
    }

    int32_t OnInitialize() override
    {
        return E_OK;
    }

    int32_t Trigger(std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override
    {
        (void)context;
        (void)notifier;
        return E_ERROR;
    }

    int32_t Subscribe(
        const std::string &topic, std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override
    {
        if (notifier == nullptr) {
            return E_ERROR;
        }
        OHOS::HiviewDFX::HiLog::Info(LABEL, "data_mining_demo subscribe source fired");

        /*
         * 这里构造一条订阅事件数据，然后交给 notifier。
         * 下游不需要知道这条数据来自订阅还是定时器，
         * 只需要按照 Schema 和字段名处理即可。
         */
        auto schema = GetOutputSchema();
        auto record = Record::Create(schema);
        record->SetString("event_name", "screen_on");
        record->SetInt64("event_time", static_cast<int64_t>(1234567890));

        auto batch = RecordBatch::FromRecord(record);
        notifier->Notify(context, topic, batch);
        return E_OK;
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

std::shared_ptr<PluginModule> BuildSubscribeSourceModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libdemo_subscribe_source_plugin.so";
    module->AddSource("demo_subscribe_source", []() { return std::make_shared<DemoSubscribeSource>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildSubscribeSourceModule)
