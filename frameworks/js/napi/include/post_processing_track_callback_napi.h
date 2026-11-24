/*
 * Copyright (C) 2026 Huawei Device Co., Ltd.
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
 
#ifndef POST_PROCESSING_TRACK_CALLBACK_NAPI_H
#define POST_PROCESSING_TRACK_CALLBACK_NAPI_H
#include "iremote_stub.h"
#include "ipost_processing_track_callback.h"
#include "constant_definition.h"
#include <cJSON.h>
 
namespace OHOS {
namespace Location {
class PostProcessingTrackCallbackNapi : public IRemoteStub<IPostProcessingTrackCallback> {
public:
    PostProcessingTrackCallbackNapi();
    ~PostProcessingTrackCallbackNapi();
    int32_t OnRemoteRequest(uint32_t code,
        MessageParcel &data, MessageParcel &reply, MessageOption &option) override;
    void OnTrackReport(const std::vector<std::shared_ptr<Location>> &results) override;
    void OnErrorReport(const int32_t errorCode) override;
    void Wait();
    std::vector<std::shared_ptr<Location>> GetResult();
    ErrCode GetErrorCode();
    int32_t ParseSkiingSessionFromAshmem(MessageParcel& data,
        std::vector<std::shared_ptr<Location>>& locations);
    bool ParseLocationFromBuffer(const char* buffer, size_t& offset,
        size_t ashmemSize, std::shared_ptr<Location>& location);
private:
    cJSON* ParseJsonRoot(const std::string& jsonString);
    int32_t ValidateAndParseArray(cJSON* root, std::vector<std::shared_ptr<Location>>& locations);
    int32_t ParseFirstPointFromItem(cJSON* item, std::shared_ptr<Location>& location);
    int32_t ReadAshmemToString(sptr<Ashmem>& ashmem, std::string& jsonString);
    bool ready_ = false;
    ErrCode errorCode_ = ERRCODE_SUCCESS;
    std::vector<std::shared_ptr<Location>> result_;
    std::mutex mutex_;
    std::condition_variable condition_;
};
} // namespace Location
} // namespace OHOS
#endif // POST_PROCESSING_TRACK_CALLBACK_NAPI_H