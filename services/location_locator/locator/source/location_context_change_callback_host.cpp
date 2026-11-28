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

#include "location_context_change_callback_host.h"

#include "string_ex.h"

#include "location_context_change_event.h"
#include "location_log.h"
#include "locator_ability.h"

namespace OHOS {
namespace Location {
namespace {
std::map<std::string, std::string> ParseAdditionsMap(MessageParcel& data)
{
    std::map<std::string, std::string> additionsMap;
    int32_t mapSize = data.ReadInt32();
    if (mapSize <= 0 || mapSize > LocationContextChangeEvent::MAX_ADDITIONS_MAP_SIZE) {
        return additionsMap;
    }
    for (int32_t i = 0; i < mapSize; i++) {
        std::string key = Str16ToStr8(data.ReadString16());
        std::string value = Str16ToStr8(data.ReadString16());
        if (key.empty()) {
            continue;
        }
        additionsMap[key] = value;
    }
    return additionsMap;
}
}

int32_t LocationContextChangeCallbackHost::OnRemoteRequest(uint32_t code,
    MessageParcel& data, MessageParcel& reply, MessageOption& option)
{
    LBSLOGI(LOCATION_CONTEXT, "CallbackHost::OnRemoteRequest, code=%{public}d", code);
    if (data.ReadInterfaceToken() != GetDescriptor()) {
        LBSLOGE(LOCATOR, "LocationContextChangeCallbackHost: invalid token.");
        return -1;
    }
    switch (code) {
        case ILocationContextChangeCallback::ON_LOCATION_CONTEXT_CHANGE_EVENT: {
            int32_t contextType = data.ReadInt32();
            std::map<std::string, std::string> additionsMap = ParseAdditionsMap(data);
            OnLocationContextChange(contextType, additionsMap);
            break;
        }
        default: {
            IPCObjectStub::OnRemoteRequest(code, data, reply, option);
            break;
        }
    }
    return 0;
}

void LocationContextChangeCallbackHost::OnLocationContextChange(int32_t contextType,
    const std::map<std::string, std::string>& additionsMap)
{
    LBSLOGI(LOCATION_CONTEXT, "CallbackHost::OnLocationContextChange, type=%{public}d, mapSize=%{public}zu",
        contextType, additionsMap.size());
    auto locatorAbility = LocatorAbility::GetInstance();
    if (locatorAbility == nullptr) {
        LBSLOGE(LOCATOR, "LocationContextChangeCallbackHost: locatorAbility is null.");
        return;
    }
    locatorAbility->DispatchLocationContextChange(contextType, additionsMap);
}

} // namespace Location
} // namespace OHOS
