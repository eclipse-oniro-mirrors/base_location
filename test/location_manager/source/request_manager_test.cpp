/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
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

#include "request_manager_test.h"

#include "accesstoken_kit.h"
#include "app_mgr_constants.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"

#include "i_locator_callback.h"
#define private public
#include "locator_ability.h"
#undef private
#include "locator_callback_host.h"
#include "request.h"
#include "request_config.h"
#include "permission_manager.h"
#include "locator_callback_proxy.h"

using namespace testing::ext;

namespace OHOS {
namespace Location {
const int32_t LOCATION_PERM_NUM = 5;
const int UNKNOWN_PRIORITY = 0x01FF;
const int UNKNOWN_SCENE = 0x02FF;
void RequestManagerTest::SetUp()
{
    MockNativePermission();
    requestManager_ = RequestManager::GetInstance();
    EXPECT_NE(nullptr, requestManager_);
    request_ = std::make_shared<Request>();
    EXPECT_NE(nullptr, request_);
    request_->SetUid(SYSTEM_UID);
    request_->SetPid(0);
    request_->SetTokenId(tokenId_);
    request_->SetFirstTokenId(0);
    request_->SetPackageName("RequestManagerTest");
    request_->SetRequesting(true);
    auto requestConfig = std::make_unique<RequestConfig>();
    EXPECT_NE(nullptr, requestConfig);
    requestConfig->SetPriority(PRIORITY_FAST_FIRST_FIX);
    requestConfig->SetFixNumber(0);
    request_->SetRequestConfig(*requestConfig);
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(locatorCallbackHost);
    request_->SetLocatorCallBack(callback);
}

void RequestManagerTest::TearDown()
{
    requestManager_ = nullptr;
}

void RequestManagerTest::MockNativePermission()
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
        .processName = "RequestManagerTest",
        .aplStr = "system_basic",
    };
    tokenId_ = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId_);
    Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
}

void RequestManagerTest::FillRequestField(std::shared_ptr<Request>& request)
{
    request->SetUid(SYSTEM_UID);
    request->SetPid(0);
    request->SetTokenId(0);
    request->SetFirstTokenId(0);
    request->SetPackageName("pkg.name");
    std::unique_ptr<RequestConfig> requestConfig =
        std::make_unique<RequestConfig>();
    request->SetRequestConfig(*requestConfig);
    request->SetRequesting(false);
    std::unique_ptr<Location> location = std::make_unique<Location>();
    request->SetLastLocation(location);
    request->SetLocationPermState(true);
    request->SetBackgroundPermState(true);
    request->SetApproximatelyPermState(true);
}

void RequestManagerTest::VerifyRequestField(std::shared_ptr<Request>& request)
{
    EXPECT_EQ(SYSTEM_UID, request->GetUid());
    EXPECT_EQ(0, request->GetPid());
    EXPECT_EQ(0, request->GetTokenId());
    EXPECT_EQ(0, request->GetFirstTokenId());
    EXPECT_EQ("pkg.name", request->GetPackageName());
    EXPECT_NE(nullptr, request->GetRequestConfig());
    request->GetLocatorCallBack();
    EXPECT_EQ(false, request->GetIsRequesting());
    EXPECT_NE(nullptr, request->GetLastLocation());
    EXPECT_EQ(true, request->GetLocationPermState());
    EXPECT_EQ(true, request->GetBackgroundPermState());
    EXPECT_EQ(true, request->GetApproximatelyPermState());
}

HWTEST_F(RequestManagerTest, InitSystemListeners001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, InitSystemListeners001, TestSize.Level0";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] InitSystemListeners001 begin");
    EXPECT_EQ(true, requestManager_->InitSystemListeners());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] InitSystemListeners001 end");
}

HWTEST_F(RequestManagerTest, HandleStartAndStopLocating001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, HandleStartAndStopLocating001, TestSize.Level0";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandleStartAndStopLocating001 begin");
    ASSERT_TRUE(requestManager_ != nullptr);
    requestManager_->HandleStartLocating(request_);
    requestManager_->HandleStopLocating(nullptr); // can't stop locating

    requestManager_->HandleStartLocating(request_); // can start locating
    requestManager_->HandleStopLocating(callback_); // can stop locating

    requestManager_->HandleStartLocating(request_);
    requestManager_->HandleStopLocating(callback_);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandleStartAndStopLocating001 end");
}

HWTEST_F(RequestManagerTest, HandleStartAndStopLocating002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, HandleStartAndStopLocating002, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandleStartAndStopLocating002 begin");
    ASSERT_TRUE(requestManager_ != nullptr);
    std::shared_ptr<Request> request = std::make_shared<Request>();

    request->SetUid(SYSTEM_UID);
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetFirstTokenId(0);
    request->SetPackageName("RequestManagerTest");
    auto requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetPriority(PRIORITY_FAST_FIRST_FIX);
    requestConfig->SetFixNumber(0);
    request->SetRequestConfig(*requestConfig);
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    auto callback = sptr<ILocatorCallback>(locatorCallbackHost);
    request->SetLocatorCallBack(callback);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandleStartAndStopLocating002 end");
}

HWTEST_F(RequestManagerTest, HandlePowerSuspendChanged001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, HandlePowerSuspendChanged001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandlePowerSuspendChanged001 begin");
    requestManager_->UpdateRequestRecord(request_, true);
    EXPECT_EQ(true, requestManager_->IsUidInProcessing(SYSTEM_UID));
    int32_t state1 = static_cast<int32_t>(AppExecFwk::ApplicationState::APP_STATE_FOREGROUND);
    requestManager_->HandlePowerSuspendChanged(request_->GetPid(),
        request_->GetUid(), state1);
    int32_t state2 = static_cast<int32_t>(AppExecFwk::ApplicationState::APP_STATE_BACKGROUND);
    requestManager_->HandlePowerSuspendChanged(request_->GetPid(),
        request_->GetUid(), state2);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandlePowerSuspendChanged001 end");
}

HWTEST_F(RequestManagerTest, HandlePowerSuspendChanged002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, HandlePowerSuspendChanged002, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandlePowerSuspendChanged002 begin");
    ASSERT_TRUE(requestManager_ != nullptr);
    requestManager_->UpdateRequestRecord(request_, false);
    EXPECT_EQ(true, requestManager_->IsUidInProcessing(SYSTEM_UID));

    int32_t state1 = static_cast<int32_t>(AppExecFwk::ApplicationState::APP_STATE_FOREGROUND);
    requestManager_->HandlePowerSuspendChanged(request_->GetPid(),
        request_->GetUid(), state1);
    int32_t state2 = static_cast<int32_t>(AppExecFwk::ApplicationState::APP_STATE_BACKGROUND);
    requestManager_->HandlePowerSuspendChanged(request_->GetPid(),
        request_->GetUid(), state2);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandlePowerSuspendChanged002 end");
}

