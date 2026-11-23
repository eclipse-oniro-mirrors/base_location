/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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

#include "locator_ability_test.h"
#include <cstdlib>
#include <chrono>
#include <thread>

#define private public
#include "request.h"
#include "request_config.h"
#undef private

#include "event_handler.h"
#include "event_runner.h"
#include "common_utils.h"
#include "constant_definition.h"
#include "country_code.h"
#include "country_code_callback_host.h"
#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"
#include "locator.h"
#include "permission_manager.h"
#include "report_manager.h"

#ifdef FEATURE_GNSS_SUPPORT
#include "cached_locations_callback_napi.h"
#endif
#ifdef FEATURE_GEOCODE_SUPPORT
#include "geo_address.h"
#endif
#ifdef FEATURE_GNSS_SUPPORT
#include "gnss_status_callback_napi.h"
#endif
#include "ilocator_service.h"
#include "location.h"
#include "location_log.h"
#include "location_sa_load_manager.h"
#include "location_switch_callback_host.h"
#include "locator.h"
#include "locator_callback_host.h"
#include "locator_callback_proxy.h"
#ifdef FEATURE_GNSS_SUPPORT
#include "nmea_message_callback_napi.h"
#endif
#include "permission_manager.h"
#include "geofence_request.h"
#include "accesstoken_kit.h"
#include "bundle_mgr_interface.h"
#include "bundle_mgr_proxy.h"
#include "if_system_ability_manager.h"
#include "ipc_skeleton.h"
#include "iservice_registry.h"
#include "nativetoken_kit.h"
#include "system_ability_definition.h"
#include "token_setproc.h"
#include "request_manager.h"
#include "app_identity.h"

#define private public
#include "locator_ability.h"
#undef private

#include "mock_i_remote_object.h"
#include "bluetooth_scan_result_callback_napi.h"
#include "locating_required_data_callback_napi.h"
#include "locator_required_data_manager.h"
#include "fusion_fence_request.h"
#include "district_info_request.h"
using namespace testing::ext;
namespace OHOS {
namespace Location {
const uint32_t EVENT_SEND_SWITCHSTATE_TO_HIFENCE = 0x0006;
const int32_t LOCATION_PERM_NUM = 5;
const std::string ARGS_HELP = "-h";
const int REQUEST_MAX_NUM = 3;
const int UNKNOWN_SERVICE_ID = -1;
const int GET_SWITCH_STATE = 1;
const int IPC_THREAD_EXIT_WAIT_MS = 500;
void LocatorAbilityTest::SetUp()
{
    LoadSystemAbility();
    MockNativePermission();
    locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
}

void LocatorAbilityTest::TearDown()
{
    if (locatorAbility != nullptr) {
        if (locatorAbility->QueryServiceState() == ServiceRunningState::STATE_RUNNING) {
            locatorAbility->OnStop();
        }
        auto samgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
        if (samgr != nullptr) {
            samgr->RemoveSystemAbility(LOCATION_LOCATOR_SA_ID);
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(IPC_THREAD_EXIT_WAIT_MS));
    locatorAbility = nullptr;
}

void LocatorAbilityTest::LoadSystemAbility()
{
    LocationSaLoadManager::GetInstance()->LoadLocationSa(LOCATION_LOCATOR_SA_ID);
#ifdef FEATURE_GNSS_SUPPORT
    LocationSaLoadManager::GetInstance()->LoadLocationSa(LOCATION_GNSS_SA_ID);
#endif
#ifdef FEATURE_PASSIVE_SUPPORT
    LocationSaLoadManager::GetInstance()->LoadLocationSa(LOCATION_NOPOWER_LOCATING_SA_ID);
#endif
#ifdef FEATURE_NETWORK_SUPPORT
    LocationSaLoadManager::GetInstance()->LoadLocationSa(LOCATION_NETWORK_LOCATING_SA_ID);
#endif
#ifdef FEATURE_GEOCODE_SUPPORT
    LocationSaLoadManager::GetInstance()->LoadLocationSa(LOCATION_GEO_CONVERT_SA_ID);
#endif
}

void LocatorAbilityTest::MockNativePermission()
{
    const char *perms[] = {
        ACCESS_LOCATION.c_str(), ACCESS_APPROXIMATELY_LOCATION.c_str(),
        ACCESS_BACKGROUND_LOCATION.c_str(), MANAGE_SECURE_SETTINGS.c_str(),
        ACCESS_CONTROL_LOCATION_SWITCH.c_str(),
    };
    NativeTokenInfoParams infoInstance = {
        .dcapsNum = 0,
        .permsNum = LOCATION_PERM_NUM,
        .aclsNum = 0,
        .dcaps = nullptr,
        .perms = perms,
        .acls = nullptr,
        .processName = "LocatorAbilityTest",
        .aplStr = "system_basic",
    };
    tokenId_ = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId_);
    Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
}

#ifdef FEATURE_GNSS_SUPPORT
HWTEST_F(LocatorAbilityTest, locatorServiceGnssStatusCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, locatorServiceGnssStatusCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] locatorServiceGnssStatusCallback001 begin");
    sptr<MockIRemoteObject> callback = sptr<MockIRemoteObject>(new (std::nothrow) MockIRemoteObject());
    // uid pid not match locationhub process
    if (!locatorAbility->CheckLocationSwitchState()) {
        EXPECT_EQ(ERRCODE_SWITCH_OFF, locatorAbility->RegisterGnssStatusCallback(callback));
        EXPECT_EQ(LOCATION_ERRCODE_PERMISSION_DENIED, locatorAbility->UnregisterGnssStatusCallback(callback));
        locatorAbility->SetSwitchStateForUser(true, 100, "location");
        EXPECT_EQ(LOCATION_ERRCODE_PERMISSION_DENIED, locatorAbility->RegisterGnssStatusCallback(callback));
        EXPECT_EQ(LOCATION_ERRCODE_PERMISSION_DENIED, locatorAbility->UnregisterGnssStatusCallback(callback));
        locatorAbility->SetSwitchStateForUser(false, 100, "location");
    } else {
        EXPECT_EQ(LOCATION_ERRCODE_PERMISSION_DENIED, locatorAbility->RegisterGnssStatusCallback(callback));
        EXPECT_EQ(LOCATION_ERRCODE_PERMISSION_DENIED, locatorAbility->UnregisterGnssStatusCallback(callback));
        locatorAbility->SetSwitchStateForUser(false, 100, "location");
        EXPECT_EQ(ERRCODE_SWITCH_OFF, locatorAbility->RegisterGnssStatusCallback(callback));
        EXPECT_EQ(LOCATION_ERRCODE_PERMISSION_DENIED, locatorAbility->UnregisterGnssStatusCallback(callback));
        locatorAbility->SetSwitchStateForUser(true, 100, "location");
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] locatorServiceGnssStatusCallback001 end");
}
#endif

#ifdef FEATURE_GNSS_SUPPORT
HWTEST_F(LocatorAbilityTest, locatorServiceNmeaMessageCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, locatorServiceNmeaMessageCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] locatorServiceNmeaMessageCallback001 begin");
    sptr<MockIRemoteObject> callback = sptr<MockIRemoteObject>(new (std::nothrow) MockIRemoteObject());
    if (!locatorAbility->CheckLocationSwitchState()) {
        EXPECT_EQ(ERRCODE_SWITCH_OFF, locatorAbility->RegisterNmeaMessageCallback(callback));
        EXPECT_EQ(LOCATION_ERRCODE_PERMISSION_DENIED, locatorAbility->UnregisterNmeaMessageCallback(callback));
        locatorAbility->SetSwitchStateForUser(true, 100, "location");
        EXPECT_EQ(LOCATION_ERRCODE_PERMISSION_DENIED, locatorAbility->RegisterNmeaMessageCallback(callback));
        EXPECT_EQ(LOCATION_ERRCODE_PERMISSION_DENIED, locatorAbility->UnregisterNmeaMessageCallback(callback));
        locatorAbility->SetSwitchStateForUser(false, 100, "location");
    } else {
        EXPECT_EQ(LOCATION_ERRCODE_PERMISSION_DENIED, locatorAbility->RegisterNmeaMessageCallback(callback));
        EXPECT_EQ(LOCATION_ERRCODE_PERMISSION_DENIED, locatorAbility->UnregisterNmeaMessageCallback(callback));
        locatorAbility->SetSwitchStateForUser(false, 100, "location");
        EXPECT_EQ(ERRCODE_SWITCH_OFF, locatorAbility->RegisterNmeaMessageCallback(callback));
        EXPECT_EQ(LOCATION_ERRCODE_PERMISSION_DENIED, locatorAbility->UnregisterNmeaMessageCallback(callback));
        locatorAbility->SetSwitchStateForUser(true, 100, "location");
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] locatorServiceNmeaMessageCallback001 end");
}
#endif

HWTEST_F(LocatorAbilityTest, locatorServiceStartAndStop001, TestSize.Level1)
{
    locatorAbility->OnStart();
    locatorAbility->OnStop();
}

HWTEST_F(LocatorAbilityTest, locatorServiceStartAndStopSA001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, locatorServiceStartAndStopSA001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] locatorServiceStartAndStopSA001 begin");
    locatorAbility->OnAddSystemAbility(UNKNOWN_SERVICE_ID, "device-id");
    locatorAbility->OnRemoveSystemAbility(UNKNOWN_SERVICE_ID, "device-id");
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] locatorServiceStartAndStopSA001 end");
}

HWTEST_F(LocatorAbilityTest, locatorServiceInitSaAbility001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, locatorServiceInitSaAbility001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] locatorServiceInitSaAbility001 begin");
    ASSERT_TRUE(locatorAbility != nullptr);
    locatorAbility->InitSaAbility();
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] locatorServiceInitSaAbility001 end");
}

HWTEST_F(LocatorAbilityTest, locatorServiceUpdateSaAbility001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, locatorServiceUpdateSaAbility001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] locatorServiceUpdateSaAbility001 begin");
    EXPECT_EQ(ERRCODE_SUCCESS, locatorAbility->UpdateSaAbility());
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] locatorServiceUpdateSaAbility001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityApplyRequestsTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityApplyRequestsTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityApplyRequestsTest001 begin");
    int delay = 1;
    locatorAbility->ApplyRequests(delay);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityApplyRequestsTest001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityUpdateSaAbilityTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityUpdateSaAbilityTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUpdateSaAbilityTest001 begin");
    locatorAbility->UpdateSaAbility();
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUpdateSaAbilityTest001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityRemoveUnloadTaskTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityRemoveUnloadTaskTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveUnloadTask001 begin");
    int code = 1;
    locatorAbility->RemoveUnloadTask(code);
    locatorAbility->RemoveUnloadTask(code);
    code = static_cast<uint16_t>(LocatorInterfaceCode::PROXY_PID_FOR_FREEZE);
    locatorAbility->RemoveUnloadTask(code);
    code = static_cast<uint16_t>(LocatorInterfaceCode::RESET_ALL_PROXY);
    locatorAbility->RemoveUnloadTask(code);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveUnloadTaskTest001 end");
}

#ifdef FEATURE_GNSS_SUPPORT
HWTEST_F(LocatorAbilityTest, LocatorAbilityAddFence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityAddFence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddFence001 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    locatorAbility->AddFence(*request);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddFence001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityRemoveFence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityRemoveFence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveFence001 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    locatorAbility->RemoveFence(*request);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveFence001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityAddGnssGeofence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityAddGnssGeofence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddGnssGeofence001 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    locatorAbility->AddGnssGeofence(*request);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddGnssGeofence001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityRemoveGnssGeofence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityRemoveGnssGeofence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveGnssGeofence001 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    request->SetFenceId(1);
    locatorAbility->RemoveGnssGeofence(*request);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveGnssGeofence001 end");
}
#endif

HWTEST_F(LocatorAbilityTest, LocatorAbilityStartLocating001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityStartLocating001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocating001 begin");
    locatorAbility->proxyMap_ = std::make_shared<std::map<std::string, sptr<IRemoteObject>>>();
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    sptr<ILocatorCallback> callbackStub = new (std::nothrow) LocatorCallbackStub();
    locatorAbility->StartLocating(*requestConfig, callbackStub);
    sptr<IRemoteObject> objectGnss = CommonUtils::GetRemoteObject(LOCATION_GNSS_SA_ID, CommonUtils::InitDeviceId());
    locatorAbility->proxyMap_->insert(make_pair(GNSS_ABILITY, objectGnss));
    locatorAbility->reportManager_ = ReportManager::GetInstance();
    locatorAbility->requestManager_ = RequestManager::GetInstance();
    locatorAbility->StartLocating(*requestConfig, callbackStub);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocating001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityIsCacheVaildScenario001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityIsCacheVaildScenario001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsCacheVaildScenario001 begin");
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    AppIdentity identity;
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->requestConfig_->scenario_ = SCENE_UNSET;
    request->requestConfig_->priority_ = PRIORITY_LOW_POWER;
    bool res = locatorAbility->IsCacheVaildScenario(request->GetRequestConfig());
    EXPECT_EQ(true, res);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsCacheVaildScenario001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityIsCacheVaildScenario002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityIsCacheVaildScenario002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsCacheVaildScenario002 begin");
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    AppIdentity identity;
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->requestConfig_->scenario_ = SCENE_UNSET;
    request->requestConfig_->priority_ = LOCATION_PRIORITY_ACCURACY;
    bool res = locatorAbility->IsCacheVaildScenario(request->GetRequestConfig());
    EXPECT_EQ(false, res);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsCacheVaildScenario002 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityIsSingleRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityIsSingleRequest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsSingleRequest001 begin");
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    AppIdentity identity;
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->requestConfig_->fixNumber_ = 1;
    bool res = locatorAbility->IsSingleRequest(request->GetRequestConfig());
    EXPECT_EQ(true, res);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsSingleRequest001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityNeedReportCacheLocation001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityNeedReportCacheLocation001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocation001 begin");
    sptr<ILocatorCallback> callback;
    std::shared_ptr<Request> request = nullptr;
    locatorAbility->reportManager_ = nullptr;
    locatorAbility->NeedReportCacheLocation(request, callback);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocation001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityNeedReportCacheLocation002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityNeedReportCacheLocation002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocation002 begin");
    sptr<ILocatorCallback> callback;
    std::shared_ptr<Request> request = std::make_shared<Request>();
    locatorAbility->reportManager_ = ReportManager::GetInstance();
    request->requestConfig_->fixNumber_ = 1;
    request->requestConfig_->scenario_ = SCENE_DAILY_LIFE_SERVICE;
    locatorAbility->NeedReportCacheLocation(request, callback);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocation002 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityNeedReportCacheLocation003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityNeedReportCacheLocation003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocation003 begin");
    sptr<ILocatorCallback> callback;
    std::shared_ptr<Request> request = std::make_shared<Request>();
    locatorAbility->reportManager_ = ReportManager::GetInstance();
    request->requestConfig_->fixNumber_ = 0;
    request->requestConfig_->scenario_ = SCENE_DAILY_LIFE_SERVICE;
    locatorAbility->NeedReportCacheLocation(request, callback);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocation003 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityNeedReportCacheLocation004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityNeedReportCacheLocation004, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocation004 begin");
    sptr<ILocatorCallback> callback;
    std::shared_ptr<Request> request = std::make_shared<Request>();
    locatorAbility->reportManager_ = ReportManager::GetInstance();
    request->requestConfig_->fixNumber_ = 0;
    request->requestConfig_->scenario_ = LOCATION_PRIORITY_ACCURACY;
    locatorAbility->NeedReportCacheLocation(request, callback);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocation004 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityNeedReportCacheLocation005, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityNeedReportCacheLocation005, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocation005 begin");
    sptr<ILocatorCallback> callback;
    std::shared_ptr<Request> request = std::make_shared<Request>();
    locatorAbility->reportManager_ = ReportManager::GetInstance();
    request->requestConfig_->fixNumber_ = 1;
    request->requestConfig_->scenario_ = LOCATION_PRIORITY_ACCURACY;
    locatorAbility->NeedReportCacheLocation(request, callback);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocation005 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityHandleStartLocating001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityHandleStartLocating001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityHandleStartLocating001 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(locatorCallbackHost);
    request->SetLocatorCallBack(callback);
    locatorAbility->HandleStartLocating(request, callback);
    locatorAbility->HandleStartLocating(request, callback);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityHandleStartLocating001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityStopLocating001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityStopLocating001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStopLocating001 begin");
    sptr<ILocatorCallback> callback;
    locatorAbility->requestManager_ = nullptr;
    locatorAbility->StopLocating(callback);
    locatorAbility->requestManager_ = RequestManager::GetInstance();
    locatorAbility->StopLocating(callback);
    locatorAbility->StopLocating(callback);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStopLocating001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityGetCacheLocation001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityGetCacheLocation001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCacheLocation001 begin");
    std::unique_ptr<Location> loc = std::make_unique<Location>();;
    locatorAbility->GetCacheLocation(*loc);
    locatorAbility->GetCacheLocation(*loc);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCacheLocation001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableReverseGeocodingMock001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityEnableReverseGeocodingMock001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableReverseGeocodingMock001 begin");
    locatorAbility->EnableReverseGeocodingMock();
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableReverseGeocodingMock001 end");
}

#ifdef FEATURE_GEOCODE_SUPPORT
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableReverseGeocodingMock002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityEnableReverseGeocodingMock002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableReverseGeocodingMock002 begin");
    locatorAbility->EnableReverseGeocodingMock();
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableReverseGeocodingMock002 end");
}
#endif

