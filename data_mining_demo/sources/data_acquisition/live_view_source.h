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
#ifndef DATA_MINING_LIVE_VIEW_SOURCE_H
#define DATA_MINING_LIVE_VIEW_SOURCE_H

#include <condition_variable>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "base_data.h"
#include "live_view_event_store.h"
#include "locator_impl.h"
#include "notification.h"
#include "notification_helper.h"
#include "source.h"
#include <i_locator_callback.h>

namespace OHOS::DataMining {

class LiveViewSource;

class LiveViewNotificationSubscriber final : public Notification::NotificationSubscriber {
public:
    explicit LiveViewNotificationSubscriber(LiveViewSource *owner);
    ~LiveViewNotificationSubscriber() override = default;

    void OnConsumed(const std::shared_ptr<Notification::Notification> &request,
        const std::shared_ptr<Notification::NotificationSortingMap> &sortingMap) override;
    void OnCanceled(const std::shared_ptr<Notification::Notification> &request,
        const std::shared_ptr<Notification::NotificationSortingMap> &sortingMap,
        int32_t deleteReason) override;
    void OnConnected() override;
    void OnDisconnected() override;
    void OnUpdate(const std::shared_ptr<Notification::NotificationSortingMap> &sortingMap) override;
    void OnDied() override;
    void OnDoNotDisturbDateChange(
        const std::shared_ptr<Notification::NotificationDoNotDisturbDate> &date) override;
    void OnEnabledNotificationChanged(
        const std::shared_ptr<Notification::EnabledNotificationCallbackData> &callbackData) override;

    void OnBadgeChanged(
        const std::shared_ptr<Notification::BadgeNumberCallbackData> &badgeData) override {}
    void OnBadgeEnabledChanged(
        const sptr<Notification::EnabledNotificationCallbackData> &callbackData) override {}
    void OnBatchCanceled(const std::vector<std::shared_ptr<Notification::Notification>> &requestList,
        const std::shared_ptr<Notification::NotificationSortingMap> &sortingMap,
        int32_t deleteReason) override {}

private:
    LiveViewSource *owner_ = nullptr;
};

class LiveViewLocatorCallback final : public IRemoteStub<Location::ILocatorCallback> {
public:
    LiveViewLocatorCallback() = default;
    ~LiveViewLocatorCallback() override = default;

    void OnLocationReport(const std::unique_ptr<Location::Location> &location) override;
    void OnLocatingStatusChange(const int status) override;
    void OnErrorReport(const int errorCode) override;

    bool Wait(int32_t timeoutMs, double &latitude, double &longitude);

private:
    void Finish(bool hasLocation, double latitude, double longitude);
    bool IsSuccessStatus(int status) const;

private:
    std::mutex mutex_;
    std::condition_variable cv_;
    bool done_ = false;
    bool hasLocation_ = false;
    double latitude_ = 0.0;
    double longitude_ = 0.0;
};

class LiveViewSource final : public Source {
public:
    LiveViewSource();
    ~LiveViewSource() override = default;

    std::string GetName() const override;
    int32_t OnInitialize() override;
    int32_t Trigger(std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier) override;
    int32_t Subscribe(const std::string &topic, std::shared_ptr<Context> context,
        std::shared_ptr<AsyncNotifier> notifier) override;
    int32_t Unsubscribe(const std::string &topic, std::shared_ptr<Context> context) override;
    int32_t OnStop() override;

    void HandleConsumed(const std::shared_ptr<Notification::Notification> &request);
    void HandleCanceled(const std::shared_ptr<Notification::Notification> &request, int32_t deleteReason);

private:
    bool IsTargetApp(const std::string &bundleName) const;
    bool ConvertNotificationToEvent(
        const std::shared_ptr<Notification::Notification> &request, LiveViewEvent &event) const;
    std::string BuildRecordKey(const std::string &bundleName, int32_t notificationId) const;
    int64_t GetNowMs() const;

    void HandleLiveViewStart(const LiveViewEvent &event);
    void HandleLiveViewEnd(const LiveViewEvent &event, int32_t deleteReason);

    bool TryGetCachedLocation(double &latitude, double &longitude) const;
    bool TryGetFreshLocation(double &latitude, double &longitude) const;
    void FillLocation(double &latitude, double &longitude) const;

private:
    std::mutex mutex_;
    std::map<std::string, LiveViewRecord> activeRecords_;
    std::set<std::string> targetBundles_;

    std::shared_ptr<LiveViewNotificationSubscriber> subscriber_;
    std::shared_ptr<LiveViewEventStore> store_;

    bool initialized_ = false;
    bool subscribed_ = false;
};

} // namespace OHOS::DataMining

#endif // DATA_MINING_LIVE_VIEW_SOURCE_H