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
#define LOG_TAG "LiveViewSource"

#include "live_view_source.h"

#include <chrono>
#include <cinttypes>
#include <new>

#include "logger.h"
#include "plugin_export.h"

namespace OHOS::DataMining {
namespace {
constexpr int32_t E_OK_CODE = 0;
constexpr int32_t E_ERR_CODE = -1;
constexpr int64_t LOCATION_EXPIRE_MS = 8 * 60 * 60 * 1000;
constexpr int32_t LOCATION_TIMEOUT_MS = 2000;
constexpr double MAX_VALID_ACCURACY_METERS = 100.0;
constexpr double INVALID_LATITUDE = 0.0;
constexpr double INVALID_LONGITUDE = 0.0;
constexpr int32_t LOCATING_STATUS_STOPPED = 0;
constexpr int32_t LOCATING_STATUS_ERROR = 1;
constexpr int32_t LOCATING_STATUS_SUCCESS = 2;
} // namespace

LiveViewNotificationSubscriber::LiveViewNotificationSubscriber(LiveViewSource *owner)
    : owner_(owner)
{
}

void LiveViewNotificationSubscriber::OnConsumed(
    const std::shared_ptr<Notification::Notification> &request,
    const std::shared_ptr<Notification::NotificationSortingMap> &sortingMap)
{
    (void)sortingMap;
    if (owner_ != nullptr) {
        owner_->HandleConsumed(request);
    }
}

void LiveViewNotificationSubscriber::OnCanceled(
    const std::shared_ptr<Notification::Notification> &request,
    const std::shared_ptr<Notification::NotificationSortingMap> &sortingMap,
    int32_t deleteReason)
{
    (void)sortingMap;
    if (owner_ != nullptr) {
        owner_->HandleCanceled(request, deleteReason);
    }
}

void LiveViewNotificationSubscriber::OnConnected()
{
    LOG_INFO("notification subscriber connected");
}

void LiveViewNotificationSubscriber::OnDisconnected()
{
    LOG_WARN("notification subscriber disconnected");
}

void LiveViewNotificationSubscriber::OnUpdate(
    const std::shared_ptr<Notification::NotificationSortingMap> &sortingMap)
{
    (void)sortingMap;
}

void LiveViewNotificationSubscriber::OnDied()
{
    LOG_ERROR("notification subscriber died");
}

void LiveViewNotificationSubscriber::OnDoNotDisturbDateChange(
    const std::shared_ptr<Notification::NotificationDoNotDisturbDate> &date)
{
    (void)date;
}

void LiveViewNotificationSubscriber::OnEnabledNotificationChanged(
    const std::shared_ptr<Notification::EnabledNotificationCallbackData> &callbackData)
{
    (void)callbackData;
}

void LiveViewLocatorCallback::Finish(bool hasLocation, double latitude, double longitude)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (done_) {
        return;
    }

    done_ = true;
    hasLocation_ = hasLocation;
    if (hasLocation_) {
        latitude_ = latitude;
        longitude_ = longitude;
    }
    cv_.notify_all();
}

bool LiveViewLocatorCallback::IsSuccessStatus(int status) const
{
    return status == LOCATING_STATUS_SUCCESS;
}

void LiveViewLocatorCallback::OnLocationReport(const std::unique_ptr<Location::Location> &location)
{
    if (location == nullptr) {
        LOG_WARN("OnLocationReport received null location");
        Finish(false, INVALID_LATITUDE, INVALID_LONGITUDE);
        return;
    }

    const double latitude = location->GetLatitude();
    const double longitude = location->GetLongitude();
    Finish(true, latitude, longitude);
}

void LiveViewLocatorCallback::OnLocatingStatusChange(const int status)
{
    LOG_DEBUG("locating status changed, status:%{public}d", status);

    if (IsSuccessStatus(status)) {
        LOG_INFO("locating success status received");
        return;
    }

    if (status == LOCATING_STATUS_STOPPED || status == LOCATING_STATUS_ERROR) {
        LOG_WARN("locating finished without valid location, status:%{public}d", status);
        Finish(false, INVALID_LATITUDE, INVALID_LONGITUDE);
        return;
    }
}

void LiveViewLocatorCallback::OnErrorReport(const int errorCode)
{
    LOG_WARN("location error reported, errorCode:%{public}d", errorCode);
    Finish(false, INVALID_LATITUDE, INVALID_LONGITUDE);
}

bool LiveViewLocatorCallback::Wait(int32_t timeoutMs, double &latitude, double &longitude)
{
    std::unique_lock<std::mutex> lock(mutex_);
    const bool finished = cv_.wait_for(lock, std::chrono::milliseconds(timeoutMs), [this]() {
        return done_;
    });
    if (!finished) {
        LOG_WARN("wait fresh location timeout, timeoutMs:%{public}d", timeoutMs);
        return false;
    }

    if (!hasLocation_) {
        LOG_WARN("fresh location finished but no valid location received");
        return false;
    }

    latitude = latitude_;
    longitude = longitude_;
    return true;
}

