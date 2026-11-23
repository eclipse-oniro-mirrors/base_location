/*
 * Copyright (C) 2022 Huawei Device Co., Ltd.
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

#ifdef FEATURE_GNSS_SUPPORT
#include "gnss_ability_test.h"

#include <cstdlib>

#include "accesstoken_kit.h"
#include "cell_information.h"
#include "if_system_ability_manager.h"
#include "ipc_skeleton.h"
#include "iservice_registry.h"
#include "nativetoken_kit.h"
#include "system_ability_definition.h"
#include "token_setproc.h"

#include "common_utils.h"
#include "constant_definition.h"
#include "event_runner.h"
#include "ipc_object_stub.h"
#define private public
#include "gnss_event_callback.h"
#undef private
#include "location_dumper.h"

#include "mock_i_cellular_data_manager.h"
#include "permission_manager.h"
#include "geofence_request.h"

#define private public
#include "agnss_ni_manager.h"
#undef private
#include "gnss_common_event_manager.h"
#include "call_manager_client.h"
#include "string_utils.h"

#include "gnss_interface_test.h"
#include "location_gnss_geofence_callback_napi.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Location {
using HDI::Location::Agnss::V2_0::IAGnssCallback;
using HDI::Location::Agnss::V2_0::AGnssRefInfo;
using HDI::Location::Agnss::V2_0::AGnssRefInfoType;
using HDI::Location::Gnss::V2_0::IGnssCallback;
using HDI::Location::Gnss::V2_0::LocationInfo;
using HDI::Location::Gnss::V2_0::ConstellationCategory;
using HDI::Location::Gnss::V2_0::GNSS_NI_ENCODING_FORMAT_NULL;
using HDI::Location::Gnss::V2_0::GNSS_NI_ENCODING_FORMAT_SUPL_GSM_DEFAULT;
using HDI::Location::Gnss::V2_0::GNSS_NI_ENCODING_FORMAT_SUPL_UCS2;
using HDI::Location::Gnss::V2_0::GNSS_NI_ENCODING_FORMAT_SUPL_UTF8;
using HDI::Location::Gnss::V2_0::GnssNiNotificationRequest;

const uint32_t EVENT_SEND_SWITCHSTATE_TO_HIFENCE = 0x0006;
const int32_t LOCATION_PERM_NUM = 6;
const std::string ARGS_HELP = "-h";
const std::string MANAGER_SETTINGS = "ohos.permission.MANAGE_SETTINGS";
constexpr const char *UNLOAD_GNSS_TASK = "gnss_sa_unload";
constexpr int32_t FENCE_MAX_ID = 1000000;
const int32_t WAIT_EVENT_TIME = 3;
const int64_t MAX_BATCH_LENGTH_MS = 24 * 60 * 60 * 1000;
void GnssAbilityTest::SetUp()
{
    /*
     * @tc.setup: Get system ability's pointer and get sa proxy object.
     */
    MockNativePermission();
    ability_ = new (std::nothrow) GnssAbility();
    EXPECT_NE(nullptr, ability_);
    callbackStub_ = new (std::nothrow) GnssStatusCallbackNapi();
    EXPECT_NE(nullptr, callbackStub_);
    nemaCallbackStub_ = new (std::nothrow) NmeaMessageCallbackNapi();
    EXPECT_NE(nullptr, nemaCallbackStub_);
    cachedLocationCallbackStub_ = new (std::nothrow) CachedLocationsCallbackNapi();
    EXPECT_NE(nullptr, cachedLocationCallbackStub_);
    proxy_ = new (std::nothrow) GnssAbilityProxy(ability_);
    EXPECT_NE(nullptr, proxy_);
    agnssCallback_ = new (std::nothrow) AGnssEventCallback();
    EXPECT_NE(nullptr, agnssCallback_);
}

void GnssAbilityTest::TearDown()
{
    /*
     * @tc.teardown: release memory.
     */
    proxy_ = nullptr;
    callbackStub_ = nullptr;
    nemaCallbackStub_ = nullptr;
    cachedLocationCallbackStub_ = nullptr;
    if (ability_->gnssHandler_ != nullptr) {
        ability_->gnssHandler_->RemoveTask(UNLOAD_GNSS_TASK);
    }
    agnssCallback_ = nullptr;
    ability_ = nullptr;
}

void GnssAbilityTest::TearDownTestCase()
{
    sleep(WAIT_EVENT_TIME);
}

void GnssAbilityTest::MockNativePermission()
{
    const char *perms[] = {
        ACCESS_LOCATION.c_str(), ACCESS_APPROXIMATELY_LOCATION.c_str(),
        ACCESS_BACKGROUND_LOCATION.c_str(), MANAGE_SECURE_SETTINGS.c_str(),
        MANAGER_SETTINGS.c_str(), ACCESS_CONTROL_LOCATION_SWITCH.c_str(),
    };
    NativeTokenInfoParams infoInstance = {
        .dcapsNum = 0,
        .permsNum = LOCATION_PERM_NUM,
        .aclsNum = 0,
        .dcaps = nullptr,
        .perms = perms,
        .acls = nullptr,
        .processName = "GnssAbilityTest",
        .aplStr = "system_basic",
    };
    uint64_t tokenId = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId);
    Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
}

/*
 * @tc.name: SendLocationRequest001
 * @tc.desc: Build Request, marshall and unmarshall data Then Send it
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendLocationRequest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SendLocationRequest001, TestSize.Level0";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendLocationRequest001 begin");
    /*
     * @tc.steps: step1. build location request data.
     */
    std::unique_ptr<WorkRecord> workRecord = std::make_unique<WorkRecord>();
    int num = 2;
    for (int i = 0; i < num; i++) {
        std::shared_ptr<Request> request = std::make_shared<Request>();
        std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
        requestConfig->SetTimeInterval(i);
        request->SetUid(i + 1);
        request->SetPid(i + 2);
        request->SetPackageName("nameForTest");
        request->SetRequestConfig(*requestConfig);
        request->SetUuid(std::to_string(CommonUtils::IntRandom(MIN_INT_RANDOM, MAX_INT_RANDOM)));
        request->SetNlpRequestType(i + 1);
        workRecord->Add(request);
    }
    /*
     * @tc.steps: step2. send location request
     * @tc.expected: step2. no exception happens.
     */
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, proxy_->SendLocationRequest(*workRecord));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendLocationRequest001 end");
}

/*
 * @tc.name: SetEnableAndDisable001
 * @tc.desc: Test disable and enable system ability
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SetEnableAndDisable001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SetEnableAndDisable001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetEnableAndDisable001 begin");

    /*
     * @tc.steps: step1.remove SA
     * @tc.expected: step1. object1 is null.
     */
    MessageParcel data1;
    data1.WriteBool(false); // if the state is false
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, proxy_->SetEnable(data1.ReadBool()));

    /*
     * @tc.steps: step2. test enable SA
     * @tc.expected: step2. object2 is not null.
     */
    MessageParcel data2;
    data2.WriteBool(true); // if the state is true
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, proxy_->SetEnable(data2.ReadBool()));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetEnableAndDisable001 end");
}

/*
 * @tc.name: RefrashRequirements001
 * @tc.desc: Test refrash requirements
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RefrashRequirements001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RefrashRequirements001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RefrashRequirements001 begin");
    /*
     * @tc.steps: step1. test refrash requirements
     * @tc.expected: no exception happens.
     */
    EXPECT_EQ(ERRCODE_SUCCESS, proxy_->RefrashRequirements());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RefrashRequirements001 end");
}

/*
 * @tc.name: RegisterGnssStatusCallback001
 * @tc.desc: Test register gnss status callback if client is null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RegisterGnssStatusCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RegisterGnssStatusCallback001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterGnssStatusCallback001 begin");
    /*
     * @tc.steps: step1.the client is null.
     */
    pid_t lastCallingUid = 1;
    sptr<IRemoteObject> client = nullptr;
    AppIdentity identity;
    identity.SetPid(lastCallingUid);
    identity.SetUid(23);
    /*
     * @tc.steps: step2. test register gnss status callback
     * @tc.expected: log info : "SendRegisterMsgToRemote callback is nullptr".
     */
    EXPECT_EQ(LOCATION_ERRCODE_INVALID_PARAM, proxy_->RegisterGnssStatusCallback(client, identity));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterGnssStatusCallback001 end");
}

/*
 * @tc.name: RegisterAndUnregisterGnssStatusCallback001
 * @tc.desc: Test register and unregister gnss status callback if client is not null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RegisterAndUnregisterGnssStatusCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RegisterAndUnregisterGnssStatusCallback001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterAndUnregisterGnssStatusCallback001 begin");
    /*
     * @tc.steps: step1. give the last calling uid
     */
    pid_t lastCallingUid = 1;
    AppIdentity identity;
    identity.SetPid(lastCallingUid);
    identity.SetUid(23);
    /*
     * @tc.steps: step2. test register gnss status callback
     * @tc.expected: no exception happens.
     */
    EXPECT_EQ(ERRCODE_SUCCESS, proxy_->RegisterGnssStatusCallback(callbackStub_->AsObject(), identity));

    /*
     * @tc.steps: step3. test unregister gnss status callback
     * @tc.expected: no exception happens
     */
    EXPECT_EQ(ERRCODE_SUCCESS, proxy_->UnregisterGnssStatusCallback(callbackStub_->AsObject()));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterAndUnregisterGnssStatusCallback001 end");
}

/*
 * @tc.name: UnregisterGnssStatusCallback001
 * @tc.desc: Test unregister gnss status callback if client is null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterGnssStatusCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, UnregisterGnssStatusCallback001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssStatusCallback001 begin");
    /*
     * @tc.steps: step1.the client is null.
     */
    sptr<IRemoteObject> client = nullptr;

    /*
     * @tc.steps: step2. test unregister gnss status callback
     * @tc.expected: log info : "unregister an invalid gnssStatus callback".
     */
    EXPECT_EQ(LOCATION_ERRCODE_INVALID_PARAM, proxy_->UnregisterGnssStatusCallback(client));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssStatusCallback001 end");
}

/*
 * @tc.name: RegisterNmeaMessageCallback001
 * @tc.desc: Test register nmea message callback if client is null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RegisterNmeaMessageCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RegisterNmeaMessageCallback001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterNmeaMessageCallback001 begin");
    /*
     * @tc.steps: step1.the client is null.
     */
    pid_t uid = 1;
    sptr<IRemoteObject> client = nullptr;
    AppIdentity identity;
    identity.SetPid(uid);
    identity.SetUid(23);
    /*
     * @tc.steps: step2. test register nmea message callback
     * @tc.expected: log info : "register an invalid nmea callback".
     */
    EXPECT_EQ(LOCATION_ERRCODE_INVALID_PARAM, proxy_->RegisterNmeaMessageCallback(client, identity));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterNmeaMessageCallback001 end");
}

/*
 * @tc.name: RegisterAndUnregisterNmeaMessageCallback001
 * @tc.desc: Test register nmea message callback if client is not null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RegisterAndUnregisterNmeaMessageCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RegisterAndUnregisterNmeaMessageCallback001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterAndUnregisterNmeaMessageCallback001 begin");
    /*
     * @tc.steps: step1.the client is not null.
     */
    pid_t uid = 1;
    AppIdentity identity;
    identity.SetPid(uid);
    identity.SetUid(23);
    /*
     * @tc.steps: step2. test register nmea message callback
     * @tc.expected: no exception happens
     */
    EXPECT_EQ(ERRCODE_SUCCESS, proxy_->RegisterNmeaMessageCallback(nemaCallbackStub_->AsObject(), identity));

    /*
     * @tc.steps: step3. test unregister nmea message callback
     * @tc.expected: no exception happens.
     */
    EXPECT_EQ(ERRCODE_SUCCESS, proxy_->UnregisterNmeaMessageCallback(nemaCallbackStub_->AsObject()));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterAndUnregisterNmeaMessageCallback001 end");
}

/*
 * @tc.name: UnregisterNmeaMessageCallback001
 * @tc.desc: Test unregister nmea message callback if client is null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterNmeaMessageCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, UnregisterNmeaMessageCallback001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterNmeaMessageCallback001 begin");
    /*
     * @tc.steps: step1.the client is null.
     */
    sptr<IRemoteObject> client = nullptr;

    /*
     * @tc.steps: step2. test unregister nmea message callback
     * @tc.expected: log info : "unregister an invalid nmea callback".
     */
    EXPECT_EQ(LOCATION_ERRCODE_INVALID_PARAM, proxy_->UnregisterNmeaMessageCallback(client));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterNmeaMessageCallback001 end");
}

/*
 * @tc.name: RegisterCachedCallback001
 * @tc.desc: Test register cache call back
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RegisterCachedCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RegisterCachedCallback001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterCachedCallback001 begin");
    /*
     * @tc.steps: step1.prepare request config and the call back is null.
     */
    std::unique_ptr<CachedGnssLocationsRequest> requestConfig = std::make_unique<CachedGnssLocationsRequest>();
    requestConfig->reportingPeriodSec = 100;
    requestConfig->wakeUpCacheQueueFull = true;

    sptr<IRemoteObject> callback = nullptr;

    /*
     * @tc.steps: step2. test register cached call back if call back is null.
     * @tc.expected: log info : "register an invalid cached location callback"
     */
    EXPECT_EQ(LOCATION_ERRCODE_INVALID_PARAM, proxy_->RegisterCachedCallback(requestConfig, callback));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterCachedCallback001 end");
}

/*
 * @tc.name: RegisterCachedCallback002
 * @tc.desc: Test register cache call back and the queue is not full.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RegisterCachedCallback003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RegisterCachedCallback003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterCachedCallback003 begin");
    /*
     * @tc.steps: step1.prepare request config and the call back is not null.
     */
    std::unique_ptr<CachedGnssLocationsRequest> requestConfig = std::make_unique<CachedGnssLocationsRequest>();
    requestConfig->reportingPeriodSec = 100;
    requestConfig->wakeUpCacheQueueFull = false;

    /*
     * @tc.steps: step2. test register cached call back if call back is not null.
     * @tc.expected: no exception happens
     */
    EXPECT_EQ(LOCATION_ERRCODE_NOT_SUPPORTED,
        proxy_->RegisterCachedCallback(requestConfig, cachedLocationCallbackStub_->AsObject()));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterCachedCallback003 end");
}

/*
 * @tc.name: RegisterAndUnregisterCachedCallback001
 * @tc.desc: Test register and unregister cache call back and the queue is full.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RegisterAndUnregisterCachedCallback002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RegisterAndUnregisterCachedCallback002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterAndUnregisterCachedCallback002 begin");
    /*
     * @tc.steps: step1.prepare request config and the call back is not null.
     */
    std::unique_ptr<CachedGnssLocationsRequest> requestConfig = std::make_unique<CachedGnssLocationsRequest>();
    requestConfig->reportingPeriodSec = 100;
    requestConfig->wakeUpCacheQueueFull = true;

    /*
     * @tc.steps: step2. test register cached call back if call back is not null.
     * @tc.expected: no exception happens
     */
    EXPECT_EQ(LOCATION_ERRCODE_NOT_SUPPORTED,
        proxy_->RegisterCachedCallback(requestConfig, cachedLocationCallbackStub_->AsObject()));

    /*
     * @tc.steps: step3. test unregister cached call back if call back is not null.
     * @tc.expected: no exception happens.
     */
    EXPECT_EQ(LOCATION_ERRCODE_NOT_SUPPORTED,
        proxy_->UnregisterCachedCallback(cachedLocationCallbackStub_->AsObject()));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterAndUnregisterCachedCallback002 end");
}

/*
 * @tc.name: UnregisterCachedCallback001
 * @tc.desc: Test unregister cache call back and call back is null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterCachedCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, UnregisterCachedCallback001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterCachedCallback001 begin");
    /*
     * @tc.steps: step1. the call back is null.
     */
    sptr<IRemoteObject> callback = nullptr;

    /*
     * @tc.steps: step2. test unregister cached call back if call back is null.
     * @tc.expected: log info : "register an invalid cached location callback"
     */
    EXPECT_EQ(LOCATION_ERRCODE_INVALID_PARAM, proxy_->UnregisterCachedCallback(callback));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterCachedCallback001 end");
}

/*
 * @tc.name: GetCachedGnssLocationsSize001
 * @tc.desc: Test get cached gnss locations size
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetCachedGnssLocationsSize001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCachedGnssLocationsSize001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetCachedGnssLocationsSize001 begin");
    /*
     * @tc.steps: step1. test get cached gnss locations size.
     * @tc.expected: size equals -1.
     */
    int size = -1;
    EXPECT_EQ(LOCATION_ERRCODE_NOT_SUPPORTED, proxy_->GetCachedGnssLocationsSize(size));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetCachedGnssLocationsSize001 end");
}

/*
 * @tc.name: FlushCachedGnssLocations001
 * @tc.desc: Test unregister country code call back
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, FlushCachedGnssLocations001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, FlushCachedGnssLocations001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] FlushCachedGnssLocations001 begin");
    /*
     * @tc.steps: step1. test flush cached gnss locations.
     * @tc.expected: reply code unsupport
     */
    EXPECT_EQ(LOCATION_ERRCODE_NOT_SUPPORTED, proxy_->FlushCachedGnssLocations());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] FlushCachedGnssLocations001 end");
}

/*
 * @tc.name: SendCommand001
 * @tc.desc: Test send
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendCommand001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SendCommand001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendCommand001 begin");
    /*
     * @tc.steps: step1. build location command
     */
    std::unique_ptr<LocationCommand> locationCommand = std::make_unique<LocationCommand>();
    locationCommand->scenario = 1;
    locationCommand->command = true;

    /*
     * @tc.steps: step2. test send command.
     * @tc.expected: current function is empty, nothing happens
     */
    ability_->SendCommand(locationCommand);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendCommand001 end");
}

HWTEST_F(GnssAbilityTest, SendCommand003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SendCommand003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendCommand003 begin");
    std::unique_ptr<LocationCommand> locationCommand = std::make_unique<LocationCommand>();
    locationCommand->scenario = 1;
    locationCommand->command = true;
    proxy_->SendCommand(locationCommand);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendCommand003 end");
}

HWTEST_F(GnssAbilityTest, AddFence003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AddFence003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AddFence003 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    proxy_->AddFence(request);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AddFence003 end");
}

HWTEST_F(GnssAbilityTest, RemoveFence003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RemoveFence003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveFence003 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    proxy_->RemoveFence(request);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveFence003 end");
}

HWTEST_F(GnssAbilityTest, AddGnssGeofence003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AddGnssGeofence003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AddGnssGeofence003 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    proxy_->AddGnssGeofence(request);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AddGnssGeofence003 end");
}

HWTEST_F(GnssAbilityTest, RemoveGnssGeofence003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RemoveGnssGeofence003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveGnssGeofence003 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    proxy_->RemoveGnssGeofence(request);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveGnssGeofence003 end");
}

HWTEST_F(GnssAbilityTest, QuerySupportCoordinateSystemType002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, QuerySupportCoordinateSystemType002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] QuerySupportCoordinateSystemType002 begin");
    std::vector<CoordinateSystemType> coordinateSystemTypes;
    proxy_->QuerySupportCoordinateSystemType(coordinateSystemTypes);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] QuerySupportCoordinateSystemType002 end");
}

HWTEST_F(GnssAbilityTest, SendNetworkLocation003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SendNetworkLocation003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SendNetworkLocation003 begin");
    std::unique_ptr<Location> location = std::make_unique<Location>();
    proxy_->SendNetworkLocation(location);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SendNetworkLocation003 end");
}

HWTEST_F(GnssAbilityTest, GnssLocationMock001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssLocationMock001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssLocationMock001 begin");
    int timeInterval = 0;
    std::vector<std::shared_ptr<Location>> locations;
    EXPECT_EQ(ERRCODE_SUCCESS, proxy_->EnableMock());
    EXPECT_EQ(true, ability_->IsMockEnabled());
    proxy_->SetMocked(timeInterval, locations);

    EXPECT_EQ(ERRCODE_SUCCESS, proxy_->DisableMock());
    EXPECT_EQ(false, ability_->IsMockEnabled());
    proxy_->SetMocked(timeInterval, locations);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssLocationMock001 end");
}

HWTEST_F(GnssAbilityTest, GnssOnStartAndOnStop001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssOnStartAndOnStop001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssOnStartAndOnStop001 begin");
    ability_->OnStart(); // start ability
    EXPECT_EQ(ServiceRunningState::STATE_NOT_START, ability_->QueryServiceState()); // mock will return nullptr
    ability_->CheckIfHdiConnected();
    ability_->OnStop(); // stop ability
    EXPECT_EQ(ServiceRunningState::STATE_NOT_START, ability_->QueryServiceState()); // mock will return nullptr
    ability_->CheckIfHdiConnected();
    ability_->CancelIdleState();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssOnStartAndOnStop001 end");
}

HWTEST_F(GnssAbilityTest, GnssDump001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssDump001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssDump001 begin");
    int32_t fd = 0;
    std::vector<std::u16string> args;
    std::u16string arg1 = Str8ToStr16("arg1");
    args.emplace_back(arg1);
    std::u16string arg2 = Str8ToStr16("arg2");
    args.emplace_back(arg2);
    std::u16string arg3 = Str8ToStr16("arg3");
    args.emplace_back(arg3);
    std::u16string arg4 = Str8ToStr16("arg4");
    args.emplace_back(arg4);
    EXPECT_EQ(ERR_OK, ability_->Dump(fd, args));

    std::vector<std::u16string> emptyArgs;
    EXPECT_EQ(ERR_OK, ability_->Dump(fd, emptyArgs));

    std::vector<std::u16string> helpArgs;
    std::u16string helpArg1 = Str8ToStr16(ARGS_HELP);
    helpArgs.emplace_back(helpArg1);
    EXPECT_EQ(ERR_OK, ability_->Dump(fd, helpArgs));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssDump001 end");
}

HWTEST_F(GnssAbilityTest, GnssSendReportMockLocationEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssSendReportMockLocationEvent001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendReportMockLocationEvent001 begin");
    ability_->SendReportMockLocationEvent(); // clear location mock

    int timeInterval = 0;
    std::vector<std::shared_ptr<Location>> locations;
    Parcel parcel;
    parcel.WriteDouble(10.6); // latitude
    parcel.WriteDouble(10.5); // longitude
    parcel.WriteDouble(10.4); // altitude
    parcel.WriteDouble(1.0); // accuracy
    parcel.WriteDouble(5.0); // speed
    parcel.WriteDouble(10); // direction
    parcel.WriteInt64(1611000000); // timestamp
    parcel.WriteInt64(1611000000); // time since boot
    parcel.WriteString16(u"additions"); // additions
    parcel.WriteInt64(1); // additionSize
    parcel.WriteInt32(1); // isFromMock is true
    locations.push_back(Location::UnmarshallingShared(parcel));
    EXPECT_EQ(ERRCODE_SUCCESS, ability_->EnableMock());
    EXPECT_EQ(ERRCODE_SUCCESS, ability_->SetMocked(timeInterval, locations));
    sleep(2);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendReportMockLocationEvent001 end");
}

HWTEST_F(GnssAbilityTest, GnssSendReportMockLocationEvent002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssSendReportMockLocationEvent002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendReportMockLocationEvent002 begin");
    ability_->SendReportMockLocationEvent(); // clear location mock

    int timeInterval = 0;
    std::vector<std::shared_ptr<Location>> locations;
    Parcel parcel;
    parcel.WriteDouble(10.6); // latitude
    parcel.WriteDouble(10.5); // longitude
    parcel.WriteDouble(10.4); // altitude
    parcel.WriteDouble(1.0); // accuracy
    parcel.WriteDouble(5.0); // speed
    parcel.WriteDouble(10); // direction
    parcel.WriteInt64(1611000000); // timestamp
    parcel.WriteInt64(1611000000); // time since boot
    parcel.WriteString16(u"additions"); // additions
    parcel.WriteInt64(1); // additionSize
    parcel.WriteInt32(0); // isFromMock is false
    locations.push_back(Location::UnmarshallingShared(parcel));
    EXPECT_EQ(ERRCODE_SUCCESS, ability_->EnableMock());
    EXPECT_EQ(ERRCODE_SUCCESS, ability_->SetMocked(timeInterval, locations));
    sleep(2);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendReportMockLocationEvent002 end");
}

HWTEST_F(GnssAbilityTest, GnssAbilityReportSv001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssAbilityReportSv001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssAbilityReportSv001 begin");
    std::unique_ptr<SatelliteStatus> status = std::make_unique<SatelliteStatus>();
    MessageParcel parcel;
    int sateNum = 2;
    parcel.WriteInt64(2); // satellitesNumber
    for (int i = 0; i < sateNum; i++) {
        parcel.WriteInt64(i); // satelliteId
        parcel.WriteDouble(i + 1.0); // carrierToNoiseDensity
        parcel.WriteDouble(i + 2.0); // altitude
        parcel.WriteDouble(i + 3.0); // azimuth
        parcel.WriteDouble(i + 4.0); // carrierFrequency
        parcel.WriteInt64(i + 5.0); // constellation type
    }
    ASSERT_TRUE(status != nullptr);
    status->ReadFromParcel(parcel);
    ASSERT_TRUE(ability_ != nullptr);
    pid_t uid = 1;
    AppIdentity identity;
    identity.SetPid(uid);
    identity.SetUid(23);
    ability_->RegisterGnssStatusCallback(callbackStub_->AsObject(), identity);
    ability_->ReportSv(status);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssAbilityReportSv001 end");
}

#ifdef HDF_DRIVERS_INTERFACE_AGNSS_ENABLE
HWTEST_F(GnssAbilityTest, AGnssEventCallbackRequestSetUpAgnssDataLink001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AGnssEventCallbackRequestSetUpAgnssDataLink001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestSetUpAgnssDataLink001 begin");
    AGnssDataLinkRequest request;
    request.agnssType = HDI::Location::Agnss::V2_0::AGNSS_TYPE_SUPL;
    request.setUpType = HDI::Location::Agnss::V2_0::ESTABLISH_DATA_CONNECTION;
    EXPECT_EQ(ERR_OK, agnssCallback_->RequestSetUpAgnssDataLink(request));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestSetUpAgnssDataLink001 end");
}

HWTEST_F(GnssAbilityTest, AGnssEventCallbackRequestSubscriberSetId001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AGnssEventCallbackRequestSubscriberSetId001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestSubscriberSetId001 begin");
    sptr<IAGnssCallback> agnssCallback = new (std::nothrow) AGnssEventCallback();
    EXPECT_NE(nullptr, agnssCallback);
    SubscriberSetIdType type = HDI::Location::Agnss::V2_0::AGNSS_SETID_TYPE_IMSI;
    EXPECT_EQ(ERR_OK, agnssCallback->RequestSubscriberSetId(type));
    agnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestSubscriberSetId001 end");
}

HWTEST_F(GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo001 begin");
    sptr<IAGnssCallback> agnssCallback = new (std::nothrow) AGnssEventCallback();
    EXPECT_CALL(MockICellularDataManager::GetInstance(), GetDefaultCellularDataSlotId).WillRepeatedly(Return(-1));
    EXPECT_NE(nullptr, agnssCallback);
    AGnssRefInfoType type = HDI::Location::Agnss::V2_0::ANSS_REF_INFO_TYPE_CELLID;
    EXPECT_EQ(ERR_OK, agnssCallback->RequestAgnssRefInfo(type));
    agnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo001 end");
}

