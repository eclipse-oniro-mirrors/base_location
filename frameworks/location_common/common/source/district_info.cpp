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

#include "district_info.h"

namespace OHOS {
namespace Location {

bool DistrictInfo::Marshalling(Parcel& parcel) const
{
    parcel.WriteString16(Str8ToStr16(locale_));
    parcel.WriteString16(Str8ToStr16(countryCode_));
    parcel.WriteString16(Str8ToStr16(countryName_));
    parcel.WriteString16(Str8ToStr16(administrativeArea_));
    parcel.WriteString16(Str8ToStr16(subAdministrativeArea_));
    parcel.WriteString16(Str8ToStr16(locality_));
    parcel.WriteString16(Str8ToStr16(subLocality_));
    return true;
}

std::shared_ptr<DistrictInfo> DistrictInfo::Unmarshalling(Parcel& parcel)
{
    auto info = std::make_shared<DistrictInfo>();
    info->ReadFromParcel(parcel);
    return info;
}

void DistrictInfo::ReadFromParcel(Parcel& parcel)
{
    locale_ = Str16ToStr8(parcel.ReadString16());
    countryCode_ = Str16ToStr8(parcel.ReadString16());
    countryName_ = Str16ToStr8(parcel.ReadString16());
    administrativeArea_ = Str16ToStr8(parcel.ReadString16());
    subAdministrativeArea_ = Str16ToStr8(parcel.ReadString16());
    locality_ = Str16ToStr8(parcel.ReadString16());
    subLocality_ = Str16ToStr8(parcel.ReadString16());
}

} // namespace Location
} // namespace OHOS