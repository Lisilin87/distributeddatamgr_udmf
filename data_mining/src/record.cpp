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

#include "record.h"

#include <sstream>
#include <utility>

namespace OHOS::DataMining {
namespace {
const Field *FindFieldByName(const std::vector<Field> &fields, const std::string &name)
{
    for (const auto &field : fields) {
        if (field.name == name) {
            return &field;
        }
    }
    return nullptr;
}

bool AreFieldsProjectionCompatible(const Field &sourceField, const Field &targetField)
{
    if (sourceField.name != targetField.name || sourceField.type != targetField.type) {
        return false;
    }
    if (sourceField.type == FieldType::RECORD) {
        for (const auto &sourceChild : sourceField.children) {
            const Field *targetChild = FindFieldByName(targetField.children, sourceChild.name);
            if (targetChild != nullptr && !AreFieldsProjectionCompatible(sourceChild, *targetChild)) {
                return false;
            }
        }
        for (const auto &targetChild : targetField.children) {
            const Field *sourceChild = FindFieldByName(sourceField.children, targetChild.name);
            if (sourceChild != nullptr && !AreFieldsProjectionCompatible(*sourceChild, targetChild)) {
                return false;
            }
        }
        return true;
    }
    if (sourceField.type == FieldType::LIST) {
        if (sourceField.children.size() != 1 || targetField.children.size() != 1) {
            return false;
        }
        return AreFieldsProjectionCompatible(sourceField.children[0], targetField.children[0]);
    }
    return sourceField.children.empty() && targetField.children.empty();
}

bool ProjectValueToField(const Value &value, const Field &field, Value &projectedValue);

std::shared_ptr<Record> ProjectRecordToField(const std::shared_ptr<Record> &sourceRecord, const Field &field)
{
    if (sourceRecord == nullptr || field.type != FieldType::RECORD) {
        return nullptr;
    }
    auto sourceSchema = sourceRecord->GetSchema();
    auto targetSchema = Schema::Create(field.children);
    if (sourceSchema == nullptr || targetSchema == nullptr) {
        return nullptr;
    }
    if (sourceSchema->Equals(targetSchema)) {
        return sourceRecord;
    }

    auto projectedRecord = Record::Create(targetSchema);
    if (projectedRecord == nullptr) {
        return nullptr;
    }
    const auto &targetFields = targetSchema->GetFields();
    for (size_t i = 0; i < targetFields.size(); ++i) {
        int32_t sourceIndex = sourceSchema->GetFieldIndex(targetFields[i].name);
        if (sourceIndex < 0) {
            continue;
        }
        const Field *sourceField = sourceSchema->GetField(sourceIndex);
        if (sourceField == nullptr || !AreFieldsProjectionCompatible(*sourceField, targetFields[i])) {
            return nullptr;
        }
        Value normalizedValue;
        if (!ProjectValueToField(sourceRecord->GetValue(sourceIndex), targetFields[i], normalizedValue) ||
            !projectedRecord->SetValue(static_cast<int32_t>(i), std::move(normalizedValue))) {
            return nullptr;
        }
    }
    return projectedRecord;
}

bool ProjectValueToField(const Value &value, const Field &field, Value &projectedValue)
{
    if (value.IsNull()) {
        projectedValue = Value();
        return true;
    }
    if (value.GetType() != field.type) {
        return false;
    }
    if (field.type == FieldType::RECORD) {
        std::shared_ptr<Record> subRecord;
        if (!value.GetRecord(subRecord) || subRecord == nullptr) {
            return false;
        }
        auto projectedRecord = ProjectRecordToField(subRecord, field);
        if (projectedRecord == nullptr) {
            return false;
        }
        projectedValue = Value::FromRecord(std::move(projectedRecord));
        return true;
    }
    if (field.type == FieldType::LIST) {
        if (field.children.size() != 1) {
            return false;
        }
        std::vector<Value> elements;
        if (!value.GetList(elements)) {
            return false;
        }
        std::vector<Value> projectedElements;
        projectedElements.reserve(elements.size());
        for (const auto &elem : elements) {
            Value projectedElement;
            if (!ProjectValueToField(elem, field.children[0], projectedElement)) {
                return false;
            }
            projectedElements.push_back(std::move(projectedElement));
        }
        projectedValue = Value::FromList(std::move(projectedElements));
        return true;
    }
    projectedValue = value;
    return true;
}

bool SetTypedValue(const std::shared_ptr<Schema> &schema, std::vector<Value> &values, const std::string &fieldName,
    FieldType expectedType, Value value)
{
    if (schema == nullptr) {
        return false;
    }
    int32_t index = schema->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values.size())) {
        return false;
    }
    const Field *field = schema->GetField(index);
    if (field == nullptr || field->type != expectedType) {
        return false;
    }
    values[index] = std::move(value);
    return true;
}

const Value NULL_VALUE;
} // namespace

std::shared_ptr<Record> Record::Create(std::shared_ptr<Schema> schema)
{
    if (schema == nullptr) {
        return nullptr;
    }
    return std::shared_ptr<Record>(new Record(std::move(schema)));
}

Record::Record(std::shared_ptr<Schema> schema) : schema_(std::move(schema))
{
    if (schema_ != nullptr) {
        values_.resize(static_cast<size_t>(schema_->GetFieldCount()));
    }
}

Record::~Record() = default;

bool Record::SetInt32(const std::string &fieldName, int32_t value)
{
    return SetTypedValue(schema_, values_, fieldName, FieldType::INT32, Value::FromInt32(value));
}

