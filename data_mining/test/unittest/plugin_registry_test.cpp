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

#include "plugin_module.h"
#include "plugin_registry.h"

using namespace testing::ext;

namespace OHOS::Test {
class PluginRegistryTest : public testing::Test {
public:
    void TearDown() override
    {
        DataMining::PluginRegistry::GetInstance().UnregisterModule("libtest_module.so");
        DataMining::PluginRegistry::GetInstance().UnregisterModule("libtest_module_two.so");
    }
};

HWTEST_F(PluginRegistryTest, PluginRegistrySupportsExactAndBaseNameLookup001, TestSize.Level1)
{
    auto module = std::make_shared<DataMining::PluginModule>();
    module->moduleName = "libtest_module.so";

    DataMining::PluginRegistry::GetInstance().RegisterModule(module);

    auto exact = DataMining::PluginRegistry::GetInstance().GetModule("libtest_module.so");
    ASSERT_NE(exact, nullptr);
    EXPECT_EQ(exact.get(), module.get());

    auto withPath = DataMining::PluginRegistry::GetInstance().GetModule("/system/lib64/libtest_module.so");
    ASSERT_NE(withPath, nullptr);
    EXPECT_EQ(withPath.get(), module.get());
}

HWTEST_F(PluginRegistryTest, PluginRegistryIgnoresInvalidRegistrationAndSupportsUnregister002, TestSize.Level1)
{
    DataMining::PluginRegistry::GetInstance().RegisterModule(nullptr);
    EXPECT_EQ(DataMining::PluginRegistry::GetInstance().GetModule(""), nullptr);

    auto emptyModule = std::make_shared<DataMining::PluginModule>();
    DataMining::PluginRegistry::GetInstance().RegisterModule(emptyModule);
    EXPECT_EQ(DataMining::PluginRegistry::GetInstance().GetModule("libempty.so"), nullptr);

    auto module = std::make_shared<DataMining::PluginModule>();
    module->moduleName = "libtest_module_two.so";
    DataMining::PluginRegistry::GetInstance().RegisterModule(module);
    ASSERT_NE(DataMining::PluginRegistry::GetInstance().GetModule("libtest_module_two.so"), nullptr);
    DataMining::PluginRegistry::GetInstance().UnregisterModule("libtest_module_two.so");
    EXPECT_EQ(DataMining::PluginRegistry::GetInstance().GetModule("libtest_module_two.so"), nullptr);
}
} // namespace OHOS::Test
