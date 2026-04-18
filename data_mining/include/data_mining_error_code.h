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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_ERROR_CODE_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_ERROR_CODE_H

#include <errors.h>

namespace OHOS::DataMining {
enum {
    DATA_MINING_MODULE_ID = 14,
    NEXT_MODULE = 15
};

constexpr ErrCode ETL_ERR_OFFSET = ErrCodeOffset(SUBSYS_DISTRIBUTEDDATAMNG, DATA_MINING_MODULE_ID);
constexpr ErrCode ETL_OFFSET_END = ErrCodeOffset(SUBSYS_DISTRIBUTEDDATAMNG, NEXT_MODULE) - 1;

enum Status : int32_t {
    E_OK = ERR_OK,
    E_ERROR = ETL_ERR_OFFSET,
    E_NOT_FOUND,
    E_INVALID_PARAMETERS,
    E_IPC,
    E_NO_PERMISSION,
    E_SCENE_DISABLED,
    E_INVALID_STATE,
    // Boundary value
    E_BUTT = ETL_OFFSET_END
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_ERROR_CODE_H
