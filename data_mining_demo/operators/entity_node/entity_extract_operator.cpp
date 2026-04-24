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

#define LOG_TAG "DmDemoEntityExtractOp"

#include "entity_extract_operator.h"

#include <algorithm>
#include <list>
#include <string>
#include <utility>

#include "logger.h"
#include "locator_impl.h"
#include "locator_proxy.h"
#include "message_parcel.h"
#include "plugin_export.h"
#include "text_entity_extractor.h"

namespace OHOS::DataMining {
namespace {
constexpr int32_t REVERSE_GEOCODE_MAX_ITEMS = 1;
using OHOS::Msdp::OnScreen::EntityExtractConfig;
using OHOS::Msdp::OnScreen::EntityExtractErrorCode;
using OHOS::Msdp::OnScreen::TextEntityResult;

std::u16string ToUtf16(const std::string &text)
{
    return std::u16string(text.begin(), text.end());
}

std::shared_ptr<Schema> GetOutputSchema()
{
    static auto schema = Schema::Create({
        {"user_id", FieldType::STRING},
        {"source", FieldType::STRING},
        {"source_record_id", FieldType::STRING},
        {"entity_category", FieldType::STRING},
        {"entity", FieldType::STRING},
        {"event_time", FieldType::INT64},
        {"evidence", FieldType::STRING},
    });
    return schema;
}

std::string ReadStringOrDefault(const std::shared_ptr<Record> &row, const std::string &fieldName,
    const std::string &defaultValue)
{
    std::string value;
    if (row != nullptr && row->GetString(fieldName, value) && !value.empty()) {
        return value;
    }
    return defaultValue;
}

int64_t ReadInt64OrDefault(const std::shared_ptr<Record> &row, const std::string &fieldName, int64_t defaultValue)
{
    int64_t value = defaultValue;
    if (row != nullptr && row->GetInt64(fieldName, value)) {
        return value;
    }
    return defaultValue;
}

std::string BuildSourceRecordId(const std::string &source, int32_t rowIndex)
{
    return source + "#" + std::to_string(rowIndex);
}

void AppendEntityNode(const std::shared_ptr<RecordBatch> &output, const std::string &userId,
    const std::string &source, const std::string &sourceRecordId, const std::string &category,
    const std::string &entity, int64_t eventTime, const std::string &evidence)
{
    if (output == nullptr || entity.empty()) {
        return;
    }

    auto row = Record::Create(GetOutputSchema());
    if (row == nullptr) {
        return;
    }
    row->SetString("user_id", userId);
    row->SetString("source", source);
    row->SetString("source_record_id", sourceRecordId);
    row->SetString("entity_category", category);
    row->SetString("entity", entity);
    row->SetInt64("event_time", eventTime);
    row->SetString("evidence", evidence);
    output->Append(row);
}

bool PredictTextEntities(const std::vector<std::string> &texts, std::vector<TextEntityResult> &results)
{
    auto extractor = OHOS::Msdp::OnScreen::CreateTextEntityExtractor();
    if (extractor == nullptr) {
        LOG_ERROR("CreateTextEntityExtractor failed");
        return false;
    }

    EntityExtractConfig config;
    config.sceneType = "message";
    const EntityExtractErrorCode initRet = extractor->Init(config);
    if (initRet != EntityExtractErrorCode::OK) {
        LOG_ERROR("Init text entity extractor failed, ret:%{public}d", static_cast<int32_t>(initRet));
        extractor->DeInit();
        return false;
    }

    std::shared_ptr<OHOS::Msdp::OnScreen::ChainContext> chainContext;
    const EntityExtractErrorCode predictRet = extractor->Predict(chainContext, texts, results);
    if (predictRet != EntityExtractErrorCode::OK) {
        LOG_ERROR("Predict text entities failed, ret:%{public}d", static_cast<int32_t>(predictRet));
    }
    extractor->DeInit();
    return predictRet == EntityExtractErrorCode::OK;
}

std::string BuildAddressText(const std::shared_ptr<OHOS::Location::GeoAddress> &address)
{
    if (address == nullptr) {
        return "";
    }
    if (!address->placeName_.empty()) {
        return address->placeName_;
    }

    std::string text;
    text += address->countryName_;
    text += address->administrativeArea_;
    text += address->subAdministrativeArea_;
    text += address->locality_;
    text += address->subLocality_;
    text += address->roadName_;
    text += address->subRoadName_;
    text += address->premises_;
    return text;
}

bool IsValidCoordinate(double latitude, double longitude)
{
    return latitude >= -90.0 && latitude <= 90.0 && longitude >= -180.0 && longitude <= 180.0;
}

bool GetAddressByCoordinate(double latitude, double longitude,
    std::vector<std::shared_ptr<OHOS::Location::GeoAddress>> &addresses)
{
    addresses.clear();
    if (!IsValidCoordinate(latitude, longitude)) {
        LOG_WARN("invalid reverse geocode request, latitude:%{public}f, longitude:%{public}f",
            latitude, longitude);
        return false;
    }

    auto locator = OHOS::Location::LocatorImpl::GetInstance();
    if (locator == nullptr) {
        LOG_ERROR("GetAddressByCoordinate failed: locator is null");
        return false;
    }

    OHOS::MessageParcel data;
    static const std::string locale = "";
    static const std::string transId = "";
    static const std::string country = "";
    if (!data.WriteInterfaceToken(OHOS::Location::LocatorProxy::GetDescriptor()) ||
        !data.WriteString16(ToUtf16(locale)) ||
        !data.WriteDouble(latitude) ||
        !data.WriteDouble(longitude) ||
        !data.WriteInt32(REVERSE_GEOCODE_MAX_ITEMS) ||
        !data.WriteString16(ToUtf16(transId)) ||
        !data.WriteString16(ToUtf16(country))) {
        LOG_ERROR("GetAddressByCoordinate failed: write request parcel failed");
        return false;
    }

    std::list<std::shared_ptr<OHOS::Location::GeoAddress>> replyList;
    locator->GetAddressByCoordinate(data, replyList);
    addresses.assign(replyList.begin(), replyList.end());
    return !addresses.empty();
}

std::string ConvertGpsToAddress(double latitude, double longitude)
{
    std::vector<std::shared_ptr<OHOS::Location::GeoAddress>> addresses;
    if (!GetAddressByCoordinate(latitude, longitude, addresses) || addresses.empty()) {
        LOG_WARN("reverse geocode failed, latitude:%{public}f, longitude:%{public}f",
            latitude, longitude);
        return "";
    }

    std::string addressText = BuildAddressText(addresses.front());
    if (addressText.empty()) {
        LOG_WARN("reverse geocode returned empty address, latitude:%{public}f, longitude:%{public}f",
            latitude, longitude);
        return "";
    }
    return addressText;
}

bool IsSmsRow(const std::shared_ptr<Record> &row)
{
    return row != nullptr && row->HasField("content") && row->HasField("createDate");
}

bool IsLiveViewRow(const std::shared_ptr<Record> &row)
{
    return row != nullptr && row->HasField("bundleName") && row->HasField("startLatitude") &&
        row->HasField("startLongitude");
}
} // namespace

std::string EntityExtractOperator::GetName() const
{
    return "demo_entity_node_operator";
}

int32_t EntityExtractOperator::Process(std::shared_ptr<Context> context,
    std::shared_ptr<RecordBatch> input, std::shared_ptr<AsyncNotifier> notifier)
{
    if (notifier == nullptr) {
        return Status::E_ERROR;
    }

    auto output = RecordBatch::Create(GetOutputSchema());
    if (output == nullptr) {
        return Status::E_ERROR;
    }

    std::vector<SmsEntityExtractInput> smsInputs;
    if (input != nullptr) {
        for (int32_t i = 0; i < input->Count(); ++i) {
            auto row = input->Get(i);
            if (row == nullptr) {
                continue;
            }
            if (IsSmsRow(row)) {
                CollectSmsInput(i, row, smsInputs);
                continue;
            }
            if (IsLiveViewRow(row)) {
                AppendLiveViewAddressNode(i, row, output);
            }
        }
    }

    AppendSmsEntityNodes(smsInputs, output);
    LOG_INFO("entity extract operator output %{public}d rows", output->Count());
    notifier->Notify(context, "demo.entity.nodes", output);
    return Status::E_OK;
}

void EntityExtractOperator::CollectSmsInput(int32_t rowIndex, const std::shared_ptr<Record> &row,
    std::vector<SmsEntityExtractInput> &inputs) const
{
    SmsEntityExtractInput input;
    input.rowIndex = rowIndex;
    input.userId = "current_user";
    input.source = "sms:" + ReadStringOrDefault(row, "entityName", "unknown_sender");
    input.text = ReadStringOrDefault(row, "content", "");
    input.eventTime = ReadInt64OrDefault(row, "createDate", 0);
    inputs.emplace_back(std::move(input));
}

void EntityExtractOperator::AppendSmsEntityNodes(const std::vector<SmsEntityExtractInput> &inputs,
    const std::shared_ptr<RecordBatch> &output) const
{
    std::vector<std::string> texts;
    texts.reserve(inputs.size());
    for (const auto &input : inputs) {
        texts.emplace_back(input.text);
    }

    std::vector<TextEntityResult> results;
    if (!PredictTextEntities(texts, results)) {
        LOG_ERROR("text entity extract predict failed");
        return;
    }

    const size_t count = std::min(inputs.size(), results.size());
    for (size_t i = 0; i < count; ++i) {
        const auto &input = inputs[i];
        const auto &result = results[i];
        for (const auto &entity : result.entities) {
            AppendEntityNode(output, input.userId, input.source, BuildSourceRecordId("sms", input.rowIndex),
                entity.type, entity.content, input.eventTime, result.inputText);
        }
    }
}

void EntityExtractOperator::AppendLiveViewAddressNode(int32_t rowIndex, const std::shared_ptr<Record> &row,
    const std::shared_ptr<RecordBatch> &output) const
{
    double latitude = 0.0;
    double longitude = 0.0;
    if (!row->GetDouble("endLatitude", latitude)) {
        row->GetDouble("startLatitude", latitude);
    }
    if (!row->GetDouble("endLongitude", longitude)) {
        row->GetDouble("startLongitude", longitude);
    }

    const std::string address = ConvertGpsToAddress(latitude, longitude);
    const std::string bundleName = ReadStringOrDefault(row, "bundleName", "notification");
    const std::string key = ReadStringOrDefault(row, "key", BuildSourceRecordId("notification", rowIndex));
    const int64_t eventTime = ReadInt64OrDefault(row, "endTimestamp",
        ReadInt64OrDefault(row, "startTimestamp", 0));

    AppendEntityNode(output, "current_user", "notification:" + bundleName, key, "address", address, eventTime,
        address);
}

std::shared_ptr<PluginModule> BuildEntityExtractOperatorModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libdemo_entity_node_operator_plugin.so";
    module->AddOperator("demo_entity_node_operator", []() {
        return std::make_shared<EntityExtractOperator>();
    });
    return module;
}

} // namespace OHOS::DataMining

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::BuildEntityExtractOperatorModule)
