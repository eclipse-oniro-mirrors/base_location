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

#include "locator_impl.h"
#include "system_ability_definition.h"
#include "common_utils.h"

#include "location_log.h"
#include "location_sa_load_manager.h"
#include "location_context_change_event.h"

namespace OHOS {
namespace Location {
LocationErrCode LocatorImpl::IsLocationContextEventSupported(int32_t contextType, bool &isSupported)
{
    if (!SaLoadWithStatistic::InitLocationSa(LOCATION_LOCATOR_SA_ID)) {
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    LBSLOGD(LOCATOR_STANDARD, "LocatorImpl::IsLocationContextEventSupported()");
    sptr<ILocatorService> proxy = GetProxy();
    if (proxy == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s get proxy failed.", __func__);
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    ErrCode errorCodeValue = proxy->IsLocationContextEventSupported(contextType, isSupported);
    return CommonUtils::ErrCodeToLocationErrCode(errorCodeValue);
}

LocationErrCode LocatorImpl::GetLocationContextInfo(int32_t contextType, LocationContextChangeEvent &event)
{
    if (!SaLoadWithStatistic::InitLocationSa(LOCATION_LOCATOR_SA_ID)) {
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    LBSLOGD(LOCATOR_STANDARD, "LocatorImpl::GetLocationContextInfo()");
    sptr<ILocatorService> proxy = GetProxy();
    if (proxy == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s get proxy failed.", __func__);
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    ErrCode errorCodeValue = proxy->GetLocationContextInfo(contextType, event);
    return CommonUtils::ErrCodeToLocationErrCode(errorCodeValue);
}

LocationErrCode LocatorImpl::RegisterLocationContextCallback(int32_t contextType, const sptr<IRemoteObject> &cb)
{
    if (!SaLoadWithStatistic::InitLocationSa(LOCATION_LOCATOR_SA_ID)) {
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    LBSLOGD(LOCATOR_STANDARD, "LocatorImpl::RegisterLocationContextCallback()");
    if (cb == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s callback is nullptr.", __func__);
        return ERRCODE_INVALID_PARAM;
    }
    sptr<ILocatorService> proxy = GetProxy();
    if (proxy == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s get proxy failed.", __func__);
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    ErrCode errorCodeValue = proxy->RegisterLocationContextCallback(contextType, cb);
    return CommonUtils::ErrCodeToLocationErrCode(errorCodeValue);
}

LocationErrCode LocatorImpl::UnregisterLocationContextCallback(int32_t contextType, const sptr<IRemoteObject> &cb)
{
    if (!SaLoadWithStatistic::InitLocationSa(LOCATION_LOCATOR_SA_ID)) {
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    LBSLOGD(LOCATOR_STANDARD, "LocatorImpl::UnregisterLocationContextCallback()");
    sptr<ILocatorService> proxy = GetProxy();
    if (proxy == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s get proxy failed.", __func__);
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    ErrCode errorCodeValue = proxy->UnregisterLocationContextCallback(contextType, cb);
    return CommonUtils::ErrCodeToLocationErrCode(errorCodeValue);
}

LocationErrCode LocatorImpl::RegisterLocationContextWithExtensionAbility(int32_t contextType,
    int32_t expirationMs, const std::string &fenceExtensionAbilityName)
{
    if (!SaLoadWithStatistic::InitLocationSa(LOCATION_LOCATOR_SA_ID)) {
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    LBSLOGD(LOCATOR_STANDARD, "LocatorImpl::RegisterLocationContextWithExtensionAbility()");
    sptr<ILocatorService> proxy = GetProxy();
    if (proxy == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s get proxy failed.", __func__);
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    ErrCode errorCodeValue =
        proxy->RegisterLocationContextWithExtensionAbility(contextType, expirationMs, fenceExtensionAbilityName);
    return CommonUtils::ErrCodeToLocationErrCode(errorCodeValue);
}

LocationErrCode LocatorImpl::UnregisterLocationContextWithExtensionAbility(int32_t contextType,
    const std::string &fenceExtensionAbilityName)
{
    if (!SaLoadWithStatistic::InitLocationSa(LOCATION_LOCATOR_SA_ID)) {
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    LBSLOGD(LOCATOR_STANDARD, "LocatorImpl::UnregisterLocationContextWithExtensionAbility()");
    sptr<ILocatorService> proxy = GetProxy();
    if (proxy == nullptr) {
        LBSLOGE(LOCATOR_STANDARD, "%{public}s get proxy failed.", __func__);
        return ERRCODE_SERVICE_UNAVAILABLE;
    }
    ErrCode errorCodeValue =
        proxy->UnregisterLocationContextWithExtensionAbility(contextType, fenceExtensionAbilityName);
    return CommonUtils::ErrCodeToLocationErrCode(errorCodeValue);
}
} // namespace Location
} // namespace OHOS
