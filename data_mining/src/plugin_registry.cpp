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

#include "plugin_registry.h"

namespace OHOS::DataMining {
namespace {
std::string ExtractBaseName(const std::string &identifier)
{
    auto pos = identifier.find_last_of("/\\");
    return pos == std::string::npos ? identifier : identifier.substr(pos + 1);
}
} // namespace

PluginRegistry &PluginRegistry::GetInstance()
{
    static PluginRegistry instance;
    return instance;
}

void PluginRegistry::RegisterModule(std::shared_ptr<PluginModule> module)
{
    if (module == nullptr || module->moduleName.empty()) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    const std::string exactKey = NormalizeKey(module->moduleName);
    const std::string baseKey = NormalizeKey(ExtractBaseName(module->moduleName));
    modules_[exactKey] = module;
    modules_[baseKey] = module;
}

void PluginRegistry::UnregisterModule(const std::string &moduleName)
{
    if (moduleName.empty()) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    modules_.erase(NormalizeKey(moduleName));
    modules_.erase(NormalizeKey(ExtractBaseName(moduleName)));
}

std::shared_ptr<PluginModule> PluginRegistry::GetModule(const std::string &identifier) const
{
    if (identifier.empty()) {
        return nullptr;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    auto exact = modules_.find(NormalizeKey(identifier));
    if (exact != modules_.end()) {
        return exact->second;
    }

    auto base = modules_.find(NormalizeKey(ExtractBaseName(identifier)));
    if (base != modules_.end()) {
        return base->second;
    }
    return nullptr;
}

std::string PluginRegistry::NormalizeKey(const std::string &identifier) const
{
    return identifier;
}
} // namespace OHOS::DataMining
