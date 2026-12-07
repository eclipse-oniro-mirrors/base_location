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

#include "request_manager.h"

#include "privacy_kit.h"
#include "privacy_error.h"

#include "common_utils.h"
#include "bundle_mgr_helper.h"
#include "constant_definition.h"
#ifdef FEATURE_GNSS_SUPPORT
#include "gnss_ability_proxy.h"
#endif
#include "fusion_controller.h"
#include "location_log.h"
#include "location_sa_load_manager.h"
#include "locator_ability.h"
#include "locator_background_proxy.h"
#include "locator_event_manager.h"
#ifdef FEATURE_NETWORK_SUPPORT
#include "network_ability_proxy.h"
#endif
#ifdef FEATURE_PASSIVE_SUPPORT
#include "passive_ability_proxy.h"
#endif
#include "request_config.h"
#include "location_log_event_ids.h"
#include "common_hisysevent.h"
#include "hook_utils.h"
#include "permission_manager.h"
#ifdef DEVICE_STANDBY_ENABLE
#include "standby_service_client.h"
#endif

#ifdef RES_SCHED_SUPPROT
#include "res_type.h"
#include "res_sched_client.h"
#endif

#undef LOG_DOMAIN
#undef LOG_TAG
#define LOG_DOMAIN 0xD002300  // 标识业务领域，范围0xD000000~0xD0FFFFF
#define LOG_TAG "Locator"

#include "location_account_manager.h"
#include "location_data_rdb_manager.h"
#include "skiing_mode_location_session_manager.h"
#include "app_background_status_manager.h"

