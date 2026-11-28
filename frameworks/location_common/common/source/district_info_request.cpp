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

#include "district_info_request.h"

namespace OHOS {
namespace Location {

bool DistrictInfoRequest::Marshalling(Parcel& parcel) const
{
    parcel.WriteString16(Str8ToStr16(locale_));
    parcel.WriteInt32(timeoutMs_);
    return true;
}

DistrictInfoRequest* DistrictInfoRequest::Unmarshalling(Parcel& parcel)
{
    auto request = new DistrictInfoRequest();
    request->ReadFromParcel(parcel);
    return request;
}

std::shared_ptr<DistrictInfoRequest> DistrictInfoRequest::UnmarshallingShared(Parcel& parcel)
{
    auto request = std::make_shared<DistrictInfoRequest>();
    request->ReadFromParcel(parcel);
    return request;
}

void DistrictInfoRequest::ReadFromParcel(Parcel& parcel)
{
    locale_ = Str16ToStr8(parcel.ReadString16());
    timeoutMs_ = parcel.ReadInt32();
}

} // namespace Location
} // namespace OHOS