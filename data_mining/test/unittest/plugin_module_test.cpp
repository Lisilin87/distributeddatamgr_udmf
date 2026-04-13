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

#include <gtest/gtest.h>

#include "operator.h"
#include "plugin_module.h"
#include "sink.h"
#include "source.h"

using namespace testing::ext;

namespace OHOS::Test {
namespace {
class DummySource final : public DataMining::Source {
public:
    std::string GetName() const override
    {
        return "dummy_source";
    }

    int32_t OnInitialize() override
    {
        return 0;
    }

    int32_t Trigger(std::shared_ptr<DataMining::Context>, std::shared_ptr<DataMining::AsyncNotifier>) override
    {
        return 0;
    }

    int32_t Subscribe(const std::string &, std::shared_ptr<DataMining::Context>,
        std::shared_ptr<DataMining::AsyncNotifier>) override
    {
        return 0;
    }

    int32_t Unsubscribe(const std::string &, std::shared_ptr<DataMining::Context>) override
    {
        return 0;
    }

    int32_t OnStop() override
    {
        return 0;
    }
};

class DummyOperator final : public DataMining::Operator {
public:
    std::string GetName() const override
    {
        return "dummy_operator";
    }

    int32_t Process(std::shared_ptr<DataMining::Context>,
        const std::vector<DataMining::OperatorInput> &, std::shared_ptr<DataMining::AsyncNotifier>) override
    {
        return 0;
    }
};

class DummySink final : public DataMining::Sink {
public:
    std::string GetName() const override
    {
        return "dummy_sink";
    }

    int32_t Save(std::shared_ptr<DataMining::Context>, std::shared_ptr<DataMining::DataValue>) override
    {
        return 0;
    }
};
} // namespace

class PluginModuleTest : public testing::Test {
};

HWTEST_F(PluginModuleTest, PluginModuleCreatesRegisteredFactories001, TestSize.Level1)
{
    DataMining::PluginModule module;
    module.AddSource("source", []() { return std::make_shared<DummySource>(); });
    module.AddOperator("operator", []() { return std::make_shared<DummyOperator>(); });
    module.AddSink("sink", []() { return std::make_shared<DummySink>(); });

    ASSERT_NE(module.CreateSource("source"), nullptr);
    ASSERT_NE(module.CreateOperator("operator"), nullptr);
    ASSERT_NE(module.CreateSink("sink"), nullptr);
    EXPECT_EQ(module.CreateSource("missing"), nullptr);
    EXPECT_EQ(module.CreateOperator("missing"), nullptr);
    EXPECT_EQ(module.CreateSink("missing"), nullptr);
}

HWTEST_F(PluginModuleTest, PluginModuleRejectsEmptyFactories002, TestSize.Level1)
{
    DataMining::PluginModule module;
    module.AddSource("source", nullptr);
    module.AddOperator("operator", nullptr);
    module.AddSink("sink", nullptr);

    EXPECT_EQ(module.CreateSource("source"), nullptr);
    EXPECT_EQ(module.CreateOperator("operator"), nullptr);
    EXPECT_EQ(module.CreateSink("sink"), nullptr);
}
} // namespace OHOS::Test
