/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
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

#ifdef FEATURE_GNSS_SUPPORT
#include "agnss_ni_manager.h"
#ifdef HDF_DRIVERS_INTERFACE_AGNSS_ENABLE
#include "agnss_event_callback.h"

#include <singleton.h>

#ifdef TEL_CELLULAR_DATA_ENABLE
#include "cellular_data_client.h"
#endif
#ifdef TEL_CORE_SERVICE_ENABLE
#include "core_service_client.h"
#endif

#include "common_utils.h"
#include "gnss_ability.h"
#include "location_log.h"
#include "securec.h"

namespace OHOS {
namespace Location {
int32_t AGnssEventCallback::RequestSetUpAgnssDataLink(const AGnssDataLinkRequest& request)
{
    LBSLOGI(GNSS, "AGnssEventCallback::RequestSetUpAgnssDataLink. agnsstype:%{public}d, setUpType:%{public}d",
        static_cast<int>(request.agnssType), static_cast<int>(request.setUpType));
    return ERR_OK;
}

int32_t AGnssEventCallback::RequestSubscriberSetId(SubscriberSetIdType type)
{
    LBSLOGI(GNSS, "AGnssEventCallback::RequestSubscriberSetId. type:%{public}d", static_cast<int>(type));
    std::string imsi;
#if defined(TEL_CORE_SERVICE_ENABLE) && defined(TEL_CELLULAR_DATA_ENABLE)
    int slotId = Telephony::CellularDataClient::GetInstance().GetDefaultCellularDataSlotId();
    std::u16string tempImsi;
    DelayedRefSingleton<Telephony::CoreServiceClient>::GetInstance().GetIMSI(slotId, tempImsi);
    imsi = CommonUtils::Str16ToStr8(tempImsi);
#endif
    SubscriberSetId setId;
    setId.type = HDI::Location::Agnss::V2_0::AGNSS_SETID_TYPE_IMSI;
    setId.id = imsi;
    auto gnssAbility = GnssAbility::GetInstance();
    if (gnssAbility == nullptr) {
        LBSLOGE(GNSS, "RequestSubscriberSetId: gnss ability is nullptr");
        return ERR_OK;
    }
    gnssAbility->SetSetId(setId);
    return ERR_OK;
}

int32_t AGnssEventCallback::RequestAgnssRefInfo(AGnssRefInfoType type)
{
    AGnssRefInfo refInfo;
    refInfo.type = type;
    auto gnssAbility = GnssAbility::GetInstance();
    if (gnssAbility == nullptr) {
        LBSLOGE(GNSS, "RequestAgnssRefInfo: gnss ability is nullptr");
        return ERR_OK;
    }
    gnssAbility->SetRefInfo(refInfo);
    return ERR_OK;
}

int32_t AGnssEventCallback::RequestSuplDns(const std::string& fqdn)
{
    LBSLOGI(GNSS, "RequestSuplDns start fqdn:%{public}s", fqdn.c_str());
    auto agnssNiManager = AGnssNiManager::GetInstance();
    if (agnssNiManager == nullptr) {
        LBSLOGE(GNSS, "RequestSuplDns: gnss ability is nullptr");
        return ERR_OK;
    }
    agnssNiManager->OnRequestSuplDns(fqdn);
    return ERR_OK;
}
}  // namespace Location
}  // namespace OHOS
#endif
#endif
