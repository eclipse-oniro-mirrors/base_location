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

#include <thread>
#include <chrono>
#include "locator_impl_lite.h"
#include "location_sa_load_manager.h"
#include "system_ability_definition.h"
#include "if_system_ability_manager.h"
#include "iservice_registry.h"
#include "location_log.h"
#include "locator_service_proxy.h"

#include "location_data_manager.h"
#include "location_data_rdb_manager.h"
#include "ipc_skeleton.h"

namespace OHOS {
namespace Location {
constexpr uint32_t WAIT_MS = 1000;
auto g_locatorImplLite = LocatorImplLite::GetInstance();
std::shared_ptr<LocatorImplLite> LocatorImplLite::instance_ = nullptr;
std::shared_ptr<CallbackResumeManager> g_callbackResumer = std::make_shared<CallbackResumeManager>();
std::mutex LocatorImplLite::locatorMutex_;
std::mutex g_locationCallbackMapMutex;
std::map<sptr<ILocatorCallback>, RequestConfig> g_locationCallbackMap;

std::shared_ptr<LocatorImplLite> LocatorImplLite::GetInstance()
{
    if (instance_ == nullptr) {
        std::unique_lock<std::mutex> lock(locatorMutex_);
        if (instance_ == nullptr) {
            std::shared_ptr<LocatorImplLite> locator = std::make_shared<LocatorImplLite>();
            instance_ = locator;
        }
    }
    return instance_;
}

LocatorImplLite::LocatorImplLite()
{
    locationDataManager_ = LocationDataManager::GetInstance();
}

LocatorImplLite::~LocatorImplLite()
{
    UnLoad();
}

void LocatorImplLite::UnLoad()
{
    LBSLOGD(LOCATOR_STANDARD, "%{public}s", __func__);
    std::unique_lock<std::mutex> lock(mutex_);
    if (saStatusListener_ == nullptr && recipient_ == nullptr) {
        return;
    }
    sptr<ISystemAbilityManager> sam = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (sam == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s: get samgr failed.", __func__);
        return;
    }
    if (saStatusListener_ != nullptr) {
        sam->UnSubscribeSystemAbility(static_cast<int32_t>(LOCATION_LOCATOR_SA_ID), saStatusListener_);
        saStatusListener_ = nullptr;
    }

    sptr<IRemoteObject> obj = sam->CheckSystemAbility(LOCATION_LOCATOR_SA_ID);
    if (obj == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s: get remote service failed.", __func__);
        return;
    }
    if (recipient_ != nullptr) {
        obj->RemoveDeathRecipient(recipient_);
        recipient_ = nullptr;
    }
    client_ = nullptr;
}

sptr<ILocatorService> LocatorImplLite::GetProxy()
{
    std::unique_lock<std::mutex> lock(mutex_);
    if (client_ != nullptr && isServerExist_) {
        return client_;
    }

    sptr<ISystemAbilityManager> sam = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    if (sam == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s: get samgr failed.", __func__);
        return nullptr;
    }
    sptr<IRemoteObject> obj = sam->CheckSystemAbility(LOCATION_LOCATOR_SA_ID);
    if (obj == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s: get remote service failed.", __func__);
        return nullptr;
    }
    client_ = iface_cast<ILocatorService>(obj);
    if (!client_ || !client_->AsObject()) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s: get locator service failed.", __func__);
        return nullptr;
    }
    LBSLOGI(LOCATOR_STANDARD, "%{public}s: create locator proxy", __func__);
    recipient_ = sptr<LocatorDeathRecipient>(new (std::nothrow) LocatorDeathRecipient(*this));
    if ((obj->IsProxyObject()) && (!obj->AddDeathRecipient(recipient_))) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s: deathRecipient add failed.", __func__);
        return nullptr;
    }
    isServerExist_ = true;
    if (saStatusListener_ == nullptr) {
        saStatusListener_ = sptr<LocatorSystemAbilityListener>(new LocatorSystemAbilityListener());
    }
    int32_t result = sam->SubscribeSystemAbility(static_cast<int32_t>(LOCATION_LOCATOR_SA_ID), saStatusListener_);
    if (result != ERR_OK) {
        LBSLOGE(LOCATOR, "%{public}s SubcribeSystemAbility result is %{public}d!", __func__, result);
    }
    return client_;
}

void LocatorImplLite::ResetLocatorProxy(const wptr<IRemoteObject> &remote)
{
    if (remote == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s: remote is nullptr.", __func__);
        return;
    }
    if (client_ == nullptr || !isServerExist_) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s: proxy is nullptr.", __func__);
        return;
    }
    if (remote.promote() != nullptr) {
        remote.promote()->RemoveDeathRecipient(recipient_);
    }
    isServerExist_ = false;
    if (g_callbackResumer != nullptr && !IsCallbackResuming()) {
        // only the first request will be handled
        UpdateCallbackResumingState(true);
        // wait for remote died finished
        std::this_thread::sleep_for(std::chrono::milliseconds(WAIT_MS));
        if (HasGnssNetworkRequest() && SaLoadWithStatistic::InitLocationSa(LOCATION_LOCATOR_SA_ID)) {
            g_callbackResumer->ResumeCallback();
        }
        UpdateCallbackResumingState(false);
    }
}

