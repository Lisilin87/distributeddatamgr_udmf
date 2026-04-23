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
#ifndef DATA_MINING_LIVE_VIEW_EVENT_STORE_H
#define DATA_MINING_LIVE_VIEW_EVENT_STORE_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "base_data.h"
#include "preferences.h"
#include "preferences_helper.h"

namespace OHOS::DataMining {

class LiveViewEventStore final {
public:
    LiveViewEventStore() = default;
    ~LiveViewEventStore() = default;

    bool SaveRecord(const LiveViewRecord &record);
    bool QueryAfterCursor(int64_t beginCursor, size_t limit, StoredLiveViewQueryResult &result);

private:
    using Preferences = OHOS::NativePreferences::Preferences;
    using Options = OHOS::NativePreferences::Options;

    std::shared_ptr<Preferences> GetPreferencesLocked();
    bool FlushLocked();
    std::string BuildRecordKey(const LiveViewRecord &record) const;
    std::string Serialize(const LiveViewRecord &record) const;
    bool Deserialize(const std::string &value, LiveViewRecord &record) const;
    int64_t GetCursor(const LiveViewRecord &record) const;

private:
    static constexpr const char *PREF_FILE_PATH = "/data/service/el1/public/data_mining/data_mining_live_view.xml";
    static constexpr const char *KEY_PREFIX = "live_view";

    std::mutex mutex_;
    std::shared_ptr<Preferences> preferences_;
};

} // namespace OHOS::DataMining

#endif