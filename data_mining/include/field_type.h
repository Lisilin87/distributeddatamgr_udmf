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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_FIELD_TYPE_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_FIELD_TYPE_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace OHOS::DataMining {

class Record; /* forward declaration for Value::FromRecord / GetRecord */

/* FieldType 的数值会进入序列化协议，新增类型时只能在末尾追加，绝不能复用旧编号。 */
enum class FieldType : int32_t {
    NULL_TYPE = -1, /* 只用于 Value::GetType() 的返回值，Schema 列定义里不能使用它。 */
    INT32 = 0,
    INT64 = 1,
    DOUBLE = 2,
    STRING = 3,
    BOOL = 4,
    BYTES = 5,
    RECORD = 6, /* 嵌套结构体，对应一个子 Schema（Field::children 描述子字段）。 */
    LIST = 7,   /* 同构数组，元素类型由 Field::children[0] 描述。 */
};

/* 放到 .cpp 里实现，避免每个插件都把类型名表固化进自己的 .so。 */
const char *GetFieldTypeName(FieldType type);

/*
 * Value 的真实存储放在 .cpp 里，头文件只暴露稳定外壳。
 * 这样可以把 std::variant 藏起来，避免它进入公共 ABI。
 */
class Value final {
public:
    Value();
    ~Value();

    Value(const Value &other);
    Value(Value &&other) noexcept;
    Value &operator=(const Value &other);
    Value &operator=(Value &&other) noexcept;

    static Value FromInt32(int32_t v);
    static Value FromInt64(int64_t v);
    static Value FromDouble(double v);
    static Value FromString(const std::string &v);
    static Value FromString(std::string &&v);
    static Value FromBool(bool v);
    static Value FromBytes(const std::vector<uint8_t> &v);
    static Value FromBytes(std::vector<uint8_t> &&v);
    static Value FromRecord(std::shared_ptr<Record> v);
    static Value FromList(const std::vector<Value> &v);
    static Value FromList(std::vector<Value> &&v);

    bool IsNull() const;
    FieldType GetType() const;

    bool GetInt32(int32_t &out) const;
    bool GetInt64(int64_t &out) const;
    bool GetDouble(double &out) const;
    bool GetString(std::string &out) const;
    bool GetBool(bool &out) const;
    bool GetBytes(std::vector<uint8_t> &out) const;
    bool GetRecord(std::shared_ptr<Record> &out) const;
    bool GetList(std::vector<Value> &out) const;

    std::string ToString() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_FIELD_TYPE_H