void LocatorImplLite::SetIsServerExist(bool isServerExist)
{
    isServerExist_ = isServerExist;
}

void LocatorImplLite::UpdateCallbackResumingState(bool state)
{
    std::unique_lock<std::mutex> lock(resumeMutex_);
    isCallbackResuming_ = state;
}

bool LocatorImplLite::IsCallbackResuming()
{
    std::unique_lock<std::mutex> lock(resumeMutex_);
    return isCallbackResuming_;
}

bool LocatorImplLite::HasGnssNetworkRequest()
{
    bool ret = false;
    std::unique_lock<std::mutex> lock(g_locationCallbackMapMutex);
    for (auto iter = g_locationCallbackMap.begin(); iter != g_locationCallbackMap.end(); iter++) {
        auto locatorCallback = iter->first;
        if (locatorCallback == nullptr || iter->first == nullptr) {
            continue;
        }
        auto requestConfig = std::make_unique<RequestConfig>();
        requestConfig->Set(iter->second);
        if (requestConfig->GetScenario() != SCENE_NO_POWER &&
            (requestConfig->GetScenario() != SCENE_UNSET ||
            requestConfig->GetPriority() != PRIORITY_UNSET)) {
            ret = true;
            break;
        }
    }
    return ret;
}

bool LocatorImplLite::IsLocationEnabled()
{
    LBSLOGD(LOCATION_NAPI, "IsLocationEnabled");
    int32_t state = DEFAULT_SWITCH_STATE;
    int32_t userId = CommonUtils::GetUserIdByUid(IPCSkeleton::GetCallingAppUid());
    state = LocationDataRdbManager::GetSwitchStateFromSysparaForUser(userId);
    if (state == DISABLED || state == ENABLED) {
        return (state == ENABLED);
    }
    if (!SaLoadWithStatistic::InitLocationSa(LOCATION_LOCATOR_SA_ID)) {
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    sptr<ILocatorService> proxy = GetProxy();
    if (proxy == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s get proxy failed.", __func__);
        return false;
    }
    proxy->GetSwitchState(state);
    return (state == ENABLED);
}

void LocatorImplLite::StartLocating(std::unique_ptr<RequestConfig>& requestConfig,
    sptr<ILocatorCallback>& callback)
{
    if (!SaLoadWithStatistic::InitLocationSa(LOCATION_LOCATOR_SA_ID)) {
        return;
    }
    sptr<ILocatorService> proxy = GetProxy();
    if (proxy == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s get proxy failed.", __func__);
        return;
    }
    if (IsLocationCallbackRegistered(callback)) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s locatorCallback has registered", __func__);
        return;
    }
    AddLocationCallBack(requestConfig, callback);
    int errCode = proxy->StartLocating(*requestConfig, callback);
    if (errCode != ERRCODE_SUCCESS) {
        RemoveLocationCallBack(callback);
    }
}

void LocatorImplLite::StopLocating(sptr<ILocatorCallback>& callback)
{
    if (callback == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s callback is nullptr", __func__);
        return;
    }
    RemoveLocationCallBack(callback);
    if (!SaLoadWithStatistic::InitLocationSa(LOCATION_LOCATOR_SA_ID)) {
        return;
    }
    sptr<ILocatorService> proxy = GetProxy();
    if (proxy == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s get proxy failed.", __func__);
        return;
    }
    proxy->StopLocating(callback);
}

