/*
 * Copyright (C) 2022 Huawei Device Co., Ltd.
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

#ifndef REPORT_MANAGER_H
#define REPORT_MANAGER_H

#include <singleton.h>
#include <string>
#include <time.h>
#include <map>

#include "i_locator_callback.h"
#include "hook_utils.h"
#include "location.h"
#include "request.h"
#include <mutex>

namespace OHOS {
namespace Location {

struct ReportRequestInfo {
    std::shared_ptr<Request> request;
    std::unique_ptr<Location> location;
};

class ReportManager {
public:
    ReportManager();
    ~ReportManager();
    bool ReportRemoteCallback(const sptr<ILocatorCallback>& locatorCallback, int type, int result);
    bool OnReportLocation(const std::unique_ptr<Location>& location, std::string abilityName);
    bool ResultCheck(const std::unique_ptr<Location>& location, const std::shared_ptr<Request>& request);
    void UpdateCacheLocation(const std::unique_ptr<Location>& location, std::string abilityName);
    std::unique_ptr<Location> GetLastLocation();
    std::unique_ptr<Location> GetLastLocationByUserId(int userId);
    std::unique_ptr<Location> GetCacheLocation(std::shared_ptr<Request>& request);
    std::unique_ptr<Location> GetPermittedLocation(const std::shared_ptr<Request>& request,
        const std::unique_ptr<Location>& location);
    void UpdateRandom();
    bool IsRequestFuse(const std::shared_ptr<Request>& request);
    void UpdateLocationByRequest(const uint32_t tokenId, const uint64_t tokenIdEx,
        std::unique_ptr<Location>& location);
    bool IsAppBackground(std::string bundleName, uint32_t tokenId, uint64_t tokenIdEx, pid_t uid, pid_t pid);
    static ReportManager* GetInstance();
    bool IsCacheGnssLocationValid();
    void ReportCachedLocation();

private:
    struct timespec lastUpdateTime_;
    double offsetRandom_;
    std::map<int, std::shared_ptr<Location>> lastLocationsMap_;
    Location cacheGnssLocation_;
    Location cacheNlpLocation_;
    std::mutex lastLocationMutex_;
    std::mutex cacheGnssLocationMutex_;
    std::mutex cacheNlpLocationMutex_;
    std::atomic<int64_t> lastResetRecordTime_;
    std::mutex lastMacsMutex_;
    std::vector<std::string> lastMacs_;
    std::unique_ptr<Location> ApproximatelyLocation(const std::unique_ptr<Location>& location,
        std::string bundleName);
    bool ProcessSkiingRequestForReport(std::shared_ptr<Request>& request,
        std::unique_ptr<std::list<std::shared_ptr<Request>>>& deadRequests,
        const std::unique_ptr<Location>& location, std::string abilityName);
    void CollectReportableRequests(const std::string& abilityName,
        std::list<std::shared_ptr<Request>>& requestList,
        const std::unique_ptr<Location>& location,
        std::list<std::shared_ptr<Request>>& deadRequests,
        std::list<ReportRequestInfo>& needReportRequests);
    void CollectCachedLocationRequests(std::list<std::shared_ptr<Request>>& requestList,
        std::list<std::shared_ptr<Request>>& deadRequests,
        std::list<std::shared_ptr<Request>>& needReportRequests);
    bool ProcessRequestForReport(std::shared_ptr<Request>& request,
        std::list<std::shared_ptr<Request>>& deadRequests,
        const std::unique_ptr<Location>& location, std::string abilityName,
        std::list<ReportRequestInfo>& needReportRequests);
    bool ReportLocationByCallback(std::shared_ptr<Request>& request,
        const std::unique_ptr<Location>& finalLocation);
    void WriteNetWorkReportEvent(std::string abilityName, const std::shared_ptr<Request>& request,
        const std::unique_ptr<Location>& location);
    std::unique_ptr<Location> ExecuteReportProcess(std::shared_ptr<Request>& request,
        std::unique_ptr<Location>& location, std::string abilityName);
    std::unique_ptr<Location> ExecuteLocationProcess(const std::shared_ptr<Request>& request,
        const std::unique_ptr<Location>& location);
    bool SkiReportCheck(int32_t requestSportType, int32_t sourceType);
    void UpdateLastLocation(const std::unique_ptr<Location>& location);
    void LocationReportDelayTimeCheck(const std::unique_ptr<Location>& location,
        const std::shared_ptr<Request>& request);
    void UpdateCacheGnssLocation(Location& location);
    void UpdateCacheNlpLocation(Location& location);
    std::shared_ptr<Location> GetCacheGnssLocation();
    std::shared_ptr<Location> GetCacheNlpLocation();
    bool NeedUpdateTimeStamp(std::unique_ptr<Location>& fuseLocation, const std::shared_ptr<Request>& request);
    bool CheckIfGnssAbnormal(const std::unique_ptr<Location>& location);
    void GetApproximateConfig(ApproximatelyLocationStruct &approximateConfig);
};
} // namespace OHOS
} // namespace Location
#endif // REPORT_MANAGER_H
