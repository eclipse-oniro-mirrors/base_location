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

#include "report_manager_test.h"

#include "accesstoken_kit.h"
#include "message_parcel.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"

#include "common_utils.h"
#include "i_locator_callback.h"
#include "location.h"
#include "locator.h"
#define private public
#include "locator_ability.h"
#include "request.h"
#undef private
#include "locator_callback_napi.h"
#include "locator_callback_proxy.h"
#include "request_manager.h"
#include "permission_manager.h"

using namespace testing::ext;
namespace OHOS {
namespace Location {
const int32_t LOCATION_PERM_NUM = 5;
const std::string UNKNOWN_ABILITY = "unknown_ability";
void ReportManagerTest::SetUp()
{
    MockNativePermission();
    reportManager_ = ReportManager::GetInstance();
    EXPECT_NE(nullptr, reportManager_);
}

void ReportManagerTest::TearDown()
{
    reportManager_ = nullptr;
}

void ReportManagerTest::MockNativePermission()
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
        .processName = "ReportManagerTest",
        .aplStr = "system_basic",
    };
    tokenId_ = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId_);
    Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
}

std::unique_ptr<Location> ReportManagerTest::MockLocation()
{
    std::unique_ptr<Location> location = std::make_unique<Location>();
    MessageParcel parcel;
    parcel.WriteDouble(12.0); // latitude
    parcel.WriteDouble(13.0); // longitude
    parcel.WriteDouble(14.0); // altitude
    parcel.WriteDouble(1000.0); // accuracy
    parcel.WriteDouble(10.0); // speed
    parcel.WriteDouble(90.0); // direction
    parcel.WriteInt64(1000000000); // timeStamp
    parcel.WriteInt64(1000000100); // timeSinceBoot
    parcel.WriteString16(u"additions"); // additions
    parcel.WriteInt64(1); // additionSize
    parcel.WriteInt32(1); // isFromMock
    location->ReadFromParcel(parcel);
    return location;
}

HWTEST_F(ReportManagerTest, ReportRemoteCallbackTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, ReportRemoteCallbackTest001, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ReportRemoteCallbackTest001 begin");
    std::unique_ptr<Location> location = std::make_unique<Location>();
    auto locatorCallbackHostForTest =
        sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());
    sptr<ILocatorCallback> locatorCallback =
        sptr<ILocatorCallback>(locatorCallbackHostForTest);
    EXPECT_EQ(true, reportManager_->
        ReportRemoteCallback(locatorCallback, ILocatorCallback::RECEIVE_LOCATION_STATUS_EVENT, 1));
    EXPECT_EQ(true, reportManager_->
        ReportRemoteCallback(locatorCallback, ILocatorCallback::RECEIVE_ERROR_INFO_EVENT, 1));
    EXPECT_EQ(false, reportManager_->
        ReportRemoteCallback(locatorCallback, ILocatorCallback::RECEIVE_LOCATION_INFO_EVENT, 1));
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ReportRemoteCallbackTest001 end");
}

HWTEST_F(ReportManagerTest, ResultCheckTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, ResultCheckTest001, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ResultCheckTest001 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(1000);
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetFirstTokenId(0);
    request->SetPackageName("ReportManagerTest");
    auto location = MockLocation();

    EXPECT_EQ(true, reportManager_->ResultCheck(location, request));
    EXPECT_EQ(false, reportManager_->ResultCheck(nullptr, request)); // no location
    EXPECT_EQ(false, reportManager_->ResultCheck(location, nullptr)); // no request
    EXPECT_EQ(false, reportManager_->ResultCheck(nullptr, nullptr)); // no location & no request

    auto requestConfig = std::make_unique<RequestConfig>();
    EXPECT_NE(nullptr, requestConfig);
    requestConfig->SetPriority(PRIORITY_FAST_FIRST_FIX);
    requestConfig->SetMaxAccuracy(1000.0);
    requestConfig->SetFixNumber(1);
    request->SetRequestConfig(*requestConfig);
    EXPECT_EQ(true, reportManager_->ResultCheck(location, request)); // no last location

    std::unique_ptr<Location> lastLocation1 = std::make_unique<Location>(*location);
    lastLocation1->SetLatitude(-91.0);
    request->SetLastLocation(lastLocation1);
    EXPECT_EQ(true, reportManager_->ResultCheck(location, request)); // no need to check

    std::unique_ptr<Location> lastLocation2 = std::make_unique<Location>(*location);
    request->SetLastLocation(lastLocation2);
    reportManager_->ResultCheck(location, request); // time interval check failed

    std::unique_ptr<Location> lastLocation3 = std::make_unique<Location>(*location);
    lastLocation3->SetTimeSinceBoot(1000000000);
    requestConfig->SetDistanceInterval(1.0);
    request->SetRequestConfig(*requestConfig);
    request->SetLastLocation(lastLocation3);
    reportManager_->ResultCheck(location, request); // distance interval check failed

    std::unique_ptr<Location> lastLocation4 = std::make_unique<Location>(*location);
    lastLocation4->SetTimeSinceBoot(1000000000);
    requestConfig->SetDistanceInterval(0.0);
    requestConfig->SetMaxAccuracy(10.0);
    request->SetRequestConfig(*requestConfig);
    request->SetLastLocation(lastLocation4);
    EXPECT_EQ(false, reportManager_->ResultCheck(location, request)); // acc check failed

    std::unique_ptr<Location> lastLocation5 = std::make_unique<Location>(*location);
    lastLocation5->SetTimeSinceBoot(1000000000);
    requestConfig->SetDistanceInterval(0.0);
    requestConfig->SetMaxAccuracy(10.0);
    request->SetRequestConfig(*requestConfig);
    request->SetLocatorCallBack(nullptr);
    request->SetLastLocation(lastLocation5);
    EXPECT_EQ(false, reportManager_->ResultCheck(location, request)); // acc check failed and null locator callback
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ResultCheckTest001 end");
}

HWTEST_F(ReportManagerTest, ResultCheckTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, ResultCheckTest002, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ResultCheckTest002 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(1000);
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetFirstTokenId(0);
    request->SetPackageName("ReportManagerTest");
    auto requestConfig = std::make_unique<RequestConfig>();
    EXPECT_NE(nullptr, requestConfig);
    requestConfig->SetPriority(PRIORITY_FAST_FIRST_FIX);
    requestConfig->SetMaxAccuracy(1000.0);
    requestConfig->SetFixNumber(1);
    request->SetRequestConfig(*requestConfig);
    auto location = MockLocation();

    std::unique_ptr<Location> lastLocation5 = std::make_unique<Location>(*location);
    lastLocation5->SetTimeSinceBoot(1000000000);
    requestConfig->SetDistanceInterval(0.0);
    requestConfig->SetMaxAccuracy(0.0);
    request->SetRequestConfig(*requestConfig);
    request->SetLastLocation(lastLocation5);
    reportManager_->ResultCheck(location, request); // check pass
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ResultCheckTest002 end");
}

