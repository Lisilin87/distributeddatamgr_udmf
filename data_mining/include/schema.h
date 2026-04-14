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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_SCHEMA_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_SCHEMA_H

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "field_type.h"

namespace OHOS::DataMining {

struct Field {
    std::string name;
    FieldType type;

    /*
     * 嵌套类型使用 children 描述子结构：
     *   RECORD  — children 包含 1+ 个子字段定义
     *   LIST    — children 恰好 1 个元素，描述数组元素的类型
     *   原子类型 — children 为空
     */
    std::vector<Field> children;

    bool operator==(const Field &other) const
    {
        return name == other.name && type == other.type && children == other.children;
    }

    bool operator!=(const Field &other) const
    {
        return !(*this == other);
    }
};

class Schema final {
public:
    static std::shared_ptr<Schema> Create(std::vector<Field> fields);
    static std::shared_ptr<Schema> Merge(const std::vector<std::shared_ptr<Schema>> &schemas);

    ~Schema() = default;

    int32_t GetFieldCount() const;
    const Field *GetField(int32_t index) const;
    int32_t GetFieldIndex(const std::string &name) const;
    const Field *GetFieldByName(const std::string &name) const;
    const std::vector<Field> &GetFields() const;
    bool Equals(const std::shared_ptr<Schema> &other) const;
    std::string ToString() const;

private:
    explicit Schema(std::vector<Field> fields);
    bool BuildIndex();

    std::vector<Field> fields_;
    std::unordered_map<std::string, int32_t> nameIndex_;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_SCHEMA_H