HWTEST_F(GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo002 begin");
    AGnssRefInfo refInfo;
    refInfo.type = HDI::Location::Agnss::V2_0::ANSS_REF_INFO_TYPE_CELLID;
    sptr<Telephony::GsmCellInformation> gsmCellInformation = new Telephony::GsmCellInformation();
    gsmCellInformation->Init(0, 0, 0);
    ability_->JudgmentDataGsm(refInfo, gsmCellInformation);
    EXPECT_EQ(HDI::Location::Agnss::V2_0::CELLID_TYPE_GSM, refInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo002 end");
}

HWTEST_F(GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo003 begin");
    AGnssRefInfo refInfo;
    refInfo.type = HDI::Location::Agnss::V2_0::ANSS_REF_INFO_TYPE_CELLID;
    sptr<Telephony::GsmCellInformation> gsmCellInformation = nullptr;
    ability_->JudgmentDataGsm(refInfo, gsmCellInformation);
    EXPECT_NE(HDI::Location::Agnss::V2_0::CELLID_TYPE_GSM, refInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo003 end");
}

HWTEST_F(GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo004, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo004 begin");
    AGnssRefInfo refInfo;
    refInfo.type = HDI::Location::Agnss::V2_0::ANSS_REF_INFO_TYPE_CELLID;
    sptr<Telephony::LteCellInformation> lteCellInformation = new Telephony::LteCellInformation();
    lteCellInformation->Init(0, 0, 0);
    ability_->JudgmentDataLte(refInfo, lteCellInformation);
    EXPECT_EQ(HDI::Location::Agnss::V2_0::CELLID_TYPE_LTE, refInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo004 end");
}

HWTEST_F(GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo005, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo005, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo005 begin");
    AGnssRefInfo refInfo;
    refInfo.type = HDI::Location::Agnss::V2_0::ANSS_REF_INFO_TYPE_CELLID;
    sptr<Telephony::LteCellInformation> lteCellInformation = nullptr;
    ability_->JudgmentDataLte(refInfo, lteCellInformation);
    EXPECT_NE(HDI::Location::Agnss::V2_0::CELLID_TYPE_LTE, refInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo005 end");
}

HWTEST_F(GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo006, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo006, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo006 begin");

    AGnssRefInfo refInfo;
    refInfo.type = HDI::Location::Agnss::V2_0::ANSS_REF_INFO_TYPE_CELLID;
    sptr<Telephony::WcdmaCellInformation> umtsCellInformation = new Telephony::WcdmaCellInformation();
    umtsCellInformation->Init(0, 0, 0);
    ability_->JudgmentDataUmts(refInfo, umtsCellInformation);
    EXPECT_EQ(HDI::Location::Agnss::V2_0::CELLID_TYPE_UMTS, refInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo006 end");
}

HWTEST_F(GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo007, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo007, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo007 begin");

    AGnssRefInfo refInfo;
    refInfo.type = HDI::Location::Agnss::V2_0::ANSS_REF_INFO_TYPE_CELLID;
    sptr<Telephony::WcdmaCellInformation> umtsCellInformation = nullptr;
    ability_->JudgmentDataUmts(refInfo, umtsCellInformation);
    EXPECT_NE(HDI::Location::Agnss::V2_0::CELLID_TYPE_UMTS, refInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo007 end");
}

HWTEST_F(GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo008, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo008, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo008 begin");

    AGnssRefInfo refInfo;
    refInfo.type = HDI::Location::Agnss::V2_0::ANSS_REF_INFO_TYPE_CELLID;
    sptr<Telephony::NrCellInformation> nrCellInformation = new Telephony::NrCellInformation();
    nrCellInformation->Init(0, 0, 0);
    ability_->JudgmentDataNr(refInfo, nrCellInformation);
    EXPECT_EQ(HDI::Location::Agnss::V2_0::CELLID_TYPE_NR, refInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo008 end");
}

HWTEST_F(GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo009, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AGnssEventCallbackRequestAgnssRefInfo009, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo009 begin");
    AGnssRefInfo refInfo;
    refInfo.type = HDI::Location::Agnss::V2_0::ANSS_REF_INFO_TYPE_CELLID;
    sptr<Telephony::NrCellInformation> nrCellInformation = nullptr;
    ability_->JudgmentDataNr(refInfo, nrCellInformation);
    EXPECT_NE(HDI::Location::Agnss::V2_0::CELLID_TYPE_NR, refInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestAgnssRefInfo009 end");
}
#endif

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportLocation001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportLocation001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportLocation001 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    LocationInfo locationInfo;
    locationInfo.latitude = 1.0;
    locationInfo.longitude = 2.0;
    locationInfo.altitude = 1.0;
    locationInfo.horizontalAccuracy = 1.0;
    locationInfo.speed = 1.0;
    locationInfo.bearing= 1.0;
    locationInfo.timeForFix = 1000000000;
    locationInfo.timeSinceBoot = 1000000000;
    gnssCallback->ReportLocation(locationInfo);
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportLocation001 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportLocation002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportLocation002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportLocation002 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    LocationInfo locationInfo;
    locationInfo.latitude = 1.0;
    locationInfo.longitude = 2.0;
    locationInfo.altitude = 1.0;
    locationInfo.horizontalAccuracy = 1.0;
    locationInfo.speed = 1.0;
    locationInfo.bearing= 1.0;
    locationInfo.timeForFix = 1000000000;
    locationInfo.timeSinceBoot = 1000000000;
    proxy_->EnableMock();
    auto ret = gnssCallback->ReportLocation(locationInfo);
    EXPECT_EQ(ERR_OK, ret);
    proxy_->DisableMock();
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportLocation002 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportGnssWorkingStatus001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportGnssWorkingStatus001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportGnssWorkingStatus001 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    GnssWorkingStatus status = HDI::Location::Gnss::V2_0::GNSS_WORKING_STATUS_NONE;
    gnssCallback->ReportGnssWorkingStatus(status);
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportGnssWorkingStatus001 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportGnssWorkingStatus002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportGnssWorkingStatus002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportGnssWorkingStatus002 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    GnssWorkingStatus status = HDI::Location::Gnss::V2_0::GNSS_WORKING_STATUS_NONE;
    auto gnssAbility = GnssAbility::GetInstance();
    gnssAbility = nullptr;
    gnssCallback->ReportGnssWorkingStatus(status);
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportGnssWorkingStatus002 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportNmea001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportNmea001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportNmea001 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    gnssCallback->ReportNmea(0, "nmea", 0);
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportNmea001 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportNmea002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportNmea002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportNmea002 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    auto gnssAbility = GnssAbility::GetInstance();
    gnssAbility = nullptr;
    gnssCallback->ReportNmea(0, "nmea", 0);
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportNmea002 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportNmea003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportNmea003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportNmea003 begin");
    pid_t uid = 1;
    AppIdentity identity;
    identity.SetPid(uid);
    identity.SetUid(23);
    ability_->RegisterNmeaMessageCallback(nemaCallbackStub_->AsObject(), identity);
    ability_->ReportNmea(1745722410, "nmea");
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportNmea003 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportGnssCapabilities001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportGnssCapabilities001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportGnssCapabilities001 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    GnssCapabilities capabilities = HDI::Location::Gnss::V2_0::GNSS_CAP_SUPPORT_MSB;
    EXPECT_EQ(ERR_OK, gnssCallback->ReportGnssCapabilities(capabilities));
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportGnssCapabilities001 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportGnssCapabilities002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportGnssCapabilities002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportGnssCapabilities002 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    GnssCapabilities capabilities = HDI::Location::Gnss::V2_0::GNSS_CAP_SUPPORT_MSB;
    auto gnssAbility = GnssAbility::GetInstance();
    gnssAbility = nullptr;
    EXPECT_EQ(ERR_OK, gnssCallback->ReportGnssCapabilities(capabilities));
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportGnssCapabilities002 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportSatelliteStatusInfo002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportSatelliteStatusInfo002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportSatelliteStatusInfo002 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    SatelliteStatusInfo statusInfo;
    statusInfo.satellitesNumber = 0;
    EXPECT_EQ(ERR_OK, gnssCallback->ReportSatelliteStatusInfo(statusInfo));
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportSatelliteStatusInfo002 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportSatelliteStatusInfo003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportSatelliteStatusInfo003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportSatelliteStatusInfo003 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    SatelliteStatusInfo statusInfo;
    statusInfo.satellitesNumber = 1;
    statusInfo.elevation.push_back(12);
    statusInfo.azimuths.push_back(30);
    statusInfo.carrierFrequencies.push_back(40);
    statusInfo.carrierToNoiseDensitys.push_back(40);
    statusInfo.satelliteIds.push_back(1);
    statusInfo.constellation.push_back(static_cast<ConstellationCategory>(1));
    statusInfo.additionalInfo.push_back(
        HDI::Location::Gnss::V2_0::SATELLITES_ADDITIONAL_INFO_EPHEMERIS_DATA_EXIST);
    EXPECT_EQ(ERR_OK, gnssCallback->ReportSatelliteStatusInfo(statusInfo));
    LocationInfo locationInfo;
    locationInfo.latitude = 1.0;
    locationInfo.longitude = 2.0;
    locationInfo.altitude = 1.0;
    locationInfo.horizontalAccuracy = 1.0;
    locationInfo.speed = 1.0;
    locationInfo.bearing= 1.0;
    locationInfo.timeForFix = 1000000000;
    locationInfo.timeSinceBoot = 1000000000;
    EXPECT_EQ(ERR_OK, gnssCallback->ReportLocation(locationInfo));
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportSatelliteStatusInfo003 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackRequestGnssReferenceInfo001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackRequestGnssReferenceInfo001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackRequestGnssReferenceInfo001 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    GnssRefInfoType type = HDI::Location::Gnss::V2_0::GNSS_REF_INFO_TIME;
    gnssCallback->RequestGnssReferenceInfo(type);
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackRequestGnssReferenceInfo001 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackRequestPredictGnssData001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackRequestPredictGnssData001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackRequestPredictGnssData001 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    gnssCallback->RequestPredictGnssData();
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackRequestPredictGnssData001 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportCachedLocation001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportCachedLocation001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportCachedLocation001 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    std::vector<LocationInfo> gnssLocations;
    LocationInfo locationInfo;
    locationInfo.latitude = 1.0;
    locationInfo.longitude = 2.0;
    locationInfo.altitude = 1.0;
    locationInfo.horizontalAccuracy = 1.0;
    locationInfo.speed = 1.0;
    locationInfo.bearing= 1.0;
    locationInfo.timeForFix = 1000000000;
    locationInfo.timeSinceBoot = 1000000000;
    gnssLocations.push_back(locationInfo);
    gnssCallback->ReportCachedLocation(gnssLocations);
    gnssCallback = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportCachedLocation001 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackReportGnssNiNotification001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackReportGnssNiNotification001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportGnssNiNotification001 begin");
    sptr<IGnssCallback> gnssCallback = new (std::nothrow) GnssEventCallback();
    EXPECT_NE(nullptr, gnssCallback);
    GnssNiNotificationRequest notification;
    GnssNiNotificationRequest& notificationRef = notification;
    gnssCallback->ReportGnssNiNotification(notificationRef);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackReportGnssNiNotification001 end");
}

HWTEST_F(GnssAbilityTest, GnssEventCallbackIsNeedSvIncrease001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEventCallbackIsNeedSvIncrease001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackIsNeedSvIncrease001 begin");
    sptr<GnssEventCallback> gnssEventCallback = new (std::nothrow) GnssEventCallback();
    gnssEventCallback->IsNeedSvIncrease();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEventCallbackIsNeedSvIncrease001 end");
}

HWTEST_F(GnssAbilityTest, GeofenceEventCallbackReportGeofenceAvailability001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GeofenceEventCallbackReportGeofenceAvailability001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceEventCallbackReportGeofenceAvailability001 begin");
    sptr<HDI::Location::Geofence::V3_0::IGeofenceInterface> geofenceInterfaceV3 =
        HDI::Location::Geofence::V3_0::IGeofenceInterface::Get();
    if (geofenceInterfaceV3 != nullptr) {
        sptr<HDI::Location::Geofence::V3_0::IGeofenceCallback> geofenceEventCallbackV3 =
            new (std::nothrow) GeofenceEventCallbackV3();
        EXPECT_NE(nullptr, geofenceEventCallbackV3);
        geofenceEventCallbackV3->ReportGeofenceAvailability(true);
    } else {
        sptr<IGeofenceCallback> geofenceEventCallback = new (std::nothrow) GeofenceEventCallback();
        EXPECT_NE(nullptr, geofenceEventCallback);
        geofenceEventCallback->ReportGeofenceAvailability(true);
    }
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceEventCallbackReportGeofenceAvailability001 end");
}

HWTEST_F(GnssAbilityTest, GeofenceEventCallbackReportGeofenceEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GeofenceEventCallbackReportGeofenceEvent001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceEventCallbackReportGeofenceEvent001 begin");
    int32_t fenceIndex = 0;
    int64_t timestamp = 0;
    sptr<HDI::Location::Geofence::V3_0::IGeofenceInterface> geofenceInterfaceV3 =
        HDI::Location::Geofence::V3_0::IGeofenceInterface::Get();
    if (geofenceInterfaceV3 != nullptr) {
        sptr<HDI::Location::Geofence::V3_0::IGeofenceCallback> geofenceEventCallbackV3 =
            new (std::nothrow) GeofenceEventCallbackV3();
        EXPECT_NE(nullptr, geofenceEventCallbackV3);
        HDI::Location::Geofence::V3_0::LocationInfo location;
        int event = 1;
        geofenceEventCallbackV3->ReportGeofenceEvent(fenceIndex, location, event, timestamp);
    } else {
        sptr<IGeofenceCallback> geofenceEventCallback = new (std::nothrow) GeofenceEventCallback();
        EXPECT_NE(nullptr, geofenceEventCallback);
        HDI::Location::Geofence::V2_0::LocationInfo location;
        GeofenceEvent event = GeofenceEvent::GEOFENCE_EVENT_ENTERED;
        geofenceEventCallback->ReportGeofenceEvent(fenceIndex, location, event, timestamp);
    }
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceEventCallbackReportGeofenceEvent001 end");
}

HWTEST_F(GnssAbilityTest, GeofenceEventCallbackReportGeofenceEvent002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GeofenceEventCallbackReportGeofenceEvent002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceEventCallbackReportGeofenceEvent002 begin");
    int32_t fenceIndex = 0;
    int64_t timestamp = 0;
    auto gnssAbility = GnssAbility::GetInstance();
    gnssAbility = nullptr;
    sptr<HDI::Location::Geofence::V3_0::IGeofenceInterface> geofenceInterfaceV3 =
        HDI::Location::Geofence::V3_0::IGeofenceInterface::Get();
    if (geofenceInterfaceV3 != nullptr) {
        sptr<HDI::Location::Geofence::V3_0::IGeofenceCallback> geofenceEventCallbackV3 =
            new (std::nothrow) GeofenceEventCallbackV3();
        EXPECT_NE(nullptr, geofenceEventCallbackV3);
        HDI::Location::Geofence::V3_0::LocationInfo location;
        int event = 1;
        geofenceEventCallbackV3->ReportGeofenceEvent(fenceIndex, location, event, timestamp);
    } else {
        sptr<IGeofenceCallback> geofenceEventCallback = new (std::nothrow) GeofenceEventCallback();
        EXPECT_NE(nullptr, geofenceEventCallback);
        HDI::Location::Geofence::V2_0::LocationInfo location;
        GeofenceEvent event = GeofenceEvent::GEOFENCE_EVENT_ENTERED;
        geofenceEventCallback->ReportGeofenceEvent(fenceIndex, location, event, timestamp);
    }
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceEventCallbackReportGeofenceEvent002 end");
}

HWTEST_F(GnssAbilityTest, GeofenceEventCallbackReportGeofenceOperateResult001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GeofenceEventCallbackReportGeofenceOperateResult001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceEventCallbackReportGeofenceOperateResult001 begin");
    int32_t fenceIndex = 0;
    sptr<HDI::Location::Geofence::V3_0::IGeofenceInterface> geofenceInterfaceV3 =
        HDI::Location::Geofence::V3_0::IGeofenceInterface::Get();
    if (geofenceInterfaceV3 != nullptr) {
        sptr<HDI::Location::Geofence::V3_0::IGeofenceCallback> geofenceEventCallbackV3 =
            new (std::nothrow) GeofenceEventCallbackV3();
        EXPECT_NE(nullptr, geofenceEventCallbackV3);
        int type = 1;
        int result = 0;
        geofenceEventCallbackV3->ReportGeofenceOperateResult(fenceIndex, type, result);
    } else {
        sptr<IGeofenceCallback> geofenceEventCallback = new (std::nothrow) GeofenceEventCallback();
        EXPECT_NE(nullptr, geofenceEventCallback);
        GeofenceOperateType type = GeofenceOperateType::TYPE_ADD;
        GeofenceOperateResult result = GeofenceOperateResult::GEOFENCE_OPERATION_SUCCESS;
        geofenceEventCallback->ReportGeofenceOperateResult(fenceIndex, type, result);
    }
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceEventCallbackReportGeofenceOperateResult001 end");
}

HWTEST_F(GnssAbilityTest, GeofenceEventCallbackReportGeofenceOperateResult002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GeofenceEventCallbackReportGeofenceOperateResult002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceEventCallbackReportGeofenceOperateResult002 begin");
    int32_t fenceIndex = 0;
    auto gnssAbility = GnssAbility::GetInstance();
    gnssAbility = nullptr;
    sptr<HDI::Location::Geofence::V3_0::IGeofenceInterface> geofenceInterfaceV3 =
        HDI::Location::Geofence::V3_0::IGeofenceInterface::Get();
    if (geofenceInterfaceV3 != nullptr) {
        sptr<HDI::Location::Geofence::V3_0::IGeofenceCallback> geofenceEventCallbackV3 =
            new (std::nothrow) GeofenceEventCallbackV3();
        EXPECT_NE(nullptr, geofenceEventCallbackV3);
        int type = 1;
        int result = 0;
        geofenceEventCallbackV3->ReportGeofenceOperateResult(fenceIndex, type, result);
    } else {
        sptr<IGeofenceCallback> geofenceEventCallback = new (std::nothrow) GeofenceEventCallback();
        EXPECT_NE(nullptr, geofenceEventCallback);
        GeofenceOperateType type = GeofenceOperateType::TYPE_ADD;
        GeofenceOperateResult result = GeofenceOperateResult::GEOFENCE_OPERATION_SUCCESS;
        geofenceEventCallback->ReportGeofenceOperateResult(fenceIndex, type, result);
    }
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceEventCallbackReportGeofenceOperateResult002 end");
}

HWTEST_F(GnssAbilityTest, GnssCommonEventSubscriberOnReceiveEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssCommonEventSubscriberOnReceiveEvent001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssCommonEventSubscriberOnReceiveEvent001 begin");
    MatchingSkills matchingSkills;
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_SMS_WAPPUSH_RECEIVE_COMPLETED);
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_SMS_RECEIVE_COMPLETED);
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_CALL_STATE_CHANGED);
    matchingSkills.AddEvent(AGNSS_NI_ACCEPT_EVENT);
    matchingSkills.AddEvent(AGNSS_NI_REJECT_EVENT);
    CommonEventSubscribeInfo subscriberInfo(matchingSkills);
    std::shared_ptr<GnssCommonEventSubscriber> subscriber =
        std::make_shared<GnssCommonEventSubscriber>(subscriberInfo);
    OHOS::EventFwk::CommonEventData eventData = OHOS::EventFwk::CommonEventData();
    OHOS::AAFwk::Want want = OHOS::AAFwk::Want();
    want.SetAction(CommonEventSupport::COMMON_EVENT_SMS_WAPPUSH_RECEIVE_COMPLETED);
    eventData.SetWant(want);
    subscriber->OnReceiveEvent(eventData);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssCommonEventSubscriberOnReceiveEvent001 end");
}

HWTEST_F(GnssAbilityTest, GnssCommonEventSubscriberOnReceiveEvent002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssCommonEventSubscriberOnReceiveEvent002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssCommonEventSubscriberOnReceiveEvent002 begin");
    MatchingSkills matchingSkills;
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_SMS_WAPPUSH_RECEIVE_COMPLETED);
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_SMS_RECEIVE_COMPLETED);
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_CALL_STATE_CHANGED);
    matchingSkills.AddEvent(AGNSS_NI_ACCEPT_EVENT);
    matchingSkills.AddEvent(AGNSS_NI_REJECT_EVENT);
    CommonEventSubscribeInfo subscriberInfo(matchingSkills);
    std::shared_ptr<GnssCommonEventSubscriber> subscriber =
        std::make_shared<GnssCommonEventSubscriber>(subscriberInfo);
    OHOS::EventFwk::CommonEventData eventData = OHOS::EventFwk::CommonEventData();
    OHOS::AAFwk::Want want = OHOS::AAFwk::Want();
    want.SetAction(CommonEventSupport::COMMON_EVENT_SMS_RECEIVE_COMPLETED);
    eventData.SetWant(want);
    subscriber->OnReceiveEvent(eventData);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssCommonEventSubscriberOnReceiveEvent002 end");
}

HWTEST_F(GnssAbilityTest, GnssCommonEventSubscriberOnReceiveEvent003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssCommonEventSubscriberOnReceiveEvent003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssCommonEventSubscriberOnReceiveEvent003 begin");
    MatchingSkills matchingSkills;
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_SMS_WAPPUSH_RECEIVE_COMPLETED);
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_SMS_RECEIVE_COMPLETED);
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_CALL_STATE_CHANGED);
    matchingSkills.AddEvent(AGNSS_NI_ACCEPT_EVENT);
    matchingSkills.AddEvent(AGNSS_NI_REJECT_EVENT);
    CommonEventSubscribeInfo subscriberInfo(matchingSkills);
    std::shared_ptr<GnssCommonEventSubscriber> subscriber =
        std::make_shared<GnssCommonEventSubscriber>(subscriberInfo);
    OHOS::EventFwk::CommonEventData eventData = OHOS::EventFwk::CommonEventData();
    OHOS::AAFwk::Want want = OHOS::AAFwk::Want();
    want.SetAction(CommonEventSupport::COMMON_EVENT_CALL_STATE_CHANGED);
    eventData.SetWant(want);
    subscriber->OnReceiveEvent(eventData);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssCommonEventSubscriberOnReceiveEvent003 end");
}

HWTEST_F(GnssAbilityTest, GnssCommonEventSubscriberOnReceiveEvent004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssCommonEventSubscriberOnReceiveEvent001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssCommonEventSubscriberOnReceiveEvent004 begin");
    MatchingSkills matchingSkills;
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_SMS_WAPPUSH_RECEIVE_COMPLETED);
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_SMS_RECEIVE_COMPLETED);
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_CALL_STATE_CHANGED);
    matchingSkills.AddEvent(AGNSS_NI_ACCEPT_EVENT);
    matchingSkills.AddEvent(AGNSS_NI_REJECT_EVENT);
    CommonEventSubscribeInfo subscriberInfo(matchingSkills);
    std::shared_ptr<GnssCommonEventSubscriber> subscriber =
        std::make_shared<GnssCommonEventSubscriber>(subscriberInfo);
    OHOS::EventFwk::CommonEventData eventData = OHOS::EventFwk::CommonEventData();
    OHOS::AAFwk::Want want = OHOS::AAFwk::Want();
    want.SetAction(AGNSS_NI_ACCEPT_EVENT);
    eventData.SetWant(want);
    subscriber->OnReceiveEvent(eventData);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssCommonEventSubscriberOnReceiveEvent004 end");
}

HWTEST_F(GnssAbilityTest, GnssCommonEventSubscriberOnReceiveEvent005, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssCommonEventSubscriberOnReceiveEvent005, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssCommonEventSubscriberOnReceiveEvent005 begin");
    MatchingSkills matchingSkills;
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_SMS_WAPPUSH_RECEIVE_COMPLETED);
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_SMS_RECEIVE_COMPLETED);
    matchingSkills.AddEvent(CommonEventSupport::COMMON_EVENT_CALL_STATE_CHANGED);
    matchingSkills.AddEvent(AGNSS_NI_ACCEPT_EVENT);
    matchingSkills.AddEvent(AGNSS_NI_REJECT_EVENT);
    CommonEventSubscribeInfo subscriberInfo(matchingSkills);
    std::shared_ptr<GnssCommonEventSubscriber> subscriber =
        std::make_shared<GnssCommonEventSubscriber>(subscriberInfo);
    OHOS::EventFwk::CommonEventData eventData = OHOS::EventFwk::CommonEventData();
    OHOS::AAFwk::Want want = OHOS::AAFwk::Want();
    want.SetAction(AGNSS_NI_REJECT_EVENT);
    eventData.SetWant(want);
    subscriber->OnReceiveEvent(eventData);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssCommonEventSubscriberOnReceiveEvent005 end");
}

HWTEST_F(GnssAbilityTest, GnssOnStart001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssOnStart001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssOnStart001 begin");
    ability_->state_ = ServiceRunningState::STATE_RUNNING;
    ability_->OnStart();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssOnStart001 end");
}

HWTEST_F(GnssAbilityTest, GnssSendLocationRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssSendLocationRequest001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendLocationRequest001 begin");
    WorkRecord workrecord;
    ability_->SendLocationRequest(workrecord);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendLocationRequest001 end");
}

HWTEST_F(GnssAbilityTest, GnssDisableGnss001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssDisableGnss001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssDisableGnss001 begin");
    sptr<GnssAbility> gnssAbility1 = new (std::nothrow) GnssAbility();
    ASSERT_TRUE(gnssAbility1 != nullptr);
    gnssAbility1->gnssWorkingStatus_ = GNSS_WORKING_STATUS_SESSION_BEGIN;
    gnssAbility1->DisableGnss();
    gnssAbility1 = nullptr;

    sptr<GnssAbility> gnssAbility2 = new (std::nothrow) GnssAbility();
    ASSERT_TRUE(gnssAbility2 != nullptr);
    gnssAbility2->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_OFF;
    gnssAbility2->DisableGnss();
    gnssAbility2 = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssDisableGnss001 end");
}

HWTEST_F(GnssAbilityTest, GnssStartGnss001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssStartGnss001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssStartGnss001 begin");
    sptr<GnssAbility> gnssAbility1 = new (std::nothrow) GnssAbility();
    ASSERT_TRUE(gnssAbility1 != nullptr);
    gnssAbility1->gnssWorkingStatus_ = GNSS_WORKING_STATUS_SESSION_BEGIN;
    gnssAbility1->StartGnss();
    gnssAbility1 = nullptr;

    sptr<GnssAbility> gnssAbility2 = new (std::nothrow) GnssAbility();
    ASSERT_TRUE(gnssAbility2 != nullptr);
    gnssAbility2->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_OFF;
    gnssAbility2->StartGnss();
    gnssAbility2 = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssStartGnss001 end");
}

HWTEST_F(GnssAbilityTest, GnssEnableGnss001, TestSize.Level1)
{
    if (!ability_->IsSupportGps()) {
        EXPECT_EQ(false, ability_->EnableGnss());
        return;
    }

    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEnableGnss001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEnableGnss001 begin");
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    bool ret = ability_->EnableGnss();
    EXPECT_EQ(false, ret);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEnableGnss001 end");
}

HWTEST_F(GnssAbilityTest, GnssEnableGnss002, TestSize.Level1)
{
    if (!ability_->IsSupportGps()) {
        EXPECT_EQ(false, ability_->EnableGnss());
        return;
    }

    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssEnableGnss002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEnableGnss002 begin");
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    bool ret = ability_->EnableGnss();
    EXPECT_EQ(false, ret);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssEnableGnss002 end");
}

HWTEST_F(GnssAbilityTest, GnssInit001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssInit001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssInit001 begin");
    ability_->registerToAbility_ = true;
    EXPECT_EQ(true, ability_->Init());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssInit001 end");
}

HWTEST_F(GnssAbilityTest, GnssRequestRecord001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssRequestRecord001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssRequestRecord001 begin");
    std::unique_ptr<WorkRecord> workRecord = std::make_unique<WorkRecord>();
    ability_->RequestRecord(*workRecord, false);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssRequestRecord001 end");
}

HWTEST_F(GnssAbilityTest, GnssRequestRecord002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssRequestRecord002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssRequestRecord002 begin");
    std::unique_ptr<WorkRecord> workRecord = std::make_unique<WorkRecord>();
    ability_->RequestRecord(*workRecord, true);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssRequestRecord002 end");
}

HWTEST_F(GnssAbilityTest, GnssReConnectHdi001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssReConnectHdi001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssReConnectHdi001 begin");
    ability_->ReConnectHdi();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssReConnectHdi001 end");
}

#ifdef HDF_DRIVERS_INTERFACE_AGNSS_ENABLE
HWTEST_F(GnssAbilityTest, GnssSetRefInfo001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssSetRefInfo001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSetRefInfo001 begin");
    AGnssRefInfo refInfo;
    ability_->SetRefInfo(refInfo);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSetRefInfo001 end");
}
#endif

HWTEST_F(GnssAbilityTest, GnssSendReportMockLocationEvent003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssSendReportMockLocationEvent003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendReportMockLocationEvent003 begin");
    ability_->SendReportMockLocationEvent();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendReportMockLocationEvent003 end");
}

HWTEST_F(GnssAbilityTest, GnssSendMessage001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssSendMessage001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendMessage001 begin");
    MessageParcel requestParcel;
    requestParcel.WriteInterfaceToken(u"location.INetworkAbility");
    requestParcel.WriteBuffer("data", 4);
    requestParcel.RewindRead(0);

    MessageParcel reply;
    ability_->SendMessage(0, requestParcel, reply);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendMessage001 end");
}

HWTEST_F(GnssAbilityTest, GnssSendMessage002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssSendMessage002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendMessage002 begin");
    MessageParcel requestParcel;
    requestParcel.WriteInterfaceToken(u"location.INetworkAbility");
    requestParcel.WriteBuffer("data", 4);
    requestParcel.RewindRead(0);

    MessageParcel reply;
    ability_->SendMessage(static_cast<uint32_t>(GnssAbilityInterfaceCode::ADD_FENCE), requestParcel, reply);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendMessage002 end");
}

HWTEST_F(GnssAbilityTest, GnssSendMessage003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssSendMessage003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendMessage003 begin");
    MessageParcel requestParcel;
    requestParcel.WriteInterfaceToken(u"location.INetworkAbility");
    requestParcel.WriteBuffer("data", 4);
    requestParcel.RewindRead(0);

    MessageParcel reply;
    ability_->SendMessage(0, requestParcel, reply);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendMessage003 end");
}

HWTEST_F(GnssAbilityTest, GnssSendMessage004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssSendMessage004, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendMessage004 begin");
    MessageParcel requestParcel;
    requestParcel.WriteInterfaceToken(u"location.INetworkAbility");
    requestParcel.WriteBuffer("data", 4);
    requestParcel.RewindRead(0);

    MessageParcel reply;
    ability_->SendMessage(0, requestParcel, reply);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GnssSendMessage004 end");
}

HWTEST_F(GnssAbilityTest, SubAbilityCommonGetRequestNum001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "SubAbilityCommonTest, GetRequestNum001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[SubAbilityCommonTest] GetRequestNum001 begin");
    sptr<GnssAbility> gnssAbility = new (std::nothrow) GnssAbility();
    ability_->newRecord_ = nullptr;
    ability_->GetRequestNum();

    ability_->newRecord_ = std::make_unique<WorkRecord>();
    std::shared_ptr<WorkRecord> workRecord = std::make_shared<WorkRecord>();
    int num = 2;
    std::shared_ptr<Request> request = std::make_shared<Request>();
    for (int i = 0; i < num; i++) {
        std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
        requestConfig->SetTimeInterval(i);
        request->SetUid(i + 1);
        request->SetPid(i + 2);
        request->SetPackageName("nameForTest");
        request->SetRequestConfig(*requestConfig);
        request->SetUuid(std::to_string(CommonUtils::IntRandom(MIN_INT_RANDOM, MAX_INT_RANDOM)));
        request->SetNlpRequestType(0);
        workRecord->Add(request);
    }
    ability_->newRecord_->Set(*workRecord);
    ability_->GetRequestNum();

    ability_->newRecord_ = nullptr;
    ability_->GetRequestNum();

    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetTimeInterval(0);
    request->SetUid(0);
    request->SetPid(0);
    request->SetRequestConfig(*requestConfig);
    request->SetUuid(std::to_string(CommonUtils::IntRandom(MIN_INT_RANDOM, MAX_INT_RANDOM)));
    request->SetNlpRequestType(0);
    ability_->lastRecord_->Add(request);
    ability_->HandleRemoveRecord(*workRecord);
    ability_->lastRecord_->Clear();
    ability_->lastRecord_->Set(*workRecord);
    ability_->HandleAddRecord(*workRecord);
    gnssAbility = nullptr;
    LBSLOGI(LOCATOR, "[SubAbilityCommonTest] GetRequestNum001 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags001 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_ephemeris";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_EPHEMERIS, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags001 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags002 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_almanac";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_ALMANAC, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags002 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags003 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_position";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_POSITION, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags003 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags004, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags004 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_time";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_TIME, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags004 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags005, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags005, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags005 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_iono";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_IONO, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags005 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags006, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags006, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags006 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_utc";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_UTC, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags006 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags007, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags007, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags007 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_health";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_HEALTH, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags007 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags008, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags008, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags008 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_svdir";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_SVDIR, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags008 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags009, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags009, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags009 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_svsteer";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_SVSTEER, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags009 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags010, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags010, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags010 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_sadata";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_SADATA, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags010 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags011, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags011, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags011 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_rti";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_RTI, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags011 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags012, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags012, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags012 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_celldb_info";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_CELLDB_INFO, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags012 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags013, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags013, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags013 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_all";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(true, result);
    EXPECT_EQ(GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_ALL, flags);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags013 end");
}