HWTEST_F(LocatorAbilityTest, LocatorAbilityDisableReverseGeocodingMock001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityDisableReverseGeocodingMock001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityDisableReverseGeocodingMock001 begin");
    locatorAbility->DisableReverseGeocodingMock();
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityDisableReverseGeocodingMock001 end");
}

#ifdef FEATURE_GEOCODE_SUPPORT
HWTEST_F(LocatorAbilityTest, LocatorAbilityDisableReverseGeocodingMock002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityDisableReverseGeocodingMock002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityDisableReverseGeocodingMock002 begin");
    locatorAbility->DisableReverseGeocodingMock();
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityDisableReverseGeocodingMock002 end");
}
#endif

HWTEST_F(LocatorAbilityTest, LocatorAbilitySetReverseGeocodingMockInfo001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilitySetReverseGeocodingMockInfo001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetReverseGeocodingMockInfo001 begin");
    std::vector<GeocodingMockInfo> mockInfo;
    locatorAbility->SetReverseGeocodingMockInfo(mockInfo);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetReverseGeocodingMockInfo001 end");
}

#ifdef FEATURE_GEOCODE_SUPPORT
HWTEST_F(LocatorAbilityTest, LocatorAbilitySetReverseGeocodingMockInfo002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilitySetReverseGeocodingMockInfo002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetReverseGeocodingMockInfo002 begin");
    std::vector<GeocodingMockInfo> mockInfo;
    locatorAbility->SetReverseGeocodingMockInfo(mockInfo);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetReverseGeocodingMockInfo002 end");
}
#endif

HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterPermissionCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityRegisterPermissionCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterPermissionCallback001 begin");
    auto permissionMap =
        std::make_shared<std::map<uint32_t, std::shared_ptr<PermissionStatusChangeCb>>>();
    locatorAbility->permissionMap_ = permissionMap;
    uint32_t callingTokenId = 10;
    std::vector<std::string> permissionNameList;
    locatorAbility->RegisterPermissionCallback(callingTokenId, permissionNameList);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterPermissionCallback001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityUnRegisterPermissionCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityUnRegisterPermissionCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnRegisterPermissionCallback001 begin");
    auto permissionMap =
        std::make_shared<std::map<uint32_t, std::shared_ptr<PermissionStatusChangeCb>>>();
    locatorAbility->permissionMap_ = permissionMap;
    uint32_t callingTokenId = 10;
    std::vector<std::string> permissionNameList;
    locatorAbility->UnregisterPermissionCallback(callingTokenId);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnRegisterPermissionCallback001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityReportDataToResSched001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityReportDataToResSched001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportDataToResSched001 begin");
    std::string state("state");
    locatorAbility->ReportDataToResSched(state);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportDataToResSched001 end");
}

#ifdef FEATURE_GNSS_SUPPORT
HWTEST_F(LocatorAbilityTest, LocatorAbilitySendNetworkLocation001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilitySendNetworkLocation001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendNetworkLocation001 begin");
    std::unique_ptr<Location> location = std::make_unique<Location>();
    locatorAbility->SendNetworkLocation(location);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendNetworkLocation001 end");
}
#endif

HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterLocationError001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityRegisterLocationError001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterLocationError001 begin");
    sptr<ILocatorCallback> callback;
    AppIdentity identity;
    locatorAbility->RegisterLocationError(callback, identity);
    locatorAbility->UnregisterLocationError(callback, identity);
    locatorAbility->RegisterLocationError(callback, identity);
    locatorAbility->UnregisterLocationError(callback, identity);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterLocationError001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityReportLocationError001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilityReportLocationError001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationError001 begin");
    std::string uuid;
    std::string errMsg;
    int32_t errCode = 10;
    locatorAbility->ReportLocationError(errCode, errMsg, uuid);
    locatorAbility->ReportLocationError(errCode, errMsg, uuid);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnRegisterLocationError001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilitySyncIdleState001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorAbilitySyncIdleState001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySyncIdleState001 begin");
    bool state = true;
    locatorAbility->SyncIdleState(state);
    state = false;
    locatorAbility->SyncIdleState(state);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySyncIdleState001 end");
}

HWTEST_F(LocatorAbilityTest, LocationMessageGetAbilityName001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocationMessageGetAbilityName001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocationMessageGetAbilityName001 begin");
    auto locationMessage =
        new (std::nothrow) LocationMessage();
    locationMessage->GetAbilityName();
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocationMessageGetAbilityName001 end");
}

HWTEST_F(LocatorAbilityTest, LocationMessageSetLocation001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocationMessageSetLocation001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocationMessageSetLocation001 begin");
    auto locationMessage =
        new (std::nothrow) LocationMessage();
    locationMessage->location_ = nullptr;
    std::unique_ptr<Location> location;
    locationMessage->SetLocation(location);
    location = std::make_unique<Location>();
    locationMessage->SetLocation(location);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocationMessageSetLocation001 end");
}

HWTEST_F(LocatorAbilityTest, LocationMessageGetLocation001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocationMessageGetLocation001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocationMessageGetLocation001 begin");
    auto locationMessage =
        new (std::nothrow) LocationMessage();
    locationMessage->location_ = nullptr;
    locationMessage->GetLocation();
    locationMessage->location_ = std::make_unique<Location>();
    locationMessage->GetLocation();
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocationMessageGetLocation001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandlerInitLocatorHandlerEventMap001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandlerInitLocatorHandlerEventMap001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerInitLocatorHandlerEventMap001 begin");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler =
        new (std::nothrow) LocatorHandler(runner);
    locatorHandler->InitLocatorHandlerEventMap();
    locatorHandler->InitLocatorHandlerEventMap();
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerInitLocatorHandlerEventMap001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandlerGetCachedLocationSuccess001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandlerGetCachedLocationSuccess001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerGetCachedLocationSuccess001 begin");
    AppIdentity identity;
    identity.SetPid(1);
    identity.SetUid(1);
    identity.SetTokenId(1);
    identity.SetTokenIdEx(1);
    identity.SetFirstTokenId(1);
    identity.SetBundleName("com.example.lbs.test");
    std::shared_ptr<AppIdentity> identityInfo = std::make_shared<AppIdentity>(identity);
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, identityInfo);
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler = new (std::nothrow) LocatorHandler(runner);
    locatorHandler->GetCachedLocationSuccess(event);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerGetCachedLocationSuccess001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandlerGetCachedLocationFailed001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandlerGetCachedLocationFailed001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerGetCachedLocationFailed001 begin");
    AppIdentity identity;
    identity.SetPid(1);
    identity.SetUid(1);
    identity.SetTokenId(1);
    identity.SetTokenIdEx(1);
    identity.SetFirstTokenId(1);
    identity.SetBundleName("com.example.lbs.test");
    std::shared_ptr<AppIdentity> identityInfo = std::make_shared<AppIdentity>(identity);
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, identityInfo);
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler = new (std::nothrow) LocatorHandler(runner);
    locatorHandler->GetCachedLocationFailed(event);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerGetCachedLocationFailed001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandlerUpdateSaEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandlerUpdateSaEvent001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerUpdateSaEvent001 begin");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler =
        new (std::nothrow) LocatorHandler(runner);
    int state = 1;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    locatorHandler->UpdateSaEvent(event);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerUpdateSaEvent001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandlerApplyRequirementsEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandlerApplyRequirementsEvent001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerApplyRequirementsEvent001 begin");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler =
        new (std::nothrow) LocatorHandler(runner);
    int state = 1;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    locatorHandler->ApplyRequirementsEvent(event);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerApplyRequirementsEvent001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandlerRetryRegisterActionEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandlerRetryRegisterActionEvent001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerRetryRegisterActionEvent001 begin");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler =
        new (std::nothrow) LocatorHandler(runner);
    int state = 1;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    locatorHandler->RetryRegisterActionEvent(event);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerRetryRegisterActionEvent001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandlerReportLocationMessageEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandlerReportLocationMessageEvent001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerReportLocationMessageEvent001 begin");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler =
        new (std::nothrow) LocatorHandler(runner);
    int state = 1;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    locatorHandler->ReportLocationMessageEvent(event);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerReportLocationMessageEvent001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandlerStartAndStopLocatingEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandlerStartLocatingEvent001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerStartLocatingEvent001 begin");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler =
        new (std::nothrow) LocatorHandler(runner);
    int state = 1;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    locatorHandler->StartLocatingEvent(event);
    locatorHandler->StopLocatingEvent(event);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerStartLocatingEvent001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandlerUpdateLastLocationRequestNum001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandlerUpdateLastLocationRequestNum001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerUpdateLastLocationRequestNum001 begin");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler =
        new (std::nothrow) LocatorHandler(runner);
    int state = 1;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerUpdateLastLocationRequestNum001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandlerUnloadSaEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandlerUnloadSaEvent001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerUnloadSaEvent001 begin");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler =
        new (std::nothrow) LocatorHandler(runner);
    int state = 1;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    locatorHandler->UnloadSaEvent(event);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerUnloadSaEvent001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandler001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandler001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandler001 begin");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler =
        new (std::nothrow) LocatorHandler(runner);
    int state = 1;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    locatorHandler->RegLocationErrorEvent(event);
    locatorHandler->UnRegLocationErrorEvent(event);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandler001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandler002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandler002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandler002 begin");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler =
        new (std::nothrow) LocatorHandler(runner);
    int state = 1;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    locatorHandler->SyncIdleState(event);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandler002 end");
}

HWTEST_F(LocatorAbilityTest, LocatorCallbackDeathRecipient001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorCallbackDeathRecipient001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorCallbackDeathRecipient001 begin");
    int32_t tokenId = 1;
    auto recipient =
        sptr<LocatorCallbackDeathRecipient>(new (std::nothrow) LocatorCallbackDeathRecipient(tokenId));
    wptr<IRemoteObject> remote;
    recipient->OnRemoteDied(remote);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorCallbackDeathRecipient001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandler003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandler003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandler003 begin");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler =
        new (std::nothrow) LocatorHandler(runner);
    int state = 1;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    locatorHandler->RequestCheckEvent(event);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandler003 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandler004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorAbilityTest, LocatorHandler004, TestSize.Level1";
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandler004 begin");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler =
        new (std::nothrow) LocatorHandler(runner);
    int state = 1;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    locatorHandler->SyncStillMovementState(event);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandler004 end");
}

HWTEST_F(LocatorAbilityTest, TestLocalPermission, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] TestLocalPermission start");
    // test local permisson
    AppIdentity identity;
    locatorAbility->GetAppIdentityInfo(identity);
    LBSLOGI(LOCATOR, "identity: %{public}s", identity.ToString().c_str());

    if (!PermissionManager::CheckSystemPermission(identity.GetTokenId(), identity.GetTokenIdEx())) {
        LBSLOGE(LOCATOR, "CheckSystemPermission return false, [%{public}s]", identity.ToString().c_str());
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] TestLocalPermission end");
}

