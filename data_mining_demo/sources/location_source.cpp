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

#include <set>

#include "interfaces/basic_value.h"
#include "plugin/plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr int32_t E_ERROR = -1;

void AppendUint32(std::vector<uint8_t> &packet, uint32_t value)
{
    packet.push_back(static_cast<uint8_t>(value & 0xFFU));
    packet.push_back(static_cast<uint8_t>((value >> 8U) & 0xFFU));
    packet.push_back(static_cast<uint8_t>((value >> 16U) & 0xFFU));
    packet.push_back(static_cast<uint8_t>((value >> 24U) & 0xFFU));
}

void AppendStringField(std::vector<uint8_t> &packet, const std::string &value)
{
    AppendUint32(packet, static_cast<uint32_t>(value.size()));
    packet.insert(packet.end(), value.begin(), value.end());
}

std::vector<uint8_t> BuildLocationPacket()
{
    std::vector<uint8_t> packet;
    AppendStringField(packet, "Shanghai");
    AppendStringField(packet, "Changning");
    AppendStringField(packet, "zhongshan_park_metro");
    return packet;
}
}

class LocationSource final : public Source {
public:
    std::string GetName() const override
    {
        return "location_source";
    }

    int32_t OnInitialize() override
    {
        topics_.clear();
        return E_OK;
    }

    int32_t Trigger(std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override
    {
        (void)context;
        (void)notifier;
        return E_ERROR;
    }

    int32_t Subscribe(
        const std::string &topic, std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override
    {
        if (notifier == nullptr) {
            return E_ERROR;
        }
        topics_.insert(topic);
        notifier->Notify(context, topic, std::make_shared<BytesValue>(BuildLocationPacket()));
        return E_OK;
    }

    int32_t Unsubscribe(const std::string &topic, std::shared_ptr<Context> context) override
    {
        (void)context;
        topics_.erase(topic);
        return E_OK;
    }

    int32_t OnStop() override
    {
        topics_.clear();
        return E_OK;
    }

private:
    std::set<std::string> topics_;
};

std::shared_ptr<PluginModule> BuildModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "liblocation_source_plugin.so";
    module->AddSource("location_source", []() { return std::make_shared<LocationSource>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildModule)
