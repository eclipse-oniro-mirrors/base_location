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

#ifndef LOCATION_CONTEXT_TYPES_H
#define LOCATION_CONTEXT_TYPES_H

namespace OHOS {
namespace Location {

// Location context type. Bitmap format, each bit indicates an event.
// Align with spec geoLocationManager.d.ts LocationContextType (26.1.0).
enum LocationContextType {
    PARKING_AREA = 1
};

// Value range of the "event" key in additionsMap.
// Align with spec ContextChangeEvent (26.1.0).
enum ContextChangeEvent {
    CONTEXT_CHANGE_EVENT_UNKNOWN = 0,
    CONTEXT_CHANGE_EVENT_PARKED = 1,
    CONTEXT_CHANGE_EVENT_DROVE_OFF = 2
};

// Keys of additionsMap.
constexpr const char* LOCATION_CONTEXT_TYPE_KEY = "contextType";
constexpr const char* LOCATION_CONTEXT_EVENT_KEY = "event";
constexpr const char* LOCATION_CONTEXT_LATITUDE_KEY = "latitude";
constexpr const char* LOCATION_CONTEXT_LONGITUDE_KEY = "longitude";
constexpr const char* LOCATION_CONTEXT_ACCURACY_KEY = "accuracy";
constexpr const char* LOCATION_CONTEXT_TIMESTAMP_KEY = "time";
constexpr const char* LOCATION_CONTEXT_SPOT_NUMBER_KEY = "spotNumber";
constexpr const char* LOCATION_CONTEXT_FLOOR_KEY = "floorInfo";
constexpr const char* LOCATION_CONTEXT_GARAGE_NAME_KEY = "locationAddress";
constexpr const char* LOCATION_CONTEXT_PICTURE_URL_KEY = "parkingPictureUrl";
constexpr const char* LOCATION_CONTEXT_FLOOR_ACC_KEY = "floorAcc";
constexpr const char* LOCATION_CONTEXT_GEO_ID_KEY = "geoId";
constexpr const char* LOCATION_CONTEXT_CAR_CONNECTED_KEY = "carConnected";
constexpr const char* LOCATION_CONTEXT_CAREER_MODE_ON_KEY = "careerModeOn";

} // namespace Location
} // namespace OHOS
#endif // LOCATION_CONTEXT_TYPES_H