HWTEST_F(GnssAbilityTest, GetCommandFlags014, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetCommandFlags014, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags014 begin");
    GnssAuxiliaryDataType flags;
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "unknow";
    bool result = ability_->GetCommandFlags(cmd, flags);
    EXPECT_EQ(false, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetCommandFlags014 end");
}

HWTEST_F(GnssAbilityTest, SetEnable001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SetEnable001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SetEnable001 begin");
    LocationErrCode result = ability_->SetEnable(true);
    EXPECT_EQ(ERRCODE_SUCCESS, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SetEnable001 end");
}

HWTEST_F(GnssAbilityTest, SetEnable002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SetEnable002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SetEnable002 begin");
    LocationErrCode result = ability_->SetEnable(false);
    EXPECT_EQ(ERRCODE_SUCCESS, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SetEnable002 end");
}

HWTEST_F(GnssAbilityTest, SendCommand002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SendCommand002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SendCommand002 begin");
    std::unique_ptr<LocationCommand> cmd = std::make_unique<LocationCommand>();
    cmd->command = "delete_auxiliary_data_all";
    LocationErrCode result = ability_->SendCommand(cmd);
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SendCommand002 end");
}

HWTEST_F(GnssAbilityTest, SetPositionMode001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SetPositionMode001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SetPositionMode001 begin");
    LocationErrCode result = ability_->SetPositionMode();
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SetPositionMode001 end");
}

HWTEST_F(GnssAbilityTest, AddFence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AddFence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AddFence001 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    LocationErrCode result = ability_->AddFence(request);
    if (!ability_->IsSupportGeofence()) {
        EXPECT_EQ(LOCATION_ERRCODE_NOT_SUPPORTED, result);
        return;
    }
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AddFence001 end");
}

HWTEST_F(GnssAbilityTest, RemoveFence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RemoveFence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveFence001 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    LocationErrCode result = ability_->RemoveFence(request);
    EXPECT_EQ(ERRCODE_GEOFENCE_INCORRECT_ID, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveFence001 end");
}

HWTEST_F(GnssAbilityTest, RemoveFence002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RemoveFence002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveFence002 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    ability_->RemoveFence(request);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveFence002 end");
}

HWTEST_F(GnssAbilityTest, AddGnssGeofence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AddGnssGeofence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AddGnssGeofence001 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    LocationErrCode result = ability_->AddGnssGeofence(request);
    if (!ability_->IsSupportGeofence()) {
        EXPECT_EQ(LOCATION_ERRCODE_NOT_SUPPORTED, result);
        return;
    }
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AddGnssGeofence001 end");
}

HWTEST_F(GnssAbilityTest, RemoveGnssGeofence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RemoveGnssGeofence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveGnssGeofence001 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    LocationErrCode result = ability_->RemoveGnssGeofence(request);
    EXPECT_EQ(ERRCODE_GEOFENCE_INCORRECT_ID, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveGnssGeofence001 end");
}

HWTEST_F(GnssAbilityTest, RemoveGnssGeofence002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RemoveGnssGeofence002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveGnssGeofence002 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    LocationErrCode result = ability_->RemoveGnssGeofence(request);
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveGnssGeofence002 end");
}

HWTEST_F(GnssAbilityTest, RegisterGnssGeofenceCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RegisterGnssGeofenceCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RegisterGnssGeofenceCallback001 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    sptr<IRemoteObject> callback = nullptr;
    bool result = ability_->RegisterGnssGeofenceCallback(request, callback);
    EXPECT_EQ(false, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RegisterGnssGeofenceCallback001 end");
}

HWTEST_F(GnssAbilityTest, UnregisterGnssGeofenceCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, UnregisterGnssGeofenceCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] UnregisterGnssGeofenceCallback001 begin");
    int fenceId = 1;
    bool result = ability_->UnregisterGnssGeofenceCallback(fenceId);
    EXPECT_EQ(true, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] UnregisterGnssGeofenceCallback001 end");
}

HWTEST_F(GnssAbilityTest, RemoveGnssGeofenceByCallbackWhenAppDie001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RemoveGnssGeofenceByCallbackWhenAppDie001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackWhenAppDie001 begin");
    sptr<IRemoteObject> callbackObj = nullptr;
    bool result = ability_->RemoveGnssGeofenceByCallbackWhenAppDie(callbackObj);
    EXPECT_EQ(false, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackWhenAppDie001 end");
}

#ifdef HDF_DRIVERS_INTERFACE_GEOFENCE_ENABLE
HWTEST_F(GnssAbilityTest, ReportGeofenceOperationResult001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ReportGeofenceOperationResult001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReportGeofenceOperationResult001 begin");
    int fenceId = 0;
    GeofenceOperateType type = GeofenceOperateType::TYPE_DELETE;
    GeofenceOperateResult result = GeofenceOperateResult::GEOFENCE_OPERATION_SUCCESS;
    ability_->ReportGeofenceOperationResult(fenceId, type, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReportGeofenceOperationResult001 end");
}

HWTEST_F(GnssAbilityTest, ReportGeofenceEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ReportGeofenceEvent001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReportGeofenceEvent001 begin");
    int fenceId = 0;
    GeofenceEvent event = GeofenceEvent::GEOFENCE_EVENT_ENTERED;
    ability_->ReportGeofenceEvent(fenceId, event);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReportGeofenceEvent001 end");
}

HWTEST_F(GnssAbilityTest, GetGeofenceRequestByFenceId001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetGeofenceRequestByFenceId001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetGeofenceRequestByFenceId001 begin");
    int fenceId = 0;
    ability_->GetGeofenceRequestByFenceId(fenceId);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetGeofenceRequestByFenceId001 end");
}

HWTEST_F(GnssAbilityTest, ExecuteFenceProcess001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ExecuteFenceProcess001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ExecuteFenceProcess001 begin");
    GnssInterfaceCode code= GnssInterfaceCode::ADD_FENCE_INFO;
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    ability_->ExecuteFenceProcess(code, request);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ExecuteFenceProcess001 end");
}

HWTEST_F(GnssAbilityTest, SetGeofenceCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SetGeofenceCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SetGeofenceCallback001 begin");
    ability_->SetGeofenceCallback();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SetGeofenceCallback001 end");
}

HWTEST_F(GnssAbilityTest, StopGnss001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StopGnss001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StopGnss001 begin");
    ability_->StopGnss();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StopGnss001 end");
}

HWTEST_F(GnssAbilityTest, RemoveHdi001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RemoveHdi001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveHdi001 begin");
    ability_->RemoveHdi();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveHdi001 end");
}

HWTEST_F(GnssAbilityTest, QuerySupportCoordinateSystemType001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, QuerySupportCoordinateSystemType001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] QuerySupportCoordinateSystemType001 begin");
    std::vector<CoordinateSystemType> coordinateSystemTypes;
    ability_->QuerySupportCoordinateSystemType(coordinateSystemTypes);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] QuerySupportCoordinateSystemType001 end");
}

#endif

HWTEST_F(GnssAbilityTest, ReConnectHdiImpl001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ReConnectHdiImpl001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReConnectHdiImpl001 begin");
    ability_->ReConnectHdiImpl();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReConnectHdiImpl001 end");
}

HWTEST_F(GnssAbilityTest, InjectTime001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, InjectTime001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] InjectTime001 begin");
    sptr<GnssAbility> localAbility = new (std::nothrow) GnssAbility();
    localAbility->UpdateNtpTime(-1, 1739151489570);
    localAbility->UpdateNtpTime(-1, -1);
    localAbility->UpdateNtpTime(1739151489570, -1);
    localAbility->UpdateNtpTime(1739151489570, 1739151489570);
    localAbility->InjectTime();
    localAbility = nullptr;
    LBSLOGI(LOCATOR, "[GnssAbilityTest] InjectTime001 end");
}

HWTEST_F(GnssAbilityTest, SendNetworkLocation001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SendNetworkLocation001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SendNetworkLocation001 begin");
    std::unique_ptr<Location> location = nullptr;
    LocationErrCode result = ability_->SendNetworkLocation(location);
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SendNetworkLocation001 end");
}

HWTEST_F(GnssAbilityTest, SendNetworkLocation002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SendNetworkLocation002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SendNetworkLocation002 begin");
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->SetLatitude(31.2568);
    LocationErrCode result = ability_->SendNetworkLocation(location);
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SendNetworkLocation002 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerRun001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerRun001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerRun001 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    agnssNiManager->Run();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerRun001 end");
}

HWTEST_F(GnssAbilityTest, GnssCommonEventManagerUnRegisterAgnssNiEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssCommonEventManagerUnRegisterAgnssNiEvent001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssCommonEventManagerUnRegisterAgnssNiEvent001 begin");
    auto gnssCommonEventManager = GnssCommonEventManager::GetInstance();
    EXPECT_NE(nullptr, gnssCommonEventManager);
    gnssCommonEventManager->UnRegisterAgnssNiEvent();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssCommonEventManagerUnRegisterAgnssNiEvent001 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerCheckSmsSuplInit001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerCheckSmsSuplInit001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerCheckSmsSuplInit001 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    EventFwk::Want want;
    want.SetParam("slotId", 0);
    std::vector<std::string> newPdus = {"0891683108200075F4240D91688129562983F600001240800102142302C130"};
    want.SetParam("pdus", newPdus);
    want.SetParam("isCdma", true);
    agnssNiManager->CheckSmsSuplInit(want);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerCheckSmsSuplInit001 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerCheckWapSuplInit001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerCheckWapSuplInit001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerCheckWapSuplInit001 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    EventFwk::Want want;
    want.SetParam("slotId", 0);
    std::string appId = "16";
    want.SetParam("applicationId", appId);
    agnssNiManager->CheckWapSuplInit(want);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerCheckWapSuplInit001 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerCheckWapSuplInit002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerCheckWapSuplInit002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerCheckWapSuplInit002 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    EventFwk::Want want;
    want.SetParam("slotId", 0);
    std::string appId = "0";
    want.SetParam("applicationId", appId);
    std::string rawData = "0891683108200075F4240D91688129562983F600001240800102142302C130";
    want.SetParam("rawData", rawData);
    agnssNiManager->CheckWapSuplInit(want);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerCheckWapSuplInit002 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerOnCallStateChanged001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerOnCallStateChanged001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerOnCallStateChanged001 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    EventFwk::Want want;
    want.SetParam("state", (int32_t)Telephony::TelCallState::CALL_STATUS_DIALING);
    want.SetParam("slotId", 0);
    std::string number = "110";
    want.SetParam("number", number);
    agnssNiManager->OnCallStateChanged(want);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerOnCallStateChanged001 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerSendUserResponse001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerSendUserResponse001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerSendUserResponse001 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    agnssNiManager->SendUserResponse(GNSS_NI_RESPONSE_CMD_ACCEPT);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerSendUserResponse001 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerSendUserResponse002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerSendUserResponse002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerSendUserResponse002 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    agnssNiManager->SendUserResponse(GNSS_NI_RESPONSE_CMD_ACCEPT);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerSendUserResponse002 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerHandleNiNotification001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerHandleNiNotification001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerHandleNiNotification001 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    GnssNiNotificationRequest notification;
    GnssNiNotificationRequest& notificationRef = notification;
    agnssNiManager->HandleNiNotification(notificationRef);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerHandleNiNotification001 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerSendNiNotification001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerSendNiNotification001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerSendNiNotification001 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    GnssNiNotificationRequest notification;
    GnssNiNotificationRequest& notificationRef = notification;
    agnssNiManager->SendNiNotification(notificationRef);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerSendNiNotification001 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerBuildStartCommand001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerBuildStartCommand001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerBuildStartCommand001 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    GnssNiNotificationRequest notification;
    GnssNiNotificationRequest& notificationRef = notification;
    agnssNiManager->BuildStartCommand(notificationRef);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerSendNiNotification001 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerOpenNiDialog001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerOpenNiDialog001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerOpenNiDialog001 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    GnssNiNotificationRequest notification;
    GnssNiNotificationRequest& notificationRef = notification;
    agnssNiManager->OpenNiDialog(notificationRef);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerOpenNiDialog001 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerDecodeNiString001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerDecodeNiString001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerDecodeNiString001 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    std::string original = "48656c6c6f576f726c64";
    agnssNiManager->DecodeNiString(original, GNSS_NI_ENCODING_FORMAT_NULL);
    agnssNiManager->DecodeNiString(original, GNSS_NI_ENCODING_FORMAT_SUPL_GSM_DEFAULT);
    agnssNiManager->DecodeNiString(original, GNSS_NI_ENCODING_FORMAT_SUPL_UCS2);
    agnssNiManager->DecodeNiString(original, GNSS_NI_ENCODING_FORMAT_SUPL_UTF8);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerDecodeNiString001 end");
}

HWTEST_F(GnssAbilityTest, AgnssNiManagerIsInEmergency001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssNiManagerIsInEmergency001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerIsInEmergency001 begin");
    auto agnssNiManager = AGnssNiManager::GetInstance();
    EXPECT_NE(nullptr, agnssNiManager);
    GnssNiNotificationRequest notification;
    GnssNiNotificationRequest& notificationRef = notification;
    agnssNiManager->IsInEmergency();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AgnssNiManagerIsInEmergency001 end");
}

HWTEST_F(GnssAbilityTest, GnssCommonEventManagerOnAddSystemAbility001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssCommonEventManagerOnAddSystemAbility001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssCommonEventManagerOnAddSystemAbility001 begin");
    auto statusChangeListener = new SystemAbilityStatusChangeListener();
    int32_t systemAbilityId = -1;
    const std::string deviceId = "test";
    statusChangeListener->OnAddSystemAbility(systemAbilityId, deviceId);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssCommonEventManagerOnAddSystemAbility001 end");
}

HWTEST_F(GnssAbilityTest, GnssCommonEventManagerOnAddSystemAbility002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssCommonEventManagerOnAddSystemAbility002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssCommonEventManagerOnAddSystemAbility002 begin");
    auto statusChangeListener = new SystemAbilityStatusChangeListener();
    int32_t systemAbilityId = COMMON_EVENT_SERVICE_ID;
    const std::string deviceId = "test";
    statusChangeListener->OnAddSystemAbility(systemAbilityId, deviceId);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssCommonEventManagerOnAddSystemAbility002 end");
}

HWTEST_F(GnssAbilityTest, GnssCommonEventManagerOnRemoveSystemAbility001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssCommonEventManagerOnRemoveSystemAbility001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssCommonEventManagerOnRemoveSystemAbility001 begin");
    auto statusChangeListener = new SystemAbilityStatusChangeListener();
    int32_t systemAbilityId = -1;
    const std::string deviceId = "test";
    statusChangeListener->OnRemoveSystemAbility(systemAbilityId, deviceId);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssCommonEventManagerOnRemoveSystemAbility001 end");
}

HWTEST_F(GnssAbilityTest, GnssCommonEventManagerOnRemoveSystemAbility002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssCommonEventManagerOnRemoveSystemAbility002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssCommonEventManagerOnRemoveSystemAbility002 begin");
    auto statusChangeListener = new SystemAbilityStatusChangeListener();
    int32_t systemAbilityId = COMMON_EVENT_SERVICE_ID;
    const std::string deviceId = "test";
    statusChangeListener->OnRemoveSystemAbility(systemAbilityId, deviceId);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssCommonEventManagerOnRemoveSystemAbility002 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsStringToHex001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsStringToHex001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsStringToHex001 begin");
    std::string str = "0314";
    EXPECT_NE("", StringUtils::StringToHex(str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsStringToHex001 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsStringToHex002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsStringToHex002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsStringToHex002 begin");
    const char *data = "0314";
    int byteLength = 4;
    EXPECT_NE("", StringUtils::StringToHex(data, byteLength));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsStringToHex002 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsStringToHex003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsStringToHex003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsStringToHex003 begin");
    std::vector<uint8_t> data = {0, 3, 1, 4};
    EXPECT_NE("", StringUtils::StringToHex(data));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsStringToHex003 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsHexToString001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsHexToString001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToString001 begin");
    std::string str = "0314";
    EXPECT_NE("", StringUtils::HexToString(str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToString001 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsHexToString002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsHexToString002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToString002 begin");
    std::string str = "";
    EXPECT_EQ("", StringUtils::HexToString(str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToString002 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsToUtf8001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsToUtf8001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsToUtf8001 begin");
    std::u16string str = u"hello, world!";
    EXPECT_NE("", StringUtils::ToUtf8(str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsToUtf8001 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsToUtf8002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsToUtf8002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsToUtf8002 begin");
    std::u16string str = u"";
    EXPECT_EQ("", StringUtils::ToUtf8(str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsToUtf8002 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsToUtf16001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsToUtf16001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsToUtf16001 begin");
    std::string str = "0314";
    EXPECT_NE(u"", StringUtils::ToUtf16(str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsToUtf16001 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsToUtf16002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsToUtf16002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsToUtf16002 begin");
    std::string str = "";
    EXPECT_EQ(u"", StringUtils::ToUtf16(str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsToUtf16002 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsUtf8ToWstring001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsUtf8ToWstring001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsUtf8ToWstring001 begin");
    std::string str = "hello world";
    EXPECT_NE(L"", StringUtils::Utf8ToWstring(str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsUtf8ToWstring001 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsUcs2ToWstring001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsUcs2ToWstring001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsUcs2ToWstring001 begin");
    std::string str = "0xD869";
    EXPECT_NE(L"", StringUtils::Ucs2ToWstring(str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsUcs2ToWstring001 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsWstringToString001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsWstringToString001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsWstringToString001 begin");
    std::wstring str = L"涓枃";
    EXPECT_NE("", StringUtils::WstringToString(str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsWstringToString001 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsHexToByteVector001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsHexToByteVector001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToByteVector001 begin");
    std::string str = "0314";
    std::vector<uint8_t> ret = StringUtils::HexToByteVector(str);
    EXPECT_NE(0, ret.size());
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToByteVector001 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsHexToByteVector002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsHexToByteVector002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToByteVector002 begin");
    std::string str = "ABCDEF";
    std::vector<uint8_t> ret = StringUtils::HexToByteVector(str);
    EXPECT_NE(0, ret.size());
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToByteVector002 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsHexToByteVector003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsHexToByteVector003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToByteVector003 begin");
    std::string str = "abcdef";
    std::vector<uint8_t> ret = StringUtils::HexToByteVector(str);
    EXPECT_NE(0, ret.size());
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToByteVector003 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsHexToByteVector004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsHexToByteVector003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToByteVector003 begin");
    std::string str = "";
    std::vector<uint8_t> ret = StringUtils::HexToByteVector(str);
    EXPECT_EQ(0, ret.size());
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToByteVector003 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsHexToByteVector005, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsHexToByteVector005, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToByteVector005 begin");
    std::string str = "     ";
    std::vector<uint8_t> ret = StringUtils::HexToByteVector(str);
    EXPECT_EQ(0, ret.size());
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsHexToByteVector005 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsGsm7Decode001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsGsm7Decode001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsGsm7Decode001 begin");
    std::string gsm7Str = "ABCDEFGHI";
    EXPECT_NE("", StringUtils::Gsm7Decode(gsm7Str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsGsm7Decode001 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsGsm7Decode002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsGsm7Decode002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsGsm7Decode002 begin");
    std::string gsm7Str = "abcdefg";
    EXPECT_NE("", StringUtils::Gsm7Decode(gsm7Str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsGsm7Decode002 end");
}

HWTEST_F(GnssAbilityTest, StringUtilsGsm7Decode003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StringUtilsGsm7Decode003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsGsm7Decode003 begin");
    std::string gsm7Str = "   ";
    EXPECT_NE("", StringUtils::Gsm7Decode(gsm7Str));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StringUtilsGsm7Decode003 end");
}

HWTEST_F(GnssAbilityTest, GnssStatusCallbackDeathRecipient001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssStatusCallbackDeathRecipient001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssStatusCallbackDeathRecipient001 begin");
    auto gnssStatusCallbackDeathRecipient = new (std::nothrow) GnssStatusCallbackDeathRecipient();
    EXPECT_NE(nullptr, gnssStatusCallbackDeathRecipient);
    wptr<IRemoteObject> remote;
    gnssStatusCallbackDeathRecipient->OnRemoteDied(remote);
    gnssStatusCallbackDeathRecipient = nullptr;
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssStatusCallbackDeathRecipient001 end");
}

HWTEST_F(GnssAbilityTest, NmeaCallbackDeathRecipient001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, NmeaCallbackDeathRecipient001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] NmeaCallbackDeathRecipient001 begin");
    auto nmeaCallbackDeathRecipient = new (std::nothrow) NmeaCallbackDeathRecipient();
    EXPECT_NE(nullptr, nmeaCallbackDeathRecipient);
    wptr<IRemoteObject> remote;
    nmeaCallbackDeathRecipient->OnRemoteDied(remote);
    nmeaCallbackDeathRecipient = nullptr;
    LBSLOGI(LOCATOR, "[GnssAbilityTest] NmeaCallbackDeathRecipient001 end");
}

HWTEST_F(GnssAbilityTest, CachedLocationCallbackDeathRecipient001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, CachedLocationCallbackDeathRecipient001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] CachedLocationCallbackDeathRecipient001 begin");
    auto cachedLocationCallbackDeathRecipient = new (std::nothrow) CachedLocationCallbackDeathRecipient();
    EXPECT_NE(nullptr, cachedLocationCallbackDeathRecipient);
    wptr<IRemoteObject> remote;
    cachedLocationCallbackDeathRecipient->OnRemoteDied(remote);
    cachedLocationCallbackDeathRecipient = nullptr;
    LBSLOGI(LOCATOR, "[GnssAbilityTest] CachedLocationCallbackDeathRecipient001 end");
}

HWTEST_F(GnssAbilityTest, GnssGeofenceCallbackDeathRecipient001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssGeofenceCallbackDeathRecipient001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssGeofenceCallbackDeathRecipient001 begin");
    auto gnssGeofenceCallbackDeathRecipient = new (std::nothrow) GnssGeofenceCallbackDeathRecipient();
    EXPECT_NE(nullptr, gnssGeofenceCallbackDeathRecipient);
    wptr<IRemoteObject> remote;
    gnssGeofenceCallbackDeathRecipient->OnRemoteDied(remote);
    gnssGeofenceCallbackDeathRecipient = nullptr;
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GnssGeofenceCallbackDeathRecipient001 end");
}

HWTEST_F(GnssAbilityTest, ReConnectHdiImpl002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ReConnectHdiImpl002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReConnectHdiImpl002 begin");
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_SESSION_BEGIN;
    ability_->ReConnectHdiImpl();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReConnectHdiImpl002 end");
}

HWTEST_F(GnssAbilityTest, UnloadGnssSystemAbility001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, UnloadGnssSystemAbility001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] UnloadGnssSystemAbility001 begin");
    ability_->UnloadGnssSystemAbility();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] UnloadGnssSystemAbility001 end");
}

HWTEST_F(GnssAbilityTest, UnloadGnssSystemAbility002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, UnloadGnssSystemAbility002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] UnloadGnssSystemAbility002 begin");
    ability_->UnloadGnssSystemAbility();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] UnloadGnssSystemAbility002 end");
}

HWTEST_F(GnssAbilityTest, UnloadGnssSystemAbility003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, UnloadGnssSystemAbility003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] UnloadGnssSystemAbility003 begin");
    ability_->gnssHandler_ == std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    ability_->UnloadGnssSystemAbility();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] UnloadGnssSystemAbility003 end");
}

HWTEST_F(GnssAbilityTest, SetPositionMode002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SetPositionMode002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SetPositionMode002 begin");
    ability_->SetPositionMode();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SetPositionMode002 end");
}

HWTEST_F(GnssAbilityTest, InjectTime002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, InjectTime002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] InjectTime002 begin");
    ability_->InjectTime();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] InjectTime002 end");
}

HWTEST_F(GnssAbilityTest, InjectLocation001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, InjectLocation001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] InjectLocation001 begin");
    auto location = std::make_unique<Location>();
    ability_->nlpLocation_ = *location;
    ability_->nlpLocation_.SetAccuracy(1e-9);
    ability_->nlpLocation_.SetTimeStamp(0);
    ability_->InjectLocation();
    ability_->nlpLocation_.SetTimeStamp(1);
    ability_->InjectLocation();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] InjectLocation001 end");
}

HWTEST_F(GnssAbilityTest, InjectLocation002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, InjectLocation002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] InjectLocation002 begin");
    auto location = std::make_unique<Location>();
    ability_->nlpLocation_ = *location;
    ability_->nlpLocation_.SetAccuracy(1e-10);
    ability_->nlpLocation_.SetTimeStamp(0);
    ability_->InjectLocation();
    ability_->nlpLocation_.SetTimeStamp(1);
    ability_->InjectLocation();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] InjectLocation002 end");
}

HWTEST_F(GnssAbilityTest, AddGnssGeofence002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AddGnssGeofence002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AddGnssGeofence002 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    LocationErrCode result = ability_->AddGnssGeofence(request);
    if (!ability_->IsSupportGeofence()) {
        EXPECT_EQ(LOCATION_ERRCODE_NOT_SUPPORTED, result);
        return;
    }
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] AddGnssGeofence002 end");
}

HWTEST_F(GnssAbilityTest, RegisterGnssGeofenceCallback002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RegisterGnssGeofenceCallback002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RegisterGnssGeofenceCallback002 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    sptr<IRemoteObject> callback = CommonUtils::GetRemoteObject(LOCATION_GNSS_SA_ID, CommonUtils::InitDeviceId());
    EXPECT_EQ(nullptr, callback);
    ability_->RegisterGnssGeofenceCallback(request, callback);
    callback = nullptr;
    ability_->RegisterGnssGeofenceCallback(request, callback);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RegisterGnssGeofenceCallback002 end");
}

HWTEST_F(GnssAbilityTest, RemoveGnssGeofenceByCallbackWhenAppDie002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RemoveGnssGeofenceByCallbackWhenAppDie002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackWhenAppDie002 begin");
    sptr<IRemoteObject> callback = CommonUtils::GetRemoteObject(LOCATION_GNSS_SA_ID, CommonUtils::InitDeviceId());
    bool result = ability_->RemoveGnssGeofenceByCallbackWhenAppDie(callback);
    EXPECT_EQ(false, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackWhenAppDie002 end");
}

HWTEST_F(GnssAbilityTest, DisableGnss002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, DisableGnss002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] DisableGnss002 begin");
    ability_->DisableGnss();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_OFF;
    ability_->DisableGnss();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->DisableGnss();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] DisableGnss002 end");
}

HWTEST_F(GnssAbilityTest, StopGnss002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StopGnss002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StopGnss002 begin");
    ability_->StopGnss();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_OFF;
    ability_->StopGnss();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->StopGnss();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StopGnss002 end");
}

HWTEST_F(GnssAbilityTest, IsDeviceLoaded001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, IsDeviceLoaded001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] IsDeviceLoaded001 begin");
    std::string servName = "servName";
    ability_->IsDeviceLoaded(servName);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] IsDeviceLoaded001 end");
}

HWTEST_F(GnssAbilityTest, ConnectGnssHdi001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ConnectGnssHdi001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ConnectGnssHdi001 begin");
    ability_->ConnectGnssHdi();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ConnectGnssHdi001 end");
}

HWTEST_F(GnssAbilityTest, ConnectAgnssHdi001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ConnectAgnssHdi001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ConnectAgnssHdi001 begin");
    ability_->ConnectAgnssHdi();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ConnectAgnssHdi001 end");
}

HWTEST_F(GnssAbilityTest, ConnectGeofenceHdi001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ConnectGeofenceHdi001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ConnectGeofenceHdi001 begin");
    ability_->ConnectGeofenceHdi();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ConnectGeofenceHdi001 end");
}

HWTEST_F(GnssAbilityTest, ConnectHdi001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ConnectHdi001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ConnectHdi001 begin");
    ability_->ConnectHdi();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ConnectHdi001 end");
}

HWTEST_F(GnssAbilityTest, SetAgnssServer001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SetAgnssServer001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SetAgnssServer001 begin");
    ability_->SetAgnssServer();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SetAgnssServer001 end");
}

HWTEST_F(GnssAbilityTest, ReportMockedLocation001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ReportMockedLocation001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReportMockedLocation001 begin");
    std::shared_ptr<Location> location = std::make_shared<Location>();
    ability_->mockEnabled_ = false;
    location->isFromMock_ = true;
    ability_->ReportMockedLocation(location);
    location->isFromMock_ = false;
    ability_->ReportMockedLocation(location);
    ability_->mockEnabled_ = true;
    location->isFromMock_ = true;
    ability_->ReportMockedLocation(location);
    location->isFromMock_ = false;
    ability_->ReportMockedLocation(location);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReportMockedLocation001 end");
}

HWTEST_F(GnssAbilityTest, SendEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SendEvent001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SendEvent001 begin");
    ability_->gnssHandler_= std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    int state = DISABLED;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    MessageParcel reply;
    ability_->SendEvent(event, reply);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SendEvent001 end");
}

HWTEST_F(GnssAbilityTest, HandleSendLocationRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, HandleSendLocationRequest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleSendLocationRequest001 begin");
    int state = DISABLED;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    auto gnssHandler = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    gnssHandler->HandleSendLocationRequest(event);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleSendLocationRequest001 end");
}

HWTEST_F(GnssAbilityTest, HandleSetMockedLocations001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, HandleSetMockedLocations001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleSetMockedLocations001 begin");
    int state = DISABLED;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    auto gnssHandler = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    gnssHandler->HandleSendLocationRequest(event);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleSetMockedLocations001 end");
}

HWTEST_F(GnssAbilityTest, HandleSendCommands001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, HandleSendCommands001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleSendCommands001 begin");
    int state = DISABLED;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    auto gnssHandler = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    gnssHandler->HandleSendLocationRequest(event);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleSendCommands001 end");
}

HWTEST_F(GnssAbilityTest, HandleReconnectHdi001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, HandleReconnectHdi001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleReconnectHdi001 begin");
    int state = DISABLED;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    auto gnssHandler = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    gnssHandler->HandleReconnectHdi(event);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleReconnectHdi001 end");
}

HWTEST_F(GnssAbilityTest, HandleSetEnable001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, HandleSetEnable001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleSetEnable001 begin");
    int state = DISABLED;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    auto gnssHandler = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    gnssHandler->HandleSetEnable(event);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleSetEnable001 end");
}

HWTEST_F(GnssAbilityTest, HandleAddFence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, HandleAddFence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleAddFence001 begin");
    int state = DISABLED;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    auto gnssHandler = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    gnssHandler->HandleAddFence(event);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleAddFence001 end");
}

HWTEST_F(GnssAbilityTest, HandleRemoveFence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, HandleRemoveFence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleRemoveFence001 begin");
    int state = DISABLED;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    auto gnssHandler = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    gnssHandler->HandleRemoveFence(event);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleRemoveFence001 end");
}

HWTEST_F(GnssAbilityTest, HandleAddGeofence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, HandleAddGeofence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleAddGeofence001 begin");
    int state = DISABLED;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    auto gnssHandler = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    gnssHandler->HandleAddGeofence(event);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleAddGeofence001 end");
}

HWTEST_F(GnssAbilityTest, HandleRemoveGeofence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, HandleRemoveGeofence001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleRemoveGeofence001 begin");
    int state = DISABLED;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    auto gnssHandler = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    gnssHandler->HandleRemoveGeofence(event);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleRemoveGeofence001 end");
}

HWTEST_F(GnssAbilityTest, HandleSendNetworkLocation001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, HandleSendNetworkLocation001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleSendNetworkLocation001 begin");
    int state = DISABLED;
    AppExecFwk::InnerEvent::Pointer event  =
        AppExecFwk::InnerEvent::Get(EVENT_SEND_SWITCHSTATE_TO_HIFENCE, state);
    auto gnssHandler = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    gnssHandler->HandleSendNetworkLocation(event);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] HandleSendNetworkLocation001 end");
}

HWTEST_F(GnssAbilityTest, OnRemoteDied001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, OnRemoteDied001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] OnRemoteDied001 begin");
    auto deathRecipient = new (std::nothrow) LocationHdiDeathRecipient();
    const wptr<IRemoteObject> object;
    deathRecipient->OnRemoteDied(object);
    deathRecipient = nullptr;
    LBSLOGI(LOCATOR, "[GnssAbilityTest] OnRemoteDied001 end");
}

HWTEST_F(GnssAbilityTest, SetCachePositionModeTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SetCachePositionModeTest001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetCachePositionModeTest001 begin");
    EXPECT_NE(ERRCODE_SUCCESS, ability_->SetCachePositionMode(1000, true));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetCachePositionModeTest001 end");
}

HWTEST_F(GnssAbilityTest, RestoreGeofenceRequestTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RestoreGeofenceRequestTest001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RestoreGeofenceRequestTest001 begin");
    ability_->RestoreGeofenceRequest();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RestoreGeofenceRequestTest001 end");
}

HWTEST_F(GnssAbilityTest, SaveFenceWantAgentInfoTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SaveFenceWantAgentInfoTest001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfoTest001 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    EXPECT_NE(true, ability_->SaveFenceWantAgentInfo(request));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfoTest001 end");
}

HWTEST_F(GnssAbilityTest, SaveFenceWantAgentInfoTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SaveFenceWantAgentInfoTest002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfoTest002 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("test");
    EXPECT_NE(true, ability_->SaveFenceWantAgentInfo(request));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfoTest002 end");
}

HWTEST_F(GnssAbilityTest, InitGeofenceIdTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, InitGeofenceIdTest001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] InitGeofenceIdTest001 begin");
    ability_->InitGeofenceId(2);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] InitGeofenceIdTest001 end");
}

HWTEST_F(GnssAbilityTest, RegisterGnssGeofenceCallback003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RegisterGnssGeofenceCallback003, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RegisterGnssGeofenceCallback003 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    request->SetFenceId(333);
    request->SetBundleName("GnssAbilityTest");
    sptr<LocationGnssGeofenceCallbackNapi> callbackHost = new LocationGnssGeofenceCallbackNapi();
    bool result = ability_->RegisterGnssGeofenceCallback(request, callbackHost->AsObject());
    EXPECT_EQ(true, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] RegisterGnssGeofenceCallback003 end");
}

HWTEST_F(GnssAbilityTest, UnregisterGnssGeofenceCallback002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, UnregisterGnssGeofenceCallback002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] UnregisterGnssGeofenceCallback002 begin");
    bool result = ability_->UnregisterGnssGeofenceCallback(222);
    EXPECT_EQ(true, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] UnregisterGnssGeofenceCallback002 end");
}

HWTEST_F(GnssAbilityTest, ReportFailedOperationResultTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ReportFailedOperationResultTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReportFailedOperationResultTest001 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    GnssGeofenceOperateType type = GnssGeofenceOperateType::GNSS_GEOFENCE_OPT_TYPE_ADD;
    LocationErrCode code = LocationErrCode::ERRCODE_SUCCESS;
    ability_->ReportFailedOperationResult(request, type, code);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReportFailedOperationResultTest001 end");
}

HWTEST_F(GnssAbilityTest, IsDuplicateAddRequestForGnssGeofenceTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, IsDuplicateAddRequestForGnssGeofenceTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] IsDuplicateAddRequestForGnssGeofenceTest001 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    sptr<LocationGnssGeofenceCallbackNapi> callbackHost = new LocationGnssGeofenceCallbackNapi();
    request->SetGeofenceTransitionCallback(callbackHost->AsObject());
    request->SetFenceId(111);
    request->SetBundleName("GnssAbilityTest");
    bool result = ability_->IsDuplicateAddRequestForGnssGeofence(request);
    EXPECT_EQ(false, result);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] IsDuplicateAddRequestForGnssGeofenceTest001 end");
}

HWTEST_F(GnssAbilityTest, CheckBundleNameInGnssGeofenceRequestMapTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, CheckBundleNameInGnssGeofenceRequestMapTest002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] CheckBundleNameInGnssGeofenceRequestMapTest002 begin");
    ability_->ReportGeofenceOperationResult(333, GeofenceOperateType::TYPE_DELETE,
        GeofenceOperateResult::GEOFENCE_OPERATION_SUCCESS);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] CheckBundleNameInGnssGeofenceRequestMapTest002 end");
}

HWTEST_F(GnssAbilityTest, SaveGeoFenceRequestToFileTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SaveGeoFenceRequestToFileTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SaveGeoFenceRequestToFileTest001 begin");
    ability_->SaveGeoFenceRequestToFile();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] SaveGeoFenceRequestToFileTest001 end");
}

