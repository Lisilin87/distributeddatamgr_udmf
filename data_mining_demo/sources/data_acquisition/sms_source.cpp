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
#define LOG_TAG "DataMiningSmsSource"

#include "sms_source.h"

#include <memory>
#include <utility>

#include "data_mining_error_code.h"
#include "logger.h"
#include "plugin_export.h"
#include "record_batch.h"
#include "schema.h"


namespace OHOS::DataMining {
using namespace OHOS::DataIntelligence;

std::string MessageSource::GetName() const
{
    return GetSourceName();
}

std::string MessageSource::GetSourceName() const
{
    return "MessageSource";
}

std::string MessageSource::GetUri() const
{
    return "systemdata://Message?user=" + std::to_string(GetUserId());
}

std::string MessageSource::GetTopic() const
{
    return "message.changed";
}

std::string MessageSource::GetSchemaType() const
{
    return "Message";
}

std::vector<std::string> MessageSource::GetColumns() const
{
    return {"entityName", "content", "createDate", "direction"};
}

std::vector<MessageItem> MessageSource::ParseMessageResultSet(
    const std::shared_ptr<DataShareResultSet> &resultSet)
{
    std::vector<MessageItem> messages;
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

    messages.reserve(GetMaxBatchSize());

    size_t count = 0;
    while (count < GetMaxBatchSize() && resultSet->GoToNextRow() == Status::E_OK) {
        MessageItem item;

        GetStringIfValid(resultSet, entityNameIdx, item.entityName);
        GetStringIfValid(resultSet, contentIdx, item.content);
        GetLongIfValid(resultSet, createDateIdx, item.createDate);
        GetIntIfValid(resultSet, directionIdx, item.direction);

        messages.emplace_back(std::move(item));
        ++count;
    }

    return messages;
}

MessageBatchResult MessageSource::QueryNextBatchInternalForMessage(int64_t beginCursor)
{
    std::shared_ptr<DataShareResultSet> resultSet;
    auto page = QueryNextBatchInternal(beginCursor, resultSet);

    MessageBatchResult result;
    result.beginCursor = page.beginCursor;
    result.endCursor = page.endCursor;
    result.maxCursor = page.maxCursor;
    result.hasMore = page.hasMore;
    if (resultSet) {
        result.items = ParseMessageResultSet(resultSet);
    }
    return result;
}

std::shared_ptr<RecordBatch> MessageSource::BuildDataValue(const BuildDataContext &context)
{
    auto messages = ParseMessageResultSet(context.resultSet);

    auto schema = Schema::Create({
        { "entityName", FieldType::STRING },
        { "content", FieldType::STRING },
        { "createDate", FieldType::INT64 },
        { "direction", FieldType::INT32 },
    });
    auto batch = RecordBatch::Create(schema);
    if (!batch) {
        LOG_ERROR("%{public}s BuildDataValue failed: create RecordBatch failed", GetSourceName().c_str());
        return nullptr;
    }

    for (const auto &msg : messages) {
        auto record = Record::Create(schema);
        record->SetString("entityName", msg.entityName);
        record->SetString("content", msg.content);
        record->SetInt64("createDate", msg.createDate);
        record->SetInt32("direction", msg.direction);
        batch->Append(record);
    }

    return batch;
}

std::shared_ptr<PluginModule> BuildSMSSourceModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libsms_trigger_source_plugin.z.so";
    module->AddSource("sms_trigger_source", []() { return std::make_shared<MessageSource>(); });
    return module;
}
} // namespace OHOS::DataMining

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::BuildSMSSourceModule)