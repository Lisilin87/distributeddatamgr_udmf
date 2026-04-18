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

#include <cstdint>

#include <errors.h>

namespace OHOS::DataMining {
enum {
    DATA_MINING_MODULE_ID = 14,
    NEXT_MODULE = 15
};

constexpr ErrCode ETL_ERR_OFFSET = ErrCodeOffset(SUBSYS_DISTRIBUTEDDATAMNG, DATA_MINING_MODULE_ID);
constexpr ErrCode ETL_OFFSET_END = ErrCodeOffset(SUBSYS_DISTRIBUTEDDATAMNG, NEXT_MODULE) - 1;

/*
 * Keep the public status set compact so callers only need to distinguish
 * a few stable failure classes.
 */
enum Status : int32_t {
    // int32_t值: 0，表示执行成功。
    E_OK = ERR_OK,

    // int32_t值: 28180480，表示通用内部错误或未细分的失败。
    E_ERROR = ETL_ERR_OFFSET,

    // int32_t值: 28180481，表示输入参数非法或请求字段不合法。
    E_INVALID_ARGUMENT,

    // int32_t值: 28180482，表示当前状态不允许执行该操作。
    E_INVALID_STATE,

    // int32_t值: 28180483，表示配置内容非法、缺失或不受支持。
    E_INVALID_CONFIG,

    // int32_t值: 28180484，表示解析、反序列化或数据拼接失败。
    E_PARSE_FAILED,

    // int32_t值: 28180485，表示目标 pipeline、node 或插件未找到。
    E_NOT_FOUND,
    E_INVALID_PARAMETERS,
    E_IPC,
    E_NO_PERMISSION,
    E_SCENE_DISABLED,
    E_INVALID_STATE,
    // Boundary value

    // int32_t值: 28180486，表示库加载、实例创建或初始化等资源相关操作失败。
    E_RESOURCE_ERROR,

    // int32_t值: 28180487，表示等待超时（如算子未在规定时间内回调）。
    E_TIMEOUT,

    // int32_t值: 28246015，表示当前模块状态码可用范围的上界哨兵。
    E_BUTT = ETL_OFFSET_END
};

inline bool IsSuccessStatus(int32_t status)
{
    return status == static_cast<int32_t>(E_OK);
}

} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_ERROR_CODE_H
