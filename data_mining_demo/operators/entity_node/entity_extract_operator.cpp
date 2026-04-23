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
#include <utility>

#include "logger.h"
#include "locator_impl.h"
#include "plugin_export.h"

namespace OHOS::DataMining::Demo {
namespace {
constexpr int32_t E_OK = 0;
constexpr int32_t E_ERROR = -1;
constexpr int32_t REVERSE_GEOCODE_MAX_ITEMS = 1;

struct ModelExtractedEntity {
    std::string type;
    std::string content;
    std::string domain;
    bool required = false;
};

struct ModelTextEntityResult {
    std::string inputText;
    std::string scenario;
    std::vector<ModelExtractedEntity> entities;
};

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

bool PredictTextEntities(const std::vector<std::string> &texts, std::vector<ModelTextEntityResult> &results)
{
    /*
     * Replace this stub with the real interface when the model dependency is
     * available:
     *
     *   auto extractor = OHOS::Msdp::OnScreen::CreateTextEntityExtractor();
     *   OHOS::Msdp::OnScreen::EntityExtractConfig config;
     *   config.sceneType = "message";
     *   if (extractor->Init(config) != EntityExtractErrorCode::OK) { return false; }
     *   auto ret = extractor->Predict(ctx, texts, results);
     *   extractor->DeInit();
     *   return ret == EntityExtractErrorCode::OK;
     *
     * The important contract here is vector<string> in and batched results out.
     */
    results.clear();
    results.reserve(texts.size());
    for (const auto &text : texts) {
        ModelTextEntityResult result;
        result.inputText = text;
        result.scenario = "message";
        if (!text.empty()) {
            result.entities.push_back(ModelExtractedEntity {
                .type = "sms_entity",
                .content = text,
                .domain = "message",
                .required = true,
            });
        }
        results.emplace_back(std::move(result));
    }
    return true;
}

std::string BuildAddressText(const std::shared_ptr<OHOS::Location::GeoAddress> &address)
{
    if (address == nullptr) {
        return "";
    }
    if (!address->m_placeName.empty()) {
        return address->m_placeName;
    }

    std::string text;
    text += address->m_countryName;
    text += address->m_administrativeArea;
    text += address->m_subAdministrativeArea;
    text += address->m_locality;
    text += address->m_subLocality;
    text += address->m_roadName;
    text += address->m_subRoadName;
    text += address->m_premises;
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

    OHOS::Location::ReverseGeoCodeRequest locationRequest;
    locationRequest.latitude = latitude;
    locationRequest.longitude = longitude;
    locationRequest.maxItems = REVERSE_GEOCODE_MAX_ITEMS;

    const int32_t ret = locator->GetAddressByCoordinate(locationRequest, addresses);
    if (ret != E_OK) {
        LOG_WARN("GetAddressByCoordinate failed, ret:%{public}d, latitude:%{public}f, longitude:%{public}f",
            ret, latitude, longitude);
        return false;
    }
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
        return E_ERROR;
    }

    auto output = RecordBatch::Create(GetOutputSchema());
    if (output == nullptr) {
        return E_ERROR;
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
    return E_OK;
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

    std::vector<ModelTextEntityResult> results;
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

} // namespace OHOS::DataMining::Demo

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::Demo::BuildEntityExtractOperatorModule)
