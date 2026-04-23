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
#ifndef DATA_MINING_STORED_LIVE_VIEW_SOURCE_H
#define DATA_MINING_STORED_LIVE_VIEW_SOURCE_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "live_view_event_store.h"
#include "async_notifier.h"
#include "context.h"
#include "base_data.h"
#include "batch_data.h"
#include "source.h"

namespace OHOS::DataMining {

class StoredLiveViewSource final : public Source {
public:
    explicit StoredLiveViewSource(std::shared_ptr<LiveViewEventStore> store);
    ~StoredLiveViewSource() override = default;

    std::string GetName() const override;
    int32_t OnInitialize() override;
    int32_t Trigger(std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override;
    int32_t Subscribe(const std::string &topic, std::shared_ptr<Context> context,
        std::shared_ptr<AsyncNotifier> notifier) override;
    int32_t Unsubscribe(const std::string &topic, std::shared_ptr<Context> context) override;
    int32_t OnStop() override;

private:
    bool LoadBeginCursorFromWatermark(int64_t &beginCursor) const;
    bool SaveEndCursorToWatermark(int64_t endCursor) const;
    int32_t GetUserId() const;
    std::shared_ptr<RecordBatch> BuildDataValue(const StoredLiveViewQueryResult &queryResult) const;
    std::string GetTopic() const;
    std::string GetSchemaType() const;

private:
    static constexpr size_t QUERY_LIMIT = 100;

    std::shared_ptr<LiveViewEventStore> store_;
};

} // namespace OHOS::DataMining

#endif // DATA_MINING_STORED_LIVE_VIEW_SOURCE_H