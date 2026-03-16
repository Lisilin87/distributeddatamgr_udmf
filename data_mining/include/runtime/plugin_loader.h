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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_RUNTIME_PLUGIN_LOADER_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_RUNTIME_PLUGIN_LOADER_H

#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

#include "plugin/plugin_module.h"

namespace OHOS::DataMining {
class PluginLoader final {
public:
    PluginLoader() = default;
    ~PluginLoader();

    std::shared_ptr<PluginModule> Load(const std::string &libraryPath);

private:
    std::mutex mutex_;
    std::unordered_map<std::string, void *> handles_;
    std::unordered_map<std::string, std::shared_ptr<PluginModule>> modules_;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_RUNTIME_PLUGIN_LOADER_H
