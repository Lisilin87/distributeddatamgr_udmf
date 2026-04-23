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
#define LOG_TAG "LiveViewEventStore"

#include "live_view_event_store.h"

#include <algorithm>
#include <cinttypes>

#include "json.hpp"
#include "logger.h"
#include "preferences_errno.h"

namespace OHOS::DataMining {
using OHOS::NativePreferences::PreferencesHelper;
using json = nlohmann::json;

std::shared_ptr<LiveViewEventStore::Preferences> LiveViewEventStore::GetPreferencesLocked()
{
    if (preferences_ != nullptr) {
        return preferences_;
    }

    int errCode = OHOS::NativePreferences::E_OK;
    Options options(PREF_FILE_PATH);
    preferences_ = PreferencesHelper::GetPreferences(options, errCode);
    if (preferences_ == nullptr || errCode != OHOS::NativePreferences::E_OK) {
        LOG_ERROR("GetPreferences failed, errCode:%{public}d", errCode);
        preferences_ = nullptr;
        return nullptr;
    }
    return preferences_;
}

bool LiveViewEventStore::FlushLocked()
{
    auto pref = GetPreferencesLocked();
    if (pref == nullptr) {
        LOG_ERROR("preferences is null");
        return false;
    }

    int ret = pref->FlushSync();
    if (ret != OHOS::NativePreferences::E_OK) {
        LOG_ERROR("FlushSync failed, ret:%{public}d", ret);
        return false;
    }
    return true;
}

std::string LiveViewEventStore::BuildRecordKey(const LiveViewRecord &record) const
{
    return std::string(KEY_PREFIX) + "#" + record.bundleName + "#" +
        std::to_string(record.notificationId) + "#" +
        std::to_string(record.startTimestamp);
}

int64_t LiveViewEventStore::GetCursor(const LiveViewRecord &record) const
{
    if (record.cursor > 0) {
        return record.cursor;
    }
    return record.endTimestamp;
}

std::string LiveViewEventStore::Serialize(const LiveViewRecord &record) const
{
    json obj;
    obj["cursor"] = GetCursor(record);
    obj["bundleName"] = record.bundleName;
    obj["notificationId"] = record.notificationId;
    obj["key"] = record.key;
    obj["startTimestamp"] = record.startTimestamp;
    obj["startLatitude"] = record.startLatitude;
    obj["startLongitude"] = record.startLongitude;
    obj["endTimestamp"] = record.endTimestamp;
    obj["endLatitude"] = record.endLatitude;
    obj["endLongitude"] = record.endLongitude;
    obj["deleteReason"] = record.deleteReason;
    return obj.dump();
}

bool LiveViewEventStore::Deserialize(const std::string &value, LiveViewRecord &record) const
{
    auto obj = json::parse(value, nullptr, false);
    if (obj.is_discarded()) {
        LOG_ERROR("Deserialize failed: invalid json");
        return false;
    }

    record.cursor = obj.value("cursor", int64_t(0));
    record.bundleName = obj.value("bundleName", std::string(""));
    record.notificationId = obj.value("notificationId", 0);
    record.key = obj.value("key", std::string(""));
    record.startTimestamp = obj.value("startTimestamp", int64_t(0));
    record.startLatitude = obj.value("startLatitude", 0.0);
    record.startLongitude = obj.value("startLongitude", 0.0);
    record.endTimestamp = obj.value("endTimestamp", int64_t(0));
    record.endLatitude = obj.value("endLatitude", 0.0);
    record.endLongitude = obj.value("endLongitude", 0.0);
    record.deleteReason = obj.value("deleteReason", 0);

    if (record.cursor <= 0) {
        record.cursor = record.endTimestamp;
    }
    return true;
}

bool LiveViewEventStore::SaveRecord(const LiveViewRecord &record)
{
    std::lock_guard<std::mutex> lock(mutex_);

    auto pref = GetPreferencesLocked();
    if (pref == nullptr) {
        LOG_ERROR("preferences is null");
        return false;
    }

    LiveViewRecord newRecord = record;
    if (newRecord.cursor <= 0) {
        newRecord.cursor = newRecord.endTimestamp;
    }

    const std::string key = BuildRecordKey(newRecord);
    const std::string value = Serialize(newRecord);

    int ret = pref->PutString(key, value);
    if (ret != OHOS::NativePreferences::E_OK) {
        LOG_ERROR("PutString failed, ret:%{public}d", ret);
        return false;
    }

    if (!FlushLocked()) {
        LOG_ERROR("SaveRecord flush failed after PutString, key:%{public}s, cursor:%{public}" PRId64,
            key.c_str(), newRecord.cursor);
        return false;
    }

    LOG_INFO("SaveRecord success, key:%{public}s, cursor:%{public}" PRId64,
        key.c_str(), newRecord.cursor);
    return true;
}

bool LiveViewEventStore::QueryAfterCursor(
    int64_t beginCursor, size_t limit, StoredLiveViewQueryResult &result)
{
    std::lock_guard<std::mutex> lock(mutex_);

    result = StoredLiveViewQueryResult {};
    result.beginCursor = beginCursor;
    result.endCursor = beginCursor;
    result.maxCursor = beginCursor;
    result.hasMore = false;

    auto pref = GetPreferencesLocked();
    if (pref == nullptr) {
        LOG_ERROR("preferences is null");
        return false;
    }

    auto allItems = pref->GetAll();

    std::vector<LiveViewRecord> matched;
    const std::string prefix = std::string(KEY_PREFIX) + "#";

    for (const auto &[key, prefValue] : allItems) {
        if (key.find(prefix) != 0) {
            continue;
        }

        std::string value = pref->GetString(key, "");
        if (value.empty()) {
            LOG_WARN("skip empty value, key:%{public}s", key.c_str());
            continue;
        }

        LiveViewRecord record;
        if (!Deserialize(value, record)) {
            LOG_WARN("Deserialize failed, key:%{public}s", key.c_str());
            continue;
        }

        const int64_t cursor = GetCursor(record);
        if (cursor > result.maxCursor) {
            result.maxCursor = cursor;
        }

        if (beginCursor < 0 || cursor > beginCursor) {
            matched.push_back(record);
        }
    }

    std::sort(matched.begin(), matched.end(),
        [this](const LiveViewRecord &lhs, const LiveViewRecord &rhs) {
            const int64_t lhsCursor = GetCursor(lhs);
            const int64_t rhsCursor = GetCursor(rhs);
            if (lhsCursor != rhsCursor) {
                return lhsCursor < rhsCursor;
            }
            return BuildRecordKey(lhs) < BuildRecordKey(rhs);
        });

    const size_t actualSize = std::min(limit, matched.size());
    result.records.reserve(actualSize);
    for (size_t i = 0; i < actualSize; ++i) {
        result.records.push_back(matched[i]);
    }

    if (!result.records.empty()) {
        result.endCursor = GetCursor(result.records.back());
    }

    result.hasMore = matched.size() > limit;

    LOG_INFO("QueryAfterCursor success, begin=%{public}" PRId64 ", end=%{public}" PRId64
        ", max=%{public}" PRId64 ", count=%{public}zu, hasMore=%{public}d",
        result.beginCursor, result.endCursor, result.maxCursor,
        result.records.size(), result.hasMore);

    return true;
}

} // namespace OHOS::DataMining