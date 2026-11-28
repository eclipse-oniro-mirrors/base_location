/*
 * Copyright (C) 2026 Huawei Device Co., Ltd.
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
 
#include "skiing_mode_location_session_manager.h"
#include "location_log.h"
#include "ipc_skeleton.h"
#include "iservice_registry.h"
#include "common_utils.h"
#include "hook_utils.h"
 
namespace OHOS {
namespace Location {
const int SKIING_VALID_TIME = 2000;
constexpr int64_t INACTIVE_THRESHOLD_MS = 24 * 60 * 60 * 1000; //1day

SkiingSessionHandler::SkiingSessionHandler(
    const std::shared_ptr<AppExecFwk::EventRunner>& runner) : EventHandler(runner)
{}

SkiingSessionHandler::~SkiingSessionHandler() {}

SkiingModeLocationSessionManager::SkiingModeLocationSessionManager()
{
    skiingSessionHandler_ =
        std::make_shared<SkiingSessionHandler>(AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT));
    LBSLOGI(SKIING_SESSION_MANAGER, "Post Delayed Skiing Complete Session Remove Task");
    auto task = [=]() {
        SkiingModeLocationSessionManager::GetInstance()->ClearInactiveSessions();
    };
    skiingSessionHandler_->PostTask(task, INACTIVE_THRESHOLD_MS);
}

SkiingModeLocationSessionManager::~SkiingModeLocationSessionManager()
{}

SkiingModeLocationSessionManager* SkiingModeLocationSessionManager::GetInstance()
{
    static SkiingModeLocationSessionManager data;
    return &data;
}

void SkiingModeLocationSessionManager::OnGnssStateChanged(bool state)
{
    std::unique_lock<std::mutex> lock(mutex_);
    gnssState_ = state;
    if (workRecordSize_ > 0 && !skiingState_ && gnssState_) {
        HookUtils::ExecuteHookWhenStartSkiingMode();
        LBSLOGI(SKIING_SESSION_MANAGER, "StartSkiing success");
        skiingState_ = true;
    }
}
 
void SkiingModeLocationSessionManager::StartSkiing(std::string packageName,
    const sptr<IRemoteObject>& callback)
{
    LBSLOGI(SKIING_SESSION_MANAGER, "StartSkiing packageName=%{public}s",
        packageName.c_str());
    std::unique_lock<std::mutex> lock(mutex_);
    int64_t startTime = CommonUtils::GetCurrentTimeMilSec();
    LocationCallback key;
    key.packageName = packageName;
    key.callback = callback;
    
    LocationSession session;
    session.callbackInfo = key;
    session.startTime = startTime;
    session.endTime = -1;
    
    activeSessions_[key] = session;
    sptr<IRemoteObject::DeathRecipient> death(new (std::nothrow) SkiingCallbackDeathRecipient(packageName));
    callback->AddDeathRecipient(death);

    LBSLOGI(SKIING_SESSION_MANAGER, "StartSkiing Sessions size, %{public}zu, %{public}zu",
        activeSessions_.size(), completedSessions_.size());
    if (!skiingState_ || gnssState_) {
        HookUtils::ExecuteHookWhenStartSkiingMode();
        LBSLOGI(SKIING_SESSION_MANAGER, "StartSkiing done");
        skiingState_ = true;
    }
}
void SkiingModeLocationSessionManager::StopSkiing(std::string packageName,
    const sptr<IRemoteObject>& callback)
{
    LBSLOGI(SKIING_SESSION_MANAGER, "StopSkiing packageName=%{public}s",
        packageName.c_str());
    std::unique_lock<std::mutex> lock(mutex_);
    LocationCallback key;
    key.packageName = packageName;
    key.callback = callback;
    int64_t stopTime = CommonUtils::GetCurrentTimeMilSec();
    
    auto it = activeSessions_.find(key);
    if (it == activeSessions_.end()) {
        LBSLOGE(SKIING_SESSION_MANAGER, "StopSkiing session not found");
        return;
    }
    
    it->second.endTime = stopTime;
    completedSessions_.insert(it->second);
    activeSessions_.erase(it);

    LBSLOGI(SKIING_SESSION_MANAGER, "StopSkiing Sessions size, %{public}zu, %{public}zu",
        activeSessions_.size(), completedSessions_.size());
    if (skiingState_ && (activeSessions_.empty())) {
        HookUtils::ExecuteHookWhenStopSkiingMode();
        LBSLOGI(SKIING_SESSION_MANAGER, "StopSkiing done");
        skiingState_ = false;
    }
}

void SkiingModeLocationSessionManager::UpdateSkiingLocation(const std::unique_ptr<Location>& location)
{
    if (location->GetLocationSourceType() != SKIING_TYPE) {
        return;
    }
    LBSLOGI(SKIING_SESSION_MANAGER, "Update Skiing Location");
    std::lock_guard<std::mutex> lock(lastLocationMutex_);
    lastSkiLocation_ = *location;
}

bool SkiingModeLocationSessionManager::GetSkiingRunningMode()
{
    int64_t currentTime = CommonUtils::GetCurrentTimeMilSec();
    std::lock_guard<std::mutex> lock(lastLocationMutex_);
    int64_t lastSkiTime = lastSkiLocation_.GetTimeStamp();
    if (fabs(currentTime - lastSkiTime) > SKIING_VALID_TIME) {
        LBSLOGI(SKIING_SESSION_MANAGER, "SkiingRunningMode false, currentTime:%{public}s, lastSkiTime:%{public}s",
            std::to_string(currentTime).c_str(), std::to_string(lastSkiTime).c_str());
        return false;
    }
    return true;
}

std::vector<std::pair<int64_t, int64_t>> SkiingModeLocationSessionManager::GetAvailableTrajectoryRanges(
    std::string packageName, int32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    
    LBSLOGI(SKIING_SESSION_MANAGER, "GetAvailableTrajectoryRanges packageName=%{public}s, uid=%{public}d",
        packageName.c_str(), uid);
    
    std::vector<std::pair<int64_t, int64_t>> ranges;
    
    auto lastTimeKey = std::make_pair(packageName, uid);
    int64_t lastReportedTime = -1;
    auto itLast = lastReportedTime_.find(lastTimeKey);
    if (itLast != lastReportedTime_.end()) {
        lastReportedTime = itLast->second;
    }
    LBSLOGI(SKIING_SESSION_MANAGER, "GetAvailableTrajectoryRanges lastReportedTime=%{public}s",
        std::to_string(lastReportedTime).c_str());

    for (const auto& session : completedSessions_) {
        LBSLOGI(SKIING_SESSION_MANAGER, "GetAvailableTrajectoryRanges checking session: pkg=%{public}s, "
            "startTime=%{public}s, endTime=%{public}s", session.callbackInfo.packageName.c_str(),
            std::to_string(session.startTime).c_str(), std::to_string(session.endTime).c_str());
        
        if (session.callbackInfo.packageName == packageName) {
            if (lastReportedTime >= session.endTime) {
                LBSLOGI(SKIING_SESSION_MANAGER, "GetAvailableTrajectoryRanges skipped: lastReportedTime >= endTime");
                continue;
            }
            int64_t start = (lastReportedTime > session.startTime) ? (lastReportedTime + 1) : session.startTime;
            int64_t end = session.endTime;
            LBSLOGI(SKIING_SESSION_MANAGER, "GetAvailableTrajectoryRanges added range: [%{public}s, %{public}s]",
                std::to_string(start).c_str(), std::to_string(end).c_str());
            ranges.emplace_back(start, end);
        }
    }

    for (const auto& [key, session] : activeSessions_) {
        LBSLOGI(SKIING_SESSION_MANAGER, "GetAvailableTrajectoryRanges checking active session: pkg=%{public}s, "
            "startTime=%{public}s",
            session.callbackInfo.packageName.c_str(), std::to_string(session.startTime).c_str());
        
        if (session.callbackInfo.packageName == packageName) {
            int64_t start = (lastReportedTime > session.startTime) ? (lastReportedTime) : session.startTime;
            int64_t end = CommonUtils::GetCurrentTimeMilSec();
            LBSLOGI(SKIING_SESSION_MANAGER,
                "GetAvailableTrajectoryRanges added active range: [%{public}s, %{public}s]",
                std::to_string(start).c_str(), std::to_string(end).c_str());
            ranges.emplace_back(start, end);
        }
    }
    
    MergeRanges(ranges);
    LBSLOGI(SKIING_SESSION_MANAGER, "GetAvailableTrajectoryRanges after merge: count=%{public}zu", ranges.size());
    
    return ranges;
}

void SkiingModeLocationSessionManager::UpdateLastTrajectoryTime(
    std::string packageName, int32_t uid, int64_t lastTime)
{
    if (lastTime == -1) {
        LBSLOGI(SKIING_SESSION_MANAGER, "no need to Update LastTrajectoryTime");
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    auto key = std::make_pair(packageName, uid);
    LBSLOGI(SKIING_SESSION_MANAGER, "%{public}s UpdateLastTrajectoryTime:%{public}s",
        packageName.c_str(), std::to_string(lastTime).c_str());
    lastReportedTime_[key] = lastTime;
}

int64_t SkiingModeLocationSessionManager::GetLastTrajectoryTime(
    std::string packageName, int32_t uid)
{
    auto key = std::make_pair(packageName, uid);
    auto it = lastReportedTime_.find(key);
    if (it != lastReportedTime_.end()) {
        return it->second;
    }
    return -1;
}

void SkiingModeLocationSessionManager::MergeRanges(std::vector<std::pair<int64_t, int64_t>>& ranges)
{
    if (ranges.size() <= 1) {
        return;
    }
    
    for (size_t i = 0; i < ranges.size() - 1; i++) {
        size_t j = i + 1;
        while (j < ranges.size()) {
            if (ranges[j].first > ranges[i].second) {
                j++;
                continue;
            }
            ranges[i].second = std::max(ranges[i].second, ranges[j].second);
            ranges.erase(ranges.begin() + j);
        }
    }
}

void SkiingModeLocationSessionManager::ClearInactiveSessions()
{
    int64_t currentTime = CommonUtils::GetCurrentTimeMilSec();
    std::unique_lock<std::mutex> lock(mutex_);
    
    for (auto it = completedSessions_.begin(); it != completedSessions_.end();) {
        if (currentTime - it->endTime > INACTIVE_THRESHOLD_MS) {
            LBSLOGI(SKIING_SESSION_MANAGER, "ClearInactiveSessions remove inactive session: pkg=%{public}s, "
                "startTime=%{public}s, endTime=%{public}s",
                it->callbackInfo.packageName.c_str(),
                std::to_string(it->startTime).c_str(), std::to_string(it->endTime).c_str());
            it = completedSessions_.erase(it);
        } else {
            ++it;
        }
    }
    if (skiingSessionHandler_ == nullptr) {
        LBSLOGE(SKIING_SESSION_MANAGER, "Null Handler");
        return;
    }
    LBSLOGI(SKIING_SESSION_MANAGER, "Post Delayed Skiing Complete Session Remove Task");
    auto task = [=]() {
        SkiingModeLocationSessionManager::GetInstance()->ClearInactiveSessions();
    };
    skiingSessionHandler_->PostTask(task, INACTIVE_THRESHOLD_MS);
}

void SkiingInfoCallback::OnLastReportTimeUpdated(std::string packageName, int32_t uid, int64_t lastTime)
{
    auto skiManager = SkiingModeLocationSessionManager::GetInstance();
    skiManager->UpdateLastTrajectoryTime(packageName, uid, lastTime);
}

SkiingCallbackDeathRecipient::SkiingCallbackDeathRecipient(
    std::string bundleName)
{
    bundleName_ = bundleName;
}

SkiingCallbackDeathRecipient::~SkiingCallbackDeathRecipient()
{
}

void SkiingCallbackDeathRecipient::OnRemoteDied(const wptr<IRemoteObject> &remote)
{
    sptr<ILocatorCallback> callback = iface_cast<ILocatorCallback>(remote.promote());
    auto SkiingManager = SkiingModeLocationSessionManager::GetInstance();
    if (SkiingManager != nullptr && callback != nullptr) {
        SkiingManager->StopSkiing(bundleName_, callback->AsObject());
        LBSLOGI(LOCATOR, "SkiingManager callback OnRemoteDied bundleName = %{public}s",
            bundleName_.c_str());
    }
}
} // namespace Location
} // namespace OHOS