HWTEST_F(RequestManagerTest, HandlePowerSuspendChanged003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, HandlePowerSuspendChanged003, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandlePowerSuspendChanged003 begin");
    ASSERT_TRUE(requestManager_ != nullptr);
    requestManager_->UpdateRequestRecord(request_, false);
    EXPECT_EQ(true, requestManager_->IsUidInProcessing(SYSTEM_UID));

    int32_t state1 = static_cast<int32_t>(AppExecFwk::ApplicationState::APP_STATE_FOREGROUND);
    requestManager_->HandlePowerSuspendChanged(request_->GetPid() + 1,
        request_->GetUid(), state1);
    int32_t state2 = static_cast<int32_t>(AppExecFwk::ApplicationState::APP_STATE_BACKGROUND);
    requestManager_->HandlePowerSuspendChanged(request_->GetPid() + 1,
        request_->GetUid(), state2);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandlePowerSuspendChanged003 end");
}

HWTEST_F(RequestManagerTest, HandlePowerSuspendChanged004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, HandlePowerSuspendChanged004, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandlePowerSuspendChanged004 begin");
    ASSERT_TRUE(requestManager_ != nullptr);
    requestManager_->UpdateRequestRecord(request_, false);
    EXPECT_EQ(true, requestManager_->IsUidInProcessing(SYSTEM_UID));

    int32_t state1 = static_cast<int32_t>(AppExecFwk::ApplicationState::APP_STATE_FOREGROUND);
    requestManager_->HandlePowerSuspendChanged(request_->GetPid(),
        request_->GetUid() + 1, state1);
    int32_t state2 = static_cast<int32_t>(AppExecFwk::ApplicationState::APP_STATE_BACKGROUND);
    requestManager_->HandlePowerSuspendChanged(request_->GetPid(),
        request_->GetUid() + 1, state2);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandlePowerSuspendChanged004 end");
}

HWTEST_F(RequestManagerTest, UpdateRequestRecord001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, UpdateRequestRecord001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] UpdateRequestRecord001 begin");
    requestManager_->UpdateRequestRecord(request_, true); // uid = 1000 should be added to runningUids
    EXPECT_EQ(true, requestManager_->IsUidInProcessing(SYSTEM_UID));
    requestManager_->UpdateRequestRecord(request_, false); // uid = 1000 should be removed from runningUids
    EXPECT_EQ(true, requestManager_->IsUidInProcessing(SYSTEM_UID));
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] UpdateRequestRecord001 end");
}

HWTEST_F(RequestManagerTest, UpdateUsingPermissionTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, UpdateUsingPermissionTest001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] UpdateUsingPermissionTest001 begin");
    ASSERT_TRUE(requestManager_ != nullptr);
    requestManager_->UpdateUsingPermission(nullptr, true);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] UpdateUsingPermissionTest001 end");
}

HWTEST_F(RequestManagerTest, UpdateUsingPermissionTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, UpdateUsingPermissionTest002, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] UpdateUsingPermissionTest002 begin");
    EXPECT_EQ(false, request_->GetLocationPermState());
    EXPECT_EQ(false, request_->GetBackgroundPermState());
    EXPECT_EQ(false, request_->GetApproximatelyPermState());
    requestManager_->UpdateUsingPermission(request_, true);
    EXPECT_EQ(false, request_->GetLocationPermState());
    EXPECT_EQ(false, request_->GetBackgroundPermState());
    EXPECT_EQ(true, request_->GetApproximatelyPermState());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] UpdateUsingPermissionTest002 end");
}

HWTEST_F(RequestManagerTest, UpdateUsingPermissionTest003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, UpdateUsingPermissionTest003, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] UpdateUsingPermissionTest003 begin");
    requestManager_->UpdateRequestRecord(request_, true);
    EXPECT_EQ(false, request_->GetLocationPermState());
    EXPECT_EQ(false, request_->GetBackgroundPermState());
    EXPECT_EQ(false, request_->GetApproximatelyPermState());
    requestManager_->UpdateUsingPermission(request_, true);
    // location permission is not recorded
    EXPECT_EQ(false, request_->GetLocationPermState());
    EXPECT_EQ(false, request_->GetBackgroundPermState());
    // background location permission is not recorded
    EXPECT_EQ(true, request_->GetApproximatelyPermState());

    requestManager_->UpdateRequestRecord(request_, false);
    // location permission is not recorded
    EXPECT_EQ(false, request_->GetLocationPermState());
    // background location permission is not recorded
    EXPECT_EQ(false, request_->GetBackgroundPermState());
    EXPECT_EQ(true, request_->GetApproximatelyPermState());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] UpdateUsingPermissionTest003 end");
}

HWTEST_F(RequestManagerTest, DeleteRequestRecord001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, DeleteRequestRecord001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] DeleteRequestRecord001 begin");
    auto requests = std::make_shared<std::list<std::shared_ptr<Request>>>();
    std::shared_ptr<Request> request = std::make_shared<Request>();
    requests->push_back(request);
    requestManager_->DeleteRequestRecord(requests);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] DeleteRequestRecord001 end");
}

HWTEST_F(RequestManagerTest, RequestTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RequestTest001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestTest001 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    FillRequestField(request);
    VerifyRequestField(request);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestTest001 end");
}

HWTEST_F(RequestManagerTest, RequestGetProxyNameTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RequestGetProxyNameTest001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest001 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::shared_ptr<std::list<std::string>> proxyList = nullptr;
    request->GetProxyName(proxyList);
    EXPECT_EQ(nullptr, proxyList);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest001 end");
}

HWTEST_F(RequestManagerTest, RequestGetProxyNameTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RequestGetProxyNameTest002, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest002 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig1 =
        std::make_unique<RequestConfig>();
    requestConfig1->SetScenario(SCENE_NAVIGATION);
    request->SetRequestConfig(*requestConfig1);
    auto proxyList1 = std::make_shared<std::list<std::string>>();
    request->GetProxyName(proxyList1);
    EXPECT_NE(true, proxyList1->empty());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest002 end");
}

HWTEST_F(RequestManagerTest, RequestGetProxyNameTest003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RequestGetProxyNameTest003, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest003 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig2 =
        std::make_unique<RequestConfig>();
    requestConfig2->SetScenario(SCENE_TRAJECTORY_TRACKING);
    request->SetRequestConfig(*requestConfig2);
    auto proxyList2 = std::make_shared<std::list<std::string>>();
    request->GetProxyName(proxyList2);
    EXPECT_NE(true, proxyList2->empty());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest003 end");
}

HWTEST_F(RequestManagerTest, RequestGetProxyNameTest004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RequestGetProxyNameTest004, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest004 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig3 =
        std::make_unique<RequestConfig>();
    requestConfig3->SetScenario(SCENE_CAR_HAILING);
    request->SetRequestConfig(*requestConfig3);
    auto proxyList3 = std::make_shared<std::list<std::string>>();
    request->GetProxyName(proxyList3);
    EXPECT_NE(true, proxyList3->empty());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest004 end");
}

HWTEST_F(RequestManagerTest, RequestGetProxyNameTest005, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RequestGetProxyNameTest005, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest005 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig4 =
        std::make_unique<RequestConfig>();
    requestConfig4->SetScenario(SCENE_DAILY_LIFE_SERVICE);
    request->SetRequestConfig(*requestConfig4);
    auto proxyList4 = std::make_shared<std::list<std::string>>();
    request->GetProxyName(proxyList4);
    EXPECT_NE(true, proxyList4->empty());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest005 end");
}

