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

#include "district_info_callback_proxy.h"

#include "message_option.h"

#include "district_info.h"
#include "location_log.h"

namespace OHOS {
namespace Location {
DistrictInfoCallbackProxy::DistrictInfoCallbackProxy(const sptr<IRemoteObject> &impl)
    : IRemoteProxy<IDistrictInfoCallback>(impl)
{
}

void DistrictInfoCallbackProxy::OnDistrictInfoResult(DistrictInfo& info)
{
    MessageParcel data;
    MessageParcel reply;
    if (!data.WriteInterfaceToken(GetDescriptor())) {
        LBSLOGE(LOCATOR, "DistrictInfoCallbackProxy::OnDistrictInfoResult WriteInterfaceToken failed");
        return;
    }
    if (!info.Marshalling(data)) {
        LBSLOGE(LOCATOR, "DistrictInfoCallbackProxy::OnDistrictInfoResult Marshalling info failed");
        return;
    }
    MessageOption option = { MessageOption::TF_ASYNC };
    int error = Remote()->SendRequest(RECEIVE_DISTRICT_INFO_EVENT, data, reply, option);
    if (error != ERR_OK) {
        LBSLOGE(LOCATOR,
            "DistrictInfoCallbackProxy::OnDistrictInfoResult Transact ErrCode = %{public}d", error);
    }
}
} // namespace Location
} // namespace OHOS