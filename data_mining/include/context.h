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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_CONTEXT_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_CONTEXT_H

#include <string>

namespace OHOS::DataMining {
class Context final {
public:
    Context() = default;
    explicit Context(std::string data);
    ~Context() = default;

    void SetData(std::string data);
    const std::string &GetData() const;
    void SetParameters(std::string parameters);
    const std::string &GetParameters() const;
    void SetInstanceId(std::string instanceId);
    const std::string &GetInstanceId() const;

private:
    std::string data_;
    std::string parameters_;
    std::string instanceId_;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_CONTEXT_H
