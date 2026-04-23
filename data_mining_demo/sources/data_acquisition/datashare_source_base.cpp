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
#define LOG_TAG "DataShareSourceBase"

#include "datashare_source_base.h"
#include "os_account_manager.h"
#include <cinttypes>
#include <memory>
#include <utility>

#include "data_mining_error_code.h"
#include "logger.h"
#include "watermark_manager.h"

namespace OHOS::DataMining {
using namespace OHOS::DataIntelligence;

class DataShareBatchSourceBase::GenericRelationObserver final : public RelationObserver {
public:
    explicit GenericRelationObserver(std::weak_ptr<DataShareBatchSourceBase> owner)
        : owner_(std::move(owner))
    {}

    ~GenericRelationObserver() override = default;

    void OnChange(const ChangeInfo &changeNode) override
    {
        auto owner = owner_.lock();
        if (!owner) {
            return;
        }
        owner->OnDataChanged(changeNode);
    }

private:
    std::weak_ptr<DataShareBatchSourceBase> owner_;
};

int32_t DataShareBatchSourceBase::OnInitialize()
{
    const auto sourceName = GetSourceName();

    int32_t error = Status::E_OK;
    helper_ = SystemDataHelper::CreateSystemDataHelper(GetUri(), error);
    if (!helper_) {
        LOG_ERROR("%{public}s init failed: helper is null, error=%{public}d",
            sourceName.c_str(), error);
        return Status::E_ERROR;
    }

    const int32_t ret = RegisterObserver();
    if (ret != Status::E_OK) {
        LOG_ERROR("%{public}s RegisterObserver failed, ret=%{public}d",
            sourceName.c_str(), ret);
        helper_.reset();
        return ret;
    }

    LOG_INFO("%{public}s initialized, latestObservedCursor=%{public}" PRId64,
        sourceName.c_str(), latestObservedCursor_.load());
    return Status::E_OK;
}

int32_t DataShareBatchSourceBase::RegisterObserver()
{
    const auto sourceName = GetSourceName();

    if (!helper_) {
        LOG_ERROR("%{public}s RegisterObserver failed: helper is null", sourceName.c_str());
        return Status::E_ERROR;
    }

    auto self = weak_from_this().lock();
    if (!self) {
        LOG_ERROR("%{public}s RegisterObserver failed: object is not managed by shared_ptr",
            sourceName.c_str());
        return Status::E_ERROR;
    }

    SubscribeConfig config;
    config.predicates = DataSharePredicates();

    observer_ = std::make_shared<GenericRelationObserver>(self);

    const int32_t ret = helper_->OnDataChange(GetUri(), config, observer_);
    if (ret != Status::E_OK) {
        LOG_ERROR("%{public}s OnDataChange failed, ret=%{public}d",
            sourceName.c_str(), ret);
        observer_.reset();
        return ret;
    }

    LOG_INFO("%{public}s subscribed uri=%{public}s",
        sourceName.c_str(), GetUri().c_str());
    return Status::E_OK;
}

void DataShareBatchSourceBase::OnDataChanged(const RelationObserver::ChangeInfo &changeInfo)
{
    const auto sourceName = GetSourceName();

    const int64_t newCursor = changeInfo.cursor_;
    int64_t oldCursor = latestObservedCursor_.load();
    while (newCursor > oldCursor &&
           !latestObservedCursor_.compare_exchange_weak(oldCursor, newCursor)) {
    }

    hasPendingChange_.store(true);

    LOG_INFO("%{public}s observed change, cursor=%{public}" PRId64
        ", latestObservedCursor=%{public}" PRId64,
        sourceName.c_str(),
        newCursor,
        latestObservedCursor_.load());
}

bool DataShareBatchSourceBase::LoadBeginCursorFromWatermark(int64_t &beginCursor) const
{
    beginCursor = ReadOptions::invalidFlag;
    const int32_t userId = GetUserId();
    if (userId < 0) {
        return false;
    }
    return WatermarkManager::GetInstance().LoadWatermark(GetSchemaType(), userId, beginCursor);
}

bool DataShareBatchSourceBase::HasNewDataSince(int64_t beginCursor) const
{
    const int64_t latestCursor = latestObservedCursor_.load();
    if (!IsCursorValid(latestCursor)) {
        return false;
    }
    return beginCursor == ReadOptions::invalidFlag || latestCursor > beginCursor;
}

BatchQueryResult DataShareBatchSourceBase::QueryNextBatchInternal(
    int64_t beginCursor,
    std::shared_ptr<DataShareResultSet> &resultSet)
{
    const auto sourceName = GetSourceName();

    BatchQueryResult result;
    result.beginCursor = beginCursor;
    result.endCursor = beginCursor;
    result.maxCursor = beginCursor;
    result.hasMore = false;
    resultSet.reset();

    if (!helper_) {
        LOG_ERROR("%{public}s QueryNextBatchInternal failed: helper is null",
            sourceName.c_str());
        return result;
    }

    ReadOptions options;
    options.currentCursor = beginCursor;
    options.schemaType = GetSchemaType();
    options.columns = GetColumns();

    int32_t error = Status::E_OK;
    auto queryResult = helper_->Query(GetUri(), options, error);
    if (error != Status::E_OK || !queryResult) {
        LOG_ERROR("%{public}s QueryNextBatchInternal failed, error=%{public}d",
            sourceName.c_str(), error);
        return result;
    }

    resultSet = queryResult->resultSet;
    result.maxCursor = queryResult->maxCursor;

    const int64_t batchEndCursor = ExtractBatchEndCursor(resultSet);
    if (IsCursorValid(batchEndCursor)) {
        result.endCursor = batchEndCursor;
    }

    result.hasMore = IsCursorValid(result.endCursor) &&
                     IsCursorValid(result.maxCursor) &&
                     result.endCursor < result.maxCursor;

    LOG_INFO("%{public}s QueryNextBatchInternal success: begin=%{public}" PRId64
        ", end=%{public}" PRId64 ", maxCursor=%{public}" PRId64
        ", hasMore=%{public}d",
        sourceName.c_str(),
        result.beginCursor,
        result.endCursor,
        result.maxCursor,
        result.hasMore);
    return result;
}

int32_t DataShareBatchSourceBase::Trigger(
    std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier)
{
    const auto sourceName = GetSourceName();

    if (!notifier) {
        LOG_ERROR("%{public}s Trigger failed: notifier is null", sourceName.c_str());
        return Status::E_ERROR;
    }

    if (!context) {
        LOG_ERROR("%{public}s Trigger failed: context is null", sourceName.c_str());
        return Status::E_ERROR;
    }

    if (!helper_) {
        LOG_ERROR("%{public}s Trigger failed: helper is null", sourceName.c_str());
        return Status::E_ERROR;
    }

    int64_t beginCursor = ReadOptions::invalidFlag;
    const bool hasPersistedCursor = LoadBeginCursorFromWatermark(beginCursor);

    if (hasPersistedCursor) {
        LOG_INFO("%{public}s Trigger loaded persisted beginCursor=%{public}" PRId64,
            sourceName.c_str(), beginCursor);
    } else {
        LOG_INFO("%{public}s Trigger has no persisted watermark, use invalidFlag and allow initial scan",
            sourceName.c_str());
    }

    const bool pendingAtStart = hasPendingChange_.load();
    const int64_t latestObservedAtStart = latestObservedCursor_.load();
    const bool hasNewDataAtStart = IsCursorValid(latestObservedAtStart) &&
        (beginCursor == ReadOptions::invalidFlag || latestObservedAtStart > beginCursor);

    const bool needInitialScan = !hasPersistedCursor;

    if (!needInitialScan && !pendingAtStart && !hasNewDataAtStart) {
        LOG_INFO("%{public}s Trigger skipped: no pending change and no newer data, beginCursor=%{public}" PRId64
            ", latestObservedCursor=%{public}" PRId64,
            sourceName.c_str(),
            beginCursor,
            latestObservedAtStart);
        return Status::E_OK;
    }

    if (needInitialScan) {
        LOG_INFO("%{public}s Trigger first scan without watermark, beginCursor=%{public}" PRId64,
            sourceName.c_str(), beginCursor);
    }

    std::shared_ptr<DataShareResultSet> resultSet;
    auto batchResult = QueryNextBatchInternal(beginCursor, resultSet);

    BuildDataContext buildContext;
    buildContext.pageInfo.beginCursor = batchResult.beginCursor;
    buildContext.pageInfo.endCursor = batchResult.endCursor;
    buildContext.pageInfo.hasMore = batchResult.hasMore;
    buildContext.pageInfo.maxCursor = batchResult.maxCursor;
    buildContext.latestObservedCursor = latestObservedCursor_.load();
    buildContext.resultSet = resultSet;

    auto dataValue = BuildDataValue(buildContext);
    if (!dataValue) {
        LOG_ERROR("%{public}s BuildDataValue returned null", sourceName.c_str());
        return Status::E_ERROR;
    }

    notifier->Notify(context, GetTopic(), dataValue);

    const int64_t latestObservedAfterNotify = latestObservedCursor_.load();
    if (IsCursorValid(batchResult.endCursor) &&
        IsCursorValid(batchResult.maxCursor) &&
        batchResult.endCursor >= batchResult.maxCursor) {
        hasPendingChange_.store(false);
    }

    LOG_INFO("%{public}s Trigger notify success: topic=%{public}s, begin=%{public}" PRId64
        ", end=%{public}" PRId64 ", latestObservedAtStart=%{public}" PRId64
        ", latestObservedAfterNotify=%{public}" PRId64
        ", hasMore=%{public}d, pendingBefore=%{public}d, pendingAfter=%{public}d",
        sourceName.c_str(),
        GetTopic().c_str(),
        batchResult.beginCursor,
        batchResult.endCursor,
        latestObservedAtStart,
        latestObservedAfterNotify,
        batchResult.hasMore,
        pendingAtStart,
        hasPendingChange_.load());

    return Status::E_OK;
}

int32_t DataShareBatchSourceBase::Subscribe(const std::string &topic,
    std::shared_ptr<Context> context,
    std::shared_ptr<AsyncNotifier> notifier)
{
    (void)topic;
    (void)context;
    (void)notifier;
    return Status::E_OK;
}

int32_t DataShareBatchSourceBase::Unsubscribe(const std::string &topic,
    std::shared_ptr<Context> context)
{
    (void)topic;
    (void)context;
    return Status::E_OK;
}

int32_t DataShareBatchSourceBase::OnStop()
{
    const auto sourceName = GetSourceName();

    if (helper_ && observer_) {
        const int32_t ret = helper_->OffDataChange(GetUri(), observer_);
        if (ret != Status::E_OK) {
            LOG_WARN("%{public}s OffDataChange failed, ret=%{public}d",
                sourceName.c_str(), ret);
        }
    }

    observer_.reset();
    helper_.reset();
    hasPendingChange_.store(false);
    latestObservedCursor_.store(ReadOptions::invalidFlag);

    LOG_INFO("%{public}s stopped", sourceName.c_str());
    return Status::E_OK;
}

int32_t DataShareBatchSourceBase::GetUserId() const
{
    int32_t localId = -1;
    auto ret = AccountSA::OsAccountManager::GetForegroundOsAccountLocalId(localId);
    if (ret != ERR_OK) {
        LOG_ERROR("invalid user id");
    }
    return localId;
}

int64_t DataShareBatchSourceBase::ExtractBatchEndCursor(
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
        LOG_WARN("%{public}s ExtractBatchEndCursor failed: column %{public}s not found",
            GetSourceName().c_str(), "preset_cursor");
        return ReadOptions::invalidFlag;
    }

    int64_t endCursor = ReadOptions::invalidFlag;
    for (int32_t i = 0; i < rowCount; ++i) {
        if (resultSet->GoToRow(i) != Status::E_OK) {
            LOG_WARN("%{public}s ExtractBatchEndCursor failed: GoToRow(%{public}d) failed",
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

} // namespace OHOS::DataMining