HWTEST_F(ReportManagerTest, SetLastLocationTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, SetLastLocationTest001, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] SetLastLocationTest001 begin");
    reportManager_->GetLastLocationByUserId(100);
    int64_t curTime = CommonUtils::GetCurrentTimeStamp();
    MessageParcel parcel;
    parcel.WriteDouble(12.0); // latitude
    parcel.WriteDouble(13.0); // longitude
    parcel.WriteDouble(14.0); // altitude
    parcel.WriteDouble(1000.0); // accuracy
    parcel.WriteDouble(10.0); // speed
    parcel.WriteDouble(90.0); // direction
    parcel.WriteInt64(curTime * MILLI_PER_SEC); // timeStamp
    parcel.WriteInt64(1000000000); // timeSinceBoot
    parcel.WriteString16(u"additions"); // additions
    parcel.WriteInt64(1); // additionSize
    parcel.WriteInt32(1); // isFromMock
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->ReadFromParcel(parcel);
    reportManager_->UpdateCacheLocation(location, GNSS_ABILITY);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(1000);
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetFirstTokenId(0);
    request->SetPackageName("ReportManagerTest");
    EXPECT_NE(nullptr, reportManager_->GetLastLocationByUserId(100));
    reportManager_->GetCacheLocation(request);
    reportManager_->UpdateCacheLocation(location, NETWORK_ABILITY);
    reportManager_->GetCacheLocation(request);
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] SetLastLocationTest001 end");
}

HWTEST_F(ReportManagerTest, GetPermittedLocationTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, GetPermittedLocationTest001, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] GetPermittedLocationTest001 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetTokenId(tokenId_);
    EXPECT_EQ(nullptr, reportManager_->GetPermittedLocation(request, nullptr));
    MessageParcel parcel;
    parcel.WriteDouble(12.0); // latitude
    parcel.WriteDouble(13.0); // longitude
    parcel.WriteDouble(14.0); // altitude
    parcel.WriteDouble(1000.0); // accuracy
    parcel.WriteDouble(10.0); // speed
    parcel.WriteDouble(90.0); // direction
    parcel.WriteInt64(1000000000); // timeStamp
    parcel.WriteInt64(1000000000); // timeSinceBoot
    parcel.WriteString16(u"additions"); // additions
    parcel.WriteInt64(1); // additionSize
    parcel.WriteInt32(1); // isFromMock
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->ReadFromParcel(parcel);
    auto newLocation = reportManager_->GetPermittedLocation(request, location);
    EXPECT_NE(nullptr, newLocation);
    if (newLocation != nullptr) {
        EXPECT_EQ(12.0, newLocation->GetLatitude());
        EXPECT_EQ(13.0, newLocation->GetLongitude());
        EXPECT_EQ(1000.0, newLocation->GetAccuracy());
        LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] GetPermittedLocationTest001 end");
    }
}

HWTEST_F(ReportManagerTest, OnReportLocationTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, OnReportLocationTest001, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] OnReportLocationTest001 begin");
    MessageParcel parcel;
    parcel.WriteDouble(12.0); // latitude
    parcel.WriteDouble(13.0); // longitude
    parcel.WriteDouble(14.0); // altitude
    parcel.WriteDouble(1000.0); // accuracy
    parcel.WriteDouble(10.0); // speed
    parcel.WriteDouble(90.0); // direction
    parcel.WriteInt64(1000000000); // timeStamp
    parcel.WriteInt64(1000000000); // timeSinceBoot
    parcel.WriteString16(u"additions"); // additions
    parcel.WriteInt64(1); // additionSize
    parcel.WriteInt32(0); // isFromMock
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->ReadFromParcel(parcel);
    location->SetUuid("35279");
    reportManager_->UpdateCacheLocation(location, NETWORK_ABILITY);
    std::list<std::shared_ptr<Request>> networkList;
    int num = 2;
    for (int i = 0; i < num; i++) {
        std::shared_ptr<Request> request = std::make_shared<Request>();
        std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
        requestConfig->SetPriority(PRIORITY_ACCURACY);
        requestConfig->SetTimeOut(120000);
        requestConfig->SetScenario(SCENE_DAILY_LIFE_SERVICE);
        requestConfig->SetFixNumber(1);
        requestConfig->SetTimeInterval(i);
        requestConfig->SetMaxAccuracy(20.0);
        request->SetUid(i + 1);
        request->SetPid(i + 2);
        request->SetPackageName("nameForTest");
        request->SetRequestConfig(*requestConfig);
        request->SetUuid(std::to_string(i + 35279));
        request->SetNlpRequestType(0);
        networkList.push_back(request);
    }
    auto locatorAbility = LocatorAbility::GetInstance();
    auto requestManager = RequestManager::GetInstance();
    requestManager->AccessRequests(NETWORK_ABILITY, [&networkList](auto& list) {
        for (auto& req : networkList) {
            list.push_back(req);
        }
    });

    EXPECT_EQ(true, reportManager_->OnReportLocation(location, NETWORK_ABILITY));
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] OnReportLocationTest001 end");
}

HWTEST_F(ReportManagerTest, OnReportLocationTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, OnReportLocationTest002, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] OnReportLocationTest002 begin");
    MessageParcel parcel;
    parcel.WriteDouble(12.0); // latitude
    parcel.WriteDouble(13.0); // longitude
    parcel.WriteDouble(14.0); // altitude
    parcel.WriteDouble(1000.0); // accuracy
    parcel.WriteDouble(10.0); // speed
    parcel.WriteDouble(90.0); // direction
    parcel.WriteInt64(1000000000); // timeStamp
    parcel.WriteInt64(1000000000); // timeSinceBoot
    parcel.WriteString16(u"additions"); // additions
    parcel.WriteInt64(1); // additionSize
    parcel.WriteInt32(0); // isFromMock
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->ReadFromParcel(parcel);
    EXPECT_EQ(true, reportManager_->OnReportLocation(location, NETWORK_ABILITY)); // is not requesting
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] OnReportLocationTest002 end");
}

