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

#ifndef LOCATION_CONTEXT_CHANGE_EVENT_H
#define LOCATION_CONTEXT_CHANGE_EVENT_H

#include <map>
#include <memory>
#include <string>
#include <parcel.h>

#include "location_context_types.h"

namespace OHOS {
namespace Location {

// Location context change event. Align with spec geoLocationManager.d.ts
// LocationContextChangeEvent (26.1.0): { contextType; additionsMap: Map<string,string> }.
class LocationContextChangeEvent : public Parcelable {
public:
    // Upper bound of additionsMap entries to guard against malformed parcel.
    static constexpr int32_t MAX_ADDITIONS_MAP_SIZE = 32;

    LocationContextChangeEvent() = default;
    ~LocationContextChangeEvent() = default;

    bool Marshalling(Parcel& parcel) const override;
    static LocationContextChangeEvent* Unmarshalling(Parcel& parcel);
    static std::shared_ptr<LocationContextChangeEvent> UnmarshallingShared(Parcel& parcel);
    void ReadFromParcel(Parcel& parcel);

    inline int32_t GetContextType() const
    {
        return contextType_;
    }

    inline void SetContextType(int32_t contextType)
    {
        contextType_ = contextType;
    }

    inline const std::map<std::string, std::string>& GetAdditionsMap() const
    {
        return additionsMap_;
    }

    inline void SetAdditionsMap(const std::map<std::string, std::string>& additionsMap)
    {
        additionsMap_ = additionsMap;
    }

private:
    int32_t contextType_ = 0;
    std::map<std::string, std::string> additionsMap_;
};

} // namespace Location
} // namespace OHOS
#endif // LOCATION_CONTEXT_CHANGE_EVENT_H