namespace OHOS {
namespace Location {
const int MAX_LOCATION_ERROR_CALLBACK_NUM = 1000;
const int HANDLE_GNSS_REQUEST_DELAY = 2;
const uint32_t REQUEST_DEFAULT_TIMEOUT_SECOUND = 5 * 60;
const int INVALID_REQUESTS_SIZE = 20;
constexpr int32_t APPLY_GNSS_REQUEST_DELAY_TIME = 2;

RequestManager* RequestManager::GetInstance()
{
    static RequestManager data;
    return &data;
}

RequestManager::RequestManager()
{
    isDeviceIdleMode_.store(false);
    isDeviceStillState_.store(false);
    activeRequestNum_.store(0);
    {
        std::unique_lock<ffrt::mutex> lock(requestsMutex_);
        requests_ = std::make_shared<std::map<std::string, std::list<std::shared_ptr<Request>>>>();
    }
    {
        std::unique_lock<ffrt::mutex> lock(receiversMutex_);
        receivers_ = std::make_shared<std::map<sptr<IRemoteObject>, std::list<std::shared_ptr<Request>>>>();
    }
    InitRequestManagerMap();
    auto locatorDftManager = LocatorDftManager::GetInstance();
    if (locatorDftManager != nullptr) {
        locatorDftManager->Init();
    }
}

RequestManager::~RequestManager()
{
}

bool RequestManager::InitSystemListeners()
{
    LBSLOGI(REQUEST_MANAGER, "Init system listeners.");
    return true;
}

bool RequestManager::UpdateUsingPermission(std::shared_ptr<Request> request, const bool isStart)
{
    std::unique_lock<ffrt::mutex> lock(permissionRecordMutex_, std::defer_lock);
    lock.lock();
    if (request == nullptr) {
        LBSLOGE(REQUEST_MANAGER, "request is null");
        lock.unlock();
        return false;
    }
    bool ret = UpdateUsingApproximatelyPermission(request, isStart);
    lock.unlock();
    return ret;
}

bool RequestManager::UpdateUsingApproximatelyPermission(std::shared_ptr<Request> request, const bool isStart)
{
    auto locatorAbility = LocatorAbility::GetInstance();
    uint32_t callingTokenId = request->GetTokenId();
    int ret;
    if (isStart && !request->GetApproximatelyPermState()) {
        IncreaseWorkingPidsCount(request->GetPid());
        bool isNeedStart = IsNeedStartUsingPermission(request->GetPid());
        if (isNeedStart) {
            ret = PrivacyKit::StartUsingPermission(callingTokenId, ACCESS_APPROXIMATELY_LOCATION, request->GetPid());
            if (ret != ERRCODE_SUCCESS && ret != Security::AccessToken::ERR_PERMISSION_ALREADY_START_USING &&
                locatorAbility->IsHapCaller(request->GetTokenId())) {
                DecreaseWorkingPidsCount(request->GetPid());
                LBSLOGE(REQUEST_MANAGER, "StartUsingPermission failed ret=%{public}d", ret);
                return false;
            }
        }
        request->SetApproximatelyPermState(true);
        ret = locatorAbility->UpdatePermissionUsedRecord(request->GetTokenId(),
            ACCESS_APPROXIMATELY_LOCATION, request->GetPermUsedType(), 1, 0);
        if (ret != ERRCODE_SUCCESS && locatorAbility->IsHapCaller(callingTokenId)) {
            LBSLOGE(REQUEST_MANAGER, "UpdatePermissionUsedRecord failed ret=%{public}d", ret);
            return false;
        }
    } else if (!isStart && request->GetApproximatelyPermState()) {
        DecreaseWorkingPidsCount(request->GetPid());
        bool isNeedStop = IsNeedStopUsingPermission(request->GetPid());
        if (isNeedStop) {
            ret = PrivacyKit::StopUsingPermission(callingTokenId, ACCESS_APPROXIMATELY_LOCATION, request->GetPid());
            if (ret != ERRCODE_SUCCESS && locatorAbility->IsHapCaller(callingTokenId)) {
                LBSLOGE(REQUEST_MANAGER, "StopUsingPermission failed ret=%{public}d", ret);
                return false;
            }
        }
        request->SetApproximatelyPermState(false);
    }
    return true;
}

void RequestManager::IncreaseWorkingPidsCount(const pid_t pid)
{
    std::unique_lock<ffrt::mutex> uniquelock(workingPidsCountMutex_);
    if (workingPidsCountMap_.count(pid) > 0) {
        workingPidsCountMap_[pid] = workingPidsCountMap_[pid] + 1;
    } else {
        workingPidsCountMap_.insert(std::make_pair(pid, 1));
    }
}

void RequestManager::DecreaseWorkingPidsCount(const pid_t pid)
{
    std::unique_lock<ffrt::mutex> uniquelock(workingPidsCountMutex_);
    if (workingPidsCountMap_.count(pid) > 0) {
        workingPidsCountMap_[pid] = workingPidsCountMap_[pid] - 1;
        if (workingPidsCountMap_[pid] < 0) {
            LBSLOGE(REQUEST_MANAGER, "working pid less 0, pid=%{public}d", pid);
        }
    }
}

bool RequestManager::IsNeedStartUsingPermission(const pid_t pid)
{
    std::unique_lock<ffrt::mutex> uniquelock(workingPidsCountMutex_);
    if (workingPidsCountMap_.count(pid) <= 0) {
        return false;
    }
    if (workingPidsCountMap_[pid] == 1) {
        return true;
    }
    return false;
}

bool RequestManager::IsNeedStopUsingPermission(const pid_t pid)
{
    std::unique_lock<ffrt::mutex> uniquelock(workingPidsCountMutex_);
    if (workingPidsCountMap_.count(pid) <= 0) {
        return false;
    }
    if (workingPidsCountMap_[pid] <= 0) {
        workingPidsCountMap_.erase(pid);
        return true;
    }
    return false;
}

void RequestManager::HandleStartLocating(std::shared_ptr<Request> request)
{
    auto locatorAbility = LocatorAbility::GetInstance();
    auto locatorDftManager = LocatorDftManager::GetInstance();
    // restore request to all request list
    bool isNewRequest = RestorRequest(request);
    // update request map
    if (isNewRequest) {
        locatorAbility->RegisterPermissionCallback(request->GetTokenId(),
            {ACCESS_APPROXIMATELY_LOCATION, ACCESS_LOCATION, ACCESS_BACKGROUND_LOCATION});
        UpdateRequestRecord(request, true);
        locatorDftManager->LocationSessionStart(request);
    }
    // process location request
    HandleRequest();
}

bool RequestManager::RestorRequest(std::shared_ptr<Request> newRequest)
{
    std::unique_lock<ffrt::mutex> lock(receiversMutex_);

    if (receivers_ == nullptr) {
        LBSLOGE(REQUEST_MANAGER, "receivers is empty");
        return false;
    }
    if (newRequest == nullptr) {
        LBSLOGE(REQUEST_MANAGER, "newRequest is empty");
        return false;
    }
    newRequest->SetRequesting(true);
    sptr<IRemoteObject> newCallback = newRequest->GetLocatorCallBack()->AsObject();

    bool isChinaVersion = CommonUtils::IsChinaVersion();
    if (isChinaVersion) {
        HILOG_COMM_INFO("[Request_Manager] add request:%{public}s", newRequest->ToString().c_str());
    } else {
        LBSLOGI(REQUEST_MANAGER, "add request:%{public}s", newRequest->ToString().c_str());
    }
    // if callback and request config type is same, take new request configuration over the old one in request list
    // otherwise, add restore the new request in the list.
    auto iterator = receivers_->find(newCallback);
    if (iterator == receivers_->end()) {
        std::list<std::shared_ptr<Request>> requestList;
        requestList.push_back(newRequest);
        receivers_->insert(make_pair(newCallback, requestList));
        LBSLOGD(REQUEST_MANAGER, "add new receiver with new callback");
        return true;
    }

    sptr<RequestConfig> newConfig = newRequest->GetRequestConfig();
    auto requestWithSameCallback = &(iterator->second);
    for (auto iter = requestWithSameCallback->begin(); iter != requestWithSameCallback->end(); ++iter) {
        auto request = *iter;
        if (request == nullptr) {
            continue;
        }
        auto requestConfig = request->GetRequestConfig();
        if (requestConfig == nullptr || newConfig == nullptr) {
            continue;
        }
        if (newConfig->IsSame(*requestConfig)) {
            request->SetRequestConfig(*newConfig);
            LBSLOGI(REQUEST_MANAGER, "find same type request, update request configuration");
            return false;
        }
    }
    requestWithSameCallback->push_back(newRequest);
    LBSLOGD(REQUEST_MANAGER, "add new receiver with old callback");
    return true;
}

void RequestManager::UpdateRequestRecord(std::shared_ptr<Request> request, bool shouldInsert)
{
    std::shared_ptr<std::list<std::string>> proxys = std::make_shared<std::list<std::string>>();
    request->GetProxyName(proxys);
    if (proxys->empty()) {
        LBSLOGE(REQUEST_MANAGER, "can not get proxy name according to request configuration");
        return;
    }

    for (std::list<std::string>::iterator iter = proxys->begin(); iter != proxys->end(); ++iter) {
        std::string abilityName = *iter;
        UpdateRequestRecord(request, abilityName, shouldInsert);
    }
}

void RequestManager::UpdateRequestRecord(std::shared_ptr<Request> request, std::string abilityName, bool shouldInsert)
{
    bool changed = false;
    {
        std::unique_lock<ffrt::mutex> lock(requestsMutex_);
        if (requests_ == nullptr) {
            LBSLOGE(REQUEST_MANAGER, "requests map is empty");
            return;
        }
        auto mapIter = requests_->find(abilityName);
        if (mapIter == requests_->end()) {
            LBSLOGE(REQUEST_MANAGER, "can not find %{public}s ability request list.", abilityName.c_str());
            return;
        }

        auto list = &(mapIter->second);
        LBSLOGD(REQUEST_MANAGER, "%{public}s ability current request size %{public}s",
            abilityName.c_str(), std::to_string(list->size()).c_str());
        if (shouldInsert) {
            list->push_back(request);
            HandleChrEvent(*list);
            UpdateRunningUids(request, abilityName, true);
            changed = true;
        } else {
            for (auto iter = list->begin(); iter != list->end();) {
                auto findRequest = *iter;
                if (findRequest == nullptr) {
                    ++iter;
                } else if (request == findRequest) {
                    iter = list->erase(iter);
                    UpdateRunningUids(findRequest, abilityName, false);
                    changed = true;
                    LBSLOGD(REQUEST_MANAGER, "find request");
                } else {
                    ++iter;
                }
            }
        }
        LBSLOGD(REQUEST_MANAGER, "%{public}s ability request size %{public}s",
            abilityName.c_str(), std::to_string(list->size()).c_str());
    }
    if (changed) {
        ProcessRequestsForUpdateRecord(request, abilityName, shouldInsert);
    }
}

void RequestManager::ProcessRequestsForUpdateRecord(std::shared_ptr<Request> request, const std::string& abilityName,
    bool shouldInsert)
{
    if (abilityName == GNSS_ABILITY || abilityName == NETWORK_ABILITY) {
        if (shouldInsert) {
            activeRequestNum_++;
        } else {
            activeRequestNum_--;
        }
    }
    if (abilityName == NETWORK_ABILITY) {
        if (shouldInsert) {
            AddToPerformLocatingAppList(request);
        } else {
            RemoveFromPerformLocatingAppList(request);
        }
    }
}

void RequestManager::HandleGnssRequestHaEvent()
{
    HookUtils::ExecuteHookWhenHandleRequest();
}

void RequestManager::HandleChrEvent(std::list<std::shared_ptr<Request>> requests)
{
    if (requests.size() > LBS_REQUEST_MAX_SIZE) {
        std::vector<std::string> names;
        std::vector<std::string> values;
        int index = 0;
        for (auto it = requests.begin(); it != requests.end(); ++it, ++index) {
            auto request = *it;
            if (request == nullptr) {
                continue;
            }
            names.push_back(std::to_string(index));
            std::string packageName = request->GetPackageName();
            values.push_back(packageName);
        }
        WriteLocationInnerEvent(LBS_REQUEST_TOO_MUCH, names, values);
    }
}

void RequestManager::HandleStopLocating(sptr<ILocatorCallback> callback)
{
    if (callback == nullptr) {
        LBSLOGE(REQUEST_MANAGER, "stop locating but callback is null");
        return;
    }
    auto locatorAbility = LocatorAbility::GetInstance();
    sptr<IRemoteObject> deadCallback = callback->AsObject();
    auto deadRequests = std::make_shared<std::list<std::shared_ptr<Request>>>();
    bool found = AccessReceivers(deadCallback,
        [&](std::list<std::shared_ptr<Request>>& requestList) {
            CollectDeadRequests(deadCallback, requestList, deadRequests);
        });
    if (!found) {
        LBSLOGE(REQUEST_MANAGER, "this callback has no record in receiver map");
        return;
    }
    if (deadRequests->size() == 0) {
        return;
    }
    RemoveReceivers(deadCallback);
    DeleteRequestRecord(deadRequests);
    for (auto iter = deadRequests->begin(); iter != deadRequests->end(); ++iter) {
        auto request = *iter;
        if (request != nullptr) {
            locatorAbility->UnregisterPermissionCallback(request->GetTokenId());
        }
    }
    deadRequests->clear();
    HandleRequest();
}

bool RequestManager::IsTokenStillRequesting(const uint32_t tokenId)
{
    std::unique_lock<ffrt::mutex> lock(receiversMutex_);
    if (receivers_ == nullptr) {
        return false;
    }
    for (auto iter = receivers_->begin(); iter != receivers_->end(); ++iter) {
        for (auto requestIter = iter->second.begin(); requestIter != iter->second.end(); ++requestIter) {
            auto request = *requestIter;
            if (request != nullptr && request->GetTokenId() == tokenId) {
                return true;
            }
        }
    }
    return false;
}

void RequestManager::CollectDeadRequests(const sptr<IRemoteObject>& deadCallback,
    std::list<std::shared_ptr<Request>>& requestList,
    std::shared_ptr<std::list<std::shared_ptr<Request>>>& deadRequests)
{
    bool isChinaVersion = CommonUtils::IsChinaVersion();
    for (auto iter = requestList.begin(); iter != requestList.end(); ++iter) {
        auto request = *iter;
        if (request == nullptr) {
            continue;
        }
        deadRequests->push_back(request);
        HookUtils::ExecuteHookWhenStopLocation(request);
        request->ClearAllCategoryCounts();
        if (isChinaVersion) {
            HILOG_COMM_INFO("[Request_Manager] remove request:%{public}s", request->ToString().c_str());
        } else {
            LBSLOGI(REQUEST_MANAGER, "remove request:%{public}s", request->ToString().c_str());
        }
    }
}

void RequestManager::DeleteRequestRecord(std::shared_ptr<std::list<std::shared_ptr<Request>>> requests)
{
    for (auto iter = requests->begin(); iter != requests->end(); ++iter) {
        auto request = *iter;
        UpdateRequestRecord(request, false);
        UpdateUsingPermission(request, false);
        if (request->GetLocatorCallBack() != nullptr && request->GetLocatorCallbackRecipient() != nullptr) {
            request->GetLocatorCallBack()->AsObject()->RemoveDeathRecipient(request->GetLocatorCallbackRecipient());
        }
        auto locatorBackgroundProxy = LocatorBackgroundProxy::GetInstance();
        locatorBackgroundProxy->OnDeleteRequestRecord(request);
    }
}

void RequestManager::HandleRequest()
{
    bool hasRequests = false;
    ForEachRequests(
        [&](const std::string& abilityName, std::list<std::shared_ptr<Request>>& requestList) {
            hasRequests = true;
            HandleRequest(abilityName, requestList);
        });
    if (!hasRequests) {
        LBSLOGE(REQUEST_MANAGER, "requests map is empty");
    }
}

void RequestManager::HandleRequest(std::string abilityName, std::list<std::shared_ptr<Request>> list)
{
    // generate work record, and calculate interval
    std::shared_ptr<WorkRecord> workRecord = std::make_shared<WorkRecord>();
    for (auto iter = list.begin(); iter != list.end(); iter++) {
        auto request = *iter;
        if (!AddRequestToWorkRecord(abilityName, request, workRecord)) {
            WriteLocationInnerEvent(REMOVE_REQUEST, {"PackageName", request->GetPackageName(),
                    "abilityName", abilityName, "requestAddress", request->GetUuid()});
            UpdateUsingPermission(request, false);
            continue;
        }
        if (!ActiveLocatingStrategies(request)) {
            continue;
        }
        LBSLOGD(REQUEST_MANAGER, "add pid:%{public}d uid:%{public}d %{public}s", request->GetPid(), request->GetUid(),
            request->GetPackageName().c_str());
    }
    LBSLOGD(REQUEST_MANAGER, "detect %{public}s ability requests(size:%{public}s) work record:%{public}s",
        abilityName.c_str(), std::to_string(list.size()).c_str(), workRecord->ToString().c_str());
    if (abilityName == GNSS_ABILITY && !list.empty()) {
        auto firstRequest = list.back();
        if (IsGnssDelayEligible(firstRequest, list.size())) {
            LBSLOGI(REQUEST_MANAGER, "condition matched, delay gnss 2s");
            HandleGnssRequestHaEvent();
            LocatorAbility::GetInstance()->ApplyRequests(APPLY_GNSS_REQUEST_DELAY_TIME);
            return;
        }
    }
    ProxySendLocationRequest(abilityName, *workRecord);
}

bool RequestManager::IsGnssDelayEligible(std::shared_ptr<Request>& request, size_t requestCount)
{
    if (request == nullptr) {
        LBSLOGE(REQUEST_MANAGER, "request is nullptr");
        return false;
    }
    auto requestConfig = request->GetRequestConfig();
    if (requestConfig == nullptr) {
        return false;
    }
    int64_t currentTime = CommonUtils::GetCurrentTime();
    bool isTimeWithin2s = (currentTime - requestConfig->GetTimeStamp()) < 2;
    if (!isTimeWithin2s) {
        LBSLOGD(REQUEST_MANAGER, "time diff >= 2s, not eligible");
        return false;
    }
    int scenario = requestConfig->GetScenario();
    int priority = requestConfig->GetPriority();
    bool isSpeedPrioritySingle = (scenario == SCENE_UNSET) && (priority == PRIORITY_FAST_FIRST_FIX ||
        priority == LOCATION_PRIORITY_LOCATING_SPEED) && (requestConfig->GetFixNumber() == 1);
    if (!isSpeedPrioritySingle) {
        LBSLOGD(REQUEST_MANAGER, "not speed priority single, not eligible");
        return false;
    }
    bool isSingleRequest = (requestCount == 1);
    if (!isSingleRequest) {
        LBSLOGD(REQUEST_MANAGER, "not single request, not eligible");
        return false;
    }
    return true;
}
 

bool RequestManager::ActiveLocatingStrategies(const std::shared_ptr<Request>& request)
{
    if (request == nullptr) {
        return false;
    }
    auto requestConfig = request->GetRequestConfig();
    if (requestConfig == nullptr) {
        return false;
    }
    int requestType = requestConfig->GetScenario();
    if (requestType == SCENE_UNSET) {
        requestType = requestConfig->GetPriority();
    }
    auto fusionController = FusionController::GetInstance();
    if (fusionController != nullptr) {
        fusionController->ActiveFusionStrategies(requestType);
    }
    return true;
}

/**
 * determine whether the request is valid.
 */
bool RequestManager::IsRequestAvailable(std::shared_ptr<Request>& request)
{
    if (!request->GetIsRequesting()) {
        LBSLOGE(LOCATOR, "uuid:%{public}s, isRequesting_ is false.", request->GetUuid().c_str());
        return false;
    }
    // for frozen app, do not add to workRecord
    if (ProxyFreezeManager::GetInstance()->IsProxyPid(request->GetPid())) {
        WriteLocationInnerEvent(LBS_REQUEST_FAIL_DETAIL, {"REQ_APP_NAME", request->GetPackageName(), "REQ_INFO",
            request->ToString().c_str(), "TRANS_ID", request->GetUuid(), "ERR_CODE",
            std::to_string(ERRCODE_LOCATING_FREEZE)});
        return false;
    }
    AppIdentity identity;
    identity.SetUid(request->GetUid());
    identity.SetTokenId(request->GetTokenId());
    std::vector<int> activeIds = LocationAccountManager::GetInstance()->GetActiveUserIds();
    if (!CommonUtils::IsAppBelongActiveAccounts(identity, activeIds)) {
        LBSLOGE(REPORT_MANAGER, "AddRequestToWorkRecord uid: %{public}d ,CheckAppIsCurrentUser fail",
            request->GetUid());
        WriteLocationInnerEvent(LBS_REQUEST_FAIL_DETAIL, {"REQ_APP_NAME", request->GetPackageName(), "REQ_INFO",
            request->ToString().c_str(), "TRANS_ID", request->GetUuid(),
            "ERR_CODE", std::to_string(LOCATION_ERRCODE_NOT_CURRENT_USER_ID)});
        return false;
    }
    // for once_request app, if it has timed out, do not add to workRecord
    int64_t curTime = CommonUtils::GetCurrentTime();
    if (request->GetRequestConfig()->GetFixNumber() == 1 &&
        fabs(curTime - request->GetRequestConfig()->GetTimeStamp()) >
        (request->GetRequestConfig()->GetTimeOut() / MILLI_PER_SEC)) {
        LBSLOGE(LOCATOR, "%{public}d has timed out.", request->GetPid());
        WriteLocationInnerEvent(LBS_REQUEST_FAIL_DETAIL, {"REQ_APP_NAME", request->GetPackageName(), "REQ_INFO",
            request->ToString().c_str(), "TRANS_ID", request->GetUuid(), "ERR_CODE",
            std::to_string(LOCATION_ERRCODE_REQUEST_TIMEOUT)});
        return false;
    }
    return true;
}

void RequestManager::IsStandby()
{
#ifdef DEVICE_STANDBY_ENABLE
    LBSLOGI(LOCATOR, "%{public}s called", __func__);
    bool isStandby = false;
    DevStandbyMgr::StandbyServiceClient& standbyServiceClient = DevStandbyMgr::StandbyServiceClient::GetInstance();
    ErrCode code = standbyServiceClient.IsDeviceInStandby(isStandby);
    if (code == ERR_OK && isStandby) {
        isDeviceIdleMode_.store(true);
        LBSLOGI(LOCATOR, "isStandby = true");
        return;
    }
#endif
    isDeviceIdleMode_.store(false);
    LBSLOGI(LOCATOR, "isStandby = false");
}

bool RequestManager::AddRequestToWorkRecord(std::string abilityName, std::shared_ptr<Request>& request,
    std::shared_ptr<WorkRecord>& workRecord)
{
    if (request == nullptr || !IsRequestAvailable(request)) {
        return false;
    }
    int userId = CommonUtils::GetUserIdByUid(request->GetUid());
    if (LocationDataRdbManager::QuerySwitchStateForUser(userId) != ENABLED &&
        !LocatorAbility::GetInstance()->GetLocationSwitchIgnoredFlag(request->GetTokenId())) {
        RequestManager::GetInstance()->ReportLocationError(LOCATING_FAILED_LOCATION_SWITCH_OFF, request);
        WriteLocationInnerEvent(LBS_REQUEST_FAIL_DETAIL, {"REQ_APP_NAME", request->GetPackageName(), "REQ_INFO",
            request->ToString().c_str(), "TRANS_ID", request->GetUuid(), "ERR_CODE",
            std::to_string(ERRCODE_SWITCH_OFF)});
        LBSLOGE(LOCATOR, "%{public}s line:%{public}d the location switch is off", __func__, __LINE__);
        return false;
    }
    uint32_t tokenId = request->GetTokenId();
    uint32_t firstTokenId = request->GetFirstTokenId();
    // if location access permission granted, add request info to work record
    if (!PermissionManager::CheckLocationPermission(tokenId, firstTokenId) &&
        !PermissionManager::CheckApproximatelyPermission(tokenId, firstTokenId)) {
        RequestManager::GetInstance()->ReportLocationError(LOCATING_FAILED_LOCATION_PERMISSION_DENIED, request);
        WriteLocationInnerEvent(LBS_REQUEST_FAIL_DETAIL, {"REQ_APP_NAME", request->GetPackageName(), "REQ_INFO",
            request->ToString().c_str(), "TRANS_ID", request->GetUuid(), "ERR_CODE",
            std::to_string(LOCATION_ERRCODE_PERMISSION_DENIED)});
        bool isChinaVersion = CommonUtils::IsChinaVersion();
        if (isChinaVersion) {
            HILOG_COMM_INFO("[Locator] CheckLocationPermission return false, Id=%{public}d", tokenId);
        } else {
            LBSLOGI(LOCATOR, "CheckLocationPermission return false, Id=%{public}d", tokenId);
        }
        return false;
    }
    std::string bundleName = "";
    pid_t uid = request->GetUid();
    pid_t pid = request->GetPid();
    if (!BundleMgrHelper::GetBundleNameByUid(uid, bundleName)) {
        LBSLOGD(REPORT_MANAGER, "Fail to Get bundle name: uid = %{public}d.", uid);
    }
    auto requestConfig = request->GetRequestConfig();
    if (requestConfig == nullptr) {
        return false;
    }
    if (requestConfig->GetFixNumber() == 0 && ReportManager::GetInstance()->IsAppBackground(bundleName, tokenId,
        request->GetTokenIdEx(), uid, pid) &&
        !PermissionManager::CheckBackgroundPermission(tokenId, firstTokenId)) {
        RequestManager::GetInstance()->ReportLocationError(LOCATING_FAILED_BACKGROUND_PERMISSION_DENIED, request);
        WriteLocationInnerEvent(LBS_REQUEST_FAIL_DETAIL, {"REQ_APP_NAME", request->GetPackageName(), "TRANS_ID",
            request->GetUuid(), "REQ_INFO", request->ToString().c_str(), "ERR_CODE",
            std::to_string(LOCATION_ERRCODE_BACKGROUND_CONTINUE_PERMISSION_DENIED)});
        LBSLOGE(REPORT_MANAGER, "CheckBackgroundPermission return false, Id=%{public}d", tokenId);
        return false;
    }
    if (HookUtils::ExecuteHookWhenAddWorkRecord(isDeviceStillState_.load(), isDeviceIdleMode_.load(),
        abilityName, bundleName)) {
        WriteLocationInnerEvent(LBS_REQUEST_FAIL_DETAIL, {"REQ_APP_NAME", request->GetPackageName(), "TRANS_ID",
            request->GetUuid(), "REQ_INFO", request->ToString().c_str(), "ERR_CODE",
            std::to_string(LOCATION_ERRCODE_DEVICE_IDLE)});
        LBSLOGI(REQUEST_MANAGER, "Enter idle and still status, not add request");
        return false;
    }
    if (!UpdateUsingPermission(request, true)) {
        RequestManager::GetInstance()->ReportLocationError(LOCATING_FAILED_LOCATION_PERMISSION_DENIED, request);
        WriteLocationInnerEvent(LBS_REQUEST_FAIL_DETAIL, {"REQ_APP_NAME", request->GetPackageName(), "REQ_INFO",
            request->ToString().c_str(), "TRANS_ID", request->GetUuid(), "ERR_CODE",
            std::to_string(LOCATION_ERRCODE_USING_PERMISSION)});
        return false;
    }
    // add request info to work record
    if (workRecord != nullptr) {
        request->SetNlpRequestType();
        workRecord->Add(request);
    }
    return true;
}

void RequestManager::ProxySendLocationRequest(std::string abilityName, WorkRecord& workRecord)
{
    int systemAbilityId = CommonUtils::AbilityConvertToId(abilityName);
    if (!SaLoadWithStatistic::InitLocationSa(systemAbilityId)) {
        return ;
    }
    sptr<IRemoteObject> remoteObject = CommonUtils::GetRemoteObject(systemAbilityId, CommonUtils::InitDeviceId());
    if (remoteObject == nullptr) {
        LBSLOGE(LOCATOR, "%{public}s: remote obj is nullptr", __func__);
        return;
    }
    LBSLOGI(LOCATOR, "%{public}s: %{public}s workRecord uid_ size %{public}d, time %{public}s",
        __func__, abilityName.c_str(), workRecord.Size(), std::to_string(CommonUtils::GetCurrentTimeMilSec()).c_str());
    workRecord.SetDeviceId(CommonUtils::InitDeviceId());
    int64_t preSendWorkRecordTime = CommonUtils::GetSinceBootTime();
    if (abilityName == GNSS_ABILITY) {
#ifdef FEATURE_GNSS_SUPPORT
        std::unique_ptr<GnssAbilityProxy> gnssProxy = std::make_unique<GnssAbilityProxy>(remoteObject);
        gnssProxy->SendLocationRequest(workRecord);
#endif
    } else if (abilityName == NETWORK_ABILITY) {
#ifdef FEATURE_NETWORK_SUPPORT
        std::unique_ptr<NetworkAbilityProxy> networkProxy = std::make_unique<NetworkAbilityProxy>(remoteObject);
        networkProxy->SendLocationRequest(workRecord);
#endif
    } else if (abilityName == PASSIVE_ABILITY) {
#ifdef FEATURE_PASSIVE_SUPPORT
        std::unique_ptr<PassiveAbilityProxy> passiveProxy = std::make_unique<PassiveAbilityProxy>(remoteObject);
        passiveProxy->SendLocationRequest(workRecord);
#endif
    }
    LBSLOGI(LOCATOR, "Send %{public}s LocationReqeust ComleteTime: %{public}s",
        abilityName.c_str(), std::to_string(CommonUtils::GetSinceBootTime() - preSendWorkRecordTime).c_str());
}

void RequestManager::HandlePowerSuspendChanged(int32_t pid, int32_t uid, int32_t state)
{
    if (!IsUidInProcessing(uid)) {
        LBSLOGD(REQUEST_MANAGER, "Current uid : %{public}d is not locating.", uid);
        return;
    }
    LocatorAbility::GetInstance()->ApplyRequests(1);
}

bool RequestManager::IsUidInProcessing(int32_t uid)
{
    std::unique_lock<ffrt::mutex> lock(runningUidsMutex_);
    auto iter = runningUidMap_.find(uid);
    if (iter == runningUidMap_.end()) {
        return false;
    }
    return true;
}

void RequestManager::UpdateRunningUids(const std::shared_ptr<Request>& request, std::string abilityName, bool isAdd)
{
    std::unique_lock<ffrt::mutex> lock(runningUidsMutex_);
    auto uid = request->GetUid();
    auto pid = request->GetPid();
    int32_t uidCount = 0;
    auto iter = runningUidMap_.find(uid);
    if (iter != runningUidMap_.end()) {
        uidCount = iter->second;
        runningUidMap_.erase(uid);
    }
    if (isAdd) {
        auto requestConfig = request->GetRequestConfig();
        WriteLocationInnerEvent(ADD_REQUEST, {
            "PackageName", request->GetPackageName(),
            "abilityName", abilityName,
            "requestAddress", request->GetUuid(),
            "scenario", std::to_string(requestConfig->GetScenario()),
            "priority", std::to_string(requestConfig->GetPriority()),
            "timeInterval", std::to_string(requestConfig->GetTimeInterval()),
            "maxAccuracy", std::to_string(requestConfig->GetMaxAccuracy())});
        uidCount += 1;
        if (uidCount == 1) {
            WriteAppLocatingStateEvent("start", pid, uid);
            WriteLocationRequestEvent(request->GetPackageName(), abilityName);
            ReportDataToResSched("start", pid, uid);
        }
    } else {
        WriteLocationInnerEvent(REMOVE_REQUEST, {"PackageName", request->GetPackageName(),
                    "abilityName", abilityName, "requestAddress", request->GetUuid()});
        uidCount -= 1;
        if (uidCount == 0) {
            WriteAppLocatingStateEvent("stop", pid, uid);
            ReportDataToResSched("stop", pid, uid);
        }
    }
    if (uidCount > 0) {
        runningUidMap_.insert(std::make_pair(uid, uidCount));
    }
}

void RequestManager::ReportDataToResSched(std::string state, const pid_t pid, const pid_t uid)
{
#ifdef RES_SCHED_SUPPROT
    std::unordered_map<std::string, std::string> payload;
    payload["pid"] = std::to_string(pid);
    payload["uid"] = std::to_string(uid);
    payload["state"] = state;
    uint32_t type = ResourceSchedule::ResType::RES_TYPE_LOCATION_STATUS_CHANGE;
    int64_t value =  ResourceSchedule::ResType::LocationStatus::APP_LOCATION_STATUE_CHANGE;
    ResourceSchedule::ResSchedClient::GetInstance().ReportData(type, value, payload);
#endif
}

void RequestManager::RegisterLocationErrorCallback(
    sptr<ILocatorCallback> callback, AppIdentity identity)
{
    sptr<IRemoteObject::DeathRecipient> death(new (std::nothrow)
        LocatorErrCallbackDeathRecipient(identity.GetTokenId()));
    callback->AsObject()->AddDeathRecipient(death);
    std::shared_ptr<LocationErrRequest> locatorErrRequest = std::make_shared<LocationErrRequest>();
    locatorErrRequest->SetUid(identity.GetUid());
    locatorErrRequest->SetPid(identity.GetPid());
    locatorErrRequest->SetLocatorErrCallbackRecipient(death);
    std::unique_lock<ffrt::mutex> lock(locationErrorCallbackMutex_);
    if (locationErrorCallbackMap_.size() < MAX_LOCATION_ERROR_CALLBACK_NUM) {
        locationErrorCallbackMap_[callback->AsObject()] = locatorErrRequest;
    } else {
        LBSLOGE(LOCATOR, "RegisterLocationErrorCallback num max");
        return;
    }
    LBSLOGD(LOCATOR, "after RegisterLocationErrorCallback, callback size:%{public}s",
        std::to_string(locationErrorCallbackMap_.size()).c_str());
}

void RequestManager::UnRegisterLocationErrorCallback(
    sptr<ILocatorCallback> callback)
{
    std::unique_lock<ffrt::mutex> lock(locationErrorCallbackMutex_);
    auto iter = locationErrorCallbackMap_.find(callback->AsObject());
    if (iter != locationErrorCallbackMap_.end()) {
        auto locatorErrorCallback = iter->first;
        auto locatorErrRequest = iter->second;
        if (locatorErrorCallback != nullptr && locatorErrRequest != nullptr) {
            locatorErrorCallback->RemoveDeathRecipient(locatorErrRequest->GetLocatorErrCallbackRecipient());
        }
        locationErrorCallbackMap_.erase(iter);
    }
    LBSLOGD(LOCATOR, "after UnRegisterLocationErrorCallback, callback size:%{public}s",
        std::to_string(locationErrorCallbackMap_.size()).c_str());
}

void RequestManager::ReportLocationError(const int errorCode, std::shared_ptr<Request> request)
{
    if (errorCode == LOCATING_FAILED_INTERNET_ACCESS_FAILURE && request->GetUid() != 0
            && !ProxyFreezeManager::GetInstance()->IsProxyPid(request->GetPid())) {
        auto locatorCallback = request->GetLocatorCallBack();
        if (locatorCallback != nullptr) {
            locatorCallback->OnErrorReport(LocationErrCode::ERRCODE_LOCATING_NETWORK_FAIL);
        } else {
            LBSLOGE(REQUEST_MANAGER, "RequestManager null LocatorCallback");
        }
    }
    std::unique_lock<ffrt::mutex> lock(locationErrorCallbackMutex_);
    for (auto iter : locationErrorCallbackMap_) {
        auto locatorErrRequest = iter.second;
        if (locatorErrRequest == nullptr) {
            continue;
        }
        if (ProxyFreezeManager::GetInstance()->IsProxyPid(locatorErrRequest->GetPid()) ||
            (request->GetUid() != 0 && (request->GetUid() != locatorErrRequest->GetUid()))) {
            continue;
        }
        if (locatorErrRequest->GetLastReportErrcode() != LOCATING_FAILED_DEFAULT &&
            locatorErrRequest->GetLastReportErrcode() == errorCode) {
            continue;
        }
        sptr<ILocatorCallback> locatorErrorCallback = iface_cast<ILocatorCallback>(iter.first);
        if (locatorErrorCallback == nullptr) {
            continue;
        }
        locatorErrorCallback->OnErrorReport(errorCode);
        locatorErrRequest->SetLastReportErrcode(errorCode);
    }
}

void RequestManager::UpdateLocationError(std::shared_ptr<Request> request)
{
    std::unique_lock<ffrt::mutex> lock(locationErrorCallbackMutex_);
    for (auto iter : locationErrorCallbackMap_) {
        auto locatorErrRequest = iter.second;
        if (locatorErrRequest == nullptr) {
            continue;
        }
        if (request->GetUid() != 0 && (request->GetUid() == locatorErrRequest->GetUid())) {
            locatorErrRequest->SetLastReportErrcode(LOCATING_FAILED_DEFAULT);
        }
    }
}

void RequestManager::SyncStillMovementState(bool state)
{
    bool newDeviceState = false;
    bool oldDeviceState = false;
    oldDeviceState = isDeviceStillState_.load() && isDeviceIdleMode_.load();
    isDeviceStillState_.store(state);
    newDeviceState = isDeviceStillState_.load() && isDeviceIdleMode_.load();
    if (newDeviceState != oldDeviceState) {
        HandleRequest();
    }
}

void RequestManager::SyncIdleState(bool state)
{
    bool newDeviceState = false;
    bool oldDeviceState = false;
    oldDeviceState = isDeviceStillState_.load() && isDeviceIdleMode_.load();
    isDeviceIdleMode_.store(state);
    LBSLOGI(REQUEST_MANAGER, "device idle mode change, isDeviceIdleMode_ %{public}d",
        isDeviceIdleMode_.load());
    newDeviceState = isDeviceStillState_.load() && isDeviceIdleMode_.load();
    if (newDeviceState != oldDeviceState) {
        HandleRequest();
    }
}

void RequestManager::InitRequestManagerMap()
{
    std::unique_lock<ffrt::mutex> lock(requestsMutex_);
    if (requests_ != nullptr) {
#ifdef FEATURE_GNSS_SUPPORT
        std::list<std::shared_ptr<Request>> gnssList;
        requests_->insert(make_pair("gps", gnssList));
#endif
#ifdef FEATURE_NETWORK_SUPPORT
        std::list<std::shared_ptr<Request>> networkList;
        requests_->insert(make_pair("network", networkList));
#endif
#ifdef FEATURE_PASSIVE_SUPPORT
        std::list<std::shared_ptr<Request>> passiveList;
        requests_->insert(make_pair("passive", passiveList));
#endif
    }
}

bool RequestManager::RemoveReceivers(const sptr<IRemoteObject>& callback)
{
    std::unique_lock<ffrt::mutex> lock(receiversMutex_);
    if (receivers_ == nullptr) {
        return false;
    }
    auto iter = receivers_->find(callback);
    if (iter == receivers_->end()) {
        return false;
    }
    iter->second.clear();
    receivers_->erase(iter);
    return true;
}

int RequestManager::GetActiveRequestNum()
{
    return activeRequestNum_.load();
}

void RequestManager::GetAppsPerformLocating(std::vector<AppIdentity>& performLocatingAppList)
{
    std::unique_lock<std::mutex> lock(performListMutex_);
    performLocatingAppList = performLocatingAppList_;
}

void RequestManager::AddToPerformLocatingAppList(std::shared_ptr<Request> request)
{
    std::unique_lock<std::mutex> lock(performListMutex_);
    AppIdentity appIdentity;
    appIdentity.SetPid(request->GetPid());
    appIdentity.SetUid(request->GetUid());
    appIdentity.SetTokenId(request->GetTokenId());
    appIdentity.SetTokenIdEx(request->GetTokenIdEx());
    appIdentity.SetFirstTokenId(request->GetFirstTokenId());
    appIdentity.SetBundleName(request->GetPackageName());
    performLocatingAppList_.push_back(appIdentity);
}

void RequestManager::RemoveFromPerformLocatingAppList(std::shared_ptr<Request> request)
{
    std::unique_lock<std::mutex> lock(performListMutex_);
    for (auto it = performLocatingAppList_.begin(); it != performLocatingAppList_.end();) {
        if (it->GetUid() == request->GetUid() && it->GetTokenId() == request->GetTokenId()) {
            it = performLocatingAppList_.erase(it);
        } else {
            ++it;
        }
    }
}

void RequestManager::RemoveInvalidRequests()
{
    std::list<std::shared_ptr<Request>> invalidRequestList;
    int32_t requestNum = 0;
    int32_t invalidRequestNum = 0;
    {
        std::unique_lock<ffrt::mutex> lock(requestsMutex_);
#ifdef FEATURE_GNSS_SUPPORT
        auto gpsListIter = requests_->find(GNSS_ABILITY);
        if (gpsListIter != requests_->end()) {
            auto list = &(gpsListIter->second);
            requestNum += static_cast<int>(list->size());
            for (auto& item : *list) {
                if (IsInvalidRequest(item)) {
                    invalidRequestList.push_back(item);
                    invalidRequestNum++;
                }
            }
        }
#endif
#ifdef FEATURE_NETWORK_SUPPORT
        auto networkListIter = requests_->find(NETWORK_ABILITY);
        if (networkListIter != requests_->end()) {
            auto list = &(networkListIter->second);
            requestNum += static_cast<int>(list->size());
            for (auto& item : *list) {
                if (IsInvalidRequest(item)) {
                    invalidRequestList.push_back(item);
                    invalidRequestNum++;
                }
            }
        }
#endif
    }
    int32_t stopRequestCount = 0;
    for (auto& item : invalidRequestList) {
        sptr<ILocatorCallback> callback = item->GetLocatorCallBack();
        LocatorAbility::GetInstance()->StopLocating(callback);
        stopRequestCount++;
        if (stopRequestCount >= INVALID_REQUESTS_SIZE) {
            return;
        }
    }
}

bool RequestManager::IsInvalidRequest(std::shared_ptr<Request>& request)
{
    int64_t timeDiff = fabs(CommonUtils::GetCurrentTime() - request->GetRequestConfig()->GetTimeStamp());
    if (request->GetRequestConfig()->GetFixNumber() == 1 &&
        timeDiff > (request->GetRequestConfig()->GetTimeOut() / MILLI_PER_SEC)) {
        LBSLOGI(REQUEST_MANAGER, "once request is timeout");
        return true;
    }

    if (timeDiff > REQUEST_DEFAULT_TIMEOUT_SECOUND &&
        !AppBackgroundStatusManager::GetInstance()->IsProcessRunning(request->GetPid(), request->GetTokenId(), true)) {
        LBSLOGI(REQUEST_MANAGER, "request process is not running");
        return true;
    }
    return false;
}

void RequestManager::ReportNetworkLocatingError(const std::string& uuid, int errCode, const std::string& errMsg)
{
    std::unique_lock<ffrt::mutex> lock(requestsMutex_);
    auto iter = requests_->find(NETWORK_ABILITY);
    if (iter == requests_->end()) {
        return;
    }
    for (auto& request : iter->second) {
        if (request == nullptr) {
            continue;
        }
        if (uuid.compare(request->GetUuid()) == 0) {
            ReportLocationError(errCode, request);
            WriteLocationInnerEvent(LBS_REQUEST_FAIL_DETAIL, {"REQ_APP_NAME", request->GetPackageName(),
                "TRANS_ID", request->GetUuid(), "ERR_CODE", std::to_string(errCode),
                "NETWORK_FAIL_CODE_MSG", errMsg});
            break;
        }
    }
}

LocatorErrCallbackDeathRecipient::LocatorErrCallbackDeathRecipient(int32_t tokenId)
{
    tokenId_ = tokenId;
}

LocatorErrCallbackDeathRecipient::~LocatorErrCallbackDeathRecipient()
{
}

void LocatorErrCallbackDeathRecipient::OnRemoteDied(const wptr<IRemoteObject> &remote)
{
    sptr<ILocatorCallback> callback = iface_cast<ILocatorCallback>(remote.promote());
    auto requestManager = RequestManager::GetInstance();
    if (requestManager != nullptr) {
        requestManager->UnRegisterLocationErrorCallback(callback);
        LBSLOGI(REQUEST_MANAGER, "locatorerr callback OnRemoteDied Id = %{public}d", tokenId_);
    }
}

LocationErrRequest::LocationErrRequest()
{
    uid_ = 0;
    pid_ = 0;
    lastReportErrcode_ = LOCATING_FAILED_DEFAULT;
    locatorErrCallbackRecipient_ = nullptr;
}

LocationErrRequest::~LocationErrRequest() {}

pid_t LocationErrRequest::GetUid()
{
    return uid_;
}

void LocationErrRequest::SetUid(pid_t uid)
{
    uid_ = uid;
}

pid_t LocationErrRequest::GetPid()
{
    return pid_;
}

void LocationErrRequest::SetPid(pid_t pid)
{
    pid_ = pid;
}

int32_t LocationErrRequest::GetLastReportErrcode()
{
    return lastReportErrcode_;
}

void LocationErrRequest::SetLastReportErrcode(int32_t lastReportErrcode)
{
    lastReportErrcode_ = lastReportErrcode;
}

void LocationErrRequest::SetLocatorErrCallbackRecipient(const sptr<IRemoteObject::DeathRecipient>& recipient)
{
    locatorErrCallbackRecipient_ = recipient;
}

sptr<IRemoteObject::DeathRecipient> LocationErrRequest::GetLocatorErrCallbackRecipient()
{
    return locatorErrCallbackRecipient_;
}
} // namespace Location
} // namespace OHOS
