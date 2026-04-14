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

#include "plugin_module.h"

#include "identifier_utils.h"

namespace OHOS::DataMining {
void PluginModule::AddSource(const std::string &name, SourceFactory factory)
{
    // Store factory keys in normalized form so JSON opName matching is
    // case-insensitive across registration and lookup.
    sourceFactories[NormalizeIdentifier(name)] = std::move(factory);
}

void PluginModule::AddOperator(const std::string &name, OperatorFactory factory)
{
    operatorFactories[NormalizeIdentifier(name)] = std::move(factory);
}

void PluginModule::AddSink(const std::string &name, SinkFactory factory)
{
    sinkFactories[NormalizeIdentifier(name)] = std::move(factory);
}

std::shared_ptr<Source> PluginModule::CreateSource(const std::string &name) const
{
    auto it = sourceFactories.find(NormalizeIdentifier(name));
    if (it == sourceFactories.end() || !it->second) {
        return nullptr;
    }
    return it->second();
}

std::shared_ptr<Operator> PluginModule::CreateOperator(const std::string &name) const
{
    auto it = operatorFactories.find(NormalizeIdentifier(name));
    if (it == operatorFactories.end() || !it->second) {
        return nullptr;
    }
    return it->second();
}

std::shared_ptr<Sink> PluginModule::CreateSink(const std::string &name) const
{
    auto it = sinkFactories.find(NormalizeIdentifier(name));
    if (it == sinkFactories.end() || !it->second) {
        return nullptr;
    }
    return it->second();
}
} // namespace OHOS::DataMining
