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

#include "record_batch.h"

#include <sstream>
#include <utility>

namespace OHOS::DataMining {
namespace {
std::shared_ptr<Record> ProjectRecordToSchema(const std::shared_ptr<Record> &record,
    const std::shared_ptr<Schema> &schema)
{
    if (record == nullptr || schema == nullptr) {
        return nullptr;
    }
    auto sourceSchema = record->GetSchema();
    if (sourceSchema == nullptr) {
        return nullptr;
    }
    if (sourceSchema->Equals(schema)) {
        return record;
    }

    auto projected = Record::Create(schema);
    if (projected == nullptr) {
        return nullptr;
    }

    /*
     * 这里做的是“按字段名投影”而不是按列号直接拷贝。
     * 这样上游只要是兼容 Schema，即使后来新增了列、列顺序变了，也能安全对齐到目标 Schema。
     */
    const auto &targetFields = schema->GetFields();
    for (size_t i = 0; i < targetFields.size(); ++i) {
        int32_t sourceIndex = sourceSchema->GetFieldIndex(targetFields[i].name);
        if (sourceIndex < 0) {
            continue;
        }
        if (!projected->SetValue(static_cast<int32_t>(i), record->GetValue(sourceIndex))) {
            return nullptr;
        }
    }
    return projected;
}

bool AppendProjectedRecords(const std::vector<std::shared_ptr<Record>> &records, const std::shared_ptr<Schema> &schema,
    std::vector<std::shared_ptr<Record>> &target)
{
    for (const auto &record : records) {
        auto projected = ProjectRecordToSchema(record, schema);
        if (projected == nullptr) {
            return false;
        }
        target.push_back(std::move(projected));
    }
    return true;
}
} // namespace

std::shared_ptr<RecordBatch> RecordBatch::Create(std::shared_ptr<Schema> schema)
{
    if (schema == nullptr) {
        return nullptr;
    }
    return std::shared_ptr<RecordBatch>(new RecordBatch(std::move(schema)));
}

std::shared_ptr<RecordBatch> RecordBatch::FromRecord(std::shared_ptr<Record> record)
{
    if (record == nullptr || record->GetSchema() == nullptr) {
        return nullptr;
    }
    auto batch = Create(record->GetSchema());
    if (batch == nullptr) {
        return nullptr;
    }
    batch->records_.push_back(std::move(record));
    return batch;
}

RecordBatch::RecordBatch(std::shared_ptr<Schema> schema) : schema_(std::move(schema)) {}

bool RecordBatch::Append(std::shared_ptr<Record> record)
{
    if (schema_ == nullptr || record == nullptr || record->GetSchema() == nullptr || !schema_->Equals(record->GetSchema())) {
        return false;
    }
    records_.push_back(std::move(record));
    return true;
}

std::shared_ptr<Record> RecordBatch::Get(int32_t index) const
{
    if (index < 0 || index >= static_cast<int32_t>(records_.size())) {
        return nullptr;
    }
    return records_[index];
}

int32_t RecordBatch::Count() const
{
    return static_cast<int32_t>(records_.size());
}

bool RecordBatch::IsEmpty() const
{
    return records_.empty();
}

std::shared_ptr<Schema> RecordBatch::GetSchema() const
{
    return schema_;
}

bool RecordBatch::Merge(const std::shared_ptr<RecordBatch> &other)
{
    if (other == nullptr) {
        return true;
    }
    if (schema_ == nullptr || other->schema_ == nullptr) {
        return false;
    }

    auto mergedSchema = Schema::Merge({ schema_, other->schema_ });
    if (mergedSchema == nullptr) {
        return false;
    }

    /* Schema 完全相同时可以直接拼接，避免不必要的投影和复制。 */
    if (mergedSchema->Equals(schema_) && mergedSchema->Equals(other->schema_)) {
        records_.insert(records_.end(), other->records_.begin(), other->records_.end());
        return true;
    }

    /*
     * 只要 Schema 兼容，就统一提升到超集 Schema。
     * 老记录里没有的新列会保留为 NULL，这样下游可以继续按新 Schema 读取。
     */
    std::vector<std::shared_ptr<Record>> mergedRecords;
    mergedRecords.reserve(records_.size() + other->records_.size());
    if (!AppendProjectedRecords(records_, mergedSchema, mergedRecords)) {
        return false;
    }
    if (!AppendProjectedRecords(other->records_, mergedSchema, mergedRecords)) {
        return false;
    }

    schema_ = std::move(mergedSchema);
    records_ = std::move(mergedRecords);
    return true;
}

std::shared_ptr<RecordBatch> RecordBatch::Concat(const std::vector<std::shared_ptr<RecordBatch>> &batches)
{
    for (const auto &batch : batches) {
        if (batch == nullptr) {
            continue;
        }
        /*
         * 以第一个非空批次的 Schema 作为初始基准，后续批次通过 Merge 再逐步扩展到超集 Schema。
         * 这样既能兼容“只有部分父节点新增了列”的场景，也不会要求调用方提前手工对齐 Schema。
         */
        auto result = Create(batch->GetSchema());
        if (result == nullptr) {
            return nullptr;
        }
        for (const auto &current : batches) {
            if (current != nullptr && !result->Merge(current)) {
                return nullptr;
            }
        }
        return result;
    }
    return nullptr;
}

std::string RecordBatch::ToString() const
{
    std::ostringstream oss;
    oss << "RecordBatch(schema=";
    oss << (schema_ == nullptr ? "NULL" : schema_->ToString());
    oss << ", rows=" << records_.size() << ")";
    for (int32_t i = 0; i < static_cast<int32_t>(records_.size()); ++i) {
        oss << "\n  [" << i << "] " << records_[i]->ToString();
    }
    return oss.str();
}

} // namespace OHOS::DataMining
