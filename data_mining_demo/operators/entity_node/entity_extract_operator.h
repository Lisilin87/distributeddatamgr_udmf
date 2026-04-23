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

#ifndef DATA_MINING_DEMO_ENTITY_EXTRACT_OPERATOR_H
#define DATA_MINING_DEMO_ENTITY_EXTRACT_OPERATOR_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "operator.h"
#include "record_batch.h"

namespace OHOS::DataMining::Demo {

struct SmsEntityExtractInput {
    int32_t rowIndex = -1;
    std::string userId;
    std::string source;
    std::string text;
    int64_t eventTime = 0;
};

class EntityExtractOperator final : public Operator {
public:
    EntityExtractOperator() = default;
    ~EntityExtractOperator() override = default;

    std::string GetName() const override;
    int32_t Process(std::shared_ptr<Context> context, std::shared_ptr<RecordBatch> input,
        std::shared_ptr<AsyncNotifier> notifier) override;

private:
    void CollectSmsInput(int32_t rowIndex, const std::shared_ptr<Record> &row,
        std::vector<SmsEntityExtractInput> &inputs) const;
    void AppendSmsEntityNodes(const std::vector<SmsEntityExtractInput> &inputs,
        const std::shared_ptr<RecordBatch> &output) const;
    void AppendLiveViewAddressNode(int32_t rowIndex, const std::shared_ptr<Record> &row,
        const std::shared_ptr<RecordBatch> &output) const;
};

std::shared_ptr<PluginModule> BuildEntityExtractOperatorModule();

} // namespace OHOS::DataMining::Demo

#endif // DATA_MINING_DEMO_ENTITY_EXTRACT_OPERATOR_H
