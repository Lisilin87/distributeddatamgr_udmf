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

#include <gtest/gtest.h>

#include "data.h"

using namespace testing::ext;

namespace OHOS::Test {
class DataTest : public testing::Test {
};

HWTEST_F(DataTest, DataValueQueryInterfaceReturnsBaseType001, TestSize.Level1)
{
    auto data = std::make_shared<DataMining::DataValue>();
    void *impl = nullptr;
    EXPECT_EQ(data->QueryInterface(DataMining::DataValue::TYPE_ID, impl), DataMining::Status::E_OK);
    EXPECT_EQ(impl, data.get());

    impl = reinterpret_cast<void *>(0x1);
    EXPECT_EQ(data->QueryInterface(0xDEADBEEFU, impl), DataMining::Status::E_NOT_FOUND);
    EXPECT_EQ(impl, nullptr);

    auto base = DataMining::QueryInterface<DataMining::DataValue>(data);
    ASSERT_NE(base, nullptr);
    EXPECT_EQ(base.get(), data.get());
}
} // namespace OHOS::Test