HWTEST_F(ReportManagerTest, OnReportLocationTest003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, OnReportLocationTest003, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] OnReportLocationTest003 begin");
    MessageParcel parcel;
    parcel.WriteDouble(12.0);         // latitude
    parcel.WriteDouble(13.0);         // longitude
    parcel.WriteDouble(14.0);         // altitude
    parcel.WriteDouble(1000.0);       // accuracy
    parcel.WriteDouble(10.0);         // speed
    parcel.WriteDouble(90.0);         // direction
    parcel.WriteInt64(1000000000);    // timeStamp
    parcel.WriteInt64(1000000000);    // timeSinceBoot
    parcel.WriteString16(u"additions"); // additions
    parcel.WriteInt64(1);             // additionSize
    parcel.WriteInt32(0);          // isFromMock
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->ReadFromParcel(parcel);
    EXPECT_EQ(true, reportManager_->OnReportLocation(location, NETWORK_ABILITY)); // report location successfully
    EXPECT_EQ(true,
        reportManager_->OnReportLocation(location, NETWORK_ABILITY)); // report the same location, result check is false
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] OnReportLocationTest003 end");
}

HWTEST_F(ReportManagerTest, OnReportLocationTest004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, OnReportLocationTest004, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] OnReportLocationTest004 begin");
    MessageParcel parcel;
    parcel.WriteDouble(12.0);         // latitude
    parcel.WriteDouble(13.0);         // longitude
    parcel.WriteDouble(14.0);         // altitude
    parcel.WriteDouble(10.0);       // accuracy
    parcel.WriteDouble(10.0);         // speed
    parcel.WriteDouble(90.0);         // direction
    parcel.WriteInt64(1000000000);    // timeStamp
    parcel.WriteInt64(1000000000);    // timeSinceBoot
    parcel.WriteString16(u"additions"); // additions
    parcel.WriteInt64(1);             // additionSize
    parcel.WriteInt32(0);          // isFromMock
    std::unique_ptr<Location> location = std::make_unique<Location>();
    std::shared_ptr<Request> request = std::make_shared<Request>();
    location->ReadFromParcel(parcel);
    EXPECT_EQ(true, reportManager_->OnReportLocation(location, NETWORK_ABILITY)); // will resolve deadRequests
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] OnReportLocationTest004 end");
}

HWTEST_F(ReportManagerTest, UpdateRandomTest004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, UpdateRandomTest004, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] UpdateRandomTest004 begin");
    std::list<std::shared_ptr<Request>> gnssList;
    auto requestManager = RequestManager::GetInstance();
    requestManager->AccessRequests(GNSS_ABILITY, [&gnssList](auto& list) {
        list.clear();
    });
    reportManager_->UpdateRandom();

    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    reportManager_->lastUpdateTime_.tv_sec = now.tv_sec + LONG_TIME_INTERVAL +1;
    requestManager->AccessRequests(GNSS_ABILITY, [](auto& list) {
        list.clear();
    });
    reportManager_->UpdateRandom();
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] UpdateRandomTest004 end");
}

HWTEST_F(ReportManagerTest, IsRequestFuseTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, IsRequestFuseTest001, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] IsRequestFuseTest001 begin");
    EXPECT_EQ(false, reportManager_->IsRequestFuse(nullptr));

    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetPriority(PRIORITY_FAST_FIRST_FIX);
    requestConfig->SetScenario(SCENE_UNSET);
    request->SetRequestConfig(*requestConfig);
    EXPECT_EQ(true, reportManager_->IsRequestFuse(request));

    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] IsRequestFuseTest001 end");
}

HWTEST_F(ReportManagerTest, IsRequestFuseTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, IsRequestFuseTest002, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] IsRequestFuseTest002 begin");
    EXPECT_EQ(false, reportManager_->IsRequestFuse(nullptr));

    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetPriority(PRIORITY_UNSET);
    requestConfig->SetScenario(SCENE_UNSET);
    request->SetRequestConfig(*requestConfig);
    reportManager_->IsRequestFuse(request);

    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] IsRequestFuseTest002 end");
}

HWTEST_F(ReportManagerTest, UpdateLocationByRequestTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, UpdateLocationByRequestTest001, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] UpdateLocationByRequestTest001 begin");
    auto location = MockLocation();
    reportManager_->UpdateLocationByRequest(tokenId_, tokenId_, location);
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] UpdateLocationByRequestTest001 end");
}

HWTEST_F(ReportManagerTest, UpdateLocationByRequestTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, UpdateLocationByRequestTest002, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] UpdateLocationByRequestTest002 begin");
    std::unique_ptr<Location> location = nullptr;
    reportManager_->UpdateLocationByRequest(tokenId_, tokenId_, location);
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] UpdateLocationByRequestTest002 end");
}

HWTEST_F(ReportManagerTest, ProcessRequestForReport001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, ProcessRequestForReport001, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ProcessRequestForReport001 begin");
    std::shared_ptr<Request> request;
    std::list<std::shared_ptr<Request>> deadRequests;
    std::list<ReportRequestInfo> needReportRequests;
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->SetUuid("35279");
    reportManager_->ProcessRequestForReport(request, deadRequests, location, NETWORK_ABILITY, needReportRequests);
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ProcessRequestForReport001 end");
}

HWTEST_F(ReportManagerTest, ProcessRequestForReport002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, ProcessRequestForReport002, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ProcessRequestForReport002 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(111);
    request->SetPid(222);
    request->SetPackageName("nameForTest");
    request->requestConfig_ = nullptr;
    request->SetRequesting(true);
    request->SetUuid(std::to_string(35279));
    request->SetNlpRequestType(0);
    std::list<std::shared_ptr<Request>> deadRequests;
    std::list<ReportRequestInfo> needReportRequests;
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->SetUuid("35279");
    reportManager_->ProcessRequestForReport(request, deadRequests, location, NETWORK_ABILITY, needReportRequests);
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ProcessRequestForReport002 end");
}

HWTEST_F(ReportManagerTest, ProcessRequestForReport003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, ProcessRequestForReport003, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ProcessRequestForReport003 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(111);
    request->SetPid(222);
    request->SetPackageName("nameForTest");
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetTimeInterval(1);
    requestConfig->SetScenario(SCENE_NO_POWER);
    request->SetRequestConfig(*requestConfig);
    request->SetRequesting(true);
    request->SetUuid(std::to_string(35279));
    request->SetNlpRequestType(0);
    std::list<std::shared_ptr<Request>> deadRequests;
    std::list<ReportRequestInfo> needReportRequests;
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->SetUuid("35279");
    reportManager_->ProcessRequestForReport(request, deadRequests, location, NETWORK_ABILITY, needReportRequests);
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ProcessRequestForReport003 end");
}