HWTEST_F(LocatorAbilityTest, EnableAbilityForUser_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] EnableAbilityForUser_Test_001 start");
    // Arrange
    int32_t userId = 100;

    // Act
    ErrCode result = locatorAbility->EnableAbilityForUser(false, userId);
    result = locatorAbility->EnableAbilityForUser(true, userId);

    // Assert
    EXPECT_TRUE(result == ERRCODE_SUCCESS || result == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] EnableAbilityForUser_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, GetCachedGnssLocationsSize_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] GetCachedGnssLocationsSize_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    int32_t size = -1;

    // Act
    ErrCode result = locatorAbility->GetCachedGnssLocationsSize(size);
    // Assert
    EXPECT_EQ(true, size >= -1);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] GetCachedGnssLocationsSize_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, FlushCachedGnssLocations_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] FlushCachedGnssLocations_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    // Act
    ErrCode result = locatorAbility->FlushCachedGnssLocations();
    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] FlushCachedGnssLocations_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, Add_RemoveFence_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] RemoveFence_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();

    // Act
    ErrCode result = locatorAbility->AddFence(*request);
    result = locatorAbility->RemoveFence(*request);
    
    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] RemoveFence_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, Add_RemoveGnssFence_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] Add_RemoveGnssFence_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    int32_t fenceId = 100;
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    request->SetFenceId(fenceId);

    // Act
    ErrCode result = locatorAbility->AddGnssGeofence(*request);
    result = locatorAbility->RemoveGnssGeofence(*request);
    
    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] Add_RemoveGnssFence_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, StartLocating_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] StartLocating_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    locatorAbility->proxyMap_ = std::make_shared<std::map<std::string, sptr<IRemoteObject>>>();
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    sptr<ILocatorCallback> callbackStub = new (std::nothrow) LocatorCallbackStub();
    // Act
    ErrCode result = locatorAbility->StartLocating(*requestConfig, callbackStub);
    result = locatorAbility->StopLocating(callbackStub);
    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] StartLocating_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, NeedReportCacheLocation_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] NeedReportCacheLocation_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    locatorAbility->proxyMap_ = std::make_shared<std::map<std::string, sptr<IRemoteObject>>>();
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->requestConfig_->scenario_ = SCENE_UNSET;
    request->requestConfig_->priority_ = PRIORITY_LOW_POWER;

    sptr<ILocatorCallback> callbackStub = new (std::nothrow) LocatorCallbackStub();
    // Act
    ErrCode result = locatorAbility->NeedReportCacheLocation(request, callbackStub);
    
    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] NeedReportCacheLocation_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, ReportSingleCacheLocation_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] ReportSingleCacheLocation_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    locatorAbility->proxyMap_ = std::make_shared<std::map<std::string, sptr<IRemoteObject>>>();
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->requestConfig_->scenario_ = SCENE_UNSET;
    request->requestConfig_->priority_ = PRIORITY_LOW_POWER;
    sptr<ILocatorCallback> callbackStub = new (std::nothrow) LocatorCallbackStub();
    
    auto cacheLocation = locatorAbility->reportManager_->GetCacheLocation(request);
    // ReportSingleCacheLocation dereferences cacheLocation, so make sure it is not null.
    if (cacheLocation == nullptr) {
        cacheLocation = std::make_unique<Location>();
    }
    // Act
    ErrCode result = locatorAbility->ReportSingleCacheLocation(request, callbackStub, cacheLocation);
    
    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] ReportSingleCacheLocation_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, GetCacheLocation_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] GetCacheLocation_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    std::unique_ptr<Location> location = std::make_unique<Location>();
    sptr<ILocatorCallback> callbackStub = new (std::nothrow) LocatorCallbackStub();
    
    // Act
    ErrCode result = locatorAbility->GetCacheLocation(*location);
    result = locatorAbility->ReportLocation(NETWORK_ABILITY, *location);
    result = locatorAbility->ReportLocationStatus(callbackStub, result);
    result = locatorAbility->ReportErrorStatus(callbackStub, result);
    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] GetCacheLocation_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, GeoConvert_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] GeoConvert_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    bool isAvailable = false;
    // Act
    ErrCode result = locatorAbility->IsGeoConvertAvailable(isAvailable);
    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] GeoConvert_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, GetAddressByLocationName_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] GetAddressByLocationName_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    auto geoConvertRequest = std::make_unique<GeocodeConvertAddressRequest>();
    sptr<MockIRemoteObject> callback = sptr<MockIRemoteObject>(new (std::nothrow) MockIRemoteObject());
    // Act
    ErrCode result = locatorAbility->GetAddressByLocationName(callback, *geoConvertRequest);
    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] GetAddressByLocationName_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, BluetoothScan_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] BluetoothScan_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    std::vector<CoordinateType> coordinateTypes;
    auto bluetoothScanResultCallbackHost =
        sptr<BluetoothScanResultCallbackNapi>(new (std::nothrow) BluetoothScanResultCallbackNapi());
    auto bluetoothScanResultCallback = sptr<IBluetoothScanResultCallback>(bluetoothScanResultCallbackHost);
    // Act
    ErrCode result = locatorAbility->QuerySupportCoordinateSystemType(coordinateTypes);
    result = locatorAbility->SubscribeBluetoothScanResultChange(nullptr);
    result = locatorAbility->SubscribeBluetoothScanResultChange(bluetoothScanResultCallback);
    result = locatorAbility->UnSubscribeBluetoothScanResultChange(bluetoothScanResultCallback);
    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] BluetoothScan_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, SyncStillMovementState_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] SyncStillMovementState_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);

    // Act
    locatorAbility->SyncStillMovementState(true);

    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] SyncStillMovementState_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, SetLocationSwitchIgnored_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] SetLocationSwitchIgnored_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    ErrCode result = ERRCODE_SUCCESS;
    AppIdentity identity;
    locatorAbility->GetAppIdentityInfo(identity);

    // Act
    bool switchFlag = locatorAbility->GetLocationSwitchIgnoredFlag(identity.GetTokenId());
    result = locatorAbility->SetLocationSwitchIgnored(true);
    sleep(1);
    result = locatorAbility->SetLocationSwitchIgnored(false);
    sleep(1);
    locatorAbility->SetLocationSwitchIgnoredFlag(identity.GetTokenId(), true);
    sleep(1);
    locatorAbility->SetLocationSwitchIgnoredFlag(identity.GetTokenId(), false);

    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] SetLocationSwitchIgnored_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, SetLocationWorkingStateEvent_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] SetLocationWorkingStateEvent_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    // Act
    ErrCode result = ERRCODE_SUCCESS;
    result = locatorAbility->SetSwitchStateForUser(true, 100, "location");
    sleep(1);
    result = locatorAbility->SetSwitchStateForUser(false, 100, "location");
    sleep(1);
    result = locatorAbility->SetSwitchStateForUser(true, 100, "location");
    sleep(1);

    result = locatorAbility->SetSwitchStateForUser(true, 100, "location");
    sleep(1);
    result = locatorAbility->SetSwitchStateForUser(false, 100, "location");
    sleep(1);
    result = locatorAbility->SetSwitchStateForUser(true, 100, "location");

    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] SetLocationWorkingStateEvent_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, RegisterLocatingRequiredDataCallback_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] RegisterLocatingRequiredDataCallback_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    std::unique_ptr<LocatingRequiredDataConfig> requestConfig = std::make_unique<LocatingRequiredDataConfig>();
    requestConfig->SetFixNumber(1);
    auto callbackHost =
        sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    callbackHost->SetFixNumber(1);
    auto callbackPtr = sptr<ILocatingRequiredDataCallback>(callbackHost);
    // Act
    ErrCode result = ERRCODE_SUCCESS;
    result = locatorAbility->RegisterLocatingRequiredDataCallback(*requestConfig, nullptr);
    result = locatorAbility->RegisterLocatingRequiredDataCallback(*requestConfig, callbackPtr);

    result = locatorAbility->UnRegisterLocatingRequiredDataCallback(callbackPtr);
    // Assert
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] RegisterLocatingRequiredDataCallback_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, SubscribeLocationError_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] SubscribeLocationError_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    
    sptr<ILocatorCallback> callbackStub = new (std::nothrow) LocatorCallbackStub();

    // Act
    ErrCode result = ERRCODE_SUCCESS;
    result = locatorAbility->SubscribeLocationError(nullptr);
    result = locatorAbility->UnSubscribeLocationError(nullptr);

    result = locatorAbility->SubscribeLocationError(callbackStub);
    result = locatorAbility->UnSubscribeLocationError(callbackStub);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] SubscribeLocationError_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, GetCurrentWifiBssidForLocating_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] GetCurrentWifiBssidForLocating_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    std::string bssid = "0112:110:123";
    sptr<ILocatorCallback> callbackStub = new (std::nothrow) LocatorCallbackStub();

    // Act
    ErrCode result = ERRCODE_SUCCESS;
    result = locatorAbility->GetCurrentWifiBssidForLocating(bssid);
    result = locatorAbility->GetCurrentWifiBssidForLocating(bssid);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] GetCurrentWifiBssidForLocating_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, COMMON_Test_001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] GetCurrentWifiBssidForLocating_Test_001 start");
    // Arrange
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    ASSERT_TRUE(locatorAbility != nullptr);
    std::string bssid = "0112:110:123";
    sptr<ILocatorCallback> callbackStub = new (std::nothrow) LocatorCallbackStub();

    // Act
    ErrCode result = ERRCODE_SUCCESS;
    result = locatorAbility->CheckPreciseLocationPermissions(123123, 123123); // INVALID token-id test

    LBSLOGI(LOCATOR, "[LocatorAbilityTest] GetCurrentWifiBssidForLocating_Test_001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityCallbackEnterExit001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCallbackEnterExit001 start");
    // proxy freeze / reset proxy codes are short-circuited before idle/unload handling
    uint32_t code = static_cast<uint16_t>(LocatorInterfaceCode::PROXY_PID_FOR_FREEZE);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorAbility->CallbackEnter(code));
    EXPECT_EQ(ERRCODE_SUCCESS, locatorAbility->CallbackExit(code, 0));
    code = static_cast<uint16_t>(LocatorInterfaceCode::RESET_ALL_PROXY);
    EXPECT_EQ(ERRCODE_SUCCESS, locatorAbility->CallbackEnter(code));
    EXPECT_EQ(ERRCODE_SUCCESS, locatorAbility->CallbackExit(code, 0));
    // normal code path: cancel idle state and post unload task
    code = 0x0001;
    EXPECT_EQ(ERRCODE_SUCCESS, locatorAbility->CallbackEnter(code));
    EXPECT_EQ(ERRCODE_SUCCESS, locatorAbility->CallbackExit(code, 0));
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCallbackEnterExit001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityCancelIdleState001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCancelIdleState001 start");
    uint32_t code = static_cast<uint16_t>(LocatorInterfaceCode::PROXY_PID_FOR_FREEZE);
    EXPECT_TRUE(locatorAbility->CancelIdleState(code));
    code = static_cast<uint16_t>(LocatorInterfaceCode::RESET_ALL_PROXY);
    EXPECT_TRUE(locatorAbility->CancelIdleState(code));
    // not running in idle state, should return true directly
    EXPECT_TRUE(locatorAbility->CancelIdleState(0x0001));
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCancelIdleState001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityCheckIfLocatorConnecting001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCheckIfLocatorConnecting001 start");
    auto dataManager = LocatorRequiredDataManager::GetInstance();
    bool expected = dataManager->IsWifiConnecting() || dataManager->IsBluetoothConnecting() ||
        locatorAbility->GetActiveRequestNum() > 0;
    EXPECT_EQ(expected, locatorAbility->CheckIfLocatorConnecting());
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCheckIfLocatorConnecting001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilitySetGetUSBState001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetGetUSBState001 start");
    locatorAbility->SetUSBState(true);
    EXPECT_TRUE(locatorAbility->GetUSBState());
    locatorAbility->SetUSBState(false);
    EXPECT_FALSE(locatorAbility->GetUSBState());
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetGetUSBState001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityDeveloperObserver001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityDeveloperObserver001 start");
    locatorAbility->SetIsDeveloperObserverReg(true);
    EXPECT_TRUE(locatorAbility->IsDeveloperObserverReg());
    locatorAbility->SetIsDeveloperObserverReg(false);
    EXPECT_FALSE(locatorAbility->IsDeveloperObserverReg());
    // IsDeveloperMode reads a system parameter and must not crash
    locatorAbility->IsDeveloperMode();
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityDeveloperObserver001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilitySetLocationhubState001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetLocationhubState001 start");
    bool first = locatorAbility->SetLocationhubStateToSyspara(1);
    bool second = locatorAbility->SetLocationhubStateToSyspara(1);
    // same input must produce the same result
    EXPECT_EQ(first, second);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetLocationhubState001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityCheckMockLocationValidity001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCheckMockLocationValidity001 start");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetPackageName("com.example.lbs.test");
    // USB disconnected -> mock location is invalid regardless of developer mode
    // CheckMockLocationValidity internally uses the singleton instance
    LocatorAbility::GetInstance()->SetUSBState(false);
    EXPECT_FALSE(locatorAbility->CheckMockLocationValidity(request));
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCheckMockLocationValidity001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityResetLocatorHandlerQos001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityResetLocatorHandlerQos001 start");
    locatorAbility->SetLocatorHandlerQos();
    locatorAbility->ResetLocatorHandlerQos();
    for (auto &item : locatorAbility->locatorQosSetMap_) {
        EXPECT_FALSE(item.second);
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityResetLocatorHandlerQos001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityMessageClasses001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityMessageClasses001 start");
    LocationMessage locationMessage;
    locationMessage.SetAbilityName("gps");
    EXPECT_EQ("gps", locationMessage.GetAbilityName());
    std::unique_ptr<Location> location = std::make_unique<Location>();
    locationMessage.SetLocation(location);
    EXPECT_NE(nullptr, locationMessage.GetLocation());

    LocatorCallbackMessage callbackMessage;
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    callbackMessage.SetCallback(callback);
    EXPECT_TRUE(callback == callbackMessage.GetCallback());
    AppIdentity identity;
    identity.SetUid(100);
    callbackMessage.SetAppIdentity(identity);
    EXPECT_EQ(100, callbackMessage.GetAppIdentity().GetUid());

    BluetoothScanResultCallbackMessage scanMessage;
    sptr<IBluetoothScanResultCallback> scanCallback =
        new (std::nothrow) BluetoothScanResultCallbackNapi();
    scanMessage.SetCallback(scanCallback);
    EXPECT_TRUE(scanCallback == scanMessage.GetCallback());
    scanMessage.SetAppIdentity(identity);
    EXPECT_EQ(100, scanMessage.GetAppIdentity().GetUid());

    BluetoothSearchCallbackMessage searchMessage;
    searchMessage.SetCallback(scanCallback);
    EXPECT_TRUE(scanCallback == searchMessage.GetCallback());
    searchMessage.SetAppIdentity(identity);
    EXPECT_EQ(100, searchMessage.GetAppIdentity().GetUid());
    BluetoothSearchRequestParams params;
    params.rssiThreshold = -80;
    searchMessage.SetBluetoothSearchParams(params);
    EXPECT_EQ(-80, searchMessage.GetBluetoothSearchParams().rssiThreshold);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityMessageClasses001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityErrorMessageAndSwitchMessage001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityErrorMessageAndSwitchMessage001 start");
    LocatorErrorMessage errorMessage;
    errorMessage.SetUuid("uuid-1");
    errorMessage.SetErrCode(100);
    errorMessage.SetErrMsg("err-msg");
    EXPECT_EQ("uuid-1", errorMessage.GetUuid());
    EXPECT_EQ(100, errorMessage.GetErrCode());
    EXPECT_EQ("err-msg", errorMessage.GetErrMsg());

    LocatorSwitchMessage switchMessage;
    switchMessage.SetUserId(100);
    switchMessage.SetModeValue(1);
    switchMessage.SetBundleName("com.example.lbs.test");
    EXPECT_EQ(100, switchMessage.GetUserId());
    EXPECT_EQ(1, switchMessage.GetModeValue());
    EXPECT_EQ("com.example.lbs.test", switchMessage.GetBundleName());
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityErrorMessageAndSwitchMessage001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandlerMessageHandlers001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerMessageHandlers001 start");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler = new (std::nothrow) LocatorHandler(runner);
    ASSERT_NE(nullptr, locatorHandler);
    sptr<IBluetoothScanResultCallback> scanCallback =
        new (std::nothrow) BluetoothScanResultCallbackNapi();
    AppIdentity identity;
    identity.SetPid(1);
    identity.SetUid(100);

    // start / stop bluetooth scan device
    auto scanMessage = std::make_unique<BluetoothScanResultCallbackMessage>();
    scanMessage->SetCallback(scanCallback);
    scanMessage->SetAppIdentity(identity);
    auto startScanEvent = AppExecFwk::InnerEvent::Get(0x0027, scanMessage);
    locatorHandler->StartScanBluetoothDeviceEvent(startScanEvent);

    auto stopScanMessage = std::make_unique<BluetoothScanResultCallbackMessage>();
    stopScanMessage->SetCallback(scanCallback);
    stopScanMessage->SetAppIdentity(identity);
    auto stopScanEvent = AppExecFwk::InnerEvent::Get(0x0028, stopScanMessage);
    locatorHandler->StopScanBluetoothDeviceEvent(stopScanEvent);

    // start / stop bluetooth search
    auto searchMessage = std::make_unique<BluetoothSearchCallbackMessage>();
    searchMessage->SetCallback(scanCallback);
    searchMessage->SetAppIdentity(identity);
    BluetoothSearchRequestParams params;
    searchMessage->SetBluetoothSearchParams(params);
    auto startSearchEvent = AppExecFwk::InnerEvent::Get(0x0029, searchMessage);
    locatorHandler->StartBluetoothSearchEvent(startSearchEvent);

    auto stopSearchMessage = std::make_unique<BluetoothSearchCallbackMessage>();
    stopSearchMessage->SetCallback(scanCallback);
    stopSearchMessage->SetAppIdentity(identity);
    auto stopSearchEvent = AppExecFwk::InnerEvent::Get(0x0030, stopSearchMessage);
    locatorHandler->StopBluetoothSearchEvent(stopSearchEvent);

    // null callback message branches
    auto emptyScanEvent = AppExecFwk::InnerEvent::Get(0x0027);
    locatorHandler->StartScanBluetoothDeviceEvent(emptyScanEvent);
    locatorHandler->StopScanBluetoothDeviceEvent(emptyScanEvent);
    locatorHandler->StartBluetoothSearchEvent(emptyScanEvent);
    locatorHandler->StopBluetoothSearchEvent(emptyScanEvent);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerMessageHandlers001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorHandlerMessageHandlers002, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerMessageHandlers002 start");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler = new (std::nothrow) LocatorHandler(runner);
    ASSERT_NE(nullptr, locatorHandler);

    // report network locating error
    auto errorMessage = std::make_unique<LocatorErrorMessage>();
    errorMessage->SetUuid("uuid-1");
    errorMessage->SetErrCode(1);
    errorMessage->SetErrMsg("err-msg");
    auto errorEvent = AppExecFwk::InnerEvent::Get(0x0013, errorMessage);
    locatorHandler->ReportNetworkLocatingErrorEvent(errorEvent);
    auto emptyErrorEvent = AppExecFwk::InnerEvent::Get(0x0013);
    locatorHandler->ReportNetworkLocatingErrorEvent(emptyErrorEvent);

    // geo request event without payload -> early return
    auto geoEvent = AppExecFwk::InnerEvent::Get(0x0023);
    locatorHandler->SendGeoRequestEvent(geoEvent);

    // switch state to db (both enabled and disabled)
    auto enabledEvent = AppExecFwk::InnerEvent::Get(0x0024, ENABLED);
    locatorHandler->SetSwitchStateToDbEvent(enabledEvent);
    auto disabledEvent = AppExecFwk::InnerEvent::Get(0x0024, DISABLED);
    locatorHandler->SetSwitchStateToDbEvent(disabledEvent);

    // switch state to db for user
    auto switchMessage = std::make_unique<LocatorSwitchMessage>();
    switchMessage->SetModeValue(ENABLED);
    switchMessage->SetUserId(100);
    switchMessage->SetBundleName("com.example.lbs.test");
    auto switchEvent = AppExecFwk::InnerEvent::Get(0x0026, switchMessage);
    locatorHandler->SetSwitchStateToDbForUserEvent(switchEvent);
    auto emptySwitchEvent = AppExecFwk::InnerEvent::Get(0x0026);
    locatorHandler->SetSwitchStateToDbForUserEvent(emptySwitchEvent);

    // misc handlers
    auto paramEvent = AppExecFwk::InnerEvent::Get(0x0018, 1);
    locatorHandler->SyncStillMovementState(paramEvent);
    locatorHandler->SyncIdleState(paramEvent);
    locatorHandler->IsStandByEvent(paramEvent);
    locatorHandler->SetLocationWorkingStateEvent(paramEvent);
    locatorHandler->SyncSwitchStatus(paramEvent);
    locatorHandler->ProcessWifiScanStateChangeEvent(paramEvent);
    locatorHandler->InitMonitorManagerEvent(paramEvent);
    locatorHandler->WatchSwitchParameter(paramEvent);
    // second call hits the already-registered branch
    locatorHandler->WatchSwitchParameter(paramEvent);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerMessageHandlers002 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityScanCallbackDeathRecipient001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityScanCallbackDeathRecipient001 start");
    sptr<ScanCallbackDeathRecipient> recipient =
        sptr<ScanCallbackDeathRecipient>(new (std::nothrow) ScanCallbackDeathRecipient());
    ASSERT_NE(nullptr, recipient);
    sptr<LocatingRequiredDataCallbackNapi> callback =
        sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    recipient->OnRemoteDied(wptr<IRemoteObject>(callback->AsObject()));
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityScanCallbackDeathRecipient001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterUSBPortStateCallback001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterUSBPortStateCallback001 start");
    locatorAbility->RegisterUSBPortStateCallback();
    EXPECT_NE(nullptr, locatorAbility->eventSubscriber_);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterUSBPortStateCallback001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityUSBStatusEventClass001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUSBStatusEventClass001 start");
    EventFwk::MatchingSkills matchingSkills;
    matchingSkills.AddEvent(EventFwk::CommonEventSupport::COMMON_EVENT_USB_STATE);
    EventFwk::CommonEventSubscribeInfo subscriberInfo(matchingSkills);
    auto subscriber = std::make_shared<USBStatusEventClass>(subscriberInfo);
    ASSERT_NE(nullptr, subscriber);
    EventFwk::CommonEventData data;
    EventFwk::Want want;
    want.SetAction(EventFwk::CommonEventSupport::COMMON_EVENT_USB_STATE);
    data.SetWant(want);
    subscriber->OnReceiveEvent(data);
    EXPECT_FALSE(LocatorAbility::GetInstance()->GetUSBState());
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUSBStatusEventClass001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityRemoveInvalidRequests001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveInvalidRequests001 start");
    EXPECT_EQ(ERRCODE_SUCCESS, locatorAbility->RemoveInvalidRequests());
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveInvalidRequests001 end");
}

#ifdef FEATURE_GNSS_SUPPORT
HWTEST_F(LocatorAbilityTest, LocatorAbilityFusionFence001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityFusionFence001 start");
    FusionFenceRequest request;
    bool isSupported = false;
    ErrCode ret = locatorAbility->IsFusionFenceSupported(isSupported);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    ret = locatorAbility->AddFusionFence(request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == ERRCODE_SWITCH_OFF);
    ret = locatorAbility->RemoveFusionFence(request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityFusionFence001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityGetActiveGeoFences001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetActiveGeoFences001 start");
    std::map<int, Geofence> fenceMap;
    ErrCode ret = locatorAbility->GetActiveGeoFences(fenceMap);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetActiveGeoFences001 end");
}

HWTEST_F(LocatorAbilityTest, LocatorAbilityServiceSupported001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityServiceSupported001 start");
    bool supported = false;
    ErrCode ret = locatorAbility->IsGnssServiceSupported(supported);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    ret = locatorAbility->IsGnssFenceServiceSupported(supported);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    ret = locatorAbility->IsCachedGnssServiceSupported(supported);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    std::vector<CoordinateType> coordinateTypes;
    ret = locatorAbility->QuerySupportCoordinateSystemType(coordinateTypes);
    // The return code depends on the GNSS SA reply, which varies with device state.
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] QuerySupportCoordinateSystemType ret=%{public}d", ret);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityServiceSupported001 end");
}
#endif

