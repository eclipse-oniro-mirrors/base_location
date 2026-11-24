/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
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
 
#ifndef SKIING_SESSION_MANAGER_H
#define SKIING_SESSION_MANAGER_H
 
#include <string>
#include <map>
#include <set>
#include <memory>
#include <vector>
#include <mutex>
#include <algorithm>
 
#include "common_utils.h"
#include "location.h"
#include "ipc_skeleton.h"
#include "i_locator_callback.h"
#include "iservice_registry.h"
#include "event_handler.h"
#include "event_runner.h"
#include "app_identity.h"
#include "event_handler.h"
 
namespace OHOS {
namespace Location {

struct LocationCallback {
    std::string packageName;
    sptr<IRemoteObject> callback;
    
    bool operator<(const LocationCallback& other) const
    {
        if (packageName != other.packageName) return packageName < other.packageName;
        return callback.GetRefPtr() < other.callback.GetRefPtr();
    }
};

struct LocationSession {
    LocationCallback callbackInfo;
    int64_t startTime;
    int64_t endTime;

    bool operator<(const LocationSession& other) const
    {
        if (callbackInfo < other.callbackInfo) return true;
        if (other.callbackInfo < callbackInfo) return false;
        if (startTime != other.startTime) return startTime < other.startTime;
        return endTime < other.endTime;
    }
};

class SkiingSessionHandler : public AppExecFwk::EventHandler {
public:
    explicit SkiingSessionHandler(const std::shared_ptr<AppExecFwk::EventRunner>& runner);
    ~SkiingSessionHandler() override;
private:
};

class SkiingInfoCallback {
public:
    static void OnLastReportTimeUpdated(std::string packageName, int32_t uid, int64_t lastTime);
};

class SkiingCallbackDeathRecipient : public IRemoteObject::DeathRecipient {
public:
    void OnRemoteDied(const wptr<IRemoteObject> &remote) override;
    SkiingCallbackDeathRecipient(std::string bundleName);
    ~SkiingCallbackDeathRecipient() override;
private:
    std::string bundleName_ = "";
};

class SkiingModeLocationSessionManager {
public:
    static SkiingModeLocationSessionManager* GetInstance();

    void StartSkiing(std::string packageName, const sptr<IRemoteObject>& callback);
    void StopSkiing(std::string packageName, const sptr<IRemoteObject>& callback);
    std::vector<std::pair<int64_t, int64_t>> GetAvailableTrajectoryRanges(
        std::string packageName, int32_t uid);
    void UpdateLastTrajectoryTime(std::string packageName, int32_t uid, int64_t lastTime);
    int64_t GetLastTrajectoryTime(std::string packageName, int32_t uid);

    void OnGnssStateChanged(bool state);
    void UpdateSkiingLocation(const std::unique_ptr<Location>& location);
    bool GetSkiingRunningMode();
    void ClearInactiveSessions();

private:
    SkiingModeLocationSessionManager();
    ~SkiingModeLocationSessionManager();
    bool Init();
    void MergeRanges(std::vector<std::pair<int64_t, int64_t>>& ranges);

    std::mutex mutex_;
    std::map<LocationCallback, LocationSession> activeSessions_;
    std::set<LocationSession> completedSessions_;
    
    std::map<int32_t, int32_t> appRequestCounts_;
    int32_t workRecordSize_ = 0;
    bool skiingState_ = false;
    bool gnssState_ = false;
    
    std::map<std::pair<std::string, int32_t>, int64_t> lastReportedTime_;
    std::mutex lastLocationMutex_;
    Location lastSkiLocation_;
    std::shared_ptr<SkiingSessionHandler> skiingSessionHandler_;
};
 
} // namespace Location
} // namespace OHOS
#endif // SKIING_SESSION_MANAGER_H