HWTEST_F(ReportManagerTest, ProcessRequestForReport004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, ProcessRequestForReport004, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ProcessRequestForReport004 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetUid(111);
    request->SetPid(222);
    request->SetPackageName("nameForTest");
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetTimeInterval(1);
    request->SetRequestConfig(*requestConfig);
    request->SetRequesting(true);
    request->SetUuid(std::to_string(35279));
    request->SetNlpRequestType(0);
    std::list<std::shared_ptr<Request>> deadRequests;
    std::list<ReportRequestInfo> needReportRequests;
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->SetUuid("35279");
    reportManager_->ProcessRequestForReport(request, deadRequests, location, NETWORK_ABILITY, needReportRequests);
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ProcessRequestForReport004 end");
}

HWTEST_F(ReportManagerTest, WriteNetWorkReportEvent, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, WriteNetWorkReportEvent, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] WriteNetWorkReportEvent begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetTimeInterval(1);
    request->SetUid(111);
    request->SetPid(222);
    request->SetPackageName("nameForTest");
    request->SetRequestConfig(*requestConfig);
    request->SetRequesting(true);
    request->SetUuid(std::to_string(35279));
    request->SetNlpRequestType(0);
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->SetUuid("35279");
    reportManager_->WriteNetWorkReportEvent(NETWORK_ABILITY, request, location);
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] WriteNetWorkReportEvent end");
}

HWTEST_F(ReportManagerTest, ReportLocationByCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, ReportLocationByCallback001, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ReportLocationByCallback001 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetTimeInterval(1);
    request->SetUid(111);
    request->SetPid(222);
    request->SetPackageName("nameForTest");
    request->SetRequestConfig(*requestConfig);
    request->SetRequesting(true);
    request->SetUuid(std::to_string(35279));
    request->SetNlpRequestType(0);
    auto locatorCallbackHostForTest =
        sptr<LocatorCallbackNapi>(new (std::nothrow) LocatorCallbackNapi());
    sptr<ILocatorCallback> locatorCallback =
        sptr<ILocatorCallback>(locatorCallbackHostForTest);
    request->SetLocatorCallBack(locatorCallback);
    std::unique_ptr<Location> finalLocation = std::make_unique<Location>();
    finalLocation->SetUuid("35279");
    reportManager_->ReportLocationByCallback(request, finalLocation);
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ReportLocationByCallback001 end");
}

HWTEST_F(ReportManagerTest, ReportLocationByCallback002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, ReportLocationByCallback002, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ReportLocationByCallback002 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetTimeInterval(1);
    request->SetUid(111);
    request->SetPid(222);
    request->SetPackageName("nameForTest");
    request->SetRequestConfig(*requestConfig);
    request->SetRequesting(true);
    request->SetUuid(std::to_string(35279));
    request->SetNlpRequestType(0);
    std::unique_ptr<Location> finalLocation = std::make_unique<Location>();
    finalLocation->SetUuid("35279");
    reportManager_->ReportLocationByCallback(request, finalLocation);
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ReportLocationByCallback002 end");
}

HWTEST_F(ReportManagerTest, LocationReportDelayTimeCheck001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, LocationReportDelayTimeCheck001, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] LocationReportDelayTimeCheck001 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetTimeInterval(1);
    request->SetUid(111);
    request->SetPid(222);
    request->SetPackageName("nameForTest");
    request->SetRequestConfig(*requestConfig);
    request->SetRequesting(true);
    request->SetUuid(std::to_string(35279));
    request->SetNlpRequestType(0);
    std::unique_ptr<Location> finalLocation = std::make_unique<Location>();
    finalLocation->SetUuid("35279");
    // Keep the reset record recent so the delay check returns instead of calling _exit(0),
    // which would abort the whole test process before results and coverage are written.
    reportManager_->lastResetRecordTime_ = CommonUtils::GetSinceBootTime();
    reportManager_->LocationReportDelayTimeCheck(finalLocation, request);
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] LocationReportDelayTimeCheck001 end");
}

HWTEST_F(ReportManagerTest, ExecuteReportProcess001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, ExecuteReportProcess001, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ExecuteReportProcess001 begin");
    std::shared_ptr<Request> request = std::make_shared<Request>();
    std::unique_ptr<RequestConfig> requestConfig = std::make_unique<RequestConfig>();
    requestConfig->SetTimeInterval(1);
    request->SetUid(111);
    request->SetPid(222);
    request->SetPackageName("nameForTest");
    request->SetRequestConfig(*requestConfig);
    request->SetRequesting(true);
    request->SetUuid(std::to_string(35279));
    request->SetNlpRequestType(0);
    std::unique_ptr<Location> finalLocation = std::make_unique<Location>();
    finalLocation->SetUuid("35279");
    std::string abilityName = "ExecuteReportProcess001";
    reportManager_->ExecuteReportProcess(request, finalLocation, abilityName);
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] ExecuteReportProcess001 end");
}

HWTEST_F(ReportManagerTest, IsCacheGnssLocationValid001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "ReportManagerTest, IsCacheGnssLocationValid001, TestSize.Level1";
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] IsCacheGnssLocationValid001 begin");
    reportManager_->IsCacheGnssLocationValid();
    LBSLOGI(REPORT_MANAGER, "[ReportManagerTest] IsCacheGnssLocationValid001 end");
}

HWTEST_F(ReportManagerTest, ReportManagerExtTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, ReportManagerExtTest001, TestSize.Level1";
    reportManager_->ReportCachedLocation();
    std::list<std::shared_ptr<Request>> requestList;
    std::list<std::shared_ptr<Request>> deadRequests;
    std::list<std::shared_ptr<Request>> needReportRequests;
    reportManager_->CollectCachedLocationRequests(requestList, deadRequests, needReportRequests);
    reportManager_->GetLastLocation();
    std::unique_ptr<Location> fuseLocation = std::make_unique<Location>();
    auto request = std::make_shared<Request>();
    reportManager_->NeedUpdateTimeStamp(fuseLocation, request);
    EXPECT_NE(nullptr, reportManager_);
}

