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
 * 这个 Source 演示如何使用 RECORD 和 LIST 类型来产出嵌套数据。
 *
 * 业务场景：用户画像采集。一条数据的完整结构如下：
 *
 *   user_id : STRING           -- 用户 ID
 *   profile : RECORD {         -- 嵌套结构体：用户基本信息
 *       name : STRING
 *       age  : INT32
 *   }
 *   address : RECORD {         -- 嵌套结构体：地址
 *       city : STRING
 *       zip  : STRING
 *   }
 *   tags : LIST<STRING>        -- 标签列表，长度不定
 *
 * 对比 demo_timer_source 的纯扁平 Schema，这里重点展示三件事：
 * 1. 如何用 Field::children 定义嵌套 Schema。
 * 2. 如何创建子 Record 并设置到父 Record 中。
 * 3. 如何创建 LIST 类型的 Value。
 */

#define LOG_TAG "DmDemoNestedSrc"

#include "hilog/log.h"
#include "plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr int32_t E_ERROR = -1;
constexpr OHOS::HiviewDFX::HiLogLabel LABEL = { LOG_CORE, 0xD001611, "DmDemoNestedSrc" };

/*
 * ====== 第一步：定义嵌套 Schema ======
 *
 * RECORD 字段的 children 列出子字段，LIST 字段的 children 恰好 1 个元素描述元素类型。
 * 原子类型不需要 children（默认为空）。
 */
std::shared_ptr<Schema> GetOutputSchema()
{
    static auto schema = Schema::Create({
        {"user_id", FieldType::STRING},
        {"profile", FieldType::RECORD, {
            {"name", FieldType::STRING},
            {"age",  FieldType::INT32},
        }},
        {"address", FieldType::RECORD, {
            {"city", FieldType::STRING},
            {"zip",  FieldType::STRING},
        }},
        {"tags", FieldType::LIST, {
            {"item", FieldType::STRING},
        }},
    });
    return schema;
}

/*
 * ====== 辅助：创建子 Schema ======
 *
 * RECORD 字段写入时要求子 Record 的 Schema 与 Field::children 一致，
 * 所以子 Record 需要用和 children 相同的 Field 列表创建 Schema。
 */
std::shared_ptr<Schema> GetProfileSchema()
{
    static auto schema = Schema::Create({
        {"name", FieldType::STRING},
        {"age",  FieldType::INT32},
    });
    return schema;
}

std::shared_ptr<Schema> GetAddressSchema()
{
    static auto schema = Schema::Create({
        {"city", FieldType::STRING},
        {"zip",  FieldType::STRING},
    });
    return schema;
}
} // namespace

class DemoNestedSource final : public Source {
public:
    std::string GetName() const override
    {
        return "demo_nested_source";
    }

    int32_t OnInitialize() override
    {
        return E_OK;
    }

    int32_t Trigger(std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override
    {
        if (notifier == nullptr) {
            return E_ERROR;
        }
        OHOS::HiviewDFX::HiLog::Info(LABEL, "data_mining_demo nested source fired");

        auto schema = GetOutputSchema();
        auto record = Record::Create(schema);

        /* 1) 普通字段：和之前一样直接写。 */
        record->SetString("user_id", "u_10086");

        /*
         * 2) RECORD 字段：先创建子 Record，填好字段后 SetRecord 到父 Record。
         *    子 Record 的 Schema 必须与父 Schema 中 "profile" 字段的 children 定义一致。
         */
        auto profile = Record::Create(GetProfileSchema());
        profile->SetString("name", "Alice");
        profile->SetInt32("age", 28);
        record->SetRecord("profile", profile);

        auto address = Record::Create(GetAddressSchema());
        address->SetString("city", "Shenzhen");
        address->SetString("zip", "518000");
        record->SetRecord("address", address);

        /*
         * 3) LIST 字段：把多个 Value 放进 vector，然后 SetList。
         *    每个元素类型必须匹配 Field::children[0] 中声明的类型（这里是 STRING）。
         */
        record->SetList("tags", {
            Value::FromString("developer"),
            Value::FromString("zhCN"),
            Value::FromString("premium"),
        });

        auto batch = RecordBatch::FromRecord(record);
        notifier->Notify(context, "demo.nested.user", batch);
        return E_OK;
    }

    int32_t Subscribe(
        const std::string &topic, std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override
    {
        (void)topic;
        (void)context;
        (void)notifier;
        return E_ERROR;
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

std::shared_ptr<PluginModule> BuildNestedSourceModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libdemo_nested_source_plugin.so";
    module->AddSource("demo_nested_source", []() { return std::make_shared<DemoNestedSource>(); });
    return module;
}
} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildNestedSourceModule)
