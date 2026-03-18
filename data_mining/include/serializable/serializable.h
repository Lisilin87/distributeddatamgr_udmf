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

#ifndef OHOS_DISTRIBUTED_DATA_MINING_SERIALIZABLE_H
#define OHOS_DISTRIBUTED_DATA_MINING_SERIALIZABLE_H

#include <cstdint>
#include <map>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

#ifndef JSON_NOEXCEPTION
#define JSON_NOEXCEPTION
#endif
#include <nlohmann/json.hpp>

namespace OHOS {
namespace DistributedData {
#ifndef GET_NAME
#define GET_NAME(value) #value
#endif

struct Serializable {
public:
    using json = nlohmann::json;
    using size_type = nlohmann::json::size_type;
    using error_handler_t = nlohmann::detail::error_handler_t;

    json Marshall() const
    {
        json root;
        Marshal(root);
        return root;
    }

    template<typename T>
    static std::string Marshall(T &values)
    {
        json root;
        SetValue(root, values);
        return root.dump(-1, ' ', false, error_handler_t::replace);
    }

    bool Unmarshall(const std::string &jsonStr)
    {
        json jsonObj = json::parse(jsonStr, nullptr, false);
        if (jsonObj.is_discarded()) {
            if (jsonStr.empty()) {
                return false;
            }
            jsonObj = json::parse(jsonStr.substr(1), nullptr, false);
            if (jsonObj.is_discarded()) {
                return false;
            }
        }
        return Unmarshal(jsonObj);
    }

    template<typename T>
    static bool Unmarshall(const std::string &body, T &values)
    {
        return GetValue(ToJson(body), "", values);
    }

    static json ToJson(const std::string &jsonStr)
    {
        json jsonObj = json::parse(jsonStr, nullptr, false);
        if (jsonObj.is_discarded()) {
            if (jsonStr.empty()) {
                return {};
            }
            jsonObj = json::parse(jsonStr.substr(1), nullptr, false);
            if (jsonObj.is_discarded()) {
                return {};
            }
        }
        return jsonObj;
    }

    static bool IsJson(const std::string &jsonStr)
    {
        if (!json::accept(jsonStr)) {
            return json::accept(jsonStr.begin() + 1, jsonStr.end());
        }
        return true;
    }

    virtual bool Marshal(json &node) const = 0;
    virtual bool Unmarshal(const json &node) = 0;

    static bool GetValue(const json &node, const std::string &name, std::string &value)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null() || !subNode.is_string()) {
            return false;
        }
        value = subNode;
        return true;
    }

    static bool GetValue(const json &node, const std::string &name, uint32_t &value)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null() || !subNode.is_number_unsigned()) {
            return false;
        }
        subNode.get_to(value);
        return true;
    }

    static bool GetValue(const json &node, const std::string &name, int32_t &value)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null() || !subNode.is_number_integer()) {
            return false;
        }
        subNode.get_to(value);
        return true;
    }

    static bool GetValue(const json &node, const std::string &name, int64_t &value)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null() || !subNode.is_number_integer()) {
            return false;
        }
        subNode.get_to(value);
        return true;
    }

    static bool GetValue(const json &node, const std::string &name, uint64_t &value)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null() || !subNode.is_number_unsigned()) {
            return false;
        }
        subNode.get_to(value);
        return true;
    }

    static bool GetValue(const json &node, const std::string &name, uint16_t &value)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null() || !subNode.is_number_unsigned()) {
            return false;
        }
        subNode.get_to(value);
        return true;
    }

    static bool GetValue(const json &node, const std::string &name, bool &value)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_boolean()) {
            subNode.get_to(value);
            return true;
        }
        if (subNode.is_number_unsigned()) {
            uint32_t number = 0;
            subNode.get_to(number);
            value = number != 0;
            return true;
        }
        return false;
    }

    static bool GetValue(const json &node, const std::string &name, std::vector<uint8_t> &value)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null() || !subNode.is_array()) {
            return false;
        }
        value = std::vector<uint8_t>(subNode);
        return true;
    }

    static bool GetValue(const json &node, const std::string &name, Serializable &value)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null() || !subNode.is_object()) {
            return false;
        }
        return value.Unmarshal(subNode);
    }

    static bool GetValue(const json &node, const std::string &name, double &value)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null() || !subNode.is_number_float()) {
            return false;
        }
        subNode.get_to(value);
        return true;
    }

    static bool SetValue(json &node, const std::string &value)
    {
        node = value;
        return true;
    }

    static bool SetValue(json &node, const uint32_t &value)
    {
        node = value;
        return true;
    }

    static bool SetValue(json &node, const int32_t &value)
    {
        node = value;
        return true;
    }

    static bool SetValue(json &node, const int64_t &value)
    {
        node = value;
        return true;
    }

    static bool SetValue(json &node, const double &value)
    {
        node = value;
        return true;
    }

    static bool SetValue(json &node, const uint64_t &value)
    {
        node = value;
        return true;
    }

    static bool SetValue(json &node, const uint16_t &value)
    {
        node = value;
        return true;
    }

    template<typename T>
    static std::enable_if_t<std::is_same_v<T, bool>, bool> SetValue(json &node, const T &value)
    {
        node = static_cast<bool>(value);
        return true;
    }

    static bool SetValue(json &node, const std::vector<uint8_t> &value)
    {
        node = value;
        return true;
    }

    static bool SetValue(json &node, const Serializable &value)
    {
        return value.Marshal(node);
    }

    template<typename... _Types>
    static bool SetValue(json &node, const std::variant<_Types...> &input)
    {
        bool ret = SetValue(node[GET_NAME(type)], input.index());
        if (!ret) {
            return false;
        }
        return WriteVariant<decltype(input), _Types...>(node[GET_NAME(value)], 0, input);
    }

    template<typename... _Types>
    static bool GetValue(const json &node, const std::string &name, std::variant<_Types...> &value)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null()) {
            return false;
        }
        uint32_t index = 0;
        bool ret = GetValue(subNode, GET_NAME(type), index);
        if (!ret) {
            return false;
        }
        return ReadVariant<decltype(value), _Types...>(subNode, GET_NAME(value), 0, index, value);
    }