LiveViewSource::LiveViewSource()
{
    targetBundles_ = {
        "com.sdu.didi.hmos.psnger",
        "com.amap.hmapp",
        "com.baidu.hmmap"
    };
}

std::string LiveViewSource::GetName() const
{
    return "LiveViewSource";
}

int32_t LiveViewSource::OnInitialize()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (initialized_) {
        return E_OK_CODE;
    }

    subscriber_ = std::make_shared<LiveViewNotificationSubscriber>(this);
    store_ = std::make_shared<LiveViewEventStore>();

    initialized_ = true;
    subscribed_ = false;
    return E_OK_CODE;
}

int32_t LiveViewSource::Trigger(std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier)
{
    (void)context;
    (void)notifier;
    LOG_WARN("LiveViewSource does not support trigger mode");
    return E_ERR_CODE;
}

int32_t LiveViewSource::Subscribe(const std::string &topic,
    std::shared_ptr<Context> context, std::shared_ptr<AsyncNotifier> notifier)
{
    (void)topic;
    (void)context;
    (void)notifier;

    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_ || subscriber_ == nullptr) {
        LOG_ERROR("Subscribe failed: source not initialized");
        return E_ERR_CODE;
    }
    if (subscribed_) {
        return E_OK_CODE;
    }

    int32_t ret = Notification::NotificationHelper::SubscribeNotification(subscriber_);
    if (ret != E_OK_CODE) {
        LOG_ERROR("SubscribeNotification failed, ret:%{public}d", ret);
        return ret;
    }

    subscribed_ = true;
    LOG_INFO("LiveViewSource subscribe success");
    return E_OK_CODE;
}

int32_t LiveViewSource::Unsubscribe(const std::string &topic, std::shared_ptr<Context> context)
{
    (void)topic;
    (void)context;

    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_ || !subscribed_ || subscriber_ == nullptr) {
        return E_OK_CODE;
    }

    int32_t ret = Notification::NotificationHelper::UnSubscribeNotification(subscriber_);
    if (ret != E_OK_CODE) {
        LOG_ERROR("UnSubscribeNotification failed, ret:%{public}d", ret);
        return ret;
    }

    subscribed_ = false;
    activeRecords_.clear();
    LOG_INFO("LiveViewSource unsubscribe success");
    return E_OK_CODE;
}

int32_t LiveViewSource::OnStop()
{
    return Unsubscribe("", nullptr);
}

void LiveViewSource::HandleConsumed(const std::shared_ptr<Notification::Notification> &request)
{
    LiveViewEvent event;
    if (!ConvertNotificationToEvent(request, event)) {
        return;
    }
    HandleLiveViewStart(event);
}

void LiveViewSource::HandleCanceled(
    const std::shared_ptr<Notification::Notification> &request, int32_t deleteReason)
{
    LiveViewEvent event;
    if (!ConvertNotificationToEvent(request, event)) {
        return;
    }
    HandleLiveViewEnd(event, deleteReason);
}

void LiveViewSource::HandleLiveViewStart(const LiveViewEvent &event)
{
    if (!event.isLiveView || !IsTargetApp(event.bundleName)) {
        return;
    }

    LiveViewRecord record;
    record.bundleName = event.bundleName;
    record.notificationId = event.notificationId;
    record.key = BuildRecordKey(event.bundleName, event.notificationId);
    record.startTimestamp = GetNowMs();
    FillLocation(record.startLatitude, record.startLongitude);

    std::lock_guard<std::mutex> lock(mutex_);
    if (!subscribed_) {
        return;
    }
    if (activeRecords_.find(record.key) != activeRecords_.end()) {
        return;
    }

    activeRecords_.emplace(record.key, record);
    LOG_INFO("live view start, key:%{public}s", record.key.c_str());
}

void LiveViewSource::HandleLiveViewEnd(const LiveViewEvent &event, int32_t deleteReason)
{
    if (!event.isLiveView || !IsTargetApp(event.bundleName)) {
        return;
    }

    LiveViewRecord finished;
    const std::string key = BuildRecordKey(event.bundleName, event.notificationId);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!subscribed_) {
            return;
        }

        auto it = activeRecords_.find(key);
        if (it == activeRecords_.end()) {
            LOG_WARN("live view end without start, key:%{public}s", key.c_str());
            return;
        }

        finished = it->second;
        activeRecords_.erase(it);
    }

    finished.endTimestamp = GetNowMs();
    finished.cursor = finished.endTimestamp;
    finished.deleteReason = deleteReason;
    FillLocation(finished.endLatitude, finished.endLongitude);

    if (store_ == nullptr) {
        LOG_ERROR("store is null, key:%{public}s", key.c_str());
        return;
    }
    if (!store_->SaveRecord(finished)) {
        LOG_ERROR("SaveRecord failed, key:%{public}s", key.c_str());
        return;
    }

    LOG_INFO("live view saved, key:%{public}s, cursor:%{public}" PRId64,
        finished.key.c_str(), finished.cursor);
}

