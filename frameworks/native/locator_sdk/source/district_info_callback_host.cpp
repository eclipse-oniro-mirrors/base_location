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

#include "district_info_callback_host.h"

#include <sys/time.h>
#include "common_utils.h"
#include "location_log.h"

namespace OHOS {
namespace Location {
int32_t DistrictInfoCallbackHost::OnRemoteRequest(uint32_t code,
    MessageParcel &data, MessageParcel &reply, MessageOption &option)
{
    LBSLOGD(LOCATOR_STANDARD, "DistrictInfoCallbackHost::OnRemoteRequest, code=%{public}d", code);
    if (data.ReadInterfaceToken() != GetDescriptor()) {
        LBSLOGE(LOCATOR_STANDARD, "DistrictInfoCallbackHost: invalid token.");
        return -1;
    }
    switch (code) {
        case RECEIVE_DISTRICT_INFO_EVENT: {
            auto info = DistrictInfo::Unmarshalling(data);
            OnDistrictInfoResult(*info);
            break;
        }
        default: {
            IPCObjectStub::OnRemoteRequest(code, data, reply, option);
            break;
        }
    }
    return 0;
}

void DistrictInfoCallbackHost::OnDistrictInfoResult(DistrictInfo& info)
{
    std::unique_lock<std::mutex> lock(mutex_);
    info_ = info;
    ready_ = true;
    condition_.notify_all();
}

bool DistrictInfoCallbackHost::WaitForResult(int timeoutMs)
{
    std::unique_lock<std::mutex> lock(mutex_);
    bool waitResult = condition_.wait_for(lock, std::chrono::milliseconds(timeoutMs),
        [this]() { return ready_; });
    return waitResult;
}

DistrictInfo DistrictInfoCallbackHost::GetResult()
{
    return info_;
}
} // namespace Location
} // namespace OHOS