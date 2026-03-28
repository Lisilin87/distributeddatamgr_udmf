#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_BASIC_VALUE_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_BASIC_VALUE_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "data.h"
#include "nlohmann/json.hpp"

namespace OHOS::DataMining {
using Json = nlohmann::json;

class StringValue final : public DataValue {
public:
    static constexpr DataTypeId TYPE_ID = 0x444D1001U;

    StringValue() = default;
    explicit StringValue(std::string value) : value_(std::move(value))
    {
    }
    ~StringValue() override = default;

    const std::string &GetValue() const
    {
        return value_;
    }

    int32_t QueryInterface(DataTypeId iid, void *&impl) override
    {
        if (iid == TYPE_ID) {
            impl = static_cast<StringValue *>(this);
            return Status::E_OK;
        }
        return DataValue::QueryInterface(iid, impl);
    }

private:
    std::string value_;
};

class BytesValue final : public DataValue {
public:
    static constexpr DataTypeId TYPE_ID = 0x444D1002U;

    BytesValue() = default;
    explicit BytesValue(std::vector<uint8_t> value) : value_(std::move(value))
    {
    }
    ~BytesValue() override = default;

    const std::vector<uint8_t> &GetValue() const
    {
        return value_;
    }

    int32_t QueryInterface(DataTypeId iid, void *&impl) override
    {
        if (iid == TYPE_ID) {
            impl = static_cast<BytesValue *>(this);
            return Status::E_OK;
        }
        return DataValue::QueryInterface(iid, impl);
    }

private:
    std::vector<uint8_t> value_;
};

class JsonValue final : public DataValue {
public:
    static constexpr DataTypeId TYPE_ID = 0x444D1003U;

    JsonValue() = default;
    explicit JsonValue(Json value) : value_(std::move(value))
    {
    }
    ~JsonValue() override = default;

    const Json &GetValue() const
    {
        return value_;
    }

    int32_t QueryInterface(DataTypeId iid, void *&impl) override
    {
        if (iid == TYPE_ID) {
            impl = static_cast<JsonValue *>(this);
            return Status::E_OK;
        }
        return DataValue::QueryInterface(iid, impl);
    }

private:
    Json value_;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_BASIC_VALUE_H
