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

#include "location_context_change_event.h"

#include "string_ex.h"

namespace OHOS {
namespace Location {

bool LocationContextChangeEvent::Marshalling(Parcel& parcel) const
{
    if (additionsMap_.size() > static_cast<size_t>(MAX_ADDITIONS_MAP_SIZE)) {
        return false;
    }
    if (!parcel.WriteInt32(contextType_)) {
        return false;
    }
    if (!parcel.WriteInt32(static_cast<int32_t>(additionsMap_.size()))) {
        return false;
    }
    for (const auto& [key, value] : additionsMap_) {
        if (!parcel.WriteString16(Str8ToStr16(key)) ||
            !parcel.WriteString16(Str8ToStr16(value))) {
            return false;
        }
    }
    return true;
}

LocationContextChangeEvent* LocationContextChangeEvent::Unmarshalling(Parcel& parcel)
{
    LocationContextChangeEvent* event = new LocationContextChangeEvent();
    event->ReadFromParcel(parcel);
    return event;
}

std::shared_ptr<LocationContextChangeEvent> LocationContextChangeEvent::UnmarshallingShared(Parcel& parcel)
{
    auto event = std::make_shared<LocationContextChangeEvent>();
    event->ReadFromParcel(parcel);
    return event;
}

void LocationContextChangeEvent::ReadFromParcel(Parcel& parcel)
{
    contextType_ = parcel.ReadInt32();
    int32_t mapSize = parcel.ReadInt32();
    additionsMap_.clear();
    if (mapSize > 0 && mapSize <= MAX_ADDITIONS_MAP_SIZE) {
        for (int32_t i = 0; i < mapSize; i++) {
            std::string key = Str16ToStr8(parcel.ReadString16());
            std::string value = Str16ToStr8(parcel.ReadString16());
            if (key.empty()) {
                continue;
            }
            additionsMap_[key] = value;
        }
    }
}

} // namespace Location
} // namespace OHOS
