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

#ifndef DISTRICT_GEOCODE_CALLBACK_H
#define DISTRICT_GEOCODE_CALLBACK_H

#include <list>
#include <memory>
#include <mutex>
#include <condition_variable>

#include "iremote_stub.h"
#include "message_parcel.h"
#include "message_option.h"
#include "geo_address.h"
#include "i_geocode_callback.h"

namespace OHOS {
namespace Location {

class DistrictGeocodeCallback : public IRemoteStub<IGeocodeCallback> {
public:
    int32_t OnRemoteRequest(uint32_t code,
        MessageParcel &data, MessageParcel &reply, MessageOption &option) override;
    void OnResults(std::list<std::shared_ptr<GeoAddress>> &results) override;
    void OnErrorReport(const int errorCode) override;
    bool WaitForResult(int timeoutMilliseconds);
    std::list<std::shared_ptr<GeoAddress>> GetResult();

private:
    std::mutex mutex_;
    std::condition_variable condition_;
    std::list<std::shared_ptr<GeoAddress>> result_;
    bool ready_ = false;
};

} // namespace Location
} // namespace OHOS
#endif // DISTRICT_GEOCODE_CALLBACK_H