bool Record::SetInt64(const std::string &fieldName, int64_t value)
{
    return SetTypedValue(schema_, values_, fieldName, FieldType::INT64, Value::FromInt64(value));
}

bool Record::SetDouble(const std::string &fieldName, double value)
{
    return SetTypedValue(schema_, values_, fieldName, FieldType::DOUBLE, Value::FromDouble(value));
}

bool Record::SetString(const std::string &fieldName, const std::string &value)
{
    return SetTypedValue(schema_, values_, fieldName, FieldType::STRING, Value::FromString(value));
}

bool Record::SetBool(const std::string &fieldName, bool value)
{
    return SetTypedValue(schema_, values_, fieldName, FieldType::BOOL, Value::FromBool(value));
}

bool Record::SetBytes(const std::string &fieldName, const std::vector<uint8_t> &value)
{
    return SetTypedValue(schema_, values_, fieldName, FieldType::BYTES, Value::FromBytes(value));
}

bool Record::SetRecord(const std::string &fieldName, std::shared_ptr<Record> value)
{
    if (schema_ == nullptr) {
        return false;
    }
    int32_t index = schema_->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return false;
    }
    const Field *field = schema_->GetField(index);
    if (field == nullptr || field->type != FieldType::RECORD) {
        return false;
    }
    return SetValue(index, Value::FromRecord(std::move(value)));
}

bool Record::SetList(const std::string &fieldName, std::vector<Value> value)
{
    if (schema_ == nullptr) {
        return false;
    }
    int32_t index = schema_->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return false;
    }
    const Field *field = schema_->GetField(index);
    if (field == nullptr || field->type != FieldType::LIST) {
        return false;
    }
    return SetValue(index, Value::FromList(std::move(value)));
}

bool Record::SetNull(const std::string &fieldName)
{
    if (schema_ == nullptr) {
        return false;
    }
    int32_t index = schema_->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return false;
    }
    values_[index] = Value();
    return true;
}

bool Record::GetInt32(const std::string &fieldName, int32_t &out) const
{
    if (schema_ == nullptr) {
        return false;
    }
    int32_t index = schema_->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return false;
    }
    return values_[index].GetInt32(out);
}

bool Record::GetInt64(const std::string &fieldName, int64_t &out) const
{
    if (schema_ == nullptr) {
        return false;
    }
    int32_t index = schema_->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return false;
    }
    return values_[index].GetInt64(out);
}

bool Record::GetDouble(const std::string &fieldName, double &out) const
{
    if (schema_ == nullptr) {
        return false;
    }
    int32_t index = schema_->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return false;
    }
    return values_[index].GetDouble(out);
}

bool Record::GetString(const std::string &fieldName, std::string &out) const
{
    if (schema_ == nullptr) {
        return false;
    }
    int32_t index = schema_->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return false;
    }
    return values_[index].GetString(out);
}

bool Record::GetBool(const std::string &fieldName, bool &out) const
{
    if (schema_ == nullptr) {
        return false;
    }
    int32_t index = schema_->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return false;
    }
    return values_[index].GetBool(out);
}

bool Record::GetBytes(const std::string &fieldName, std::vector<uint8_t> &out) const
{
    if (schema_ == nullptr) {
        return false;
    }
    int32_t index = schema_->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return false;
    }
    return values_[index].GetBytes(out);
}

bool Record::GetRecord(const std::string &fieldName, std::shared_ptr<Record> &out) const
{
    if (schema_ == nullptr) {
        return false;
    }
    int32_t index = schema_->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return false;
    }
    return values_[index].GetRecord(out);
}

bool Record::GetList(const std::string &fieldName, std::vector<Value> &out) const
{
    if (schema_ == nullptr) {
        return false;
    }
    int32_t index = schema_->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return false;
    }
    return values_[index].GetList(out);
}

bool Record::IsNull(const std::string &fieldName) const
{
    if (schema_ == nullptr) {
        return true;
    }
    int32_t index = schema_->GetFieldIndex(fieldName);
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return true;
    }
    return values_[index].IsNull();
}

bool Record::HasField(const std::string &fieldName) const
{
    return schema_ != nullptr && schema_->GetFieldIndex(fieldName) >= 0;
}

std::shared_ptr<Schema> Record::GetSchema() const
{
    return schema_;
}

int32_t Record::GetFieldCount() const
{
    return schema_ == nullptr ? 0 : schema_->GetFieldCount();
}

const Value &Record::GetValue(int32_t index) const
{
    if (index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return NULL_VALUE;
    }
    return values_[index];
}

bool Record::SetValue(int32_t index, Value value)
{
    if (schema_ == nullptr || index < 0 || index >= static_cast<int32_t>(values_.size())) {
        return false;
    }
    const Field *field = schema_->GetField(index);
    Value normalizedValue;
    if (field == nullptr || !ProjectValueToField(value, *field, normalizedValue)) {
        return false;
    }
    values_[index] = std::move(normalizedValue);
    return true;
}

std::string Record::ToString() const
{
    std::ostringstream oss;
    oss << "Record{";
    if (schema_ != nullptr) {
        const auto &fields = schema_->GetFields();
        for (size_t i = 0; i < fields.size() && i < values_.size(); ++i) {
            if (i > 0) {
                oss << ", ";
            }
            oss << fields[i].name << "=" << values_[i].ToString();
        }
    }
    oss << "}";
    return oss.str();
}

} // namespace OHOS::DataMining
