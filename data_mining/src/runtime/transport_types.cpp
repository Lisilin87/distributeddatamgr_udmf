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

#include "runtime/transport_types.h"

namespace OHOS::DataMining {
bool TransportValue::Marshal(json &node) const
{
    SetValue(node[GET_NAME(type)], type);
    SetValue(node[GET_NAME(text)], text);
    SetValue(node[GET_NAME(bytes)], bytes);
    return true;
}

bool TransportValue::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(type), type);
    GetValue(node, GET_NAME(text), text);
    GetValue(node, GET_NAME(bytes), bytes);
    return true;
}

bool DispatchRequest::Marshal(json &node) const
{
    SetValue(node[GET_NAME(pipelineName)], pipelineName);
    SetValue(node[GET_NAME(fromNode)], fromNode);
    SetValue(node[GET_NAME(topic)], topic);
    SetValue(node[GET_NAME(contextData)], contextData);
    SetValue(node[GET_NAME(contextParameters)], contextParameters);
    SetValue(node[GET_NAME(value)], value);
    SetValue(node[GET_NAME(plugins)], plugins);
    SetValue(node[GET_NAME(pipeline)], pipeline);
    return true;
}

bool DispatchRequest::Unmarshal(const json &node)
{
    GetValue(node, GET_NAME(pipelineName), pipelineName);
    GetValue(node, GET_NAME(fromNode), fromNode);
    GetValue(node, GET_NAME(topic), topic);
    GetValue(node, GET_NAME(contextData), contextData);
    GetValue(node, GET_NAME(contextParameters), contextParameters);
    GetValue(node, GET_NAME(value), value);
    GetValue(node, GET_NAME(plugins), plugins);
    GetValue(node, GET_NAME(pipeline), pipeline);
    return true;
}

int32_t ConvertToTransportValue(const std::shared_ptr<DataValue> &data, TransportValue &value)
{
    value = {};
    if (data == nullptr) {
        return DATA_MINING_SUCCESS;
    }

    auto stringValue = QueryInterface<StringValue>(data);
    if (stringValue != nullptr) {
        value.type = static_cast<int32_t>(TransportValueType::STRING);
        value.text = stringValue->GetValue();
        return DATA_MINING_SUCCESS;
    }

    auto jsonValue = QueryInterface<JsonValue>(data);
    if (jsonValue != nullptr) {
        value.type = static_cast<int32_t>(TransportValueType::JSON);
        value.text = jsonValue->GetValue().dump();
        return DATA_MINING_SUCCESS;
    }

    auto bytesValue = QueryInterface<BytesValue>(data);
    if (bytesValue != nullptr) {
        value.type = static_cast<int32_t>(TransportValueType::BYTES);
        value.bytes = bytesValue->GetValue();
        return DATA_MINING_SUCCESS;
    }
    return DATA_MINING_ERROR;
}

std::shared_ptr<DataValue> ConvertFromTransportValue(const TransportValue &value)
{
    auto type = static_cast<TransportValueType>(value.type);
    switch (type) {
        case TransportValueType::NONE:
            return nullptr;
        case TransportValueType::STRING:
            return std::make_shared<StringValue>(value.text);
        case TransportValueType::JSON: {
            auto json = Json::parse(value.text, nullptr, false);
            if (json.is_discarded()) {
                return nullptr;
            }
            return std::make_shared<JsonValue>(std::move(json));
        }
        case TransportValueType::BYTES:
            return std::make_shared<BytesValue>(value.bytes);
        default:
            break;
    }
    return nullptr;
}
} // namespace OHOS::DataMining
