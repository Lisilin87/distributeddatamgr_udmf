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
#define LOG_TAG "DataMiningSmsSubscribeSource"

#include "sms_subscribe_source.h"

#include <cinttypes>
#include <memory>
#include <utility>

#include "data_mining_error_code.h"
#include "logger.h"
#include "os_account_manager.h"
#include "plugin_export.h"
#include "schema.h"

namespace OHOS::DataMining {
using namespace OHOS::DataIntelligence;

void MessageSubscribeSource::MessageRelationObserver::OnChange(const ChangeInfo &changeInfo)
{
    auto owner = owner_.lock();
    if (!owner) {
        return;
    }
    owner->OnDataChanged(changeInfo);
}

std::string MessageSubscribeSource::GetName() const
{
    return GetSourceName();
}

std::string MessageSubscribeSource::GetSourceName() const
{
    return "MessageSubscribeSource";
}

std::string MessageSubscribeSource::GetUri() const
{
    return "systemdata://Message?user=" + std::to_string(GetUserId());
}

std::string MessageSubscribeSource::GetTopic() const
{
    return "message.changed";
}

std::string MessageSubscribeSource::GetSchemaType() const
{
    return "Message";
}

std::vector<std::string> MessageSubscribeSource::GetColumns() const
{
    return {"entityName", "content", "createDate", "direction"};
}

int32_t MessageSubscribeSource::GetUserId() const
{
    int32_t localId = -1;
    auto ret = AccountSA::OsAccountManager::GetForegroundOsAccountLocalId(localId);
    if (ret != ERR_OK) {
        LOG_ERROR("%{public}s invalid user id", GetSourceName().c_str());
    }
    return localId;
}

int32_t MessageSubscribeSource::OnInitialize()
{
    LOG_INFO("sms subscribe source OnInitialize enter");
    int32_t error = Status::E_OK;
    helper_ = SystemDataHelper::CreateSystemDataHelper(GetUri(), error);
    if (!helper_) {
        LOG_ERROR("%{public}s init failed: helper is null, error=%{public}d",
            GetSourceName().c_str(), error);
        return Status::E_ERROR;
    }

    const int32_t ret = RegisterObserver();
    if (ret != Status::E_OK) {
        LOG_ERROR("%{public}s RegisterObserver failed, ret=%{public}d",
            GetSourceName().c_str(), ret);
        helper_.reset();
        return ret;
    }

    LOG_INFO("%{public}s initialized", GetSourceName().c_str());
    return Status::E_OK;
}

int32_t MessageSubscribeSource::RegisterObserver()
{
    if (!helper_) {
        LOG_ERROR("%{public}s RegisterObserver failed: helper is null",
            GetSourceName().c_str());
        return Status::E_ERROR;
    }

    auto self = shared_from_this();
    if (!self) {
        LOG_ERROR("%{public}s RegisterObserver failed: shared_from_this null",
            GetSourceName().c_str());
        return Status::E_ERROR;
    }

    SubscribeConfig config;
    config.predicates = DataSharePredicates();

    observer_ = std::make_shared<MessageRelationObserver>(self);
    const int32_t ret = helper_->OnDataChange(GetUri(), config, observer_);
    if (ret != Status::E_OK) {
        LOG_ERROR("%{public}s OnDataChange failed, ret=%{public}d",
            GetSourceName().c_str(), ret);
        observer_.reset();
        return ret;
    }

    LOG_INFO("%{public}s subscribed uri=%{public}s",
        GetSourceName().c_str(), GetUri().c_str());
    return Status::E_OK;
}

int32_t MessageSubscribeSource::Trigger(
    std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier)
{
    (void)context;
    (void)notifier;
    LOG_INFO("%{public}s is subscribe-type source, Trigger ignored",
        GetSourceName().c_str());
    return Status::E_OK;
}

int32_t MessageSubscribeSource::Subscribe(const std::string &topic,
    std::shared_ptr<Context> context,
    std::shared_ptr<AsyncNotifier> notifier)
{   
    LOG_INFO("sms subscribe source Subscribe enter");
    (void)topic;
    if (!context || !notifier) {
        LOG_ERROR("%{public}s Subscribe failed: context or notifier is null",
            GetSourceName().c_str());
        return Status::E_ERROR;
    }

    {
        std::lock_guard<std::mutex> lock(subscribeMutex_);
        subscribedContext_ = context;
        subscribedNotifier_ = notifier;
        subscribed_ = true;
    }

    LOG_INFO("%{public}s Subscribe success", GetSourceName().c_str());
    return Status::E_OK;
}

int32_t MessageSubscribeSource::Unsubscribe(const std::string &topic, std::shared_ptr<Context> context)
{
    (void)topic;
    (void)context;

    {
        std::lock_guard<std::mutex> lock(subscribeMutex_);
        subscribed_ = false;
        subscribedContext_.reset();
        subscribedNotifier_.reset();
    }

    LOG_INFO("%{public}s Unsubscribe success", GetSourceName().c_str());
    return Status::E_OK;
}

int32_t MessageSubscribeSource::OnStop()
{
    {
        std::lock_guard<std::mutex> lock(subscribeMutex_);
        subscribed_ = false;
        subscribedContext_.reset();
        subscribedNotifier_.reset();
    }

    if (helper_ && observer_) {
        const int32_t ret = helper_->OffDataChange(GetUri(), observer_);
        if (ret != Status::E_OK) {
            LOG_WARN("%{public}s OffDataChange failed, ret=%{public}d",
                GetSourceName().c_str(), ret);
        }
    }

    observer_.reset();
    helper_.reset();
    latestObservedCursor_.store(ReadOptions::invalidFlag);
    lastDispatchedCursor_.store(ReadOptions::invalidFlag);
    dispatching_.store(false);

    LOG_INFO("%{public}s stopped", GetSourceName().c_str());
    return Status::E_OK;
}

void MessageSubscribeSource::OnDataChanged(const RelationObserver::ChangeInfo &changeInfo)
{
    LOG_INFO("sms subscribe source OnDataChanged enter");
    const int64_t newCursor = changeInfo.cursor_;
    int64_t oldCursor = latestObservedCursor_.load();
    while (newCursor > oldCursor &&
           !latestObservedCursor_.compare_exchange_weak(oldCursor, newCursor)) {
    }

    LOG_INFO("%{public}s observed change, cursor=%{public}" PRId64
        ", latestObservedCursor=%{public}" PRId64,
        GetSourceName().c_str(),
        newCursor,
        latestObservedCursor_.load());

    bool expected = false;
    if (!dispatching_.compare_exchange_strong(expected, true)) {
        LOG_INFO("%{public}s dispatch already running, skip reentry",
            GetSourceName().c_str());
        return;
    }

    do {
        (void)NotifyIncrementalMessages();
        dispatching_.store(false);

        const int64_t observed = latestObservedCursor_.load();
        const int64_t dispatched = lastDispatchedCursor_.load();
        if (!IsCursorValid(observed) || observed <= dispatched) {
            break;
        }

        expected = false;
    } while (dispatching_.compare_exchange_strong(expected, true));
}

bool MessageSubscribeSource::QueryLatestBatch(
    int64_t beginCursor,
    SubscribeMessagePageInfo &pageInfo,
    std::shared_ptr<DataShareResultSet> &resultSet)
{
    pageInfo.beginCursor = beginCursor;
    pageInfo.endCursor = beginCursor;
    pageInfo.maxCursor = beginCursor;
    pageInfo.hasMore = false;
    resultSet.reset();

    if (!helper_) {
        LOG_ERROR("%{public}s QueryLatestBatch failed: helper is null",
            GetSourceName().c_str());
        return false;
    }

    ReadOptions options;
    options.currentCursor = beginCursor;
    options.schemaType = GetSchemaType();
    options.columns = GetColumns();

    int32_t error = Status::E_OK;
    auto queryResult = helper_->Query(GetUri(), options, error);
    if (error != Status::E_OK || !queryResult) {
        LOG_ERROR("%{public}s QueryLatestBatch failed, error=%{public}d",
            GetSourceName().c_str(), error);
        return false;
    }

    resultSet = queryResult->resultSet;
    pageInfo.maxCursor = queryResult->maxCursor;

    const int64_t endCursor = ExtractBatchEndCursor(resultSet);
    if (IsCursorValid(endCursor)) {
        pageInfo.endCursor = endCursor;
    }

    pageInfo.hasMore = IsCursorValid(pageInfo.endCursor) &&
                       IsCursorValid(pageInfo.maxCursor) &&
                       pageInfo.endCursor < pageInfo.maxCursor;

    LOG_INFO("%{public}s QueryLatestBatch success: begin=%{public}" PRId64
        ", end=%{public}" PRId64 ", max=%{public}" PRId64 ", hasMore=%{public}d",
        GetSourceName().c_str(),
        pageInfo.beginCursor,
        pageInfo.endCursor,
        pageInfo.maxCursor,
        pageInfo.hasMore);
    return true;
}

int64_t MessageSubscribeSource::ExtractBatchEndCursor(
    const std::shared_ptr<DataShareResultSet> &resultSet) const
{
    if (!resultSet) {
        return ReadOptions::invalidFlag;
    }

    int32_t rowCount = 0;
    if (resultSet->GetRowCount(rowCount) != Status::E_OK || rowCount <= 0) {
        return ReadOptions::invalidFlag;
    }

    int32_t presetCursorIdx = -1;
    if (resultSet->GetColumnIndex("preset_cursor", presetCursorIdx) != Status::E_OK ||
        presetCursorIdx < 0) {
        LOG_WARN("%{public}s ExtractBatchEndCursor failed: preset_cursor not found",
            GetSourceName().c_str());
        return ReadOptions::invalidFlag;
    }

    int64_t endCursor = ReadOptions::invalidFlag;
    for (int32_t i = 0; i < rowCount; ++i) {
        if (resultSet->GoToRow(i) != Status::E_OK) {
            LOG_WARN("%{public}s ExtractBatchEndCursor GoToRow(%{public}d) failed",
                GetSourceName().c_str(), i);
            break;
        }

        int64_t rowCursor = ReadOptions::invalidFlag;
        if (GetCursorIfValid(resultSet, presetCursorIdx, rowCursor)) {
            endCursor = rowCursor;
        }
    }

    if (rowCount > 0) {
        (void)resultSet->GoToRow(0);
    }
    return endCursor;
}

std::vector<SubscribeMessageItem> MessageSubscribeSource::ParseMessageResultSet(
    const std::shared_ptr<DataShareResultSet> &resultSet) const
{
    std::vector<SubscribeMessageItem> messages;
    if (!resultSet) {
        return messages;
    }

    int32_t entityNameIdx = -1;
    int32_t contentIdx = -1;
    int32_t createDateIdx = -1;
    int32_t directionIdx = -1;

    (void)resultSet->GetColumnIndex("entityName", entityNameIdx);
    (void)resultSet->GetColumnIndex("content", contentIdx);
    (void)resultSet->GetColumnIndex("createDate", createDateIdx);
    (void)resultSet->GetColumnIndex("direction", directionIdx);

    messages.reserve(DEFAULT_MAX_BATCH_SIZE);

    size_t count = 0;
    while (count < DEFAULT_MAX_BATCH_SIZE && resultSet->GoToNextRow() == Status::E_OK) {
        SubscribeMessageItem item;
        (void)GetStringIfValid(resultSet, entityNameIdx, item.entityName);
        (void)GetStringIfValid(resultSet, contentIdx, item.content);
        (void)GetLongIfValid(resultSet, createDateIdx, item.createDate);
        (void)GetIntIfValid(resultSet, directionIdx, item.direction);
        messages.emplace_back(std::move(item));
        ++count;
    }

    return messages;
}

std::shared_ptr<RecordBatch> MessageSubscribeSource::BuildRecordBatch(
    const std::vector<SubscribeMessageItem> &messages) const
{
    auto schema = Schema::Create({
        {"entityName", FieldType::STRING},
        {"content", FieldType::STRING},
        {"createDate", FieldType::INT64},
        {"direction", FieldType::INT32},
    });
    auto batch = RecordBatch::Create(schema);
    if (!batch) {
        LOG_ERROR("%{public}s BuildRecordBatch failed: create RecordBatch failed",
            GetSourceName().c_str());
        return nullptr;
    }

    for (const auto &msg : messages) {
        auto record = Record::Create(schema);
        if (!record) {
            LOG_WARN("%{public}s BuildRecordBatch skip null record",
                GetSourceName().c_str());
            continue;
        }
        record->SetString("entityName", msg.entityName);
        record->SetString("content", msg.content);
        record->SetInt64("createDate", msg.createDate);
        record->SetInt32("direction", msg.direction);
        batch->Append(record);
    }

    return batch;
}

bool MessageSubscribeSource::GetStringIfValid(
    const std::shared_ptr<DataShareResultSet> &resultSet,
    int32_t columnIdx, std::string &out) const
{
    if (!resultSet || columnIdx < 0) {
        return false;
    }
    return resultSet->GetString(columnIdx, out) == Status::E_OK;
}

bool MessageSubscribeSource::GetLongIfValid(
    const std::shared_ptr<DataShareResultSet> &resultSet,
    int32_t columnIdx, int64_t &out) const
{
    if (!resultSet || columnIdx < 0) {
        return false;
    }
    return resultSet->GetLong(columnIdx, out) == Status::E_OK;
}

bool MessageSubscribeSource::GetIntIfValid(
    const std::shared_ptr<DataShareResultSet> &resultSet,
    int32_t columnIdx, int32_t &out) const
{
    if (!resultSet || columnIdx < 0) {
        return false;
    }
    return resultSet->GetInt(columnIdx, out) == Status::E_OK;
}

bool MessageSubscribeSource::GetCursorIfValid(
    const std::shared_ptr<DataShareResultSet> &resultSet,
    int32_t columnIdx, int64_t &out) const
{
    if (!resultSet || columnIdx < 0) {
        return false;
    }
    if (resultSet->GetLong(columnIdx, out) != Status::E_OK) {
        return false;
    }
    return out != ReadOptions::invalidFlag;
}

int32_t MessageSubscribeSource::NotifyIncrementalMessages()
{
    std::shared_ptr<Context> context;
    std::shared_ptr<AsyncNotifier> notifier;
    {
        std::lock_guard<std::mutex> lock(subscribeMutex_);
        if (!subscribed_ || !subscribedContext_ || !subscribedNotifier_) {
            LOG_WARN("%{public}s NotifyIncrementalMessages skipped: not subscribed",
                GetSourceName().c_str());
            return Status::E_OK;
        }
        context = subscribedContext_;
        notifier = subscribedNotifier_;
    }

    int64_t beginCursor = lastDispatchedCursor_.load();
    SubscribeMessagePageInfo pageInfo;
    std::shared_ptr<DataShareResultSet> resultSet;
    if (!QueryLatestBatch(beginCursor, pageInfo, resultSet)) {
        return Status::E_ERROR;
    }

    auto messages = ParseMessageResultSet(resultSet);
    if (messages.empty()) {
        if (IsCursorValid(pageInfo.endCursor)) {
            lastDispatchedCursor_.store(pageInfo.endCursor);
        }
        LOG_INFO("%{public}s no incremental messages, begin=%{public}" PRId64
            ", end=%{public}" PRId64,
            GetSourceName().c_str(),
            pageInfo.beginCursor,
            pageInfo.endCursor);
        return Status::E_OK;
    }

    auto batch = BuildRecordBatch(messages);
    if (!batch) {
        return Status::E_ERROR;
    }

    notifier->Notify(context, GetTopic(), batch);

    if (IsCursorValid(pageInfo.endCursor)) {
        lastDispatchedCursor_.store(pageInfo.endCursor);
    }

    LOG_INFO("%{public}s notify success: count=%{public}zu, begin=%{public}" PRId64
        ", end=%{public}" PRId64 ", max=%{public}" PRId64 ", hasMore=%{public}d",
        GetSourceName().c_str(),
        messages.size(),
        pageInfo.beginCursor,
        pageInfo.endCursor,
        pageInfo.maxCursor,
        pageInfo.hasMore);
    return Status::E_OK;
}

std::shared_ptr<PluginModule> BuildSMSSubscribeSourceModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libsms_subscribe_source_plugin.z.so";
    module->AddSource("sms_subscribe_source", []() {
        return std::make_shared<MessageSubscribeSource>();
    });
    return module;
}

} // namespace OHOS::DataMining

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::BuildSMSSubscribeSourceModule)