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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_PLUGIN_PLUGIN_EXPORT_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_PLUGIN_PLUGIN_EXPORT_H

#include <memory>

#include "plugin_module.h"
#include "plugin_registry.h"

#define DATA_MINING_REGISTER_MODULE(builder)                                                            \
    namespace {                                                                                         \
    std::shared_ptr<OHOS::DataMining::PluginModule> &DataMiningModuleHolder()                          \
    {                                                                                                   \
        static std::shared_ptr<OHOS::DataMining::PluginModule> module;                                  \
        return module;                                                                                  \
    }                                                                                                   \
    static __attribute__((constructor)) void RegisterModule()                                                  \
    {                                                                                                   \
        auto &module = DataMiningModuleHolder();                                                        \
        module = builder();                                                                             \
        if (module != nullptr) {                                                                        \
            OHOS::DataMining::PluginRegistry::GetInstance().RegisterModule(module);                     \
        }                                                                                               \
    }                                                                                                   \
    static __attribute__((destructor)) void UnregisterModule()                                                 \
    {                                                                                                   \
        auto &module = DataMiningModuleHolder();                                                        \
        if (module != nullptr) {                                                                        \
            OHOS::DataMining::PluginRegistry::GetInstance().UnregisterModule(module->moduleName);       \
            module.reset();                                                                             \
        }                                                                                               \
    }                                                                                                   \
    }

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_PLUGIN_PLUGIN_EXPORT_H
