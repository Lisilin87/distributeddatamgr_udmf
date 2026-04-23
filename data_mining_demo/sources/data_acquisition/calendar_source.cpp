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
#define LOG_TAG "DataMiningCalendarSource"

#include "calendar_source.h"

#include <memory>
#include <utility>

#include "data_mining_error_code.h"
#include "logger.h"
#include "plugin_export.h"
#include "record_batch.h"
#include "schema.h"

namespace OHOS::DataMining {
using namespace OHOS::DataIntelligence;

std::string CalendarSource::GetName() const
{
    return GetSourceName();
}

std::string CalendarSource::GetSourceName() const
{
    return "CalendarSource";
}

std::string CalendarSource::GetUri() const
{
    return "systemdata://CalendarEvent?user=" + std::to_string(GetUserId());
}

std::string CalendarSource::GetTopic() const
{
    return "calendar.changed";
}

std::string CalendarSource::GetSchemaType() const
{
    return "Calendar";
}

std::vector<std::string> CalendarSource::GetColumns() const
{
    return {
        "entityName",
        "entityId",
        "senderName",
        "ownerAppName",
        "title",
        "eventLocation",
        "description",
        "dtStart",
        "dtEnd"
    };
}

std::vector<CalendarEventItem> CalendarSource::ParseCalendarResultSet(
    const std::shared_ptr<DataShareResultSet> &resultSet)
{
    std::vector<CalendarEventItem> events;
    if (!resultSet) {
        return events;
    }

    int32_t entityNameIdx = -1;
    int32_t entityIdIdx = -1;
    int32_t senderNameIdx = -1;
    int32_t ownerAppNameIdx = -1;
    int32_t titleIdx = -1;
    int32_t eventLocationIdx = -1;
    int32_t descriptionIdx = -1;
    int32_t dtStartIdx = -1;
    int32_t dtEndIdx = -1;

    (void)resultSet->GetColumnIndex("entityName", entityNameIdx);
    (void)resultSet->GetColumnIndex("entityId", entityIdIdx);
    (void)resultSet->GetColumnIndex("senderName", senderNameIdx);
    (void)resultSet->GetColumnIndex("ownerAppName", ownerAppNameIdx);
    (void)resultSet->GetColumnIndex("title", titleIdx);
    (void)resultSet->GetColumnIndex("eventLocation", eventLocationIdx);
    (void)resultSet->GetColumnIndex("description", descriptionIdx);
    (void)resultSet->GetColumnIndex("dtStart", dtStartIdx);
    (void)resultSet->GetColumnIndex("dtEnd", dtEndIdx);

    events.reserve(GetMaxBatchSize());

    size_t count = 0;
    while (count < GetMaxBatchSize() && resultSet->GoToNextRow() == Status::E_OK) {
        CalendarEventItem item;

        GetStringIfValid(resultSet, entityNameIdx, item.entityName);
        GetStringIfValid(resultSet, entityIdIdx, item.entityId);
        GetStringIfValid(resultSet, senderNameIdx, item.senderName);
        GetStringIfValid(resultSet, ownerAppNameIdx, item.ownerAppName);
        GetStringIfValid(resultSet, titleIdx, item.title);
        GetStringIfValid(resultSet, eventLocationIdx, item.eventLocation);
        GetStringIfValid(resultSet, descriptionIdx, item.description);
        GetLongIfValid(resultSet, dtStartIdx, item.dtStart);
        GetLongIfValid(resultSet, dtEndIdx, item.dtEnd);

        events.emplace_back(std::move(item));
        ++count;
    }

    return events;
}

CalendarBatchResult CalendarSource::QueryNextBatchInternalForCalendar(int64_t beginCursor)
{
    std::shared_ptr<DataShareResultSet> resultSet;
    auto page = QueryNextBatchInternal(beginCursor, resultSet);

    CalendarBatchResult result;
    result.beginCursor = page.beginCursor;
    result.endCursor = page.endCursor;
    result.maxCursor = page.maxCursor;
    result.hasMore = page.hasMore;
    if (resultSet) {
        result.items = ParseCalendarResultSet(resultSet);
    }
    return result;
}

std::shared_ptr<RecordBatch> CalendarSource::BuildDataValue(const BuildDataContext &context)
{
    auto events = ParseCalendarResultSet(context.resultSet);

    auto schema = Schema::Create({
        { "entityName", FieldType::STRING },
        { "entityId", FieldType::STRING },
        { "senderName", FieldType::STRING },
        { "ownerAppName", FieldType::STRING },
        { "title", FieldType::STRING },
        { "eventLocation", FieldType::STRING },
        { "description", FieldType::STRING },
        { "dtStart", FieldType::INT64 },
        { "dtEnd", FieldType::INT64 },
    });
    auto batch = RecordBatch::Create(schema);
    if (!batch) {
        LOG_ERROR("%{public}s BuildDataValue failed: create RecordBatch failed", GetSourceName().c_str());
        return nullptr;
    }

    for (const auto &evt : events) {
        auto record = Record::Create(schema);
        record->SetString("entityName", evt.entityName);
        record->SetString("entityId", evt.entityId);
        record->SetString("senderName", evt.senderName);
        record->SetString("ownerAppName", evt.ownerAppName);
        record->SetString("title", evt.title);
        record->SetString("eventLocation", evt.eventLocation);
        record->SetString("description", evt.description);
        record->SetInt64("dtStart", evt.dtStart);
        record->SetInt64("dtEnd", evt.dtEnd);
        batch->Append(record);
    }

    return batch;
}

std::shared_ptr<PluginModule> BuildCalendarSourceModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libcalendar_trigger_source_plugin.z.so";
    module->AddSource("calendar_trigger_source", []() { return std::make_shared<CalendarSource>(); });
    return module;
}

} // namespace OHOS::DataMining

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::BuildCalendarSourceModule)