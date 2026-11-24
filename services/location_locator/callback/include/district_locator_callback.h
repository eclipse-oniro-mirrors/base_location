/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#ifndef DISTRICT_LOCATOR_CALLBACK_H
#define DISTRICT_LOCATOR_CALLBACK_H

#include "iremote_stub.h"
#include "i_locator_callback.h"
#include "location.h"
#include <mutex>
#include <condition_variable>
#include <memory>

namespace OHOS {
namespace Location {
class DistrictLocatorCallback : public IRemoteStub<ILocatorCallback> {
public:
    int32_t OnRemoteRequest(uint32_t code,
        MessageParcel &data, MessageParcel &reply, MessageOption &option) override;
    void OnLocationReport(const std::unique_ptr<Location>& location) override;
    void OnLocatingStatusChange(const int status) override;
    void OnErrorReport(const int errorCode) override;
    bool WaitForResult(int timeoutMilliseconds);
    std::unique_ptr<Location> GetLocation();
    int GetErrorCode() const;

private:
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    bool ready_ = false;
    std::unique_ptr<Location> location_;
    int errorCode_ = 0;
};
} // namespace Location
} // namespace OHOS
#endif // DISTRICT_LOCATOR_CALLBACK_H