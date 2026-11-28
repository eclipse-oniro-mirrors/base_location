/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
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
#include "post_processing_track_callback_napi.h"
 
#include "ipc_skeleton.h"
#include "napi/native_common.h"
 
#include "common_utils.h"
#include "location_log.h"
#include "napi_util.h"
#include <cstring>
#include <thread>
 
namespace OHOS {
namespace Location {
const int SESSION_TIME_OUT = 30;
constexpr int PROCESS_MSG_PER_SEC = 300;
// SKIING_LOCATION_KEY is provided for third parties and cannot be modified.
const std::string SKIING_LOCATION_KEY = "skiingModeLocations:";

PostProcessingTrackCallbackNapi::PostProcessingTrackCallbackNapi()
{}
 
PostProcessingTrackCallbackNapi::~PostProcessingTrackCallbackNapi()
{}
 
int PostProcessingTrackCallbackNapi::OnRemoteRequest(
    uint32_t code, MessageParcel& data, MessageParcel& reply, MessageOption& option)
{
    LBSLOGI(SKIING_SESSION_MANAGER, "PostProcessingTrackCallbackNapi::OnRemoteRequest cmd = %{public}d", code);
    if (data.ReadInterfaceToken() != GetDescriptor()) {
        LBSLOGE(SKIING_SESSION_MANAGER, "invalid token.");
        return -1;
    }
    switch (code) {
        case RECEIVE_TRACK_EVENT: {
            std::vector<std::shared_ptr<Location>> locations;
            int32_t errorCode = ParseSkiingSessionFromAshmem(data, locations);
            if (errorCode != ERRCODE_SUCCESS) {
                OnErrorReport(errorCode);
                break;
            }
            OnTrackReport(locations);
            break;
        }
        case ERROR_INFO_EVENT: {
            int32_t errCode = data.ReadInt32();
            OnErrorReport(errCode);
            break;
        }
        default: {
            IPCObjectStub::OnRemoteRequest(code, data, reply, option);
            break;
        }
    }
    return 0;
}

void PostProcessingTrackCallbackNapi::OnTrackReport(
    const std::vector<std::shared_ptr<Location>> &results)
{
    LBSLOGI(SKIING_SESSION_MANAGER, "PostProcessingTrackCallbackNapi::locations size: %{public}zu", results.size());
    std::unique_lock<std::mutex> uniqueLock(mutex_);
    result_ = results;
    errorCode_ = ERRCODE_SUCCESS;
    ready_ = true;
    condition_.notify_all();
}

void PostProcessingTrackCallbackNapi::OnErrorReport(const int32_t errorCode)
{
    LBSLOGI(POI, "OnErrorReport errorCode:%{public}d", errorCode);
    std::unique_lock<std::mutex> uniqueLock(mutex_);
    errorCode_ = errorCode;
    ready_ = true;
    condition_.notify_all();
}

void PostProcessingTrackCallbackNapi::Wait()
{
    std::unique_lock<std::mutex> lock(mutex_);
    condition_.wait_for(lock, std::chrono::seconds(SESSION_TIME_OUT), [this]() { return ready_; });
}

std::vector<std::shared_ptr<Location>> PostProcessingTrackCallbackNapi::GetResult()
{
    std::unique_lock<std::mutex> lock(mutex_);
    return result_;
}

ErrCode PostProcessingTrackCallbackNapi::GetErrorCode()
{
    std::unique_lock<std::mutex> lock(mutex_);
    return errorCode_;
}

int32_t PostProcessingTrackCallbackNapi::ParseSkiingSessionFromAshmem(MessageParcel& data,
    std::vector<std::shared_ptr<Location>>& locations)
{
    data.ReadInt32();
    sptr<Ashmem> ashmem = data.ReadAshmem();
    if (ashmem == nullptr) {
        LBSLOGE(SKIING_SESSION_MANAGER, "RECEIVE_TRACK_EVENT ashmem is nullptr");
        return ERRCODE_LOCATING_FAIL;
    }
    std::string jsonString;
    int32_t ret = ReadAshmemToString(ashmem, jsonString);
    if (ret != ERRCODE_SUCCESS) {
        ashmem->CloseAshmem();
        return ERRCODE_LOCATING_FAIL;
    }
    cJSON* root = ParseJsonRoot(jsonString);
    if (root == nullptr) {
        ashmem->UnmapAshmem();
        ashmem->CloseAshmem();
        return ERRCODE_LOCATING_FAIL;
    }
    ret = ValidateAndParseArray(root, locations);
    cJSON_Delete(root);
    ashmem->UnmapAshmem();
    ashmem->CloseAshmem();
    if (ret != ERRCODE_SUCCESS) {
        return ERRCODE_LOCATING_FAIL;
    }
    LBSLOGI(SKIING_SESSION_MANAGER, "ParseSkiingSessionFromAshmem exit, locationsSize=%{public}zu",
        locations.size());
    return ERRCODE_SUCCESS;
}

int32_t PostProcessingTrackCallbackNapi::ReadAshmemToString(sptr<Ashmem>& ashmem, std::string& jsonString)
{
    if (!ashmem->MapReadOnlyAshmem()) {
        LBSLOGE(SKIING_SESSION_MANAGER, "RECEIVE_TRACK_EVENT map failed");
        return ERRCODE_LOCATING_FAIL;
    }
    int ashmemSize = ashmem->GetAshmemSize();
    const char* buffer = static_cast<const char*>(ashmem->ReadFromAshmem(ashmemSize, 0));
    if (buffer == nullptr) {
        LBSLOGE(SKIING_SESSION_MANAGER, "ReadAshmemToString ReadFromAshmem failed");
        ashmem->UnmapAshmem();
        return ERRCODE_LOCATING_FAIL;
    }
    jsonString.assign(buffer, ashmemSize);
    return ERRCODE_SUCCESS;
}

cJSON* PostProcessingTrackCallbackNapi::ParseJsonRoot(const std::string& jsonString)
{
    cJSON* root = cJSON_Parse(jsonString.c_str());
    if (root == nullptr) {
        LBSLOGE(SKIING_SESSION_MANAGER, "ParseJsonRoot cJSON parse failed");
        return nullptr;
    }
    if (!cJSON_IsArray(root)) {
        LBSLOGE(SKIING_SESSION_MANAGER, "ParseJsonRoot root is not array");
        cJSON_Delete(root);
        return nullptr;
    }
    return root;
}

int32_t PostProcessingTrackCallbackNapi::ValidateAndParseArray(cJSON* root,
    std::vector<std::shared_ptr<Location>>& locations)
{
    int arraySize = cJSON_GetArraySize(root);
    if (arraySize > MAX_SKIING_INFO_LENGTH) {
        LBSLOGE(SKIING_SESSION_MANAGER, "arraySize %{public}d over MaxLimit %{public}d",
            arraySize, MAX_SKIING_INFO_LENGTH);
        return ERRCODE_LOCATING_FAIL;
    }
    auto start = std::chrono::steady_clock::now();
    int processedCount = 0;
    for (int i = 0; i < arraySize; i++) {
        if (processedCount > 0 && processedCount % PROCESS_MSG_PER_SEC == 0) {
            auto elapsed = std::chrono::steady_clock::now() - start;
            if (elapsed < std::chrono::seconds(1)) {
                std::this_thread::sleep_for(std::chrono::seconds(1) - elapsed);
            }
            start = std::chrono::steady_clock::now();
        }
        cJSON* item = cJSON_GetArrayItem(root, i);
        if (item == nullptr) {
            continue;
        }
        std::shared_ptr<Location> location = std::make_shared<Location>();
        int32_t ret = ParseFirstPointFromItem(item, location);
        if (ret == ERRCODE_SUCCESS && location != nullptr) {
            char* itemStr = cJSON_PrintUnformatted(item);
            if (itemStr) {
                std::string result(itemStr);
                std::vector<std::string> additions = location->GetAdditions();
                additions.push_back(SKIING_LOCATION_KEY + result);
                location->SetAdditions(additions, false);
                free(itemStr);
            }
            locations.push_back(location);
        }
        processedCount++;
    }
    return ERRCODE_SUCCESS;
}
int32_t PostProcessingTrackCallbackNapi::ParseFirstPointFromItem(cJSON* item,
    std::shared_ptr<Location>& location)
{
    cJSON* points = cJSON_GetObjectItem(item, "points");
    if (points == nullptr || !cJSON_IsArray(points) || cJSON_GetArraySize(points) == 0) {
        return ERRCODE_LOCATING_FAIL;
    }
    cJSON* firstPoint = cJSON_GetArrayItem(points, 0);
    if (firstPoint == nullptr) {
        return ERRCODE_LOCATING_FAIL;
    }
    cJSON* timeItem = cJSON_GetObjectItem(firstPoint, "timeStamp");
    if (!timeItem || !cJSON_IsNumber(timeItem)) {
        return ERRCODE_LOCATING_FAIL;
    }
    location->SetTimeStamp(static_cast<int64_t>(timeItem->valuedouble));
    cJSON* latItem = cJSON_GetObjectItem(firstPoint, "latitude");
    if (!latItem || !cJSON_IsNumber(latItem)) {
        return ERRCODE_LOCATING_FAIL;
    }
    location->SetLatitude(latItem->valuedouble);
    cJSON* lonItem = cJSON_GetObjectItem(firstPoint, "longitude");
    if (!lonItem || !cJSON_IsNumber(lonItem)) {
        return ERRCODE_LOCATING_FAIL;
    }
    location->SetLongitude(lonItem->valuedouble);
    cJSON* altItem = cJSON_GetObjectItem(firstPoint, "altitude");
    if (!altItem || !cJSON_IsNumber(altItem)) {
        return ERRCODE_LOCATING_FAIL;
    }
    location->SetAltitude(altItem->valuedouble);
    cJSON* accItem = cJSON_GetObjectItem(firstPoint, "accuracy");
    if (!accItem || !cJSON_IsNumber(accItem)) {
        return ERRCODE_LOCATING_FAIL;
    }
    location->SetAccuracy(accItem->valuedouble);
    cJSON* spdItem = cJSON_GetObjectItem(firstPoint, "speed");
    if (!spdItem || !cJSON_IsNumber(spdItem)) {
        return ERRCODE_LOCATING_FAIL;
    }
    location->SetSpeed(spdItem->valuedouble);
    cJSON* dirItem = cJSON_GetObjectItem(firstPoint, "direction");
    if (!dirItem || !cJSON_IsNumber(dirItem)) {
        return ERRCODE_LOCATING_FAIL;
    }
    location->SetDirection(dirItem->valuedouble);
    return ERRCODE_SUCCESS;
}

} // namespace Location
} // namespace OHOS