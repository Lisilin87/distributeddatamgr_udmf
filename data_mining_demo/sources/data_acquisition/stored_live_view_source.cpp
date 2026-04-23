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
#define LOG_TAG "StoredLiveViewSource"

#include "stored_live_view_source.h"

#include <cinttypes>
#include <memory>
#include <utility>
#include "plugin_export.h"
#include "data_mining_error_code.h"
#include "live_view_event_store.h"
#include "logger.h"
#include "os_account_manager.h"
#include "record_batch.h"
#include "schema.h"
#include "watermark_manager.h"

namespace OHOS::DataMining {
using namespace OHOS::DataIntelligence;

namespace {
constexpr const char *LIVE_VIEW_REPLAY_SCHEMA = "live_view_replay";
constexpr const char *LIVE_VIEW_REPLAY_TOPIC = "live_view_replay";
}

StoredLiveViewSource::StoredLiveViewSource(std::shared_ptr<LiveViewEventStore> store)
    : store_(std::move(store))
{
}

std::string StoredLiveViewSource::GetName() const
{
    return "StoredLiveViewSource";
}

std::string StoredLiveViewSource::GetTopic() const
{
    return LIVE_VIEW_REPLAY_TOPIC;
}

std::string StoredLiveViewSource::GetSchemaType() const
{
    return LIVE_VIEW_REPLAY_SCHEMA;
}

int32_t StoredLiveViewSource::OnInitialize()
{
    if (store_ == nullptr) {
        LOG_ERROR("%{public}s init failed: store is null", GetName().c_str());
        return Status::E_ERROR;
    }

    LOG_INFO("%{public}s initialized", GetName().c_str());
    return Status::E_OK;
}

int32_t StoredLiveViewSource::Trigger(
    std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier)
{
    if (store_ == nullptr) {
        LOG_ERROR("%{public}s Trigger failed: store is null", GetName().c_str());
        return Status::E_ERROR;
    }

    if (context == nullptr) {
        LOG_ERROR("%{public}s Trigger failed: context is null", GetName().c_str());
        return Status::E_ERROR;
    }

    if (notifier == nullptr) {
        LOG_ERROR("%{public}s Trigger failed: notifier is null", GetName().c_str());
        return Status::E_ERROR;
    }

    int64_t beginCursor = ReadOptions::invalidFlag;
    const bool hasWatermark = LoadBeginCursorFromWatermark(beginCursor);
    if (hasWatermark) {
        LOG_INFO("%{public}s Trigger loaded persisted beginCursor=%{public}" PRId64,
            GetName().c_str(), beginCursor);
    } else {
        LOG_INFO("%{public}s Trigger has no persisted watermark, use invalidFlag",
            GetName().c_str());
    }

    StoredLiveViewQueryResult queryResult;
    if (!store_->QueryAfterCursor(beginCursor, QUERY_LIMIT, queryResult)) {
        LOG_ERROR("%{public}s QueryAfterCursor failed, beginCursor=%{public}" PRId64,
            GetName().c_str(), beginCursor);
        return Status::E_ERROR;
    }

    if (queryResult.records.empty()) {
        LOG_INFO("%{public}s Trigger skipped: no new record, beginCursor=%{public}" PRId64,
            GetName().c_str(), beginCursor);
        return Status::E_OK;
    }

    auto dataValue = BuildDataValue(queryResult);
    if (dataValue == nullptr) {
        LOG_ERROR("%{public}s BuildDataValue returned null", GetName().c_str());
        return Status::E_ERROR;
    }

    notifier->Notify(context, GetTopic(), dataValue);

    LOG_INFO("%{public}s Trigger notify success: topic=%{public}s, begin=%{public}" PRId64
        ", end=%{public}" PRId64 ", maxCursor=%{public}" PRId64
        ", hasMore=%{public}d, count=%{public}zu",
        GetName().c_str(),
        GetTopic().c_str(),
        queryResult.beginCursor,
        queryResult.endCursor,
        queryResult.maxCursor,
        queryResult.hasMore,
        queryResult.records.size());

    return Status::E_OK;
}

int32_t StoredLiveViewSource::Subscribe(const std::string &topic,
    std::shared_ptr<Context> context,
    std::shared_ptr<AsyncNotifier> notifier)
{
    (void)topic;
    (void)context;
    (void)notifier;
    return Status::E_OK;
}

int32_t StoredLiveViewSource::Unsubscribe(const std::string &topic,
    std::shared_ptr<Context> context)
{
    (void)topic;
    (void)context;
    return Status::E_OK;
}

int32_t StoredLiveViewSource::OnStop()
{
    LOG_INFO("%{public}s stopped", GetName().c_str());
    return Status::E_OK;
}

bool StoredLiveViewSource::LoadBeginCursorFromWatermark(int64_t &beginCursor) const
{
    beginCursor = ReadOptions::invalidFlag;
    const int32_t userId = GetUserId();
    if (userId < 0) {
        LOG_ERROR("%{public}s LoadBeginCursorFromWatermark failed: invalid user id",
            GetName().c_str());
        return false;
    }
    return WatermarkManager::GetInstance().LoadWatermark(GetSchemaType(), userId, beginCursor);
}

bool StoredLiveViewSource::SaveEndCursorToWatermark(int64_t endCursor) const
{
    const int32_t userId = GetUserId();
    if (userId < 0) {
        LOG_ERROR("%{public}s SaveEndCursorToWatermark failed: invalid user id",
            GetName().c_str());
        return false;
    }
    return WatermarkManager::GetInstance().SaveWatermark(GetSchemaType(), userId, endCursor);
}

int32_t StoredLiveViewSource::GetUserId() const
{
    int32_t localId = -1;
    auto ret = AccountSA::OsAccountManager::GetForegroundOsAccountLocalId(localId);
    if (ret != ERR_OK) {
        LOG_ERROR("%{public}s get user id failed, ret=%{public}d",
            GetName().c_str(), ret);
        return -1;
    }
    return localId;
}

std::shared_ptr<RecordBatch> StoredLiveViewSource::BuildDataValue(
    const StoredLiveViewQueryResult &queryResult) const
{
    auto schema = Schema::Create({
        { "cursor", FieldType::INT64 },
        { "bundleName", FieldType::STRING },
        { "notificationId", FieldType::INT32 },
        { "key", FieldType::STRING },
        { "startTimestamp", FieldType::INT64 },
        { "startLatitude", FieldType::DOUBLE },
        { "startLongitude", FieldType::DOUBLE },
        { "endTimestamp", FieldType::INT64 },
        { "endLatitude", FieldType::DOUBLE },
        { "endLongitude", FieldType::DOUBLE },
        { "deleteReason", FieldType::INT32 },
    });
    auto batch = RecordBatch::Create(schema);
    if (!batch) {
        LOG_ERROR("%{public}s BuildDataValue failed: create RecordBatch failed", GetName().c_str());
        return nullptr;
    }

    for (const auto &record : queryResult.records) {
        auto rec = Record::Create(schema);
        rec->SetInt64("cursor", record.cursor);
        rec->SetString("bundleName", record.bundleName);
        rec->SetInt32("notificationId", record.notificationId);
        rec->SetString("key", record.key);
        rec->SetInt64("startTimestamp", record.startTimestamp);
        rec->SetDouble("startLatitude", record.startLatitude);
        rec->SetDouble("startLongitude", record.startLongitude);
        rec->SetInt64("endTimestamp", record.endTimestamp);
        rec->SetDouble("endLatitude", record.endLatitude);
        rec->SetDouble("endLongitude", record.endLongitude);
        rec->SetInt32("deleteReason", record.deleteReason);
        batch->Append(rec);
    }

    LOG_INFO("%{public}s BuildDataValue success: schemaType=%{public}s, userId=%{public}d, "
             "begin=%{public}" PRId64 ", end=%{public}" PRId64 ", max=%{public}" PRId64
             ", hasMore=%{public}d, count=%{public}zu",
        GetName().c_str(),
        GetSchemaType().c_str(),
        GetUserId(),
        queryResult.beginCursor,
        queryResult.endCursor,
        queryResult.maxCursor,
        queryResult.hasMore,
        queryResult.records.size());

    return batch;
}

std::shared_ptr<PluginModule> BuildLiveViewTriggerSourceModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libliveview_trigger_source_plugin.z.so";
    module->AddSource("liveview_trigger_source", []() {
        return std::make_shared<StoredLiveViewSource>(std::make_shared<LiveViewEventStore>());
    });
    return module;
}

} // namespace OHOS::DataMining

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::BuildLiveViewTriggerSourceModule)