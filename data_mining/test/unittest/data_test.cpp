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

#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "record_batch.h"

using namespace testing::ext;

namespace OHOS::Test {
namespace {
std::shared_ptr<DataMining::Schema> MakeBaseSchema()
{
    return DataMining::Schema::Create({
        { "id", DataMining::FieldType::INT32 },
    });
}

std::shared_ptr<DataMining::Schema> MakeExtendedSchema()
{
    return DataMining::Schema::Create({
        { "id", DataMining::FieldType::INT32 },
        { "name", DataMining::FieldType::STRING },
    });
}

std::shared_ptr<DataMining::Schema> MakeNestedBaseSchema()
{
    return DataMining::Schema::Create({
        { "profile", DataMining::FieldType::RECORD, {
            { "age", DataMining::FieldType::INT32 },
        } },
        { "events", DataMining::FieldType::LIST, {
            { "event", DataMining::FieldType::RECORD, {
                { "score", DataMining::FieldType::INT32 },
            } },
        } },
    });
}

std::shared_ptr<DataMining::Schema> MakeNestedExtendedSchema()
{
    return DataMining::Schema::Create({
        { "profile", DataMining::FieldType::RECORD, {
            { "age", DataMining::FieldType::INT32 },
            { "name", DataMining::FieldType::STRING },
        } },
        { "events", DataMining::FieldType::LIST, {
            { "event", DataMining::FieldType::RECORD, {
                { "score", DataMining::FieldType::INT32 },
                { "tag", DataMining::FieldType::STRING },
            } },
        } },
    });
}
} // namespace

class DataTest : public testing::Test {
};

HWTEST_F(DataTest, ValueSupportsNullAndTypedAccess001, TestSize.Level1)
{
    DataMining::Value nullValue;
    EXPECT_TRUE(nullValue.IsNull());
    EXPECT_EQ(nullValue.GetType(), DataMining::FieldType::NULL_TYPE);
    EXPECT_STREQ(DataMining::GetFieldTypeName(nullValue.GetType()), "NULL");

    auto intValue = DataMining::Value::FromInt32(42);
    int32_t intResult = 0;
    bool boolResult = false;
    EXPECT_TRUE(intValue.GetInt32(intResult));
    EXPECT_EQ(intResult, 42);
    EXPECT_FALSE(intValue.GetBool(boolResult));

    auto bytesValue = DataMining::Value::FromBytes(std::vector<uint8_t> { 1, 2, 3 });
    std::vector<uint8_t> bytesResult;
    ASSERT_TRUE(bytesValue.GetBytes(bytesResult));
    EXPECT_EQ(bytesResult, std::vector<uint8_t>({ 1, 2, 3 }));
}

HWTEST_F(DataTest, SchemaRejectsInvalidFieldsAndMergesCompatibleSchemas002, TestSize.Level1)
{
    EXPECT_EQ(DataMining::Schema::Create({ { "", DataMining::FieldType::INT32 } }), nullptr);
    EXPECT_EQ(DataMining::Schema::Create({
        { "dup", DataMining::FieldType::INT32 },
        { "dup", DataMining::FieldType::INT64 },
    }), nullptr);

    auto merged = DataMining::Schema::Merge({ MakeBaseSchema(), MakeExtendedSchema() });
    ASSERT_NE(merged, nullptr);
    ASSERT_EQ(merged->GetFieldCount(), 2);
    EXPECT_EQ(merged->GetFieldIndex("id"), 0);
    EXPECT_EQ(merged->GetFieldIndex("name"), 1);

    auto incompatible = DataMining::Schema::Merge({
        DataMining::Schema::Create({ { "id", DataMining::FieldType::INT32 } }),
        DataMining::Schema::Create({ { "id", DataMining::FieldType::STRING } }),
    });
    EXPECT_EQ(incompatible, nullptr);
}

HWTEST_F(DataTest, RecordValidatesTypeAndNullAssignments003, TestSize.Level1)
{
    auto schema = MakeExtendedSchema();
    ASSERT_NE(schema, nullptr);
    auto record = DataMining::Record::Create(schema);
    ASSERT_NE(record, nullptr);

    EXPECT_TRUE(record->SetInt32("id", 7));
    EXPECT_TRUE(record->SetNull("name"));

    int32_t id = 0;
    EXPECT_TRUE(record->GetInt32("id", id));
    EXPECT_EQ(id, 7);
    EXPECT_TRUE(record->IsNull("name"));

    EXPECT_FALSE(record->SetValue(0, DataMining::Value::FromString("wrong")));
    EXPECT_TRUE(record->SetValue(1, DataMining::Value::FromString("alice")));

    std::string name;
    EXPECT_TRUE(record->GetString("name", name));
    EXPECT_EQ(name, "alice");
}

HWTEST_F(DataTest, RecordBatchConcatSupportsSchemaEvolution004, TestSize.Level1)
{
    auto baseSchema = MakeBaseSchema();
    auto extendedSchema = MakeExtendedSchema();
    ASSERT_NE(baseSchema, nullptr);
    ASSERT_NE(extendedSchema, nullptr);

    auto baseRecord = DataMining::Record::Create(baseSchema);
    auto extendedRecord = DataMining::Record::Create(extendedSchema);
    ASSERT_NE(baseRecord, nullptr);
    ASSERT_NE(extendedRecord, nullptr);
    ASSERT_TRUE(baseRecord->SetInt32("id", 1));
    ASSERT_TRUE(extendedRecord->SetInt32("id", 2));
    ASSERT_TRUE(extendedRecord->SetString("name", "beta"));

    auto merged = DataMining::RecordBatch::Concat({
        DataMining::RecordBatch::FromRecord(baseRecord),
        DataMining::RecordBatch::FromRecord(extendedRecord),
    });
    ASSERT_NE(merged, nullptr);
    ASSERT_NE(merged->GetSchema(), nullptr);
    EXPECT_EQ(merged->GetSchema()->GetFieldCount(), 2);
    EXPECT_EQ(merged->Count(), 2);

    auto first = merged->Get(0);
    auto second = merged->Get(1);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);

