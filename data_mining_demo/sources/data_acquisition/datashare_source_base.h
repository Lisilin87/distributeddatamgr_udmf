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
#ifndef DATA_MINING_DATASHARE_SOURCE_BASE_H
#define DATA_MINING_DATASHARE_SOURCE_BASE_H

#include <atomic>
#include <memory>
#include <string>
#include <vector>

#include "async_notifier.h"
#include "context.h"
#include "source.h"
#include "utils.h"
#include "base_data.h"
#include "batch_data.h"
#include "record_batch.h"
#include "system_data_helper.h"
#include "system_data_observer.h"
#include "system_data_option.h"
#include "system_data_result.h"

namespace OHOS::DataMining {
struct BuildDataContext {
    BatchPageInfo pageInfo;
    int64_t latestObservedCursor = OHOS::DataIntelligence::ReadOptions::invalidFlag;
    std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> resultSet;
};

class DataShareBatchSourceBase : public Source,
                                 public std::enable_shared_from_this<DataShareBatchSourceBase> {
public:
    DataShareBatchSourceBase() = default;
    ~DataShareBatchSourceBase() override = default;

    int32_t OnInitialize() override;
    int32_t Trigger(std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override;
    int32_t Subscribe(const std::string &topic,
                      std::shared_ptr<Context> context,
                      std::shared_ptr<AsyncNotifier> notifier) override;
    int32_t Unsubscribe(const std::string &topic, std::shared_ptr<Context> context) override;
    int32_t OnStop() override;
    static constexpr size_t DEFAULT_MAX_BATCH_SIZE = 100;

protected:
    class GenericRelationObserver;

    virtual std::string GetSourceName() const = 0;
    virtual std::string GetUri() const = 0;
    virtual std::string GetTopic() const = 0;
    virtual std::string GetSchemaType() const = 0;
    virtual std::vector<std::string> GetColumns() const = 0;
    int32_t GetUserId() const;

    virtual std::shared_ptr<RecordBatch> BuildDataValue(const BuildDataContext &context) = 0;

    virtual size_t GetMaxBatchSize() const
    {
        return DEFAULT_MAX_BATCH_SIZE;
    }

    void OnDataChanged(const OHOS::DataIntelligence::RelationObserver::ChangeInfo &changeInfo);

    bool LoadBeginCursorFromWatermark(int64_t &beginCursor) const;
    bool HasNewDataSince(int64_t beginCursor) const;

    std::shared_ptr<OHOS::DataIntelligence::SystemDataHelper> GetHelper() const
    {
        return helper_;
    }

    int64_t GetLatestObservedCursor() const
    {
        return latestObservedCursor_.load();
    }

    BatchQueryResult QueryNextBatchInternal(
        int64_t beginCursor,
        std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet);

    int64_t ExtractBatchEndCursor(
        const std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet) const;

private:
    int32_t RegisterObserver();

private:
    std::shared_ptr<OHOS::DataIntelligence::SystemDataHelper> helper_;
    std::shared_ptr<GenericRelationObserver> observer_;

    std::atomic<bool> hasPendingChange_{false};
    std::atomic<int64_t> latestObservedCursor_{OHOS::DataIntelligence::ReadOptions::invalidFlag};

};

} // namespace OHOS::DataMining

#endif // DATA_MINING_DATASHARE_SOURCE_BASE_H