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

#define LOG_TAG "DmDemoSubSrc"

#include <string>
#include <utility>

#include "hilog/log.h"
#include "plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr int32_t E_ERROR = -1;
constexpr OHOS::HiviewDFX::HiLogLabel LABEL = { LOG_CORE, 0xD001611, "DmDemoSubSrc" };

class DemoSubscribeValue final : public DataValue {
public:
    static constexpr DataTypeId TYPE_ID = 0x444D2001U;

    explicit DemoSubscribeValue(std::string value) : value_(std::move(value))
    {
    }

    int32_t QueryInterface(DataTypeId iid, void *&impl) override
    {
        if (iid == TYPE_ID) {
            impl = static_cast<DemoSubscribeValue *>(this);
            return Status::E_OK;
        }
        return DataValue::QueryInterface(iid, impl);
    }

private:
    std::string value_;
};
}

class DemoSubscribeSource final : public Source {
public:
    std::string GetName() const override
    {
        return "demo_subscribe_source";
    }

    int32_t OnInitialize() override
    {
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
        OHOS::HiviewDFX::HiLog::Info(LABEL, "data_mining_demo subscribe source fired");
        notifier->Notify(context, topic, std::make_shared<DemoSubscribeValue>("demo_subscribe_payload"));
        return E_OK;
    }

    int32_t Unsubscribe(const std::string &topic, std::shared_ptr<Context> context) override
    {
        (void)topic;
        (void)context;
        return E_OK;
    }

    int32_t OnStop() override
    {
        return E_OK;
    }
};

std::shared_ptr<PluginModule> BuildSubscribeSourceModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libdemo_subscribe_source_plugin.so";
    module->AddSource("demo_subscribe_source", []() { return std::make_shared<DemoSubscribeSource>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildSubscribeSourceModule)
