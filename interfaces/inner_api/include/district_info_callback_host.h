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

#ifndef DISTRICT_INFO_CALLBACK_HOST_H
#define DISTRICT_INFO_CALLBACK_HOST_H

#include "i_district_info_callback.h"
#include "iremote_stub.h"
#include "message_parcel.h"
#include "message_option.h"
#include "district_info.h"

namespace OHOS {
namespace Location {
class DistrictInfoCallbackHost : public IRemoteStub<IDistrictInfoCallback> {
public:
    int32_t OnRemoteRequest(uint32_t code,
        MessageParcel &data, MessageParcel &reply, MessageOption &option) override;
    void OnDistrictInfoResult(DistrictInfo& info) override;
    bool WaitForResult(int timeoutMs);
    DistrictInfo GetResult();
    int GetErrorCode() const;
private:
    bool ready_ = false;
    DistrictInfo info_;
    int errorCode_ = 0;
    std::mutex mutex_;
    std::condition_variable condition_;
};
} // namespace Location
} // namespace OHOS
#endif // DISTRICT_INFO_CALLBACK_HOST_H