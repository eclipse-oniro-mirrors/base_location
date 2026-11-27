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

#include "poiinfomanager_fuzzer.h"
#include "poi_info_callback_napi.h"
#include "i_locator_callback.h"
#include "location.h"
#include "locator_callback_napi.h"
#include "request.h"

namespace OHOS {
    using namespace OHOS::Location;
    const int MIN_DATA_LEN = 6;
    bool PoiInfoManagerFuzzerTest01(const uint8_t* data, size_t size)
    {
        if (size < MIN_DATA_LEN) {
            return true;
        }
        AppIdentity identity;
        identity.SetPid(static_cast<pid_t>(data[0]));
        identity.SetUid(static_cast<pid_t>(data[1]));
        identity.SetTokenId(static_cast<uint32_t>(data[1]));
        std::string testPoiInfo = R"({"pois":[{"id":"4234",
            "confidence":1, "name":"静安嘉里", "lon":31.111, "lat":124.111, "address":"南京西路街道",
            "formatAddress":"上海市静安区"}], "semanticDescription":"Wagas沃歌斯", "time":1700})";
        auto manager = PoiInfoManager::GetInstance();
        manager->ConnectPoiService();
        manager->PreDisconnectAbilityConnect();
        manager->IsConnect();
        manager->RegisterPoiServiceDeathRecipient();
        manager->UnregisterPoiServiceDeathRecipient();
        manager->PreResetServiceProxy();
        manager->ResetServiceProxy();
        manager->NotifyDisConnected();
        std::unique_ptr<OHOS::Location::Location> location =
            std::make_unique<OHOS::Location::Location>();
        int index = 0;
        location->SetTimeSinceBoot(data[index++]);
        manager->UpdateCachedPoiInfo(location);
        manager->ClearPoiInfos(location);
        manager->UpdateLocationPoiInfo(location);
        manager->CheckIfLastBestPoiValid(location);
        sptr<IPoiInfoCallback> callback = sptr<PoiInfoCallbackNapi>(new PoiInfoCallbackNapi());
        if (callback != nullptr) {
            manager->PreRequestPoiInfo(callback->AsObject(), identity);
        }
        manager->GetLatestPoiInfo();
        manager->SetLatestPoiInfo(testPoiInfo);
        manager->GetLatestPoiInfoJson();
        manager->SetLatestPoiInfoJson(testPoiInfo);
        manager->GetLatestPoiInfoTime();
        manager->SetLatestPoiInfoTime(CommonUtils::GetCurrentTimeMilSec());
        std::vector<std::string> additions;
        manager->GetPoiInfoFromAdditions(additions);
        manager->GetPoiInfoTime(testPoiInfo);
        manager->IsPoiInfoValid(testPoiInfo, CommonUtils::GetCurrentTimeMilSec());
        manager->AddCachedPoiInfoToLocation(location);
        manager->ParsePoiInfoFromStr(testPoiInfo);
        manager->UpdateLastPoiInfoTime(testPoiInfo, testPoiInfo);
        manager->DisconnectAbilityConnect();
        return true;
    }

    bool PoiInfoManagerFuzzerTest02(const uint8_t* data, size_t size)
    {
        if (size < MIN_DATA_LEN) {
            return true;
        }
        AppIdentity identity;
        identity.SetPid(static_cast<pid_t>(data[0]));
        identity.SetUid(static_cast<pid_t>(data[1]));
        identity.SetTokenId(static_cast<uint32_t>(data[1]));
        auto manager = PoiInfoManager::GetInstance();
        cJSON *root = cJSON_CreateObject();
        cJSON_AddNumberToObject(root, "id", 1);
        Poi poi = manager->ParsePoiInfo(root);
        cJSON_Delete(root);

        return true;
    }
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    /* Run your code on data */
    OHOS::PoiInfoManagerFuzzerTest01(data, size);
    OHOS::PoiInfoManagerFuzzerTest02(data, size);
    return 0;
}