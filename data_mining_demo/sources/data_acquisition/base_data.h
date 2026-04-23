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

#ifndef DATA_MINING_BASE_DATA_H
#define DATA_MINING_BASE_DATA_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "record_batch.h"

namespace OHOS::DataMining {

struct MessageItem {
    std::string entityName;
    std::string content;
    int64_t createDate = 0;
    int32_t direction = 0;
};

struct CalendarEventItem {
    std::string entityName;
    std::string entityId;
    std::string senderName;
    std::string ownerAppName;
    std::string title;
    std::string eventLocation;
    std::string description;
    int64_t dtStart = 0;
    int64_t dtEnd = 0;
};

struct BatchPageInfo {
    int64_t beginCursor = 0;
    int64_t endCursor = 0;
    int64_t maxCursor = 0;
    bool hasMore = false;
};

template<typename ItemT>
struct BatchResult : public BatchPageInfo {
    std::vector<ItemT> items;
};

using BatchQueryResult = BatchPageInfo;

using MessageBatchResult = BatchResult<MessageItem>;
using CalendarBatchResult = BatchResult<CalendarEventItem>;

struct BatchMetaInfo {
    std::string schemaType;
    std::string sourceName;
    int32_t userId = -1;
};

class IBatchMeta {
public:
    virtual ~IBatchMeta() = default;

    virtual const BatchMetaInfo &GetMetaInfo() const = 0;
};

class IMessageBatch {
public:
    virtual ~IMessageBatch() = default;

    virtual int64_t GetBeginCursor() const = 0;
    virtual int64_t GetEndCursor() const = 0;
    virtual size_t GetCount() const = 0;
    virtual const std::vector<MessageItem> &GetMessages() const = 0;
    virtual bool HasMore() const = 0;
    virtual int64_t GetMaxCursor() const = 0;
};

class IMessageQuery {
public:
    virtual ~IMessageQuery() = default;

    virtual MessageBatchResult QueryNextBatch(int64_t beginCursor) = 0;
    virtual int64_t GetLatestObservedCursor() const = 0;
};

class ICalendarBatch {
public:
    virtual ~ICalendarBatch() = default;

    virtual int64_t GetBeginCursor() const = 0;
    virtual int64_t GetEndCursor() const = 0;
    virtual size_t GetCount() const = 0;
    virtual const std::vector<CalendarEventItem> &GetEvents() const = 0;
    virtual bool HasMore() const = 0;
    virtual int64_t GetMaxCursor() const = 0;
};

class ICalendarQuery {
public:
    virtual ~ICalendarQuery() = default;

    virtual CalendarBatchResult QueryNextBatch(int64_t beginCursor) = 0;
    virtual int64_t GetLatestObservedCursor() const = 0;
};

struct LiveViewEvent {
    std::string bundleName;
    int32_t notificationId = 0;
    bool isLiveView = false;
    std::string content;
};

struct LiveViewRecord {
    int64_t cursor = 0;
    std::string bundleName;
    int32_t notificationId = 0;
    std::string key;

    int64_t startTimestamp = 0;
    double startLatitude = 0.0;
    double startLongitude = 0.0;

    int64_t endTimestamp = 0;
    double endLatitude = 0.0;
    double endLongitude = 0.0;

    int32_t deleteReason = 0;
};

class LiveViewData final {
public:
    explicit LiveViewData(const LiveViewRecord &value) : record(value) {}
    ~LiveViewData() = default;

    LiveViewRecord record;
};

struct StoredLiveViewQueryResult {
    int64_t beginCursor = -1;
    int64_t endCursor = -1;
    int64_t maxCursor = -1;
    bool hasMore = false;
    std::vector<LiveViewRecord> records;
};

class ILiveViewBatch {
public:
    virtual ~ILiveViewBatch() = default;

    virtual int64_t GetBeginCursor() const = 0;
    virtual int64_t GetEndCursor() const = 0;
    virtual size_t GetCount() const = 0;
    virtual const std::vector<LiveViewRecord> &GetRecords() const = 0;
    virtual bool HasMore() const = 0;
    virtual int64_t GetMaxCursor() const = 0;
};

} // namespace OHOS::DataMining

#endif // DATA_MINING_BASE_DATA_H