bool LiveViewSource::IsTargetApp(const std::string &bundleName) const
{
    return targetBundles_.find(bundleName) != targetBundles_.end();
}

bool LiveViewSource::ConvertNotificationToEvent(
    const std::shared_ptr<Notification::Notification> &request, LiveViewEvent &event) const
{
    if (request == nullptr) {
        LOG_WARN("notification request is null");
        return false;
    }

    event.bundleName = request->GetBundleName();
    event.notificationId = request->GetNotificationRequest().GetNotificationId();
    event.isLiveView = request->GetNotificationRequest().GetNotificationType() ==
        Notification::NotificationContent::Type::LIVE_VIEW;

    auto content = request->GetNotificationRequest().GetContent();
    event.content = (content != nullptr) ? content->Dump() : "";
    return true;
}

std::string LiveViewSource::BuildRecordKey(const std::string &bundleName, int32_t notificationId) const
{
    return bundleName + "#" + std::to_string(notificationId);
}

int64_t LiveViewSource::GetNowMs() const
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

bool LiveViewSource::TryGetCachedLocation(double &latitude, double &longitude) const
{
    latitude = 0.0;
    longitude = 0.0;

    auto locator = Location::LocatorImpl::GetInstance();
    if (locator == nullptr) {
        return false;
    }

    std::unique_ptr<Location::Location> location = nullptr;
    int32_t ret = locator->GetCachedLocationV9(location);
    if (ret != Location::LocationErrCode::ERRCODE_SUCCESS || location == nullptr) {
        return false;
    }

    const int64_t nowMs = GetNowMs();

    double accuracy = location->GetAccuracy();
    if (accuracy <= 0.0 || accuracy > MAX_VALID_ACCURACY_METERS) {
        return false;
    }

    if (nowMs - location->GetTimeStamp() > LOCATION_EXPIRE_MS) {
        return false;
    }

    latitude = location->GetLatitude();
    longitude = location->GetLongitude();
    return true;
}

bool LiveViewSource::TryGetFreshLocation(double &latitude, double &longitude) const
{
    latitude = 0.0;
    longitude = 0.0;

    auto requestConfig = std::make_unique<Location::RequestConfig>();
    if (requestConfig == nullptr) {
        return false;
    }

    requestConfig->SetIsNeedLocation(true);
    requestConfig->SetIsNeedPoi(false);
    requestConfig->SetScenario(Location::LOCATION_SCENE_DAILY_LIFE_SERVICE);
    requestConfig->SetTimeInterval(0);
    requestConfig->SetDistanceInterval(0);
    requestConfig->SetMaxAccuracy(100.0);
    requestConfig->SetFixNumber(1);
    requestConfig->SetTimeOut(LOCATION_TIMEOUT_MS);

    sptr<LiveViewLocatorCallback> callbackPtr =
        sptr<LiveViewLocatorCallback>(new (std::nothrow) LiveViewLocatorCallback());
    if (callbackPtr == nullptr) {
        return false;
    }

    sptr<Location::ILocatorCallback> callback = callbackPtr;
    int32_t ret = Location::LocatorImpl::GetInstance()->StartLocatingV9(requestConfig, callback);
    if (ret != Location::LocationErrCode::ERRCODE_SUCCESS) {
        return false;
    }

    return callbackPtr->Wait(LOCATION_TIMEOUT_MS, latitude, longitude);
}

void LiveViewSource::FillLocation(double &latitude, double &longitude) const
{
    if (TryGetCachedLocation(latitude, longitude)) {
        return;
    }
    if (TryGetFreshLocation(latitude, longitude)) {
        return;
    }
    latitude = 0.0;
    longitude = 0.0;
}

std::shared_ptr<PluginModule> BuildLiveViewSourceModule()
{
    auto module = std::make_shared<PluginModule>();
    module->moduleName = "libliveview_subscribe_source_plugin.z.so";
    module->AddSource("liveview_subscribe_source", []() {
        return std::make_shared<LiveViewSource>();
    });
    return module;
}

} // namespace OHOS::DataMining

DATA_MINING_REGISTER_MODULE(OHOS::DataMining::BuildLiveViewSourceModule)