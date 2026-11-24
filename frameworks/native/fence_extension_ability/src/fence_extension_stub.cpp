/*
 * Copyright (C) 2024 Huawei Device Co., Ltd.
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

#include "fence_extension_stub.h"
#include "ipc_types.h"
#include "location_log.h"

namespace OHOS {
namespace Location {
namespace {
constexpr size_t MAX_STRING_MAP_SIZE = 32;

std::map<std::string, std::string> ReadStringMap(MessageParcel &data)
{
    std::map<std::string, std::string> result;
    std::vector<std::string> dataKeys;
    std::vector<std::string> dataValues;
    if (!data.ReadStringVector(&dataKeys) || !data.ReadStringVector(&dataValues)) {
        LBSLOGE(FENCE_EXTENSION, "ReadStringMap: read vector fail");
        return result;
    }
    if (dataKeys.size() > MAX_STRING_MAP_SIZE || dataValues.size() > MAX_STRING_MAP_SIZE) {
        LBSLOGE(FENCE_EXTENSION, "ReadStringMap: too many entries, keys=%{public}zu, values=%{public}zu",
            dataKeys.size(), dataValues.size());
        return result;
    }
    auto keysItr = dataKeys.begin();
    auto valuesItr = dataValues.begin();
    while (keysItr != dataKeys.end() && valuesItr != dataValues.end()) {
        result[*keysItr] = *valuesItr;
        keysItr++;
        valuesItr++;
    }
    return result;
}
}

int FenceExtensionStub::OnRemoteRequest(uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option)
{
    if (data.ReadInterfaceToken() != GetDescriptor()) {
        LBSLOGE(FENCE_EXTENSION, "stub on message:%{public}d token check failed", code);
        return ERR_TRANSACTION_FAILED;
    }

    switch (code) {
        case ON_FENCE_STATUS_CHANGE: {
            FenceExtensionErrCode result = OnFenceStatusChange(ReadStringMap(data));
            if (result != FenceExtensionErrCode::EXTENSION_SUCCESS) {
                return ERR_TRANSACTION_FAILED;
            }
            return ERR_NONE;
        }
        case ON_LOCATION_CONTEXT_CHANGE: {
            FenceExtensionErrCode result = OnLocationContextChange(ReadStringMap(data));
            if (result != FenceExtensionErrCode::EXTENSION_SUCCESS) {
                return ERR_TRANSACTION_FAILED;
            }
            return ERR_NONE;
        }
        default:
            return IPCObjectStub::OnRemoteRequest(code, data, reply, option);
    }
}
}  // namespace Location
}  // namespace OHOS