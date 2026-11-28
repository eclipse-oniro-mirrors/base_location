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

#ifndef I_LOCATION_CONTEXT_CHANGE_CALLBACK_H
#define I_LOCATION_CONTEXT_CHANGE_CALLBACK_H

#include <map>
#include <string>

#include "iremote_broker.h"

namespace OHOS {
namespace Location {

// Callback interface for location context change events.
// Registered by the open-source LocatorAbility to the closed-source
// parking implementation; closed-source notifies back via this interface.
class ILocationContextChangeCallback : public IRemoteBroker {
public:
    enum {
        ON_LOCATION_CONTEXT_CHANGE_EVENT = 1
    };
    DECLARE_INTERFACE_DESCRIPTOR(u"location.ILocationContextChangeCallback");
    virtual void OnLocationContextChange(int32_t contextType,
        const std::map<std::string, std::string>& additionsMap) = 0;
};

} // namespace Location
} // namespace OHOS
#endif // I_LOCATION_CONTEXT_CHANGE_CALLBACK_H
