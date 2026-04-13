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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_OPERATOR_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_OPERATOR_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "async_notifier.h"

namespace OHOS::DataMining {
struct OperatorInput final {
    std::string parentName;
    std::shared_ptr<DataValue> data;
};

class Operator {
public:
    virtual ~Operator() = default;

    virtual std::string GetName() const = 0;
    virtual int32_t Process(std::shared_ptr<Context> context, const std::vector<OperatorInput> &inputs,
        std::shared_ptr<AsyncNotifier> notifier) = 0;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_OPERATOR_H