protected:
    ~Serializable() = default;

    template<typename T>
    static bool GetValue(const json &node, const std::string &name, std::vector<T> &values)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null() || !subNode.is_array()) {
            return false;
        }
        bool result = true;
        values.resize(subNode.size());
        for (size_type i = 0; i < subNode.size(); ++i) {
            result = GetValue(subNode[i], "", values[i]) && result;
        }
        return result;
    }

    template<typename T>
    static bool SetValue(json &node, const std::vector<T> &values)
    {
        bool result = true;
        size_type i = 0;
        node = json::value_t::array;
        for (const auto &value : values) {
            result = SetValue(node[i], value) && result;
            ++i;
        }
        return result;
    }

    template<typename T>
    static bool GetValue(const json &node, const std::string &name, std::map<std::string, T> &values)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null() || !subNode.is_object()) {
            return false;
        }
        bool result = true;
        for (auto object = subNode.begin(); object != subNode.end(); ++object) {
            result = GetValue(object.value(), "", values[object.key()]) && result;
        }
        return result;
    }

    template<typename T>
    static bool SetValue(json &node, const std::map<std::string, T> &values)
    {
        bool result = true;
        node = json::value_t::object;
        for (const auto &[key, value] : values) {
            result = SetValue(node[key], value) && result;
        }
        return result;
    }

    template<typename T>
    static bool GetValue(const json &node, const std::string &name, T *&value)
    {
        auto &subNode = GetSubNode(node, name);
        if (subNode.is_null()) {
            return false;
        }
        value = new(std::nothrow) T();
        if (value == nullptr) {
            return false;
        }
        bool result = GetValue(subNode, "", *value);
        if (!result) {
            delete value;
            value = nullptr;
        }
        return result;
    }

    template<typename T>
    static bool SetValue(json &node, const T *value)
    {
        if (value == nullptr) {
            return false;
        }
        return SetValue(node, *value);
    }

    template<typename _OutTp>
    static bool ReadVariant(const json &node, const std::string &name, uint32_t step, uint32_t index, _OutTp &output)
    {
        return false;
    }

    template<typename _OutTp, typename _First, typename... _Rest>
    static bool ReadVariant(const json &node, const std::string &name, uint32_t step, uint32_t index, _OutTp &output)
    {
        if (step == index) {
            _First result;
            if (!Serializable::GetValue(node, name, result)) {
                return false;
            }
            output = result;
            return true;
        }
        return Serializable::ReadVariant<_OutTp, _Rest...>(node, name, step + 1, index, output);
    }

    template<typename _InTp>
    static bool WriteVariant(json &node, uint32_t step, const _InTp &input)
    {
        return false;
    }

    template<typename _InTp, typename _First, typename... _Rest>
    static bool WriteVariant(json &node, uint32_t step, const _InTp &input)
    {
        if (step == input.index()) {
            return Serializable::SetValue(node, std::get<_First>(input));
        }
        return WriteVariant<_InTp, _Rest...>(node, step + 1, input);
    }

    static const json &GetSubNode(const json &node, const std::string &name)
    {
        static const json jsonNull = json::value_t::null;
        if (node.is_discarded() || node.is_null()) {
            return jsonNull;
        }
        if (name.empty()) {
            return node;
        }
        auto it = node.find(name);
        if (it == node.end()) {
            return jsonNull;
        }
        return *it;
    }
};
} // namespace DistributedData
} // namespace OHOS

#endif // OHOS_DISTRIBUTED_DATA_MINING_SERIALIZABLE_H
