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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_DATA_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_DATA_H

#include <cstdint>
#include <memory>
#include <type_traits>

namespace OHOS::DataMining {
using DataTypeId = uint32_t;

inline constexpr int32_t DATA_MINING_QUERY_OK = 0;
inline constexpr int32_t DATA_MINING_QUERY_NOT_FOUND = -1;

class DataValue {
public:
    static constexpr DataTypeId TypeId = 0x444D0000U;

    virtual ~DataValue() = default;

    template<typename T>
    T *QueryInterface()
    {
        static_assert(std::is_base_of_v<DataValue, T>, "T must derive from DataValue");

        void *impl = nullptr;
        if (QueryInterface(T::TypeId, impl) != DATA_MINING_QUERY_OK || impl == nullptr) {
            return nullptr;
        }
        return static_cast<T *>(impl);
    }

    virtual int32_t QueryInterface(DataTypeId iid, void *&impl);
};

template<typename Impl, typename Interface>
bool TryMatchInterface(DataTypeId iid, void *&impl, Impl *self)
{
    if (iid != Interface::TypeId) {
        return false;
    }
    impl = static_cast<Interface *>(self);
    return true;
}

template<typename Impl, typename... Interfaces>
int32_t QueryInterfaceMap(DataTypeId iid, void *&impl, Impl *self)
{
    if (iid == DataValue::TypeId) {
        impl = static_cast<DataValue *>(self);
        return DATA_MINING_QUERY_OK;
    }

    impl = nullptr;
    if constexpr (sizeof...(Interfaces) > 0) {
        if ((TryMatchInterface<Impl, Interfaces>(iid, impl, self) || ...)) {
            return DATA_MINING_QUERY_OK;
        }
    }
    return DATA_MINING_QUERY_NOT_FOUND;
}

template<typename Impl, typename... Interfaces>
class QueryInterfaceSupport : public Interfaces... {                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                 `
public:
    int32_t QueryInterface(DataTypeId iid, void *&impl) override
    {
        return QueryInterfaceMap<Impl, Interfaces...>(iid, impl, static_cast<Impl *>(this));
    }
};

template<typename T>
std::shared_ptr<T> QueryInterface(std::shared_ptr<DataValue> data)
{
    static_assert(std::is_base_of_v<DataValue, T>, "T must derive from DataValue");

    if (data == nullptr) {
        return nullptr;
    }

    auto *impl = data->QueryInterface<T>();
    if (impl == nullptr) {
        return nullptr;
    }
    return std::shared_ptr<T>(data, impl);
}
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_DATA_H
