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

#include "runtime/plugin_loader.h"

#include <dlfcn.h>

#include "runtime/plugin_registry.h"

namespace OHOS::DataMining {
PluginLoader::~PluginLoader()
{
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto &[path, handle] : handles_) {
        if (handle != nullptr) {
            dlclose(handle);
        }
    }
    handles_.clear();
    modules_.clear();
}

std::shared_ptr<PluginModule> PluginLoader::Load(const std::string &libraryPath)
{
    if (libraryPath.empty()) {
        return nullptr;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    auto loaded = modules_.find(libraryPath);
    if (loaded != modules_.end()) {
        return loaded->second;
    }

    auto handle = dlopen(libraryPath.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (handle == nullptr) {
        return nullptr;
    }

    auto module = PluginRegistry::GetInstance().GetModule(libraryPath);
    if (module == nullptr) {
        dlclose(handle);
        return nullptr;
    }

    handles_[libraryPath] = handle;
    modules_[libraryPath] = module;
    return module;
}
} // namespace OHOS::DataMining
