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

#include <gtest/gtest.h>

#include "context.h"

using namespace testing::ext;

namespace OHOS::Test {
class ContextTest : public testing::Test {
};

HWTEST_F(ContextTest, ContextStoresDataAndParameters001, TestSize.Level1)
{
    DataMining::Context context("payload");
    EXPECT_EQ(context.GetData(), "payload");
    EXPECT_TRUE(context.GetParameters().empty());
    EXPECT_TRUE(context.GetInstanceId().empty());

    context.SetData("changed");
    context.SetParameters("{\"k\":1}");
    context.SetInstanceId("instance-1");
    EXPECT_EQ(context.GetData(), "changed");
    EXPECT_EQ(context.GetParameters(), "{\"k\":1}");
    EXPECT_EQ(context.GetInstanceId(), "instance-1");
}
} // namespace OHOS::Test