HWTEST_F(RequestManagerTest, RequestGetProxyNameTest006, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RequestGetProxyNameTest006, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest006 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig5 =
        std::make_unique<RequestConfig>();
    requestConfig5->SetScenario(SCENE_NO_POWER);
    request->SetRequestConfig(*requestConfig5);
    auto proxyList5 = std::make_shared<std::list<std::string>>();
    request->GetProxyName(proxyList5);
    EXPECT_NE(true, proxyList5->empty());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest006 end");
}

HWTEST_F(RequestManagerTest, RequestGetProxyNameTest007, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RequestGetProxyNameTest007, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest007 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig6 =
        std::make_unique<RequestConfig>();
    requestConfig6->SetScenario(SCENE_UNSET);
    requestConfig6->SetPriority(PRIORITY_ACCURACY);
    request->SetRequestConfig(*requestConfig6);
    auto proxyList6 = std::make_shared<std::list<std::string>>();
    request->GetProxyName(proxyList6);
    EXPECT_NE(true, proxyList6->empty());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest007 end");
}

HWTEST_F(RequestManagerTest, RequestGetProxyNameTest008, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RequestGetProxyNameTest008, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest008 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig7 =
        std::make_unique<RequestConfig>();
    requestConfig7->SetScenario(SCENE_UNSET);
    requestConfig7->SetPriority(PRIORITY_LOW_POWER);
    request->SetRequestConfig(*requestConfig7);
    auto proxyList7 = std::make_shared<std::list<std::string>>();
    request->GetProxyName(proxyList7);
    EXPECT_NE(true, proxyList7->empty());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest008 end");
}

HWTEST_F(RequestManagerTest, RequestGetProxyNameTest009, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RequestGetProxyNameTest009, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest009 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig8 =
        std::make_unique<RequestConfig>();
    requestConfig8->SetScenario(SCENE_UNSET);
    requestConfig8->SetPriority(PRIORITY_FAST_FIRST_FIX);
    request->SetRequestConfig(*requestConfig8);
    auto proxyList8 = std::make_shared<std::list<std::string>>();
    request->GetProxyName(proxyList8);
    EXPECT_NE(true, proxyList8->empty());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest009 end");
}

HWTEST_F(RequestManagerTest, RequestGetProxyNameTest010, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RequestGetProxyNameTest010, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest010 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig9 =
        std::make_unique<RequestConfig>();
    requestConfig9->SetScenario(SCENE_UNSET);
    requestConfig9->SetPriority(UNKNOWN_PRIORITY);
    request->SetRequestConfig(*requestConfig9);
    auto proxyList9 = std::make_shared<std::list<std::string>>();
    request->GetProxyName(proxyList9);
    EXPECT_EQ(true, proxyList9->empty());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest010 end");
}

HWTEST_F(RequestManagerTest, RequestGetProxyNameTest011, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RequestGetProxyNameTest011, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest011 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig10 =
        std::make_unique<RequestConfig>();
    requestConfig10->SetScenario(UNKNOWN_SCENE);
    request->SetRequestConfig(*requestConfig10);
    auto proxyList10 = std::make_shared<std::list<std::string>>();
    request->GetProxyName(proxyList10);
    EXPECT_EQ(true, proxyList10->empty());
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RequestGetProxyNameTest011 end");
}

HWTEST_F(RequestManagerTest, HandleChrEvent001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, HandleChrEvent001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandleChrEvent001 begin");
    ASSERT_TRUE(requestManager_ != nullptr);
    std::list<std::shared_ptr<Request>> requests;
    std::shared_ptr<Request> request = std::make_shared<Request>();
    requests.push_back(request);
    requestManager_->HandleChrEvent(requests);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandleChrEvent001 end");
}

HWTEST_F(RequestManagerTest, HandleChrEvent002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, HandleChrEvent002, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandleChrEvent002 begin");
    ASSERT_TRUE(requestManager_ != nullptr);
    std::list<std::shared_ptr<Request>> requests;
    for (int i = 0; i < 25 ; i++) {
        std::shared_ptr<Request> request = std::make_shared<Request>();
        requests.push_back(request);
    }
    requestManager_->HandleChrEvent(requests);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandleChrEvent002 end");
}

HWTEST_F(RequestManagerTest, IsUidInProcessing001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, IsUidInProcessing001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] IsUidInProcessing001 begin");
    ASSERT_TRUE(requestManager_ != nullptr);
    requestManager_->IsUidInProcessing(0);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] IsUidInProcessing001 end");
}

HWTEST_F(RequestManagerTest, ReportLocationError001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, ReportLocationError001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] ReportLocationError001 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    const int errorCode = LocationErr::LOCATING_FAILED_INTERNET_ACCESS_FAILURE;
    request->SetUid(1000);
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetFirstTokenId(0);
    request->SetPackageName("RequestManagerTest");
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    auto callback = sptr<ILocatorCallback>(locatorCallbackHost);
    request->SetLocatorCallBack(callback);
    requestManager_->ReportLocationError(errorCode, request); // network loccation failed
    request->SetLocatorCallBack(nullptr);
    requestManager_->ReportLocationError(errorCode, request); // network loccation failed and null locator callback
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] ReportLocationError001 end");
}

HWTEST_F(RequestManagerTest, UpdateLocationErrorCallbackToRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, UpdateLocationErrorCallbackToRequest001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] UpdateLocationErrorCallbackToRequest001 begin");
    ASSERT_TRUE(requestManager_ != nullptr);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    requestManager_->UpdateLocationError(request);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] UpdateLocationErrorCallbackToRequest001 end");
}

HWTEST_F(RequestManagerTest, SyncStillMovementState001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, SyncStillMovementState001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] SyncStillMovementState001 begin");
    ASSERT_TRUE(requestManager_ != nullptr);
    requestManager_->SyncStillMovementState(true);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] SyncStillMovementState001 end");
}

HWTEST_F(RequestManagerTest, UpdateUsingApproximatelyPermission001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, UpdateUsingApproximatelyPermission001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] UpdateUsingApproximatelyPermission001 begin");
    
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    // Arrange
    auto request = std::make_shared<Request>();
    request->SetPid(10023);

    request->SetApproximatelyPermState(false);
    bool result = requestManager->UpdateUsingApproximatelyPermission(request, true);
    EXPECT_TRUE(result);
    
    request->SetApproximatelyPermState(false);
    result = requestManager->UpdateUsingApproximatelyPermission(request, true);
    
    request->SetApproximatelyPermState(true);
    result = requestManager->UpdateUsingApproximatelyPermission(request, false);
    result = requestManager->UpdateUsingApproximatelyPermission(request, false);

    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] UpdateUsingApproximatelyPermission001 end");
}

HWTEST_F(RequestManagerTest, RestorRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RestorRequest001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RestorRequest001 begin");
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());

    AppIdentity identity;
    sptr<ILocatorCallback> callbackStub = new (std::nothrow) LocatorCallbackStub();
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    std::shared_ptr<Request> request = std::make_shared<Request>(requestConfig, callbackStub, identity);

    // Act
    ErrCode result = locatorAbility->StartLocating(*requestConfig, callbackStub);
     
    requestManager->RestorRequest(nullptr);
    requestManager->RestorRequest(request);

    result = locatorAbility->StopLocating(callbackStub);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RestorRequest001 end");
}

