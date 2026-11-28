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

#ifndef DISTRICT_INFO_H
#define DISTRICT_INFO_H

#include <string>
#include <parcel.h>
#include "string_ex.h"

namespace OHOS {
namespace Location {

class DistrictInfo : public Parcelable {
public:
    DistrictInfo() = default;
    ~DistrictInfo() = default;
    bool Marshalling(Parcel& parcel) const;
    static std::shared_ptr<DistrictInfo> Unmarshalling(Parcel& parcel);
    void ReadFromParcel(Parcel& parcel);
    inline std::string GetLocale() const
    {
        return locale_;
    }

    inline void SetLocale(std::string locale)
    {
        locale_ = locale;
    }
    inline std::string GetCountryCode() const
    {
        return countryCode_;
    }

    inline void SetCountryCode(std::string countryCode)
    {
        countryCode_ = countryCode;
    }
    inline std::string GetCountryName() const
    {
        return countryName_;
    }

    inline void SetCountryName(std::string countryName)
    {
        countryName_ = countryName;
    }
    inline std::string GetAdministrativeArea() const
    {
        return administrativeArea_;
    }

    inline void SetAdministrativeArea(std::string administrativeArea)
    {
        administrativeArea_ = administrativeArea;
    }
    inline std::string GetSubAdministrativeArea() const
    {
        return subAdministrativeArea_;
    }

    inline void SetSubAdministrativeArea(std::string subAdministrativeArea)
    {
        subAdministrativeArea_ = subAdministrativeArea;
    }
    inline std::string GetLocality() const
    {
        return locality_;
    }

    inline void SetLocality(std::string locality)
    {
        locality_ = locality;
    }
    inline std::string GetSubLocality() const
    {
        return subLocality_;
    }

    inline void SetSubLocality(std::string subLocality)
    {
        subLocality_ = subLocality;
    }
    
    inline bool IsEmpty()
    {
        return (GetLocale() == "" && GetCountryCode() == ""
          && GetCountryName() == "" && GetAdministrativeArea() == ""
          && GetSubAdministrativeArea() == "" && GetLocality() == ""
          && GetSubLocality() == "");
    }
private:
    std::string locale_ = "";
    std::string countryCode_ = "";
    std::string countryName_ = "";
    std::string administrativeArea_ = "";
    std::string subAdministrativeArea_ = "";
    std::string locality_ = "";
    std::string subLocality_ = "";
};

} // namespace Location
} // namespace OHOS
#endif // DISTRICT_INFO_H