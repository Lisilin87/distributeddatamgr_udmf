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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_IDENTIFIER_UTILS_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_IDENTIFIER_UTILS_H

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace OHOS::DataMining {
/*
 * 框架里的“名字类标识”统一按大小写不敏感处理。
 * 这里的名字类标识包括：
 * 1. plugin.json 里的 ops.name
 * 2. pipeline.json 里的 pipeline name、node name、opName、children 引用
 * 3. 运行时请求里的 pipelineName、fromNode
 *
 * 唯一的例外是输入输出字段名，也就是 input/output.elements[].key，
 * 这些字段名是数据协议的一部分，必须保持大小写敏感，所以不能走这里的规范化逻辑。
 */
inline std::string NormalizeIdentifier(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

inline void NormalizeIdentifierList(std::vector<std::string> &values)
{
    for (auto &value : values) {
        value = NormalizeIdentifier(value);
    }
}
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_IDENTIFIER_UTILS_H