HWTEST_F(RequestManagerTest, HandleStopLocating_001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, HandleStopLocating_001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandleStopLocating_001 begin");
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    sptr<ILocatorCallback> callbackStub = new (std::nothrow) LocatorCallbackStub();
    auto request = std::make_shared<Request>();
    request->SetLocatorCallBack(callbackStub);

    requestManager->HandleStartLocating(request);
    requestManager->HandleStopLocating(callbackStub);

    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] HandleStopLocating_001 end");
}

HWTEST_F(RequestManagerTest, ActiveLocatingStrategies_001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, ActiveLocatingStrategies_001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] ActiveLocatingStrategies_001 begin");
    bool testRet = false;
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    auto request = std::make_shared<Request>();
    // null branch
    testRet = requestManager->ActiveLocatingStrategies(nullptr);
    // valid branch
    requestConfig->SetScenario(SCENE_UNSET);
    request->SetRequestConfig(*requestConfig);
    testRet = requestManager->ActiveLocatingStrategies(request);
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] ActiveLocatingStrategies_001 end");
}

HWTEST_F(RequestManagerTest, IsRequestAvailable_001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, IsRequestAvailable_001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] IsRequestAvailable_001 begin");
    bool testRet = false;
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    auto request = std::make_shared<Request>();
    // false branch
    request->SetRequesting(false);
    testRet = requestManager->IsRequestAvailable(request);
    
    // true branch
    request->SetRequesting(true);
    request->GetRequestConfig()->SetFixNumber(1);
    request->GetRequestConfig()->SetTimeStamp(0);
    request->GetRequestConfig()->SetTimeOut(1000);
    testRet = requestManager->IsRequestAvailable(request);
    
    request->GetRequestConfig()->SetTimeStamp(CommonUtils::GetCurrentTime());
    testRet = requestManager->IsRequestAvailable(request);

    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] IsRequestAvailable_001 end");
}

HWTEST_F(RequestManagerTest, AddRequestToWorkRecord_001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, AddRequestToWorkRecord_001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] Template_001 begin");
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    std::shared_ptr<WorkRecord> workRecord = std::make_shared<WorkRecord>();
    auto locatorAbility = sptr<LocatorAbility>(new (std::nothrow) LocatorAbility());
    auto request = std::make_shared<Request>();
    request->GetRequestConfig()->SetFixNumber(0);
    request->SetUid(1000);
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetFirstTokenId(0);
    request->SetPackageName("RequestManagerTest");
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    
    // null branch
    requestManager->AddRequestToWorkRecord(GNSS_ABILITY, request, workRecord);
    ErrCode result = locatorAbility->EnableAbility(false);
    requestManager->AddRequestToWorkRecord(GNSS_ABILITY, request, workRecord);
    result = locatorAbility->EnableAbility(true);
    requestManager->AddRequestToWorkRecord(GNSS_ABILITY, request, workRecord);
    // no permission
    requestManager->AddRequestToWorkRecord(GNSS_ABILITY, request, workRecord);
    //with permission
    //with permission no reqConfig
    request->SetRequestConfig(*requestConfig);
    requestManager->AddRequestToWorkRecord(GNSS_ABILITY, request, workRecord);

    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] AddRequestToWorkRecord_001 end");
}

HWTEST_F(RequestManagerTest, RegisterLocationErrorCallback_001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, RegisterLocationErrorCallback_001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RegisterLocationErrorCallback_001 begin");

    RequestManager* requestManager = new (std::nothrow) RequestManager();
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(locatorCallbackHost);
    AppIdentity identity;
    std::shared_ptr<Request> request = std::make_shared<Request>();
    const int errorCode = LocationErr::LOCATING_FAILED_INTERNET_ACCESS_FAILURE;
    request->SetUid(1000);
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetFirstTokenId(0);
    request->SetPackageName("RequestManagerTest");
    request->SetLocatorCallBack(callback);
    // addable
    requestManager->RegisterLocationErrorCallback(callback, identity);
    requestManager->UpdateLocationError(request);
    requestManager->ReportLocationError(errorCode, request);
    requestManager->UnRegisterLocationErrorCallback(callback);

    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] RegisterLocationErrorCallback_001 end");
}

HWTEST_F(RequestManagerTest, Template_001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "RequestManagerTest, Template_001, TestSize.Level1";
    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] Template_001 begin");

    RequestManager* requestManager = new (std::nothrow) RequestManager();
    auto request = std::make_shared<Request>();


    LBSLOGI(REQUEST_MANAGER, "[RequestManagerTest] Template_001 end");
}

HWTEST_F(RequestManagerTest, WorkingPidsCountTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, WorkingPidsCountTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    requestManager->IncreaseWorkingPidsCount(100);
    EXPECT_TRUE(requestManager->IsNeedStartUsingPermission(100));
    EXPECT_FALSE(requestManager->IsNeedStopUsingPermission(100));
    requestManager->IncreaseWorkingPidsCount(100);
    EXPECT_FALSE(requestManager->IsNeedStartUsingPermission(100));
    requestManager->DecreaseWorkingPidsCount(100);
    requestManager->DecreaseWorkingPidsCount(100);
    EXPECT_TRUE(requestManager->IsNeedStopUsingPermission(100));
    EXPECT_FALSE(requestManager->IsNeedStartUsingPermission(200));
    EXPECT_FALSE(requestManager->IsNeedStopUsingPermission(200));
    requestManager->DecreaseWorkingPidsCount(200);
}

HWTEST_F(RequestManagerTest, SyncIdleStateTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, SyncIdleStateTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    requestManager->SyncIdleState(true);
    requestManager->SyncIdleState(false);
    requestManager->SyncStillMovementState(false);
    requestManager->IsStandby();
}

HWTEST_F(RequestManagerTest, UpdateRequestRecordWithAbilityTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, UpdateRequestRecordWithAbilityTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    auto request = std::make_shared<Request>();
    auto requestConfig = std::make_unique<RequestConfig>();
    request->SetRequestConfig(*requestConfig);
    request->SetUid(1000);
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetPackageName("RequestManagerTest");
    requestManager->UpdateRequestRecord(request, GNSS_ABILITY, true);
    requestManager->UpdateRequestRecord(request, NETWORK_ABILITY, true);
    requestManager->UpdateRequestRecord(request, PASSIVE_ABILITY, true);
    requestManager->UpdateRequestRecord(request, "unknown", true);
    requestManager->UpdateRequestRecord(request, GNSS_ABILITY, false);
    requestManager->UpdateRequestRecord(request, NETWORK_ABILITY, false);
    requestManager->UpdateRequestRecord(request, PASSIVE_ABILITY, false);
    requestManager->UpdateRequestRecord(request, "unknown", false);
    EXPECT_EQ(requestManager->GetActiveRequestNum(), 0);
}