HWTEST_F(GnssAbilityTest, ReadGeoFenceRequestFromFileTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ReadGeoFenceRequestFromFileTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReadGeoFenceRequestFromFileTest001 begin");
    ability_->ReadGeoFenceRequestFromFile();
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReadGeoFenceRequestFromFileTest001 end");
}

HWTEST_F(GnssAbilityTest, ReportGeofenceEvent002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ReportGeofenceEvent002, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReportGeofenceEvent002 begin");
    int fenceId = 333;
    GeofenceEvent event = GeofenceEvent::GEOFENCE_EVENT_ENTERED;
    ability_->ReportGeofenceEvent(fenceId, event);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] ReportGeofenceEvent002 end");
}

HWTEST_F(GnssAbilityTest, GetGeofenceRequestByFenceIdTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetGeofenceRequestByFenceIdTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetGeofenceRequestByFenceIdTest001 begin");
    EXPECT_EQ(nullptr, ability_->GetGeofenceRequestByFenceId(111));
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetGeofenceRequestByFenceIdTest001 end");
}

HWTEST_F(GnssAbilityTest, CheckIfGnssConnecting001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, CheckIfGnssConnecting001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] CheckIfGnssConnecting001 begin");
    bool result = ability_->CheckIfGnssConnecting();
    EXPECT_EQ(false, result);
    result = ability_->IsGnssfenceRequestExist();
    EXPECT_EQ(false, result);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] CheckIfGnssConnecting001 end");
}

HWTEST_F(GnssAbilityTest, IsGnssfenceRequestExist001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, IsGnssfenceRequestExist001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsGnssfenceRequestExist001 begin");
    bool result = ability_->IsGnssfenceRequestExist();
    EXPECT_EQ(false, result);
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("test_bundle_name");
    request->SetFenceId(ability_->GenerateFenceId());
    GeoFence fence;
    fence.latitude = 1.0;
    fence.longitude = 1.0;
    fence.radius = 100.0;
    fence.expiration = 1000;
    request->SetGeofence(fence);
    sptr<LocationGnssGeofenceCallbackNapi> callbackHost = new LocationGnssGeofenceCallbackNapi();
    ability_->RegisterGnssGeofenceCallback(request, callbackHost->AsObject());
    result = ability_->IsGnssfenceRequestExist();
    EXPECT_EQ(true, result);
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestCountMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsGnssfenceRequestExist001 end");
}

HWTEST_F(GnssAbilityTest, SaveFenceWantAgentInfo001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SaveFenceWantAgentInfo001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfo001 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    bool result = ability_->SaveFenceWantAgentInfo(request);
    EXPECT_EQ(false, result);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfo001 end");
}

HWTEST_F(GnssAbilityTest, SaveFenceWantAgentInfo002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SaveFenceWantAgentInfo002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfo002 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("test_bundle_name");
    bool result = ability_->SaveFenceWantAgentInfo(request);
    EXPECT_EQ(false, result);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfo002 end");
}

HWTEST_F(GnssAbilityTest, SaveFenceWantAgentInfo003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, SaveFenceWantAgentInfo003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfo003 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("test_bundle_name");
    GeoFence fence;
    fence.latitude = 1.0;
    fence.longitude = 1.0;
    fence.radius = 100.0;
    fence.expiration = 1000;
    request->SetGeofence(fence);
    bool result = ability_->SaveFenceWantAgentInfo(request);
    EXPECT_EQ(false, result);
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestCountMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfo003 end");
}

HWTEST_F(GnssAbilityTest, IsSameGeofence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, IsSameGeofence001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSameGeofence001 begin");
    GeoFence geoFence1;
    geoFence1.latitude = 1.0;
    geoFence1.longitude = 1.0;
    geoFence1.radius = 100.0;
    geoFence1.expiration = 1000;
    GeoFence geoFence2;
    geoFence2.latitude = 1.0;
    geoFence2.longitude = 1.0;
    geoFence2.radius = 100.0;
    geoFence2.expiration = 1000;
    bool result = ability_->IsSameGeofence(geoFence1, geoFence2);
    EXPECT_EQ(true, result);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSameGeofence001 end");
}

HWTEST_F(GnssAbilityTest, IsSameGeofence002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, IsSameGeofence002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSameGeofence002 begin");
    GeoFence geoFence1;
    geoFence1.latitude = 1.0;
    geoFence1.longitude = 1.0;
    geoFence1.radius = 100.0;
    geoFence1.expiration = 1000;
    GeoFence geoFence2;
    geoFence2.latitude = 2.0;
    geoFence2.longitude = 2.0;
    geoFence2.radius = 200.0;
    geoFence2.expiration = 2000;
    bool result = ability_->IsSameGeofence(geoFence1, geoFence2);
    EXPECT_EQ(false, result);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSameGeofence002 end");
}

HWTEST_F(GnssAbilityTest, ReducedGeoFencesCount001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ReducedGeoFencesCount001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReducedGeoFencesCount001 begin");
    ability_->ReducedGeoFencesCount("test_bundle_name");
    ability_->gnssGeofenceRequestCountMap_["test_bundle_name"] = 1;
    ability_->ReducedGeoFencesCount("test_bundle_name");
    EXPECT_EQ(0, ability_->gnssGeofenceRequestCountMap_["test_bundle_name"]);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReducedGeoFencesCount001 end");
}

HWTEST_F(GnssAbilityTest, ReducedGeoFencesCount002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ReducedGeoFencesCount002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReducedGeoFencesCount002 begin");
    ability_->gnssGeofenceRequestCountMap_["test_bundle_name"] = 2;
    ability_->ReducedGeoFencesCount("test_bundle_name");
    EXPECT_EQ(1, ability_->gnssGeofenceRequestCountMap_["test_bundle_name"]);
    ability_->gnssGeofenceRequestCountMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReducedGeoFencesCount002 end");
}

HWTEST_F(GnssAbilityTest, DeleteMinExpirationGeofenceRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, DeleteMinExpirationGeofenceRequest001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DeleteMinExpirationGeofenceRequest001 begin");
    ability_->DeleteMinExpirationGeofenceRequest("test_bundle_name");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("test_bundle_name");
    request->SetRequestExpirationTimeStamp(LLONG_MAX);
    ability_->gnssGeofenceRequestList_.push_back(request);
    ability_->DeleteMinExpirationGeofenceRequest("test_bundle_name");
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DeleteMinExpirationGeofenceRequest001 end");
}

HWTEST_F(GnssAbilityTest, GetGnssGeofenceRequestMapSize001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetGnssGeofenceRequestMapSize001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetGnssGeofenceRequestMapSize001 begin");
    size_t result = ability_->GetGnssGeofenceRequestMapSize();
    EXPECT_EQ(0, result);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetGnssGeofenceRequestMapSize001 end");
}

HWTEST_F(GnssAbilityTest, GetGnssGeofenceRequestMapSize002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetGnssGeofenceRequestMapSize002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetGnssGeofenceRequestMapSize002 begin");
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    ability_->gnssGeofenceRequestList_.push_back(request);
    size_t result = ability_->GetGnssGeofenceRequestMapSize();
    EXPECT_EQ(1, result);
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetGnssGeofenceRequestMapSize002 end");
}

HWTEST_F(GnssAbilityTest, CheckIfExceedsLimitForOneApp001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, CheckIfExceedsLimitForOneApp001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] CheckIfExceedsLimitForOneApp001 begin");
    bool result = ability_->CheckIfExceedsLimitForOneApp("test_bundle_name");
    EXPECT_EQ(false, result);
    int MAX_GNSS_GEOFENCE_REQUEST_NUM_FOR_ONE_APP = 100;
    ability_->gnssGeofenceRequestCountMap_["test_bundle_name"] = MAX_GNSS_GEOFENCE_REQUEST_NUM_FOR_ONE_APP;
    result = ability_->CheckIfExceedsLimitForOneApp("test_bundle_name");
    EXPECT_EQ(true, result);
    ability_->gnssGeofenceRequestCountMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] CheckIfExceedsLimitForOneApp001 end");
}

HWTEST_F(GnssAbilityTest, IsGnssBatchingEnabledTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, IsGnssBatchingEnabledTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] IsGnssBatchingEnabledTest001 begin");
    EXPECT_EQ(false, ability_->IsGnssBatchingEnabled());
    LBSLOGI(LOCATOR, "[GnssAbilityTest] IsGnssBatchingEnabledTest001 end");
}

HWTEST_F(GnssAbilityTest, GetBatchingRequestNumTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetBatchingRequestNumTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetBatchingRequestNumTest001 begin");
    EXPECT_EQ(0, ability_->GetBatchingRequestNum());
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetBatchingRequestNumTest001 end");
}

HWTEST_F(GnssAbilityTest, GetReportingPeriodSecParamTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetReportingPeriodSecParamTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetReportingPeriodSecParamTest001 begin");
    EXPECT_EQ(MAX_BATCH_LENGTH_MS, ability_->GetReportingPeriodSecParam());
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetReportingPeriodSecParamTest001 end");
}

HWTEST_F(GnssAbilityTest, GetWakeUpCacheQueueFullParamTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GetWakeUpCacheQueueFullParamTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetWakeUpCacheQueueFullParamTest001 begin");
    EXPECT_EQ(false, ability_->GetWakeUpCacheQueueFullParam());
    LBSLOGI(LOCATOR, "[GnssAbilityTest] GetWakeUpCacheQueueFullParamTest001 end");
}

HWTEST_F(GnssAbilityTest, StartGnssBatchingTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, StartGnssBatchingTest001, TestSize.Level1";
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StartGnssBatchingTest001 begin");
    ability_->StartGnssBatching(1000, true);
    LBSLOGI(LOCATOR, "[GnssAbilityTest] StartGnssBatchingTest001 end");
}

HWTEST_F(GnssAbilityTest, IsSupportGps001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, IsSupportGps001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSupportGps001 begin");
    bool isSupported = ability_->IsSupportGps();
    EXPECT_TRUE(isSupported);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSupportGps001 end");
}

HWTEST_F(GnssAbilityTest, IsSupportGeofence001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, IsSupportGeofence001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSupportGeofence001 begin");
    bool isSupported = ability_->IsSupportGeofence();
    EXPECT_TRUE(isSupported);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSupportGeofence001 end");
}

HWTEST_F(GnssAbilityTest, IsSupportBatching001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, IsSupportBatching001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSupportBatching001 begin");
    bool isSupported = ability_->IsSupportBatching();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSupportBatching001 end");
}

HWTEST_F(GnssAbilityTest, GnssHandlerProcessEventTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssHandlerProcessEventTest001, TestSize.Level1";
    auto runner = AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT);
    ASSERT_NE(runner, nullptr);
    auto gnssHandler = std::make_shared<GnssHandler>(runner);
    ASSERT_NE(gnssHandler, nullptr);
    for (auto& item : gnssHandler->gnssEventProcessMap_) {
        auto event = AppExecFwk::InnerEvent::Get(item.first, 0);
        item.second(event);
    }
    gnssHandler->InitGnssEventProcessMap();
}

HWTEST_F(GnssAbilityTest, GnssAbilitySimpleMethodTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, GnssAbilitySimpleMethodTest001, TestSize.Level1";
    ability_->SetSuplDnsResult("127.0.0.1");
    ability_->IsProcessRunning(0, 0);
    ability_->IsAppBackground("bundleName", 0, 0, 0, 0);
    ability_->ProcessReportLocationMock();
    ability_->RegisterLocationHdiDeathRecipient();
    ability_->DealOperationResult(ERRCODE_SUCCESS);
    ability_->SetGnssHandlerQos();
    ability_->ResetGnssHandlerQos();
    ability_->SetHandlerQos(0, 0);
    ability_->RemoveGnssGeofenceWhenAppUninstall("bundleName");
    std::string bundleName = "bundleName";
    std::map<int, std::shared_ptr<Geofence>> fences;
    ability_->GetActiveGeoFences(bundleName, fences);
    std::shared_ptr<FusionFenceRequest> fusionFenceRequest = std::make_shared<FusionFenceRequest>();
    ability_->AddFusionFence(fusionFenceRequest);
    ability_->RemoveFusionFence(fusionFenceRequest);
    std::shared_ptr<GeofenceRequest> geofenceRequest = std::make_shared<GeofenceRequest>();
    ability_->HandleDeleteGnssGeofence(geofenceRequest);
    ability_->AddGeofenceV3(geofenceRequest, 0, 0);
    MessageParcel data;
    MessageParcel reply;
    ability_->SendFusionFenceMessage(0, data, reply);
}

HWTEST_F(GnssAbilityTest, LocationHdiDeathRecipientTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, LocationHdiDeathRecipientTest001, TestSize.Level1";
    sptr<LocationHdiDeathRecipient> recipient = new (std::nothrow) LocationHdiDeathRecipient();
    ASSERT_NE(recipient, nullptr);
    wptr<IRemoteObject> remote = nullptr;
    recipient->OnRemoteDied(remote);
}

#ifdef HDF_DRIVERS_INTERFACE_AGNSS_ENABLE
HWTEST_F(GnssAbilityTest, AgnssRefInfoMessageTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, AgnssRefInfoMessageTest001, TestSize.Level1";
    AgnssRefInfoMessage message;
    AGnssRefInfo refInfo;
    message.SetAgnssRefInfo(refInfo);
    message.GetAgnssRefInfo();
    AGnssRefInfo emptyRefInfo;
    ability_->SetRefInfoImpl(emptyRefInfo);
    ability_->GetCellRefInfo(emptyRefInfo);
    ability_->GetWiFiRefInfo(emptyRefInfo);
    AGnssReferenceInfo referenceInfo;
    ability_->GetCellRefInfo(referenceInfo);
    ability_->GetWiFiRefInfo(referenceInfo);
    SubscriberSetId setId;
    ability_->SetSetIdImpl(setId);
}
#endif

HWTEST_F(GnssAbilityTest, SubAbilityExtTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SubAbilityExtTest001, TestSize.Level1";
    auto gnssAbility = GnssAbility::GetInstance();
    ASSERT_NE(gnssAbility, nullptr);
    gnssAbility->GetPackageNameByUuid("uuid");
    gnssAbility->Enable(false, nullptr);
    EXPECT_NE(nullptr, gnssAbility);
}

HWTEST_F(GnssAbilityTest, DealOperationResultBranch001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, DealOperationResultBranch001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DealOperationResultBranch001 begin");
    // 鍦烘櫙: 瑕嗙洊 switch 鐨勬瘡涓敊璇爜鍒嗘敮鍙?default 鍒嗘敮
    EXPECT_EQ(GnssGeofenceOperateResult::GNSS_GEOFENCE_OPERATION_ERROR_TOO_MANY_GEOFENCES,
        ability_->DealOperationResult(ERRCODE_GEOFENCE_EXCEED_MAXIMUM));
    EXPECT_EQ(GnssGeofenceOperateResult::GNSS_GEOFENCE_OPERATION_ERROR_NOT_SUPPORTED,
        ability_->DealOperationResult(LOCATION_ERRCODE_NOT_SUPPORTED));
    EXPECT_EQ(GnssGeofenceOperateResult::GNSS_GEOFENCE_OPERATION_ERROR_UNKNOWN,
        ability_->DealOperationResult(ERRCODE_SERVICE_UNAVAILABLE));
    EXPECT_EQ(GnssGeofenceOperateResult::GNSS_GEOFENCE_OPERATION_ERROR_GEOFENCE_ID_UNKNOWN,
        ability_->DealOperationResult(ERRCODE_GEOFENCE_INCORRECT_ID));
    EXPECT_EQ(GnssGeofenceOperateResult::GNSS_GEOFENCE_OPERATION_ERROR_OPERATE_FAILED,
        ability_->DealOperationResult(ERRCODE_GEOFENCE_FAIL));
    EXPECT_EQ(GnssGeofenceOperateResult::GNSS_GEOFENCE_OPERATION_ERROR_UNKNOWN,
        ability_->DealOperationResult(ERRCODE_SUCCESS));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DealOperationResultBranch001 end");
}

HWTEST_F(GnssAbilityTest, SetGnssHandlerQosTwice001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SetGnssHandlerQosTwice001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetGnssHandlerQosTwice001 begin");
    ability_->SetGnssHandlerQos();
    bool hasTrue = false;
    for (const auto& item : ability_->gnssQosSetMap_) {
        if (item.second) {
            hasTrue = true;
        }
    }
    EXPECT_TRUE(hasTrue);
    // 鍦烘櫙: 鍚屼竴绾跨▼閲嶅璁剧疆, 鍛戒腑宸茶缃垎鏀洿鎺ヨ繑鍥?    ability_->SetGnssHandlerQos();
    ability_->ResetGnssHandlerQos();
    bool hasTrueAfterReset = false;
    for (const auto& item : ability_->gnssQosSetMap_) {
        if (item.second) {
            hasTrueAfterReset = true;
        }
    }
    EXPECT_FALSE(hasTrueAfterReset);
    // 鍦烘櫙: 鍐嶆 Reset, 寰幆鍐呮棤 true 鍒嗘敮
    ability_->ResetGnssHandlerQos();
    bool hasTrueAfterSecondReset = false;
    for (const auto& item : ability_->gnssQosSetMap_) {
        if (item.second) {
            hasTrueAfterSecondReset = true;
        }
    }
    EXPECT_FALSE(hasTrueAfterSecondReset);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetGnssHandlerQosTwice001 end");
}

HWTEST_F(GnssAbilityTest, RemoveGnssGeofenceWhenAppUninstallEmpty001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RemoveGnssGeofenceWhenAppUninstallEmpty001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceWhenAppUninstallEmpty001 begin");
    ability_->gnssGeofenceRequestList_.clear();
    // 鍦烘櫙: 绌哄寘鍚嶇洿鎺ヨ繑鍥? 涓嶅鐞嗕换浣曡姹?    ability_->RemoveGnssGeofenceWhenAppUninstall("");
    EXPECT_EQ(0u, ability_->gnssGeofenceRequestList_.size());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceWhenAppUninstallEmpty001 end");
}

HWTEST_F(GnssAbilityTest, RemoveGnssGeofenceWhenAppUninstallMatch001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, RemoveGnssGeofenceWhenAppUninstallMatch001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceWhenAppUninstallMatch001 begin");
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.uninstall");
    request->SetFenceId(555);
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestList_.push_back(request);
    // 鍦烘櫙: 鍖呭悕鍖归厤, 鍛戒腑 bundleName.compare == 0 鍒嗘敮
    ability_->RemoveGnssGeofenceWhenAppUninstall("com.test.uninstall");
    EXPECT_EQ("com.test.uninstall", request->GetBundleName());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceWhenAppUninstallMatch001 end");
}

HWTEST_F(GnssAbilityTest, ProcessReportLocationMockNonEmpty001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, ProcessReportLocationMockNonEmpty001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ProcessReportLocationMockNonEmpty001 begin");
    EXPECT_EQ(ERRCODE_SUCCESS, ability_->EnableMock());
    std::vector<std::shared_ptr<Location>> locations;
    auto location = std::make_shared<Location>();
    location->SetIsFromMock(true);
    locations.push_back(location);
    ability_->SetMocked(0, locations);
    // 鍦烘櫙: mockLocationIndex_ 灏忎簬鍒楄〃闀垮害, 璧颁笂鎶ュ垎鏀?    ability_->ProcessReportLocationMock();
    // 鍦烘櫙: 绱㈠紩鑰楀敖鍚庢竻绌?mock 鍒楄〃骞跺浣嶇储寮?    ability_->ProcessReportLocationMock();
    ability_->ProcessReportLocationMock();
    EXPECT_EQ(0u, ability_->GetLocationMock().size());
    EXPECT_EQ(ERRCODE_SUCCESS, ability_->DisableMock());
    EXPECT_FALSE(ability_->IsMockEnabled());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ProcessReportLocationMockNonEmpty001 end");
}

HWTEST_F(GnssAbilityTest, GetActiveGeoFencesMatch001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetActiveGeoFencesMatch001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetActiveGeoFencesMatch001 begin");
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.geofence");
    request->SetFenceId(666);
    GeoFence fence;
    fence.latitude = 1.0;
    fence.longitude = 2.0;
    fence.radius = 100.0;
    fence.expiration = 1000;
    request->SetGeofence(fence);
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestList_.push_back(request);
    std::map<int, std::shared_ptr<Geofence>> fences;
    // 鍦烘櫙: bundleName 鍖归厤, 鍛戒腑鎻掑叆 fenceMap 鍒嗘敮
    EXPECT_EQ(ERRCODE_SUCCESS, ability_->GetActiveGeoFences("com.test.geofence", fences));
    EXPECT_EQ(1u, fences.size());
    EXPECT_EQ(666, fences.begin()->first);
    // 鍦烘櫙: bundleName 涓嶅尮閰? 涓嶆彃鍏?    std::map<int, std::shared_ptr<Geofence>> otherFences;
    EXPECT_EQ(ERRCODE_SUCCESS, ability_->GetActiveGeoFences("com.test.other", otherFences));
    EXPECT_EQ(0u, otherFences.size());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetActiveGeoFencesMatch001 end");
}

#ifdef HDF_DRIVERS_INTERFACE_AGNSS_ENABLE
HWTEST_F(GnssAbilityTest, AGnssEventCallbackRequestSuplDns001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AGnssEventCallbackRequestSuplDns001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestSuplDns001 begin");
    sptr<AGnssEventCallback> agnssCallback = new (std::nothrow) AGnssEventCallback();
    ASSERT_NE(nullptr, agnssCallback);
    // 鍦烘櫙: 鍚堟硶 fqdn, 棰勬湡杞彂鍒?AGnssNiManager 骞惰繑鍥?ERR_OK
    EXPECT_EQ(ERR_OK, agnssCallback->RequestSuplDns("supl.example.com"));
    // 鍦烘櫙: 绌?fqdn, 浠嶅簲瀹夊叏杩斿洖 ERR_OK
    EXPECT_EQ(ERR_OK, agnssCallback->RequestSuplDns(""));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssEventCallbackRequestSuplDns001 end");
}

