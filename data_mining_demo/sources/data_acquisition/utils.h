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
#ifndef DATA_MINING_CURSOR_UTILS_H
#define DATA_MINING_CURSOR_UTILS_H

#include <cstdint>
#include "system_data_option.h"
#include "system_data_helper.h"
#include "data_mining_error_code.h"

namespace OHOS::DataMining {

inline bool IsCursorValid(int64_t cursor)
{
    return cursor != OHOS::DataIntelligence::ReadOptions::invalidFlag;
}

inline bool IsCursorInvalid(int64_t cursor)
{
    return cursor == OHOS::DataIntelligence::ReadOptions::invalidFlag;
}

inline bool GetStringIfValid(
    const std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet,
    int32_t columnIdx, std::string &out)
{
    if (resultSet == nullptr || columnIdx < 0) {
        return false;
    }
    return resultSet->GetString(columnIdx, out) == Status::E_OK;
}

inline bool GetLongIfValid(
    const std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet,
    int32_t columnIdx, int64_t &out)
{
    if (resultSet == nullptr || columnIdx < 0) {
        return false;
    }
    return resultSet->GetLong(columnIdx, out) == Status::E_OK;
}

inline bool GetIntIfValid(
    const std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet,
    int32_t columnIdx, int32_t &out)
{
    if (resultSet == nullptr || columnIdx < 0) {
        return false;
    }
    return resultSet->GetInt(columnIdx, out) == Status::E_OK;
}

inline bool GetCursorIfValid(
    const std::shared_ptr<OHOS::DataIntelligence::DataShareResultSet> &resultSet,
    int32_t columnIdx, int64_t &out)
{
    if (columnIdx < 0 || !resultSet) {
        return false;
    }

    std::string value;
    if (resultSet->GetString(columnIdx, value) != Status::E_OK ||
        value.empty()) {
        return false;
    }

    // 去掉前后空格（保险）
    size_t start = value.find_first_not_of(" \t\r\n");
    size_t endPos = value.find_last_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return false;
    }
    value = value.substr(start, endPos - start + 1);

    errno = 0;
    char *end = nullptr;
    long long parsed = std::strtoll(value.c_str(), &end, 10);

    // 校验：必须完全解析成功
    if (errno != 0 || end == value.c_str() || *end != '\0') {
        return false;
    }

    out = static_cast<int64_t>(parsed);
    return IsCursorValid(out);
}

} // namespace OHOS::DataMining

#endif // DATA_MINING_CURSOR_UTILS_H