    int32_t firstId = 0;
    std::string secondName;
    EXPECT_TRUE(first->GetInt32("id", firstId));
    EXPECT_EQ(firstId, 1);
    EXPECT_TRUE(first->IsNull("name"));
    EXPECT_TRUE(second->GetString("name", secondName));
    EXPECT_EQ(secondName, "beta");
}

HWTEST_F(DataTest, RecordBatchConcatSupportsNestedSchemaEvolution005, TestSize.Level1)
{
    auto baseSchema = MakeNestedBaseSchema();
    auto extendedSchema = MakeNestedExtendedSchema();
    ASSERT_NE(baseSchema, nullptr);
    ASSERT_NE(extendedSchema, nullptr);

    auto baseRecord = DataMining::Record::Create(baseSchema);
    auto extendedRecord = DataMining::Record::Create(extendedSchema);
    ASSERT_NE(baseRecord, nullptr);
    ASSERT_NE(extendedRecord, nullptr);

    auto baseProfile = DataMining::Record::Create(DataMining::Schema::Create({
        { "age", DataMining::FieldType::INT32 },
    }));
    auto baseEvent = DataMining::Record::Create(DataMining::Schema::Create({
        { "score", DataMining::FieldType::INT32 },
    }));
    auto extendedProfile = DataMining::Record::Create(DataMining::Schema::Create({
        { "age", DataMining::FieldType::INT32 },
        { "name", DataMining::FieldType::STRING },
    }));
    auto extendedEvent = DataMining::Record::Create(DataMining::Schema::Create({
        { "score", DataMining::FieldType::INT32 },
        { "tag", DataMining::FieldType::STRING },
    }));
    ASSERT_NE(baseProfile, nullptr);
    ASSERT_NE(baseEvent, nullptr);
    ASSERT_NE(extendedProfile, nullptr);
    ASSERT_NE(extendedEvent, nullptr);

    ASSERT_TRUE(baseProfile->SetInt32("age", 18));
    ASSERT_TRUE(baseEvent->SetInt32("score", 90));
    ASSERT_TRUE(baseRecord->SetRecord("profile", baseProfile));
    ASSERT_TRUE(baseRecord->SetList("events", { DataMining::Value::FromRecord(baseEvent) }));

    ASSERT_TRUE(extendedProfile->SetInt32("age", 19));
    ASSERT_TRUE(extendedProfile->SetString("name", "alice"));
    ASSERT_TRUE(extendedEvent->SetInt32("score", 95));
    ASSERT_TRUE(extendedEvent->SetString("tag", "vip"));
    ASSERT_TRUE(extendedRecord->SetRecord("profile", extendedProfile));
    ASSERT_TRUE(extendedRecord->SetList("events", { DataMining::Value::FromRecord(extendedEvent) }));

    auto merged = DataMining::RecordBatch::Concat({
        DataMining::RecordBatch::FromRecord(baseRecord),
        DataMining::RecordBatch::FromRecord(extendedRecord),
    });
    ASSERT_NE(merged, nullptr);
    ASSERT_NE(merged->GetSchema(), nullptr);
    EXPECT_EQ(merged->Count(), 2);

    auto first = merged->Get(0);
    auto second = merged->Get(1);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);

    std::shared_ptr<DataMining::Record> firstProfile;
    std::shared_ptr<DataMining::Record> secondProfile;
    ASSERT_TRUE(first->GetRecord("profile", firstProfile));
    ASSERT_TRUE(second->GetRecord("profile", secondProfile));
    ASSERT_NE(firstProfile, nullptr);
    ASSERT_NE(secondProfile, nullptr);
    EXPECT_TRUE(firstProfile->IsNull("name"));
    std::string profileName;
    EXPECT_TRUE(secondProfile->GetString("name", profileName));
    EXPECT_EQ(profileName, "alice");

    std::vector<DataMining::Value> firstEvents;
    std::vector<DataMining::Value> secondEvents;
    ASSERT_TRUE(first->GetList("events", firstEvents));
    ASSERT_TRUE(second->GetList("events", secondEvents));
    ASSERT_EQ(firstEvents.size(), 1U);
    ASSERT_EQ(secondEvents.size(), 1U);

    std::shared_ptr<DataMining::Record> firstEventRecord;
    std::shared_ptr<DataMining::Record> secondEventRecord;
    ASSERT_TRUE(firstEvents[0].GetRecord(firstEventRecord));
    ASSERT_TRUE(secondEvents[0].GetRecord(secondEventRecord));
    ASSERT_NE(firstEventRecord, nullptr);
    ASSERT_NE(secondEventRecord, nullptr);
    EXPECT_TRUE(firstEventRecord->IsNull("tag"));
    std::string eventTag;
    EXPECT_TRUE(secondEventRecord->GetString("tag", eventTag));
    EXPECT_EQ(eventTag, "vip");
}
} // namespace OHOS::Test
