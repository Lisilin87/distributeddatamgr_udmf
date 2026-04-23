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
#ifndef DATA_MINING_WATERMARK_MANAGER_H
#define DATA_MINING_WATERMARK_MANAGER_H

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>

#include "preferences.h"
#include "preferences_helper.h"
#include "system_data_option.h"

namespace OHOS::DataMining {

class WatermarkManager final {
public:
    static WatermarkManager &GetInstance();

    bool LoadWatermark(const std::string &schemaType, int32_t userId, int64_t &cursor);
    bool SaveWatermark(const std::string &schemaType, int32_t userId, int64_t cursor);
    bool DeleteWatermark(const std::string &schemaType, int32_t userId);

private:
    using Preferences = OHOS::NativePreferences::Preferences;
    using Options = OHOS::NativePreferences::Options;

    WatermarkManager() = default;
    ~WatermarkManager() = default;
    WatermarkManager(const WatermarkManager &) = delete;
    WatermarkManager &operator=(const WatermarkManager &) = delete;

    std::shared_ptr<Preferences> GetPreferencesLocked();
    std::string BuildWatermarkKey(const std::string &schemaType, int32_t userId) const;
    bool FlushLocked();

private:
    static constexpr const char *PREF_FILE_PATH = "/data/service/el1/public/data_mining/data_mining_watermark.xml";
    static constexpr const char *KEY_PREFIX = "watermark";

    std::mutex mutex_;
    std::shared_ptr<Preferences> preferences_;
};

} // namespace OHOS::DataMining

#endif // DATA_MINING_WATERMARK_MANAGER_H