LocationErrCode LocatorImplLite::StartLocatingV9(std::unique_ptr<RequestConfig>& requestConfig,
    sptr<ILocatorCallback>& callback)
{
    if (!SaLoadWithStatistic::InitLocationSa(LOCATION_LOCATOR_SA_ID)) {
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    LBSLOGD(LOCATOR_STANDARD, "LocatorImplLite::StartLocatingV9()");
    sptr<ILocatorService> proxy = GetProxy();
    if (proxy == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s get proxy failed.", __func__);
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    if (IsLocationCallbackRegistered(callback)) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s locatorCallback has registered", __func__);
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    AddLocationCallBack(requestConfig, callback);
    ErrCode errorCodeValue = proxy->StartLocating(*requestConfig, callback);
    LocationErrCode locationErrCode = CommonUtils::ErrCodeToLocationErrCode(errorCodeValue);
    if (locationErrCode != ERRCODE_SUCCESS) {
        RemoveLocationCallBack(callback);
    }
    return locationErrCode;
}

LocationErrCode LocatorImplLite::StopLocatingV9(sptr<ILocatorCallback>& callback)
{
    if (callback == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s callback is nullptr", __func__);
        return ERRCODE_INVALID_PARAM;
    }
    RemoveLocationCallBack(callback);
    if (!SaLoadWithStatistic::InitLocationSa(LOCATION_LOCATOR_SA_ID)) {
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    LBSLOGD(LOCATOR_STANDARD, "LocatorImplLite::StopLocatingV9()");
    sptr<ILocatorService> proxy = GetProxy();
    if (proxy == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s get proxy failed.", __func__);
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    ErrCode errorCodeValue = proxy->StopLocating(callback);
    LocationErrCode locationErrCode = CommonUtils::ErrCodeToLocationErrCode(errorCodeValue);
    return locationErrCode;
}

LocationErrCode LocatorImplLite::RegisterSwitchCallbackV9(const sptr<IRemoteObject>& callback)
{
    if (locationDataManager_ == nullptr) {
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    AppIdentity appIdentity;
    appIdentity.SetTokenId(IPCSkeleton::GetCallingTokenID());
    appIdentity.SetAppUid(IPCSkeleton::GetCallingAppUid());
    return locationDataManager_->
        RegisterSwitchCallback(callback, appIdentity);
}

LocationErrCode LocatorImplLite::UnregisterSwitchCallbackV9(const sptr<IRemoteObject>& callback)
{
    if (locationDataManager_ == nullptr) {
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    return locationDataManager_->UnregisterSwitchCallback(callback);
}

bool LocatorImplLite::IsLocationCallbackRegistered(const sptr<ILocatorCallback>& callback)
{
    if (callback == nullptr) {
        return true;
    }
    std::unique_lock<std::mutex> lock(g_locationCallbackMapMutex);
    for (auto iter = g_locationCallbackMap.begin(); iter != g_locationCallbackMap.end(); iter++) {
        auto locatorCallback = iter->first;
        if (locatorCallback == nullptr) {
            continue;
        }
        if (locatorCallback == callback) {
            return true;
        }
    }
    return false;
}

void LocatorImplLite::AddLocationCallBack(std::unique_ptr<RequestConfig>& requestConfig,
    sptr<ILocatorCallback>& callback)
{
    std::unique_lock<std::mutex> lock(g_locationCallbackMapMutex);
    g_locationCallbackMap.insert(std::make_pair(callback, *requestConfig));
}

void LocatorImplLite::RemoveLocationCallBack(sptr<ILocatorCallback>& callback)
{
    std::unique_lock<std::mutex> lock(g_locationCallbackMapMutex);
    auto iter = g_locationCallbackMap.find(callback);
    if (iter != g_locationCallbackMap.end()) {
        g_locationCallbackMap.erase(iter);
    }
}

void CallbackResumeManager::ResumeCallback()
{
    ResumeLocating();
}

void CallbackResumeManager::ResumeLocating()
{
    sptr<ILocatorService> proxy = g_locatorImplLite->GetProxy();
    if (proxy == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s get proxy failed.", __func__);
        return;
    }
    std::unique_lock<std::mutex> lock(g_locationCallbackMapMutex);
    for (auto iter = g_locationCallbackMap.begin(); iter != g_locationCallbackMap.end(); iter++) {
        auto locatorCallback = iter->first;
        if (locatorCallback == nullptr || iter->first == nullptr) {
            continue;
        }
        auto requestConfig = std::make_unique<RequestConfig>();
        requestConfig->Set(iter->second);
        LBSLOGW(LOCATOR_STANDARD, "ResumeLocating requestConfig = %{public}s", requestConfig->ToString().c_str());
        proxy->StartLocating(*requestConfig, locatorCallback);
    }
}

void LocatorSystemAbilityListener::OnAddSystemAbility(int32_t systemAbilityId, const std::string& deviceId)
{
    LBSLOGD(LOCATOR_STANDARD, "%{public}s enter", __func__);
    std::unique_lock<std::mutex> lock(mutex_);
    if (needResume_) {
        if (g_callbackResumer != nullptr && !g_locatorImplLite->HasGnssNetworkRequest()) {
            g_callbackResumer->ResumeCallback();
        }
        needResume_ = false;
    }
}

void LocatorSystemAbilityListener::OnRemoveSystemAbility(int32_t systemAbilityId, const std::string& deviceId)
{
    LBSLOGD(LOCATOR_STANDARD, "%{public}s enter", __func__);
    auto locatorImplLite = LocatorImplLite::GetInstance();
    if (locatorImplLite != nullptr) {
        locatorImplLite->SetIsServerExist(false);
    }
    std::unique_lock<std::mutex> lock(mutex_);
    needResume_ = true;
}

}  // namespace Location
}  // namespace OHOS
