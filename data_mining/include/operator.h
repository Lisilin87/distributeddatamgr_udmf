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

#include "async_notifier.h"

namespace OHOS::DataMining {

// Operator —— 数据处理算子
//
// Operator 是 ETL 管道中的中间节点，负责对数据做转换、过滤、聚合等操作。
// 它从上游接收一个 RecordBatch，处理后通过 notifier 输出新的 RecordBatch。
//
// 开发者只需要实现这个接口，不需要关心数据是怎么传进来、怎么传出去的。
//
// 示例：一个简单的过滤算子，只保留 score > 60 的记录
//
//   class PassFilter final : public Operator {
//       std::string GetName() const override { return "pass_filter"; }
//
//       int32_t Process(std::shared_ptr<Context> context,
//                       std::shared_ptr<RecordBatch> input,
//                       std::shared_ptr<AsyncNotifier> notifier) override
//       {
//           auto output = RecordBatch::Create(input->GetSchema());
//           for (int32_t i = 0; i < input->Count(); i++) {
//               auto row = input->Get(i);
//               double score;
//               if (row->GetDouble("score", score) && score > 60.0) {
//                   output->Append(row);
//               }
//           }
//           Status notifyStatus = notifier->Notify(context, "filtered", output);
//           if (notifyStatus != E_OK) {
//               return notifyStatus;
//           }
//           return E_OK;
//       }
//   };
class Operator {
public:
    virtual ~Operator() = default;

    virtual std::string GetName() const = 0;
    virtual int32_t Process(std::shared_ptr<Context> context, std::shared_ptr<RecordBatch> input,
        std::shared_ptr<AsyncNotifier> notifier) = 0;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_OPERATOR_H
