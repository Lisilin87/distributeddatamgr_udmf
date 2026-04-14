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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_SINK_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_SINK_H

#include <cstdint>
#include <memory>
#include <string>

#include "context.h"
#include "record_batch.h"

namespace OHOS::DataMining {

// Sink —— 数据输出算子（管道的终点）
//
// Sink 是 ETL 管道的末端节点，负责把最终处理好的数据写到某个目的地：
// 比如写数据库、写文件、发送网络请求、输出日志等。
//
// Sink 只有输入，没有输出（它是管道的终点）。
//
// 示例：一个把数据写入日志的 Sink
//
//   class LogSink final : public Sink {
//       std::string GetName() const override { return "log_sink"; }
//
//       int32_t Save(std::shared_ptr<Context> context,
//                    std::shared_ptr<RecordBatch> data) override
//       {
//           for (int32_t i = 0; i < data->Count(); i++) {
//               auto row = data->Get(i);
//               ZLOGI("row[%d]: %s", i, row->ToString().c_str());
//           }
//           return E_OK;
//       }
//   };
class Sink {
public:
    virtual ~Sink() = default;

    virtual std::string GetName() const = 0;
    virtual int32_t Save(std::shared_ptr<Context> context, std::shared_ptr<RecordBatch> data) = 0;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_SINK_H
