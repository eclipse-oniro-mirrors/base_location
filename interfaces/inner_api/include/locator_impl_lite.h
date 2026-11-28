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
#ifndef LOCATOR_IMPL_LITE_H
#define LOCATOR_IMPL_LITE_H

#include "request_config.h"
#include "i_locator_callback.h"
#include "constant_definition.h"

#include <singleton.h>
#include "iremote_object.h"
#include "iremote_proxy.h"
#include "iremote_broker.h"
#include "ilocator_service.h"
#include "system_ability_status_change_stub.h"
#include "location_data_manager.h"

namespace OHOS {
namespace Location {
class ICallbackResumeManager {
public:
    virtual ~ICallbackResumeManager() = default;
    virtual void ResumeCallback() = 0;
};

class LocatorSystemAbilityListener : public SystemAbilityStatusChangeStub {
public:
    void OnAddSystemAbility(int32_t systemAbilityId, const std::string& deviceId) override;
    void OnRemoveSystemAbility(int32_t systemAbilityId, const std::string& deviceId) override;
private:
    bool needResume_ = false;
    std::mutex mutex_;
};

class CallbackResumeManager : public ICallbackResumeManager {
public:
    CallbackResumeManager() = default;
    ~CallbackResumeManager() = default;
    void ResumeCallback() override;
private:
    void ResumeLocating();
};

class LocatorImplLite {
public:
    static std::shared_ptr<LocatorImplLite> GetInstance();
    explicit LocatorImplLite();
    ~LocatorImplLite();

    /**
     * @brief Obtain current location switch status.
     *
     * @return Returns true if the location switch on, returns false otherwise.
     */
    bool IsLocationEnabled();

    /**
     * @brief Subscribe location switch changed.
     *
     * @param callback Indicates the callback for reporting the location switch status.
     * @return Return ERRCODE_SUCCESS if the registration is successful.
     */
    LocationErrCode RegisterSwitchCallbackV9(const sptr<IRemoteObject>& callback);

    /**
     * @brief Unsubscribe location switch changed.
     *
     * @param callback Indicates the callback for reporting the location switch status.
     * @return Return ERRCODE_SUCCESS if the deregistration is successful.
     */
    LocationErrCode UnregisterSwitchCallbackV9(const sptr<IRemoteObject>& callback);

    /**
     * @brief Subscribe location changed.
     *
     * @param requestConfig Indicates the location request parameters.
     * @param callback Indicates the callback for reporting the location result.
     */
    void StartLocating(std::unique_ptr<RequestConfig>& requestConfig,
        sptr<ILocatorCallback>& callback);

    /**
     * @brief Unsubscribe location changed.
     *
     * @param callback Indicates the callback for reporting the location result.
     */
    void StopLocating(sptr<ILocatorCallback>& callback);

    /**
     * @brief Subscribe location changed.
     *
     * @param requestConfig Indicates the location request parameters.
     * @param callback Indicates the callback for reporting the location result.
     * @return Returns ERRCODE_SUCCESS if subscribe location changed succeed.
     */
    LocationErrCode StartLocatingV9(std::unique_ptr<RequestConfig>& requestConfig,
        sptr<ILocatorCallback>& callback);

    /**
     * @brief Unsubscribe location changed.
     *
     * @param callback Indicates the callback for reporting the location result.
     * @return Returns ERRCODE_SUCCESS if Unsubscribe location changed succeed.
     */
    LocationErrCode StopLocatingV9(sptr<ILocatorCallback>& callback);

    sptr<ILocatorService> GetProxy();
    bool IsLocationCallbackRegistered(const sptr<ILocatorCallback>& callback);
    void ResetLocatorProxy(const wptr<IRemoteObject> &remote);
    bool HasGnssNetworkRequest();
    void AddLocationCallBack(std::unique_ptr<RequestConfig>& requestConfig, sptr<ILocatorCallback>& callback);
    void RemoveLocationCallBack(sptr<ILocatorCallback>& callback);
    void SetIsServerExist(bool isServerExist);

private:
    class LocatorDeathRecipient : public IRemoteObject::DeathRecipient {
    public:
        explicit LocatorDeathRecipient(LocatorImplLite &impl) : impl_(impl) {}
        ~LocatorDeathRecipient() override = default;
        void OnRemoteDied(const wptr<IRemoteObject> &remote) override
        {
            impl_.ResetLocatorProxy(remote);
        }
    private:
        LocatorImplLite &impl_;
    };

private:
    bool IsCallbackResuming();
    void UpdateCallbackResumingState(bool state);
    void UnLoad();

    sptr<ILocatorService> client_ { nullptr };
    sptr<IRemoteObject::DeathRecipient> recipient_ { nullptr };
    LocationDataManager* locationDataManager_ { nullptr };
    bool isServerExist_ = false;
    bool isCallbackResuming_ = false;
    std::mutex mutex_;
    std::mutex resumeMutex_;
    static std::mutex locatorMutex_;
    static std::shared_ptr<LocatorImplLite> instance_;
    sptr<ISystemAbilityStatusChange> saStatusListener_ =
        sptr<LocatorSystemAbilityListener>(new LocatorSystemAbilityListener());
};

}  // namespace Location
}  // namespace OHOS
#endif // LOCATOR_IMPL_H
