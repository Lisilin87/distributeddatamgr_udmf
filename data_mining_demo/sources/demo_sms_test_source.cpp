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

#define LOG_TAG "DmDemoSmsTestSrc"

#include "logger.h"
#include "plugin_export.h"

namespace OHOS::DataMining {
namespace {
std::shared_ptr<Schema> GetOutputSchema()
{
    static auto schema = Schema::Create({
        {"entityName", FieldType::STRING},
        {"content", FieldType::STRING},
        {"createDate", FieldType::INT64},
        {"direction", FieldType::INT32},
    });
    return schema;
}
} // namespace

class DemoSmsTestSource final : public Source {
public:
    std::string GetName() const override
    {
        return "demo_sms_test_source";
    }

    int32_t OnInitialize() override
    {
        return Status::E_OK;
    }

    int32_t Trigger(std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override
    {
        if (notifier == nullptr) {
            LOG_ERROR("Trigger failed: notifier is null");
            return Status::E_ERROR;
        }

        auto schema = GetOutputSchema();
        auto record = Record::Create(schema);
        if (record == nullptr) {
            LOG_ERROR("Trigger failed: create record failed");
            return Status::E_ERROR;
        }
        record->SetString("entityName", "10690000");
        record->SetString("content", "【测试短信】张三预约了明天上午9点从深圳北站到宝安机场的行程。");
        record->SetInt64("createDate", 1713859200000);
        record->SetInt32("direction", 1);

        auto batch = RecordBatch::FromRecord(record);
        if (batch == nullptr) {
            LOG_ERROR("Trigger failed: create batch failed");
            return Status::E_ERROR;
        }

        LOG_INFO("demo sms test source notify one message");
        notifier->Notify(context, "message.changed", batch);
        return Status::E_OK;
    }

    int32_t Subscribe(const std::string &topic, std::shared_ptr<Context> context,
        std::shared_ptr<AsyncNotifier> notifier) override
    {
        (void)topic;
        (void)context;
        (void)notifier;
        return Status::E_ERROR;
    }

    int32_t Unsubscribe(const std::string &topic, std::shared_ptr<Context> context) override
    {
        (void)topic;
        (void)context;
        return Status::E_OK;
    }

    int32_t OnStop() override
    {
        return Status::E_OK;
    }
};

std::shared_ptr<PluginModule> BuildDemoSmsTestSourceModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libdemo_sms_test_source_plugin.so";
    module->AddSource("demo_sms_test_source", []() {
        return std::make_shared<DemoSmsTestSource>();
    });
    return module;
}
} // namespace OHOS::DataMining

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::BuildDemoSmsTestSourceModule)