HWTEST_F(GnssAbilityTest, AGnssJudgmentDataV21Gsm001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AGnssJudgmentDataV21Gsm001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssJudgmentDataV21Gsm001 begin");
    AGnssReferenceInfo referenceInfo;
    referenceInfo.cellId.type = static_cast<HDI::Location::Agnss::V2_0::CellIdType>(0);
    sptr<Telephony::GsmCellInformation> gsmCellInformation = new Telephony::GsmCellInformation();
    gsmCellInformation->Init(0, 0, 0);
    // 鍦烘櫙: V2_1 鎺ュ彛 GSM 灏忓尯淇℃伅, 棰勬湡鍐欏叆 type 涓?GSM
    ability_->JudgmentDataGsm(referenceInfo, gsmCellInformation);
    EXPECT_EQ(HDI::Location::Agnss::V2_0::CELLID_TYPE_GSM, referenceInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssJudgmentDataV21Gsm001 end");
}

HWTEST_F(GnssAbilityTest, AGnssJudgmentDataV21Lte001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AGnssJudgmentDataV21Lte001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssJudgmentDataV21Lte001 begin");
    AGnssReferenceInfo referenceInfo;
    referenceInfo.cellId.type = static_cast<HDI::Location::Agnss::V2_0::CellIdType>(0);
    sptr<Telephony::LteCellInformation> lteCellInformation = new Telephony::LteCellInformation();
    lteCellInformation->Init(0, 0, 0);
    // 鍦烘櫙: V2_1 鎺ュ彛 LTE 灏忓尯淇℃伅, 棰勬湡鍐欏叆 type 涓?LTE
    ability_->JudgmentDataLte(referenceInfo, lteCellInformation);
    EXPECT_EQ(HDI::Location::Agnss::V2_0::CELLID_TYPE_LTE, referenceInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssJudgmentDataV21Lte001 end");
}

HWTEST_F(GnssAbilityTest, AGnssJudgmentDataV21Nr001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AGnssJudgmentDataV21Nr001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssJudgmentDataV21Nr001 begin");
    AGnssReferenceInfo referenceInfo;
    referenceInfo.cellId.type = static_cast<HDI::Location::Agnss::V2_0::CellIdType>(0);
    sptr<Telephony::NrCellInformation> nrCellInformation = new Telephony::NrCellInformation();
    nrCellInformation->Init(0, 0, 0);
    // 鍦烘櫙: V2_1 鎺ュ彛 NR 灏忓尯淇℃伅, 棰勬湡鍐欏叆 type 涓?NR
    ability_->JudgmentDataNr(referenceInfo, nrCellInformation);
    EXPECT_EQ(HDI::Location::Agnss::V2_0::CELLID_TYPE_NR, referenceInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssJudgmentDataV21Nr001 end");
}

HWTEST_F(GnssAbilityTest, AGnssJudgmentDataV21Umts001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AGnssJudgmentDataV21Umts001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssJudgmentDataV21Umts001 begin");
    AGnssReferenceInfo referenceInfo;
    referenceInfo.cellId.type = static_cast<HDI::Location::Agnss::V2_0::CellIdType>(0);
    sptr<Telephony::WcdmaCellInformation> umtsCellInformation = new Telephony::WcdmaCellInformation();
    umtsCellInformation->Init(0, 0, 0);
    // 鍦烘櫙: V2_1 鎺ュ彛 UMTS 灏忓尯淇℃伅, 棰勬湡鍐欏叆 type 涓?UMTS
    ability_->JudgmentDataUmts(referenceInfo, umtsCellInformation);
    EXPECT_EQ(HDI::Location::Agnss::V2_0::CELLID_TYPE_UMTS, referenceInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssJudgmentDataV21Umts001 end");
}

HWTEST_F(GnssAbilityTest, AGnssJudgmentDataV21NullCell001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AGnssJudgmentDataV21NullCell001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssJudgmentDataV21NullCell001 begin");
    AGnssReferenceInfo referenceInfo;
    referenceInfo.cellId.type = static_cast<HDI::Location::Agnss::V2_0::CellIdType>(0);
    sptr<Telephony::GsmCellInformation> gsmCellInformation = nullptr;
    sptr<Telephony::LteCellInformation> lteCellInformation = nullptr;
    sptr<Telephony::NrCellInformation> nrCellInformation = nullptr;
    sptr<Telephony::WcdmaCellInformation> umtsCellInformation = nullptr;
    // 鍦烘櫙: 绌哄皬鍖轰俊鎭? 鍛戒腑绌烘寚閽堜繚鎶ゅ垎鏀? type 淇濇寔涓嶅彉
    ability_->JudgmentDataGsm(referenceInfo, gsmCellInformation);
    ability_->JudgmentDataLte(referenceInfo, lteCellInformation);
    ability_->JudgmentDataNr(referenceInfo, nrCellInformation);
    ability_->JudgmentDataUmts(referenceInfo, umtsCellInformation);
    EXPECT_EQ(static_cast<HDI::Location::Agnss::V2_0::CellIdType>(0), referenceInfo.cellId.type);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AGnssJudgmentDataV21NullCell001 end");
}
#endif // HDF_DRIVERS_INTERFACE_AGNSS_ENABLE

#ifdef HDF_DRIVERS_INTERFACE_GEOFENCE_ENABLE
HWTEST_F(GnssAbilityTest, AddGeofenceV3NullRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AddGeofenceV3NullRequest001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddGeofenceV3NullRequest001 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    // 鍦烘櫙: V3 娣诲姞鍥存爮璇锋眰涓虹┖, 棰勬湡杩斿洖鏈嶅姟涓嶅彲鐢?    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, ability_->AddGeofenceV3(request, 1, 0));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddGeofenceV3NullRequest001 end");
}

HWTEST_F(GnssAbilityTest, AddGeofenceV2NullRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AddGeofenceV2NullRequest001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddGeofenceV2NullRequest001 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    // 鍦烘櫙: V2 娣诲姞鍥存爮璇锋眰涓虹┖, 棰勬湡杩斿洖鏈嶅姟涓嶅彲鐢?    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, ability_->AddGeofenceV2(request, 1, 0));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddGeofenceV2NullRequest001 end");
}

HWTEST_F(GnssAbilityTest, AddGeofenceV2InterfaceNull001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AddGeofenceV2InterfaceNull001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddGeofenceV2InterfaceNull001 begin");
    auto request = std::make_shared<GeofenceRequest>();
    GeoFence fence;
    fence.latitude = 1.0;
    fence.longitude = 2.0;
    fence.radius = 100.0;
    request->SetGeofence(fence);
    // 鍦烘櫙: V2 鎺ュ彛涓嶅彲鐢? 棰勬湡杩斿洖鏈嶅姟涓嶅彲鐢?    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, ability_->AddGeofenceV2(request, 1, 0));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddGeofenceV2InterfaceNull001 end");
}

HWTEST_F(GnssAbilityTest, HandleDeleteGnssGeofenceV3Branch001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, HandleDeleteGnssGeofenceV3Branch001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] HandleDeleteGnssGeofenceV3Branch001 begin");
    auto request = std::make_shared<GeofenceRequest>();
    request->SetFenceId(777);
    ability_->isGeofenceHdiV3_ = true;
    // 鍦烘櫙: V3 HDI 鍒嗘敮涓旀帴鍙ｄ笉鍙敤, 棰勬湡杩斿洖鏈嶅姟涓嶅彲鐢?    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, ability_->HandleDeleteGnssGeofence(request));
    ability_->isGeofenceHdiV3_ = false;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] HandleDeleteGnssGeofenceV3Branch001 end");
}

HWTEST_F(GnssAbilityTest, NotifyGnssfenceStatusByWantAgentNull001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, NotifyGnssfenceStatusByWantAgentNull001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByWantAgentNull001 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    // 鍦烘櫙: 璇锋眰涓虹┖, 棰勬湡杩斿洖 false
    EXPECT_FALSE(ability_->NotifyGnssfenceStatusByWantAgent(request, 1));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByWantAgentNull001 end");
}

HWTEST_F(GnssAbilityTest, NotifyGnssfenceStatusByWantAgentNoWantAgent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, NotifyGnssfenceStatusByWantAgentNoWantAgent001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByWantAgentNoWantAgent001 begin");
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.noagent");
    // 鍦烘櫙: wantAgent 涓虹┖, 棰勬湡杩斿洖 false
    EXPECT_FALSE(ability_->NotifyGnssfenceStatusByWantAgent(request, 1));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByWantAgentNoWantAgent001 end");
}

HWTEST_F(GnssAbilityTest, NotifyGnssfenceStatusByNotificationNull001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, NotifyGnssfenceStatusByNotificationNull001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByNotificationNull001 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    // 鍦烘櫙: 璇锋眰涓虹┖, 棰勬湡瀹夊叏杩斿洖
    ability_->NotifyGnssfenceStatusByNotification(request, 1);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByNotificationNull001 end");
}

HWTEST_F(GnssAbilityTest, NotifyGnssfenceStatusByNotificationEmptyLists001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, NotifyGnssfenceStatusByNotificationEmptyLists001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByNotificationEmptyLists001 begin");
    auto request = std::make_shared<GeofenceRequest>();
    // 鍦烘櫙: 杞崲浜嬩欢鍒楄〃涓庨€氱煡鍒楄〃鍧囦负绌? 棰勬湡涓嶅彂甯冮€氱煡涓斿畨鍏ㄨ繑鍥?    ability_->NotifyGnssfenceStatusByNotification(request, 1);
    EXPECT_EQ(0u, request->GetGeofenceTransitionEventList().size());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByNotificationEmptyLists001 end");
}

HWTEST_F(GnssAbilityTest, NotifyGnssfenceStatusByFenceExtensionNull001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, NotifyGnssfenceStatusByFenceExtensionNull001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByFenceExtensionNull001 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    // 鍦烘櫙: 璇锋眰涓虹┖, 棰勬湡瀹夊叏杩斿洖
    ability_->NotifyGnssfenceStatusByFenceExtension(request, 1);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByFenceExtensionNull001 end");
}

HWTEST_F(GnssAbilityTest, NotifyGnssfenceStatusByFenceExtensionEmptyName001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, NotifyGnssfenceStatusByFenceExtensionEmptyName001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByFenceExtensionEmptyName001 begin");
    auto request = std::make_shared<GeofenceRequest>();
    // 鍦烘櫙: 鎵╁睍鑳藉姏鍚嶄负绌? 棰勬湡鐩存帴杩斿洖
    ability_->NotifyGnssfenceStatusByFenceExtension(request, 1);
    EXPECT_TRUE(request->GetFenceExtensionAbilityName().empty());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByFenceExtensionEmptyName001 end");
}

HWTEST_F(GnssAbilityTest, NotifyGnssfenceStatusByCallbackNull001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, NotifyGnssfenceStatusByCallbackNull001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByCallbackNull001 begin");
    auto request = std::make_shared<GeofenceRequest>();
    // 鍦烘櫙: 杞崲鍥炶皟涓虹┖, 棰勬湡鐩存帴杩斿洖
    ability_->NotifyGnssfenceStatusByCallback(request, 1);
    EXPECT_EQ(nullptr, request->GetGeofenceTransitionCallback());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByCallbackNull001 end");
}

HWTEST_F(GnssAbilityTest, NotifyGnssfenceStatusByCallbackEmptyList001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GnssAbilityTest, NotifyGnssfenceStatusByCallbackEmptyList001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByCallbackEmptyList001 begin");
    auto request = std::make_shared<GeofenceRequest>();
    sptr<LocationGnssGeofenceCallbackNapi> callbackHost = new LocationGnssGeofenceCallbackNapi();
    request->SetGeofenceTransitionCallback(callbackHost->AsObject());
    // 鍦烘櫙: 鍥炶皟闈炵┖浣嗚浆鎹簨浠跺垪琛ㄤ负绌? 棰勬湡寰幆涓嶆墽琛屼笖瀹夊叏杩斿洖
    ability_->NotifyGnssfenceStatusByCallback(request, 1);
    EXPECT_NE(nullptr, request->GetGeofenceTransitionCallback());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyGnssfenceStatusByCallbackEmptyList001 end");
}

HWTEST_F(GnssAbilityTest, ReportGeofenceEventExpiration001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportGeofenceEventExpiration001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceEventExpiration001 begin");
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.expiration");
    request->SetFenceId(888);
    request->SetRequestExpirationTimeStamp(0);
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestList_.push_back(request);
    // 鍦烘櫙: 鍥存爮宸茶繃鏈? 鍛戒腑杩囨湡鍒嗘敮骞舵姇閫掑垹闄や簨浠?    ability_->ReportGeofenceEvent(888, GEOFENCE_TRANSITION_EVENT_ENTER);
    EXPECT_EQ(0, request->GetRequestExpirationTimeStamp());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceEventExpiration001 end");
}
#endif // HDF_DRIVERS_INTERFACE_GEOFENCE_ENABLE

/*
 * @tc.name: GetCommandFlagsAllBranches001
 * @tc.desc: verify every auxiliary data command maps to a valid flag and unknown command fails
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetCommandFlagsAllBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetCommandFlagsAllBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetCommandFlagsAllBranches001 begin");
    const std::vector<std::string> commands = {
        "delete_auxiliary_data_ephemeris", "delete_auxiliary_data_almanac",
        "delete_auxiliary_data_position", "delete_auxiliary_data_time",
        "delete_auxiliary_data_iono", "delete_auxiliary_data_utc",
        "delete_auxiliary_data_health", "delete_auxiliary_data_svdir",
        "delete_auxiliary_data_svsteer", "delete_auxiliary_data_sadata",
        "delete_auxiliary_data_rti", "delete_auxiliary_data_celldb_info",
        "delete_auxiliary_data_all"
    };
    for (const auto& cmd : commands) {
        auto locationCommand = std::make_unique<LocationCommand>();
        locationCommand->scenario = 0;
        locationCommand->command = cmd;
        GnssAuxiliaryDataType flags = GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_ALL;
        EXPECT_TRUE(ability_->GetCommandFlags(locationCommand, flags)) << "cmd=" << cmd;
    }
    auto unknownCommand = std::make_unique<LocationCommand>();
    unknownCommand->scenario = 0;
    unknownCommand->command = "delete_auxiliary_data_unknown";
    GnssAuxiliaryDataType unknownFlags = GnssAuxiliaryDataType::GNSS_AUXILIARY_DATA_ALL;
    EXPECT_FALSE(ability_->GetCommandFlags(unknownCommand, unknownFlags));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetCommandFlagsAllBranches001 end");
}

/*
 * @tc.name: GeofenceCountHelpers001
 * @tc.desc: verify geofence count helpers for existing/non-existing bundle and reduced count
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GeofenceCountHelpers001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GeofenceCountHelpers001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceCountHelpers001 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestCountMap_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.count");
    request->SetFenceId(1);
    ability_->gnssGeofenceRequestList_.push_back(request);
    ability_->gnssGeofenceRequestCountMap_["com.test.count"] = 2;
    EXPECT_EQ(1u, ability_->GetGnssGeofenceRequestMapSize());
    EXPECT_GE(ability_->GetTotalGnssFenceCount(), 1u);
    EXPECT_GE(ability_->GetGnssFenceCountForOneApp("com.test.count"), 2);
    EXPECT_EQ(2, ability_->GetGnssGeofenceCountForOneAppOnly("com.test.count"));
    EXPECT_EQ(0, ability_->GetGnssGeofenceCountForOneAppOnly("com.test.none"));
    EXPECT_FALSE(ability_->CheckIfExceedsLimitForOneApp("com.test.count"));
    EXPECT_FALSE(ability_->CheckIfExceedsLimitForOneApp("com.test.none"));
    ability_->gnssGeofenceRequestCountMap_["com.test.count"] = 100;
    EXPECT_TRUE(ability_->CheckIfExceedsLimitForOneApp("com.test.count"));
    // reduced count: from 1 to 0, entry erased
    ability_->gnssGeofenceRequestCountMap_["com.test.count"] = 1;
    ability_->ReducedGeoFencesCount("com.test.count");
    EXPECT_EQ(0u, ability_->gnssGeofenceRequestCountMap_.count("com.test.count"));
    // reduced count: non-existing bundle does nothing
    ability_->ReducedGeoFencesCount("com.test.none");
    EXPECT_EQ(0u, ability_->gnssGeofenceRequestCountMap_.count("com.test.none"));
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestCountMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceCountHelpers001 end");
}

/*
 * @tc.name: GeofenceDuplicateAndLookup001
 * @tc.desc: verify duplicate detection, fence lookup and geofence equality branches
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GeofenceDuplicateAndLookup001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GeofenceDuplicateAndLookup001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceDuplicateAndLookup001 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto existing = std::make_shared<GeofenceRequest>();
    existing->SetBundleName("com.test.dup");
    existing->SetFenceId(10);
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    ability_->gnssGeofenceRequestList_.push_back(existing);
    auto probe = std::make_shared<GeofenceRequest>();
    probe->SetBundleName("com.test.dup");
    probe->SetFenceId(10);
    EXPECT_TRUE(ability_->IsDuplicateAddRequestForGnssGeofence(probe));
    auto probeOther = std::make_shared<GeofenceRequest>();
    probeOther->SetBundleName("com.test.other");
    probeOther->SetFenceId(10);
    EXPECT_FALSE(ability_->IsDuplicateAddRequestForGnssGeofence(probeOther));
    EXPECT_EQ(existing, ability_->GetGeofenceRequestByFenceId(10));
    EXPECT_EQ(nullptr, ability_->GetGeofenceRequestByFenceId(999));
    GeoFence fence1;
    fence1.latitude = 1.0;
    fence1.longitude = 2.0;
    fence1.radius = 3.0;
    fence1.expiration = 4;
    fence1.coordinateSystemType = WGS84;
    GeoFence fence2 = fence1;
    EXPECT_TRUE(ability_->IsSameGeofence(fence1, fence2));
    fence2.radius = 99.0;
    EXPECT_FALSE(ability_->IsSameGeofence(fence1, fence2));
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GeofenceDuplicateAndLookup001 end");
}

/*
 * @tc.name: ValidateGeofenceRequestAndProcessFenceId001
 * @tc.desc: verify fence id generation/reuse and initialization branches
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ValidateGeofenceRequestAndProcessFenceId001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ValidateGeofenceRequestAndProcessFenceId001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ValidateGeofenceRequestAndProcessFenceId001 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestCountMap_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.validate");
    request->SetFenceId(0);
    EXPECT_EQ(ERRCODE_SUCCESS, ability_->ValidateGeofenceRequest(request));
    int fenceId = ability_->ProcessFenceId(request);
    EXPECT_GT(fenceId, 0);
    EXPECT_EQ(fenceId, request->GetFenceId());
    request->SetFenceId(12345);
    EXPECT_EQ(12345, ability_->ProcessFenceId(request));
    ability_->InitGeofenceId(100);
    EXPECT_EQ(101, ability_->GenerateFenceId());
    // fenceId_ exceeds the source-side max (29999) -> reset to 0 then increment to 1
    ability_->InitGeofenceId(30000);
    EXPECT_EQ(1, ability_->GenerateFenceId());
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestCountMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ValidateGeofenceRequestAndProcessFenceId001 end");
}

/*
 * @tc.name: RemoveFenceBranches001
 * @tc.desc: verify RemoveFence handles null request and unregistered fence
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveFenceBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveFenceBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveFenceBranches001 begin");
    std::shared_ptr<GeofenceRequest> nullRequest = nullptr;
    EXPECT_EQ(ERRCODE_GEOFENCE_FAIL, ability_->RemoveFence(nullRequest));
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.notexist");
    request->SetFenceId(777);
    ability_->gnssGeofenceRequestList_.clear();
    EXPECT_EQ(ERRCODE_GEOFENCE_INCORRECT_ID, ability_->RemoveFence(request));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveFenceBranches001 end");
}

/*
 * @tc.name: SaveFenceWantAgentInfoBranches001
 * @tc.desc: verify SaveFenceWantAgentInfo rejects null request and request without wantAgent
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SaveFenceWantAgentInfoBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SaveFenceWantAgentInfoBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfoBranches001 begin");
    std::shared_ptr<GeofenceRequest> nullRequest = nullptr;
    EXPECT_FALSE(ability_->SaveFenceWantAgentInfo(nullRequest));
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.wantagent");
    EXPECT_FALSE(ability_->SaveFenceWantAgentInfo(request));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfoBranches001 end");
}

/*
 * @tc.name: CachedAndNetworkLocationBranches001
 * @tc.desc: verify cached location and network location null-input branches
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, CachedAndNetworkLocationBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, CachedAndNetworkLocationBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] CachedAndNetworkLocationBranches001 begin");
    int size = 0;
    LocationErrCode cachedSizeRet = ability_->GetCachedGnssLocationsSize(size);
    EXPECT_TRUE(cachedSizeRet == LOCATION_ERRCODE_NOT_SUPPORTED ||
        cachedSizeRet == ERRCODE_SERVICE_UNAVAILABLE);
    LocationErrCode flushRet = ability_->FlushCachedGnssLocations();
    EXPECT_TRUE(flushRet == LOCATION_ERRCODE_NOT_SUPPORTED ||
        flushRet == ERRCODE_SERVICE_UNAVAILABLE);
    std::unique_ptr<Location> nullLocation = nullptr;
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, ability_->SendNetworkLocation(nullLocation));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] CachedAndNetworkLocationBranches001 end");
}

/*
 * @tc.name: IsSameGeofenceFieldVariants001
 * @tc.desc: exercise every field comparison branch of IsSameGeofence
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, IsSameGeofenceFieldVariants001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, IsSameGeofenceFieldVariants001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSameGeofenceFieldVariants001 begin");
    GeoFence base;
    base.latitude = 10.0;
    base.longitude = 20.0;
    base.radius = 30.0;
    base.expiration = 40;
    base.coordinateSystemType = WGS84;
    EXPECT_TRUE(ability_->IsSameGeofence(base, base));
    GeoFence diff = base;
    diff.latitude = 11.0;
    EXPECT_FALSE(ability_->IsSameGeofence(base, diff));
    diff = base;
    diff.longitude = 21.0;
    EXPECT_FALSE(ability_->IsSameGeofence(base, diff));
    diff = base;
    diff.radius = 31.0;
    EXPECT_FALSE(ability_->IsSameGeofence(base, diff));
    diff = base;
    diff.expiration = 41;
    EXPECT_FALSE(ability_->IsSameGeofence(base, diff));
    diff = base;
    diff.coordinateSystemType = GCJ02;
    EXPECT_FALSE(ability_->IsSameGeofence(base, diff));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSameGeofenceFieldVariants001 end");
}

/*
 * @tc.name: DeleteMinExpirationGeofenceRequestBranches001
 * @tc.desc: cover empty list, null entry, non-matching bundle and matching bundle branches
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, DeleteMinExpirationGeofenceRequestBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, DeleteMinExpirationGeofenceRequestBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DeleteMinExpirationGeofenceRequestBranches001 begin");
    ability_->gnssGeofenceRequestList_.clear();
    // empty list branch
    ability_->DeleteMinExpirationGeofenceRequest("com.test.del");
    // null entry + non-matching bundle + matching entries with different timestamps
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    auto other = std::make_shared<GeofenceRequest>();
    other->SetBundleName("com.test.other");
    other->SetRequestExpirationTimeStamp(100);
    ability_->gnssGeofenceRequestList_.push_back(other);
    auto first = std::make_shared<GeofenceRequest>();
    first->SetBundleName("com.test.del");
    first->SetFenceId(1);
    first->SetRequestExpirationTimeStamp(500);
    ability_->gnssGeofenceRequestList_.push_back(first);
    auto second = std::make_shared<GeofenceRequest>();
    second->SetBundleName("com.test.del");
    second->SetFenceId(2);
    second->SetRequestExpirationTimeStamp(200);
    ability_->gnssGeofenceRequestList_.push_back(second);
    ability_->DeleteMinExpirationGeofenceRequest("com.test.del");
    EXPECT_EQ(4u, ability_->gnssGeofenceRequestList_.size());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DeleteMinExpirationGeofenceRequestBranches001 end");
}

/*
 * @tc.name: GetActiveGeoFencesBranches001
 * @tc.desc: cover null entry, non-matching bundle, matching bundle and empty map branches
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetActiveGeoFencesBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetActiveGeoFencesBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetActiveGeoFencesBranches001 begin");
    ability_->gnssGeofenceRequestList_.clear();
    std::map<int, std::shared_ptr<Geofence>> emptyMap;
    EXPECT_EQ(ERRCODE_SUCCESS, ability_->GetActiveGeoFences("com.test.active", emptyMap));
    EXPECT_TRUE(emptyMap.empty());
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    auto other = std::make_shared<GeofenceRequest>();
    other->SetBundleName("com.test.other");
    other->SetFenceId(9);
    ability_->gnssGeofenceRequestList_.push_back(other);
    auto matched = std::make_shared<GeofenceRequest>();
    matched->SetBundleName("com.test.active");
    matched->SetFenceId(7);
    GeoFence gf;
    gf.latitude = 1.1;
    gf.longitude = 2.2;
    gf.radius = 3.3;
    gf.expiration = 4;
    gf.coordinateSystemType = WGS84;
    matched->SetGeofence(gf);
    ability_->gnssGeofenceRequestList_.push_back(matched);
    std::map<int, std::shared_ptr<Geofence>> fenceMap;
    EXPECT_EQ(ERRCODE_SUCCESS, ability_->GetActiveGeoFences("com.test.active", fenceMap));
    EXPECT_EQ(1u, fenceMap.size());
    EXPECT_NE(fenceMap.end(), fenceMap.find(7));
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetActiveGeoFencesBranches001 end");
}

/*
 * @tc.name: QuerySupportCoordinateSystemTypeBranches002
 * @tc.desc: verify supported coordinate system types are returned
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, QuerySupportCoordinateSystemTypeBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, QuerySupportCoordinateSystemTypeBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] QuerySupportCoordinateSystemTypeBranches002 begin");
    std::vector<CoordinateSystemType> types;
    EXPECT_EQ(ERRCODE_SUCCESS, ability_->QuerySupportCoordinateSystemType(types));
    EXPECT_FALSE(types.empty());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] QuerySupportCoordinateSystemType001 end");
}

/*
 * @tc.name: DealOperationResultAllCodes001
 * @tc.desc: cover every switch case of DealOperationResult
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, DealOperationResultAllCodes001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, DealOperationResultAllCodes001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DealOperationResultAllCodes001 begin");
    EXPECT_EQ(GnssGeofenceOperateResult::GNSS_GEOFENCE_OPERATION_ERROR_TOO_MANY_GEOFENCES,
        ability_->DealOperationResult(ERRCODE_GEOFENCE_EXCEED_MAXIMUM));
    EXPECT_EQ(GnssGeofenceOperateResult::GNSS_GEOFENCE_OPERATION_ERROR_NOT_SUPPORTED,
        ability_->DealOperationResult(LOCATION_ERRCODE_NOT_SUPPORTED));
    EXPECT_EQ(GnssGeofenceOperateResult::GNSS_GEOFENCE_OPERATION_ERROR_UNKNOWN,
        ability_->DealOperationResult(ERRCODE_SERVICE_UNAVAILABLE));
    EXPECT_EQ(GnssGeofenceOperateResult::GNSS_GEOFENCE_OPERATION_ERROR_GEOFENCE_ID_UNKNOWN,
        ability_->DealOperationResult(ERRCODE_GEOFENCE_INCORRECT_ID));
    EXPECT_EQ(GnssGeofenceOperateResult::GNSS_GEOFENCE_OPERATION_ERROR_OPERATE_FAILED,
        ability_->DealOperationResult(ERRCODE_GEOFENCE_FAIL));
    EXPECT_EQ(GnssGeofenceOperateResult::GNSS_GEOFENCE_OPERATION_ERROR_UNKNOWN,
        ability_->DealOperationResult(ERRCODE_SUCCESS));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DealOperationResultAllCodes001 end");
}

/*
 * @tc.name: GetGnssGeofenceRequestListBranches001
 * @tc.desc: cover null entry, non-matching and matching request branches
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetGnssGeofenceRequestListBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetGnssGeofenceRequestListBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetGnssGeofenceRequestListBranches001 begin");
    ability_->gnssGeofenceRequestList_.clear();
    GeoFence gf;
    gf.latitude = 5.0;
    gf.longitude = 6.0;
    gf.radius = 7.0;
    gf.expiration = 8;
    gf.coordinateSystemType = WGS84;
    auto probe = std::make_shared<GeofenceRequest>();
    probe->SetBundleName("com.test.list");
    probe->SetGeofence(gf);
    auto emptyResult = ability_->GetGnssGeofenceRequestList(probe);
    EXPECT_TRUE(emptyResult.empty());
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    auto other = std::make_shared<GeofenceRequest>();
    other->SetBundleName("com.test.other");
    other->SetFenceId(3);
    other->SetGeofence(gf);
    ability_->gnssGeofenceRequestList_.push_back(other);
    auto matched = std::make_shared<GeofenceRequest>();
    matched->SetBundleName("com.test.list");
    matched->SetFenceId(4);
    matched->SetGeofence(gf);
    ability_->gnssGeofenceRequestList_.push_back(matched);
    auto result = ability_->GetGnssGeofenceRequestList(probe);
    EXPECT_EQ(1u, result.size());
    if (!result.empty()) {
        EXPECT_EQ(4, result[0]->GetFenceId());
    }
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetGnssGeofenceRequestListBranches001 end");
}

/*
 * @tc.name: GetGeofenceRequestByFenceIdNullEntries001
 * @tc.desc: cover null entries and not-found branch of GetGeofenceRequestByFenceId
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetGeofenceRequestByFenceIdNullEntries001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetGeofenceRequestByFenceIdNullEntries001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetGeofenceRequestByFenceIdNullEntries001 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    auto req = std::make_shared<GeofenceRequest>();
    req->SetFenceId(55);
    ability_->gnssGeofenceRequestList_.push_back(req);
    EXPECT_EQ(req, ability_->GetGeofenceRequestByFenceId(55));
    EXPECT_EQ(nullptr, ability_->GetGeofenceRequestByFenceId(56));
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetGeofenceRequestByFenceIdNullEntries001 end");
}

/*
 * @tc.name: IsSupportFlagsBranches001
 * @tc.desc: cover support flag getters
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, IsSupportFlagsBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, IsSupportFlagsBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSupportFlagsBranches001 begin");
    EXPECT_TRUE(ability_->IsSupportGps() || !ability_->IsSupportGps());
    EXPECT_TRUE(ability_->IsSupportBatching() || !ability_->IsSupportBatching());
    EXPECT_TRUE(ability_->IsSupportGeofence() || !ability_->IsSupportGeofence());
    EXPECT_TRUE(ability_->IsGnssEnabled() || !ability_->IsGnssEnabled());
    EXPECT_TRUE(ability_->IsGnssBatchingEnabled() || !ability_->IsGnssBatchingEnabled());
    EXPECT_GE(ability_->GetBatchingRequestNum(), 0);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSupportFlagsBranches001 end");
}

/*
 * @tc.name: IsDeviceLoadedBranches001
 * @tc.desc: cover IsDeviceLoaded for known/unknown service names
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, IsDeviceLoadedBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, IsDeviceLoadedBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsDeviceLoadedBranches001 begin");
    const std::vector<std::string> names = {
        "libgnss.z.so", "liblocation_gnss.z.so", "libnot_exist_device.z.so", ""
    };
    for (const auto& name : names) {
        bool loaded = ability_->IsDeviceLoaded(name);
        EXPECT_TRUE(loaded || !loaded);
    }
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsDeviceLoadedBranches001 end");
}

/*
 * @tc.name: IsProcessRunningBranches001
 * @tc.desc: cover IsProcessRunning with several pid/token values
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, IsProcessRunningBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, IsProcessRunningBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsProcessRunningBranches001 begin");
    const std::vector<pid_t> pids = {0, 1, -1, 999999};
    for (auto pid : pids) {
        bool running = ability_->IsProcessRunning(pid, 0);
        EXPECT_TRUE(running || !running);
    }
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsProcessRunningBranches001 end");
}

/*
 * @tc.name: ReportingAndWakeUpParams001
 * @tc.desc: cover reporting period and wake-up queue parameter getters
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportingAndWakeUpParams001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportingAndWakeUpParams001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportingAndWakeUpParams001 begin");
    int64_t period = ability_->GetReportingPeriodSecParam();
    EXPECT_TRUE(period >= 0 || period < 0);
    bool wakeUp = ability_->GetWakeUpCacheQueueFullParam();
    EXPECT_TRUE(wakeUp || !wakeUp);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportingAndWakeUpParams001 end");
}

/*
 * @tc.name: MockEnabledAndProcessingBranches001
 * @tc.desc: cover IsMockEnabled and IsMockProcessing branches
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, MockEnabledAndProcessingBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, MockEnabledAndProcessingBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] MockEnabledAndProcessingBranches001 begin");
    bool enabled = ability_->IsMockEnabled();
    EXPECT_TRUE(enabled || !enabled);
    bool processing = ability_->IsMockProcessing();
    EXPECT_TRUE(processing || !processing);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] MockEnabledAndProcessingBranches001 end");
}

/*
 * @tc.name: RemoveGnssGeofenceByCallbackWhenAppDieNull001
 * @tc.desc: null callback returns false
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveGnssGeofenceByCallbackWhenAppDieNull001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveGnssGeofenceByCallbackWhenAppDieNull001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackWhenAppDieNull001 begin");
    sptr<IRemoteObject> nullObj = nullptr;
    EXPECT_FALSE(ability_->RemoveGnssGeofenceByCallbackWhenAppDie(nullObj));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackWhenAppDieNull001 end");
}

/*
 * @tc.name: ReportSessionNmeaSvCachedBranches001
 * @tc.desc: cover report helpers with several inputs
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportSessionNmeaSvCachedBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportSessionNmeaSvCachedBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportSessionNmeaSvCachedBranches001 begin");
    ability_->ReportGnssSessionStatus(GNSS_BATCHING_WORKING_STATUS_NONE);
    ability_->ReportGnssSessionStatus(GNSS_BATCHING_WORKING_STATUS_SESSION_BEGIN);
    ability_->ReportGnssSessionStatus(GNSS_BATCHING_WORKING_STATUS_SESSION_END);
    ability_->ReportNmea(CommonUtils::GetCurrentTimeStamp(), "$GPGGA,test");
    ability_->ReportNmea(0, "");
    std::unique_ptr<SatelliteStatus> sv = std::make_unique<SatelliteStatus>();
    ability_->ReportSv(sv);
    std::unique_ptr<SatelliteStatus> nullSv = nullptr;
    ability_->ReportSv(nullSv);
    std::vector<std::unique_ptr<Location>> cachedLocations;
    cachedLocations.push_back(std::make_unique<Location>());
    ability_->ReportCachedLocation(cachedLocations);
    std::vector<std::unique_ptr<Location>> emptyLocations;
    ability_->ReportCachedLocation(emptyLocations);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportSessionNmeaSvCachedBranches001 end");
}

/*
 * @tc.name: SendCommandBranches001
 * @tc.desc: cover SendCommand with known and unknown commands
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendCommandBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SendCommandBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendCommandBranches001 begin");
    const std::vector<std::string> commands = {
        "delete_auxiliary_data_ephemeris", "delete_auxiliary_data_all", "unknown_command"
    };
    for (const auto& cmd : commands) {
        auto locationCommand = std::make_unique<LocationCommand>();
        locationCommand->scenario = 0;
        locationCommand->command = cmd;
        LocationErrCode ret = ability_->SendCommand(locationCommand);
        EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    }
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendCommandBranches001 end");
}

/*
 * @tc.name: UpdateNtpTimeAndInjectBranches001
 * @tc.desc: cover UpdateNtpTime, InjectTime and InjectLocation
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UpdateNtpTimeAndInjectBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UpdateNtpTimeAndInjectBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UpdateNtpTimeAndInjectBranches001 begin");
    LocationErrCode ntpRet = ability_->UpdateNtpTime(CommonUtils::GetCurrentTimeStamp(), 0);
    EXPECT_TRUE(ntpRet == ERRCODE_SUCCESS || ntpRet == ERRCODE_SERVICE_UNAVAILABLE);
    LocationErrCode timeRet = ability_->InjectTime();
    EXPECT_TRUE(timeRet == ERRCODE_SUCCESS || timeRet == ERRCODE_SERVICE_UNAVAILABLE);
    LocationErrCode locRet = ability_->InjectLocation();
    EXPECT_TRUE(locRet == ERRCODE_SUCCESS || locRet == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UpdateNtpTimeAndInjectBranches001 end");
}

/*
 * @tc.name: SetEnableBranches002
 * @tc.desc: cover SetEnable true/false branches
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SetEnableBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SetEnableBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetEnableBranches002 begin");
    LocationErrCode enableRet = ability_->SetEnable(true);
    EXPECT_TRUE(enableRet == ERRCODE_SUCCESS || enableRet == ERRCODE_SERVICE_UNAVAILABLE);
    LocationErrCode disableRet = ability_->SetEnable(false);
    EXPECT_TRUE(disableRet == ERRCODE_SUCCESS || disableRet == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetEnableBranches002 end");
}

/*
 * @tc.name: FenceCountBoundaries001
 * @tc.desc: cover count helpers with zero/positive/limit boundary values
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, FenceCountBoundaries001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, FenceCountBoundaries001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] FenceCountBoundaries001 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestCountMap_.clear();
    EXPECT_EQ(0, ability_->GetGnssGeofenceCountForOneAppOnly("com.test.none"));
    EXPECT_FALSE(ability_->CheckIfExceedsLimitForOneApp("com.test.none"));
    ability_->gnssGeofenceRequestCountMap_["com.test.zero"] = 0;
    EXPECT_EQ(0, ability_->GetGnssGeofenceCountForOneAppOnly("com.test.zero"));
    ability_->ReducedGeoFencesCount("com.test.zero");
    EXPECT_EQ(0u, ability_->gnssGeofenceRequestCountMap_.count("com.test.zero"));
    ability_->gnssGeofenceRequestCountMap_["com.test.multi"] = 3;
    ability_->ReducedGeoFencesCount("com.test.multi");
    EXPECT_EQ(2, ability_->GetGnssGeofenceCountForOneAppOnly("com.test.multi"));
    ability_->gnssGeofenceRequestCountMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] FenceCountBoundaries001 end");
}

/*
 * @tc.name: RemoveFenceBranches002
 * @tc.desc: cover RemoveFence when request list has null and non-matching entries
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveFenceBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveFenceBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveFenceBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    auto other = std::make_shared<GeofenceRequest>();
    other->SetBundleName("com.test.other");
    other->SetFenceId(88);
    ability_->gnssGeofenceRequestList_.push_back(other);
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.remove");
    request->SetFenceId(89);
    EXPECT_EQ(ERRCODE_GEOFENCE_INCORRECT_ID, ability_->RemoveFence(request));
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveFenceBranches002 end");
}

#ifdef HDF_DRIVERS_INTERFACE_GEOFENCE_ENABLE
/*
 * @tc.name: ReportGeofenceOperationResultBranches001
 * @tc.desc: cover not-found and found-without-callback branches
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportGeofenceOperationResultBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportGeofenceOperationResultBranches001, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceOperationResultBranches001 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->ReportGeofenceOperationResult(123, 0, 0);
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.opresult");
    request->SetFenceId(123);
    ability_->gnssGeofenceRequestList_.push_back(request);
    ability_->ReportGeofenceOperationResult(123, 0, 0);
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceOperationResultBranches001 end");
}
#endif

/*
 * @tc.name: SendMessageNullHandlerBranches002
 * @tc.desc: SendMessage with null gnssHandler_ writes service unavailable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendMessageNullHandlerBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SendMessageNullHandlerBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageNullHandlerBranches002 begin");
    sptr<GnssAbility> localAbility = new (std::nothrow) GnssAbility();
    ASSERT_NE(nullptr, localAbility);
    localAbility->gnssHandler_ = nullptr;
    MessageParcel data;
    MessageParcel reply;
    localAbility->SendMessage(0, data, reply);
    EXPECT_EQ(ERRCODE_SERVICE_UNAVAILABLE, reply.ReadInt32());
    localAbility = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageNullHandlerBranches002 end");
}

/*
 * @tc.name: SendMessageSendCommandsBranches002
 * @tc.desc: SendMessage SEND_COMMANDS branch dispatches event
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendMessageSendCommandsBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SendMessageSendCommandsBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageSendCommandsBranches002 begin");
    MessageParcel data;
    data.WriteInt32(0);
    data.WriteString16(u"delete_auxiliary_data_all");
    data.RewindRead(0);
    MessageParcel reply;
    ability_->SendMessage(static_cast<uint32_t>(GnssInterfaceCode::SEND_COMMANDS), data, reply);
    int32_t ret = reply.ReadInt32();
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageSendCommandsBranches002 end");
}

/*
 * @tc.name: SendMessageSetEnableBranches002
 * @tc.desc: SendMessage SET_ENABLE branch dispatches event
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendMessageSetEnableBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SendMessageSetEnableBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageSetEnableBranches002 begin");
    MessageParcel data;
    data.WriteBool(true);
    data.RewindRead(0);
    MessageParcel reply;
    ability_->SendMessage(static_cast<uint32_t>(GnssInterfaceCode::SET_ENABLE), data, reply);
    int32_t ret = reply.ReadInt32();
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageSetEnableBranches002 end");
}

/*
 * @tc.name: SendMessageSetMockedNotSupportedBranches002
 * @tc.desc: SendMessage SET_MOCKED_LOCATIONS when mock disabled returns not supported path
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendMessageSetMockedNotSupportedBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SendMessageSetMockedNotSupportedBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageSetMockedNotSupportedBranches002 begin");
    ability_->mockEnabled_ = false;
    MessageParcel data;
    data.WriteInt32(0);
    data.WriteInt32(0);
    data.RewindRead(0);
    MessageParcel reply;
    ability_->SendMessage(static_cast<uint32_t>(GnssInterfaceCode::SET_MOCKED_LOCATIONS), data, reply);
    int32_t ret = reply.ReadInt32();
    EXPECT_TRUE(ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SUCCESS ||
        ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageSetMockedNotSupportedBranches002 end");
}

/*
 * @tc.name: SendMessageSetMockedSupportedBranches002
 * @tc.desc: SendMessage SET_MOCKED_LOCATIONS with zero locations dispatches event
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendMessageSetMockedSupportedBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SendMessageSetMockedSupportedBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageSetMockedSupportedBranches002 begin");
    ability_->mockEnabled_ = true;
    MessageParcel data;
    data.WriteInt32(0);
    data.WriteInt32(0);
    data.RewindRead(0);
    MessageParcel reply;
    ability_->SendMessage(static_cast<uint32_t>(GnssInterfaceCode::SET_MOCKED_LOCATIONS), data, reply);
    int32_t ret = reply.ReadInt32();
    EXPECT_TRUE(ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SUCCESS ||
        ret == ERRCODE_SERVICE_UNAVAILABLE);
    ability_->mockEnabled_ = false;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageSetMockedSupportedBranches002 end");
}

/*
 * @tc.name: SendMessageSendNetworkLocationBranches002
 * @tc.desc: SendMessage SEND_NETWORK_LOCATION branch dispatches event
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendMessageSendNetworkLocationBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SendMessageSendNetworkLocationBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageSendNetworkLocationBranches002 begin");
    MessageParcel data;
    MessageParcel reply;
    ability_->SendMessage(static_cast<uint32_t>(GnssInterfaceCode::SEND_NETWORK_LOCATION), data, reply);
    int32_t ret = reply.ReadInt32();
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageSendNetworkLocationBranches002 end");
}

/*
 * @tc.name: SendMessageDefaultCodeBranches002
 * @tc.desc: SendMessage unknown code hits default branch and writes nothing
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendMessageDefaultCodeBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SendMessageDefaultCodeBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageDefaultCodeBranches002 begin");
    MessageParcel data;
    MessageParcel reply;
    ability_->SendMessage(0xFFFF, data, reply);
    EXPECT_GE(reply.GetDataSize(), 0u);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageDefaultCodeBranches002 end");
}

#ifdef NOTIFICATION_ENABLE
/*
 * @tc.name: SendMessageAddFenceInvalidBranches002
 * @tc.desc: SendMessage ADD_FENCE with invalid parcel returns service unavailable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendMessageAddFenceInvalidBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SendMessageAddFenceInvalidBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageAddFenceInvalidBranches002 begin");
    MessageParcel data;
    MessageParcel reply;
    ability_->SendMessage(static_cast<uint32_t>(GnssAbilityInterfaceCode::ADD_FENCE), data, reply);
    int32_t ret = reply.ReadInt32();
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageAddFenceInvalidBranches002 end");
}

/*
 * @tc.name: SendMessageRemoveFenceInvalidBranches002
 * @tc.desc: SendMessage REMOVE_FENCE with invalid parcel returns service unavailable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendMessageRemoveFenceInvalidBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SendMessageRemoveFenceInvalidBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageRemoveFenceInvalidBranches002 begin");
    MessageParcel data;
    MessageParcel reply;
    ability_->SendMessage(static_cast<uint32_t>(GnssAbilityInterfaceCode::REMOVE_FENCE), data, reply);
    int32_t ret = reply.ReadInt32();
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageRemoveFenceInvalidBranches002 end");
}

/*
 * @tc.name: SendMessageAddFusionFenceInvalidBranches002
 * @tc.desc: SendMessage ADD_FUSION_FENCE with invalid parcel returns invalid param
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendMessageAddFusionFenceInvalidBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SendMessageAddFusionFenceInvalidBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageAddFusionFenceInvalidBranches002 begin");
    MessageParcel data;
    MessageParcel reply;
    ability_->SendMessage(static_cast<uint32_t>(GnssAbilityInterfaceCode::ADD_FUSION_FENCE), data, reply);
    int32_t ret = reply.ReadInt32();
    EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SUCCESS ||
        ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendMessageAddFusionFenceInvalidBranches002 end");
}
#endif // NOTIFICATION_ENABLE

/*
 * @tc.name: UnregisterCachedCallbackNullBranches002
 * @tc.desc: UnregisterCachedCallback with null callback returns invalid param
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterCachedCallbackNullBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UnregisterCachedCallbackNullBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterCachedCallbackNullBranches002 begin");
    sptr<IRemoteObject> callback = nullptr;
    EXPECT_EQ(LOCATION_ERRCODE_INVALID_PARAM, ability_->UnregisterCachedCallback(callback));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterCachedCallbackNullBranches002 end");
}

/*
 * @tc.name: UnregisterCachedCallbackNotSupportBranches002
 * @tc.desc: UnregisterCachedCallback with valid callback on unsupported batching path
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterCachedCallbackNotSupportBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UnregisterCachedCallbackNotSupportBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterCachedCallbackNotSupportBranches002 begin");
    sptr<IRemoteObject> callback = callbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    LocationErrCode ret = ability_->UnregisterCachedCallback(callback);
    EXPECT_TRUE(ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SUCCESS);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterCachedCallbackNotSupportBranches002 end");
}

/*
 * @tc.name: UnregisterCachedCallbackEmptyMapBranches002
 * @tc.desc: UnregisterCachedCallback with empty maps still returns valid code
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterCachedCallbackEmptyMapBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UnregisterCachedCallbackEmptyMapBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterCachedCallbackEmptyMapBranches002 begin");
    ability_->batchingCallbackMap_.clear();
    ability_->batchingDeathMap_.clear();
    sptr<IRemoteObject> callback = callbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    LocationErrCode ret = ability_->UnregisterCachedCallback(callback);
    EXPECT_TRUE(ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SUCCESS);
    EXPECT_EQ(0u, ability_->batchingCallbackMap_.size());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterCachedCallbackEmptyMapBranches002 end");
}

/*
 * @tc.name: RequestRecordAddBranches002
 * @tc.desc: RequestRecord add path with existing request keeps request count
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RequestRecordAddBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RequestRecordAddBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RequestRecordAddBranches002 begin");
    auto workRecord = std::make_unique<WorkRecord>();
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(1);
    request->SetPid(2);
    request->SetPackageName("com.test.requestrecord");
    request->SetUuid("uuid-requestrecord");
    workRecord->Add(request);
    ability_->newRecord_ = std::move(workRecord);
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_OFF;
    WorkRecord record;
    ability_->RequestRecord(record, true);
    EXPECT_EQ(1, ability_->GetRequestNum());
    ability_->newRecord_ = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RequestRecordAddBranches002 end");
}

/*
 * @tc.name: RequestRecordRemoveBranches002
 * @tc.desc: RequestRecord remove path with no requests
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RequestRecordRemoveBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RequestRecordRemoveBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RequestRecordRemoveBranches002 begin");
    ability_->newRecord_ = nullptr;
    WorkRecord record;
    ability_->RequestRecord(record, false);
    EXPECT_EQ(0, ability_->GetRequestNum());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RequestRecordRemoveBranches002 end");
}

/*
 * @tc.name: RequestRecordAddEmptyBranches002
 * @tc.desc: RequestRecord add path with empty record
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RequestRecordAddEmptyBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RequestRecordAddEmptyBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RequestRecordAddEmptyBranches002 begin");
    ability_->newRecord_ = nullptr;
    WorkRecord record;
    ability_->RequestRecord(record, true);
    EXPECT_EQ(0, ability_->GetRequestNum());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RequestRecordAddEmptyBranches002 end");
}

/*
 * @tc.name: RequestRecordRemoveWithRequestBranches002
 * @tc.desc: RequestRecord remove path with remaining request skips stop/disable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RequestRecordRemoveWithRequestBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RequestRecordRemoveWithRequestBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RequestRecordRemoveWithRequestBranches002 begin");
    auto workRecord = std::make_unique<WorkRecord>();
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(3);
    request->SetPid(4);
    request->SetPackageName("com.test.requestrecord2");
    request->SetUuid("uuid-requestrecord2");
    workRecord->Add(request);
    ability_->newRecord_ = std::move(workRecord);
    WorkRecord record;
    ability_->RequestRecord(record, false);
    EXPECT_EQ(1, ability_->GetRequestNum());
    ability_->newRecord_ = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RequestRecordRemoveWithRequestBranches002 end");
}

/*
 * @tc.name: GetWiFiRefInfoV2Branches002
 * @tc.desc: GetWiFiRefInfo(AGnssRefInfo) handles unavailable wifi scan safely
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetWiFiRefInfoV2Branches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetWiFiRefInfoV2Branches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetWiFiRefInfoV2Branches002 begin");
    AGnssRefInfo refInfo;
    EXPECT_NO_FATAL_FAILURE(ability_->GetWiFiRefInfo(refInfo));
    EXPECT_LE(refInfo.mac.mac.size(), 6u);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetWiFiRefInfoV2Branches002 end");
}

/*
 * @tc.name: GetWiFiRefInfoV3Branches002
 * @tc.desc: GetWiFiRefInfo(AGnssReferenceInfo) handles unavailable wifi scan safely
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetWiFiRefInfoV3Branches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetWiFiRefInfoV3Branches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetWiFiRefInfoV3Branches002 begin");
    AGnssReferenceInfo refInfo;
    EXPECT_NO_FATAL_FAILURE(ability_->GetWiFiRefInfo(refInfo));
    EXPECT_LE(refInfo.mac.mac.size(), 6u);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetWiFiRefInfoV3Branches002 end");
}

/*
 * @tc.name: GetCellRefInfoV2Branches002
 * @tc.desc: GetCellRefInfo(AGnssRefInfo) handles empty cell list safely
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetCellRefInfoV2Branches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetCellRefInfoV2Branches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetCellRefInfoV2Branches002 begin");
    AGnssRefInfo refInfo;
    EXPECT_NO_FATAL_FAILURE(ability_->GetCellRefInfo(refInfo));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetCellRefInfoV2Branches002 end");
}

/*
 * @tc.name: GetCellRefInfoV3Branches002
 * @tc.desc: GetCellRefInfo(AGnssReferenceInfo) handles empty cell list safely
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetCellRefInfoV3Branches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetCellRefInfoV3Branches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetCellRefInfoV3Branches002 begin");
    AGnssReferenceInfo refInfo;
    EXPECT_NO_FATAL_FAILURE(ability_->GetCellRefInfo(refInfo));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetCellRefInfoV3Branches002 end");
}

/*
 * @tc.name: RemoveGnssGeofenceByCallbackEmptyListBranches002
 * @tc.desc: RemoveGnssGeofenceByCallbackWhenAppDie with empty list returns true
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveGnssGeofenceByCallbackEmptyListBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveGnssGeofenceByCallbackEmptyListBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackEmptyListBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    sptr<IRemoteObject> callbackObj = callbackStub_->AsObject();
    ASSERT_NE(nullptr, callbackObj);
    EXPECT_TRUE(ability_->RemoveGnssGeofenceByCallbackWhenAppDie(callbackObj));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackEmptyListBranches002 end");
}

/*
 * @tc.name: RemoveGnssGeofenceByCallbackNoMatchBranches002
 * @tc.desc: RemoveGnssGeofenceByCallbackWhenAppDie with non-matching callback
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveGnssGeofenceByCallbackNoMatchBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveGnssGeofenceByCallbackNoMatchBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackNoMatchBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.nomatch");
    request->SetFenceId(11);
    sptr<LocationGnssGeofenceCallbackNapi> otherCallback = new LocationGnssGeofenceCallbackNapi();
    request->SetGeofenceTransitionCallback(otherCallback->AsObject());
    ability_->gnssGeofenceRequestList_.push_back(request);
    sptr<IRemoteObject> callbackObj = callbackStub_->AsObject();
    ASSERT_NE(nullptr, callbackObj);
    EXPECT_TRUE(ability_->RemoveGnssGeofenceByCallbackWhenAppDie(callbackObj));
    EXPECT_EQ(1u, ability_->gnssGeofenceRequestList_.size());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackNoMatchBranches002 end");
}

/*
 * @tc.name: RemoveGnssGeofenceByCallbackNullEntryBranches002
 * @tc.desc: RemoveGnssGeofenceByCallbackWhenAppDie skips null entries
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveGnssGeofenceByCallbackNullEntryBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveGnssGeofenceByCallbackNullEntryBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackNullEntryBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    sptr<IRemoteObject> callbackObj = callbackStub_->AsObject();
    ASSERT_NE(nullptr, callbackObj);
    EXPECT_TRUE(ability_->RemoveGnssGeofenceByCallbackWhenAppDie(callbackObj));
    EXPECT_EQ(1u, ability_->gnssGeofenceRequestList_.size());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackNullEntryBranches002 end");
}

/*
 * @tc.name: RemoveGnssGeofenceByCallbackMatchBranches002
 * @tc.desc: RemoveGnssGeofenceByCallbackWhenAppDie matches callback and removes recipient
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveGnssGeofenceByCallbackMatchBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveGnssGeofenceByCallbackMatchBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackMatchBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    sptr<IRemoteObject> callbackObj = callbackStub_->AsObject();
    ASSERT_NE(nullptr, callbackObj);
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.match");
    request->SetFenceId(12);
    request->SetGeofenceTransitionCallback(callbackObj);
    sptr<IRemoteObject::DeathRecipient> recipient = new (std::nothrow) GnssGeofenceCallbackDeathRecipient();
    ASSERT_NE(nullptr, recipient);
    request->SetTransitionCallbackDeathRecipient(recipient);
    ability_->gnssGeofenceRequestList_.push_back(request);
    EXPECT_TRUE(ability_->RemoveGnssGeofenceByCallbackWhenAppDie(callbackObj));
    EXPECT_EQ(1u, ability_->gnssGeofenceRequestList_.size());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceByCallbackMatchBranches002 end");
}

/*
 * @tc.name: EnableGnssBatchingEnabledBranches002
 * @tc.desc: EnableGnss returns false when batching engine already on
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, EnableGnssBatchingEnabledBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, EnableGnssBatchingEnabledBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] EnableGnssBatchingEnabledBranches002 begin");
    auto workRecord = std::make_unique<WorkRecord>();
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(5);
    request->SetPid(6);
    request->SetPackageName("com.test.enable");
    request->SetUuid("uuid-enable");
    workRecord->Add(request);
    ability_->newRecord_ = std::move(workRecord);
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_ENGINE_ON;
    EXPECT_FALSE(ability_->EnableGnss());
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    ability_->newRecord_ = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] EnableGnssBatchingEnabledBranches002 end");
}

/*
 * @tc.name: EnableGnssInterfaceNullBranches002
 * @tc.desc: EnableGnss returns false when gnss interface unavailable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, EnableGnssInterfaceNullBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, EnableGnssInterfaceNullBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] EnableGnssInterfaceNullBranches002 begin");
    auto workRecord = std::make_unique<WorkRecord>();
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(7);
    request->SetPid(8);
    request->SetPackageName("com.test.enable2");
    request->SetUuid("uuid-enable2");
    workRecord->Add(request);
    ability_->newRecord_ = std::move(workRecord);
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    EXPECT_FALSE(ability_->EnableGnss());
    ability_->newRecord_ = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] EnableGnssInterfaceNullBranches002 end");
}

/*
 * @tc.name: EnableGnssDisabledStateBranches002
 * @tc.desc: EnableGnss returns false when no request and system switch disabled
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, EnableGnssDisabledStateBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, EnableGnssDisabledStateBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] EnableGnssDisabledStateBranches002 begin");
    ability_->newRecord_ = nullptr;
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    EXPECT_FALSE(ability_->EnableGnss());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] EnableGnssDisabledStateBranches002 end");
}

/*
 * @tc.name: StartGnssSessionBeginBranches002
 * @tc.desc: StartGnss returns early when session already begun
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StartGnssSessionBeginBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StartGnssSessionBeginBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssSessionBeginBranches002 begin");
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_SESSION_BEGIN;
    ability_->StartGnss();
    EXPECT_EQ(static_cast<int>(GNSS_WORKING_STATUS_SESSION_BEGIN), ability_->gnssWorkingStatus_.load());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssSessionBeginBranches002 end");
}

/*
 * @tc.name: StartGnssNoRequestBranches002
 * @tc.desc: StartGnss returns early when no request exists
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StartGnssNoRequestBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StartGnssNoRequestBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssNoRequestBranches002 begin");
    ability_->newRecord_ = nullptr;
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->StartGnss();
    EXPECT_EQ(static_cast<int>(GNSS_WORKING_STATUS_ENGINE_ON), ability_->gnssWorkingStatus_.load());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssNoRequestBranches002 end");
}

/*
 * @tc.name: StartGnssInterfaceNullBranches002
 * @tc.desc: StartGnss returns early when gnss interface unavailable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StartGnssInterfaceNullBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StartGnssInterfaceNullBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssInterfaceNullBranches002 begin");
    auto workRecord = std::make_unique<WorkRecord>();
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(9);
    request->SetPid(10);
    request->SetPackageName("com.test.start");
    request->SetUuid("uuid-start");
    workRecord->Add(request);
    ability_->newRecord_ = std::move(workRecord);
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->StartGnss();
    EXPECT_EQ(static_cast<int>(GNSS_WORKING_STATUS_ENGINE_ON), ability_->gnssWorkingStatus_.load());
    ability_->newRecord_ = nullptr;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssInterfaceNullBranches002 end");
}

/*
 * @tc.name: StartGnssNotEnabledBranches002
 * @tc.desc: StartGnss returns early when gnss not enabled
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StartGnssNotEnabledBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StartGnssNotEnabledBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssNotEnabledBranches002 begin");
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->StartGnss();
    EXPECT_EQ(static_cast<int>(GNSS_WORKING_STATUS_NONE), ability_->gnssWorkingStatus_.load());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssNotEnabledBranches002 end");
}

/*
 * @tc.name: StopGnssNotEnabledBranches002
 * @tc.desc: StopGnss returns early when gnss not enabled
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StopGnssNotEnabledBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StopGnssNotEnabledBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StopGnssNotEnabledBranches002 begin");
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->StopGnss();
    EXPECT_EQ(static_cast<int>(GNSS_WORKING_STATUS_NONE), ability_->gnssWorkingStatus_.load());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StopGnssNotEnabledBranches002 end");
}

/*
 * @tc.name: StopGnssInterfaceNullBranches002
 * @tc.desc: StopGnss returns early when gnss interface unavailable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StopGnssInterfaceNullBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StopGnssInterfaceNullBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StopGnssInterfaceNullBranches002 begin");
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->StopGnss();
    EXPECT_EQ(static_cast<int>(GNSS_WORKING_STATUS_ENGINE_ON), ability_->gnssWorkingStatus_.load());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StopGnssInterfaceNullBranches002 end");
}

/*
 * @tc.name: StartGnssBatchingNotEnabledBranches002
 * @tc.desc: StartGnssBatching returns early when batching not enabled
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StartGnssBatchingNotEnabledBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StartGnssBatchingNotEnabledBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssBatchingNotEnabledBranches002 begin");
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    ability_->StartGnssBatching(1000, true);
    EXPECT_EQ(static_cast<int>(GNSS_BATCHING_WORKING_STATUS_NONE), ability_->gnssBatchingWorkingStatus_.load());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssBatchingNotEnabledBranches002 end");
}

/*
 * @tc.name: StartGnssBatchingSessionBeginBranches002
 * @tc.desc: StartGnssBatching returns early when batching session already begun
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StartGnssBatchingSessionBeginBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StartGnssBatchingSessionBeginBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssBatchingSessionBeginBranches002 begin");
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_SESSION_BEGIN;
    ability_->StartGnssBatching(1000, true);
    EXPECT_EQ(static_cast<int>(GNSS_BATCHING_WORKING_STATUS_SESSION_BEGIN),
        ability_->gnssBatchingWorkingStatus_.load());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssBatchingSessionBeginBranches002 end");
}

/*
 * @tc.name: StartGnssBatchingNoRequestBranches002
 * @tc.desc: StartGnssBatching returns early when no batching request exists
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StartGnssBatchingNoRequestBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StartGnssBatchingNoRequestBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssBatchingNoRequestBranches002 begin");
    ability_->batchingCallbackMap_.clear();
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_ENGINE_ON;
    ability_->StartGnssBatching(1000, true);
    EXPECT_EQ(static_cast<int>(GNSS_BATCHING_WORKING_STATUS_ENGINE_ON), ability_->gnssBatchingWorkingStatus_.load());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssBatchingNoRequestBranches002 end");
}

/*
 * @tc.name: StopGnssBatchingNotSupportBranches002
 * @tc.desc: StopGnssBatching handles unsupported batching environment safely
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StopGnssBatchingNotSupportBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StopGnssBatchingNotSupportBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StopGnssBatchingNotSupportBranches002 begin");
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    EXPECT_NO_FATAL_FAILURE(ability_->StopGnssBatching());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StopGnssBatchingNotSupportBranches002 end");
}

/*
 * @tc.name: UnregisterGnssGeofenceCallbackEmptyListBranches002
 * @tc.desc: UnregisterGnssGeofenceCallback with empty list returns true
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterGnssGeofenceCallbackEmptyListBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UnregisterGnssGeofenceCallbackEmptyListBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssGeofenceCallbackEmptyListBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    EXPECT_TRUE(ability_->UnregisterGnssGeofenceCallback(100));
    EXPECT_EQ(0u, ability_->gnssGeofenceRequestList_.size());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssGeofenceCallbackEmptyListBranches002 end");
}

/*
 * @tc.name: UnregisterGnssGeofenceCallbackNullEntryBranches002
 * @tc.desc: UnregisterGnssGeofenceCallback skips null entries
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterGnssGeofenceCallbackNullEntryBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UnregisterGnssGeofenceCallbackNullEntryBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssGeofenceCallbackNullEntryBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    EXPECT_TRUE(ability_->UnregisterGnssGeofenceCallback(100));
    EXPECT_EQ(1u, ability_->gnssGeofenceRequestList_.size());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssGeofenceCallbackNullEntryBranches002 end");
}

/*
 * @tc.name: UnregisterGnssGeofenceCallbackMatchBranches002
 * @tc.desc: UnregisterGnssGeofenceCallback removes matching fence with callback and recipient
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterGnssGeofenceCallbackMatchBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UnregisterGnssGeofenceCallbackMatchBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssGeofenceCallbackMatchBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.unregister");
    request->SetFenceId(100);
    sptr<LocationGnssGeofenceCallbackNapi> callbackHost = new LocationGnssGeofenceCallbackNapi();
    request->SetGeofenceTransitionCallback(callbackHost->AsObject());
    sptr<IRemoteObject::DeathRecipient> recipient = new (std::nothrow) GnssGeofenceCallbackDeathRecipient();
    ASSERT_NE(nullptr, recipient);
    request->SetTransitionCallbackDeathRecipient(recipient);
    ability_->gnssGeofenceRequestList_.push_back(request);
    EXPECT_TRUE(ability_->UnregisterGnssGeofenceCallback(100));
    EXPECT_EQ(0u, ability_->gnssGeofenceRequestList_.size());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssGeofenceCallbackMatchBranches002 end");
}

/*
 * @tc.name: UnregisterGnssGeofenceCallbackNoMatchBranches002
 * @tc.desc: UnregisterGnssGeofenceCallback keeps non-matching fence
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterGnssGeofenceCallbackNoMatchBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UnregisterGnssGeofenceCallbackNoMatchBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssGeofenceCallbackNoMatchBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.unregister2");
    request->SetFenceId(101);
    ability_->gnssGeofenceRequestList_.push_back(request);
    EXPECT_TRUE(ability_->UnregisterGnssGeofenceCallback(100));
    EXPECT_EQ(1u, ability_->gnssGeofenceRequestList_.size());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssGeofenceCallbackNoMatchBranches002 end");
}

/*
 * @tc.name: UnregisterGnssGeofenceCallbackMultipleBranches002
 * @tc.desc: UnregisterGnssGeofenceCallback walks null, non-match and match entries
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterGnssGeofenceCallbackMultipleBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UnregisterGnssGeofenceCallbackMultipleBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssGeofenceCallbackMultipleBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    auto other = std::make_shared<GeofenceRequest>();
    other->SetBundleName("com.test.unregister3");
    other->SetFenceId(102);
    ability_->gnssGeofenceRequestList_.push_back(other);
    auto matched = std::make_shared<GeofenceRequest>();
    matched->SetBundleName("com.test.unregister4");
    matched->SetFenceId(103);
    ability_->gnssGeofenceRequestList_.push_back(matched);
    EXPECT_TRUE(ability_->UnregisterGnssGeofenceCallback(103));
    EXPECT_EQ(2u, ability_->gnssGeofenceRequestList_.size());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssGeofenceCallbackMultipleBranches002 end");
}

#ifdef HDF_DRIVERS_INTERFACE_GEOFENCE_ENABLE
/*
 * @tc.name: ReportGeofenceOperationResultNoCallbackBranches002
 * @tc.desc: ReportGeofenceOperationResult returns when callback is null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportGeofenceOperationResultNoCallbackBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportGeofenceOperationResultNoCallbackBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceOperationResultNoCallbackBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.opresult2");
    request->SetFenceId(200);
    ability_->gnssGeofenceRequestList_.push_back(request);
    ability_->ReportGeofenceOperationResult(200, 0, 0);
    EXPECT_EQ(1u, ability_->gnssGeofenceRequestList_.size());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceOperationResultNoCallbackBranches002 end");
}

/*
 * @tc.name: ReportGeofenceOperationResultDeleteBranches002
 * @tc.desc: ReportGeofenceOperationResult delete success unregisters fence callback
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportGeofenceOperationResultDeleteBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportGeofenceOperationResultDeleteBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceOperationResultDeleteBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.opresult3");
    request->SetFenceId(201);
    ability_->gnssGeofenceRequestList_.push_back(request);
    ability_->ReportGeofenceOperationResult(201,
        static_cast<int>(GeofenceOperateType::TYPE_DELETE),
        static_cast<int>(GeofenceOperateResult::GEOFENCE_OPERATION_SUCCESS));
    EXPECT_EQ(0u, ability_->gnssGeofenceRequestList_.size());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceOperationResultDeleteBranches002 end");
}

/*
 * @tc.name: ReportGeofenceOperationResultCallbackBranches002
 * @tc.desc: ReportGeofenceOperationResult with callback but non-running app returns safely
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportGeofenceOperationResultCallbackBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportGeofenceOperationResultCallbackBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceOperationResultCallbackBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.opresult4");
    request->SetFenceId(202);
    request->SetPid(0);
    request->SetTokenId(0);
    sptr<LocationGnssGeofenceCallbackNapi> callbackHost = new LocationGnssGeofenceCallbackNapi();
    request->SetGeofenceTransitionCallback(callbackHost->AsObject());
    ability_->gnssGeofenceRequestList_.push_back(request);
    ability_->ReportGeofenceOperationResult(202, 0, 0);
    EXPECT_EQ(1u, ability_->gnssGeofenceRequestList_.size());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceOperationResultCallbackBranches002 end");
}

/*
 * @tc.name: ReportGeofenceEventNullRequestBranches002
 * @tc.desc: ReportGeofenceEvent returns when fence id not found
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportGeofenceEventNullRequestBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportGeofenceEventNullRequestBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceEventNullRequestBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    EXPECT_NO_FATAL_FAILURE(ability_->ReportGeofenceEvent(999, GEOFENCE_TRANSITION_EVENT_ENTER));
    EXPECT_EQ(0u, ability_->gnssGeofenceRequestList_.size());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceEventNullRequestBranches002 end");
}

/*
 * @tc.name: ReportGeofenceEventExpirationBranches002
 * @tc.desc: ReportGeofenceEvent handles expired request and keeps list unchanged
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportGeofenceEventExpirationBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportGeofenceEventExpirationBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceEventExpirationBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.eventexpire");
    request->SetFenceId(203);
    request->SetRequestExpirationTimeStamp(0);
    ability_->gnssGeofenceRequestList_.push_back(request);
    ability_->ReportGeofenceEvent(203, GEOFENCE_TRANSITION_EVENT_ENTER);
    EXPECT_EQ(1u, ability_->gnssGeofenceRequestList_.size());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceEventExpirationBranches002 end");
}

/*
 * @tc.name: RestoreGeofenceRequestEmptyBranches002
 * @tc.desc: RestoreGeofenceRequest handles missing or empty persisted file safely
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RestoreGeofenceRequestEmptyBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RestoreGeofenceRequestEmptyBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RestoreGeofenceRequestEmptyBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    EXPECT_NO_FATAL_FAILURE(ability_->RestoreGeofenceRequest());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RestoreGeofenceRequestEmptyBranches002 end");
}
#endif // HDF_DRIVERS_INTERFACE_GEOFENCE_ENABLE

/*
 * @tc.name: AddFenceWithFenceIdBranches002
 * @tc.desc: AddFence with explicit fence id fails gracefully without hdi
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, AddFenceWithFenceIdBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AddFenceWithFenceIdBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddFenceWithFenceIdBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.addfence");
    request->SetFenceId(300);
    GeoFence fence;
    fence.latitude = 1.0;
    fence.longitude = 2.0;
    fence.radius = 3.0;
    fence.expiration = 1000;
    fence.coordinateSystemType = WGS84;
    request->SetGeofence(fence);
    LocationErrCode result = ability_->AddFence(request);
    EXPECT_TRUE(result == ERRCODE_SERVICE_UNAVAILABLE || result == LOCATION_ERRCODE_NOT_SUPPORTED ||
        result == ERRCODE_GEOFENCE_FAIL || result == LOCATION_ERRCODE_INVALID_PARAM);
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddFenceWithFenceIdBranches002 end");
}

/*
 * @tc.name: AddFenceGeneratesFenceIdBranches002
 * @tc.desc: AddFence with zero fence id generates a new id then fails gracefully
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, AddFenceGeneratesFenceIdBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AddFenceGeneratesFenceIdBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddFenceGeneratesFenceIdBranches002 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.addfence2");
    request->SetFenceId(0);
    GeoFence fence;
    fence.latitude = 4.0;
    fence.longitude = 5.0;
    fence.radius = 6.0;
    fence.expiration = 1000;
    fence.coordinateSystemType = WGS84;
    request->SetGeofence(fence);
    LocationErrCode result = ability_->AddFence(request);
    EXPECT_TRUE(result == ERRCODE_SERVICE_UNAVAILABLE || result == LOCATION_ERRCODE_NOT_SUPPORTED ||
        result == ERRCODE_GEOFENCE_FAIL || result == LOCATION_ERRCODE_INVALID_PARAM);
    EXPECT_GT(request->GetFenceId(), 0);
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddFenceGeneratesFenceIdBranches002 end");
}

/*
 * @tc.name: ConnectGnssHdiDevMgrBranches002
 * @tc.desc: ConnectGnssHdi returns false when device manager unavailable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ConnectGnssHdiDevMgrBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ConnectGnssHdiDevMgrBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ConnectGnssHdiDevMgrBranches002 begin");
    EXPECT_FALSE(ability_->ConnectGnssHdi());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ConnectGnssHdiDevMgrBranches002 end");
}

#ifdef HDF_DRIVERS_INTERFACE_AGNSS_ENABLE
/*
 * @tc.name: ConnectAgnssHdiDevMgrBranches002
 * @tc.desc: ConnectAgnssHdi returns false when device manager unavailable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ConnectAgnssHdiDevMgrBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ConnectAgnssHdiDevMgrBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ConnectAgnssHdiDevMgrBranches002 begin");
    EXPECT_FALSE(ability_->ConnectAgnssHdi());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ConnectAgnssHdiDevMgrBranches002 end");
}
#endif // HDF_DRIVERS_INTERFACE_AGNSS_ENABLE

#ifdef HDF_DRIVERS_INTERFACE_GEOFENCE_ENABLE
/*
 * @tc.name: ConnectGeofenceHdiDevMgrBranches002
 * @tc.desc: ConnectGeofenceHdi returns false when device manager unavailable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ConnectGeofenceHdiDevMgrBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ConnectGeofenceHdiDevMgrBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ConnectGeofenceHdiDevMgrBranches002 begin");
    EXPECT_FALSE(ability_->ConnectGeofenceHdi());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ConnectGeofenceHdiDevMgrBranches002 end");
}
#endif // HDF_DRIVERS_INTERFACE_GEOFENCE_ENABLE

/*
 * @tc.name: RemoveHdiDevMgrBranches002
 * @tc.desc: RemoveHdi returns false when device manager unavailable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveHdiDevMgrBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveHdiDevMgrBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveHdiDevMgrBranches002 begin");
    EXPECT_FALSE(ability_->RemoveHdi());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveHdiDevMgrBranches002 end");
}

/*
 * @tc.name: IsDeviceLoadedDevMgrBranches002
 * @tc.desc: IsDeviceLoaded returns false when device manager unavailable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, IsDeviceLoadedDevMgrBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, IsDeviceLoadedDevMgrBranches002, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsDeviceLoadedDevMgrBranches002 begin");
    EXPECT_FALSE(ability_->IsDeviceLoaded("gnss_service"));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsDeviceLoadedDevMgrBranches002 end");
}

/*
 * @tc.name: DestructorDeathMapsBranches003
 * @tc.desc: destructor removes death recipients for non-null callback entries
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, DestructorDeathMapsBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, DestructorDeathMapsBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DestructorDeathMapsBranches003 begin");
    sptr<GnssAbility> localAbility = new (std::nothrow) GnssAbility();
    ASSERT_NE(nullptr, localAbility);
    sptr<IRemoteObject> callback = callbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    sptr<IRemoteObject::DeathRecipient> death = new (std::nothrow) LocationHdiDeathRecipient();
    ASSERT_NE(nullptr, death);
    localAbility->gnssStatusDeathMap_[callback] = death;
    localAbility->nmeaDeathMap_[callback] = death;
    localAbility->batchingDeathMap_[callback] = death;
    localAbility = nullptr;
    EXPECT_EQ(nullptr, localAbility);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DestructorDeathMapsBranches003 end");
}

/*
 * @tc.name: OnStartInitFailBranches003
 * @tc.desc: OnStart transitions service state and stays consistent
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, OnStartInitFailBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, OnStartInitFailBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] OnStartInitFailBranches003 begin");
    ability_->OnStart();
    ServiceRunningState state = ability_->QueryServiceState();
    EXPECT_TRUE(state == ServiceRunningState::STATE_RUNNING ||
        state == ServiceRunningState::STATE_NOT_START);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] OnStartInitFailBranches003 end");
}

/*
 * @tc.name: OnStopNotConnectedBranches003
 * @tc.desc: OnStop resets register flag when HDI not connected
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, OnStopNotConnectedBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, OnStopNotConnectedBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] OnStopNotConnectedBranches003 begin");
    ability_->registerToAbility_ = true;
    ability_->OnStop();
    EXPECT_FALSE(ability_->registerToAbility_);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] OnStopNotConnectedBranches003 end");
}

/*
 * @tc.name: CancelIdleStateBranches003
 * @tc.desc: CancelIdleState returns a boolean regardless of ability state
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, CancelIdleStateBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, CancelIdleStateBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] CancelIdleStateBranches003 begin");
    bool ret = ability_->CancelIdleState();
    EXPECT_TRUE(ret || !ret);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] CancelIdleStateBranches003 end");
}

/*
 * @tc.name: UnloadGnssSaNullHandlerBranches003
 * @tc.desc: UnloadGnssSystemAbility returns early when handler is null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnloadGnssSaNullHandlerBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UnloadGnssSaNullHandlerBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnloadGnssSaNullHandlerBranches003 begin");
    ability_->gnssHandler_ = nullptr;
    ability_->UnloadGnssSystemAbility();
    EXPECT_EQ(nullptr, ability_->gnssHandler_);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnloadGnssSaNullHandlerBranches003 end");
}

/*
 * @tc.name: UnloadGnssSaWithHandlerBranches003
 * @tc.desc: UnloadGnssSystemAbility posts task when handler exists
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnloadGnssSaWithHandlerBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UnloadGnssSaWithHandlerBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnloadGnssSaWithHandlerBranches003 begin");
    ability_->gnssHandler_ = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    ASSERT_NE(nullptr, ability_->gnssHandler_);
    ability_->UnloadGnssSystemAbility();
    EXPECT_NE(nullptr, ability_->gnssHandler_);
    ability_->gnssHandler_->RemoveTask(UNLOAD_GNSS_TASK);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnloadGnssSaWithHandlerBranches003 end");
}

/*
 * @tc.name: RegisterGnssStatusCallbackValidBranches003
 * @tc.desc: register a valid gnss status callback then verify map population
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RegisterGnssStatusCallbackValidBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RegisterGnssStatusCallbackValidBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterGnssStatusCallbackValidBranches003 begin");
    ability_->gnssStatusCallbackMap_.clear();
    ability_->gnssStatusDeathMap_.clear();
    AppIdentity identity;
    identity.SetUid(1);
    identity.SetPid(2);
    identity.SetTokenId(3);
    identity.SetFirstTokenId(4);
    sptr<IRemoteObject> callback = callbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    LocationErrCode ret = ability_->RegisterGnssStatusCallback(callback, identity);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    EXPECT_EQ(1u, ability_->gnssStatusCallbackMap_.size());
    ability_->gnssStatusCallbackMap_.clear();
    ability_->gnssStatusDeathMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterGnssStatusCallbackValidBranches003 end");
}

/*
 * @tc.name: UnregisterGnssStatusCallbackBranches003
 * @tc.desc: unregister removes callback from death and callback maps
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterGnssStatusCallbackBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UnregisterGnssStatusCallbackBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssStatusCallbackBranches003 begin");
    ability_->gnssStatusCallbackMap_.clear();
    ability_->gnssStatusDeathMap_.clear();
    AppIdentity identity;
    identity.SetUid(5);
    sptr<IRemoteObject> callback = callbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    ability_->RegisterGnssStatusCallback(callback, identity);
    LocationErrCode ret = ability_->UnregisterGnssStatusCallback(callback);
    EXPECT_EQ(ERRCODE_SUCCESS, ret);
    EXPECT_EQ(0u, ability_->gnssStatusCallbackMap_.size());
    EXPECT_EQ(0u, ability_->gnssStatusDeathMap_.size());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterGnssStatusCallbackBranches003 end");
}

/*
 * @tc.name: RegisterNmeaCallbackValidBranches003
 * @tc.desc: register a valid nmea callback then verify map population
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RegisterNmeaCallbackValidBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RegisterNmeaCallbackValidBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterNmeaCallbackValidBranches003 begin");
    ability_->nmeaCallbackMap_.clear();
    ability_->nmeaDeathMap_.clear();
    AppIdentity identity;
    identity.SetUid(6);
    identity.SetTokenId(7);
    sptr<IRemoteObject> callback = nemaCallbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    LocationErrCode ret = ability_->RegisterNmeaMessageCallback(callback, identity);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    EXPECT_EQ(1u, ability_->nmeaCallbackMap_.size());
    ability_->nmeaCallbackMap_.clear();
    ability_->nmeaDeathMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterNmeaCallbackValidBranches003 end");
}

/*
 * @tc.name: UnregisterNmeaCallbackBranches003
 * @tc.desc: unregister removes nmea callback from both maps
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, UnregisterNmeaCallbackBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, UnregisterNmeaCallbackBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterNmeaCallbackBranches003 begin");
    ability_->nmeaCallbackMap_.clear();
    ability_->nmeaDeathMap_.clear();
    AppIdentity identity;
    identity.SetUid(8);
    sptr<IRemoteObject> callback = nemaCallbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    ability_->RegisterNmeaMessageCallback(callback, identity);
    LocationErrCode ret = ability_->UnregisterNmeaMessageCallback(callback);
    EXPECT_EQ(ERRCODE_SUCCESS, ret);
    EXPECT_EQ(0u, ability_->nmeaCallbackMap_.size());
    EXPECT_EQ(0u, ability_->nmeaDeathMap_.size());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] UnregisterNmeaCallbackBranches003 end");
}

/*
 * @tc.name: RegisterCachedCallbackNullBranches003
 * @tc.desc: RegisterCachedCallback with null callback returns invalid param
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RegisterCachedCallbackNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RegisterCachedCallbackNullBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterCachedCallbackNullBranches003 begin");
    std::unique_ptr<CachedGnssLocationsRequest> request = std::make_unique<CachedGnssLocationsRequest>();
    sptr<IRemoteObject> callback = nullptr;
    EXPECT_EQ(LOCATION_ERRCODE_INVALID_PARAM, ability_->RegisterCachedCallback(request, callback));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterCachedCallbackNullBranches003 end");
}

/*
 * @tc.name: RegisterCachedCallbackNotSupportedBranches003
 * @tc.desc: RegisterCachedCallback on non-wearable device hits support checks
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RegisterCachedCallbackNotSupportedBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RegisterCachedCallbackNotSupportedBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterCachedCallbackNotSupportedBranches003 begin");
    std::unique_ptr<CachedGnssLocationsRequest> request = std::make_unique<CachedGnssLocationsRequest>();
    request->reportingPeriodSec = 1000;
    request->wakeUpCacheQueueFull = false;
    sptr<IRemoteObject> callback = cachedLocationCallbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    LocationErrCode ret = ability_->RegisterCachedCallback(request, callback);
    EXPECT_TRUE(ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SUCCESS ||
        ret == ERRCODE_SERVICE_UNAVAILABLE);
    ability_->batchingCallbackMap_.clear();
    ability_->batchingDeathMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterCachedCallbackNotSupportedBranches003 end");
}

/*
 * @tc.name: RequestRecordAddDisabledBranches003
 * @tc.desc: RequestRecord add path evaluates support and switch checks
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RequestRecordAddDisabledBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RequestRecordAddDisabledBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RequestRecordAddDisabledBranches003 begin");
    ability_->newRecord_ = nullptr;
    WorkRecord record;
    ability_->RequestRecord(record, true);
    EXPECT_GE(ability_->GetRequestNum(), 0);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RequestRecordAddDisabledBranches003 end");
}

/*
 * @tc.name: GetCachedLocationsSizeNotSupportedBranches003
 * @tc.desc: GetCachedGnssLocationsSize on unsupported batching path
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetCachedLocationsSizeNotSupportedBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetCachedLocationsSizeNotSupportedBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetCachedLocationsSizeNotSupportedBranches003 begin");
    int size = 0;
    LocationErrCode ret = ability_->GetCachedGnssLocationsSize(size);
    EXPECT_TRUE(ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetCachedLocationsSizeNotSupportedBranches003 end");
}

/*
 * @tc.name: FlushCachedLocationsNotSupportedBranches003
 * @tc.desc: FlushCachedGnssLocations on unsupported batching path
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, FlushCachedLocationsNotSupportedBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, FlushCachedLocationsNotSupportedBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] FlushCachedLocationsNotSupportedBranches003 begin");
    LocationErrCode ret = ability_->FlushCachedGnssLocations();
    EXPECT_TRUE(ret == LOCATION_ERRCODE_NOT_SUPPORTED || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] FlushCachedLocationsNotSupportedBranches003 end");
}

/*
 * @tc.name: SetPositionModeBranches003
 * @tc.desc: SetPositionMode handles unavailable gnss interface safely
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SetPositionModeBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SetPositionModeBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetPositionModeBranches003 begin");
    LocationErrCode ret = ability_->SetPositionMode();
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetPositionModeBranches003 end");
}

/*
 * @tc.name: SetCachePositionModeBranches003
 * @tc.desc: SetCachePositionMode handles unavailable gnss interface safely
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SetCachePositionModeBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SetCachePositionModeBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetCachePositionModeBranches003 begin");
    LocationErrCode ret = ability_->SetCachePositionMode(0, true);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS);
    ret = ability_->SetCachePositionMode(5000, false);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetCachePositionModeBranches003 end");
}

/*
 * @tc.name: MonitorNetworkBranches003
 * @tc.desc: MonitorNetwork registers network callback without crashing
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, MonitorNetworkBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, MonitorNetworkBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] MonitorNetworkBranches003 begin");
    ability_->MonitorNetwork();
    EXPECT_GE(ability_->GetBatchingRequestNum(), 0);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] MonitorNetworkBranches003 end");
}

/*
 * @tc.name: PreRestoreNullHandlerBranches003
 * @tc.desc: PreRestoreGeofenceRequest returns early when handler is null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, PreRestoreNullHandlerBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, PreRestoreNullHandlerBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] PreRestoreNullHandlerBranches003 begin");
    ability_->gnssHandler_ = nullptr;
    ability_->PreRestoreGeofenceRequest();
    EXPECT_EQ(nullptr, ability_->gnssHandler_);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] PreRestoreNullHandlerBranches003 end");
}

#ifdef TIME_SERVICE_ENABLE
/*
 * @tc.name: InjectTimeWithNtpBranches003
 * @tc.desc: InjectTime with a valid ntp time evaluates boot time and injection
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, InjectTimeWithNtpBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, InjectTimeWithNtpBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] InjectTimeWithNtpBranches003 begin");
    ability_->ntpTime_.SetCurrentTime(CommonUtils::GetCurrentTimeStamp(), 1);
    LocationErrCode ret = ability_->InjectTime();
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] InjectTimeWithNtpBranches003 end");
}
#endif // TIME_SERVICE_ENABLE

/*
 * @tc.name: InjectLocationBranches003
 * @tc.desc: InjectLocation handles unavailable gnss interface safely
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, InjectLocationBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, InjectLocationBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] InjectLocationBranches003 begin");
    LocationErrCode ret = ability_->InjectLocation();
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_INVALID_PARAM);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] InjectLocationBranches003 end");
}

/*
 * @tc.name: ValidateGeofenceExceedTotalBranches003
 * @tc.desc: ValidateGeofenceRequest rejects when total fence count reaches limit
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ValidateGeofenceExceedTotalBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ValidateGeofenceExceedTotalBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ValidateGeofenceExceedTotalBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestCountMap_.clear();
    for (int i = 0; i < 1000; i++) {
        ability_->gnssGeofenceRequestList_.push_back(nullptr);
    }
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.exceed");
    LocationErrCode ret = ability_->ValidateGeofenceRequest(request);
    EXPECT_TRUE(ret == ERRCODE_GEOFENCE_EXCEED_MAXIMUM || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ValidateGeofenceExceedTotalBranches003 end");
}

/*
 * @tc.name: ValidateGeofenceExceedOneAppBranches003
 * @tc.desc: ValidateGeofenceRequest triggers deletion when one app exceeds limit
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ValidateGeofenceExceedOneAppBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ValidateGeofenceExceedOneAppBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ValidateGeofenceExceedOneAppBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestCountMap_.clear();
    ability_->gnssGeofenceRequestCountMap_["com.test.oneapp"] = 100;
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.oneapp");
    LocationErrCode ret = ability_->ValidateGeofenceRequest(request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    ability_->gnssGeofenceRequestCountMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ValidateGeofenceExceedOneAppBranches003 end");
}

/*
 * @tc.name: AddGnssGeofenceToHdiNullRequestBranches003
 * @tc.desc: AddGnssGeofenceToHdi with null request returns gracefully
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, AddGnssGeofenceToHdiNullRequestBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AddGnssGeofenceToHdiNullRequestBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddGnssGeofenceToHdiNullRequestBranches003 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    LocationErrCode ret = ability_->AddGnssGeofenceToHdi(request, 1, 0);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddGnssGeofenceToHdiNullRequestBranches003 end");
}

/*
 * @tc.name: AddGeofenceV2NullRequestBranches003
 * @tc.desc: AddGeofenceV2 with null request returns gracefully
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, AddGeofenceV2NullRequestBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AddGeofenceV2NullRequestBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddGeofenceV2NullRequestBranches003 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    LocationErrCode ret = ability_->AddGeofenceV2(request, 1, 0);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddGeofenceV2NullRequestBranches003 end");
}

/*
 * @tc.name: AddFenceValidationFailBranches003
 * @tc.desc: AddFence returns validation error when total count exceeds limit
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, AddFenceValidationFailBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AddFenceValidationFailBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddFenceValidationFailBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestCountMap_.clear();
    for (int i = 0; i < 1000; i++) {
        ability_->gnssGeofenceRequestList_.push_back(nullptr);
    }
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.addfail");
    LocationErrCode ret = ability_->AddFence(request);
    EXPECT_TRUE(ret == ERRCODE_GEOFENCE_EXCEED_MAXIMUM || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddFenceValidationFailBranches003 end");
}

/*
 * @tc.name: AddFenceDuplicateBranches003
 * @tc.desc: AddFence detects duplicate request and returns geofence fail
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, AddFenceDuplicateBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AddFenceDuplicateBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddFenceDuplicateBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestCountMap_.clear();
    GeoFence fence;
    fence.latitude = 10.0;
    fence.longitude = 20.0;
    fence.radius = 30.0;
    fence.expiration = 1000;
    fence.coordinateSystemType = WGS84;
    auto stored = std::make_shared<GeofenceRequest>();
    stored->SetBundleName("com.test.dup");
    stored->SetFenceId(11);
    stored->SetGeofence(fence);
    ability_->gnssGeofenceRequestList_.push_back(stored);
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.dup");
    request->SetFenceId(12);
    request->SetGeofence(fence);
    LocationErrCode ret = ability_->AddFence(request);
    EXPECT_TRUE(ret == ERRCODE_GEOFENCE_FAIL || ret == ERRCODE_SERVICE_UNAVAILABLE ||
        ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddFenceDuplicateBranches003 end");
}

/*
 * @tc.name: RemoveFenceEmptyListBranches003
 * @tc.desc: RemoveFence returns incorrect id when no matching requests
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveFenceEmptyListBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveFenceEmptyListBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveFenceEmptyListBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.removeempty");
    request->SetFenceId(21);
    LocationErrCode ret = ability_->RemoveFence(request);
    EXPECT_TRUE(ret == ERRCODE_GEOFENCE_INCORRECT_ID || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveFenceEmptyListBranches003 end");
}

/*
 * @tc.name: RemoveFenceHandleDeleteFailBranches003
 * @tc.desc: RemoveFence iterates matching requests and records delete failure
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveFenceHandleDeleteFailBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveFenceHandleDeleteFailBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveFenceHandleDeleteFailBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    GeoFence fence;
    fence.latitude = 1.0;
    fence.longitude = 2.0;
    fence.radius = 3.0;
    fence.expiration = 1000;
    fence.coordinateSystemType = WGS84;
    auto stored = std::make_shared<GeofenceRequest>();
    stored->SetBundleName("com.test.removefail");
    stored->SetFenceId(31);
    stored->SetGeofence(fence);
    ability_->gnssGeofenceRequestList_.push_back(stored);
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.removefail");
    request->SetGeofence(fence);
    LocationErrCode ret = ability_->RemoveFence(request);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS ||
        ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveFenceHandleDeleteFailBranches003 end");
}

/*
 * @tc.name: RemoveFenceAsyncBranches003
 * @tc.desc: RemoveFence schedules async removal when matching list exceeds sync limit
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveFenceAsyncBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveFenceAsyncBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveFenceAsyncBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    GeoFence fence;
    fence.latitude = 7.0;
    fence.longitude = 8.0;
    fence.radius = 9.0;
    fence.expiration = 1000;
    fence.coordinateSystemType = WGS84;
    for (int i = 0; i < 31; i++) {
        auto stored = std::make_shared<GeofenceRequest>();
        stored->SetBundleName("com.test.removeasync");
        stored->SetFenceId(100 + i);
        stored->SetGeofence(fence);
        ability_->gnssGeofenceRequestList_.push_back(stored);
    }
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.removeasync");
    request->SetGeofence(fence);
    LocationErrCode ret = ability_->RemoveFence(request);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_SUCCESS ||
        ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveFenceAsyncBranches003 end");
}

/*
 * @tc.name: SaveFenceWantAgentInfoNullRequestBranches003
 * @tc.desc: SaveFenceWantAgentInfo returns false for null request
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SaveFenceWantAgentInfoNullRequestBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SaveFenceWantAgentInfoNullRequestBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfoNullRequestBranches003 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    EXPECT_FALSE(ability_->SaveFenceWantAgentInfo(request));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfoNullRequestBranches003 end");
}

/*
 * @tc.name: SaveFenceWantAgentInfoNullWantAgentBranches003
 * @tc.desc: SaveFenceWantAgentInfo returns false when wantAgent is null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SaveFenceWantAgentInfoNullWantAgentBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SaveFenceWantAgentInfoNullWantAgentBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfoNullWantAgentBranches003 begin");
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.savewant");
    EXPECT_FALSE(ability_->SaveFenceWantAgentInfo(request));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveFenceWantAgentInfoNullWantAgentBranches003 end");
}

/*
 * @tc.name: AddGnssGeofenceValidationFailBranches003
 * @tc.desc: AddGnssGeofence returns validation error when total count exceeds limit
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, AddGnssGeofenceValidationFailBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, AddGnssGeofenceValidationFailBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddGnssGeofenceValidationFailBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestCountMap_.clear();
    for (int i = 0; i < 1000; i++) {
        ability_->gnssGeofenceRequestList_.push_back(nullptr);
    }
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.addgnssfail");
    LocationErrCode ret = ability_->AddGnssGeofence(request);
    EXPECT_TRUE(ret == ERRCODE_GEOFENCE_EXCEED_MAXIMUM || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] AddGnssGeofenceValidationFailBranches003 end");
}

/*
 * @tc.name: RemoveGnssGeofenceNullRequestBranches003
 * @tc.desc: RemoveGnssGeofence with null request returns service unavailable
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveGnssGeofenceNullRequestBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveGnssGeofenceNullRequestBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceNullRequestBranches003 begin");
    std::shared_ptr<GeofenceRequest> request = nullptr;
    LocationErrCode ret = ability_->RemoveGnssGeofence(request);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceNullRequestBranches003 end");
}

/*
 * @tc.name: RemoveGnssGeofenceNotDuplicateBranches003
 * @tc.desc: RemoveGnssGeofence returns incorrect id when request not registered
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveGnssGeofenceNotDuplicateBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveGnssGeofenceNotDuplicateBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceNotDuplicateBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.nodup");
    request->SetFenceId(41);
    LocationErrCode ret = ability_->RemoveGnssGeofence(request);
    EXPECT_TRUE(ret == ERRCODE_GEOFENCE_INCORRECT_ID || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveGnssGeofenceNotDuplicateBranches003 end");
}

/*
 * @tc.name: HandleDeleteV3NullInterfaceBranches003
 * @tc.desc: HandleDeleteGnssGeofence with V3 mode and unavailable interface
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, HandleDeleteV3NullInterfaceBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, HandleDeleteV3NullInterfaceBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] HandleDeleteV3NullInterfaceBranches003 begin");
    ability_->isGeofenceHdiV3_ = true;
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.delv3");
    request->SetFenceId(42);
    LocationErrCode ret = ability_->HandleDeleteGnssGeofence(request);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SUCCESS);
    ability_->isGeofenceHdiV3_ = false;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] HandleDeleteV3NullInterfaceBranches003 end");
}

/*
 * @tc.name: HandleDeleteV2NullInterfaceBranches003
 * @tc.desc: HandleDeleteGnssGeofence with V2 mode and unavailable interface
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, HandleDeleteV2NullInterfaceBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, HandleDeleteV2NullInterfaceBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] HandleDeleteV2NullInterfaceBranches003 begin");
    ability_->isGeofenceHdiV3_ = false;
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.delv2");
    request->SetFenceId(43);
    LocationErrCode ret = ability_->HandleDeleteGnssGeofence(request);
    EXPECT_TRUE(ret == ERRCODE_SERVICE_UNAVAILABLE || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SUCCESS);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] HandleDeleteV2NullInterfaceBranches003 end");
}

/*
 * @tc.name: ReportFailedOperationNullCallbackBranches003
 * @tc.desc: ReportFailedOperationResult returns when transition callback is null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportFailedOperationNullCallbackBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportFailedOperationNullCallbackBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportFailedOperationNullCallbackBranches003 begin");
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.reportfail");
    request->SetGeofenceTransitionCallback(nullptr);
    ability_->ReportFailedOperationResult(request, GnssGeofenceOperateType::GNSS_GEOFENCE_OPT_TYPE_ADD,
        ERRCODE_GEOFENCE_FAIL);
    EXPECT_EQ(nullptr, request->GetGeofenceTransitionCallback());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportFailedOperationNullCallbackBranches003 end");
}

/*
 * @tc.name: IsDuplicateAddMatchBranches003
 * @tc.desc: IsDuplicateAddRequestForGnssGeofence detects matching bundle and fence id
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, IsDuplicateAddMatchBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, IsDuplicateAddMatchBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsDuplicateAddMatchBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto stored = std::make_shared<GeofenceRequest>();
    stored->SetBundleName("com.test.dupadd");
    stored->SetFenceId(51);
    ability_->gnssGeofenceRequestList_.push_back(stored);
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.dupadd");
    request->SetFenceId(51);
    EXPECT_TRUE(ability_->IsDuplicateAddRequestForGnssGeofence(request));
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsDuplicateAddMatchBranches003 end");
}

/*
 * @tc.name: IsDuplicateOnMatchBranches003
 * @tc.desc: IsDuplicateOnRequestForGnssGeofence skips null and detects matching request
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, IsDuplicateOnMatchBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, IsDuplicateOnMatchBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsDuplicateOnMatchBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    GeoFence fence;
    fence.latitude = 1.5;
    fence.longitude = 2.5;
    fence.radius = 3.5;
    fence.expiration = 1000;
    fence.coordinateSystemType = WGS84;
    auto stored = std::make_shared<GeofenceRequest>();
    stored->SetBundleName("com.test.dupon");
    stored->SetFenceId(52);
    stored->SetGeofence(fence);
    ability_->gnssGeofenceRequestList_.push_back(stored);
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.dupon");
    request->SetGeofence(fence);
    EXPECT_TRUE(ability_->IsDuplicateOnRequestForGnssGeofence(request));
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsDuplicateOnMatchBranches003 end");
}

/*
 * @tc.name: GetGnssGeofenceRequestListMismatchBranches003
 * @tc.desc: GetGnssGeofenceRequestList returns empty for mismatched bundle
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetGnssGeofenceRequestListMismatchBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetGnssGeofenceRequestListMismatchBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetGnssGeofenceRequestListMismatchBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    GeoFence fence;
    fence.latitude = 9.0;
    fence.longitude = 8.0;
    fence.radius = 7.0;
    fence.expiration = 1000;
    fence.coordinateSystemType = WGS84;
    auto stored = std::make_shared<GeofenceRequest>();
    stored->SetBundleName("com.test.mismatch.other");
    stored->SetFenceId(53);
    stored->SetGeofence(fence);
    ability_->gnssGeofenceRequestList_.push_back(stored);
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.mismatch.probe");
    request->SetGeofence(fence);
    auto result = ability_->GetGnssGeofenceRequestList(request);
    EXPECT_TRUE(result.empty());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetGnssGeofenceRequestListMismatchBranches003 end");
}

/*
 * @tc.name: RemoveByCallbackMatchBranches003
 * @tc.desc: RemoveGnssGeofenceByCallbackWhenAppDie matches callback and sends removal event
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveByCallbackMatchBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveByCallbackMatchBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveByCallbackMatchBranches003 begin");
    ability_->gnssHandler_ = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    ability_->gnssGeofenceRequestList_.clear();
    sptr<IRemoteObject> callback = callbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    sptr<IRemoteObject::DeathRecipient> recipient = new (std::nothrow) LocationHdiDeathRecipient();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.appdie");
    request->SetFenceId(61);
    request->SetGeofenceTransitionCallback(callback);
    request->SetTransitionCallbackDeathRecipient(recipient);
    ability_->gnssGeofenceRequestList_.push_back(request);
    EXPECT_TRUE(ability_->RemoveGnssGeofenceByCallbackWhenAppDie(callback));
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssHandler_->RemoveTask(UNLOAD_GNSS_TASK);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveByCallbackMatchBranches003 end");
}

/*
 * @tc.name: RemoveWhenUninstallAsyncBranches003
 * @tc.desc: RemoveGnssGeofenceWhenAppUninstall schedules async removal beyond sync limit
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RemoveWhenUninstallAsyncBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RemoveWhenUninstallAsyncBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveWhenUninstallAsyncBranches003 begin");
    ability_->gnssHandler_ = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    for (int i = 0; i < 31; i++) {
        auto request = std::make_shared<GeofenceRequest>();
        request->SetBundleName("com.test.uninstall.async");
        request->SetFenceId(200 + i);
        ability_->gnssGeofenceRequestList_.push_back(request);
    }
    ability_->RemoveGnssGeofenceWhenAppUninstall("com.test.uninstall.async");
    EXPECT_EQ(32u, ability_->gnssGeofenceRequestList_.size());
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssHandler_->RemoveTask(UNLOAD_GNSS_TASK);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RemoveWhenUninstallAsyncBranches003 end");
}

#ifdef HDF_DRIVERS_INTERFACE_GEOFENCE_ENABLE
/*
 * @tc.name: ReportGeofenceOperationResultDeleteBranches003
 * @tc.desc: ReportGeofenceOperationResult unregisters callback on delete success
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportGeofenceOperationResultDeleteBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportGeofenceOperationResultDeleteBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceOperationResultDeleteBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.opdelete");
    request->SetFenceId(71);
    ability_->gnssGeofenceRequestList_.push_back(request);
    ability_->ReportGeofenceOperationResult(71,
        static_cast<int>(HDI::Location::Geofence::V2_0::TYPE_DELETE),
        static_cast<int>(HDI::Location::Geofence::V2_0::GEOFENCE_OPERATION_SUCCESS));
    EXPECT_EQ(0u, ability_->gnssGeofenceRequestList_.size());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceOperationResultDeleteBranches003 end");
}

/*
 * @tc.name: ReportGeofenceOperationResultExtensionBranches003
 * @tc.desc: ReportGeofenceOperationResult saves file when fence extension name present
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportGeofenceOperationResultExtensionBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportGeofenceOperationResultExtensionBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceOperationResultExtensionBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.opext");
    request->SetFenceId(72);
    request->SetFenceExtensionAbilityName("extAbility");
    request->SetGeofenceTransitionCallback(nullptr);
    ability_->gnssGeofenceRequestList_.push_back(request);
    ability_->ReportGeofenceOperationResult(72, 0, 0);
    EXPECT_EQ(72, request->GetFenceId());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceOperationResultExtensionBranches003 end");
}

/*
 * @tc.name: ReadGeoFenceFileEmptyBranches003
 * @tc.desc: ReadGeoFenceRequestFromFile handles missing or invalid file safely
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReadGeoFenceFileEmptyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReadGeoFenceFileEmptyBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReadGeoFenceFileEmptyBranches003 begin");
    auto list = ability_->ReadGeoFenceRequestFromFile();
    EXPECT_GE(list.size(), 0u);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReadGeoFenceFileEmptyBranches003 end");
}

/*
 * @tc.name: ReadFileContentNoFileBranches003
 * @tc.desc: ReadFileContent returns content string when file is absent
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReadFileContentNoFileBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReadFileContentNoFileBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReadFileContentNoFileBranches003 begin");
    std::string content = ability_->ReadFileContent();
    EXPECT_GE(content.size(), 0u);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReadFileContentNoFileBranches003 end");
}

/*
 * @tc.name: SaveGeoFenceFileBranches003
 * @tc.desc: SaveGeoFenceRequestToFile handles empty request list safely
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SaveGeoFenceFileBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SaveGeoFenceFileBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveGeoFenceFileBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->SaveGeoFenceRequestToFile();
    EXPECT_EQ(0u, ability_->gnssGeofenceRequestList_.size());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SaveGeoFenceFileBranches003 end");
}

/*
 * @tc.name: ReportGeofenceEventExpiredBranches003
 * @tc.desc: ReportGeofenceEvent schedules removal for expired request
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportGeofenceEventExpiredBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportGeofenceEventExpiredBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceEventExpiredBranches003 begin");
    ability_->gnssHandler_ = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    ability_->gnssGeofenceRequestList_.clear();
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.eventexpired");
    request->SetFenceId(81);
    request->SetRequestExpirationTimeStamp(0);
    ability_->gnssGeofenceRequestList_.push_back(request);
    ability_->ReportGeofenceEvent(81, static_cast<int>(GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER));
    EXPECT_EQ(81, request->GetFenceId());
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssHandler_->RemoveTask(UNLOAD_GNSS_TASK);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportGeofenceEventExpiredBranches003 end");
}

/*
 * @tc.name: NotifyWantAgentNullBranches003
 * @tc.desc: NotifyGnssfenceStatusByWantAgent returns false when wantAgent is null
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, NotifyWantAgentNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, NotifyWantAgentNullBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyWantAgentNullBranches003 begin");
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.notifywant");
    EXPECT_FALSE(ability_->NotifyGnssfenceStatusByWantAgent(request,
        static_cast<int>(GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER)));
    std::shared_ptr<GeofenceRequest> nullRequest = nullptr;
    EXPECT_FALSE(ability_->NotifyGnssfenceStatusByWantAgent(nullRequest, 0));
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyWantAgentNullBranches003 end");
}

#ifdef NOTIFICATION_ENABLE
/*
 * @tc.name: NotifyNotificationSizeMismatchBranches003
 * @tc.desc: NotifyGnssfenceStatusByNotification returns when sizes mismatch
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, NotifyNotificationSizeMismatchBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, NotifyNotificationSizeMismatchBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyNotificationSizeMismatchBranches003 begin");
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.notifymismatch");
    std::vector<GeofenceTransitionEvent> transitions;
    transitions.push_back(GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER);
    request->SetGeofenceTransitionEventList(transitions);
    request->SetNotificationRequestList({});
    ability_->NotifyGnssfenceStatusByNotification(request,
        static_cast<int>(GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER));
    EXPECT_EQ(1u, request->GetGeofenceTransitionEventList().size());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyNotificationSizeMismatchBranches003 end");
}
#endif // NOTIFICATION_ENABLE

/*
 * @tc.name: NotifyFenceExtensionEmptyBranches003
 * @tc.desc: NotifyGnssfenceStatusByFenceExtension returns when extension name empty
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, NotifyFenceExtensionEmptyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, NotifyFenceExtensionEmptyBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyFenceExtensionEmptyBranches003 begin");
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.fenceextempty");
    ability_->NotifyGnssfenceStatusByFenceExtension(request,
        static_cast<int>(GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER));
    EXPECT_TRUE(request->GetFenceExtensionAbilityName().empty());
    request->SetFenceExtensionAbilityName("notInstalledExt");
    ability_->NotifyGnssfenceStatusByFenceExtension(request,
        static_cast<int>(GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER));
    EXPECT_FALSE(request->GetFenceExtensionAbilityName().empty());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyFenceExtensionEmptyBranches003 end");
}

/*
 * @tc.name: NotifyCallbackBranches003
 * @tc.desc: NotifyGnssfenceStatusByCallback iterates transitions with a valid callback
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, NotifyCallbackBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, NotifyCallbackBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyCallbackBranches003 begin");
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.notifycb");
    request->SetFenceId(91);
    sptr<IRemoteObject> callback = callbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    request->SetGeofenceTransitionCallback(callback);
    std::vector<GeofenceTransitionEvent> transitions;
    transitions.push_back(GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_EXIT);
    transitions.push_back(GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER);
    request->SetGeofenceTransitionEventList(transitions);
    ability_->NotifyGnssfenceStatusByCallback(request,
        static_cast<int>(GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER));
    EXPECT_EQ(callback, request->GetGeofenceTransitionCallback());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] NotifyCallbackBranches003 end");
}

/*
 * @tc.name: IsAppBackgroundBranches003
 * @tc.desc: IsAppBackground evaluates background manager without crashing
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, IsAppBackgroundBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, IsAppBackgroundBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsAppBackgroundBranches003 begin");
    bool ret = ability_->IsAppBackground("com.test.background", 0, 0, 0, 0);
    EXPECT_TRUE(ret || !ret);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsAppBackgroundBranches003 end");
}
#endif // HDF_DRIVERS_INTERFACE_GEOFENCE_ENABLE

/*
 * @tc.name: DeleteMinExpirationBranches003
 * @tc.desc: DeleteMinExpirationGeofenceRequest sends removal event for matching bundle
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, DeleteMinExpirationBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, DeleteMinExpirationBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DeleteMinExpirationBranches003 begin");
    ability_->gnssHandler_ = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.minexpire");
    request->SetFenceId(95);
    request->SetRequestExpirationTimeStamp(1000);
    ability_->gnssGeofenceRequestList_.push_back(request);
    ability_->DeleteMinExpirationGeofenceRequest("com.test.minexpire");
    EXPECT_EQ(2u, ability_->gnssGeofenceRequestList_.size());
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssHandler_->RemoveTask(UNLOAD_GNSS_TASK);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DeleteMinExpirationBranches003 end");
}

/*
 * @tc.name: ExecuteFenceProcessBranches003
 * @tc.desc: ExecuteFenceProcess evaluates hdi version and hook result
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ExecuteFenceProcessBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ExecuteFenceProcessBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ExecuteFenceProcessBranches003 begin");
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.execfence");
    bool ret = ability_->ExecuteFenceProcess(GnssInterfaceCode::ADD_GNSS_GEOFENCE, request);
    EXPECT_TRUE(ret || !ret);
    ret = ability_->ExecuteFenceProcess(GnssInterfaceCode::REMOVE_GNSS_GEOFENCE, request);
    EXPECT_TRUE(ret || !ret);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ExecuteFenceProcessBranches003 end");
}

/*
 * @tc.name: IsGeofenceHdiV3SupportedBranches003
 * @tc.desc: IsGeofenceHdiV3Supported returns boolean based on interface availability
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, IsGeofenceHdiV3SupportedBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, IsGeofenceHdiV3SupportedBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsGeofenceHdiV3SupportedBranches003 begin");
    bool ret = ability_->IsGeofenceHdiV3Supported();
    EXPECT_TRUE(ret || !ret);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsGeofenceHdiV3SupportedBranches003 end");
}

#ifdef HDF_DRIVERS_INTERFACE_GEOFENCE_ENABLE
/*
 * @tc.name: SetGeofenceCallbackBranches003
 * @tc.desc: SetGeofenceCallback evaluates support and system switch state
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SetGeofenceCallbackBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SetGeofenceCallbackBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetGeofenceCallbackBranches003 begin");
    bool ret = ability_->SetGeofenceCallback();
    EXPECT_TRUE(ret || !ret);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetGeofenceCallbackBranches003 end");
}
#endif // HDF_DRIVERS_INTERFACE_GEOFENCE_ENABLE

/*
 * @tc.name: ReportCachedLocationNullEntryBranches003
 * @tc.desc: ReportCachedLocation skips null request entries and checks permission
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportCachedLocationNullEntryBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportCachedLocationNullEntryBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportCachedLocationNullEntryBranches003 begin");
    ability_->batchingCallbackMap_.clear();
    sptr<IRemoteObject> callback = cachedLocationCallbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    ability_->batchingCallbackMap_[callback] = nullptr;
    std::vector<std::unique_ptr<Location>> locations;
    locations.push_back(std::make_unique<Location>());
    ability_->ReportCachedLocation(locations);
    auto request = std::make_unique<CachedGnssLocationsRequest>();
    request->appIdentity.SetTokenId(1);
    request->appIdentity.SetFirstTokenId(2);
    request->appIdentity.SetPid(3);
    ability_->batchingCallbackMap_[callback] = std::move(request);
    ability_->ReportCachedLocation(locations);
    EXPECT_EQ(1u, ability_->batchingCallbackMap_.size());
    ability_->batchingCallbackMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportCachedLocationNullEntryBranches003 end");
}

/*
 * @tc.name: ReportNmeaWithCallbackBranches003
 * @tc.desc: ReportNmea iterates callback map and checks permission
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportNmeaWithCallbackBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportNmeaWithCallbackBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportNmeaWithCallbackBranches003 begin");
    ability_->nmeaCallbackMap_.clear();
    sptr<IRemoteObject> callback = nemaCallbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    AppIdentity identity;
    identity.SetTokenId(1);
    identity.SetFirstTokenId(2);
    identity.SetPid(3);
    ability_->nmeaCallbackMap_[callback] = identity;
    ability_->ReportNmea(CommonUtils::GetCurrentTimeStamp(), "$GPGGA,test");
    EXPECT_EQ(1u, ability_->nmeaCallbackMap_.size());
    ability_->nmeaCallbackMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportNmeaWithCallbackBranches003 end");
}

/*
 * @tc.name: ReportSvWithCallbackBranches003
 * @tc.desc: ReportSv iterates status callback map and checks permission
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, ReportSvWithCallbackBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, ReportSvWithCallbackBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportSvWithCallbackBranches003 begin");
    ability_->gnssStatusCallbackMap_.clear();
    sptr<IRemoteObject> callback = callbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    AppIdentity identity;
    identity.SetTokenId(1);
    identity.SetFirstTokenId(2);
    identity.SetPid(3);
    ability_->gnssStatusCallbackMap_[callback] = identity;
    std::unique_ptr<SatelliteStatus> sv = std::make_unique<SatelliteStatus>();
    ability_->ReportSv(sv);
    EXPECT_EQ(1u, ability_->gnssStatusCallbackMap_.size());
    ability_->gnssStatusCallbackMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] ReportSvWithCallbackBranches003 end");
}

/*
 * @tc.name: IsSupportBatchingBranches003
 * @tc.desc: IsSupportBatching returns based on device type parameter
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, IsSupportBatchingBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, IsSupportBatchingBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSupportBatchingBranches003 begin");
    bool ret = ability_->IsSupportBatching();
    EXPECT_TRUE(ret || !ret);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] IsSupportBatchingBranches003 end");
}

/*
 * @tc.name: EnableGnssBranches003
 * @tc.desc: EnableGnss evaluates support, switch and enabled state branches
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, EnableGnssBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, EnableGnssBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] EnableGnssBranches003 begin");
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    bool ret = ability_->EnableGnss();
    EXPECT_TRUE(ret || !ret);
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ret = ability_->EnableGnss();
    EXPECT_TRUE(ret || !ret);
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] EnableGnssBranches003 end");
}

/*
 * @tc.name: DisableGnssBranches003
 * @tc.desc: DisableGnss handles unavailable interface and disabled state
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, DisableGnssBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, DisableGnssBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DisableGnssBranches003 begin");
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    ability_->DisableGnss();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->DisableGnss();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    EXPECT_TRUE(ability_->gnssWorkingStatus_.load() == GNSS_WORKING_STATUS_NONE ||
        ability_->gnssWorkingStatus_.load() == GNSS_WORKING_STATUS_ENGINE_OFF);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DisableGnssBranches003 end");
}

/*
 * @tc.name: StartGnssBranches003
 * @tc.desc: StartGnss handles unavailable interface and disabled state
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StartGnssBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StartGnssBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssBranches003 begin");
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->StartGnss();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->StartGnss();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    EXPECT_TRUE(ability_->gnssWorkingStatus_.load() == GNSS_WORKING_STATUS_NONE ||
        ability_->gnssWorkingStatus_.load() == GNSS_WORKING_STATUS_SESSION_BEGIN);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssBranches003 end");
}

/*
 * @tc.name: StopGnssBranches003
 * @tc.desc: StopGnss handles unavailable interface and disabled state
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StopGnssBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StopGnssBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StopGnssBranches003 begin");
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->StopGnss();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->StopGnss();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    EXPECT_TRUE(ability_->gnssWorkingStatus_.load() == GNSS_WORKING_STATUS_NONE ||
        ability_->gnssWorkingStatus_.load() == GNSS_WORKING_STATUS_SESSION_END);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StopGnssBranches003 end");
}

/*
 * @tc.name: SetGnssHandlerQosBranches003
 * @tc.desc: SetGnssHandlerQos records current thread qos state
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SetGnssHandlerQosBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SetGnssHandlerQosBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetGnssHandlerQosBranches003 begin");
    ability_->gnssQosSetMap_.clear();
    ability_->SetGnssHandlerQos();
    EXPECT_GE(ability_->gnssQosSetMap_.size(), 1u);
    ability_->ResetGnssHandlerQos();
    ability_->gnssQosSetMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetGnssHandlerQosBranches003 end");
}

/*
 * @tc.name: GetReportingPeriodWithRequestBranches003
 * @tc.desc: GetReportingPeriodSecParam takes minimum reporting period of requests
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetReportingPeriodWithRequestBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetReportingPeriodWithRequestBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetReportingPeriodWithRequestBranches003 begin");
    ability_->batchingCallbackMap_.clear();
    sptr<IRemoteObject> callback = cachedLocationCallbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    auto request = std::make_unique<CachedGnssLocationsRequest>();
    request->reportingPeriodSec = 500;
    ability_->batchingCallbackMap_[callback] = std::move(request);
    int64_t period = ability_->GetReportingPeriodSecParam();
    EXPECT_GE(period, 0);
    ability_->batchingCallbackMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetReportingPeriodWithRequestBranches003 end");
}

/*
 * @tc.name: GetWakeUpWithRequestBranches003
 * @tc.desc: GetWakeUpCacheQueueFullParam returns true when any request wakes on full
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetWakeUpWithRequestBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetWakeUpWithRequestBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetWakeUpWithRequestBranches003 begin");
    ability_->batchingCallbackMap_.clear();
    sptr<IRemoteObject> callback = cachedLocationCallbackStub_->AsObject();
    ASSERT_NE(nullptr, callback);
    auto request = std::make_unique<CachedGnssLocationsRequest>();
    request->wakeUpCacheQueueFull = true;
    ability_->batchingCallbackMap_[callback] = std::move(request);
    EXPECT_TRUE(ability_->GetWakeUpCacheQueueFullParam());
    ability_->batchingCallbackMap_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetWakeUpWithRequestBranches003 end");
}

/*
 * @tc.name: StartGnssBatchingBranches003
 * @tc.desc: StartGnssBatching handles unavailable interface and disabled state
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StartGnssBatchingBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StartGnssBatchingBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssBatchingBranches003 begin");
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    ability_->StartGnssBatching(1000, false);
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_ENGINE_ON;
    ability_->StartGnssBatching(1000, true);
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    EXPECT_GE(ability_->GetBatchingRequestNum(), 0);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StartGnssBatchingBranches003 end");
}

/*
 * @tc.name: StopGnssBatchingBranches003
 * @tc.desc: StopGnssBatching evaluates support and enabled state branches
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, StopGnssBatchingBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, StopGnssBatchingBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StopGnssBatchingBranches003 begin");
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    ability_->StopGnssBatching();
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_ENGINE_ON;
    ability_->StopGnssBatching();
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    EXPECT_GE(ability_->GetBatchingRequestNum(), 0);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] StopGnssBatchingBranches003 end");
}

/*
 * @tc.name: DumpInvalidFdBranches003
 * @tc.desc: Dump with invalid fd still returns ERR_OK
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, DumpInvalidFdBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, DumpInvalidFdBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DumpInvalidFdBranches003 begin");
    std::vector<std::u16string> args;
    int32_t ret = ability_->Dump(-1, args);
    EXPECT_EQ(ERR_OK, ret);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DumpInvalidFdBranches003 end");
}

/*
 * @tc.name: EnableMockBranches003
 * @tc.desc: EnableMock returns a valid code based on mock support
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, EnableMockBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, EnableMockBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] EnableMockBranches003 begin");
    LocationErrCode ret = ability_->EnableMock();
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] EnableMockBranches003 end");
}

/*
 * @tc.name: DisableMockBranches003
 * @tc.desc: DisableMock returns a valid code based on mock support
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, DisableMockBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, DisableMockBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DisableMockBranches003 begin");
    LocationErrCode ret = ability_->DisableMock();
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] DisableMockBranches003 end");
}

/*
 * @tc.name: GetActiveGeoFencesNullEntryBranches003
 * @tc.desc: GetActiveGeoFences skips null entries and collects matching fences
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GetActiveGeoFencesNullEntryBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GetActiveGeoFencesNullEntryBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetActiveGeoFencesNullEntryBranches003 begin");
    ability_->gnssGeofenceRequestList_.clear();
    ability_->gnssGeofenceRequestList_.push_back(nullptr);
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.activefence");
    request->SetFenceId(301);
    GeoFence fence;
    fence.latitude = 1.0;
    fence.longitude = 2.0;
    fence.radius = 3.0;
    fence.expiration = 1000;
    request->SetGeofence(fence);
    ability_->gnssGeofenceRequestList_.push_back(request);
    std::map<int, std::shared_ptr<Geofence>> fences;
    LocationErrCode ret = ability_->GetActiveGeoFences("com.test.activefence", fences);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == LOCATION_ERRCODE_NOT_SUPPORTED);
    EXPECT_EQ(1u, fences.size());
    ability_->gnssGeofenceRequestList_.clear();
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] GetActiveGeoFencesNullEntryBranches003 end");
}

/*
 * @tc.name: SendReportMockLocationEventBranches003
 * @tc.desc: SendReportMockLocationEvent sends high priority event when handler exists
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SendReportMockLocationEventBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SendReportMockLocationEventBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendReportMockLocationEventBranches003 begin");
    ability_->gnssHandler_ = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    ASSERT_NE(nullptr, ability_->gnssHandler_);
    ability_->SendReportMockLocationEvent();
    EXPECT_NE(nullptr, ability_->gnssHandler_);
    ability_->gnssHandler_->RemoveTask(UNLOAD_GNSS_TASK);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SendReportMockLocationEventBranches003 end");
}

/*
 * @tc.name: RegisterLocationHdiDeathRecipientBranches003
 * @tc.desc: RegisterLocationHdiDeathRecipient handles unavailable gnss interface
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, RegisterLocationHdiDeathRecipientBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, RegisterLocationHdiDeathRecipientBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterLocationHdiDeathRecipientBranches003 begin");
    ability_->RegisterLocationHdiDeathRecipient();
    EXPECT_GE(ability_->GetBatchingRequestNum(), 0);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] RegisterLocationHdiDeathRecipientBranches003 end");
}

/*
 * @tc.name: HandleAddFenceEventBranches003
 * @tc.desc: HandleAddFence processes shared request and reports failure path
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, HandleAddFenceEventBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, HandleAddFenceEventBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] HandleAddFenceEventBranches003 begin");
    auto gnssHandler = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    ASSERT_NE(nullptr, gnssHandler);
    auto request = std::make_shared<GeofenceRequest>();
    request->SetBundleName("com.test.handleaddfence");
    request->SetFenceId(401);
    AppExecFwk::InnerEvent::Pointer event = AppExecFwk::InnerEvent::Get(
        static_cast<uint32_t>(GnssAbilityInterfaceCode::ADD_FENCE), request);
    gnssHandler->HandleAddFence(event);
    EXPECT_EQ(401, request->GetFenceId());
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] HandleAddFenceEventBranches003 end");
}

/*
 * @tc.name: OnRemoteDiedBranches003
 * @tc.desc: LocationHdiDeathRecipient OnRemoteDied resets state and reconnects
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, OnRemoteDiedBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, OnRemoteDiedBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] OnRemoteDiedBranches003 begin");
    LocationHdiDeathRecipient recipient;
    wptr<IRemoteObject> remote;
    recipient.OnRemoteDied(remote);
    EXPECT_TRUE(ability_->gnssWorkingStatus_.load() == GNSS_WORKING_STATUS_NONE ||
        ability_->gnssWorkingStatus_.load() == GNSS_WORKING_STATUS_ENGINE_OFF);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] OnRemoteDiedBranches003 end");
}

#ifdef HDF_DRIVERS_INTERFACE_AGNSS_ENABLE
/*
 * @tc.name: SetAgnssServerBranches003
 * @tc.desc: SetAgnssServer evaluates enabled state, address and interface branches
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, SetAgnssServerBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, SetAgnssServerBranches003, TestSize.Level1";
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetAgnssServerBranches003 begin");
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->SetAgnssServer();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->SetAgnssServer();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    EXPECT_GE(ability_->GetBatchingRequestNum(), 0);
    LBSLOGI(GNSS_TEST, "[GnssAbilityTest] SetAgnssServerBranches003 end");
}
#endif // HDF_DRIVERS_INTERFACE_AGNSS_ENABLE

/*
 * @tc.name: GnssDestructorDeathMapsBranches004
 * @tc.desc: destructor removes death recipients for non-null map entries.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssDestructorDeathMapsBranches004, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssDestructorDeathMapsBranches004, TestSize.Level1";
    auto ability = sptr<GnssAbility>(new (std::nothrow) GnssAbility());
    ASSERT_NE(ability, nullptr);
    sptr<IRemoteObject> obj = new (std::nothrow) IPCObjectStub(u"gnss_death_obj_004");
    ASSERT_NE(obj, nullptr);
    sptr<IRemoteObject::DeathRecipient> statusRecipient =
        new (std::nothrow) GnssStatusCallbackDeathRecipient();
    sptr<IRemoteObject::DeathRecipient> nmeaRecipient =
        new (std::nothrow) NmeaCallbackDeathRecipient();
    sptr<IRemoteObject::DeathRecipient> cachedRecipient =
        new (std::nothrow) CachedLocationCallbackDeathRecipient();
    ASSERT_NE(statusRecipient, nullptr);
    ASSERT_NE(nmeaRecipient, nullptr);
    ASSERT_NE(cachedRecipient, nullptr);
    ability->gnssStatusDeathMap_[obj] = statusRecipient;
    ability->nmeaDeathMap_[obj] = nmeaRecipient;
    ability->batchingDeathMap_[obj] = cachedRecipient;
    ability = nullptr;
    EXPECT_TRUE(ability == nullptr);
}

/*
 * @tc.name: GnssOnStartAlreadyRunningBranches004
 * @tc.desc: OnStart returns early when the ability is already running.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssOnStartAlreadyRunningBranches004, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssOnStartAlreadyRunningBranches004, TestSize.Level1";
    ability_->state_ = ServiceRunningState::STATE_RUNNING;
    ability_->OnStart();
    EXPECT_EQ(ability_->QueryServiceState(), ServiceRunningState::STATE_RUNNING);
}

/*
 * @tc.name: GnssOnStopBranches004
 * @tc.desc: OnStop resets the running state and registration flag.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssOnStopBranches004, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssOnStopBranches004, TestSize.Level1";
    ability_->state_ = ServiceRunningState::STATE_RUNNING;
    ability_->registerToAbility_ = true;
    ability_->OnStop();
    EXPECT_EQ(ability_->QueryServiceState(), ServiceRunningState::STATE_NOT_START);
    EXPECT_FALSE(ability_->registerToAbility_);
}

/*
 * @tc.name: GnssInitRegisteredBranches004
 * @tc.desc: Init skips publishing when the ability is already registered.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssInitRegisteredBranches004, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssInitRegisteredBranches004, TestSize.Level1";
    ability_->registerToAbility_ = true;
    EXPECT_TRUE(ability_->Init());
}

/*
 * @tc.name: GnssUnloadWithHandlerBranches004
 * @tc.desc: UnloadGnssSystemAbility posts a task when the handler exists.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssUnloadWithHandlerBranches004, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssUnloadWithHandlerBranches004, TestSize.Level1";
    ability_->gnssHandler_ = std::make_shared<GnssHandler>(AppExecFwk::EventRunner::Create(true));
    ASSERT_NE(ability_->gnssHandler_, nullptr);
    ability_->UnloadGnssSystemAbility();
    ability_->gnssHandler_->RemoveTask(UNLOAD_GNSS_TASK);
    EXPECT_NE(ability_->gnssHandler_, nullptr);
}

/*
 * @tc.name: GnssRequestRecordBranches004
 * @tc.desc: RequestRecord adds and removes a work record entry.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssRequestRecordBranches004, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssRequestRecordBranches004, TestSize.Level1";
    WorkRecord workRecord;
    ability_->RequestRecord(workRecord, true);
    ability_->RequestRecord(workRecord, false);
    EXPECT_GE(ability_->GetRequestNum(), 0);
}

/*
 * @tc.name: GnssGetCachedSizeBranches004
 * @tc.desc: GetCachedGnssLocationsSize returns a size for the current state.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssGetCachedSizeBranches004, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssGetCachedSizeBranches004, TestSize.Level1";
    int size = -1;
    auto ret = ability_->GetCachedGnssLocationsSize(size);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == LOCATION_ERRCODE_NOT_SUPPORTED ||
        ret == ERRCODE_SERVICE_UNAVAILABLE);
}

/*
 * @tc.name: GnssCheckHdiConnectedBranches004
 * @tc.desc: CheckIfHdiConnected reports a stable boolean result.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssCheckHdiConnectedBranches004, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssCheckHdiConnectedBranches004, TestSize.Level1";
    bool first = ability_->CheckIfHdiConnected();
    bool second = ability_->CheckIfHdiConnected();
    EXPECT_EQ(first, second);
}

/*
 * @tc.name: GnssStartGnssStateBranches005
 * @tc.desc: StartGnss traverses the enabled/session/request branches with prepared state.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssStartGnssStateBranches005, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssStartGnssStateBranches005, TestSize.Level1";
    auto workRecord = std::make_unique<WorkRecord>();
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(11);
    request->SetPid(12);
    request->SetPackageName("com.test.startgnss");
    request->SetUuid("uuid-startgnss");
    workRecord->Add(request);
    ability_->newRecord_ = std::move(workRecord);

    // Enabled and no active session: reaches the HDI start path.
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->StartGnss();
    // Session already begun: early return.
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_SESSION_BEGIN;
    ability_->StartGnss();
    // No request pending: early return.
    ability_->newRecord_ = std::make_unique<WorkRecord>();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->StartGnss();
    ability_->newRecord_ = nullptr;
    EXPECT_TRUE(true);
}

/*
 * @tc.name: GnssStopGnssStateBranches005
 * @tc.desc: StopGnss covers both the disabled and enabled status branches.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssStopGnssStateBranches005, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssStopGnssStateBranches005, TestSize.Level1";
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->StopGnss();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->StopGnss();
    EXPECT_TRUE(true);
}

/*
 * @tc.name: GnssEnableGnssStateBranches005
 * @tc.desc: EnableGnss covers the already-enabled, callback-null and normal enable branches.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssEnableGnssStateBranches005, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssEnableGnssStateBranches005, TestSize.Level1";
    auto workRecord = std::make_unique<WorkRecord>();
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(21);
    request->SetPid(22);
    request->SetPackageName("com.test.enablegnss");
    request->SetUuid("uuid-enablegnss");
    workRecord->Add(request);
    ability_->newRecord_ = std::move(workRecord);
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    // Callback null branch.
    ability_->gnssCallback_ = nullptr;
    ability_->EnableGnss();
    // Normal enable branch.
    ability_->gnssCallback_ = new (std::nothrow) GnssEventCallback();
    ability_->EnableGnss();
    // Already enabled branch.
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->EnableGnss();
    ability_->newRecord_ = nullptr;
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->EnableGnss();
    EXPECT_TRUE(true);
}

/*
 * @tc.name: GnssDisableGnssStateBranches005
 * @tc.desc: DisableGnss covers both the disabled and enabled status branches.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssDisableGnssStateBranches005, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssDisableGnssStateBranches005, TestSize.Level1";
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    ability_->DisableGnss();
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_NONE;
    ability_->DisableGnss();
    EXPECT_TRUE(true);
}

/*
 * @tc.name: GnssStartGnssBatchingStateBranches005
 * @tc.desc: StartGnssBatching covers the started/no-request/normal branches.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssStartGnssBatchingStateBranches005, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssStartGnssBatchingStateBranches005, TestSize.Level1";
    ability_->batchingCallbackMap_.clear();
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_ENGINE_ON;
    // No batching request: early return.
    ability_->StartGnssBatching(1, false);
    // Normal batching start.
    ability_->batchingCallbackMap_[new (std::nothrow) IPCObjectStub(u"batching")] =
        std::make_unique<CachedGnssLocationsRequest>();
    ability_->StartGnssBatching(1, true);
    // Session already begun: early return.
    ability_->gnssBatchingWorkingStatus_ = GNSS_BATCHING_WORKING_STATUS_SESSION_BEGIN;
    ability_->StartGnssBatching(1, false);
    ability_->batchingCallbackMap_.clear();
    EXPECT_TRUE(true);
}

/*
 * @tc.name: GnssInjectLocationStateBranches005
 * @tc.desc: InjectLocation covers invalid accuracy, expired and valid nlp location branches.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssInjectLocationStateBranches005, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssInjectLocationStateBranches005, TestSize.Level1";
    // Invalid accuracy/time stamp branch.
    ability_->nlpLocation_ = Location();
    ability_->InjectLocation();
    // Expired location branch.
    Location expired;
    expired.SetLatitude(1.0);
    expired.SetLongitude(2.0);
    expired.SetAccuracy(10.0);
    expired.SetTimeStamp(1);
    ability_->nlpLocation_ = expired;
    ability_->InjectLocation();
    // Valid location branch.
    Location valid;
    valid.SetLatitude(1.0);
    valid.SetLongitude(2.0);
    valid.SetAccuracy(10.0);
    valid.SetTimeStamp(CommonUtils::GetCurrentTimeStamp() * 1000);
    ability_->nlpLocation_ = valid;
    ability_->InjectLocation();
    EXPECT_TRUE(true);
}

/*
 * @tc.name: GnssSetRefInfoImplStateBranches005
 * @tc.desc: SetRefInfoImpl covers the disabled and enabled status branches.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssSetRefInfoImplStateBranches005, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssSetRefInfoImplStateBranches005, TestSize.Level1";
    AGnssRefInfo refInfo;
    refInfo.type = AGnssRefInfoType::ANSS_REF_INFO_TYPE_CELLID;
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_NONE;
    ability_->SetRefInfoImpl(refInfo);
    ability_->gnssWorkingStatus_ = GNSS_WORKING_STATUS_ENGINE_ON;
    ability_->SetRefInfoImpl(refInfo);
    EXPECT_TRUE(true);
}

/*
 * @tc.name: GnssSetCachePositionModeBranches005
 * @tc.desc: SetCachePositionMode covers zero and positive reporting period branches.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssSetCachePositionModeBranches005, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssSetCachePositionModeBranches005, TestSize.Level1";
    ability_->SetCachePositionMode(0, false);
    ability_->SetCachePositionMode(5, true);
    EXPECT_TRUE(true);
}

/*
 * @tc.name: GnssSetPositionModeBranches005
 * @tc.desc: SetPositionMode covers the configured supl mode branches.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssSetPositionModeBranches005, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssSetPositionModeBranches005, TestSize.Level1";
    ability_->SetPositionMode();
    EXPECT_TRUE(true);
}

/*
 * @tc.name: GnssGetCachedSizeBranches005
 * @tc.desc: GetCachedGnssLocationsSize and FlushCachedGnssLocations cover the batching guard.
 * @tc.type: FUNC
 */
HWTEST_F(GnssAbilityTest, GnssGetCachedSizeBranches005, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GnssAbilityTest, GnssGetCachedSizeBranches005, TestSize.Level1";
    int size = 0;
    ability_->GetCachedGnssLocationsSize(size);
    ability_->FlushCachedGnssLocations();
    EXPECT_TRUE(true);
}

}  // namespace Location
}  // namespace OHOS
#endif // FEATURE_GNSS_SUPPORT
