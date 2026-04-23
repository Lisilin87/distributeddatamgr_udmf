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
#define LOG_TAG "WaterMarkManager"

#include "watermark_manager.h"

#include <cinttypes>

#include "logger.h"
#include "preferences_errno.h"

namespace OHOS::DataMining {
using OHOS::NativePreferences::PreferencesHelper;

WatermarkManager &WatermarkManager::GetInstance()
{
    static WatermarkManager instance;
    return instance;
}

std::shared_ptr<WatermarkManager::Preferences> WatermarkManager::GetPreferencesLocked()
{
    if (preferences_ != nullptr) {
        return preferences_;
    }

    int errCode = OHOS::NativePreferences::E_OK;
    Options options(PREF_FILE_PATH);
    preferences_ = PreferencesHelper::GetPreferences(options, errCode);
    if (preferences_ == nullptr || errCode != OHOS::NativePreferences::E_OK) {
        LOG_ERROR("GetPreferences failed, path:%{public}s, errCode:%{public}d",
            PREF_FILE_PATH, errCode);
        preferences_ = nullptr;
        return nullptr;
    }

    LOG_INFO("GetPreferences success, path:%{public}s", PREF_FILE_PATH);
    return preferences_;
}

std::string WatermarkManager::BuildWatermarkKey(const std::string &schemaType, int32_t userId) const
{
    return std::string(KEY_PREFIX) + "#" + schemaType + "#" + std::to_string(userId);
}

bool WatermarkManager::FlushLocked()
{
    auto pref = GetPreferencesLocked();
    if (pref == nullptr) {
        LOG_ERROR("FlushLocked failed: preferences is nullptr");
        return false;
    }

    int ret = pref->FlushSync();
    if (ret != OHOS::NativePreferences::E_OK) {
        LOG_ERROR("FlushSync failed, ret:%{public}d", ret);
        return false;
    }
    return true;
}

bool WatermarkManager::LoadWatermark(const std::string &schemaType, int32_t userId, int64_t &cursor)
{
    LOG_DEBUG("Enter LoadWatermark, schemaType:%{public}s, userId:%{public}d",
        schemaType.c_str(), userId);

    std::lock_guard<std::mutex> lock(mutex_);

    auto pref = GetPreferencesLocked();
    if (pref == nullptr) {
        cursor = OHOS::DataIntelligence::ReadOptions::invalidFlag;
        LOG_ERROR("LoadWatermark failed: preferences is nullptr, schemaType:%{public}s, userId:%{public}d",
            schemaType.c_str(), userId);
        return false;
    }

    const std::string key = BuildWatermarkKey(schemaType, userId);
    if (!pref->HasKey(key)) {
        cursor = OHOS::DataIntelligence::ReadOptions::invalidFlag;
        LOG_INFO("LoadWatermark miss, key:%{public}s, cursor:%{public}" PRId64,
            key.c_str(), cursor);
        return false;
    }

    cursor = pref->GetLong(key, OHOS::DataIntelligence::ReadOptions::invalidFlag);
    LOG_INFO("LoadWatermark hit, key:%{public}s, cursor:%{public}" PRId64,
        key.c_str(), cursor);
    return true;
}

bool WatermarkManager::SaveWatermark(const std::string &schemaType, int32_t userId, int64_t cursor)
{
    LOG_DEBUG("Enter SaveWatermark, schemaType:%{public}s, userId:%{public}d, cursor:%{public}" PRId64,
        schemaType.c_str(), userId, cursor);

    std::lock_guard<std::mutex> lock(mutex_);

    auto pref = GetPreferencesLocked();
    if (pref == nullptr) {
        LOG_ERROR("SaveWatermark failed: preferences is nullptr, schemaType:%{public}s, userId:%{public}d",
            schemaType.c_str(), userId);
        return false;
    }

    const std::string key = BuildWatermarkKey(schemaType, userId);
    int ret = pref->PutLong(key, cursor);
    if (ret != OHOS::NativePreferences::E_OK) {
        LOG_ERROR("PutLong failed, key:%{public}s, cursor:%{public}" PRId64 ", ret:%{public}d",
            key.c_str(), cursor, ret);
        return false;
    }

    if (!FlushLocked()) {
        LOG_ERROR("SaveWatermark flush failed, key:%{public}s, cursor:%{public}" PRId64,
            key.c_str(), cursor);
        return false;
    }

    LOG_INFO("SaveWatermark success, key:%{public}s, cursor:%{public}" PRId64,
        key.c_str(), cursor);
    return true;
}

bool WatermarkManager::DeleteWatermark(const std::string &schemaType, int32_t userId)
{
    LOG_DEBUG("Enter DeleteWatermark, schemaType:%{public}s, userId:%{public}d",
        schemaType.c_str(), userId);

    std::lock_guard<std::mutex> lock(mutex_);

    auto pref = GetPreferencesLocked();
    if (pref == nullptr) {
        LOG_ERROR("DeleteWatermark failed: preferences is nullptr, schemaType:%{public}s, userId:%{public}d",
            schemaType.c_str(), userId);
        return false;
    }

    const std::string key = BuildWatermarkKey(schemaType, userId);
    if (!pref->HasKey(key)) {
        LOG_INFO("DeleteWatermark miss, key:%{public}s", key.c_str());
        return true;
    }

    int ret = pref->Delete(key);
    if (ret != OHOS::NativePreferences::E_OK) {
        LOG_ERROR("Delete failed, key:%{public}s, ret:%{public}d", key.c_str(), ret);
        return false;
    }

    if (!FlushLocked()) {
        LOG_ERROR("DeleteWatermark flush failed, key:%{public}s", key.c_str());
        return false;
    }

    LOG_INFO("DeleteWatermark success, key:%{public}s", key.c_str());
    return true;
}

} // namespace OHOS::DataMining