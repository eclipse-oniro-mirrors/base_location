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

#ifndef LOCATION_CONTEXT_CHANGE_CALLBACK_NAPI_H
#define LOCATION_CONTEXT_CHANGE_CALLBACK_NAPI_H

#include <map>
#include <mutex>
#include <string>

#include "iremote_stub.h"
#include "message_parcel.h"
#include "message_option.h"
#include "napi/native_api.h"
#include "uv.h"

#include "i_location_context_change_callback.h"
#include "location_log.h"
#include "constant_definition.h"

namespace OHOS {
namespace Location {
bool FindLocationContextChangeCallback(napi_ref cb);
void DeleteLocationContextChangeCallback(napi_ref cb);
class LocationContextChangeCallbackNapi : public IRemoteStub<ILocationContextChangeCallback> {
public:
    LocationContextChangeCallbackNapi();
    virtual ~LocationContextChangeCallbackNapi();
    virtual int OnRemoteRequest(
        uint32_t code, MessageParcel& data, MessageParcel& reply, MessageOption& option) override;
    void OnLocationContextChange(int32_t contextType,
        const std::map<std::string, std::string>& additionsMap) override;
    bool Send(int32_t contextType, const std::map<std::string, std::string>& additionsMap);
    void SetEnv(const napi_env& env);
    void SetCallback(const napi_ref& handlerCb);
    void DeleteHandler();
    void UvQueueWork(uv_loop_s* loop, uv_work_t* work);

    template <typename T>
    bool InitContext(T* context)
    {
        if (context == nullptr) {
            LBSLOGE(LOCATOR_CALLBACK, "context == nullptr.");
            return false;
        }
        context->env = env_;
        context->callback[SUCCESS_CALLBACK] = handlerCb_;
        return true;
    }
private:
    napi_env env_;
    napi_ref handlerCb_;
    std::mutex mutex_;
};
} // namespace Location
} // namespace OHOS
#endif // LOCATION_CONTEXT_CHANGE_CALLBACK_NAPI_H
