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
#ifndef DATA_MINING_SMS_SUBSCRIBE_SOURCE_H
#define DATA_MINING_SMS_SUBSCRIBE_SOURCE_H

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "async_notifier.h"
#include "context.h"
#include "record_batch.h"
#include "source.h"
#include "system_data_helper.h"
#include "system_data_observer.h"
#include "system_data_option.h"
#include "system_data_result.h"

namespace OHOS::DataMining {

struct SubscribeMessageItem {
    std::string entityName;
    std::string content;
    int64_t createDate = 0;
    int32_t direction = 0;
};

struct SubscribeMessagePageInfo {
    int64_t beginCursor = OHOS::DataIntelligence::ReadOptions::invalidFlag;
    int64_t endCursor = OHOS::DataIntelligence::ReadOptions::invalidFlag;
    int64_t maxCursor = OHOS::DataIntelligence::ReadOptions::invalidFlag;
    bool hasMore = false;
};

inline bool IsCursorValid(int64_t cursor)
{
    return cursor != OHOS::DataIntelligence::ReadOptions::invalidFlag;
}

class MessageSubscribeSource final : public Source,
                                     public std::enable_shared_from_this<MessageSubscribeSource> {
public:
    MessageSubscribeSource() = default;
    ~MessageSubscribeSource() override = default;

    std::string GetName() const override;

    int32_t OnInitialize() override;
    int32_t Trigger(std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override;
    int32_t Subscribe(const std::string &topic,
                      std::shared_ptr<Context> context,
                      std::shared_ptr<AsyncNotifier> notifier) override;
    int32_t Unsubscribe(const std::string &topic, std::shared_ptr<Context> context) override;
    int32_t OnStop() override;

private:
    class MessageRelationObserver final : public OHOS::DataIntelligence::RelationObserver {
    public:
        explicit MessageRelationObserver(std::weak_ptr<MessageSubscribeSource> owner)
            : owner_(std::move(owner))
        {}

        ~MessageRelationObserver() override = default;

        void OnChange(const ChangeInfo &changeInfo) override;

    private:
        std::weak_ptr<MessageSubscribeSource> owner_;
    };

private:
    static constexpr size_t DEFAULT_MAX_BATCH_SIZE = 100;

    std::string GetSourceName() const;
    std::string GetUri() const;
    std::string GetTopic() const;
    std::string GetSchemaType() const;
    std::vector<std::string> GetColumns() const;
    int32_t GetUserId() const;

    int32_t RegisterObserver();
    void OnDataChanged(const OHOS::DataIntelligence::RelationObserver::ChangeInfo &changeInfo);

    bool QueryLatestBatch(int64_t beginCursor,
                          SubscribeMessagePageInfo &pageInfo,
                          std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet);
    int64_t ExtractBatchEndCursor(
        const std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet) const;
    std::vector<SubscribeMessageItem> ParseMessageResultSet(
        const std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet) const;
    std::shared_ptr<RecordBatch> BuildRecordBatch(
        const std::vector<SubscribeMessageItem> &messages) const;

    bool GetStringIfValid(
        const std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet,
        int32_t columnIdx, std::string &out) const;
    bool GetLongIfValid(
        const std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet,
        int32_t columnIdx, int64_t &out) const;
    bool GetIntIfValid(
        const std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet,
        int32_t columnIdx, int32_t &out) const;
    bool GetCursorIfValid(
        const std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet,
        int32_t columnIdx, int64_t &out) const;

    int32_t NotifyIncrementalMessages();

private:
    std::shared_ptr<OHOS::DataIntelligence::SystemDataHelper> helper_;
    std::shared_ptr<MessageRelationObserver> observer_;

    std::mutex subscribeMutex_;
    std::shared_ptr<Context> subscribedContext_;
    std::shared_ptr<AsyncNotifier> subscribedNotifier_;
    bool subscribed_ = false;

    std::atomic<int64_t> latestObservedCursor_{
        OHOS::DataIntelligence::ReadOptions::invalidFlag
    };
    std::atomic<int64_t> lastDispatchedCursor_{
        OHOS::DataIntelligence::ReadOptions::invalidFlag
    };
    std::atomic<bool> dispatching_{false};
};

} // namespace OHOS::DataMining

#endif // DATA_MINING_SMS_SUBSCRIBE_SOURCE_H