HWTEST_F(RequestManagerTest, HandleRequestTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, HandleRequestTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    requestManager->HandleRequest();
    std::list<std::shared_ptr<Request>> requestList;
    requestManager->HandleRequest(GNSS_ABILITY, requestList);
    requestManager->HandleRequest(NETWORK_ABILITY, requestList);
    requestManager->HandleRequest(PASSIVE_ABILITY, requestList);
}

HWTEST_F(RequestManagerTest, IsGnssDelayEligibleTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, IsGnssDelayEligibleTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    std::shared_ptr<Request> nullRequest = nullptr;
    EXPECT_FALSE(requestManager->IsGnssDelayEligible(nullRequest, 1));
    auto request = std::make_shared<Request>();
    EXPECT_FALSE(requestManager->IsGnssDelayEligible(request, 1));
    auto requestConfig = std::make_unique<RequestConfig>();
    request->SetRequestConfig(*requestConfig);
    EXPECT_FALSE(requestManager->IsGnssDelayEligible(request, 1));
    request->GetRequestConfig()->SetTimeStamp(CommonUtils::GetCurrentTime());
    request->GetRequestConfig()->SetScenario(SCENE_UNSET);
    request->GetRequestConfig()->SetPriority(PRIORITY_FAST_FIRST_FIX);
    request->GetRequestConfig()->SetFixNumber(1);
    EXPECT_TRUE(requestManager->IsGnssDelayEligible(request, 1));
    EXPECT_FALSE(requestManager->IsGnssDelayEligible(request, 2));
}

HWTEST_F(RequestManagerTest, RemoveReceiversTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, RemoveReceiversTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    EXPECT_FALSE(requestManager->RemoveReceivers(nullptr));
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    EXPECT_FALSE(requestManager->RemoveReceivers(locatorCallbackHost->AsObject()));
}

HWTEST_F(RequestManagerTest, PerformLocatingAppListTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, PerformLocatingAppListTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    auto request = std::make_shared<Request>();
    request->SetUid(1000);
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetPackageName("RequestManagerTest");
    requestManager->AddToPerformLocatingAppList(request);
    std::vector<AppIdentity> performLocatingAppList;
    requestManager->GetAppsPerformLocating(performLocatingAppList);
    EXPECT_EQ(performLocatingAppList.size(), 1);
    requestManager->RemoveFromPerformLocatingAppList(request);
    requestManager->GetAppsPerformLocating(performLocatingAppList);
    EXPECT_EQ(performLocatingAppList.size(), 0);
}

HWTEST_F(RequestManagerTest, RemoveInvalidRequestsTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, RemoveInvalidRequestsTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    auto request = std::make_shared<Request>();
    auto requestConfig = std::make_unique<RequestConfig>();
    request->SetRequestConfig(*requestConfig);
    request->GetRequestConfig()->SetFixNumber(1);
    request->GetRequestConfig()->SetTimeStamp(0);
    request->GetRequestConfig()->SetTimeOut(1000);
    EXPECT_TRUE(requestManager->IsInvalidRequest(request));
    request->GetRequestConfig()->SetFixNumber(0);
    request->GetRequestConfig()->SetTimeStamp(CommonUtils::GetCurrentTime());
    EXPECT_FALSE(requestManager->IsInvalidRequest(request));
    requestManager->RemoveInvalidRequests();
}

HWTEST_F(RequestManagerTest, ReportNetworkLocatingErrorTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, ReportNetworkLocatingErrorTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    requestManager->ReportNetworkLocatingError("uuid", 0, "errMsg");
    auto request = std::make_shared<Request>();
    request->SetUuid("uuid");
    request->SetUid(1000);
    request->SetPackageName("RequestManagerTest");
    requestManager->requests_->find(NETWORK_ABILITY)->second.push_back(request);
    requestManager->ReportNetworkLocatingError("uuid", 0, "errMsg");
    requestManager->ReportNetworkLocatingError("other", 0, "errMsg");
    requestManager->requests_->find(NETWORK_ABILITY)->second.clear();
}

HWTEST_F(RequestManagerTest, CollectDeadRequestsTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, CollectDeadRequestsTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    auto request = std::make_shared<Request>();
    request->SetUid(1000);
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetPackageName("RequestManagerTest");
    std::list<std::shared_ptr<Request>> requestList;
    requestList.push_back(nullptr);
    requestList.push_back(request);
    auto deadRequests = std::make_shared<std::list<std::shared_ptr<Request>>>();
    requestManager->CollectDeadRequests(locatorCallbackHost->AsObject(), requestList, deadRequests);
    EXPECT_EQ(deadRequests->size(), 1);
}

HWTEST_F(RequestManagerTest, UpdateRunningUidsTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, UpdateRunningUidsTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    auto request = std::make_shared<Request>();
    auto requestConfig = std::make_unique<RequestConfig>();
    request->SetRequestConfig(*requestConfig);
    request->SetUid(1000);
    request->SetPid(0);
    request->SetPackageName("RequestManagerTest");
    requestManager->UpdateRunningUids(request, GNSS_ABILITY, true);
    EXPECT_TRUE(requestManager->IsUidInProcessing(1000));
    requestManager->UpdateRunningUids(request, GNSS_ABILITY, false);
    EXPECT_FALSE(requestManager->IsUidInProcessing(1000));
}

HWTEST_F(RequestManagerTest, HandleGnssRequestHaEventTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, HandleGnssRequestHaEventTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    requestManager->HandleGnssRequestHaEvent();
}

HWTEST_F(RequestManagerTest, ProxySendLocationRequestTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, ProxySendLocationRequestTest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    WorkRecord workRecord;
    requestManager->ProxySendLocationRequest(GNSS_ABILITY, workRecord);
    requestManager->ProxySendLocationRequest(NETWORK_ABILITY, workRecord);
    requestManager->ProxySendLocationRequest(PASSIVE_ABILITY, workRecord);
    requestManager->ProxySendLocationRequest("unknown", workRecord);
}

HWTEST_F(RequestManagerTest, LocationErrRequestTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, LocationErrRequestTest001, TestSize.Level1";
    LocationErrRequest locationErrRequest;
    locationErrRequest.SetUid(1);
    EXPECT_EQ(locationErrRequest.GetUid(), 1);
    locationErrRequest.SetPid(2);
    EXPECT_EQ(locationErrRequest.GetPid(), 2);
    locationErrRequest.SetLastReportErrcode(3);
    EXPECT_EQ(locationErrRequest.GetLastReportErrcode(), 3);
    sptr<IRemoteObject::DeathRecipient> recipient = nullptr;
    locationErrRequest.SetLocatorErrCallbackRecipient(recipient);
    EXPECT_EQ(locationErrRequest.GetLocatorErrCallbackRecipient(), nullptr);
}

HWTEST_F(RequestManagerTest, LocatorErrCallbackDeathRecipientTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, LocatorErrCallbackDeathRecipientTest001, TestSize.Level1";
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(locatorCallbackHost);
    AppIdentity identity;
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    requestManager->RegisterLocationErrorCallback(callback, identity);
    sptr<LocatorErrCallbackDeathRecipient> recipient =
        new (std::nothrow) LocatorErrCallbackDeathRecipient(identity.GetTokenId());
    wptr<IRemoteObject> remote = callback->AsObject();
    recipient->OnRemoteDied(remote);
}

