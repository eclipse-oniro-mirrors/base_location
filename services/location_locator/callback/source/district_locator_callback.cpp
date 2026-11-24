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

#include "district_locator_callback.h"
#include "common_utils.h"
#include "ipc_skeleton.h"
#include "location_log.h"

namespace OHOS {
namespace Location {

int32_t DistrictLocatorCallback::OnRemoteRequest(uint32_t code,
    MessageParcel &data, MessageParcel &reply, MessageOption &option)
{
    if (data.ReadInterfaceToken() != GetDescriptor()) {
        LBSLOGE(LOCATOR_CALLBACK, "DistrictLocatorCallback: invalid token.");
        return REPLY_CODE_EXCEPTION;
    }
    switch (code) {
        case ILocatorCallback::RECEIVE_LOCATION_INFO_EVENT: {
            std::unique_ptr<Location> location = Location::UnmarshallingMakeUnique(data);
            if (location != nullptr) {
                OnLocationReport(location);
            }
            break;
        }
        case ILocatorCallback::RECEIVE_LOCATION_STATUS_EVENT: {
            int status = data.ReadInt32();
            OnLocatingStatusChange(status);
            break;
        }
        case ILocatorCallback::RECEIVE_ERROR_INFO_EVENT: {
            int errorCode = data.ReadInt32();
            OnErrorReport(errorCode);
            break;
        }
        default:
            return IPCObjectStub::OnRemoteRequest(code, data, reply, option);
    }
    return 0;
}

void DistrictLocatorCallback::OnLocationReport(const std::unique_ptr<Location>& location)
{
    std::unique_lock<std::mutex> lock(mutex_);
    location_ = std::make_unique<Location>(*location);
    ready_ = true;
    condition_.notify_all();
}

void DistrictLocatorCallback::OnLocatingStatusChange(const int status)
{
}

void DistrictLocatorCallback::OnErrorReport(const int errorCode)
{
    std::unique_lock<std::mutex> lock(mutex_);
    errorCode_ = errorCode;
    ready_ = true;
    condition_.notify_all();
}

bool DistrictLocatorCallback::WaitForResult(int timeoutSeconds)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return condition_.wait_for(lock, std::chrono::milliseconds(timeoutSeconds),
        [this]() { return ready_; });
}

std::unique_ptr<Location> DistrictLocatorCallback::GetLocation()
{
    return std::move(location_);
}

int DistrictLocatorCallback::GetErrorCode() const
{
    return errorCode_;
}
} // namespace Location
} // namespace OHOS