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

#include <cstddef>

#include "interfaces/basic_value.h"
#include "interfaces/payload.h"
#include "plugin/plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr int32_t E_ERROR = -1;

struct LocationInfo {
    std::string city;
    std::string district;
    std::string pickup;
};

std::vector<std::shared_ptr<DataValue>> GetInputItems(const std::shared_ptr<DataValue> &input)
{
    auto batch = QueryInterface<IRecordBatchView>(input);
    if (batch == nullptr) {
        return { input };
    }
    return batch->GetItems();
}

std::string ReadJsonString(const Json &node, const std::string &key, const std::string &defaultValue = "")
{
    auto it = node.find(key);
    if (it == node.end() || !it->is_string()) {
        return defaultValue;
    }
    return it->get<std::string>();
}

int32_t ReadJsonInt(const Json &node, const std::string &key, int32_t defaultValue = 0)
{
    auto it = node.find(key);
    if (it == node.end() || !it->is_number_integer()) {
        return defaultValue;
    }
    return it->get<int32_t>();
}

std::string ReadField(const std::string &text, const std::string &key)
{
    const std::string token = key + "=";
    auto begin = text.find(token);
    if (begin == std::string::npos) {
        return "";
    }
    begin += token.size();
    auto end = text.find(';', begin);
    return end == std::string::npos ? text.substr(begin) : text.substr(begin, end - begin);
}

bool ReadUint32(const std::vector<uint8_t> &packet, size_t &offset, uint32_t &value)
{
    if (offset + sizeof(uint32_t) > packet.size()) {
        return false;
    }

    value = static_cast<uint32_t>(packet[offset]) |
        (static_cast<uint32_t>(packet[offset + 1]) << 8U) |
        (static_cast<uint32_t>(packet[offset + 2]) << 16U) |
        (static_cast<uint32_t>(packet[offset + 3]) << 24U);
    offset += sizeof(uint32_t);
    return true;
}

bool ReadStringField(const std::vector<uint8_t> &packet, size_t &offset, std::string &value)
{
    uint32_t size = 0;
    if (!ReadUint32(packet, offset, size)) {
        return false;
    }
    if (size > packet.size() - offset) {
        return false;
    }

    value.assign(reinterpret_cast<const char *>(packet.data() + offset), size);
    offset += size;
    return true;
}

bool ParseLocationPacket(const std::vector<uint8_t> &packet, LocationInfo &info)
{
    size_t offset = 0;
    if (!ReadStringField(packet, offset, info.city)) {
        return false;
    }
    if (!ReadStringField(packet, offset, info.district)) {
        return false;
    }
    if (!ReadStringField(packet, offset, info.pickup)) {
        return false;
    }
    return offset == packet.size();
}
}

class ContextOperator final : public Operator {
public:
    std::string GetName() const override
    {
        return "context_operator";
    }

    int32_t Process(std::shared_ptr<Context> context, std::shared_ptr<DataValue> input,
        std::shared_ptr<AsyncNotifier> notifier) override
    {
        if (notifier == nullptr) {
            return E_ERROR;
        }
        auto items = GetInputItems(input);
        LocationInfo location;
        bool hasLocation = false;
        std::string destination;
        std::string recommendation = "keep_observing";
        int32_t supportSignals = static_cast<int32_t>(items.size());

        for (const auto &item : items) {
            if (auto bytes = QueryInterface<BytesValue>(item); bytes != nullptr) {
                hasLocation = ParseLocationPacket(bytes->GetValue(), location);
                continue;
            }
            if (auto text = QueryInterface<StringValue>(item); text != nullptr) {
                if (!ReadField(text->GetValue(), "etaMinutes").empty()) {
                    recommendation = "show_one_touch_taxi_entry";
                }
                continue;
            }
            if (auto json = QueryInterface<JsonValue>(item); json != nullptr) {
                const auto &node = json->GetValue();
                if (node.contains("departureTime")) {
                    destination = ReadJsonString(node, "destination", destination);
                } else if (node.contains("commonDestination") && destination.empty()) {
                    destination = ReadJsonString(node, "commonDestination", destination);
                }
                if (node.contains("recentOrderCount") && ReadJsonInt(node, "recentOrderCount") >= 10) {
                    recommendation = "show_one_touch_taxi_entry";
                }
            }
        }

        Json output = {
            { "scene", "one_touch_taxi" },
            { "pickup", hasLocation ? location.pickup : "" },
            { "destination", destination },
            { "supportSignals", supportSignals },
            { "recommendation", recommendation }
        };
        notifier->Notify(context, "scene.context", std::make_shared<JsonValue>(std::move(output)));
        return E_OK;
    }
};

std::shared_ptr<PluginModule> BuildModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libcontext_operator_plugin.so";
    module->AddOperator("context_operator", []() { return std::make_shared<ContextOperator>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildModule)
