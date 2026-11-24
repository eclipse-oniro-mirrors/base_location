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

#ifndef LOCATION_CONTEXT_CHANGE_CALLBACK_HOST_H
#define LOCATION_CONTEXT_CHANGE_CALLBACK_HOST_H

#include <map>
#include <string>

#include "iremote_stub.h"
#include "message_parcel.h"
#include "message_option.h"

#include "i_location_context_change_callback.h"

namespace OHOS {
namespace Location {

// Callback host registered to the closed-source parking implementation.
// Closed-source notifies location context change events via this host;
// the host dispatches to LocatorAbility's user callbacks.
// Aligns with DistrictInfoCallbackHost (IRemoteStub<IDistrictInfoCallback>).
class LocationContextChangeCallbackHost : public IRemoteStub<ILocationContextChangeCallback> {
public:
    LocationContextChangeCallbackHost() = default;
    ~LocationContextChangeCallbackHost() override = default;

    int32_t OnRemoteRequest(uint32_t code,
        MessageParcel& data, MessageParcel& reply, MessageOption& option) override;
    void OnLocationContextChange(int32_t contextType,
        const std::map<std::string, std::string>& additionsMap) override;
};

} // namespace Location
} // namespace OHOS
#endif // LOCATION_CONTEXT_CHANGE_CALLBACK_HOST_H
