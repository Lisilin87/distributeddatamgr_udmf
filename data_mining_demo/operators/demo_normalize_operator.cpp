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

/*
 * 这是一个“字段转换型” Operator 示例。
 *
 * 这个算子专门用来讲清楚新机制里最常见的写法：
 * 1. 输入不是某个固定的业务对象，而是带 Schema 的 RecordBatch。
 * 2. 算子按字段名读取自己真正依赖的列，而不是依赖列下标或具体 C++ 类型。
 * 3. 对缺失字段要做兼容处理，保证老版本数据也能尽量继续流转。
 * 4. 输出可以是新的 Schema，不要求和输入 Schema 完全一致。
 */

#define LOG_TAG "DmDemoOp"

#include "hilog/log.h"
#include "plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr int32_t E_ERROR = -1;
constexpr double BATTERY_MAX = 100.0;
constexpr OHOS::HiviewDFX::HiLogLabel LABEL = { LOG_CORE, 0xD001611, "DmDemoOp" };

std::shared_ptr<Schema> GetOutputSchema()
{
    static auto schema = Schema::Create({
        {"device_id",     FieldType::STRING},
        {"battery_ratio", FieldType::DOUBLE},
        {"timestamp",     FieldType::INT64},
    });
    return schema;
}
} // namespace

class DemoNormalizeOperator final : public Operator {
public:
    std::string GetName() const override
    {
        return "demo_normalize_operator";
    }

    int32_t Process(std::shared_ptr<Context> context, std::shared_ptr<RecordBatch> input,
        std::shared_ptr<AsyncNotifier> notifier) override
    {
        if (notifier == nullptr) {
            return E_ERROR;
        }
        OHOS::HiviewDFX::HiLog::Info(LABEL, "data_mining_demo operator processing %{public}d rows",
            input != nullptr ? input->Count() : 0);

        auto outputSchema = GetOutputSchema();
        auto output = RecordBatch::Create(outputSchema);

        if (input != nullptr) {
            for (int32_t i = 0; i < input->Count(); i++) {
                auto inputRow = input->Get(i);
                if (inputRow == nullptr) {
                    continue;
                }

                auto outputRow = Record::Create(outputSchema);

                /*
                 * 兼容旧版本数据时，不能假设字段一定存在。
                 * 最稳妥的方式就是按字段名读取，读到再写出，读不到就跳过。
                 */
                std::string deviceId;
                if (inputRow->GetString("device_id", deviceId)) {
                    outputRow->SetString("device_id", deviceId);
                }

                /*
                 * 这里演示一个最容易讲清楚的小场景：
                 * 把整数电量 battery 转成 0~1 的 battery_ratio。
                 * 这样内部同学一眼就能看懂“输入字段”和“输出字段”是如何变化的。
                 */
                int32_t battery;
                if (inputRow->GetInt32("battery", battery)) {
                    double ratio = static_cast<double>(battery) / BATTERY_MAX;
                    outputRow->SetDouble("battery_ratio", ratio);
                }

                /*
                 * timestamp 被设计成可选字段。
                 * 旧版本 Source 如果还没有产出它，这里也不会失败。
                 */
                int64_t timestamp;
                if (inputRow->GetInt64("timestamp", timestamp)) {
                    outputRow->SetInt64("timestamp", timestamp);
                }

                output->Append(outputRow);
            }
        }

        notifier->Notify(context, "demo.normalized", output);
        return E_OK;
    }
};

std::shared_ptr<PluginModule> BuildNormalizeOperatorModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libdemo_normalize_operator_plugin.so";
    module->AddOperator("demo_normalize_operator", []() { return std::make_shared<DemoNormalizeOperator>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildNormalizeOperatorModule)
