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

#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_RECORD_BATCH_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_RECORD_BATCH_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "record.h"

namespace OHOS::DataMining {

class RecordBatch final {
public:
    static std::shared_ptr<RecordBatch> Create(std::shared_ptr<Schema> schema);
    static std::shared_ptr<RecordBatch> FromRecord(std::shared_ptr<Record> record);

    ~RecordBatch() = default;

    bool Append(std::shared_ptr<Record> record);

    std::shared_ptr<Record> Get(int32_t index) const;
    int32_t Count() const;
    bool IsEmpty() const;
    std::shared_ptr<Schema> GetSchema() const;

    /*
     * Merge 会原地修改当前批次。
     * 如果两个批次的 Schema 兼容但不完全一致，就把当前批次提升到合并后的超集 Schema，
     * 老数据里缺失的列统一补成 NULL。
     */
    bool Merge(const std::shared_ptr<RecordBatch> &other);

    /*
     * Concat 用于把多个父节点的批次拼成一个新批次。
     * 允许做兼容的 Schema 演进；如果同名字段类型冲突，就返回 nullptr。
     */
    static std::shared_ptr<RecordBatch> Concat(const std::vector<std::shared_ptr<RecordBatch>> &batches);

    std::string ToString() const;

private:
    explicit RecordBatch(std::shared_ptr<Schema> schema);

    std::shared_ptr<Schema> schema_;
    std::vector<std::shared_ptr<Record>> records_;
};

} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_RECORD_BATCH_H
