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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_PLUGIN_PLUGIN_MODULE_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_PLUGIN_PLUGIN_MODULE_H

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include "interfaces/operator.h"
#include "interfaces/sink.h"
#include "interfaces/source.h"

namespace OHOS::DataMining {
struct PluginModule final {
    using SourceFactory = std::function<std::shared_ptr<Source>()>;
    using OperatorFactory = std::function<std::shared_ptr<Operator>()>;
    using SinkFactory = std::function<std::shared_ptr<Sink>()>;

    std::string moduleName;
    std::unordered_map<std::string, SourceFactory> sourceFactories;
    std::unordered_map<std::string, OperatorFactory> operatorFactories;
    std::unordered_map<std::string, SinkFactory> sinkFactories;

    void AddSource(const std::string &name, SourceFactory factory);
    void AddOperator(const std::string &name, OperatorFactory factory);
    void AddSink(const std::string &name, SinkFactory factory);

    std::shared_ptr<Source> CreateSource(const std::string &name) const;
    std::shared_ptr<Operator> CreateOperator(const std::string &name) const;
    std::shared_ptr<Sink> CreateSink(const std::string &name) const;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_PLUGIN_PLUGIN_MODULE_H