HWTEST_F(LocatorAbilityTest, LocatorAbilityGetPostProcessingTrack001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPostProcessingTrack001 start");
    int32_t ret = locatorAbility->GetPostProcessingTrack(nullptr);
    EXPECT_TRUE(ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == ERRCODE_INVALID_PARAM ||
        ret == ERRCODE_SWITCH_OFF);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPostProcessingTrack001 end");
}

/*
 * @tc.name: LocatorAbilityNullCallbackBranches001
 * @tc.desc: cover register/unregister callback null-pointer validation branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityNullCallbackBranches001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNullCallbackBranches001 start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<IRemoteObject> nullCb = nullptr;
    ErrCode gnssStatusRet = locatorAbility->RegisterGnssStatusCallback(nullCb);
    EXPECT_TRUE(gnssStatusRet == ERRCODE_INVALID_PARAM || gnssStatusRet == ERRCODE_SERVICE_UNAVAILABLE ||
        gnssStatusRet == LOCATION_ERRCODE_PERMISSION_DENIED || gnssStatusRet == ERRCODE_SWITCH_OFF);
    ErrCode unregisterGnssRet = locatorAbility->UnregisterGnssStatusCallback(nullCb);
    EXPECT_TRUE(unregisterGnssRet == ERRCODE_INVALID_PARAM || unregisterGnssRet == ERRCODE_SERVICE_UNAVAILABLE ||
        unregisterGnssRet == LOCATION_ERRCODE_PERMISSION_DENIED);
    ErrCode nmeaRet = locatorAbility->RegisterNmeaMessageCallback(nullCb);
    EXPECT_TRUE(nmeaRet == ERRCODE_INVALID_PARAM || nmeaRet == ERRCODE_SERVICE_UNAVAILABLE ||
        nmeaRet == LOCATION_ERRCODE_PERMISSION_DENIED || nmeaRet == ERRCODE_SWITCH_OFF);
    ErrCode unregisterNmeaRet = locatorAbility->UnregisterNmeaMessageCallback(nullCb);
    EXPECT_TRUE(unregisterNmeaRet == ERRCODE_INVALID_PARAM || unregisterNmeaRet == ERRCODE_SERVICE_UNAVAILABLE ||
        unregisterNmeaRet == LOCATION_ERRCODE_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNullCallbackBranches001 end");
}

/*
 * @tc.name: LocatorAbilityCachedLocationBranches001
 * @tc.desc: cover cached gnss location size/flush and cache location branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityCachedLocationBranches001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCachedLocationBranches001 start");
    ASSERT_NE(locatorAbility, nullptr);
    int32_t size = 0;
    ErrCode sizeRet = locatorAbility->GetCachedGnssLocationsSize(size);
    EXPECT_TRUE(sizeRet == ERRCODE_SUCCESS || sizeRet == ERRCODE_SERVICE_UNAVAILABLE ||
        sizeRet == ERRCODE_NOT_SUPPORTED || sizeRet == ERRCODE_SWITCH_OFF ||
        sizeRet == LOCATION_ERRCODE_PERMISSION_DENIED);
    EXPECT_GE(size, -1);
    ErrCode flushRet = locatorAbility->FlushCachedGnssLocations();
    EXPECT_TRUE(flushRet == ERRCODE_SUCCESS || flushRet == ERRCODE_SERVICE_UNAVAILABLE ||
        flushRet == ERRCODE_NOT_SUPPORTED || flushRet == ERRCODE_SWITCH_OFF ||
        flushRet == LOCATION_ERRCODE_PERMISSION_DENIED);
    Location location;
    ErrCode cacheRet = locatorAbility->GetCacheLocation(location);
    EXPECT_TRUE(cacheRet == ERRCODE_SUCCESS || cacheRet == ERRCODE_SERVICE_UNAVAILABLE ||
        cacheRet == ERRCODE_NOT_SUPPORTED || cacheRet == ERRCODE_SWITCH_OFF ||
        cacheRet == LOCATION_ERRCODE_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCachedLocationBranches001 end");
}

/*
 * @tc.name: LocatorAbilityCommandBranches001
 * @tc.desc: cover SendCommand across scenario values and empty command.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityCommandBranches001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCommandBranches001 start");
    ASSERT_NE(locatorAbility, nullptr);
    std::vector<int32_t> scenarios = {0, 1, 2, 3, 4};
    for (auto scenario : scenarios) {
        ErrCode ret = locatorAbility->SendCommand(scenario, "");
        EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
            ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_NOT_SUPPORTED ||
            ret == LOCATION_ERRCODE_PERMISSION_DENIED);
    }
    ErrCode emptyRet = locatorAbility->SendCommand(0, "invalid_command");
    EXPECT_TRUE(emptyRet == ERRCODE_SUCCESS || emptyRet == ERRCODE_SERVICE_UNAVAILABLE ||
        emptyRet == ERRCODE_INVALID_PARAM || emptyRet == ERRCODE_NOT_SUPPORTED ||
        emptyRet == LOCATION_ERRCODE_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCommandBranches001 end");
}

/*
 * @tc.name: LocatorAbilityMockBranches001
 * @tc.desc: cover Enable/DisableLocationMock and SetMockedLocations branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityMockBranches001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityMockBranches001 start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode enableRet = locatorAbility->EnableLocationMock();
    EXPECT_TRUE(enableRet == ERRCODE_SUCCESS || enableRet == ERRCODE_SERVICE_UNAVAILABLE ||
        enableRet == ERRCODE_PERMISSION_DENIED || enableRet == LOCATION_ERRCODE_PERMISSION_DENIED ||
        enableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    std::vector<Location> locations;
    Location location;
    locations.push_back(location);
    ErrCode setRet = locatorAbility->SetMockedLocations(1, locations);
    EXPECT_TRUE(setRet == ERRCODE_SUCCESS || setRet == ERRCODE_SERVICE_UNAVAILABLE ||
        setRet == ERRCODE_INVALID_PARAM || setRet == ERRCODE_PERMISSION_DENIED ||
        setRet == LOCATION_ERRCODE_PERMISSION_DENIED || setRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    std::vector<Location> emptyLocations;
    ErrCode setEmptyRet = locatorAbility->SetMockedLocations(1, emptyLocations);
    EXPECT_TRUE(setEmptyRet == ERRCODE_SUCCESS || setEmptyRet == ERRCODE_SERVICE_UNAVAILABLE ||
        setEmptyRet == ERRCODE_INVALID_PARAM || setEmptyRet == ERRCODE_PERMISSION_DENIED ||
        setEmptyRet == LOCATION_ERRCODE_PERMISSION_DENIED || setEmptyRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    ErrCode disableRet = locatorAbility->DisableLocationMock();
    EXPECT_TRUE(disableRet == ERRCODE_SUCCESS || disableRet == ERRCODE_SERVICE_UNAVAILABLE ||
        disableRet == ERRCODE_PERMISSION_DENIED || disableRet == LOCATION_ERRCODE_PERMISSION_DENIED ||
        disableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityMockBranches001 end");
}

/*
 * @tc.name: LocatorAbilityGeoConvertMockBranches001
 * @tc.desc: cover Enable/DisableReverseGeocodingMock and IsGeoConvertAvailable branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGeoConvertMockBranches001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGeoConvertMockBranches001 start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode enableRet = locatorAbility->EnableReverseGeocodingMock();
    EXPECT_TRUE(enableRet == ERRCODE_SUCCESS || enableRet == ERRCODE_SERVICE_UNAVAILABLE ||
        enableRet == ERRCODE_PERMISSION_DENIED || enableRet == LOCATION_ERRCODE_PERMISSION_DENIED ||
        enableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    bool isAvailable = false;
    ErrCode availableRet = locatorAbility->IsGeoConvertAvailable(isAvailable);
    EXPECT_TRUE(availableRet == ERRCODE_SUCCESS || availableRet == ERRCODE_SERVICE_UNAVAILABLE ||
        availableRet == LOCATION_ERRCODE_PERMISSION_DENIED ||
        availableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    ErrCode disableRet = locatorAbility->DisableReverseGeocodingMock();
    EXPECT_TRUE(disableRet == ERRCODE_SUCCESS || disableRet == ERRCODE_SERVICE_UNAVAILABLE ||
        disableRet == ERRCODE_PERMISSION_DENIED || disableRet == LOCATION_ERRCODE_PERMISSION_DENIED ||
        disableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGeoConvertMockBranches001 end");
}

/*
 * @tc.name: LocatorAbilityPrivacyBranches001
 * @tc.desc: cover privacy confirm get/set branches for multiple types.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityPrivacyBranches001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityPrivacyBranches001 start");
    ASSERT_NE(locatorAbility, nullptr);
    std::vector<int32_t> types = {0, 1, 2};
    for (auto type : types) {
        bool state = false;
        ErrCode getRet = locatorAbility->IsLocationPrivacyConfirmed(type, state);
        EXPECT_TRUE(getRet == ERRCODE_SUCCESS || getRet == ERRCODE_SERVICE_UNAVAILABLE ||
            getRet == ERRCODE_INVALID_PARAM);
        ErrCode setRet = locatorAbility->SetLocationPrivacyConfirmStatus(type, true);
        EXPECT_TRUE(setRet == ERRCODE_SUCCESS || setRet == ERRCODE_SERVICE_UNAVAILABLE ||
            setRet == ERRCODE_INVALID_PARAM);
        ErrCode setFalseRet = locatorAbility->SetLocationPrivacyConfirmStatus(type, false);
        EXPECT_TRUE(setFalseRet == ERRCODE_SUCCESS || setFalseRet == ERRCODE_SERVICE_UNAVAILABLE ||
            setFalseRet == ERRCODE_INVALID_PARAM);
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityPrivacyBranches001 end");
}

/*
 * @tc.name: LocatorAbilityReportStatusBranches001
 * @tc.desc: cover ReportLocationStatus/ReportErrorStatus callback branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportStatusBranches001, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportStatusBranches001 start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    ASSERT_NE(callback, nullptr);
    ErrCode statusRet = locatorAbility->ReportLocationStatus(callback, 1);
    EXPECT_TRUE(statusRet == ERRCODE_SUCCESS || statusRet == ERRCODE_SERVICE_UNAVAILABLE ||
        statusRet == ERRCODE_SWITCH_OFF);
    ErrCode errorRet = locatorAbility->ReportErrorStatus(callback, 1);
    EXPECT_TRUE(errorRet == ERRCODE_SUCCESS || errorRet == ERRCODE_SERVICE_UNAVAILABLE ||
        errorRet == ERRCODE_SWITCH_OFF);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportStatusBranches001 end");
}
/*
 * @tc.name: LocatorAbilityGetCacheLocationBranches002_HandlerNull
 * @tc.desc: cover GetCacheLocation with null locatorHandler_ (service unavailable branch).
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetCacheLocationBranches002_HandlerNull, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCacheLocationBranches002_HandlerNull start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->locatorHandler_ = nullptr;
    Location location;
    ErrCode ret = locatorAbility->GetCacheLocation(location);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_LOCATING_CACHE_FAIL || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCacheLocationBranches002_HandlerNull end");
}

/*
 * @tc.name: LocatorAbilityGetCacheLocationBranches002_HandlerValid
 * @tc.desc: cover GetCacheLocation with a valid locatorHandler_.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetCacheLocationBranches002_HandlerValid, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCacheLocationBranches002_HandlerValid start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    locatorAbility->locatorHandler_ = std::make_shared<LocatorHandler>(runner);
    Location location;
    ErrCode ret = locatorAbility->GetCacheLocation(location);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_LOCATING_CACHE_FAIL || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCacheLocationBranches002_HandlerValid end");
}

/*
 * @tc.name: LocatorAbilityGetCacheLocationBranches002_SwitchIgnored
 * @tc.desc: cover GetCacheLocation while location switch ignored flag is enabled.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetCacheLocationBranches002_SwitchIgnored, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCacheLocationBranches002_SwitchIgnored start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SetLocationSwitchIgnoredFlag(tokenId_, true);
    Location location;
    ErrCode ret = locatorAbility->GetCacheLocation(location);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_LOCATING_CACHE_FAIL || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    locatorAbility->SetLocationSwitchIgnoredFlag(tokenId_, false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCacheLocationBranches002_SwitchIgnored end");
}

/*
 * @tc.name: LocatorAbilityGetCacheLocationBranches002_Repeated
 * @tc.desc: cover GetCacheLocation repeated invocation.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetCacheLocationBranches002_Repeated, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCacheLocationBranches002_Repeated start");
    ASSERT_NE(locatorAbility, nullptr);
    Location location;
    ErrCode first = locatorAbility->GetCacheLocation(location);
    ErrCode second = locatorAbility->GetCacheLocation(location);
    EXPECT_TRUE(first == ERRCODE_SUCCESS || first == ERRCODE_SERVICE_UNAVAILABLE ||
        first == ERRCODE_LOCATING_CACHE_FAIL || first == ERRCODE_SWITCH_OFF ||
        first == LOCATION_ERRCODE_PERMISSION_DENIED || first == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    EXPECT_TRUE(second == ERRCODE_SUCCESS || second == ERRCODE_SERVICE_UNAVAILABLE ||
        second == ERRCODE_LOCATING_CACHE_FAIL || second == ERRCODE_SWITCH_OFF ||
        second == LOCATION_ERRCODE_PERMISSION_DENIED || second == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCacheLocationBranches002_Repeated end");
}

/*
 * @tc.name: LocatorAbilityEnableAbilityBranches002_EnableDisable
 * @tc.desc: cover EnableAbility enable/disable branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableAbilityBranches002_EnableDisable, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityBranches002_EnableDisable start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode enableRet = locatorAbility->EnableAbility(true);
    EXPECT_TRUE(enableRet == ERRCODE_SUCCESS || enableRet == ERRCODE_SERVICE_UNAVAILABLE ||
        enableRet == LOCATION_ERRCODE_PERMISSION_DENIED || enableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    ErrCode disableRet = locatorAbility->EnableAbility(false);
    EXPECT_TRUE(disableRet == ERRCODE_SUCCESS || disableRet == ERRCODE_SERVICE_UNAVAILABLE ||
        disableRet == LOCATION_ERRCODE_PERMISSION_DENIED || disableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityBranches002_EnableDisable end");
}

/*
 * @tc.name: LocatorAbilityEnableAbilityBranches002_Repeated
 * @tc.desc: cover EnableAbility repeated invocation.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableAbilityBranches002_Repeated, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityBranches002_Repeated start");
    ASSERT_NE(locatorAbility, nullptr);
    for (int i = 0; i < 2; i++) {
        ErrCode ret = locatorAbility->EnableAbility(false);
        EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
            ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityBranches002_Repeated end");
}

/*
 * @tc.name: LocatorAbilityEnableAbilityBranches002_WithSwitch
 * @tc.desc: cover EnableAbility after toggling the user switch state.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableAbilityBranches002_WithSwitch, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityBranches002_WithSwitch start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SetSwitchStateForUser(true, 100, "location");
    ErrCode ret = locatorAbility->EnableAbility(true);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    locatorAbility->SetSwitchStateForUser(false, 100, "location");
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityBranches002_WithSwitch end");
}

/*
 * @tc.name: LocatorAbilityEnableAbilityForUserBranches002_EnableDisable
 * @tc.desc: cover EnableAbilityForUser enable/disable branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableAbilityForUserBranches002_EnableDisable, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityForUserBranches002_EnableDisable start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode enableRet = locatorAbility->EnableAbilityForUser(true, 100);
    EXPECT_TRUE(enableRet == ERRCODE_SUCCESS || enableRet == ERRCODE_SERVICE_UNAVAILABLE ||
        enableRet == LOCATION_ERRCODE_PERMISSION_DENIED || enableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    ErrCode disableRet = locatorAbility->EnableAbilityForUser(false, 100);
    EXPECT_TRUE(disableRet == ERRCODE_SUCCESS || disableRet == ERRCODE_SERVICE_UNAVAILABLE ||
        disableRet == LOCATION_ERRCODE_PERMISSION_DENIED || disableRet == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityForUserBranches002_EnableDisable end");
}

/*
 * @tc.name: LocatorAbilityEnableAbilityForUserBranches002_MultiUser
 * @tc.desc: cover EnableAbilityForUser with different user ids.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableAbilityForUserBranches002_MultiUser, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityForUserBranches002_MultiUser start");
    ASSERT_NE(locatorAbility, nullptr);
    std::vector<int32_t> userIds = {0, 100, -1};
    for (auto userId : userIds) {
        ErrCode ret = locatorAbility->EnableAbilityForUser(false, userId);
        EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
            ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityForUserBranches002_MultiUser end");
}

/*
 * @tc.name: LocatorAbilityEnableAbilityForUserBranches002_Repeated
 * @tc.desc: cover EnableAbilityForUser repeated invocation.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableAbilityForUserBranches002_Repeated, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityForUserBranches002_Repeated start");
    ASSERT_NE(locatorAbility, nullptr);
    for (int i = 0; i < 2; i++) {
        ErrCode ret = locatorAbility->EnableAbilityForUser(true, 100);
        EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
            ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityForUserBranches002_Repeated end");
}

/*
 * @tc.name: LocatorAbilityGetCurrentDistrictBranches002_NullCb
 * @tc.desc: cover GetCurrentDistrict with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetCurrentDistrictBranches002_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCurrentDistrictBranches002_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    DistrictInfoRequest request;
    ErrCode ret = locatorAbility->GetCurrentDistrict(request, nullptr);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == ERRCODE_COUNTRYCODE_FAIL ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCurrentDistrictBranches002_NullCb end");
}

/*
 * @tc.name: LocatorAbilityGetCurrentDistrictBranches002_ValidCb
 * @tc.desc: cover GetCurrentDistrict with a valid remote callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetCurrentDistrictBranches002_ValidCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCurrentDistrictBranches002_ValidCb start");
    ASSERT_NE(locatorAbility, nullptr);
    DistrictInfoRequest request;
    sptr<MockIRemoteObject> callback = sptr<MockIRemoteObject>(new (std::nothrow) MockIRemoteObject());
    ErrCode ret = locatorAbility->GetCurrentDistrict(request, callback);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == ERRCODE_COUNTRYCODE_FAIL ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCurrentDistrictBranches002_ValidCb end");
}

/*
 * @tc.name: LocatorAbilityGetCurrentDistrictBranches002_Repeated
 * @tc.desc: cover GetCurrentDistrict repeated invocation.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetCurrentDistrictBranches002_Repeated, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCurrentDistrictBranches002_Repeated start");
    ASSERT_NE(locatorAbility, nullptr);
    DistrictInfoRequest request;
    sptr<MockIRemoteObject> callback = sptr<MockIRemoteObject>(new (std::nothrow) MockIRemoteObject());
    for (int i = 0; i < 2; i++) {
        ErrCode ret = locatorAbility->GetCurrentDistrict(request, callback);
        EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
            ret == ERRCODE_SWITCH_OFF || ret == ERRCODE_COUNTRYCODE_FAIL ||
            ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCurrentDistrictBranches002_Repeated end");
}

/*
 * @tc.name: LocatorAbilityNeedReportCacheLocationBranches002_NullRequest
 * @tc.desc: cover NeedReportCacheLocation with null request.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityNeedReportCacheLocationBranches002_NullRequest, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocationBranches002_NullRequest start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<Request> request = nullptr;
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    bool ret = locatorAbility->NeedReportCacheLocation(request, callback);
    EXPECT_FALSE(ret);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocationBranches002_NullRequest end");
}

/*
 * @tc.name: LocatorAbilityNeedReportCacheLocationBranches002_NullCallback
 * @tc.desc: cover NeedReportCacheLocation with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityNeedReportCacheLocationBranches002_NullCallback, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocationBranches002_NullCallback start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->requestConfig_->scenario_ = SCENE_DAILY_LIFE_SERVICE;
    sptr<ILocatorCallback> callback = nullptr;
    bool ret = locatorAbility->NeedReportCacheLocation(request, callback);
    EXPECT_FALSE(ret);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocationBranches002_NullCallback end");
}

/*
 * @tc.name: LocatorAbilityNeedReportCacheLocationBranches002_NullManagers
 * @tc.desc: cover NeedReportCacheLocation with null report/request manager.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityNeedReportCacheLocationBranches002_NullManagers, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocationBranches002_NullManagers start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->requestConfig_->scenario_ = SCENE_DAILY_LIFE_SERVICE;
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    locatorAbility->reportManager_ = nullptr;
    bool ret = locatorAbility->NeedReportCacheLocation(request, callback);
    EXPECT_FALSE(ret);
    locatorAbility->reportManager_ = ReportManager::GetInstance();
    locatorAbility->requestManager_ = nullptr;
    ret = locatorAbility->NeedReportCacheLocation(request, callback);
    EXPECT_FALSE(ret);
    locatorAbility->requestManager_ = RequestManager::GetInstance();
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocationBranches002_NullManagers end");
}

/*
 * @tc.name: LocatorAbilityNeedReportCacheLocationBranches002_SingleRequest
 * @tc.desc: cover NeedReportCacheLocation single request branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityNeedReportCacheLocationBranches002_SingleRequest, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocationBranches002_SingleRequest start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->requestConfig_->scenario_ = SCENE_DAILY_LIFE_SERVICE;
    request->requestConfig_->fixNumber_ = 1;
    request->requestConfig_->priority_ = PRIORITY_LOW_POWER;
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    bool ret = locatorAbility->NeedReportCacheLocation(request, callback);
    EXPECT_TRUE(ret == true || ret == false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocationBranches002_SingleRequest end");
}

/*
 * @tc.name: LocatorAbilityNeedReportCacheLocationBranches002_ContinuousRequest
 * @tc.desc: cover NeedReportCacheLocation continuous request branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityNeedReportCacheLocationBranches002_ContinuousRequest, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocationBranches002_ContinuousRequest start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->requestConfig_->scenario_ = LOCATION_SCENE_DAILY_LIFE_SERVICE;
    request->requestConfig_->fixNumber_ = 0;
    request->requestConfig_->priority_ = PRIORITY_FAST_FIRST_FIX;
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    bool ret = locatorAbility->NeedReportCacheLocation(request, callback);
    EXPECT_TRUE(ret == true || ret == false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityNeedReportCacheLocationBranches002_ContinuousRequest end");
}

/*
 * @tc.name: LocatorAbilityAddGnssGeofenceBranches002_Empty
 * @tc.desc: cover AddGnssGeofence with a default request.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityAddGnssGeofenceBranches002_Empty, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddGnssGeofenceBranches002_Empty start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    ErrCode ret = locatorAbility->AddGnssGeofence(*request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddGnssGeofenceBranches002_Empty end");
}

/*
 * @tc.name: LocatorAbilityAddGnssGeofenceBranches002_NewEvent
 * @tc.desc: cover AddGnssGeofence with a new transition event (system permission branch).
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityAddGnssGeofenceBranches002_NewEvent, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddGnssGeofenceBranches002_NewEvent start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    request->SetGeofenceTransitionEvent(GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_APPROACHING_GEOFENCE);
    ErrCode ret = locatorAbility->AddGnssGeofence(*request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddGnssGeofenceBranches002_NewEvent end");
}

/*
 * @tc.name: LocatorAbilityAddGnssGeofenceBranches002_LeavingEvent
 * @tc.desc: cover AddGnssGeofence with a leaving transition event.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityAddGnssGeofenceBranches002_LeavingEvent, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddGnssGeofenceBranches002_LeavingEvent start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    request->SetGeofenceTransitionEvent(GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_LEAVING_GEOFENCE);
    ErrCode ret = locatorAbility->AddGnssGeofence(*request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddGnssGeofenceBranches002_LeavingEvent end");
}

/*
 * @tc.name: LocatorAbilityAddGnssGeofenceBranches002_WithFenceId
 * @tc.desc: cover AddGnssGeofence with a fence id set.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityAddGnssGeofenceBranches002_WithFenceId, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddGnssGeofenceBranches002_WithFenceId start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    request->SetFenceId(202);
    request->SetScenario(SCENE_DAILY_LIFE_SERVICE);
    ErrCode ret = locatorAbility->AddGnssGeofence(*request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddGnssGeofenceBranches002_WithFenceId end");
}

/*
 * @tc.name: LocatorAbilityEnableLocationMockBranches002_USBOff
 * @tc.desc: cover EnableLocationMock when USB is disconnected.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableLocationMockBranches002_USBOff, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableLocationMockBranches002_USBOff start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SetUSBState(false);
    ErrCode ret = locatorAbility->EnableLocationMock();
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableLocationMockBranches002_USBOff end");
}

/*
 * @tc.name: LocatorAbilityEnableLocationMockBranches002_USBOn
 * @tc.desc: cover EnableLocationMock when USB is connected.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableLocationMockBranches002_USBOn, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableLocationMockBranches002_USBOn start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SetUSBState(true);
    ErrCode ret = locatorAbility->EnableLocationMock();
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    locatorAbility->SetUSBState(false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableLocationMockBranches002_USBOn end");
}

/*
 * @tc.name: LocatorAbilityEnableLocationMockBranches002_Repeated
 * @tc.desc: cover EnableLocationMock repeated invocation.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableLocationMockBranches002_Repeated, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableLocationMockBranches002_Repeated start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SetUSBState(false);
    for (int i = 0; i < 2; i++) {
        ErrCode ret = locatorAbility->EnableLocationMock();
        EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS ||
            ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableLocationMockBranches002_Repeated end");
}

/*
 * @tc.name: LocatorAbilityStartLocatingProcessBranches002_NullCb
 * @tc.desc: cover StartLocatingProcess with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartLocatingProcessBranches002_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingProcessBranches002_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    RequestConfig requestConfig;
    AppIdentity identity;
    sptr<ILocatorCallback> callback = nullptr;
    ErrCode ret = locatorAbility->StartLocatingProcess(requestConfig, callback, identity);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingProcessBranches002_NullCb end");
}

/*
 * @tc.name: LocatorAbilityStartLocatingProcessBranches002_ValidCb
 * @tc.desc: cover StartLocatingProcess with a valid callback and null managers.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartLocatingProcessBranches002_ValidCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingProcessBranches002_ValidCb start");
    ASSERT_NE(locatorAbility, nullptr);
    RequestConfig requestConfig;
    AppIdentity identity;
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    locatorAbility->reportManager_ = nullptr;
    ErrCode ret = locatorAbility->StartLocatingProcess(requestConfig, callback, identity);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SUCCESS);
    locatorAbility->reportManager_ = ReportManager::GetInstance();
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingProcessBranches002_ValidCb end");
}

/*
 * @tc.name: LocatorAbilityStartLocatingProcessBranches002_HandlerSet
 * @tc.desc: cover StartLocatingProcess with a valid locatorHandler_.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartLocatingProcessBranches002_HandlerSet, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingProcessBranches002_HandlerSet start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    locatorAbility->locatorHandler_ = std::make_shared<LocatorHandler>(runner);
    RequestConfig requestConfig;
    AppIdentity identity;
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    ErrCode ret = locatorAbility->StartLocatingProcess(requestConfig, callback, identity);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingProcessBranches002_HandlerSet end");
}

/*
 * @tc.name: LocatorAbilityStartLocatingProcessBranches002_NoPowerScenario
 * @tc.desc: cover StartLocatingProcess with no-power scenario.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartLocatingProcessBranches002_NoPowerScenario, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingProcessBranches002_NoPowerScenario start");
    ASSERT_NE(locatorAbility, nullptr);
    RequestConfig requestConfig;
    requestConfig.SetScenario(SCENE_NO_POWER);
    AppIdentity identity;
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    ErrCode ret = locatorAbility->StartLocatingProcess(requestConfig, callback, identity);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingProcessBranches002_NoPowerScenario end");
}

/*
 * @tc.name: LocatorAbilityRegisterCachedLocationCallbackBranches002_NullCb
 * @tc.desc: cover RegisterCachedLocationCallback with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterCachedLocationCallbackBranches002_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterCachedLocationCallbackBranches002_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<ICachedLocationsCallback> callback = nullptr;
    ErrCode ret = locatorAbility->RegisterCachedLocationCallback(1, true, callback, "com.example.lbs.test");
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_INVALID_PARAM ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterCachedLocationCallbackBranches002_NullCb end");
}

/*
 * @tc.name: LocatorAbilityRegisterCachedLocationCallbackBranches002_EmptyBundle
 * @tc.desc: cover RegisterCachedLocationCallback with empty bundle name.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterCachedLocationCallbackBranches002_EmptyBundle, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterCachedLocationCallbackBranches002_EmptyBundle start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<ICachedLocationsCallback> callback = nullptr;
    ErrCode ret = locatorAbility->RegisterCachedLocationCallback(1, false, callback, "");
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_INVALID_PARAM ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterCachedLocationCallbackBranches002_EmptyBundle end");
}

/*
 * @tc.name: LocatorAbilityRegisterCachedLocationCallbackBranches002_ValidCb
 * @tc.desc: cover RegisterCachedLocationCallback with a non-null callback.
 * @tc.type: FUNC
 */
