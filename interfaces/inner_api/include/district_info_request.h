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

#ifndef DISTRICT_INFO_REQUEST_H
#define DISTRICT_INFO_REQUEST_H

#include <string>
#include <parcel.h>
#include "string_ex.h"
#include "constant_definition.h"

namespace OHOS {
namespace Location {

class DistrictInfoRequest : public Parcelable {
public:
    DistrictInfoRequest() = default;
    ~DistrictInfoRequest() = default;
    bool Marshalling(Parcel& parcel) const;
    static DistrictInfoRequest* Unmarshalling(Parcel& parcel);
    static std::shared_ptr<DistrictInfoRequest> UnmarshallingShared(Parcel& parcel);
    void ReadFromParcel(Parcel& parcel);
    inline std::string GetLocale() const
    {
        return locale_;
    }

    inline void SetLocale(std::string locale)
    {
        locale_ = locale;
    }

    inline int32_t GetTimeoutMs() const
    {
        return timeoutMs_;
    }

    inline void SetTimeoutMs(int32_t timeoutMs)
    {
        timeoutMs_ = timeoutMs;
    }
private:
    std::string locale_ = "";
    std::string country_ = "";
    int32_t timeoutMs_ = DEFAULT_TIMEOUT_5S;
};

} // namespace Location
} // namespace OHOS
#endif // DISTRICT_INFO_REQUEST_H