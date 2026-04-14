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

#include "field_type.h"

#include <type_traits>
#include <utility>
#include <variant>

#include "record.h"

namespace OHOS::DataMining {
namespace {
using InnerValue = std::variant<
    std::monostate,
    int32_t,
    int64_t,
    double,
    std::string,
    bool,
    std::vector<uint8_t>,
    std::shared_ptr<Record>,
    std::vector<Value>>;

InnerValue MakeNullInnerValue()
{
    return InnerValue(std::monostate {});
}
} // namespace

const char *GetFieldTypeName(FieldType type)
{
    switch (type) {
        case FieldType::NULL_TYPE:
            return "NULL";
        case FieldType::INT32:
            return "INT32";
        case FieldType::INT64:
            return "INT64";
        case FieldType::DOUBLE:
            return "DOUBLE";
        case FieldType::STRING:
            return "STRING";
        case FieldType::BOOL:
            return "BOOL";
        case FieldType::BYTES:
            return "BYTES";
        case FieldType::RECORD:
            return "RECORD";
        case FieldType::LIST:
            return "LIST";
        default:
            return "UNKNOWN";
    }
}

struct Value::Impl {
    InnerValue data;

    Impl() : data(std::monostate {}) {}
    explicit Impl(InnerValue value) : data(std::move(value)) {}
};

Value::Value() : impl_(std::make_unique<Impl>()) {}

Value::~Value() = default;

Value::Value(const Value &other)
    : impl_(std::make_unique<Impl>(other.impl_ != nullptr ? other.impl_->data : MakeNullInnerValue()))
{
}

Value::Value(Value &&other) noexcept : impl_(std::move(other.impl_)) {}

Value &Value::operator=(const Value &other)
{
    if (this != &other) {
        impl_ = std::make_unique<Impl>(other.impl_ != nullptr ? other.impl_->data : MakeNullInnerValue());
    }
    return *this;
}

Value &Value::operator=(Value &&other) noexcept
{
    if (this != &other) {
        impl_ = std::move(other.impl_);
    }
    return *this;
}

Value Value::FromInt32(int32_t v)
{
    Value value;
    value.impl_->data = v;
    return value;
}

Value Value::FromInt64(int64_t v)
{
    Value value;
    value.impl_->data = v;
    return value;
}

Value Value::FromDouble(double v)
{
    Value value;
    value.impl_->data = v;
    return value;
}

Value Value::FromString(const std::string &v)
{
    Value value;
    value.impl_->data = v;
    return value;
}

Value Value::FromString(std::string &&v)
{
    Value value;
    value.impl_->data = std::move(v);
    return value;
}

Value Value::FromBool(bool v)
{
    Value value;
    value.impl_->data = v;
    return value;
}

Value Value::FromBytes(const std::vector<uint8_t> &v)
{
    Value value;
    value.impl_->data = v;
    return value;
}

Value Value::FromBytes(std::vector<uint8_t> &&v)
{
    Value value;
    value.impl_->data = std::move(v);
    return value;
}

Value Value::FromRecord(std::shared_ptr<Record> v)
{
    Value value;
    value.impl_->data = std::move(v);
    return value;
}

Value Value::FromList(const std::vector<Value> &v)
{
    Value value;
    value.impl_->data = v;
    return value;
}

Value Value::FromList(std::vector<Value> &&v)
{
    Value value;
    value.impl_->data = std::move(v);
    return value;
}

bool Value::IsNull() const
{
    return impl_ == nullptr || std::holds_alternative<std::monostate>(impl_->data);
}

FieldType Value::GetType() const
{
    if (impl_ == nullptr || std::holds_alternative<std::monostate>(impl_->data)) {
        return FieldType::NULL_TYPE;
    }
    if (std::holds_alternative<int32_t>(impl_->data)) {
        return FieldType::INT32;
    }
    if (std::holds_alternative<int64_t>(impl_->data)) {
        return FieldType::INT64;
    }
    if (std::holds_alternative<double>(impl_->data)) {
        return FieldType::DOUBLE;
    }
    if (std::holds_alternative<std::string>(impl_->data)) {
        return FieldType::STRING;
    }
    if (std::holds_alternative<bool>(impl_->data)) {
        return FieldType::BOOL;
    }
    if (std::holds_alternative<std::vector<uint8_t>>(impl_->data)) {
        return FieldType::BYTES;
    }
    if (std::holds_alternative<std::shared_ptr<Record>>(impl_->data)) {
        return FieldType::RECORD;
    }
    if (std::holds_alternative<std::vector<Value>>(impl_->data)) {
        return FieldType::LIST;
    }
    return FieldType::NULL_TYPE;
}

bool Value::GetInt32(int32_t &out) const
{
    if (impl_ == nullptr) {
        return false;
    }
    auto *value = std::get_if<int32_t>(&impl_->data);
    if (value == nullptr) {
        return false;
    }
    out = *value;
    return true;
}

bool Value::GetInt64(int64_t &out) const
{
    if (impl_ == nullptr) {
        return false;
    }
    auto *value = std::get_if<int64_t>(&impl_->data);
    if (value == nullptr) {
        return false;
    }
    out = *value;
    return true;
}

bool Value::GetDouble(double &out) const
{
    if (impl_ == nullptr) {
        return false;
    }
    auto *value = std::get_if<double>(&impl_->data);
    if (value == nullptr) {
        return false;
    }
    out = *value;
    return true;
}

bool Value::GetString(std::string &out) const
{
    if (impl_ == nullptr) {
        return false;
    }
    auto *value = std::get_if<std::string>(&impl_->data);
    if (value == nullptr) {
        return false;
    }
    out = *value;
    return true;
}

bool Value::GetBool(bool &out) const
{
    if (impl_ == nullptr) {
        return false;
    }
    auto *value = std::get_if<bool>(&impl_->data);
    if (value == nullptr) {
        return false;
    }
    out = *value;
    return true;
}

bool Value::GetBytes(std::vector<uint8_t> &out) const
{
    if (impl_ == nullptr) {
        return false;
    }
    auto *value = std::get_if<std::vector<uint8_t>>(&impl_->data);
    if (value == nullptr) {
        return false;
    }
    out = *value;
    return true;
}

bool Value::GetRecord(std::shared_ptr<Record> &out) const
{
    if (impl_ == nullptr) {
        return false;
    }
    auto *value = std::get_if<std::shared_ptr<Record>>(&impl_->data);
    if (value == nullptr) {
        return false;
    }
    out = *value;
    return true;
}

bool Value::GetList(std::vector<Value> &out) const
{
    if (impl_ == nullptr) {
        return false;
    }
    auto *value = std::get_if<std::vector<Value>>(&impl_->data);
    if (value == nullptr) {
        return false;
    }
    out = *value;
    return true;
}

std::string Value::ToString() const
{
    if (impl_ == nullptr) {
        return "NULL";
    }
    return std::visit([](auto &&arg) -> std::string {
        using ArgType = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<ArgType, std::monostate>) {
            return "NULL";
        } else if constexpr (std::is_same_v<ArgType, int32_t> || std::is_same_v<ArgType, int64_t>) {
            return std::to_string(arg);
        } else if constexpr (std::is_same_v<ArgType, double>) {
            return std::to_string(arg);
        } else if constexpr (std::is_same_v<ArgType, std::string>) {
            return arg;
        } else if constexpr (std::is_same_v<ArgType, bool>) {
            return arg ? "true" : "false";
        } else if constexpr (std::is_same_v<ArgType, std::vector<uint8_t>>) {
            return "bytes[" + std::to_string(arg.size()) + "]";
        } else if constexpr (std::is_same_v<ArgType, std::shared_ptr<Record>>) {
            return arg != nullptr ? arg->ToString() : "Record(NULL)";
        } else if constexpr (std::is_same_v<ArgType, std::vector<Value>>) {
            std::string result = "[";
            for (size_t i = 0; i < arg.size(); ++i) {
                if (i > 0) {
                    result += ", ";
                }
                result += arg[i].ToString();
            }
            result += "]";
            return result;
        } else {
            return "UNKNOWN";
        }
    }, impl_->data);
}

} // namespace OHOS::DataMining