HWTEST_F(RequestManagerTest, RestorRequestSameConfig001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, RestorRequestSameConfig001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(locatorCallbackHost);

    auto config1 = std::make_unique<RequestConfig>();
    config1->SetPriority(PRIORITY_FAST_FIRST_FIX);
    config1->SetFixNumber(0);
    auto request1 = std::make_shared<Request>();
    request1->SetLocatorCallBack(callback);
    request1->SetRequestConfig(*config1);
    // first request with this callback is inserted
    EXPECT_TRUE(requestManager->RestorRequest(request1));

    auto config2 = std::make_unique<RequestConfig>();
    config2->SetPriority(PRIORITY_FAST_FIRST_FIX);
    config2->SetFixNumber(0);
    auto request2 = std::make_shared<Request>();
    request2->SetLocatorCallBack(callback);
    request2->SetRequestConfig(*config2);
    // same callback and same config -> configuration is taken over, not inserted
    EXPECT_FALSE(requestManager->RestorRequest(request2));
    auto iter = requestManager->receivers_->find(callback->AsObject());
    ASSERT_NE(iter, requestManager->receivers_->end());
    EXPECT_EQ(1, iter->second.size());
}

HWTEST_F(RequestManagerTest, UpdateRequestRecordEmptyProxy001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, UpdateRequestRecordEmptyProxy001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    auto request = std::make_shared<Request>();
    auto config = std::make_unique<RequestConfig>();
    config->SetScenario(UNKNOWN_SCENE);
    config->SetPriority(UNKNOWN_PRIORITY);
    request->SetRequestConfig(*config);
    // no proxy name can be resolved, record must stay untouched
    requestManager->UpdateRequestRecord(request, true);
    auto iter = requestManager->requests_->find(GNSS_ABILITY);
    ASSERT_NE(iter, requestManager->requests_->end());
    EXPECT_TRUE(iter->second.empty());
}

HWTEST_F(RequestManagerTest, HandleRequestInvalidRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, HandleRequestInvalidRequest001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    auto request = std::make_shared<Request>();
    request->SetRequesting(false);
    request->SetUid(1000);
    request->SetPid(0);
    auto config = std::make_unique<RequestConfig>();
    request->SetRequestConfig(*config);
    std::list<std::shared_ptr<Request>> requestList;
    requestList.push_back(request);
    requestManager->HandleRequest(GNSS_ABILITY, requestList);
    EXPECT_FALSE(requestManager->IsUidInProcessing(1000));
}

HWTEST_F(RequestManagerTest, AddRequestToWorkRecordNull001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, AddRequestToWorkRecordNull001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    std::shared_ptr<WorkRecord> workRecord = std::make_shared<WorkRecord>();
    std::shared_ptr<Request> nullRequest = nullptr;
    EXPECT_FALSE(requestManager->AddRequestToWorkRecord(GNSS_ABILITY, nullRequest, workRecord));

    auto request = std::make_shared<Request>();
    request->SetRequesting(false);
    EXPECT_FALSE(requestManager->AddRequestToWorkRecord(GNSS_ABILITY, request, workRecord));
}

HWTEST_F(RequestManagerTest, UnRegisterLocationErrorCallbackNotExist001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, UnRegisterLocationErrorCallbackNotExist001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(locatorCallbackHost);
    requestManager->UnRegisterLocationErrorCallback(callback);
    EXPECT_TRUE(requestManager->locationErrorCallbackMap_.empty());
}

HWTEST_F(RequestManagerTest, ReportLocationErrorRegistered001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, ReportLocationErrorRegistered001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(locatorCallbackHost);
    AppIdentity identity;
    identity.SetUid(1000);
    identity.SetPid(0);
    identity.SetTokenId(tokenId_);
    requestManager->RegisterLocationErrorCallback(callback, identity);
    auto iter = requestManager->locationErrorCallbackMap_.find(callback->AsObject());
    ASSERT_NE(iter, requestManager->locationErrorCallbackMap_.end());

    auto request = std::make_shared<Request>();
    request->SetUid(1000);
    request->SetPid(0);
    const int errorCode = 100;
    requestManager->ReportLocationError(errorCode, request);
    EXPECT_EQ(errorCode, iter->second->GetLastReportErrcode());
    // same error code again hits the "already reported" branch
    requestManager->ReportLocationError(errorCode, request);
    EXPECT_EQ(errorCode, iter->second->GetLastReportErrcode());
    // different error code is reported and updates the record
    requestManager->ReportLocationError(errorCode + 1, request);
    EXPECT_EQ(errorCode + 1, iter->second->GetLastReportErrcode());
    requestManager->UnRegisterLocationErrorCallback(callback);
}

HWTEST_F(RequestManagerTest, SyncStateTransition001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, SyncStateTransition001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    requestManager->SyncIdleState(true);
    EXPECT_TRUE(requestManager->isDeviceIdleMode_.load());
    // idle + still transition triggers request handling
    requestManager->SyncStillMovementState(true);
    EXPECT_TRUE(requestManager->isDeviceStillState_.load());
    requestManager->SyncStillMovementState(false);
    EXPECT_FALSE(requestManager->isDeviceStillState_.load());
    requestManager->SyncIdleState(false);
    EXPECT_FALSE(requestManager->isDeviceIdleMode_.load());
}

HWTEST_F(RequestManagerTest, RemoveInvalidRequestsWithGnss001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, RemoveInvalidRequestsWithGnss001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(locatorCallbackHost);
    auto request = std::make_shared<Request>();
    auto config = std::make_unique<RequestConfig>();
    config->SetFixNumber(1);
    config->SetTimeStamp(0);
    config->SetTimeOut(1000);
    request->SetRequestConfig(*config);
    request->SetLocatorCallBack(callback);
    EXPECT_TRUE(requestManager->IsInvalidRequest(request));
    auto iter = requestManager->requests_->find(GNSS_ABILITY);
    ASSERT_NE(iter, requestManager->requests_->end());
    iter->second.push_back(request);
    requestManager->RemoveInvalidRequests();
    EXPECT_TRUE(requestManager->IsInvalidRequest(request));
}

HWTEST_F(RequestManagerTest, IsInvalidRequestTimeout001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, IsInvalidRequestTimeout001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    auto request = std::make_shared<Request>();
    auto config = std::make_unique<RequestConfig>();
    // A once request whose timestamp is older than its timeout is invalid.
    config->SetFixNumber(1);
    config->SetTimeOut(1000);
    config->SetTimeStamp(CommonUtils::GetCurrentTime() - 1000000);
    request->SetRequestConfig(*config);
    request->SetPid(999999);
    request->SetTokenId(tokenId_);
    EXPECT_TRUE(requestManager->IsInvalidRequest(request));
}

HWTEST_F(RequestManagerTest, HandleStopLocatingNoRecord001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, HandleStopLocatingNoRecord001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(locatorCallbackHost);
    requestManager->HandleStopLocating(callback);
    EXPECT_TRUE(requestManager->receivers_->empty());
}

