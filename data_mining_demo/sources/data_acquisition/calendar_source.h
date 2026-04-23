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
#ifndef DATA_MINING_CALENDAR_SOURCE_H
#define DATA_MINING_CALENDAR_SOURCE_H

#include <memory>
#include <string>
#include <vector>

#include "datashare_source_base.h"

namespace OHOS::DataMining {

class CalendarSource final : public DataShareBatchSourceBase {
public:
    CalendarSource() = default;
    ~CalendarSource() override = default;

    std::string GetName() const override;

protected:
    std::string GetSourceName() const override;
    std::string GetUri() const override;
    std::string GetTopic() const override;
    std::string GetSchemaType() const override;
    std::vector<std::string> GetColumns() const override;

    std::shared_ptr<RecordBatch> BuildDataValue(const BuildDataContext &context) override;

private:
    CalendarBatchResult QueryNextBatchInternalForCalendar(int64_t beginCursor);

    std::vector<CalendarEventItem> ParseCalendarResultSet(
        const std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet);
};

} // namespace OHOS::DataMining

#endif // DATA_MINING_CALENDAR_SOURCE_H