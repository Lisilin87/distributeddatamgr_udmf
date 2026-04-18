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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_RECORD_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_RECORD_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "schema.h"

namespace OHOS::DataMining {

class Record final {
public:
    static std::shared_ptr<Record> Create(std::shared_ptr<Schema> schema);

    ~Record();

    bool SetInt32(const std::string &fieldName, int32_t value);
    bool SetInt64(const std::string &fieldName, int64_t value);
    bool SetDouble(const std::string &fieldName, double value);
    bool SetString(const std::string &fieldName, const std::string &value);
    bool SetBool(const std::string &fieldName, bool value);
    bool SetBytes(const std::string &fieldName, const std::vector<uint8_t> &value);
    bool SetRecord(const std::string &fieldName, std::shared_ptr<Record> value);
    bool SetList(const std::string &fieldName, std::vector<Value> value);
    bool SetNull(const std::string &fieldName);

    bool GetInt32(const std::string &fieldName, int32_t &out) const;
    bool GetInt64(const std::string &fieldName, int64_t &out) const;
    bool GetDouble(const std::string &fieldName, double &out) const;
    bool GetString(const std::string &fieldName, std::string &out) const;
    bool GetBool(const std::string &fieldName, bool &out) const;
    bool GetBytes(const std::string &fieldName, std::vector<uint8_t> &out) const;
    bool GetRecord(const std::string &fieldName, std::shared_ptr<Record> &out) const;
    bool GetList(const std::string &fieldName, std::vector<Value> &out) const;

    bool IsNull(const std::string &fieldName) const;
    bool HasField(const std::string &fieldName) const;

    std::shared_ptr<Schema> GetSchema() const;
    int32_t GetFieldCount() const;

    const Value &GetValue(int32_t index) const;

    /* 所有列都允许写 NULL；如果不是 NULL，就必须和 Schema 里声明的字段类型一致。 */
    bool SetValue(int32_t index, Value value);

    std::string ToString() const;

private:
    explicit Record(std::shared_ptr<Schema> schema);

    std::shared_ptr<Schema> schema_;
    std::vector<Value> values_;
};

} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_RECORD_H
