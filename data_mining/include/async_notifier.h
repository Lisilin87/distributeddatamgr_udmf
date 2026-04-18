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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_ASYNC_NOTIFIER_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_ASYNC_NOTIFIER_H

#include <memory>
#include <string>

#include "context.h"
#include "data_mining_error_code.h"
#include "record_batch.h"

namespace OHOS::DataMining {

/*
 * AsyncNotifier is the unified callback used by Source and Operator to submit
 * output back to the framework.
 *
 * Parameters:
 * 1. context: context for the current execution chain and forwarded downstream.
 * 2. topic: output topic; some Source implementations use it to distinguish
 *    different upstream channels.
 * 3. data: output payload carried as RecordBatch.
 *
 * Return value:
 * E_OK means the current notifier accepted the output. Whether downstream work
 * has fully completed depends on the notifier implementation.
 */
class AsyncNotifier {
public:
    virtual ~AsyncNotifier() = default;

    virtual Status Notify(std::shared_ptr<Context> context, const std::string &topic,
        std::shared_ptr<RecordBatch> data) = 0;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_ASYNC_NOTIFIER_H
