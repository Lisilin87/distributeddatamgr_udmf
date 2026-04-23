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
#ifndef DATA_MINING_BATCH_DATA_H
#define DATA_MINING_BATCH_DATA_H

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "base_data.h"
#include "record_batch.h"

namespace OHOS::DataMining {

template<typename BatchInterfaceT,
         typename QueryInterfaceT,
         typename ItemT,
         typename ResultT>
class GenericBatchData : public BatchInterfaceT, public QueryInterfaceT, public IBatchMeta {
public:
    using NextBatchQuery = std::function<ResultT(int64_t)>;

    GenericBatchData(const BatchMetaInfo &metaInfo,
        int64_t beginCursor,
        int64_t endCursor,
        int64_t maxCursor,
        bool hasMore,
        std::vector<ItemT> items,
        NextBatchQuery nextBatchQuery,
        int64_t latestObservedCursor)
        : metaInfo_(metaInfo),
          beginCursor_(beginCursor),
          endCursor_(endCursor),
          maxCursor_(maxCursor),
          hasMore_(hasMore),
          items_(std::move(items)),
          nextBatchQuery_(std::move(nextBatchQuery)),
          latestObservedCursor_(latestObservedCursor)
    {}

    ~GenericBatchData() override = default;

    const BatchMetaInfo &GetMetaInfo() const override
    {
        return metaInfo_;
    }

    int64_t GetBeginCursor() const override
    {
        return beginCursor_;
    }

    int64_t GetEndCursor() const override
    {
        return endCursor_;
    }

    int64_t GetMaxCursor() const override
    {
        return maxCursor_;
    }

    size_t GetCount() const override
    {
        return items_.size();
    }

    bool HasMore() const override
    {
        return hasMore_;
    }

    ResultT QueryNextBatch(int64_t beginCursor) override
    {
        if (!nextBatchQuery_) {
            return {};
        }
        return nextBatchQuery_(beginCursor);
    }

    int64_t GetLatestObservedCursor() const override
    {
        return latestObservedCursor_;
    }

protected:
    const std::vector<ItemT> &GetItems() const
    {
        return items_;
    }

private:
    BatchMetaInfo metaInfo_;
    int64_t beginCursor_ = 0;
    int64_t endCursor_ = 0;
    int64_t maxCursor_ = 0;
    bool hasMore_ = false;
    std::vector<ItemT> items_;
    NextBatchQuery nextBatchQuery_;
    int64_t latestObservedCursor_ = 0;
};

class MessageBatchData final
    : public GenericBatchData<IMessageBatch, IMessageQuery, MessageItem, MessageBatchResult> {
public:
    using Base = GenericBatchData<IMessageBatch, IMessageQuery, MessageItem, MessageBatchResult>;
    using NextBatchQuery = typename Base::NextBatchQuery;

    MessageBatchData(const BatchMetaInfo &metaInfo,
        int64_t beginCursor,
        int64_t endCursor,
        int64_t maxCursor,
        bool hasMore,
        std::vector<MessageItem> messages,
        NextBatchQuery nextBatchQuery,
        int64_t latestObservedCursor)
        : Base(metaInfo,
               beginCursor,
               endCursor,
               maxCursor,
               hasMore,
               std::move(messages),
               std::move(nextBatchQuery),
               latestObservedCursor)
    {}

    ~MessageBatchData() override = default;

    const std::vector<MessageItem> &GetMessages() const override
    {
        return GetItems();
    }
};

class CalendarBatchData final
    : public GenericBatchData<ICalendarBatch, ICalendarQuery, CalendarEventItem, CalendarBatchResult> {
public:
    using Base = GenericBatchData<ICalendarBatch, ICalendarQuery, CalendarEventItem, CalendarBatchResult>;
    using NextBatchQuery = typename Base::NextBatchQuery;

    CalendarBatchData(const BatchMetaInfo &metaInfo,
        int64_t beginCursor,
        int64_t endCursor,
        int64_t maxCursor,
        bool hasMore,
        std::vector<CalendarEventItem> events,
        NextBatchQuery nextBatchQuery,
        int64_t latestObservedCursor)
        : Base(metaInfo,
               beginCursor,
               endCursor,
               maxCursor,
               hasMore,
               std::move(events),
               std::move(nextBatchQuery),
               latestObservedCursor)
    {}

    ~CalendarBatchData() override = default;

    const std::vector<CalendarEventItem> &GetEvents() const override
    {
        return GetItems();
    }
};

class LiveViewBatchData final : public ILiveViewBatch, public IBatchMeta {
public:
    LiveViewBatchData() = default;
    ~LiveViewBatchData() override = default;

    const BatchMetaInfo &GetMetaInfo() const override
    {
        return metaInfo;
    }

    int64_t GetBeginCursor() const override
    {
        return pageInfo.beginCursor;
    }

    int64_t GetEndCursor() const override
    {
        return pageInfo.endCursor;
    }

    int64_t GetMaxCursor() const override
    {
        return pageInfo.maxCursor;
    }

    size_t GetCount() const override
    {
        return records.size();
    }

    const std::vector<LiveViewRecord> &GetRecords() const override
    {
        return records;
    }

    bool HasMore() const override
    {
        return pageInfo.hasMore;
    }

public:
    BatchMetaInfo metaInfo;
    BatchPageInfo pageInfo;
    int64_t latestObservedCursor = 0;
    std::vector<LiveViewRecord> records;
};

} // namespace OHOS::DataMining

#endif // DATA_MINING_BATCH_DATA_H