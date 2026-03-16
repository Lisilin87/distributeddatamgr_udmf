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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_SOURCE_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_SOURCE_H

#include <cstdint>
#include <memory>
#include <string>

#include "interfaces/async_notifier.h"

namespace OHOS::DataMining {
class Source {
public:
    virtual ~Source() = default;

    virtual std::string GetName() const = 0;
    virtual int32_t OnInitialize() = 0;
    virtual int32_t Trigger(std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) = 0;
    virtual int32_t Subscribe(const std::string &topic, std::shared_ptr<Context> context,
        std::shared_ptr<AsyncNotifier> notifier) = 0;
    virtual int32_t Unsubscribe(const std::string &topic, std::shared_ptr<Context> context) = 0;
    virtual int32_t OnStop() = 0;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_SOURCE_H
