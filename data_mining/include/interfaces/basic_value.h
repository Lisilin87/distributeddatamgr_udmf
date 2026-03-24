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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_BASIC_VALUE_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_BASIC_VALUE_H

#include <string>
#include <utility>
#include <vector>

#include "interfaces/data.h"
#include "../../../../datamgr_service/services/data_mining_service/include/serializable/serializable.h"

namespace OHOS::DataMining {
using Json = OHOS::DistributedData::Serializable::json;

class StringValue final : public DataValue {
public:
    static constexpr DataTypeId TypeId = 0x444D0201U;

    explicit StringValue(std::string value) : value_(std::move(value))
    {
    }

    int32_t QueryInterface(DataTypeId iid, void *&impl) override
    {
        if (iid == DataValue::TypeId || iid == TypeId) {
            impl = this;
            return DATA_MINING_QUERY_OK;
        }
        impl = nullptr;
        return DATA_MINING_QUERY_NOT_FOUND;
    }

    const std::string &GetValue() const
    {
        return value_;
    }

private:
    std::string value_;
};

class JsonValue final : public DataValue {
public:
    static constexpr DataTypeId TypeId = 0x444D0202U;

    explicit JsonValue(Json value) : value_(std::move(value))
    {
    }

    int32_t QueryInterface(DataTypeId iid, void *&impl) override
    {
        if (iid == DataValue::TypeId || iid == TypeId) {
            impl = this;
            return DATA_MINING_QUERY_OK;
        }
        impl = nullptr;
        return DATA_MINING_QUERY_NOT_FOUND;
    }

    const Json &GetValue() const
    {
        return value_;
    }

private:
    Json value_;
};

class BytesValue final : public DataValue {
public:
    static constexpr DataTypeId TypeId = 0x444D0203U;

    explicit BytesValue(std::vector<uint8_t> value) : value_(std::move(value))
    {
    }

    int32_t QueryInterface(DataTypeId iid, void *&impl) override
    {
        if (iid == DataValue::TypeId || iid == TypeId) {
            impl = this;
            return DATA_MINING_QUERY_OK;
        }
        impl = nullptr;
        return DATA_MINING_QUERY_NOT_FOUND;
    }

    const std::vector<uint8_t> &GetValue() const
    {
        return value_;
    }

private:
    std::vector<uint8_t> value_;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_BASIC_VALUE_H
