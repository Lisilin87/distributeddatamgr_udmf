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

#define LOG_TAG "DmDemoLiveViewTestSrc"

#include "logger.h"
#include "plugin_export.h"

namespace OHOS::DataMining {
namespace {
constexpr const char *LIVE_VIEW_REPLAY_TOPIC = "live_view_replay";

std::shared_ptr<Schema> GetOutputSchema()
{
    static auto schema = Schema::Create({
        {"cursor", FieldType::INT64},
        {"bundleName", FieldType::STRING},
        {"notificationId", FieldType::INT32},
        {"key", FieldType::STRING},
        {"startTimestamp", FieldType::INT64},
        {"startLatitude", FieldType::DOUBLE},
        {"startLongitude", FieldType::DOUBLE},
        {"endTimestamp", FieldType::INT64},
        {"endLatitude", FieldType::DOUBLE},
        {"endLongitude", FieldType::DOUBLE},
        {"deleteReason", FieldType::INT32},
    });
    return schema;
}
} // namespace

class DemoLiveViewTestSource final : public Source {
public:
    std::string GetName() const override
    {
        return "demo_liveview_test_source";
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
        record->SetInt64("cursor", 1713859500000);
        record->SetString("bundleName", "com.demo.notification");
        record->SetInt32("notificationId", 1001);
        record->SetString("key", "com.demo.notification#1001");
        record->SetInt64("startTimestamp", 1713859200000);
        record->SetDouble("startLatitude", 22.611111);
        record->SetDouble("startLongitude", 114.032222);
        record->SetInt64("endTimestamp", 1713859500000);
        record->SetDouble("endLatitude", 22.627222);
        record->SetDouble("endLongitude", 113.806944);
        record->SetInt32("deleteReason", 0);

        auto batch = RecordBatch::FromRecord(record);
        if (batch == nullptr) {
            LOG_ERROR("Trigger failed: create batch failed");
            return Status::E_ERROR;
        }

        LOG_INFO("demo live view test source notify one record");
        notifier->Notify(context, LIVE_VIEW_REPLAY_TOPIC, batch);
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

std::shared_ptr<PluginModule> BuildDemoLiveViewTestSourceModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libdemo_liveview_test_source_plugin.so";
    module->AddSource("demo_liveview_test_source", []() {
        return std::make_shared<DemoLiveViewTestSource>();
    });
    return module;
}
} // namespace OHOS::DataMining

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::BuildDemoLiveViewTestSourceModule)