HWTEST_F(RequestManagerTest, DeleteRequestRecordWithCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, DeleteRequestRecordWithCallback001, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    sptr<LocatorCallbackHost> locatorCallbackHost =
        sptr<LocatorCallbackHost>(new (std::nothrow)LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(locatorCallbackHost);
    auto requests = std::make_shared<std::list<std::shared_ptr<Request>>>();
    auto request = std::make_shared<Request>();
    request->SetLocatorCallBack(callback);
    sptr<IRemoteObject::DeathRecipient> recipient =
        sptr<IRemoteObject::DeathRecipient>(new (std::nothrow) LocatorCallbackDeathRecipient(0));
    request->SetLocatorCallbackRecipient(recipient);
    requests->push_back(request);
    requestManager->DeleteRequestRecord(requests);
    EXPECT_TRUE(callback == request->GetLocatorCallBack());
    EXPECT_TRUE(recipient == request->GetLocatorCallbackRecipient());
}

/*
 * @tc.name: WorkingPidsExtraBranches003
 * @tc.desc: Increase/Decrease working pid counts for repeated and missing pids.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, WorkingPidsExtraBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, WorkingPidsExtraBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    requestManager->IncreaseWorkingPidsCount(200);
    requestManager->IncreaseWorkingPidsCount(200);
    EXPECT_FALSE(requestManager->IsNeedStartUsingPermission(200));
    requestManager->DecreaseWorkingPidsCount(200);
    requestManager->DecreaseWorkingPidsCount(200);
    EXPECT_TRUE(requestManager->IsNeedStopUsingPermission(200));
    requestManager->DecreaseWorkingPidsCount(200);
    EXPECT_FALSE(requestManager->IsNeedStopUsingPermission(200));
}

/*
 * @tc.name: IsNeedStartStopPermissionBranches003
 * @tc.desc: Start/stop using-permission decisions across count transitions.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, IsNeedStartStopPermissionBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, IsNeedStartStopPermissionBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    EXPECT_FALSE(requestManager->IsNeedStartUsingPermission(300));
    EXPECT_FALSE(requestManager->IsNeedStopUsingPermission(300));
    requestManager->IncreaseWorkingPidsCount(300);
    EXPECT_TRUE(requestManager->IsNeedStartUsingPermission(300));
    requestManager->IncreaseWorkingPidsCount(300);
    EXPECT_FALSE(requestManager->IsNeedStartUsingPermission(300));
    requestManager->DecreaseWorkingPidsCount(300);
    EXPECT_FALSE(requestManager->IsNeedStopUsingPermission(300));
    requestManager->DecreaseWorkingPidsCount(300);
    EXPECT_TRUE(requestManager->IsNeedStopUsingPermission(300));
}

/*
 * @tc.name: UpdateUsingPermissionStopBranches003
 * @tc.desc: UpdateUsingPermission(false) clears the approximately-permission state.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, UpdateUsingPermissionStopBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, UpdateUsingPermissionStopBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    auto request = std::make_shared<Request>();
    request->SetPid(400);
    request->SetApproximatelyPermState(true);
    EXPECT_TRUE(requestManager->UpdateUsingPermission(request, false));
    EXPECT_FALSE(request->GetApproximatelyPermState());
}

/*
 * @tc.name: RestorRequestNullReceiversBranches003
 * @tc.desc: RestorRequest returns false when the receiver map is null.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, RestorRequestNullReceiversBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, RestorRequestNullReceiversBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    auto request = std::make_shared<Request>();
    auto saved = requestManager->receivers_;
    requestManager->receivers_ = nullptr;
    EXPECT_FALSE(requestManager->RestorRequest(request));
    requestManager->receivers_ = saved;
    EXPECT_TRUE(requestManager->receivers_ != nullptr);
}

/*
 * @tc.name: RestorRequestNullRequestBranches003
 * @tc.desc: RestorRequest returns false for a null request.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, RestorRequestNullRequestBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, RestorRequestNullRequestBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    std::shared_ptr<Request> nullRequest = nullptr;
    EXPECT_FALSE(requestManager->RestorRequest(nullRequest));
}

/*
 * @tc.name: RestorRequestDifferentConfigBranches003
 * @tc.desc: RestorRequest appends a second request when config differs.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, RestorRequestDifferentConfigBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, RestorRequestDifferentConfigBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    sptr<LocatorCallbackHost> host = sptr<LocatorCallbackHost>(new (std::nothrow) LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(host);
    auto config1 = std::make_unique<RequestConfig>();
    config1->SetPriority(PRIORITY_FAST_FIRST_FIX);
    auto request1 = std::make_shared<Request>();
    request1->SetLocatorCallBack(callback);
    request1->SetRequestConfig(*config1);
    EXPECT_TRUE(requestManager->RestorRequest(request1));
    auto config2 = std::make_unique<RequestConfig>();
    config2->SetPriority(PRIORITY_ACCURACY);
    auto request2 = std::make_shared<Request>();
    request2->SetLocatorCallBack(callback);
    request2->SetRequestConfig(*config2);
    EXPECT_TRUE(requestManager->RestorRequest(request2));
    auto iter = requestManager->receivers_->find(callback->AsObject());
    ASSERT_NE(iter, requestManager->receivers_->end());
    EXPECT_EQ(static_cast<int32_t>(iter->second.size()), 2);
}

/*
 * @tc.name: UpdateRequestRecordNullMapBranches003
 * @tc.desc: UpdateRequestRecord returns safely when the requests map is null.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, UpdateRequestRecordNullMapBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, UpdateRequestRecordNullMapBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    auto request = std::make_shared<Request>();
    auto saved = requestManager->requests_;
    requestManager->requests_ = nullptr;
    requestManager->UpdateRequestRecord(request, GNSS_ABILITY, true);
    requestManager->requests_ = saved;
    EXPECT_TRUE(requestManager->requests_ != nullptr);
}

/*
 * @tc.name: UpdateRequestRecordUnknownAbilityBranches003
 * @tc.desc: UpdateRequestRecord ignores an unknown ability name.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, UpdateRequestRecordUnknownAbilityBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, UpdateRequestRecordUnknownAbilityBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    auto request = std::make_shared<Request>();
    int32_t before = requestManager->GetActiveRequestNum();
    requestManager->UpdateRequestRecord(request, "unknown", true);
    EXPECT_EQ(requestManager->GetActiveRequestNum(), before);
}

/*
 * @tc.name: UpdateRequestRecordInsertRemoveBranches003
 * @tc.desc: Inserting then removing a gnss request restores active request count.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, UpdateRequestRecordInsertRemoveBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, UpdateRequestRecordInsertRemoveBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    auto request = std::make_shared<Request>();
    request->SetUid(1000);
    request->SetPid(0);
    request->SetPackageName("RequestManagerTest");
    int32_t before = requestManager->GetActiveRequestNum();
    requestManager->UpdateRequestRecord(request, GNSS_ABILITY, true);
    EXPECT_EQ(requestManager->GetActiveRequestNum(), before + 1);
    requestManager->UpdateRequestRecord(request, GNSS_ABILITY, false);
    EXPECT_EQ(requestManager->GetActiveRequestNum(), before);
}

/*
 * @tc.name: HandleChrEventLargeBranches003
 * @tc.desc: HandleChrEvent processes a list larger than the request limit.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, HandleChrEventLargeBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, HandleChrEventLargeBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    std::list<std::shared_ptr<Request>> requests;
    requests.push_back(nullptr);
    for (int32_t i = 0; i < 25; i++) {
        requests.push_back(std::make_shared<Request>());
    }
    requestManager->HandleChrEvent(requests);
    EXPECT_EQ(static_cast<int32_t>(requests.size()), 26);
}

/*
 * @tc.name: HandleStopLocatingNotFoundBranches003
 * @tc.desc: HandleStopLocating ignores a callback with no receiver record.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, HandleStopLocatingNotFoundBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, HandleStopLocatingNotFoundBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    sptr<LocatorCallbackHost> host = sptr<LocatorCallbackHost>(new (std::nothrow) LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(host);
    requestManager->HandleStopLocating(callback);
    EXPECT_TRUE(requestManager->receivers_->empty());
}

/*
 * @tc.name: CollectDeadRequestsNullBranches003
 * @tc.desc: CollectDeadRequests skips null entries in the request list.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, CollectDeadRequestsNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, CollectDeadRequestsNullBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    sptr<LocatorCallbackHost> host = sptr<LocatorCallbackHost>(new (std::nothrow) LocatorCallbackHost());
    std::list<std::shared_ptr<Request>> requestList;
    requestList.push_back(nullptr);
    auto deadRequests = std::make_shared<std::list<std::shared_ptr<Request>>>();
    requestManager->CollectDeadRequests(host->AsObject(), requestList, deadRequests);
    EXPECT_TRUE(deadRequests->empty());
}

/*
 * @tc.name: HandleRequestEmptyBranches003
 * @tc.desc: HandleRequest with empty ability lists keeps the active count at zero.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, HandleRequestEmptyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, HandleRequestEmptyBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    requestManager->HandleRequest();
    EXPECT_EQ(requestManager->GetActiveRequestNum(), 0);
}

/*
 * @tc.name: IsGnssDelayEligibleBranchesBranches003
 * @tc.desc: IsGnssDelayEligible handles null, fast-first-fix and multi-request cases.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, IsGnssDelayEligibleBranchesBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, IsGnssDelayEligibleBranchesBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    std::shared_ptr<Request> nullRequest = nullptr;
    EXPECT_FALSE(requestManager->IsGnssDelayEligible(nullRequest, 1));
    auto request = std::make_shared<Request>();
    auto config = std::make_unique<RequestConfig>();
    config->SetTimeStamp(CommonUtils::GetCurrentTime());
    config->SetScenario(SCENE_UNSET);
    config->SetPriority(PRIORITY_FAST_FIRST_FIX);
    config->SetFixNumber(1);
    request->SetRequestConfig(*config);
    EXPECT_TRUE(requestManager->IsGnssDelayEligible(request, 1));
    EXPECT_FALSE(requestManager->IsGnssDelayEligible(request, 2));
}

/*
 * @tc.name: IsRequestAvailableTimeoutBranches003
 * @tc.desc: IsRequestAvailable rejects non-requesting and timed-out requests.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, IsRequestAvailableTimeoutBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, IsRequestAvailableTimeoutBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    auto request = std::make_shared<Request>();
    request->SetRequesting(false);
    EXPECT_FALSE(requestManager->IsRequestAvailable(request));
    request->SetRequesting(true);
    request->SetUid(1000);
    request->GetRequestConfig()->SetFixNumber(1);
    request->GetRequestConfig()->SetTimeStamp(0);
    request->GetRequestConfig()->SetTimeOut(1000);
    EXPECT_FALSE(requestManager->IsRequestAvailable(request));
}

/*
 * @tc.name: AddRequestToWorkRecordNullBranches003
 * @tc.desc: AddRequestToWorkRecord rejects null and non-requesting requests.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, AddRequestToWorkRecordNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, AddRequestToWorkRecordNullBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    auto workRecord = std::make_shared<WorkRecord>();
    std::shared_ptr<Request> nullRequest = nullptr;
    EXPECT_FALSE(requestManager->AddRequestToWorkRecord(GNSS_ABILITY, nullRequest, workRecord));
    auto request = std::make_shared<Request>();
    request->SetRequesting(false);
    EXPECT_FALSE(requestManager->AddRequestToWorkRecord(GNSS_ABILITY, request, workRecord));
}

/*
 * @tc.name: UpdateRunningUidsBranches003
 * @tc.desc: UpdateRunningUids tracks uid counts across add and remove calls.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, UpdateRunningUidsBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, UpdateRunningUidsBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    auto request = std::make_shared<Request>();
    auto config = std::make_unique<RequestConfig>();
    request->SetRequestConfig(*config);
    request->SetUid(1000);
    request->SetPid(0);
    request->SetPackageName("RequestManagerTest");
    requestManager->UpdateRunningUids(request, GNSS_ABILITY, true);
    EXPECT_TRUE(requestManager->IsUidInProcessing(1000));
    requestManager->UpdateRunningUids(request, GNSS_ABILITY, true);
    EXPECT_TRUE(requestManager->IsUidInProcessing(1000));
    requestManager->UpdateRunningUids(request, GNSS_ABILITY, false);
    EXPECT_TRUE(requestManager->IsUidInProcessing(1000));
    requestManager->UpdateRunningUids(request, GNSS_ABILITY, false);
    EXPECT_FALSE(requestManager->IsUidInProcessing(1000));
}

/*
 * @tc.name: RegisterUnregisterErrorCallbackBranches003
 * @tc.desc: Register then unregister a location error callback.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, RegisterUnregisterErrorCallbackBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, RegisterUnregisterErrorCallbackBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    sptr<LocatorCallbackHost> host = sptr<LocatorCallbackHost>(new (std::nothrow) LocatorCallbackHost());
    sptr<ILocatorCallback> callback = sptr<ILocatorCallback>(host);
    AppIdentity identity;
    identity.SetUid(1000);
    identity.SetPid(0);
    requestManager->RegisterLocationErrorCallback(callback, identity);
    EXPECT_EQ(static_cast<int32_t>(requestManager->locationErrorCallbackMap_.size()), 1);
    requestManager->UnRegisterLocationErrorCallback(callback);
    EXPECT_TRUE(requestManager->locationErrorCallbackMap_.empty());
}

/*
 * @tc.name: SyncStatesBranches003
 * @tc.desc: SyncIdleState and SyncStillMovementState update device state flags.
 * @tc.type: FUNC
 */
HWTEST_F(RequestManagerTest, SyncStatesBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "RequestManagerTest, SyncStatesBranches003, TestSize.Level1";
    RequestManager* requestManager = new (std::nothrow) RequestManager();
    ASSERT_NE(nullptr, requestManager);
    requestManager->SyncIdleState(true);
    EXPECT_TRUE(requestManager->isDeviceIdleMode_.load());
    requestManager->SyncStillMovementState(true);
    EXPECT_TRUE(requestManager->isDeviceStillState_.load());
    requestManager->SyncStillMovementState(false);
    EXPECT_FALSE(requestManager->isDeviceStillState_.load());
    requestManager->SyncIdleState(false);
    EXPECT_FALSE(requestManager->isDeviceIdleMode_.load());
}
}  // namespace Location
}  // namespace OHOS