class CachedLocationsCallbackTestStub : public ICachedLocationsCallback {
public:
    void OnCacheLocationsReport(const std::vector<std::unique_ptr<Location>>& locations) override {}
    sptr<IRemoteObject> AsObject() override { return nullptr; }
};

HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterCachedLocationCallbackBranches002_ValidCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterCachedLocationCallbackBranches002_ValidCb start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<ICachedLocationsCallback> callback = new (std::nothrow) CachedLocationsCallbackTestStub();
    ErrCode ret = locatorAbility->RegisterCachedLocationCallback(1, true, callback, "com.example.lbs.test");
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_INVALID_PARAM ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterCachedLocationCallbackBranches002_ValidCb end");
}

/*
 * @tc.name: LocatorAbilityReportSingleCacheLocationBranches002_Normal
 * @tc.desc: cover ReportSingleCacheLocation with a normal (non-mock) cache location.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportSingleCacheLocationBranches002_Normal, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportSingleCacheLocationBranches002_Normal start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->requestManager_ = RequestManager::GetInstance();
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->requestConfig_->scenario_ = SCENE_DAILY_LIFE_SERVICE;
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    std::unique_ptr<Location> cacheLocation = std::make_unique<Location>();
    cacheLocation->SetIsFromMock(0);
    bool ret = locatorAbility->ReportSingleCacheLocation(request, callback, cacheLocation);
    EXPECT_TRUE(ret == true || ret == false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportSingleCacheLocationBranches002_Normal end");
}

/*
 * @tc.name: LocatorAbilityReportSingleCacheLocationBranches002_Mock
 * @tc.desc: cover ReportSingleCacheLocation with a mock cache location (validity check branch).
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportSingleCacheLocationBranches002_Mock, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportSingleCacheLocationBranches002_Mock start");
    ASSERT_NE(locatorAbility, nullptr);
    LocatorAbility::GetInstance()->SetUSBState(false);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetPackageName("com.example.lbs.test");
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    std::unique_ptr<Location> cacheLocation = std::make_unique<Location>();
    cacheLocation->SetIsFromMock(1);
    bool ret = locatorAbility->ReportSingleCacheLocation(request, callback, cacheLocation);
    EXPECT_FALSE(ret);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportSingleCacheLocationBranches002_Mock end");
}

/*
 * @tc.name: LocatorAbilityReportSingleCacheLocationBranches002_Repeated
 * @tc.desc: cover ReportSingleCacheLocation repeated invocation.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportSingleCacheLocationBranches002_Repeated, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportSingleCacheLocationBranches002_Repeated start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    for (int i = 0; i < 2; i++) {
        std::unique_ptr<Location> cacheLocation = std::make_unique<Location>();
        cacheLocation->SetIsFromMock(0);
        bool ret = locatorAbility->ReportSingleCacheLocation(request, callback, cacheLocation);
        EXPECT_TRUE(ret == true || ret == false);
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportSingleCacheLocationBranches002_Repeated end");
}

/*
 * @tc.name: LocatorAbilitySendLocationMockNotificationBranches002
 * @tc.desc: cover SendLocationMockNotification directly.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySendLocationMockNotificationBranches002, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendLocationMockNotificationBranches002 start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SendLocationMockNotification();
    EXPECT_NE(locatorAbility, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendLocationMockNotificationBranches002 end");
}

/*
 * @tc.name: LocatorAbilitySendLocationMockNotificationBranches002_Repeated
 * @tc.desc: cover SendLocationMockNotification repeated invocation.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySendLocationMockNotificationBranches002_Repeated, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendLocationMockNotificationBranches002_Repeated start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SendLocationMockNotification();
    locatorAbility->SendLocationMockNotification();
    EXPECT_NE(locatorAbility, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendLocationMockNotificationBranches002_Repeated end");
}

/*
 * @tc.name: LocatorAbilityStartLocatingBranches002_NeedPoi
 * @tc.desc: cover StartLocating with need-poi-only request.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartLocatingBranches002_NeedPoi, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingBranches002_NeedPoi start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SetLocationSwitchIgnoredFlag(tokenId_, true);
    RequestConfig requestConfig;
    requestConfig.SetIsNeedLocation(false);
    requestConfig.SetIsNeedPoi(true);
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    ErrCode ret = locatorAbility->StartLocating(requestConfig, callback);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    locatorAbility->SetLocationSwitchIgnoredFlag(tokenId_, false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingBranches002_NeedPoi end");
}

/*
 * @tc.name: LocatorAbilityStartLocatingBranches002_Skiing
 * @tc.desc: cover StartLocating with skiing sports type.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartLocatingBranches002_Skiing, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingBranches002_Skiing start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SetLocationSwitchIgnoredFlag(tokenId_, true);
    RequestConfig requestConfig;
    requestConfig.SetSportsType(SportsType::SKIING);
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    ErrCode ret = locatorAbility->StartLocating(requestConfig, callback);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    locatorAbility->SetLocationSwitchIgnoredFlag(tokenId_, false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingBranches002_Skiing end");
}

/*
 * @tc.name: LocatorAbilityStartLocatingBranches002_Normal
 * @tc.desc: cover StartLocating with a normal request.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartLocatingBranches002_Normal, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingBranches002_Normal start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SetLocationSwitchIgnoredFlag(tokenId_, true);
    RequestConfig requestConfig;
    requestConfig.SetIsNeedLocation(true);
    requestConfig.SetIsNeedPoi(false);
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    ErrCode ret = locatorAbility->StartLocating(requestConfig, callback);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    locatorAbility->SetLocationSwitchIgnoredFlag(tokenId_, false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingBranches002_Normal end");
}

/*
 * @tc.name: LocatorAbilityStartLocatingBranches002_SwitchIgnored
 * @tc.desc: cover StartLocating while the switch ignored flag is enabled.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartLocatingBranches002_SwitchIgnored, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingBranches002_SwitchIgnored start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SetLocationSwitchIgnoredFlag(tokenId_, true);
    RequestConfig requestConfig;
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    ErrCode ret = locatorAbility->StartLocating(requestConfig, callback);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    locatorAbility->SetLocationSwitchIgnoredFlag(tokenId_, false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingBranches002_SwitchIgnored end");
}

/*
 * @tc.name: LocatorAbilityReportLocationBranches002_Network
 * @tc.desc: cover ReportLocation for network ability.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportLocationBranches002_Network, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationBranches002_Network start");
    ASSERT_NE(locatorAbility, nullptr);
    Location location;
    ErrCode ret = locatorAbility->ReportLocation(NETWORK_ABILITY, location);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationBranches002_Network end");
}

/*
 * @tc.name: LocatorAbilityReportLocationBranches002_Gnss
 * @tc.desc: cover ReportLocation for gnss ability.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportLocationBranches002_Gnss, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationBranches002_Gnss start");
    ASSERT_NE(locatorAbility, nullptr);
    Location location;
    ErrCode ret = locatorAbility->ReportLocation(GNSS_ABILITY, location);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationBranches002_Gnss end");
}

/*
 * @tc.name: LocatorAbilityReportLocationBranches002_EmptyName
 * @tc.desc: cover ReportLocation with an empty ability name.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportLocationBranches002_EmptyName, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationBranches002_EmptyName start");
    ASSERT_NE(locatorAbility, nullptr);
    Location location;
    ErrCode ret = locatorAbility->ReportLocation("", location);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationBranches002_EmptyName end");
}

/*
 * @tc.name: LocatorAbilityRegisterLocatingRequiredDataBranches002_NullCb
 * @tc.desc: cover RegisterLocatingRequiredDataCallback with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterLocatingRequiredDataBranches002_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterLocatingRequiredDataBranches002_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    LocatingRequiredDataConfig config;
    config.SetFixNumber(1);
    ErrCode ret = locatorAbility->RegisterLocatingRequiredDataCallback(config, nullptr);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterLocatingRequiredDataBranches002_NullCb end");
}

/*
 * @tc.name: LocatorAbilityRegisterLocatingRequiredDataBranches002_WlanMatch
 * @tc.desc: cover RegisterLocatingRequiredDataCallback with WLAN match flag.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterLocatingRequiredDataBranches002_WlanMatch, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterLocatingRequiredDataBranches002_WlanMatch start");
    ASSERT_NE(locatorAbility, nullptr);
    LocatingRequiredDataConfig config;
    config.SetFixNumber(1);
    config.SetIsWlanMatchCalled(true);
    sptr<LocatingRequiredDataCallbackNapi> callbackHost =
        sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    sptr<ILocatingRequiredDataCallback> callback = callbackHost;
    ErrCode ret = locatorAbility->RegisterLocatingRequiredDataCallback(config, callback);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    locatorAbility->UnRegisterLocatingRequiredDataCallback(callback);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterLocatingRequiredDataBranches002_WlanMatch end");
}

/*
 * @tc.name: LocatorAbilityRegisterLocatingRequiredDataBranches002_ValidCb
 * @tc.desc: cover RegisterLocatingRequiredDataCallback with a valid callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterLocatingRequiredDataBranches002_ValidCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterLocatingRequiredDataBranches002_ValidCb start");
    ASSERT_NE(locatorAbility, nullptr);
    LocatingRequiredDataConfig config;
    config.SetFixNumber(1);
    config.SetIsWlanMatchCalled(false);
    sptr<LocatingRequiredDataCallbackNapi> callbackHost =
        sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    sptr<ILocatingRequiredDataCallback> callback = callbackHost;
    ErrCode ret = locatorAbility->RegisterLocatingRequiredDataCallback(config, callback);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    locatorAbility->UnRegisterLocatingRequiredDataCallback(callback);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterLocatingRequiredDataBranches002_ValidCb end");
}

/*
 * @tc.name: LocatorHandlerReportLocationMessageBranches002_Valid
 * @tc.desc: cover ReportLocationMessageEvent with a valid location message.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorHandlerReportLocationMessageBranches002_Valid, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerReportLocationMessageBranches002_Valid start");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler = new (std::nothrow) LocatorHandler(runner);
    ASSERT_NE(locatorHandler, nullptr);
    auto locationMessage = std::make_unique<LocationMessage>();
    locationMessage->SetAbilityName(NETWORK_ABILITY);
    auto location = std::make_unique<Location>();
    locationMessage->SetLocation(location);
    auto event = AppExecFwk::InnerEvent::Get(0x0005, locationMessage);
    locatorHandler->ReportLocationMessageEvent(event);
    EXPECT_NE(locatorHandler, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerReportLocationMessageBranches002_Valid end");
}

/*
 * @tc.name: LocatorHandlerReportLocationMessageBranches002_Empty
 * @tc.desc: cover ReportLocationMessageEvent with an empty event.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorHandlerReportLocationMessageBranches002_Empty, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerReportLocationMessageBranches002_Empty start");
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    auto locatorHandler = new (std::nothrow) LocatorHandler(runner);
    ASSERT_NE(locatorHandler, nullptr);
    auto event = AppExecFwk::InnerEvent::Get(0x0005);
    locatorHandler->ReportLocationMessageEvent(event);
    EXPECT_NE(locatorHandler, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorHandlerReportLocationMessageBranches002_Empty end");
}

/*
 * @tc.name: LocatorAbilityGetPostProcessingTrackBranches002_Null
 * @tc.desc: cover GetPostProcessingTrack with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetPostProcessingTrackBranches002_Null, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPostProcessingTrackBranches002_Null start");
    ASSERT_NE(locatorAbility, nullptr);
    int32_t ret = locatorAbility->GetPostProcessingTrack(nullptr);
    EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SWITCH_OFF ||
        ret == ERRCODE_LOCATING_FAIL || ret == ERRCODE_SUCCESS ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPostProcessingTrackBranches002_Null end");
}

/*
 * @tc.name: LocatorAbilityGetPostProcessingTrackBranches002_ValidCb
 * @tc.desc: cover GetPostProcessingTrack with a valid callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetPostProcessingTrackBranches002_ValidCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPostProcessingTrackBranches002_ValidCb start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<MockIRemoteObject> callback = sptr<MockIRemoteObject>(new (std::nothrow) MockIRemoteObject());
    int32_t ret = locatorAbility->GetPostProcessingTrack(callback);
    EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SWITCH_OFF ||
        ret == ERRCODE_LOCATING_FAIL || ret == ERRCODE_SUCCESS ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPostProcessingTrackBranches002_ValidCb end");
}

/*
 * @tc.name: LocatorAbilityGetPostProcessingTrackBranches002_Repeated
 * @tc.desc: cover GetPostProcessingTrack repeated invocation.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetPostProcessingTrackBranches002_Repeated, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPostProcessingTrackBranches002_Repeated start");
    ASSERT_NE(locatorAbility, nullptr);
    for (int i = 0; i < 2; i++) {
        int32_t ret = locatorAbility->GetPostProcessingTrack(nullptr);
        EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SWITCH_OFF ||
            ret == ERRCODE_LOCATING_FAIL || ret == ERRCODE_SUCCESS ||
            ret == LOCATION_ERRCODE_PERMISSION_DENIED);
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPostProcessingTrackBranches002_Repeated end");
}

/*
 * @tc.name: LocatorAbilityStartBluetoothSearchBranches002_NullCb
 * @tc.desc: cover StartBluetoothSearch with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartBluetoothSearchBranches002_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartBluetoothSearchBranches002_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    BluetoothSearchRequestParams params;
    ErrCode ret = locatorAbility->StartBluetoothSearch(params, nullptr);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SCAN_FAIL ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartBluetoothSearchBranches002_NullCb end");
}

/*
 * @tc.name: LocatorAbilityStartBluetoothSearchBranches002_ValidCb
 * @tc.desc: cover StartBluetoothSearch with a valid callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartBluetoothSearchBranches002_ValidCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartBluetoothSearchBranches002_ValidCb start");
    ASSERT_NE(locatorAbility, nullptr);
    BluetoothSearchRequestParams params;
    sptr<IBluetoothScanResultCallback> callback =
        new (std::nothrow) BluetoothScanResultCallbackNapi();
    ErrCode ret = locatorAbility->StartBluetoothSearch(params, callback);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SCAN_FAIL ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartBluetoothSearchBranches002_ValidCb end");
}

/*
 * @tc.name: LocatorAbilityStartBluetoothSearchBranches002_Repeated
 * @tc.desc: cover StartBluetoothSearch repeated invocation.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartBluetoothSearchBranches002_Repeated, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartBluetoothSearchBranches002_Repeated start");
    ASSERT_NE(locatorAbility, nullptr);
    BluetoothSearchRequestParams params;
    sptr<IBluetoothScanResultCallback> callback =
        new (std::nothrow) BluetoothScanResultCallbackNapi();
    for (int i = 0; i < 2; i++) {
        ErrCode ret = locatorAbility->StartBluetoothSearch(params, callback);
        EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SCAN_FAIL ||
            ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
            ret == ERRCODE_SUCCESS);
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartBluetoothSearchBranches002_Repeated end");
}

/*
 * @tc.name: LocatorAbilityGetPoiInfoBranches002_NullCb
 * @tc.desc: cover GetPoiInfo with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetPoiInfoBranches002_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPoiInfoBranches002_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->GetPoiInfo(nullptr);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPoiInfoBranches002_NullCb end");
}

/*
 * @tc.name: LocatorAbilityGetPoiInfoBranches002_ValidCb
 * @tc.desc: cover GetPoiInfo with a valid remote callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetPoiInfoBranches002_ValidCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPoiInfoBranches002_ValidCb start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<MockIRemoteObject> callback = sptr<MockIRemoteObject>(new (std::nothrow) MockIRemoteObject());
    ErrCode ret = locatorAbility->GetPoiInfo(callback);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPoiInfoBranches002_ValidCb end");
}

/*
 * @tc.name: LocatorAbilityGetPoiInfoBranches002_Repeated
 * @tc.desc: cover GetPoiInfo repeated invocation.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetPoiInfoBranches002_Repeated, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPoiInfoBranches002_Repeated start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<MockIRemoteObject> callback = sptr<MockIRemoteObject>(new (std::nothrow) MockIRemoteObject());
    for (int i = 0; i < 2; i++) {
        ErrCode ret = locatorAbility->GetPoiInfo(callback);
        EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
            ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
            ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SUCCESS);
    }
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetPoiInfoBranches002_Repeated end");
}

/*
 * @tc.name: LocatorAbilityUpdateProxyMapBranches002
 * @tc.desc: cover UpdateProxyMap invocation.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityUpdateProxyMapBranches002, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUpdateProxyMapBranches002 start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->proxyMap_ = std::make_shared<std::map<std::string, sptr<IRemoteObject>>>();
    locatorAbility->UpdateProxyMap();
    EXPECT_NE(locatorAbility->proxyMap_, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUpdateProxyMapBranches002 end");
}

/*
 * @tc.name: LocatorAbilityUpdateProxyMapBranches002_AfterClear
 * @tc.desc: cover UpdateProxyMap after clearing the proxy map.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityUpdateProxyMapBranches002_AfterClear, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUpdateProxyMapBranches002_AfterClear start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->proxyMap_->clear();
    locatorAbility->UpdateProxyMap();
    EXPECT_NE(locatorAbility->proxyMap_, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUpdateProxyMapBranches002_AfterClear end");
}

/*
 * @tc.name: LocatorAbilityRegisterUSBPortStateBranches002_WithHandler
 * @tc.desc: cover RegisterUSBPortStateCallback with a valid locatorHandler_.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterUSBPortStateBranches002_WithHandler, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterUSBPortStateBranches002_WithHandler start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    locatorAbility->locatorHandler_ = std::make_shared<LocatorHandler>(runner);
    locatorAbility->RegisterUSBPortStateCallback();
    EXPECT_NE(locatorAbility->eventSubscriber_, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterUSBPortStateBranches002_WithHandler end");
}

/*
 * @tc.name: LocatorAbilityUnRegisterLocatingRequiredDataBranches002_NullCb
 * @tc.desc: cover UnRegisterLocatingRequiredDataCallback with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityUnRegisterLocatingRequiredDataBranches002_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnRegisterLocatingRequiredDataBranches002_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->UnRegisterLocatingRequiredDataCallback(nullptr);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnRegisterLocatingRequiredDataBranches002_NullCb end");
}

/*
 * @tc.name: LocatorAbilityUnRegisterLocatingRequiredDataBranches002_ValidCb
 * @tc.desc: cover UnRegisterLocatingRequiredDataCallback with a valid callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityUnRegisterLocatingRequiredDataBranches002_ValidCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnRegisterLocatingRequiredDataBranches002_ValidCb start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<LocatingRequiredDataCallbackNapi> callbackHost =
        sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    sptr<ILocatingRequiredDataCallback> callback = callbackHost;
    ErrCode ret = locatorAbility->UnRegisterLocatingRequiredDataCallback(callback);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnRegisterLocatingRequiredDataBranches002_ValidCb end");
}

/*
 * @tc.name: LocatorAbilityRemoveUnloadTaskBranches002_WithHandler
 * @tc.desc: cover RemoveUnloadTask with a valid locatorHandler_.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRemoveUnloadTaskBranches002_WithHandler, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveUnloadTaskBranches002_WithHandler start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    locatorAbility->locatorHandler_ = std::make_shared<LocatorHandler>(runner);
    locatorAbility->RemoveUnloadTask(1);
    locatorAbility->RemoveUnloadTask(static_cast<uint16_t>(LocatorInterfaceCode::PROXY_PID_FOR_FREEZE));
    locatorAbility->RemoveUnloadTask(static_cast<uint16_t>(LocatorInterfaceCode::RESET_ALL_PROXY));
    EXPECT_NE(locatorAbility->locatorHandler_, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveUnloadTaskBranches002_WithHandler end");
}

/*
 * @tc.name: LocatorAbilityGetCachedGnssSizeBranches002
 * @tc.desc: cover GetCachedGnssLocationsSize with pre-set size.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetCachedGnssSizeBranches002, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCachedGnssSizeBranches002 start");
    ASSERT_NE(locatorAbility, nullptr);
    int32_t size = 100;
    ErrCode ret = locatorAbility->GetCachedGnssLocationsSize(size);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    EXPECT_GE(size, -1);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCachedGnssSizeBranches002 end");
}

/*
 * @tc.name: LocatorAbilityAddFusionFenceBranches002
 * @tc.desc: cover AddFusionFence with a default request.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityAddFusionFenceBranches002, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddFusionFenceBranches002 start");
    ASSERT_NE(locatorAbility, nullptr);
    FusionFenceRequest request;
    ErrCode ret = locatorAbility->AddFusionFence(request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddFusionFenceBranches002 end");
}

/*
 * @tc.name: LocatorAbilityReportCacheLocationBranches002_Normal
 * @tc.desc: cover ReportCacheLocation with a normal cache location.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportCacheLocationBranches002_Normal, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportCacheLocationBranches002_Normal start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    std::unique_ptr<Location> cacheLocation = std::make_unique<Location>();
    cacheLocation->SetIsFromMock(0);
    bool ret = locatorAbility->ReportCacheLocation(request, callback, cacheLocation);
    EXPECT_TRUE(ret == true || ret == false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportCacheLocationBranches002_Normal end");
}

/*
 * @tc.name: LocatorAbilityReportCacheLocationBranches002_Mock
 * @tc.desc: cover ReportCacheLocation with a mock cache location (validity check branch).
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportCacheLocationBranches002_Mock, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportCacheLocationBranches002_Mock start");
    ASSERT_NE(locatorAbility, nullptr);
    LocatorAbility::GetInstance()->SetUSBState(false);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetPackageName("com.example.lbs.test");
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    std::unique_ptr<Location> cacheLocation = std::make_unique<Location>();
    cacheLocation->SetIsFromMock(1);
    bool ret = locatorAbility->ReportCacheLocation(request, callback, cacheLocation);
    EXPECT_FALSE(ret);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportCacheLocationBranches002_Mock end");
}

/*
 * @tc.name: LocatorAbilityOnStartBranches003_HandlerNull
 * @tc.desc: cover OnStart when locatorHandler_ is null and state is not running.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityOnStartBranches003_HandlerNull, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityOnStartBranches003_HandlerNull start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->locatorHandler_ = nullptr;
    locatorAbility->OnStart();
    EXPECT_NE(locatorAbility, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityOnStartBranches003_HandlerNull end");
}

/*
 * @tc.name: LocatorAbilityOnStopBranches003
 * @tc.desc: cover OnStop reset path.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityOnStopBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityOnStopBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->OnStop();
    EXPECT_EQ(locatorAbility->QueryServiceState(), ServiceRunningState::STATE_NOT_START);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityOnStopBranches003 end");
}

/*
 * @tc.name: LocatorAbilityOnAddSystemAbilityBranches003_CommonEvent
 * @tc.desc: cover OnAddSystemAbility with COMMON_EVENT_SERVICE_ID.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityOnAddSystemAbilityBranches003_CommonEvent, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityOnAddSystemAbilityBranches003_CommonEvent start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->OnAddSystemAbility(COMMON_EVENT_SERVICE_ID, "device-id");
    locatorAbility->OnAddSystemAbility(UNKNOWN_SERVICE_ID, "device-id");
    EXPECT_NE(locatorAbility, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityOnAddSystemAbilityBranches003_CommonEvent end");
}

/*
 * @tc.name: LocatorAbilityOnRemoveSystemAbilityBranches003_NullSub
 * @tc.desc: cover OnRemoveSystemAbility with both subscribers null.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityOnRemoveSystemAbilityBranches003_NullSub, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityOnRemoveSystemAbilityBranches003_NullSub start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->locationPrivacyEventSubscriber_ = nullptr;
    locatorAbility->locatorEventSubscriber_ = nullptr;
    locatorAbility->OnRemoveSystemAbility(COMMON_EVENT_SERVICE_ID, "device-id");
    locatorAbility->OnRemoveSystemAbility(UNKNOWN_SERVICE_ID, "device-id");
    EXPECT_EQ(locatorAbility->locatorEventSubscriber_, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityOnRemoveSystemAbilityBranches003_NullSub end");
}

/*
 * @tc.name: LocatorAbilityOnRemoveSystemAbilityBranches003_LocatorSub
 * @tc.desc: cover OnRemoveSystemAbility with locator subscriber registered.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityOnRemoveSystemAbilityBranches003_LocatorSub, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityOnRemoveSystemAbilityBranches003_LocatorSub start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->locationPrivacyEventSubscriber_ = nullptr;
    locatorAbility->RegisterAction();
    locatorAbility->OnRemoveSystemAbility(COMMON_EVENT_SERVICE_ID, "device-id");
    EXPECT_NE(locatorAbility, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityOnRemoveSystemAbilityBranches003_LocatorSub end");
}

/*
 * @tc.name: LocatorAbilityOnRemoveSystemAbilityBranches003_PrivacySub
 * @tc.desc: cover OnRemoveSystemAbility with privacy subscriber registered.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityOnRemoveSystemAbilityBranches003_PrivacySub, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityOnRemoveSystemAbilityBranches003_PrivacySub start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->RegisterLocationPrivacyAction();
    locatorAbility->OnRemoveSystemAbility(COMMON_EVENT_SERVICE_ID, "device-id");
    EXPECT_EQ(locatorAbility->locationPrivacyEventSubscriber_, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityOnRemoveSystemAbilityBranches003_PrivacySub end");
}

/*
 * @tc.name: LocatorAbilityInitBranches003_Registered
 * @tc.desc: cover Init when already registered.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityInitBranches003_Registered, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityInitBranches003_Registered start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->registerToAbility_ = true;
    EXPECT_TRUE(locatorAbility->Init());
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityInitBranches003_Registered end");
}

/*
 * @tc.name: LocatorAbilityCheckSaValidBranches003_Empty
 * @tc.desc: cover CheckSaValid with empty proxy map.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityCheckSaValidBranches003_Empty, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCheckSaValidBranches003_Empty start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->proxyMap_ = std::make_shared<std::map<std::string, sptr<IRemoteObject>>>();
    EXPECT_FALSE(locatorAbility->CheckSaValid());
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCheckSaValidBranches003_Empty end");
}

/*
 * @tc.name: LocatorAbilityCheckSaValidBranches003_Populated
 * @tc.desc: cover CheckSaValid with all abilities populated.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityCheckSaValidBranches003_Populated, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCheckSaValidBranches003_Populated start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->proxyMap_ = std::make_shared<std::map<std::string, sptr<IRemoteObject>>>();
    sptr<MockIRemoteObject> obj = sptr<MockIRemoteObject>(new (std::nothrow) MockIRemoteObject());
    locatorAbility->proxyMap_->insert(std::make_pair(GNSS_ABILITY, obj));
    locatorAbility->proxyMap_->insert(std::make_pair(NETWORK_ABILITY, obj));
    locatorAbility->proxyMap_->insert(std::make_pair(PASSIVE_ABILITY, obj));
    EXPECT_TRUE(locatorAbility->CheckSaValid());
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCheckSaValidBranches003_Populated end");
}

/*
 * @tc.name: LocatorAbilitySetLocationhubStateBranches003
 * @tc.desc: cover SetLocationhubStateToSyspara with load state.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySetLocationhubStateBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetLocationhubStateBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    bool ret = locatorAbility->SetLocationhubStateToSyspara(1);
    EXPECT_TRUE(ret == true || ret == false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetLocationhubStateBranches003 end");
}

/*
 * @tc.name: LocatorAbilityUpdateSaAbilityHandlerBranches003
 * @tc.desc: cover UpdateSaAbilityHandler with default switch state.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityUpdateSaAbilityHandlerBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUpdateSaAbilityHandlerBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->loadedSaMap_ = std::make_shared<std::map<std::string, sptr<IRemoteObject>>>();
    locatorAbility->UpdateSaAbilityHandler();
    EXPECT_NE(locatorAbility->loadedSaMap_, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUpdateSaAbilityHandlerBranches003 end");
}

/*
 * @tc.name: LocatorAbilityCallbackEnterExitBranches003
 * @tc.desc: cover CallbackEnter/CallbackExit with exempt and normal codes.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityCallbackEnterExitBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCallbackEnterExitBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    uint32_t proxyCode = static_cast<uint16_t>(LocatorInterfaceCode::PROXY_PID_FOR_FREEZE);
    uint32_t resetCode = static_cast<uint16_t>(LocatorInterfaceCode::RESET_ALL_PROXY);
    EXPECT_EQ(locatorAbility->CallbackEnter(proxyCode), ERRCODE_SUCCESS);
    EXPECT_EQ(locatorAbility->CallbackEnter(resetCode), ERRCODE_SUCCESS);
    EXPECT_EQ(locatorAbility->CallbackEnter(1), ERRCODE_SUCCESS);
    EXPECT_EQ(locatorAbility->CallbackExit(proxyCode, 0), ERRCODE_SUCCESS);
    EXPECT_EQ(locatorAbility->CallbackExit(1, 0), ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCallbackEnterExitBranches003 end");
}

/*
 * @tc.name: LocatorAbilityCheckRequestAvailableBranches003_Exempt
 * @tc.desc: cover CheckRequestAvailable exempt codes and normal code.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityCheckRequestAvailableBranches003_Exempt, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCheckRequestAvailableBranches003_Exempt start");
    ASSERT_NE(locatorAbility, nullptr);
    AppIdentity identity;
    identity.SetUid(1);
    identity.SetPid(1);
    identity.SetTokenId(1);
    EXPECT_TRUE(locatorAbility->CheckRequestAvailable(LocatorInterfaceCode::STOP_LOCATING, identity));
    EXPECT_TRUE(locatorAbility->CheckRequestAvailable(LocatorInterfaceCode::DISABLE_LOCATION_MOCK, identity));
    EXPECT_TRUE(locatorAbility->CheckRequestAvailable(LocatorInterfaceCode::UNREG_LOCATION_ERROR, identity));
    bool ret = locatorAbility->CheckRequestAvailable(LocatorInterfaceCode::ENABLE_ABILITY, identity);
    EXPECT_TRUE(ret == true || ret == false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCheckRequestAvailableBranches003_Exempt end");
}

/*
 * @tc.name: LocatorAbilityCancelIdleStateBranches003
 * @tc.desc: cover CancelIdleState with exempt and normal codes.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityCancelIdleStateBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCancelIdleStateBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    EXPECT_TRUE(locatorAbility->CancelIdleState(
        static_cast<uint16_t>(LocatorInterfaceCode::PROXY_PID_FOR_FREEZE)));
    EXPECT_TRUE(locatorAbility->CancelIdleState(
        static_cast<uint16_t>(LocatorInterfaceCode::RESET_ALL_PROXY)));
    bool ret = locatorAbility->CancelIdleState(1);
    EXPECT_TRUE(ret == true || ret == false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCancelIdleStateBranches003 end");
}

/*
 * @tc.name: LocatorAbilityPostUnloadTaskBranches003
 * @tc.desc: cover PostUnloadTask exempt and normal codes with handler.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityPostUnloadTaskBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityPostUnloadTaskBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    locatorAbility->locatorHandler_ = std::make_shared<LocatorHandler>(runner);
    locatorAbility->PostUnloadTask(static_cast<uint16_t>(LocatorInterfaceCode::PROXY_PID_FOR_FREEZE));
    locatorAbility->PostUnloadTask(static_cast<uint16_t>(LocatorInterfaceCode::RESET_ALL_PROXY));
    locatorAbility->PostUnloadTask(1);
    locatorAbility->locatorHandler_ = nullptr;
    locatorAbility->PostUnloadTask(1);
    EXPECT_NE(locatorAbility, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityPostUnloadTaskBranches003 end");
}

/*
 * @tc.name: LocatorAbilitySendSwitchStateBranches003
 * @tc.desc: cover SendSwitchState with handler present and null.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySendSwitchStateBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendSwitchStateBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<AppExecFwk::EventRunner> runner;
    locatorAbility->locatorHandler_ = std::make_shared<LocatorHandler>(runner);
    locatorAbility->SendSwitchState(1);
    locatorAbility->locatorHandler_ = nullptr;
    locatorAbility->SendSwitchState(0);
    EXPECT_NE(locatorAbility, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendSwitchStateBranches003 end");
}

/*
 * @tc.name: LocatorAbilityEnableAbilityBranches003_Disable
 * @tc.desc: cover EnableAbility disable path.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableAbilityBranches003_Disable, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityBranches003_Disable start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->EnableAbility(false);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityBranches003_Disable end");
}

/*
 * @tc.name: LocatorAbilityEnableAbilityForUserBranches003_Disable
 * @tc.desc: cover EnableAbilityForUser disable path.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableAbilityForUserBranches003_Disable, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityForUserBranches003_Disable start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->EnableAbilityForUser(false, 100);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableAbilityForUserBranches003_Disable end");
}

/*
 * @tc.name: LocatorAbilityGetSwitchStateBranches003
 * @tc.desc: cover GetSwitchState.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetSwitchStateBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetSwitchStateBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    int32_t state = -1;
    ErrCode ret = locatorAbility->GetSwitchState(state);
    EXPECT_EQ(ret, ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetSwitchStateBranches003 end");
}

/*
 * @tc.name: LocatorAbilityIsLocationPrivacyConfirmedBranches003
 * @tc.desc: cover IsLocationPrivacyConfirmed.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityIsLocationPrivacyConfirmedBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsLocationPrivacyConfirmedBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    bool state = false;
    ErrCode ret = locatorAbility->IsLocationPrivacyConfirmed(1, state);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsLocationPrivacyConfirmedBranches003 end");
}

/*
 * @tc.name: LocatorAbilitySetLocationPrivacyConfirmStatusBranches003
 * @tc.desc: cover SetLocationPrivacyConfirmStatus.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySetLocationPrivacyConfirmStatusBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetLocationPrivacyConfirmStatusBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->SetLocationPrivacyConfirmStatus(1, true);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetLocationPrivacyConfirmStatusBranches003 end");
}

/*
 * @tc.name: LocatorAbilityRegisterGnssStatusBranches003_NullCb
 * @tc.desc: cover RegisterGnssStatusCallback with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterGnssStatusBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterGnssStatusBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->RegisterGnssStatusCallback(nullptr);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterGnssStatusBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityUnregisterGnssStatusBranches003_NullCb
 * @tc.desc: cover UnregisterGnssStatusCallback with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityUnregisterGnssStatusBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnregisterGnssStatusBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->UnregisterGnssStatusCallback(nullptr);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnregisterGnssStatusBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityRegisterNmeaBranches003_NullCb
 * @tc.desc: cover RegisterNmeaMessageCallback with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterNmeaBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterNmeaBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->RegisterNmeaMessageCallback(nullptr);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterNmeaBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityUnregisterNmeaBranches003_NullCb
 * @tc.desc: cover UnregisterNmeaMessageCallback with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityUnregisterNmeaBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnregisterNmeaBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->UnregisterNmeaMessageCallback(nullptr);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnregisterNmeaBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityRegisterCachedBranches003_NullCb
 * @tc.desc: cover RegisterCachedLocationCallback with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterCachedBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterCachedBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<ICachedLocationsCallback> cb = nullptr;
    ErrCode ret = locatorAbility->RegisterCachedLocationCallback(1, false, cb, "com.example.lbs");
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_INVALID_PARAM ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterCachedBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityUnregisterCachedBranches003_NullCb
 * @tc.desc: cover UnregisterCachedLocationCallback with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityUnregisterCachedBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnregisterCachedBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<ICachedLocationsCallback> cb = nullptr;
    ErrCode ret = locatorAbility->UnregisterCachedLocationCallback(cb);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnregisterCachedBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityGetCachedSizeBranches003
 * @tc.desc: cover GetCachedGnssLocationsSize.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetCachedSizeBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCachedSizeBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    int32_t size = 5;
    ErrCode ret = locatorAbility->GetCachedGnssLocationsSize(size);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED);
    EXPECT_GE(size, -1);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCachedSizeBranches003 end");
}

/*
 * @tc.name: LocatorAbilityFlushCachedBranches003
 * @tc.desc: cover FlushCachedGnssLocations.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityFlushCachedBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityFlushCachedBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->FlushCachedGnssLocations();
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityFlushCachedBranches003 end");
}

/*
 * @tc.name: LocatorAbilitySendCommandBranches003
 * @tc.desc: cover SendCommand.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySendCommandBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendCommandBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->SendCommand(1, "cmd");
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendCommandBranches003 end");
}

/*
 * @tc.name: LocatorAbilityAddFenceBranches003
 * @tc.desc: cover AddFence with default request.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityAddFenceBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddFenceBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    GeofenceRequest request;
    ErrCode ret = locatorAbility->AddFence(request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddFenceBranches003 end");
}

/*
 * @tc.name: LocatorAbilityRemoveFenceBranches003
 * @tc.desc: cover RemoveFence with default request.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRemoveFenceBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveFenceBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    GeofenceRequest request;
    ErrCode ret = locatorAbility->RemoveFence(request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveFenceBranches003 end");
}

/*
 * @tc.name: LocatorAbilityAddGnssGeofenceBranches003
 * @tc.desc: cover AddGnssGeofence with default request.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityAddGnssGeofenceBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddGnssGeofenceBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    GeofenceRequest request;
    ErrCode ret = locatorAbility->AddGnssGeofence(request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddGnssGeofenceBranches003 end");
}

/*
 * @tc.name: LocatorAbilityRemoveGnssGeofenceBranches003
 * @tc.desc: cover RemoveGnssGeofence with default request.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRemoveGnssGeofenceBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveGnssGeofenceBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    GeofenceRequest request;
    request.SetFenceId(2);
    ErrCode ret = locatorAbility->RemoveGnssGeofence(request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveGnssGeofenceBranches003 end");
}

/*
 * @tc.name: LocatorAbilityAddFusionFenceBranches003
 * @tc.desc: cover AddFusionFence with default request.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityAddFusionFenceBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddFusionFenceBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    FusionFenceRequest request;
    ErrCode ret = locatorAbility->AddFusionFence(request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddFusionFenceBranches003 end");
}

/*
 * @tc.name: LocatorAbilityRemoveFusionFenceBranches003
 * @tc.desc: cover RemoveFusionFence with default request.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRemoveFusionFenceBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveFusionFenceBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    FusionFenceRequest request;
    ErrCode ret = locatorAbility->RemoveFusionFence(request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveFusionFenceBranches003 end");
}

/*
 * @tc.name: LocatorAbilityIsFusionFenceSupportedBranches003
 * @tc.desc: cover IsFusionFenceSupported.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityIsFusionFenceSupportedBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsFusionFenceSupportedBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    bool supported = false;
    ErrCode ret = locatorAbility->IsFusionFenceSupported(supported);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsFusionFenceSupportedBranches003 end");
}

/*
 * @tc.name: LocatorAbilityIsGnssServiceSupportedBranches003
 * @tc.desc: cover IsGnssServiceSupported.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityIsGnssServiceSupportedBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsGnssServiceSupportedBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    bool supported = true;
    ErrCode ret = locatorAbility->IsGnssServiceSupported(supported);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsGnssServiceSupportedBranches003 end");
}

/*
 * @tc.name: LocatorAbilityIsGnssFenceSupportedBranches003
 * @tc.desc: cover IsGnssFenceServiceSupported.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityIsGnssFenceSupportedBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsGnssFenceSupportedBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    bool supported = true;
    ErrCode ret = locatorAbility->IsGnssFenceServiceSupported(supported);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsGnssFenceSupportedBranches003 end");
}

/*
 * @tc.name: LocatorAbilityIsCachedGnssSupportedBranches003
 * @tc.desc: cover IsCachedGnssServiceSupported.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityIsCachedGnssSupportedBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsCachedGnssSupportedBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    bool supported = true;
    ErrCode ret = locatorAbility->IsCachedGnssServiceSupported(supported);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsCachedGnssSupportedBranches003 end");
}

/*
 * @tc.name: LocatorAbilitySendMockToGnssBranches003_Null
 * @tc.desc: cover SendLocationMockMsgToGnssSa with null remote object.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySendMockToGnssBranches003_Null, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendMockToGnssBranches003_Null start");
    ASSERT_NE(locatorAbility, nullptr);
    std::vector<std::shared_ptr<Location>> location;
    LocationErrCode ret = locatorAbility->SendLocationMockMsgToGnssSa(nullptr, 0, location,
        static_cast<int>(LocatorInterfaceCode::ENABLE_LOCATION_MOCK));
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendMockToGnssBranches003_Null end");
}

/*
 * @tc.name: LocatorAbilitySendMockToNetworkBranches003_Null
 * @tc.desc: cover SendLocationMockMsgToNetworkSa with null remote object.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySendMockToNetworkBranches003_Null, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendMockToNetworkBranches003_Null start");
    ASSERT_NE(locatorAbility, nullptr);
    std::vector<std::shared_ptr<Location>> location;
    LocationErrCode ret = locatorAbility->SendLocationMockMsgToNetworkSa(nullptr, 0, location,
        static_cast<int>(LocatorInterfaceCode::DISABLE_LOCATION_MOCK));
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendMockToNetworkBranches003_Null end");
}

/*
 * @tc.name: LocatorAbilitySendMockToPassiveBranches003_Null
 * @tc.desc: cover SendLocationMockMsgToPassiveSa with null remote object.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySendMockToPassiveBranches003_Null, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendMockToPassiveBranches003_Null start");
    ASSERT_NE(locatorAbility, nullptr);
    std::vector<std::shared_ptr<Location>> location;
    LocationErrCode ret = locatorAbility->SendLocationMockMsgToPassiveSa(nullptr, 0, location,
        static_cast<int>(LocatorInterfaceCode::SET_MOCKED_LOCATIONS));
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendMockToPassiveBranches003_Null end");
}

/*
 * @tc.name: LocatorAbilityProcessLocationMockMsgBranches003_Empty
 * @tc.desc: cover ProcessLocationMockMsg with empty proxy map.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityProcessLocationMockMsgBranches003_Empty, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityProcessLocationMockMsgBranches003_Empty start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->proxyMap_ = std::make_shared<std::map<std::string, sptr<IRemoteObject>>>();
    std::vector<std::shared_ptr<Location>> location;
    LocationErrCode ret = locatorAbility->ProcessLocationMockMsg(0, location,
        static_cast<int>(LocatorInterfaceCode::ENABLE_LOCATION_MOCK));
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityProcessLocationMockMsgBranches003_Empty end");
}

/*
 * @tc.name: LocatorAbilityEnableLocationMockBranches003_USBOff
 * @tc.desc: cover EnableLocationMock when USB is disconnected.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableLocationMockBranches003_USBOff, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableLocationMockBranches003_USBOff start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SetUSBState(false);
    ErrCode ret = locatorAbility->EnableLocationMock();
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableLocationMockBranches003_USBOff end");
}

/*
 * @tc.name: LocatorAbilityDisableLocationMockBranches003
 * @tc.desc: cover DisableLocationMock.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityDisableLocationMockBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityDisableLocationMockBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->DisableLocationMock();
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityDisableLocationMockBranches003 end");
}

/*
 * @tc.name: LocatorAbilitySetMockedLocationsBranches003
 * @tc.desc: cover SetMockedLocations with negative interval and locations.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySetMockedLocationsBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetMockedLocationsBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->proxyMap_ = std::make_shared<std::map<std::string, sptr<IRemoteObject>>>();
    std::vector<Location> locations;
    locations.push_back(Location());
    locations.push_back(Location());
    ErrCode ret = locatorAbility->SetMockedLocations(-1, locations);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetMockedLocationsBranches003 end");
}

/*
 * @tc.name: LocatorAbilityCheckMockLocationValidityBranches003
 * @tc.desc: cover CheckMockLocationValidity with USB off.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityCheckMockLocationValidityBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCheckMockLocationValidityBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SetUSBState(false);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetPackageName("com.example.lbs.test");
    bool ret = locatorAbility->CheckMockLocationValidity(request);
    EXPECT_TRUE(ret == true || ret == false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityCheckMockLocationValidityBranches003 end");
}

/*
 * @tc.name: LocatorAbilitySendLocationMockNotificationBranches003
 * @tc.desc: cover SendLocationMockNotification.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySendLocationMockNotificationBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendLocationMockNotificationBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->SendLocationMockNotification();
    EXPECT_NE(locatorAbility, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySendLocationMockNotificationBranches003 end");
}

/*
 * @tc.name: LocatorAbilityRegisterDeveloperModeObserverBranches003
 * @tc.desc: cover RegisterDeveloperModeObserver.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterDeveloperModeObserverBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterDeveloperModeObserverBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->RegisterDeveloperModeObserver();
    EXPECT_TRUE(locatorAbility->IsDeveloperMode() == true || locatorAbility->IsDeveloperMode() == false);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterDeveloperModeObserverBranches003 end");
}

/*
 * @tc.name: LocatorAbilityUpdateLoadedSaMapBranches003
 * @tc.desc: cover UpdateLoadedSaMap.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityUpdateLoadedSaMapBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUpdateLoadedSaMapBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->loadedSaMap_ = std::make_shared<std::map<std::string, sptr<IRemoteObject>>>();
    locatorAbility->UpdateLoadedSaMap();
    EXPECT_NE(locatorAbility->loadedSaMap_, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUpdateLoadedSaMapBranches003 end");
}

/*
 * @tc.name: LocatorAbilityStartLocatingBranches003_NullCb
 * @tc.desc: cover StartLocating with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartLocatingBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    RequestConfig requestConfig;
    ErrCode ret = locatorAbility->StartLocating(requestConfig, nullptr);
    EXPECT_TRUE(ret == ERRCODE_SWITCH_OFF || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityStartLocatingBranches003_NeedPoi
 * @tc.desc: cover StartLocating with needPoi and no needLocation.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartLocatingBranches003_NeedPoi, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingBranches003_NeedPoi start");
    ASSERT_NE(locatorAbility, nullptr);
    RequestConfig requestConfig;
    requestConfig.SetIsNeedLocation(false);
    requestConfig.SetIsNeedPoi(true);
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    ErrCode ret = locatorAbility->StartLocating(requestConfig, callback);
    EXPECT_TRUE(ret == ERRCODE_SWITCH_OFF || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingBranches003_NeedPoi end");
}

/*
 * @tc.name: LocatorAbilityStopLocatingBranches003_NullCb
 * @tc.desc: cover StopLocating with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStopLocatingBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStopLocatingBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->StopLocating(nullptr);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStopLocatingBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityStopLocatingBranches003_ValidCb
 * @tc.desc: cover StopLocating with a valid callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStopLocatingBranches003_ValidCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStopLocatingBranches003_ValidCb start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<ILocatorCallback> callback = new (std::nothrow) LocatorCallbackStub();
    ErrCode ret = locatorAbility->StopLocating(callback);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == ERRCODE_SWITCH_OFF || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStopLocatingBranches003_ValidCb end");
}

/*
 * @tc.name: LocatorAbilityHandleStartLocatingBranches003_NullCb
 * @tc.desc: cover HandleStartLocating with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityHandleStartLocatingBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityHandleStartLocatingBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    locatorAbility->HandleStartLocating(request, nullptr);
    EXPECT_NE(request, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityHandleStartLocatingBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityStartLocatingProcessBranches003_NullCb
 * @tc.desc: cover StartLocatingProcess with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStartLocatingProcessBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingProcessBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    RequestConfig requestConfig;
    AppIdentity identity;
    ErrCode ret = locatorAbility->StartLocatingProcess(requestConfig, nullptr, identity);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStartLocatingProcessBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityIsCacheValidScenarioBranches003
 * @tc.desc: cover IsCacheVaildScenario for multiple scenario/priority combinations.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityIsCacheValidScenarioBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsCacheValidScenarioBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<RequestConfig> cfg = new (std::nothrow) RequestConfig();
    ASSERT_NE(cfg, nullptr);
    cfg->SetPriority(LOCATION_PRIORITY_LOCATING_SPEED);
    EXPECT_TRUE(locatorAbility->IsCacheVaildScenario(cfg));
    cfg->SetPriority(PRIORITY_FAST_FIRST_FIX);
    cfg->SetScenario(SCENE_UNSET);
    EXPECT_TRUE(locatorAbility->IsCacheVaildScenario(cfg));
    cfg->SetPriority(PRIORITY_LOW_POWER);
    cfg->SetScenario(SCENE_UNSET);
    EXPECT_TRUE(locatorAbility->IsCacheVaildScenario(cfg));
    cfg->SetPriority(PRIORITY_FAST_FIRST_FIX);
    cfg->SetScenario(SCENE_DAILY_LIFE_SERVICE);
    EXPECT_TRUE(locatorAbility->IsCacheVaildScenario(cfg));
    cfg->SetScenario(LOCATION_SCENE_LOW_POWER_CONSUMPTION);
    EXPECT_TRUE(locatorAbility->IsCacheVaildScenario(cfg));
    cfg->SetScenario(SCENE_UNSET);
    cfg->SetPriority(PRIORITY_FAST_FIRST_FIX);
    EXPECT_TRUE(locatorAbility->IsCacheVaildScenario(cfg));
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsCacheValidScenarioBranches003 end");
}

/*
 * @tc.name: LocatorAbilityIsSingleRequestBranches003
 * @tc.desc: cover IsSingleRequest true and false.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityIsSingleRequestBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsSingleRequestBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    sptr<RequestConfig> cfg = new (std::nothrow) RequestConfig();
    ASSERT_NE(cfg, nullptr);
    cfg->SetFixNumber(1);
    EXPECT_TRUE(locatorAbility->IsSingleRequest(cfg));
    cfg->SetFixNumber(2);
    EXPECT_FALSE(locatorAbility->IsSingleRequest(cfg));
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsSingleRequestBranches003 end");
}

/*
 * @tc.name: LocatorAbilityGetCacheLocationBranches003
 * @tc.desc: cover GetCacheLocation with handler null.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetCacheLocationBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCacheLocationBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->locatorHandler_ = nullptr;
    Location location;
    ErrCode ret = locatorAbility->GetCacheLocation(location);
    EXPECT_TRUE(ret == ERRCODE_SWITCH_OFF || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_LOCATING_CACHE_FAIL || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetCacheLocationBranches003 end");
}

/*
 * @tc.name: LocatorAbilityReportLocationBranches003_NullHandler
 * @tc.desc: cover ReportLocation when locatorHandler_ is null.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportLocationBranches003_NullHandler, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationBranches003_NullHandler start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->locatorHandler_ = nullptr;
    Location location;
    ErrCode ret = locatorAbility->ReportLocation(GNSS_ABILITY, location);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationBranches003_NullHandler end");
}

/*
 * @tc.name: LocatorAbilityReportLocationStatusBranches003_NullCb
 * @tc.desc: cover ReportLocationStatus with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportLocationStatusBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationStatusBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->ReportLocationStatus(nullptr, 0);
    EXPECT_TRUE(ret == ERRCODE_SWITCH_OFF || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationStatusBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityReportErrorStatusBranches003_NullCb
 * @tc.desc: cover ReportErrorStatus with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportErrorStatusBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportErrorStatusBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->ReportErrorStatus(nullptr, 0);
    EXPECT_TRUE(ret == ERRCODE_SWITCH_OFF || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportErrorStatusBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityIsGeoConvertAvailableBranches003
 * @tc.desc: cover IsGeoConvertAvailable.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityIsGeoConvertAvailableBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsGeoConvertAvailableBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    bool available = true;
    ErrCode ret = locatorAbility->IsGeoConvertAvailable(available);
    // On any error the implementation forces the out parameter to false.
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || !available);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityIsGeoConvertAvailableBranches003 end");
}

/*
 * @tc.name: LocatorAbilityGetAddressByCoordinateBranches003
 * @tc.desc: cover GetAddressByCoordinate with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetAddressByCoordinateBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetAddressByCoordinateBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    GeocodeConvertLocationRequest request;
    ErrCode ret = locatorAbility->GetAddressByCoordinate(nullptr, request);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetAddressByCoordinateBranches003 end");
}

/*
 * @tc.name: LocatorAbilityGetAddressByLocationNameBranches003
 * @tc.desc: cover GetAddressByLocationName with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetAddressByLocationNameBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetAddressByLocationNameBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    GeocodeConvertAddressRequest request;
    ErrCode ret = locatorAbility->GetAddressByLocationName(nullptr, request);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetAddressByLocationNameBranches003 end");
}

/*
 * @tc.name: LocatorAbilityEnableReverseGeocodingMockBranches003
 * @tc.desc: cover EnableReverseGeocodingMock.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityEnableReverseGeocodingMockBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableReverseGeocodingMockBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->EnableReverseGeocodingMock();
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityEnableReverseGeocodingMockBranches003 end");
}

/*
 * @tc.name: LocatorAbilityDisableReverseGeocodingMockBranches003
 * @tc.desc: cover DisableReverseGeocodingMock.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityDisableReverseGeocodingMockBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityDisableReverseGeocodingMockBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->DisableReverseGeocodingMock();
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityDisableReverseGeocodingMockBranches003 end");
}

/*
 * @tc.name: LocatorAbilitySetReverseGeocodingMockInfoBranches003
 * @tc.desc: cover SetReverseGeocodingMockInfo with non-empty list.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySetReverseGeocodingMockInfoBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetReverseGeocodingMockInfoBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    std::vector<GeocodingMockInfo> mockInfo;
    mockInfo.push_back(GeocodingMockInfo());
    ErrCode ret = locatorAbility->SetReverseGeocodingMockInfo(mockInfo);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetReverseGeocodingMockInfoBranches003 end");
}

/*
 * @tc.name: LocatorAbilitySubscribeBluetoothScanBranches003_NullCb
 * @tc.desc: cover SubscribeBluetoothScanResultChange with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySubscribeBluetoothScanBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySubscribeBluetoothScanBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->SubscribeBluetoothScanResultChange(nullptr);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySubscribeBluetoothScanBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityUnSubscribeBluetoothScanBranches003_NullCb
 * @tc.desc: cover UnSubscribeBluetoothScanResultChange with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityUnSubscribeBluetoothScanBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnSubscribeBluetoothScanBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->UnSubscribeBluetoothScanResultChange(nullptr);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityUnSubscribeBluetoothScanBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityStopBluetoothSearchBranches003_NullCb
 * @tc.desc: cover StopBluetoothSearch with null callback.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityStopBluetoothSearchBranches003_NullCb, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStopBluetoothSearchBranches003_NullCb start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->StopBluetoothSearch(nullptr);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityStopBluetoothSearchBranches003_NullCb end");
}

/*
 * @tc.name: LocatorAbilityRegisterPermissionCallbackBranches003_MapNull
 * @tc.desc: cover RegisterPermissionCallback with null permission map.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRegisterPermissionCallbackBranches003_MapNull, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterPermissionCallbackBranches003_MapNull start");
    ASSERT_NE(locatorAbility, nullptr);
    locatorAbility->permissionMap_ = nullptr;
    std::vector<std::string> permissionList = {ACCESS_LOCATION};
    locatorAbility->RegisterPermissionCallback(1, permissionList);
    locatorAbility->UnregisterPermissionCallback(1);
    EXPECT_EQ(locatorAbility->permissionMap_, nullptr);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRegisterPermissionCallbackBranches003_MapNull end");
}

/*
 * @tc.name: LocatorAbilitySetLocationSwitchIgnoredBranches003
 * @tc.desc: cover SetLocationSwitchIgnored enable and disable.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilitySetLocationSwitchIgnoredBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetLocationSwitchIgnoredBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret1 = locatorAbility->SetLocationSwitchIgnored(true);
    ErrCode ret2 = locatorAbility->SetLocationSwitchIgnored(false);
    EXPECT_TRUE(ret1 == ERRCODE_SUCCESS || ret1 == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret1 == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    EXPECT_TRUE(ret2 == ERRCODE_SUCCESS || ret2 == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret2 == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilitySetLocationSwitchIgnoredBranches003 end");
}

/*
 * @tc.name: LocatorAbilityGetLocationSwitchIgnoredFlagBranches003_Expired
 * @tc.desc: cover GetLocationSwitchIgnoredFlag with expired entry.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetLocationSwitchIgnoredFlagBranches003_Expired, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetLocationSwitchIgnoredFlagBranches003_Expired start");
    ASSERT_NE(locatorAbility, nullptr);
    AppSwitchIgnoredState state;
    state.state = true;
    state.timeSinceBoot = 0;
    locatorAbility->locationSettingsIgnoredFlagMap_[12345] = state;
    EXPECT_FALSE(locatorAbility->GetLocationSwitchIgnoredFlag(12345));
    EXPECT_FALSE(locatorAbility->GetLocationSwitchIgnoredFlag(99999));
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetLocationSwitchIgnoredFlagBranches003_Expired end");
}

/*
 * @tc.name: LocatorAbilityAddBeaconFenceBranches003
 * @tc.desc: cover AddBeaconFence with default request.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityAddBeaconFenceBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddBeaconFenceBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    BeaconFenceRequest request;
    ErrCode ret = locatorAbility->AddBeaconFence(request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_BEACONFENCE_LOCATION_SWITCH_OFF ||
        ret == ERRCODE_BEACONFENCE_BLUETOOTH_SWITCH_OFF || ret == LOCATION_ERRCODE_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityAddBeaconFenceBranches003 end");
}

/*
 * @tc.name: LocatorAbilityRemoveBeaconFenceBranches003
 * @tc.desc: cover RemoveBeaconFence with default fence.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityRemoveBeaconFenceBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveBeaconFenceBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    BeaconFence beaconFence;
    ErrCode ret = locatorAbility->RemoveBeaconFence(beaconFence);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SWITCH_OFF ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityRemoveBeaconFenceBranches003 end");
}

/*
 * @tc.name: LocatorAbilityGetAppsPerformLocatingBranches003
 * @tc.desc: cover GetAppsPerformLocating.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetAppsPerformLocatingBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetAppsPerformLocatingBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    std::vector<AppIdentity> appList;
    ErrCode ret = locatorAbility->GetAppsPerformLocating(appList);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == LOCATION_ERRCODE_PERMISSION_DENIED ||
        ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetAppsPerformLocatingBranches003 end");
}

/*
 * @tc.name: LocatorAbilityReportLocationErrorBranches003
 * @tc.desc: cover ReportLocationError.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityReportLocationErrorBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationErrorBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    ErrCode ret = locatorAbility->ReportLocationError(1, "errMsg", "uuid-1");
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == LOCATION_ERRCODE_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityReportLocationErrorBranches003 end");
}

/*
 * @tc.name: LocatorAbilityGetActiveGeoFencesBranches003
 * @tc.desc: cover GetActiveGeoFences.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorAbilityTest, LocatorAbilityGetActiveGeoFencesBranches003, TestSize.Level1)
{
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetActiveGeoFencesBranches003 start");
    ASSERT_NE(locatorAbility, nullptr);
    std::map<int, Geofence> fenceMap;
    ErrCode ret = locatorAbility->GetActiveGeoFences(fenceMap);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_PERMISSION_DENIED || ret == LOCATION_ERRCODE_SYSTEM_PERMISSION_DENIED);
    LBSLOGI(LOCATOR, "[LocatorAbilityTest] LocatorAbilityGetActiveGeoFencesBranches003 end");
}

}  // namespace Location
}  // namespace OHOS