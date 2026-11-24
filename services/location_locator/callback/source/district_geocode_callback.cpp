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

#include "district_geocode_callback.h"
#include "location_log.h"

namespace OHOS {
namespace Location {

static const int MAX_RESULT = 10;

int32_t DistrictGeocodeCallback::OnRemoteRequest(uint32_t code,
    MessageParcel &data, MessageParcel &reply, MessageOption &option)
{
    LBSLOGI(GEO_CONVERT, "DistrictGeocodeCallback::OnRemoteRequest, code=%{public}d", code);
    if (data.ReadInterfaceToken() != GetDescriptor()) {
        LBSLOGE(GEO_CONVERT, "invalid token.");
        return -1;
    }
    switch (code) {
        case RECEIVE_GEOCODE_INFO_EVENT: {
            int errCode = data.ReadInt32();
            if (errCode != 0) {
                LBSLOGE(GEO_CONVERT, "something wrong, errCode = %{public}d", errCode);
                break;
            }
            int cnt = data.ReadInt32();
            if (cnt > MAX_RESULT) {
                cnt = MAX_RESULT;
            }
            std::list<std::shared_ptr<GeoAddress>> result;
            for (int i = 0; i < cnt; i++) {
                result.push_back(GeoAddress::Unmarshalling(data));
            }
            OnResults(result);
            break;
        }
        case ERROR_INFO_EVENT: {
            int errCode = data.ReadInt32();
            OnErrorReport(errCode);
            break;
        }
        default: {
            IPCObjectStub::OnRemoteRequest(code, data, reply, option);
            break;
        }
    }
    return 0;
}

void DistrictGeocodeCallback::OnResults(std::list<std::shared_ptr<GeoAddress>> &results)
{
    LBSLOGI(GEO_CONVERT, "DistrictGeocodeCallback::OnResults");
    std::unique_lock<std::mutex> lock(mutex_);
    result_ = results;
    ready_ = true;
    condition_.notify_all();
}

void DistrictGeocodeCallback::OnErrorReport(const int errorCode)
{
    LBSLOGD(GEO_CONVERT, "DistrictGeocodeCallback::OnErrorReport, errCode = %{public}d", errorCode);
    std::unique_lock<std::mutex> lock(mutex_);
    ready_ = true;
    condition_.notify_all();
}

bool DistrictGeocodeCallback::WaitForResult(int timeoutSeconds)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return condition_.wait_for(lock, std::chrono::milliseconds(timeoutSeconds),
        [this]() { return ready_; });
}

std::list<std::shared_ptr<GeoAddress>> DistrictGeocodeCallback::GetResult()
{
    std::unique_lock<std::mutex> lock(mutex_);
    condition_.wait(lock, [this]() { return ready_; });
    return result_;
}

} // namespace Location
} // namespace OHOS