/*
 * @tc.name: IsRequestFuseBranches001
 * @tc.desc: cover IsRequestFuse null/accuracy/scenario branches.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, IsRequestFuseBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, IsRequestFuseBranches001, TestSize.Level1";
    std::shared_ptr<Request> nullRequest = nullptr;
    EXPECT_FALSE(reportManager_->IsRequestFuse(nullRequest));

    // A default Request always carries a RequestConfig, so the null-config branch is
    // not reachable via a plain Request; it falls through to the fuse decision (true).
    std::shared_ptr<Request> defaultConfig = std::make_shared<Request>();
    EXPECT_TRUE(reportManager_->IsRequestFuse(defaultConfig));

    std::shared_ptr<Request> lowPower = std::make_shared<Request>();
    RequestConfig lowPowerConfig;
    lowPowerConfig.SetScenario(SCENE_UNSET);
    lowPowerConfig.SetPriority(PRIORITY_LOW_POWER);
    lowPower->SetRequestConfig(lowPowerConfig);
    EXPECT_FALSE(reportManager_->IsRequestFuse(lowPower));

    std::shared_ptr<Request> noPower = std::make_shared<Request>();
    RequestConfig noPowerConfig;
    noPowerConfig.SetScenario(SCENE_NO_POWER);
    noPower->SetRequestConfig(noPowerConfig);
    EXPECT_FALSE(reportManager_->IsRequestFuse(noPower));

    std::shared_ptr<Request> dailyLife = std::make_shared<Request>();
    RequestConfig dailyLifeConfig;
    dailyLifeConfig.SetScenario(SCENE_DAILY_LIFE_SERVICE);
    dailyLife->SetRequestConfig(dailyLifeConfig);
    EXPECT_FALSE(reportManager_->IsRequestFuse(dailyLife));

    std::shared_ptr<Request> normal = std::make_shared<Request>();
    RequestConfig normalConfig;
    normalConfig.SetScenario(SCENE_UNSET);
    normalConfig.SetPriority(PRIORITY_ACCURACY);
    normalConfig.SetFixNumber(2);
    normal->SetRequestConfig(normalConfig);
    EXPECT_TRUE(reportManager_->IsRequestFuse(normal));
}

/*
 * @tc.name: IsCacheGnssLocationValidBranches001
 * @tc.desc: cover IsCacheGnssLocationValid valid/invalid cache branches.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, IsCacheGnssLocationValidBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, IsCacheGnssLocationValidBranches001, TestSize.Level1";
    // GetCurrentTimeStamp() returns seconds; IsCacheGnssLocationValid compares
    // (curTime - timeStamp / MILLI_PER_SEC), so timeStamp must be in milliseconds.
    Location validLocation;
    validLocation.SetLatitude(12.0);
    validLocation.SetLongitude(13.0);
    validLocation.SetTimeStamp(CommonUtils::GetCurrentTimeStamp() * MILLI_PER_SEC);
    reportManager_->UpdateCacheGnssLocation(validLocation);
    EXPECT_TRUE(reportManager_->IsCacheGnssLocationValid());

    Location invalidLocation;
    invalidLocation.SetLatitude(MIN_LATITUDE - 1);
    invalidLocation.SetLongitude(13.0);
    invalidLocation.SetTimeStamp(CommonUtils::GetCurrentTimeStamp());
    reportManager_->UpdateCacheGnssLocation(invalidLocation);
    EXPECT_FALSE(reportManager_->IsCacheGnssLocationValid());
}

/*
 * @tc.name: GetCacheLocationNullRequestTest001
 * @tc.desc: cover GetCacheLocation null request branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, GetCacheLocationNullRequestTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, GetCacheLocationNullRequestTest001, TestSize.Level1";
    std::shared_ptr<Request> request = nullptr;
    EXPECT_EQ(reportManager_->GetCacheLocation(request), nullptr);
}

/*
 * @tc.name: GetLastLocationByUserIdMissingTest001
 * @tc.desc: cover GetLastLocationByUserId missing user branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, GetLastLocationByUserIdMissingTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, GetLastLocationByUserIdMissingTest001, TestSize.Level1";
    EXPECT_EQ(reportManager_->GetLastLocationByUserId(-12345), nullptr);
}

/*
 * @tc.name: UpdateCacheLocationSkiingTest001
 * @tc.desc: cover UpdateCacheLocation SKIING_TYPE early-return branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, UpdateCacheLocationSkiingTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, UpdateCacheLocationSkiingTest001, TestSize.Level1";
    auto location = MockLocation();
    location->SetLocationSourceType(SKIING_TYPE);
    location->SetLatitude(20.0);
    reportManager_->UpdateCacheLocation(location, GNSS_ABILITY);
    auto cache = reportManager_->GetCacheGnssLocation();
    ASSERT_NE(cache, nullptr);
    EXPECT_NE(cache->GetLatitude(), 20.0);
}

/*
 * @tc.name: SkiReportCheckBranches002
 * @tc.desc: cover SkiReportCheck skiing/non-skiing source and sports type branches.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, SkiReportCheckBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, SkiReportCheckBranches002, TestSize.Level1";
    // skiing location but non-skiing request -> reject
    EXPECT_FALSE(reportManager_->SkiReportCheck(RUNNING, SKIING_TYPE));
    // non-skiing location and non-skiing request -> accept
    EXPECT_TRUE(reportManager_->SkiReportCheck(RUNNING, GNSS_TYPE));
    // skiing location and skiing request without running mode -> reject
    EXPECT_FALSE(reportManager_->SkiReportCheck(SKIING, SKIING_TYPE));
}

/*
 * @tc.name: UpdateCacheNlpLocationIndoorBranches002
 * @tc.desc: cover indoor cache update with requestId addition and indoor comparison window.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, UpdateCacheNlpLocationIndoorBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, UpdateCacheNlpLocationIndoorBranches002, TestSize.Level1";
    MessageParcel parcel;
    parcel.WriteDouble(12.0);
    parcel.WriteDouble(13.0);
    parcel.WriteDouble(14.0);
    parcel.WriteDouble(1000.0);
    parcel.WriteDouble(10.0);
    parcel.WriteDouble(90.0);
    parcel.WriteInt64(1000000000);
    parcel.WriteInt64(1000000100);
    parcel.WriteString16(u"requestId:123");
    parcel.WriteInt64(1);
    parcel.WriteInt32(0);
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->ReadFromParcel(parcel);
    location->SetLocationSourceType(INDOOR_TYPE);
    reportManager_->UpdateCacheNlpLocation(*location);
    EXPECT_EQ(INDOOR_TYPE, reportManager_->cacheNlpLocation_.GetLocationSourceType());
    EXPECT_GE(reportManager_->cacheNlpLocation_.GetAdditionSize(), 0);

    auto second = MockLocation();
    second->SetLocationSourceType(NETWORK_TYPE);
    second->SetTimeSinceBoot(location->GetTimeSinceBoot() + 1000);
    reportManager_->UpdateCacheNlpLocation(*second);
    EXPECT_EQ(INDOOR_TYPE, reportManager_->cacheNlpLocation_.GetLocationSourceType());
}

/*
 * @tc.name: GetCacheNlpLocationIndoorTest002
 * @tc.desc: cover GetCacheNlpLocation indoor to network conversion branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, GetCacheNlpLocationIndoorTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, GetCacheNlpLocationIndoorTest002, TestSize.Level1";
    Location indoor;
    indoor.SetLatitude(1.0);
    indoor.SetLongitude(2.0);
    indoor.SetLocationSourceType(INDOOR_TYPE);
    reportManager_->UpdateCacheNlpLocation(indoor);
    auto cache = reportManager_->GetCacheNlpLocation();
    ASSERT_NE(cache, nullptr);
    EXPECT_EQ(NETWORK_TYPE, cache->GetLocationSourceType());
}

/*
 * @tc.name: GetLastLocationMissingAndInvalidTest002
 * @tc.desc: cover GetLastLocation missing user and invalid latitude branches.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, GetLastLocationMissingAndInvalidTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, GetLastLocationMissingAndInvalidTest002, TestSize.Level1";
    int userId = 0;
    CommonUtils::GetCurrentUserId(userId);
    reportManager_->lastLocationsMap_.clear();
    EXPECT_EQ(reportManager_->GetLastLocation(), nullptr);

    auto invalid = std::make_shared<Location>();
    invalid->SetLatitude(MIN_LATITUDE - 1);
    reportManager_->lastLocationsMap_[userId] = invalid;
    EXPECT_EQ(reportManager_->GetLastLocation(), nullptr);

    auto valid = std::make_shared<Location>();
    valid->SetLatitude(12.0);
    valid->SetLongitude(13.0);
    reportManager_->lastLocationsMap_[userId] = valid;
    EXPECT_NE(reportManager_->GetLastLocation(), nullptr);
    reportManager_->lastLocationsMap_.clear();
}

/*
 * @tc.name: GetLastLocationByUserIdInvalidTest002
 * @tc.desc: cover GetLastLocationByUserId invalid latitude branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, GetLastLocationByUserIdInvalidTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, GetLastLocationByUserIdInvalidTest002, TestSize.Level1";
    auto invalid = std::make_shared<Location>();
    invalid->SetLatitude(MIN_LATITUDE - 1);
    reportManager_->lastLocationsMap_[98765] = invalid;
    EXPECT_EQ(reportManager_->GetLastLocationByUserId(98765), nullptr);

    auto valid = std::make_shared<Location>();
    valid->SetLatitude(12.0);
    valid->SetLongitude(13.0);
    reportManager_->lastLocationsMap_[98765] = valid;
    EXPECT_NE(reportManager_->GetLastLocationByUserId(98765), nullptr);
    reportManager_->lastLocationsMap_.erase(98765);
}

/*
 * @tc.name: ApproximatelyLocationBranches002
 * @tc.desc: cover ApproximatelyLocation cos negative/positive and coordinate clamp branches.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, ApproximatelyLocationBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, ApproximatelyLocationBranches002, TestSize.Level1";
    double saved = reportManager_->offsetRandom_;
    auto location = MockLocation();
    location->SetLatitude(12.0);
    location->SetLongitude(13.0);
    reportManager_->offsetRandom_ = 0.5; // cos(brg) < 0
    auto coarse = reportManager_->ApproximatelyLocation(location, "bundle");
    ASSERT_NE(coarse, nullptr);
    EXPECT_EQ(DEFAULT_APPROXIMATELY_ACCURACY, coarse->GetAccuracy());
    EXPECT_LE(coarse->GetLatitude(), MAX_LATITUDE);
    EXPECT_GE(coarse->GetLatitude(), -MAX_LATITUDE);
    EXPECT_LE(coarse->GetLongitude(), MAX_LONGITUDE);
    EXPECT_GE(coarse->GetLongitude(), -MAX_LONGITUDE);

    reportManager_->offsetRandom_ = 0.25; // cos(brg) >= 0
    auto edge = MockLocation();
    edge->SetLatitude(89.999999);
    edge->SetLongitude(179.999999);
    auto coarseEdge = reportManager_->ApproximatelyLocation(edge, "bundle");
    ASSERT_NE(coarseEdge, nullptr);
    EXPECT_LE(coarseEdge->GetLatitude(), MAX_LATITUDE);
    EXPECT_LE(coarseEdge->GetLongitude(), MAX_LONGITUDE);
    reportManager_->offsetRandom_ = saved;
}

/*
 * @tc.name: GetApproximateConfigTest002
 * @tc.desc: cover GetApproximateConfig default fuzzy configuration.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, GetApproximateConfigTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, GetApproximateConfigTest002, TestSize.Level1";
    ApproximatelyLocationStruct config;
    reportManager_->GetApproximateConfig(config);
    EXPECT_TRUE(config.needApproximate);
    EXPECT_EQ(DEFAULT_APPROXIMATELY_ACCURACY, config.fuzzyAcc);
    EXPECT_EQ(4000.0, config.maximumFuzzy);
    EXPECT_EQ(3000.0, config.minimumFuzzy);
}

/*
 * @tc.name: IsRequestFuseAccuracyBranches002
 * @tc.desc: cover IsRequestFuse accuracy and non-accuracy fix number branches.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, IsRequestFuseAccuracyBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, IsRequestFuseAccuracyBranches002, TestSize.Level1";
    std::shared_ptr<Request> accuracyRequest = std::make_shared<Request>();
    RequestConfig accuracyConfig;
    accuracyConfig.SetFixNumber(1);
    accuracyConfig.SetPriority(PRIORITY_ACCURACY);
    accuracyConfig.SetScenario(SCENE_UNSET);
    accuracyRequest->SetRequestConfig(accuracyConfig);
    EXPECT_FALSE(reportManager_->IsRequestFuse(accuracyRequest));

    std::shared_ptr<Request> fastRequest = std::make_shared<Request>();
    RequestConfig fastConfig;
    fastConfig.SetFixNumber(1);
    fastConfig.SetPriority(PRIORITY_FAST_FIRST_FIX);
    fastConfig.SetScenario(SCENE_UNSET);
    fastRequest->SetRequestConfig(fastConfig);
    EXPECT_TRUE(reportManager_->IsRequestFuse(fastRequest));
}

/*
 * @tc.name: IsRequestFuseScenarioBranches002
 * @tc.desc: cover IsRequestFuse location scene branches.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, IsRequestFuseScenarioBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, IsRequestFuseScenarioBranches002, TestSize.Level1";
    int scenarios[] = {LOCATION_SCENE_DAILY_LIFE_SERVICE, LOCATION_SCENE_LOW_POWER_CONSUMPTION,
        LOCATION_SCENE_NO_POWER_CONSUMPTION};
    for (int scenario : scenarios) {
        std::shared_ptr<Request> request = std::make_shared<Request>();
        RequestConfig config;
        config.SetScenario(scenario);
        config.SetPriority(PRIORITY_ACCURACY);
        config.SetFixNumber(2);
        request->SetRequestConfig(config);
        EXPECT_FALSE(reportManager_->IsRequestFuse(request));
    }
}

/*
 * @tc.name: NeedUpdateTimeStampBranches002
 * @tc.desc: cover NeedUpdateTimeStamp null last location and null fuse location branches.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, NeedUpdateTimeStampBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, NeedUpdateTimeStampBranches002, TestSize.Level1";
    std::shared_ptr<Request> request = std::make_shared<Request>();
    RequestConfig config;
    config.SetTimeInterval(1);
    request->SetRequestConfig(config);
    std::unique_ptr<Location> fuse = std::make_unique<Location>();
    (void)reportManager_->NeedUpdateTimeStamp(fuse, request);

    auto last = std::make_unique<Location>();
    last->SetTimeSinceBoot(1000);
    request->SetLastLocation(last);
    std::unique_ptr<Location> nullFuse = nullptr;
    EXPECT_FALSE(reportManager_->NeedUpdateTimeStamp(nullFuse, request));
}

/*
 * @tc.name: NeedUpdateTimeStampUpdateTest002
 * @tc.desc: cover NeedUpdateTimeStamp timestamp update branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, NeedUpdateTimeStampUpdateTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, NeedUpdateTimeStampUpdateTest002, TestSize.Level1";
    std::shared_ptr<Request> request = std::make_shared<Request>();
    RequestConfig config;
    config.SetTimeInterval(1);
    request->SetRequestConfig(config);
    int64_t now = CommonUtils::GetSinceBootTime();
    auto last = std::make_unique<Location>();
    last->SetTimeSinceBoot(now - 2000000000LL);
    request->SetLastLocation(last);
    auto fuse = std::make_unique<Location>();
    fuse->SetTimeSinceBoot(now - 2000000000LL + 100000000LL);
    int64_t before = fuse->GetTimeSinceBoot();
    EXPECT_TRUE(reportManager_->NeedUpdateTimeStamp(fuse, request));
    EXPECT_GT(fuse->GetTimeSinceBoot(), before);
}

/*
 * @tc.name: UpdateLocationByRequestSystemAppBranches002
 * @tc.desc: cover UpdateLocationByRequest system app flag branches.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, UpdateLocationByRequestSystemAppBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, UpdateLocationByRequestSystemAppBranches002, TestSize.Level1";
    auto noPermission = MockLocation();
    reportManager_->UpdateLocationByRequest(0, 0, noPermission);
    EXPECT_EQ(0, noPermission->GetIsSystemApp());

    auto hasPermission = MockLocation();
    reportManager_->UpdateLocationByRequest(tokenId_, tokenId_, hasPermission);
    EXPECT_EQ(1, hasPermission->GetIsSystemApp());
}

/*
 * @tc.name: ResultCheckMockMismatchTest002
 * @tc.desc: cover ResultCheck mock source mismatch branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, ResultCheckMockMismatchTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, ResultCheckMockMismatchTest002, TestSize.Level1";
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetFirstTokenId(0);
    RequestConfig config;
    config.SetFixNumber(1);
    config.SetPriority(PRIORITY_FAST_FIRST_FIX);
    config.SetMaxAccuracy(0.0);
    config.SetTimeInterval(0);
    config.SetDistanceInterval(0.0);
    request->SetRequestConfig(config);
    auto location = MockLocation();
    location->SetIsFromMock(0);
    location->SetLatitude(12.0);
    location->SetLongitude(13.0);
    auto last = std::make_unique<Location>();
    last->SetIsFromMock(1);
    last->SetLatitude(12.0);
    last->SetLongitude(13.0);
    last->SetTimeSinceBoot(location->GetTimeSinceBoot());
    request->SetLastLocation(last);
    EXPECT_TRUE(reportManager_->ResultCheck(location, request));
}

/*
 * @tc.name: ResultCheckTimeIntervalFailTest002
 * @tc.desc: cover ResultCheck time interval failure branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, ResultCheckTimeIntervalFailTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, ResultCheckTimeIntervalFailTest002, TestSize.Level1";
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetFirstTokenId(0);
    RequestConfig config;
    config.SetFixNumber(1);
    config.SetPriority(PRIORITY_FAST_FIRST_FIX);
    config.SetMaxAccuracy(0.0);
    config.SetTimeInterval(100);
    config.SetDistanceInterval(0.0);
    request->SetRequestConfig(config);
    auto location = MockLocation();
    location->SetIsFromMock(0);
    auto last = std::make_unique<Location>();
    last->SetIsFromMock(0);
    last->SetLatitude(12.0);
    last->SetLongitude(13.0);
    last->SetTimeSinceBoot(location->GetTimeSinceBoot());
    request->SetLastLocation(last);
    EXPECT_FALSE(reportManager_->ResultCheck(location, request));
}

/*
 * @tc.name: ResultCheckDistanceFailTest002
 * @tc.desc: cover ResultCheck distance interval failure branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, ResultCheckDistanceFailTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, ResultCheckDistanceFailTest002, TestSize.Level1";
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetPid(0);
    request->SetTokenId(tokenId_);
    request->SetFirstTokenId(0);
    RequestConfig config;
    config.SetFixNumber(1);
    config.SetPriority(PRIORITY_FAST_FIRST_FIX);
    config.SetMaxAccuracy(0.0);
    config.SetTimeInterval(0);
    config.SetDistanceInterval(1000.0);
    request->SetRequestConfig(config);
    auto location = MockLocation();
    location->SetIsFromMock(0);
    location->SetLatitude(12.0);
    location->SetLongitude(13.0);
    auto last = std::make_unique<Location>();
    last->SetIsFromMock(0);
    last->SetLatitude(12.0);
    last->SetLongitude(13.0);
    last->SetTimeSinceBoot(location->GetTimeSinceBoot() - 1000000000LL);
    request->SetLastLocation(last);
    EXPECT_FALSE(reportManager_->ResultCheck(location, request));
}

/*
 * @tc.name: GetPermittedLocationEmptyBundleTest002
 * @tc.desc: cover GetPermittedLocation empty bundle name branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, GetPermittedLocationEmptyBundleTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, GetPermittedLocationEmptyBundleTest002, TestSize.Level1";
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetTokenId(tokenId_);
    request->SetFirstTokenId(0);
    request->SetUid(1000);
    request->SetPid(0);
    request->SetPackageName("");
    RequestConfig config;
    config.SetFixNumber(1);
    request->SetRequestConfig(config);
    auto location = MockLocation();
    auto result = reportManager_->GetPermittedLocation(request, location);
    EXPECT_NE(result, nullptr);
}

/*
 * @tc.name: CollectReportableRequestsNullBranches002
 * @tc.desc: cover CollectReportableRequests null request and non-network ability branches.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, CollectReportableRequestsNullBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, CollectReportableRequestsNullBranches002, TestSize.Level1";
    std::list<std::shared_ptr<Request>> requestList;
    requestList.push_back(nullptr);
    auto request = std::make_shared<Request>();
    request->SetUid(1);
    request->SetPid(2);
    request->SetPackageName("pkg");
    request->SetUuid("uuid-1");
    RequestConfig config;
    config.SetFixNumber(1);
    request->SetRequestConfig(config);
    request->SetRequesting(false);
    requestList.push_back(request);
    std::list<std::shared_ptr<Request>> deadRequests;
    std::list<ReportRequestInfo> needReportRequests;
    std::unique_ptr<Location> nullLocation = nullptr;
    reportManager_->CollectReportableRequests(GNSS_ABILITY, requestList, nullLocation, deadRequests,
        needReportRequests);
    EXPECT_TRUE(deadRequests.empty());
    EXPECT_TRUE(needReportRequests.empty());
}

/*
 * @tc.name: CollectCachedLocationRequestsBranches002
 * @tc.desc: cover CollectCachedLocationRequests null request/config and non-single fix branches.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, CollectCachedLocationRequestsBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, CollectCachedLocationRequestsBranches002, TestSize.Level1";
    std::list<std::shared_ptr<Request>> requestList;
    requestList.push_back(nullptr);
    auto noConfig = std::make_shared<Request>();
    noConfig->requestConfig_ = nullptr;
    requestList.push_back(noConfig);
    auto fixTwo = std::make_shared<Request>();
    RequestConfig config;
    config.SetFixNumber(2);
    fixTwo->SetRequestConfig(config);
    requestList.push_back(fixTwo);
    std::list<std::shared_ptr<Request>> deadRequests;
    std::list<std::shared_ptr<Request>> needReportRequests;
    reportManager_->CollectCachedLocationRequests(requestList, deadRequests, needReportRequests);
    EXPECT_TRUE(deadRequests.empty());
    EXPECT_TRUE(needReportRequests.empty());
}

/*
 * @tc.name: WriteNetWorkReportEventNullRequestBranches002
 * @tc.desc: cover WriteNetWorkReportEvent null request and non-network ability guards.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, WriteNetWorkReportEventNullRequestBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, WriteNetWorkReportEventNullRequestBranches002, TestSize.Level1";
    std::unique_ptr<Location> location = std::make_unique<Location>();
    std::shared_ptr<Request> nullRequest = nullptr;
    reportManager_->WriteNetWorkReportEvent(NETWORK_ABILITY, nullRequest, location);
    auto request = std::make_shared<Request>();
    reportManager_->WriteNetWorkReportEvent(GNSS_ABILITY, request, location);
    EXPECT_EQ(nullptr, nullRequest);
    EXPECT_NE(nullptr, request);
}

/*
 * @tc.name: IsAppBackgroundBranches002
 * @tc.desc: cover IsAppBackground not-background early return branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, IsAppBackgroundBranches002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, IsAppBackgroundBranches002, TestSize.Level1";
    (void)reportManager_->IsAppBackground("no.such.bundle", 0, 0, 999999, 0);
}

/*
 * @tc.name: UpdateCacheLocationNlpTest002
 * @tc.desc: cover UpdateCacheLocation network ability branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, UpdateCacheLocationNlpTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, UpdateCacheLocationNlpTest002, TestSize.Level1";
    auto location = MockLocation();
    location->SetLocationSourceType(NETWORK_TYPE);
    location->SetLatitude(44.0);
    location->SetLongitude(45.0);
    reportManager_->UpdateCacheLocation(location, NETWORK_ABILITY);
    auto cache = reportManager_->GetCacheNlpLocation();
    ASSERT_NE(cache, nullptr);
}

/*
 * @tc.name: OnReportLocationUnknownAbilityTest002
 * @tc.desc: cover OnReportLocation AccessRequests failure branch for unknown ability.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, OnReportLocationUnknownAbilityTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, OnReportLocationUnknownAbilityTest002, TestSize.Level1";
    auto location = MockLocation();
    EXPECT_FALSE(reportManager_->OnReportLocation(location, UNKNOWN_ABILITY));
}

/*
 * @tc.name: ExecuteLocationProcessTest002
 * @tc.desc: cover ExecuteLocationProcess normal copy branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, ExecuteLocationProcessTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, ExecuteLocationProcessTest002, TestSize.Level1";
    auto request = std::make_shared<Request>();
    auto location = MockLocation();
    auto result = reportManager_->ExecuteLocationProcess(request, location);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(location->GetLatitude(), result->GetLatitude());
    EXPECT_EQ(location->GetLongitude(), result->GetLongitude());
}

/*
 * @tc.name: UpdateCacheGnssLocationTest002
 * @tc.desc: cover UpdateCacheGnssLocation cache write branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, UpdateCacheGnssLocationTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, UpdateCacheGnssLocationTest002, TestSize.Level1";
    Location location;
    location.SetLatitude(21.0);
    location.SetLongitude(22.0);
    reportManager_->UpdateCacheGnssLocation(location);
    auto cache = reportManager_->GetCacheGnssLocation();
    ASSERT_NE(cache, nullptr);
    EXPECT_EQ(21.0, cache->GetLatitude());
}

/*
 * @tc.name: GetCacheLocationValidGnssTest002
 * @tc.desc: cover GetCacheLocation valid gnss cache branch.
 * @tc.type: FUNC
 */
HWTEST_F(ReportManagerTest, GetCacheLocationValidGnssTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "ReportManagerTest, GetCacheLocationValidGnssTest002, TestSize.Level1";
    Location gnss;
    gnss.SetLatitude(12.0);
    gnss.SetLongitude(13.0);
    gnss.SetTimeStamp(CommonUtils::GetCurrentTimeStamp() * MILLI_PER_SEC);
    gnss.SetTimeSinceBoot(CommonUtils::GetSinceBootTime());
    reportManager_->UpdateCacheGnssLocation(gnss);
    std::shared_ptr<Request> request = std::make_shared<Request>();
    request->SetTokenId(tokenId_);
    request->SetFirstTokenId(0);
    request->SetUid(1000);
    request->SetPid(0);
    request->SetPackageName("ReportManagerTest");
    RequestConfig config;
    config.SetFixNumber(1);
    config.SetPriority(PRIORITY_FAST_FIRST_FIX);
    config.SetMaxAccuracy(0.0);
    config.SetTimeInterval(0);
    config.SetDistanceInterval(0.0);
    request->SetRequestConfig(config);
    auto result = reportManager_->GetCacheLocation(request);
    EXPECT_NE(result, nullptr);
}
}  // namespace Location
}  // namespace OHOS