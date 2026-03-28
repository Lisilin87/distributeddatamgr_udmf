#ifndef OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_PAYLOAD_H
#define OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_PAYLOAD_H

#include <memory>
#include <utility>
#include <vector>

#include "data.h"

namespace OHOS::DataMining {
class IRecordBatchView : public DataValue {
public:
    static constexpr DataTypeId TYPE_ID = 0x444D1101U;

    ~IRecordBatchView() override = default;

    virtual const std::vector<std::shared_ptr<DataValue>> &GetItems() const = 0;

    int32_t QueryInterface(DataTypeId iid, void *&impl) override
    {
        if (iid == TYPE_ID) {
            impl = static_cast<IRecordBatchView *>(this);
            return Status::E_OK;
        }
        return DataValue::QueryInterface(iid, impl);
    }
};

class RecordBatchValue final : public IRecordBatchView {
public:
    RecordBatchValue() = default;
    explicit RecordBatchValue(std::vector<std::shared_ptr<DataValue>> items) : items_(std::move(items))
    {
    }
    ~RecordBatchValue() override = default;

    const std::vector<std::shared_ptr<DataValue>> &GetItems() const override
    {
        return items_;
    }

private:
    std::vector<std::shared_ptr<DataValue>> items_;
};
} // namespace OHOS::DataMining

#endif // OHOS_DISTRIBUTEDDATAMGR_DATA_MINING_INTERFACES_PAYLOAD_H
