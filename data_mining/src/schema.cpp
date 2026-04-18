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

#include "schema.h"

#include <sstream>

namespace OHOS::DataMining {
namespace {
bool ValidateField(const Field &field)
{
    if (field.name.empty() || field.type == FieldType::NULL_TYPE) {
        return false;
    }
    if (field.type == FieldType::RECORD) {
        if (field.children.empty()) {
            return false;
        }
        for (const auto &child : field.children) {
            if (!ValidateField(child)) {
                return false;
            }
        }
    } else if (field.type == FieldType::LIST) {
        if (field.children.size() != 1) {
            return false;
        }
        if (!ValidateField(field.children[0])) {
            return false;
        }
    } else {
        if (!field.children.empty()) {
            return false;
        }
    }
    return true;
}

void FieldToString(std::ostringstream &oss, const Field &field)
{
    oss << field.name << ":";
    if (field.type == FieldType::RECORD) {
        oss << "RECORD{";
        for (size_t i = 0; i < field.children.size(); ++i) {
            if (i > 0) {
                oss << ", ";
            }
            FieldToString(oss, field.children[i]);
        }
        oss << "}";
    } else if (field.type == FieldType::LIST) {
        oss << "LIST<";
        if (!field.children.empty()) {
            FieldToString(oss, field.children[0]);
        }
        oss << ">";
    } else {
        oss << GetFieldTypeName(field.type);
    }
}

bool MergeField(const Field &left, const Field &right, Field &merged)
{
    if (left.name != right.name || left.type != right.type) {
        return false;
    }

    merged.name = left.name;
    merged.type = left.type;
    merged.children.clear();
    if (left.type == FieldType::RECORD) {
        std::unordered_map<std::string, int32_t> mergedIndex;
        merged.children = left.children;
        for (int32_t i = 0; i < static_cast<int32_t>(merged.children.size()); ++i) {
            mergedIndex.emplace(merged.children[static_cast<size_t>(i)].name, i);
        }
        for (const auto &child : right.children) {
            auto it = mergedIndex.find(child.name);
            if (it == mergedIndex.end()) {
                mergedIndex.emplace(child.name, static_cast<int32_t>(merged.children.size()));
                merged.children.push_back(child);
                continue;
            }
            Field mergedChild;
            if (!MergeField(merged.children[static_cast<size_t>(it->second)], child, mergedChild)) {
                return false;
            }
            merged.children[static_cast<size_t>(it->second)] = std::move(mergedChild);
        }
        return true;
    }

    if (left.type == FieldType::LIST) {
        if (left.children.size() != 1 || right.children.size() != 1) {
            return false;
        }
        Field mergedChild;
        if (!MergeField(left.children[0], right.children[0], mergedChild)) {
            return false;
        }
        merged.children.push_back(std::move(mergedChild));
        return true;
    }

    return left.children.empty() && right.children.empty();
}
} // namespace

std::shared_ptr<Schema> Schema::Create(std::vector<Field> fields)
{
    auto schema = std::shared_ptr<Schema>(new Schema(std::move(fields)));
    if (!schema->BuildIndex()) {
        return nullptr;
    }
    return schema;
}

std::shared_ptr<Schema> Schema::Merge(const std::vector<std::shared_ptr<Schema>> &schemas)
{
    std::vector<Field> mergedFields;
    std::unordered_map<std::string, int32_t> mergedIndex;
    bool hasSchema = false;
    for (const auto &schema : schemas) {
        if (schema == nullptr) {
            continue;
        }
        hasSchema = true;
        for (const auto &field : schema->GetFields()) {
            auto it = mergedIndex.find(field.name);
            if (it == mergedIndex.end()) {
                mergedIndex.emplace(field.name, static_cast<int32_t>(mergedFields.size()));
                mergedFields.push_back(field);
                continue;
            }
            Field mergedField;
            if (!MergeField(mergedFields[static_cast<size_t>(it->second)], field, mergedField)) {
                return nullptr;
            }
            mergedFields[static_cast<size_t>(it->second)] = std::move(mergedField);
        }
    }
    if (!hasSchema) {
        return nullptr;
    }
    return Create(std::move(mergedFields));
}

Schema::Schema(std::vector<Field> fields) : fields_(std::move(fields)) {}

bool Schema::BuildIndex()
{
    nameIndex_.clear();
    for (int32_t i = 0; i < static_cast<int32_t>(fields_.size()); ++i) {
        if (!ValidateField(fields_[i])) {
            return false;
        }
        if (nameIndex_.find(fields_[i].name) != nameIndex_.end()) {
            return false;
        }
        nameIndex_[fields_[i].name] = i;
    }
    return true;
}

int32_t Schema::GetFieldCount() const
{
    return static_cast<int32_t>(fields_.size());
}

const Field *Schema::GetField(int32_t index) const
{
    if (index < 0 || index >= static_cast<int32_t>(fields_.size())) {
        return nullptr;
    }
    return &fields_[index];
}

int32_t Schema::GetFieldIndex(const std::string &name) const
{
    auto it = nameIndex_.find(name);
    if (it == nameIndex_.end()) {
        return -1;
    }
    return it->second;
}

const Field *Schema::GetFieldByName(const std::string &name) const
{
    int32_t index = GetFieldIndex(name);
    if (index < 0) {
        return nullptr;
    }
    return &fields_[index];
}

const std::vector<Field> &Schema::GetFields() const
{
    return fields_;
}

bool Schema::Equals(const std::shared_ptr<Schema> &other) const
{
    if (other == nullptr) {
        return false;
    }
    if (this == other.get()) {
        return true;
    }
    if (fields_.size() != other->fields_.size()) {
        return false;
    }
    for (size_t i = 0; i < fields_.size(); ++i) {
        if (fields_[i] != other->fields_[i]) {
            return false;
        }
    }
    return true;
}

std::string Schema::ToString() const
{
    std::ostringstream oss;
    oss << "Schema{";
    for (size_t i = 0; i < fields_.size(); ++i) {
        if (i > 0) {
            oss << ", ";
        }
        FieldToString(oss, fields_[i]);
    }
    oss << "}";
    return oss.str();
}

} // namespace OHOS::DataMining
