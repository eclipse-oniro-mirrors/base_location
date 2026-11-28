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

#include "location_context_change_callback_napi.h"

#include <vector>

#include "string_ex.h"

#include "location_context_change_event.h"
#include "location_log.h"
#include "napi_util.h"

namespace OHOS {
namespace Location {
namespace {
struct LocationContextChangeContext {
    napi_env env = nullptr;
    napi_ref callback[1] = { nullptr };
    int32_t contextType = 0;
    std::map<std::string, std::string> additionsMap;
};

std::map<std::string, std::string> ParseAdditionsMap(MessageParcel& data)
{
    std::map<std::string, std::string> additionsMap;
    int32_t mapSize = data.ReadInt32();
    if (mapSize <= 0 || mapSize > LocationContextChangeEvent::MAX_ADDITIONS_MAP_SIZE) {
        return additionsMap;
    }
    for (int32_t i = 0; i < mapSize; i++) {
        std::string key = Str16ToStr8(data.ReadString16());
        std::string value = Str16ToStr8(data.ReadString16());
        if (key.empty()) {
            continue;
        }
        additionsMap[key] = value;
    }
    return additionsMap;
}
} // namespace

static std::mutex g_regCallbackMutex;
static std::vector<napi_ref> g_registerCallbacks;

bool FindLocationContextChangeCallback(napi_ref cb)
{
    std::unique_lock<std::mutex> guard(g_regCallbackMutex);
    auto iter = std::find(g_registerCallbacks.begin(), g_registerCallbacks.end(), cb);
    if (iter == g_registerCallbacks.end()) {
        return false;
    }
    return true;
}

void DeleteLocationContextChangeCallback(napi_ref cb)
{
    std::unique_lock<std::mutex> guard(g_regCallbackMutex);
    for (auto iter = g_registerCallbacks.begin(); iter != g_registerCallbacks.end(); iter++) {
        if (*iter == cb) {
            iter = g_registerCallbacks.erase(iter);
            break;
        }
    }
}

LocationContextChangeCallbackNapi::LocationContextChangeCallbackNapi()
{
    env_ = nullptr;
    handlerCb_ = nullptr;
}

LocationContextChangeCallbackNapi::~LocationContextChangeCallbackNapi()
{
}

int LocationContextChangeCallbackNapi::OnRemoteRequest(
    uint32_t code, MessageParcel& data, MessageParcel& reply, MessageOption& option)
{
    LBSLOGD(LOCATOR_CALLBACK, "LocationContextChangeCallbackNapi::OnRemoteRequest, code=%{public}u", code);
    if (data.ReadInterfaceToken() != GetDescriptor()) {
        LBSLOGE(LOCATOR_CALLBACK, "LocationContextChangeCallbackNapi: invalid token.");
        return -1;
    }
    switch (code) {
        case ILocationContextChangeCallback::ON_LOCATION_CONTEXT_CHANGE_EVENT: {
            int32_t contextType = data.ReadInt32();
            std::map<std::string, std::string> additionsMap = ParseAdditionsMap(data);
            OnLocationContextChange(contextType, additionsMap);
            break;
        }
        default: {
            IPCObjectStub::OnRemoteRequest(code, data, reply, option);
            break;
        }
    }
    return 0;
}

void LocationContextChangeCallbackNapi::OnLocationContextChange(int32_t contextType,
    const std::map<std::string, std::string>& additionsMap)
{
    LBSLOGD(LOCATOR_CALLBACK, "LocationContextChangeCallbackNapi::OnLocationContextChange, type=%{public}d",
        contextType);
    Send(contextType, additionsMap);
}

bool LocationContextChangeCallbackNapi::Send(int32_t contextType,
    const std::map<std::string, std::string>& additionsMap)
{
    std::unique_lock<std::mutex> guard(mutex_);
    uv_loop_s* loop = nullptr;
    if (env_ == nullptr) {
        LBSLOGE(LOCATOR_CALLBACK, "env_ == nullptr.");
        return false;
    }
    if (handlerCb_ == nullptr) {
        LBSLOGE(LOCATOR_CALLBACK, "handler is nullptr.");
        return false;
    }
    NAPI_CALL_BASE(env_, napi_get_uv_event_loop(env_, &loop), false);
    if (loop == nullptr) {
        LBSLOGE(LOCATOR_CALLBACK, "loop == nullptr.");
        return false;
    }
    uv_work_t* work = new (std::nothrow) uv_work_t;
    if (work == nullptr) {
        LBSLOGE(LOCATOR_CALLBACK, "work == nullptr.");
        return false;
    }
    auto context = new (std::nothrow) LocationContextChangeContext;
    if (context == nullptr) {
        LBSLOGE(LOCATOR_CALLBACK, "context == nullptr.");
        delete work;
        return false;
    }
    if (!InitContext(context)) {
        LBSLOGE(LOCATOR_CALLBACK, "InitContext fail");
        delete work;
        delete context;
        return false;
    }
    context->contextType = contextType;
    context->additionsMap = additionsMap;
    work->data = context;
    UvQueueWork(loop, work);
    return true;
}

static void InvokeLocationContextCallback(LocationContextChangeContext* context, napi_value jsEvent)
{
    if (context->callback[0] == nullptr) {
        return;
    }
    napi_value undefined;
    napi_value handler = nullptr;
    if (napi_get_undefined(context->env, &undefined) != napi_ok) {
        LBSLOGE(LOCATOR_CALLBACK, "get undefined failed");
        return;
    }
    if (napi_get_reference_value(context->env, context->callback[SUCCESS_CALLBACK], &handler) != napi_ok) {
        LBSLOGE(LOCATOR_CALLBACK, "get reference value failed");
        return;
    }
    if (handler == nullptr) {
        LBSLOGE(LOCATOR_CALLBACK, "handler is nullptr");
        return;
    }
    if (napi_call_function(context->env, nullptr, handler, 1, &jsEvent, &undefined) != napi_ok) {
        LBSLOGE(LOCATOR_CALLBACK, "Report event failed");
    }
}

static LocationContextChangeContext* PrepareLocationContextWork(uv_work_t* work)
{
    if (work == nullptr) {
        LBSLOGE(LOCATOR_CALLBACK, "work is nullptr!");
        return nullptr;
    }
    auto context = static_cast<LocationContextChangeContext*>(work->data);
    if (context == nullptr) {
        LBSLOGE(LOCATOR_CALLBACK, "context is nullptr!");
        delete work;
        return nullptr;
    }
    if (context->env == nullptr) {
        LBSLOGE(LOCATOR_CALLBACK, "context env is nullptr!");
        delete context;
        delete work;
        return nullptr;
    }
    if (!FindLocationContextChangeCallback(context->callback[0])) {
        LBSLOGE(LOCATOR_CALLBACK, "no valid callback");
        delete context;
        delete work;
        return nullptr;
    }
    return context;
}

void LocationContextChangeCallbackNapi::UvQueueWork(uv_loop_s* loop, uv_work_t* work)
{
    uv_queue_work_internal(
        loop,
        work,
        [](uv_work_t* work) {},
        [](uv_work_t* work, int status) {
            napi_handle_scope scope = nullptr;
            auto context = PrepareLocationContextWork(work);
            if (context == nullptr) {
                return;
            }
            NAPI_CALL_RETURN_VOID(context->env, napi_open_handle_scope(context->env, &scope));
            if (scope == nullptr) {
                LBSLOGE(LOCATOR_CALLBACK, "scope is nullptr");
                delete context;
                delete work;
                return;
            }
            napi_value jsEvent;
            CHK_NAPI_ERR_CLOSE_SCOPE(context->env, napi_create_object(context->env, &jsEvent),
                scope, context, work);
            CHK_NAPI_ERR_CLOSE_SCOPE(context->env,
                SetValueInt32(context->env, "contextType", context->contextType, jsEvent),
                scope, context, work);
            napi_value additionsMap = CreateJsMap(context->env, context->additionsMap);
            if (additionsMap == nullptr) {
                DELETE_SCOPE_CONTEXT_WORK(context->env, scope, context, work);
                return;
            }
            CHK_NAPI_ERR_CLOSE_SCOPE(context->env,
                napi_set_named_property(context->env, jsEvent, "additionsMap", additionsMap),
                scope, context, work);
            InvokeLocationContextCallback(context, jsEvent);
            napi_close_handle_scope(context->env, scope);
            delete context;
            delete work;
        }, "locationContextChangeCallback");
}

void LocationContextChangeCallbackNapi::SetEnv(const napi_env& env)
{
    std::unique_lock<std::mutex> guard(mutex_);
    env_ = env;
}

void LocationContextChangeCallbackNapi::SetCallback(const napi_ref& handlerCb)
{
    {
        std::unique_lock<std::mutex> guard(mutex_);
        handlerCb_ = handlerCb;
    }
    std::unique_lock<std::mutex> guard(g_regCallbackMutex);
    g_registerCallbacks.emplace_back(handlerCb);
}

void LocationContextChangeCallbackNapi::DeleteHandler()
{
    std::unique_lock<std::mutex> guard(mutex_);
    if (handlerCb_ == nullptr || env_ == nullptr) {
        LBSLOGE(LOCATOR_CALLBACK, "handler or env is nullptr.");
        return;
    }
    DeleteLocationContextChangeCallback(handlerCb_);
    NAPI_CALL_RETURN_VOID(env_, napi_delete_reference(env_, handlerCb_));
    handlerCb_ = nullptr;
}
} // namespace Location
} // namespace OHOS
