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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_PAYLOAD_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_PAYLOAD_H

#include <memory>
#include <vector>

#include "interfaces/data.h"

namespace OHOS::DataMining {
class IRecordBatchView : public virtual DataValue {
public:
    static constexpr DataTypeId TypeId = 0x444D0103U;

    ~IRecordBatchView() override = default;

    virtual const std::vector<std::shared_ptr<DataValue>> &GetItems() const = 0;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_PAYLOAD_H
