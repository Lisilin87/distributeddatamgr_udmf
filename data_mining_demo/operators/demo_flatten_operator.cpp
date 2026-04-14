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
 * 这个 Operator 演示如何读取嵌套类型（RECORD / LIST），并将其展平为扁平字段输出。
 *
 * 典型场景：上游 Source 产出带嵌套结构的用户画像数据，
 * 而下游 Sink（比如写入 KV 数据库或日志系统）只接受扁平行数据。
 * 此算子就负责做这层"展平"转换。
 *
 * 输入（嵌套）：
 *   user_id : STRING
 *   profile : RECORD { name:STRING, age:INT32 }
 *   address : RECORD { city:STRING, zip:STRING }
 *   tags    : LIST<STRING>
 *
 * 输出（扁平）：
 *   user_id   : STRING   -- 直接透传
 *   user_name : STRING   -- 从 profile.name 提取
 *   age       : INT32    -- 从 profile.age 提取
 *   city      : STRING   -- 从 address.city 提取
 *   tag_count : INT32    -- tags 列表的长度
 *   first_tag : STRING   -- tags 列表的第一个元素（演示 LIST 读取）
 *
 * 重点展示：
 * 1. 如何用 GetRecord 取出子 Record，再从子 Record 按字段名读字段。
 * 2. 如何用 GetList 取出列表，读取元素个数和具体元素。
 * 3. 对嵌套字段做防御性检查——如果字段缺失就跳过，兼容老版本数据。
 */

#define LOG_TAG "DmDemoFlattenOp"

#include "hilog/log.h"
#include "plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr int32_t E_ERROR = -1;
constexpr OHOS::HiviewDFX::HiLogLabel LABEL = { LOG_CORE, 0xD001611, "DmDemoFlattenOp" };

std::shared_ptr<Schema> GetOutputSchema()
{
    static auto schema = Schema::Create({
        {"user_id",   FieldType::STRING},
        {"user_name", FieldType::STRING},
        {"age",       FieldType::INT32},
        {"city",      FieldType::STRING},
        {"tag_count", FieldType::INT32},
        {"first_tag", FieldType::STRING},
    });
    return schema;
}
} // namespace

class DemoFlattenOperator final : public Operator {
public:
    std::string GetName() const override
    {
        return "demo_flatten_operator";
    }

    int32_t Process(std::shared_ptr<Context> context, std::shared_ptr<RecordBatch> input,
        std::shared_ptr<AsyncNotifier> notifier) override
    {
        if (notifier == nullptr) {
            return E_ERROR;
        }
        OHOS::HiviewDFX::HiLog::Info(LABEL, "data_mining_demo flatten operator processing %{public}d rows",
            input != nullptr ? input->Count() : 0);

        auto outputSchema = GetOutputSchema();
        auto output = RecordBatch::Create(outputSchema);

        if (input == nullptr) {
            notifier->Notify(context, "demo.flattened", output);
            return E_OK;
        }

        for (int32_t i = 0; i < input->Count(); i++) {
            auto inputRow = input->Get(i);
            if (inputRow == nullptr) {
                continue;
            }

            auto outputRow = Record::Create(outputSchema);

            /* 普通字段：直接按字段名透传。 */
            std::string userId;
            if (inputRow->GetString("user_id", userId)) {
                outputRow->SetString("user_id", userId);
            }

            /*
             * ====== 读取 RECORD 字段 ======
             *
             * GetRecord 返回 shared_ptr<Record>，拿到后就当作普通 Record 操作。
             * 如果上游 Schema 里没有 profile 字段，GetRecord 返回 false，安全跳过。
             */
            std::shared_ptr<Record> profile;
            if (inputRow->GetRecord("profile", profile) && profile != nullptr) {
                std::string name;
                if (profile->GetString("name", name)) {
                    outputRow->SetString("user_name", name);
                }
                int32_t age;
                if (profile->GetInt32("age", age)) {
                    outputRow->SetInt32("age", age);
                }
            }

            std::shared_ptr<Record> address;
            if (inputRow->GetRecord("address", address) && address != nullptr) {
                std::string city;
                if (address->GetString("city", city)) {
                    outputRow->SetString("city", city);
                }
            }

            /*
             * ====== 读取 LIST 字段 ======
             *
             * GetList 返回 vector<Value>，可以读长度、遍历元素。
             * 每个元素都是 Value，通过 GetString / GetInt32 等方法取值。
             */
            std::vector<Value> tags;
            if (inputRow->GetList("tags", tags)) {
                outputRow->SetInt32("tag_count", static_cast<int32_t>(tags.size()));
                if (!tags.empty()) {
                    std::string firstTag;
                    if (tags[0].GetString(firstTag)) {
                        outputRow->SetString("first_tag", firstTag);
                    }
                }
            }

            output->Append(outputRow);
        }

        notifier->Notify(context, "demo.flattened", output);
        return E_OK;
    }
};

std::shared_ptr<PluginModule> BuildFlattenOperatorModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libdemo_flatten_operator_plugin.so";
    module->AddOperator("demo_flatten_operator", []() { return std::make_shared<DemoFlattenOperator>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildFlattenOperatorModule)
