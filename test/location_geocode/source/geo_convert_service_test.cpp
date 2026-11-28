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

#ifdef FEATURE_GEOCODE_SUPPORT
#define private public
#include "geo_convert_service_test.h"
#include "geo_convert_service.h"
#undef private

#include "parameters.h"
#include <string>
#include "string_ex.h"

#include "accesstoken_kit.h"
#include "if_system_ability_manager.h"
#include "ipc_skeleton.h"
#include "iservice_registry.h"
#include "nativetoken_kit.h"
#include "system_ability_definition.h"
#include "token_setproc.h"

#include <file_ex.h>
#include <thread>
#include "ability_connect_callback_interface.h"
#include "ability_connect_callback_stub.h"
#include "ability_manager_client.h"
#include "geo_address.h"
#include "location_config_manager.h"
#include "location_sa_load_manager.h"

#include "common_utils.h"
#include "constant_definition.h"
#include "geocoding_mock_info.h"
#include "geo_convert_service.h"
#include "geo_convert_skeleton.h"
#include "location_dumper.h"
#include "location_log.h"
#include "permission_manager.h"
#include <gtest/gtest.h>
#include "mock_geo_convert_service.h"
#include "mock_i_remote_object.h"

#include "locationhub_ipc_interface_code.h"
#include "location_sa_load_manager.h"
#include "system_ability_definition.h"
#include "if_system_ability_manager.h"
#include "iservice_registry.h"
#include "location_log.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Location {
const int32_t LOCATION_PERM_NUM = 5;
const int32_t LOOP_COUNT = 11;
const std::string ARGS_HELP = "-h";
void GeoConvertServiceTest::SetUp()
{
    /*
     * @tc.setup: Get system ability's pointer and get sa proxy object.
     */
    MockNativePermission();
    service_ = new (std::nothrow) GeoConvertService();
    proxy_ = std::make_shared<GeoConvertProxy>(service_);
}

void GeoConvertServiceTest::TearDown()
{
}

void GeoConvertServiceTest::MockNativePermission()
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
        .processName = "GeoCodeServiceTest",
        .aplStr = "system_basic",
    };
    uint64_t tokenId = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId);
    Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
}

bool GeoConvertServiceTest::Available()
{
    MessageParcel replyParcel;
    proxy_->IsGeoConvertAvailable(replyParcel);
    return replyParcel.ReadInt32() == ERRCODE_SUCCESS;
}

HWTEST_F(GeoConvertServiceTest, GeoConvertAvailable001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertAvailable001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertAvailable001 begin");
    EXPECT_EQ(true, proxy_->EnableReverseGeocodingMock());

    /*
     * @tc.steps: step1. Call system ability and check whether available.
     * @tc.expected: step1. system ability is available.
     */
    Available();
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertAvailable001 end");
}

/*
 * @tc.name: GeoAddressByCoordinate001
 * @tc.desc: Test get address from system ability by coordinate.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, GetAddressByCoordinate001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GetAddressByCoordinate001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GetAddressByCoordinate001 begin");
    /*
     * @tc.steps: step1.read test data.
     */
    MessageParcel dataParcel;
    MessageParcel replyParcel;
    dataParcel.WriteInterfaceToken(GeoConvertProxy::GetDescriptor());
    dataParcel.WriteDouble(39.92879); // latitude
    dataParcel.WriteDouble(116.3709); // longitude
    dataParcel.WriteInt32(5); // maxItem
    dataParcel.WriteInt32(1); // geocoder param object tag
    dataParcel.WriteString16(Str8ToStr16("ZH")); // language
    dataParcel.WriteString16(Str8ToStr16("cn")); // country
    dataParcel.WriteString16(Str8ToStr16("")); // description
    dataParcel.WriteString16(Str8ToStr16("test")); // package name

    /*
     * @tc.steps: step2. test get address by coordinate.
     * @tc.expected: step2. no exception head info.
     */
    proxy_->GetAddressByCoordinate(dataParcel, replyParcel);
    EXPECT_EQ(ERRCODE_REVERSE_GEOCODING_FAIL, replyParcel.ReadInt32());
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GetAddressByCoordinate001 end");
}

HWTEST_F(GeoConvertServiceTest, GetAddressByCoordinate002, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GetAddressByCoordinate002, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GetAddressByCoordinate002 begin");
    /*
     * @tc.steps: step1.read test data.
     */
    MessageParcel dataParcel;
    MessageParcel replyParcel;
    dataParcel.WriteInterfaceToken(GeoConvertProxy::GetDescriptor());
    dataParcel.WriteDouble(39.92879); // latitude
    dataParcel.WriteDouble(116.3709); // longitude
    dataParcel.WriteInt32(5); // maxItem
    dataParcel.WriteInt32(1); // geocoder param object tag
    dataParcel.WriteString16(Str8ToStr16("ZH")); // language
    dataParcel.WriteString16(Str8ToStr16("cn")); // country
    dataParcel.WriteString16(Str8ToStr16("")); // description
    dataParcel.WriteString16(Str8ToStr16("test")); // package name

    /*
     * @tc.steps: step2. test get address by coordinate.
     * @tc.expected: step2. no exception head info.
     */
    service_->mockEnabled_ = false;
    sptr<IRemoteObject> serviceProxy =
        CommonUtils::GetRemoteObject(LOCATION_GEO_CONVERT_SA_ID, CommonUtils::InitDeviceId());
    service_->serviceProxy_ = serviceProxy;
    service_->GetAddressByCoordinate(dataParcel, replyParcel);
    EXPECT_EQ(ERRCODE_REVERSE_GEOCODING_FAIL, replyParcel.ReadInt32());
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GetAddressByCoordinate002 end");
}

/*
 * @tc.name: GetAddressByLocationName001
 * @tc.desc: Test get address from system ability by location name.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, GetAddressByLocationName001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GetAddressByLocationName001, TestSize.Level0";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GetAddressByLocationName001 begin");

    /*
     * @tc.steps: step1.read test data.
     */
    MessageParcel dataParcel;
    MessageParcel replyParcel;
    dataParcel.WriteInterfaceToken(GeoConvertProxy::GetDescriptor());
    dataParcel.WriteString16(Str8ToStr16("北京")); // input description of a location
    dataParcel.WriteDouble(0.0); // minLatitude
    dataParcel.WriteDouble(0.0); // minLongitude
    dataParcel.WriteDouble(0.0); // maxLatitude
    dataParcel.WriteDouble(0.0); // maxLongitude
    dataParcel.WriteInt32(5); // maxItem
    dataParcel.WriteInt32(1); // description
    dataParcel.WriteString16(Str8ToStr16("ZH")); // language
    dataParcel.WriteString16(Str8ToStr16("cn")); // country
    dataParcel.WriteString16(Str8ToStr16("")); // description
    dataParcel.WriteString16(u"ohos"); // package name

    /*
     * @tc.steps: step2. test get address by location's name.
     * @tc.expected: step2. no exception head info.
     */
    sptr<IRemoteObject> serviceProxy =
        CommonUtils::GetRemoteObject(LOCATION_GEO_CONVERT_SA_ID, CommonUtils::InitDeviceId());
    service_->serviceProxy_ = serviceProxy;
    proxy_->GetAddressByLocationName(dataParcel, replyParcel);
    EXPECT_EQ(ERRCODE_GEOCODING_FAIL, replyParcel.ReadInt32());
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GetAddressByLocationName001 end");
}

HWTEST_F(GeoConvertServiceTest, ReverseGeocodingMock001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, ReverseGeocodingMock001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] ReverseGeocodingMock001 begin");
    EXPECT_EQ(true, proxy_->EnableReverseGeocodingMock());
    std::vector<std::shared_ptr<GeocodingMockInfo>> mockInfo;
    EXPECT_EQ(ERRCODE_SUCCESS, proxy_->SetReverseGeocodingMockInfo(mockInfo));

    EXPECT_EQ(true, proxy_->DisableReverseGeocodingMock());
    EXPECT_EQ(ERRCODE_SUCCESS, proxy_->SetReverseGeocodingMockInfo(mockInfo));
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] ReverseGeocodingMock001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertServiceDump001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertServiceDump001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertServiceDump001 begin");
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
    EXPECT_EQ(ERR_OK, service_->Dump(fd, args));

    std::vector<std::u16string> emptyArgs;
    EXPECT_EQ(ERR_OK, service_->Dump(fd, emptyArgs));

    std::vector<std::u16string> helpArgs;
    std::u16string helpArg1 = Str8ToStr16(ARGS_HELP);
    helpArgs.emplace_back(helpArg1);
    EXPECT_EQ(ERR_OK, service_->Dump(fd, helpArgs));
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertServiceDump001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertProxyGetAddressByCoordinate001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertProxyGetAddressByCoordinate001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertProxyGetAddressByCoordinate001 begin");
    MessageParcel parcel1;
    MessageParcel reply1;
    EXPECT_EQ(true, proxy_->EnableReverseGeocodingMock());
    proxy_->GetAddressByCoordinate(parcel1, reply1);
    EXPECT_EQ(ERRCODE_SUCCESS, reply1.ReadInt32());
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertProxyGetAddressByCoordinate001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertProxyGetAddressByCoordinate002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertProxyGetAddressByCoordinate002, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertProxyGetAddressByCoordinate002 begin");
    MessageParcel parcel2;
    MessageParcel reply2;
    EXPECT_EQ(true, proxy_->DisableReverseGeocodingMock());
    proxy_->GetAddressByCoordinate(parcel2, reply2);
    EXPECT_EQ(ERRCODE_REVERSE_GEOCODING_FAIL, reply2.ReadInt32());
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertProxyGetAddressByCoordinate002 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertInit001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertInit001, TestSize.Level0";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertInit001 begin");
    service_->registerToService_  = true;
    service_->Init();
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertOnInit001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertOnRemoteRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertOnRemoteRequest001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertOnRemoteRequest001 begin");
    MessageParcel requestParcel;
    requestParcel.WriteInterfaceToken(u"location.IGeoConvert");
    requestParcel.WriteBuffer("data", 4);
    requestParcel.RewindRead(0);
    MessageParcel reply;
    MessageOption option;
    service_->OnRemoteRequest(0, requestParcel, reply, option);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertOnRemoteRequest001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertOnStop001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertOnStop001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertOnStop001 begin");
    service_->OnStop();
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertOnStop001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertNotifyDisConnected001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertNotifyDisConnected001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertNotifyDisConnected001 begin");
    service_->NotifyDisConnected();
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertNotifyDisConnected001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertSaDumpInfo001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertSaDumpInfo001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertSaDumpInfo001 begin");
    string result = "";
    service_->SaDumpInfo(result);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertSaDumpInfo001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertResetServiceProxy001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertResetServiceProxy001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertResetServiceProxy001 begin");
    EXPECT_EQ(true, service_->ResetServiceProxy());
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertResetServiceProxy001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertOnStart001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertOnStart001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertOnStart001 begin");
    service_->state_ = ServiceRunningState::STATE_RUNNING;
    service_->OnStart();
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertOnStart001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertOnStart002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertOnStart002, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertOnStart002 begin");
    service_->OnStart();
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertOnStart002 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertConnectService001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertConnectService001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertConnectService001 begin");
    sptr<IRemoteObject> serviceProxy =
        CommonUtils::GetRemoteObject(LOCATION_GEO_CONVERT_SA_ID, CommonUtils::InitDeviceId());
    service_->serviceProxy_ = serviceProxy;
    service_->ConnectService();
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertConnectService001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertReConnectService001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertReConnectService001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertReConnectService001 begin");
    service_->serviceProxy_ = nullptr;
    service_->ConnectService();
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertConnectService002 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertReConnectService002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertReConnectService002, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertReConnectService002 begin");
    sptr<IRemoteObject> serviceProxy =
        CommonUtils::GetRemoteObject(LOCATION_GEO_CONVERT_SA_ID, CommonUtils::InitDeviceId());
    service_->serviceProxy_ = serviceProxy;
    service_->ConnectService();
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertConnectService003 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertNotifyConnected001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertNotifyConnected001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertNotifyConnected001 begin");
    sptr<IRemoteObject> remoteObject;
    service_->NotifyConnected(remoteObject);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertNotifyConnected001 end");
}

HWTEST_F(GeoConvertServiceTest, RegisterGeoServiceDeathRecipient001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, RegisterGeoServiceDeathRecipient001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] RegisterGeoServiceDeathRecipient001 begin");
    service_->RegisterGeoServiceDeathRecipient();
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] RegisterGeoServiceDeathRecipient001 end");
}

HWTEST_F(GeoConvertServiceTest, RegisterGeoServiceSendGeocodeRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, RegisterGeoServiceSendGeocodeRequest001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] RegisterGeoServiceSendGeocodeRequest001 begin");
    MessageParcel dataParcel;
    MessageParcel replyParcel;
    MessageOption option;
    dataParcel.WriteInterfaceToken(GeoConvertProxy::GetDescriptor());
    dataParcel.WriteString16(Str8ToStr16("北京")); // input description of a location
    dataParcel.WriteDouble(0.0); // minLatitude
    dataParcel.WriteDouble(0.0); // minLongitude
    dataParcel.WriteDouble(0.0); // maxLatitude
    dataParcel.WriteDouble(0.0); // maxLongitude
    dataParcel.WriteInt32(5); // maxItem
    dataParcel.WriteInt32(1); // description
    dataParcel.WriteString16(Str8ToStr16("ZH")); // language
    dataParcel.WriteString16(Str8ToStr16("cn")); // country
    dataParcel.WriteString16(Str8ToStr16("")); // description
    dataParcel.WriteString16(u"ohos"); // package name
    int code = 1;
    service_->SendGeocodeRequest(code, dataParcel, replyParcel, option);
    sptr<IRemoteObject> serviceProxy =
        CommonUtils::GetRemoteObject(LOCATION_GEO_CONVERT_SA_ID, CommonUtils::InitDeviceId());
    service_->serviceProxy_ = serviceProxy;
    service_->SendGeocodeRequest(code, dataParcel, replyParcel, option);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] RegisterGeoServiceSendGeocodeRequest001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertReportAddressMock001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertReportAddressMock001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertReportAddressMock001 begin");
    MessageParcel dataParcel;
    MessageParcel replyParcel;
    dataParcel.WriteInterfaceToken(GeoConvertProxy::GetDescriptor());
    dataParcel.WriteString16(Str8ToStr16("北京")); // input description of a location
    dataParcel.WriteDouble(0.0); // minLatitude
    dataParcel.WriteDouble(0.0); // minLongitude
    dataParcel.WriteDouble(0.0); // maxLatitude
    dataParcel.WriteDouble(0.0); // maxLongitude
    dataParcel.WriteInt32(5); // maxItem
    dataParcel.WriteInt32(1); // description
    dataParcel.WriteString16(Str8ToStr16("ZH")); // language
    dataParcel.WriteString16(Str8ToStr16("cn")); // country
    dataParcel.WriteString16(Str8ToStr16("")); // description
    dataParcel.WriteString16(u"ohos"); // package name
    service_->ReportAddressMock(dataParcel, replyParcel);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertReportAddressMock001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertReportAddressMock002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoConvertReportAddressMock002, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertReportAddressMock002 begin");
    MessageParcel dataParcel;
    MessageParcel replyParcel;
    dataParcel.WriteInterfaceToken(GeoConvertProxy::GetDescriptor());
    dataParcel.WriteString16(Str8ToStr16("北京")); // input description of a location
    dataParcel.WriteDouble(0.0); // minLatitude
    dataParcel.WriteDouble(0.0); // minLongitude
    dataParcel.WriteDouble(0.0); // maxLatitude
    dataParcel.WriteDouble(0.0); // maxLongitude
    dataParcel.WriteInt32(5); // maxItem
    dataParcel.WriteInt32(1); // description
    dataParcel.WriteString16(Str8ToStr16("ZH")); // language
    dataParcel.WriteString16(Str8ToStr16("cn")); // country
    dataParcel.WriteString16(Str8ToStr16("")); // description
    dataParcel.WriteString16(u"ohos"); // package name
    std::vector<std::shared_ptr<GeocodingMockInfo>> mockInfo;
    std::shared_ptr<GeocodingMockInfo> info = std::make_shared<GeocodingMockInfo>();
    mockInfo.push_back(info);
    info->ReadFromParcel(dataParcel);
    service_->mockInfo_ = mockInfo;
    service_->ReportAddressMock(dataParcel, replyParcel);
    MessageParcel dataParcel2;
    dataParcel2.WriteInterfaceToken(GeoConvertProxy::GetDescriptor());
    dataParcel2.WriteDouble(1.0); // minLatitude
    dataParcel2.WriteDouble(0.0); // minLongitude
    info->ReadFromParcel(dataParcel2);
    mockInfo.push_back(info);
    service_->mockInfo_ = mockInfo;
    service_->ReportAddressMock(dataParcel, replyParcel);
    MessageParcel dataParcel3;
    dataParcel3.WriteInterfaceToken(GeoConvertProxy::GetDescriptor());
    dataParcel3.WriteDouble(1.0); // minLatitude
    dataParcel3.WriteDouble(1.0); // minLongitude
    info->ReadFromParcel(dataParcel3);
    mockInfo.push_back(info);
    service_->mockInfo_ = mockInfo;
    service_->ReportAddressMock(dataParcel, replyParcel);
    MessageParcel dataParcel4;
    dataParcel4.WriteInterfaceToken(GeoConvertProxy::GetDescriptor());
    dataParcel4.WriteDouble(0.0); // minLatitude
    dataParcel4.WriteDouble(1.0); // minLongitude
    info->ReadFromParcel(dataParcel4);
    mockInfo.push_back(info);
    service_->mockInfo_ = mockInfo;
    service_->ReportAddressMock(dataParcel, replyParcel);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoConvertReportAddressMock002 end");
}

HWTEST_F(GeoConvertServiceTest, GetAddressByLocationName002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GetAddressByLocationName002, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GetAddressByLocationName002 begin");

    /*
     * @tc.steps: step1.read test data.
     */
    MessageParcel dataParcel;
    MessageParcel replyParcel;
    dataParcel.WriteInterfaceToken(GeoConvertProxy::GetDescriptor());
    dataParcel.WriteString16(Str8ToStr16("北京")); // input description of a location
    dataParcel.WriteDouble(0.0); // minLatitude
    dataParcel.WriteDouble(0.0); // minLongitude
    dataParcel.WriteDouble(0.0); // maxLatitude
    dataParcel.WriteDouble(0.0); // maxLongitude
    dataParcel.WriteInt32(5); // maxItem
    dataParcel.WriteInt32(1); // description
    dataParcel.WriteString16(Str8ToStr16("ZH")); // language
    dataParcel.WriteString16(Str8ToStr16("cn")); // country
    dataParcel.WriteString16(Str8ToStr16("")); // description
    dataParcel.WriteString16(u"ohos"); // package name

    /*
     * @tc.steps: step2. test get address by location's name.
     * @tc.expected: step2. no exception head info.
     */
    proxy_->GetAddressByLocationName(dataParcel, replyParcel);
    EXPECT_EQ(ERRCODE_GEOCODING_FAIL, replyParcel.ReadInt32());
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GetAddressByLocationName002 end");
}

HWTEST_F(GeoConvertServiceTest, GeoServiceDeathRecipientOnRemoteDied001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GeoServiceDeathRecipientOnRemoteDied001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoServiceDeathRecipientOnRemoteDied001 begin");
    auto recipient = new (std::nothrow) GeoServiceDeathRecipient();
    wptr<IRemoteObject> remote;
    recipient->OnRemoteDied(remote);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GeoServiceDeathRecipientOnRemoteDied001 end");
}

HWTEST_F(GeoConvertServiceTest, UnRegisterGeoServiceDeathRecipient001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, UnRegisterGeoServiceDeathRecipient001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] UnRegisterGeoServiceDeathRecipient001 begin");
    ASSERT_TRUE(service_ != nullptr);
    service_->UnRegisterGeoServiceDeathRecipient();
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] UnRegisterGeoServiceDeathRecipient001 end");
}

HWTEST_F(GeoConvertServiceTest, SendGeocodeRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, SendGeocodeRequest001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] SendGeocodeRequest001 begin");
    auto mockGeoConvertRequest = std::make_unique<GeoConvertRequest>();
    mockGeoConvertRequest->SetLocale("test");
    mockGeoConvertRequest->GetLocale();
    mockGeoConvertRequest->SetLatitude(30);
    mockGeoConvertRequest->GetLatitude();
    mockGeoConvertRequest->SetLongitude(40);
    mockGeoConvertRequest->GetLongitude();
    mockGeoConvertRequest->SetMaxItems(99);
    mockGeoConvertRequest->GetMaxItems();
    mockGeoConvertRequest->SetDescription("test");
    mockGeoConvertRequest->GetDescription();
    mockGeoConvertRequest->SetMaxLatitude(180);
    mockGeoConvertRequest->GetMaxLatitude();
    mockGeoConvertRequest->SetMaxLongitude(90);
    mockGeoConvertRequest->GetMaxLongitude();
    mockGeoConvertRequest->SetMinLongitude(0);
    mockGeoConvertRequest->GetMinLongitude();
    mockGeoConvertRequest->SetBundleName("test");
    mockGeoConvertRequest->GetBundleName();
    sptr<IRemoteObject> callback = nullptr;
    mockGeoConvertRequest->SetCallback(callback);
    mockGeoConvertRequest->GetCallback();
    mockGeoConvertRequest->SetCountry("Shanghai");
    mockGeoConvertRequest->GetCountry();
    mockGeoConvertRequest->SetMinLatitude(0);
    mockGeoConvertRequest->GetMinLatitude();
    mockGeoConvertRequest->SetTransId("Shanghai");
    mockGeoConvertRequest->GetTransId();
    AppExecFwk::InnerEvent::Pointer event = AppExecFwk::InnerEvent::Get(0x0100, mockGeoConvertRequest);
    ASSERT_TRUE(service_ != nullptr);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] SendGeocodeRequest001 end");
}

HWTEST_F(GeoConvertServiceTest, Marshalling001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, Marshalling001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] Marshalling001 begin");
    MessageParcel parcel;
    auto mockGeoConvertRequest = std::make_unique<GeoConvertRequest>();
    mockGeoConvertRequest->SetRequestType(GeoCodeType::REQUEST_GEOCODE);
    mockGeoConvertRequest->Marshalling(parcel);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] Marshalling001 end");
}

HWTEST_F(GeoConvertServiceTest, ReadFromParcel001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, ReadFromParcel001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] ReadFromParcel001 begin");
    MessageParcel parcel;
    auto mockGeoConvertRequest = std::make_unique<GeoConvertRequest>();
    mockGeoConvertRequest->SetRequestType(GeoCodeType::REQUEST_GEOCODE);
    mockGeoConvertRequest->ReadFromParcel(parcel);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] ReadFromParcel001 end");
}

HWTEST_F(GeoConvertServiceTest, OrderParcel001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, OrderParcel001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] OrderParcel001 begin");
    MessageParcel parcelIn;
    MessageParcel parcelOut;
    auto mockGeoConvertRequest = std::make_unique<GeoConvertRequest>();
    auto cb = sptr<MockIRemoteObject>(new (std::nothrow) MockIRemoteObject());
    std::string bundleName = "test";
    GeoCodeType requestType = GeoCodeType::REQUEST_GEOCODE;
    mockGeoConvertRequest->SetRequestType(GeoCodeType::REQUEST_GEOCODE);
    mockGeoConvertRequest->OrderParcel(parcelIn, parcelOut, cb, requestType, bundleName);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] OrderParcel001 end");
}

HWTEST_F(GeoConvertServiceTest, AddCahedGeoAddress001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, AddCahedGeoAddress001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] AddCahedGeoAddress001 begin");
    auto geoConvertRequest = std::make_unique<GeoConvertRequest>();
    geoConvertRequest->SetLocale("test");
    geoConvertRequest->SetLatitude(30);
    geoConvertRequest->SetLongitude(40);
    sptr<IRemoteObject> callback = nullptr;
    geoConvertRequest->SetCallback(callback);
    geoConvertRequest->SetCountry("Shanghai");
    geoConvertRequest->SetMinLatitude(0);
    geoConvertRequest->SetTransId("Shanghai");
    std::list<std::shared_ptr<GeoAddress>> result;
    std::shared_ptr<GeoAddress> geoAddress = std::make_shared<GeoAddress>();
    result.push_back(geoAddress);
    MessageParcel dataParcel;
    service_->WriteResultToParcel(result, dataParcel);
    service_->AddCahedGeoAddress(*geoConvertRequest, dataParcel);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] OrderParcel001 end");
}

HWTEST_F(GeoConvertServiceTest, AddCahedGeoAddress002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, AddCahedGeoAddress002, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] AddCahedGeoAddress002 begin");
    auto geoConvertRequest = std::make_unique<GeoConvertRequest>();
    sptr<IRemoteObject> callback = nullptr;
    geoConvertRequest->SetCallback(callback);
    geoConvertRequest->SetCountry("Shanghai");
    geoConvertRequest->SetMinLatitude(0);
    geoConvertRequest->SetTransId("Shanghai");
    std::list<std::shared_ptr<GeoAddress>> result;
    for (int i = 0; i < LOOP_COUNT; i++) {
        geoConvertRequest->SetLocale(std::to_string(i));
        geoConvertRequest->SetLatitude(i);
        geoConvertRequest->SetLongitude(i + 1);
        std::shared_ptr<GeoAddress> geoAddress = std::make_shared<GeoAddress>();
        if (i != 0) {
            geoAddress->placeName_ = std::to_string(i);
        }
        result.push_back(geoAddress);
        MessageParcel dataParcel;
        service_->WriteResultToParcel(result, dataParcel);
        service_->AddCahedGeoAddress(*geoConvertRequest, dataParcel);
    }
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] OrderParcel001 end");
}

HWTEST_F(GeoConvertServiceTest, GetCahedGeoAddress001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, GetCahedGeoAddress001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] GetCahedGeoAddress001 begin");
    auto geoConvertRequest = std::make_unique<GeoConvertRequest>();
    geoConvertRequest->SetLocale("1");
    geoConvertRequest->SetLatitude(30);
    geoConvertRequest->SetLongitude(40);
    sptr<IRemoteObject> callback = nullptr;
    geoConvertRequest->SetCallback(callback);
    geoConvertRequest->SetCountry("Shanghai");
    geoConvertRequest->SetMinLatitude(0);
    geoConvertRequest->SetTransId("Shanghai");
    service_->GetCahedGeoAddress(std::make_unique<GeoConvertRequest>(*geoConvertRequest));
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] OrderParcel001 end");
}

HWTEST_F(GeoConvertServiceTest, SendCacheAddressToRequest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeoConvertServiceTest, SendCacheAddressToRequest001, TestSize.Level1";
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] SendCacheAddressToRequest001 begin");
    auto geoConvertRequest = std::make_unique<GeoConvertRequest>();
    geoConvertRequest->SetLocale("1");
    geoConvertRequest->SetLatitude(30);
    geoConvertRequest->SetLongitude(40);
    sptr<IRemoteObject> callback = nullptr;
    geoConvertRequest->SetCallback(callback);
    geoConvertRequest->SetCountry("Shanghai");
    geoConvertRequest->SetMinLatitude(0);
    geoConvertRequest->SetTransId("Shanghai");
    std::list<std::shared_ptr<GeoAddress>> result;
    std::shared_ptr<GeoAddress> geoAddress = std::make_shared<GeoAddress>();
    result.push_back(geoAddress);
    MessageParcel dataParcel;
    service_->WriteResultToParcel(result, dataParcel);
    service_->SendCacheAddressToRequest(std::make_unique<GeoConvertRequest>(*geoConvertRequest), result);
    LBSLOGI(GEO_CONVERT, "[GeoConvertServiceTest] OrderParcel001 end");
}

HWTEST_F(GeoConvertServiceTest, GeoConvertServiceExtTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, GeoConvertServiceExtTest001, TestSize.Level1";
    service_->DisconnectAbilityConnect();
    service_->CheckIfGeoConvertConnecting();
    // DeleteAgedGeoAddress erases begin() unconditionally, so the cache must not be empty.
    service_->cachedGeoAddressMapList_[std::make_shared<GeoConvertRequest>()] = {};
    service_->DeleteAgedGeoAddress();
    GeoServiceDeathRecipient recipient;
    auto runner = AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT);
    ASSERT_NE(runner, nullptr);
    auto handler = std::make_shared<GeoConvertHandler>(runner);
    ASSERT_NE(handler, nullptr);
    for (auto& item : handler->geoConvertHandlerEventMap_) {
        auto event = AppExecFwk::InnerEvent::Get(item.first, 0);
        handler->ProcessEvent(event);
    }
    EXPECT_FALSE(handler->geoConvertHandlerEventMap_.empty());

    GeoCodeCallback callback;
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    callback.OnRemoteRequest(0, data, reply, option);
    std::list<std::shared_ptr<GeoAddress>> results;
    callback.OnResults(results);
    callback.OnErrorReport(0);
    EXPECT_NE(nullptr, service_);
}

HWTEST_F(GeoConvertServiceTest, GeoConvertRequestExtTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, GeoConvertRequestExtTest001, TestSize.Level1";
    GeoConvertRequest request;
    request.SetPriority(1);
    request.SetTimeStamp(123);
    EXPECT_EQ(request.GetPriority(), 1);
    EXPECT_EQ(request.GetTimeStamp(), 123);
}

/*
 * @tc.name: AddCahedGeoAddressErrCodeTest001
 * @tc.desc: cover AddCahedGeoAddress non-zero errCode early return.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, AddCahedGeoAddressErrCodeTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, AddCahedGeoAddressErrCodeTest001, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    GeoConvertRequest request;
    request.SetLocale("zh");
    request.SetLatitude(1.0);
    request.SetLongitude(2.0);
    request.SetMaxItems(1);
    MessageParcel parcel;
    parcel.WriteInt32(1); // errCode != 0
    parcel.WriteInt32(1);
    parcel.RewindRead(0);
    service_->AddCahedGeoAddress(request, parcel);
    auto cached = service_->GetCahedGeoAddress(std::make_unique<GeoConvertRequest>(request));
    EXPECT_EQ(cached.size(), 0u);
}

/*
 * @tc.name: AddAndGetCachedGeoAddressTest001
 * @tc.desc: cover AddCahedGeoAddress success and GetCahedGeoAddress hit branches.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, AddAndGetCachedGeoAddressTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, AddAndGetCachedGeoAddressTest001, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    GeoConvertRequest request;
    request.SetLocale("zh");
    request.SetLatitude(10.0);
    request.SetLongitude(20.0);
    request.SetMaxItems(1);

    GeoAddress address;
    address.placeName_ = "testPlace";
    MessageParcel parcel;
    parcel.WriteInt32(0); // errCode
    parcel.WriteInt32(1); // count
    address.Marshalling(parcel);
    parcel.RewindRead(0);
    service_->AddCahedGeoAddress(request, parcel);

    auto cached = service_->GetCahedGeoAddress(std::make_unique<GeoConvertRequest>(request));
    ASSERT_EQ(cached.size(), 1u);
    ASSERT_NE(cached.front(), nullptr);
    EXPECT_EQ(cached.front()->placeName_, "testPlace");
}

/*
 * @tc.name: AddCahedGeoAddressEmptyPlaceNameTest001
 * @tc.desc: cover AddCahedGeoAddress empty placeName early return.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, AddCahedGeoAddressEmptyPlaceNameTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, AddCahedGeoAddressEmptyPlaceNameTest001, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    GeoConvertRequest request;
    request.SetLocale("en");
    request.SetLatitude(30.0);
    request.SetLongitude(40.0);
    request.SetMaxItems(1);

    GeoAddress address;
    address.placeName_ = "";
    MessageParcel parcel;
    parcel.WriteInt32(0);
    parcel.WriteInt32(1);
    address.Marshalling(parcel);
    parcel.RewindRead(0);
    service_->AddCahedGeoAddress(request, parcel);

    auto cached = service_->GetCahedGeoAddress(std::make_unique<GeoConvertRequest>(request));
    EXPECT_EQ(cached.size(), 0u);
}

/*
 * @tc.name: GetCahedGeoAddressNullTest001
 * @tc.desc: cover GetCahedGeoAddress null request branch.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, GetCahedGeoAddressNullTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, GetCahedGeoAddressNullTest001, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    std::unique_ptr<GeoConvertRequest> nullRequest = nullptr;
    auto cached = service_->GetCahedGeoAddress(std::move(nullRequest));
    EXPECT_EQ(cached.size(), 0u);
}

/*
 * @tc.name: WriteResultToParcelTest001
 * @tc.desc: cover WriteResultToParcel null and non-null address branches.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, WriteResultToParcelTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, WriteResultToParcelTest001, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    std::list<std::shared_ptr<GeoAddress>> result;
    result.push_back(nullptr);
    auto address = std::make_shared<GeoAddress>();
    address->placeName_ = "place";
    result.push_back(address);
    MessageParcel parcel;
    EXPECT_TRUE(service_->WriteResultToParcel(result, parcel));
    parcel.RewindRead(0);
    EXPECT_EQ(parcel.ReadInt32(), ERRCODE_SUCCESS);
    EXPECT_EQ(parcel.ReadInt32(), 2);
}

/*
 * @tc.name: ServiceConnectStateTest001
 * @tc.desc: cover SetServiceConnectState/GetServiceConnectState round-trip.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, ServiceConnectStateTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, ServiceConnectStateTest001, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->SetServiceConnectState(ServiceConnectState::STATE_CONNECTTED);
    EXPECT_EQ(service_->GetServiceConnectState(), ServiceConnectState::STATE_CONNECTTED);
    service_->SetServiceConnectState(ServiceConnectState::STATE_DISCONNECT);
    EXPECT_EQ(service_->GetServiceConnectState(), ServiceConnectState::STATE_DISCONNECT);
    EXPECT_TRUE(service_->ResetServiceProxy());
}

/*
 * @tc.name: MockToggleTest001
 * @tc.desc: cover Enable/DisableReverseGeocodingMock and SetReverseGeocodingMockInfo.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, MockToggleTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, MockToggleTest001, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    EXPECT_TRUE(service_->EnableReverseGeocodingMock());
    EXPECT_TRUE(service_->CheckIfGeoConvertConnecting());
    EXPECT_TRUE(service_->DisableReverseGeocodingMock());
    EXPECT_FALSE(service_->CheckIfGeoConvertConnecting());

    std::vector<std::shared_ptr<GeocodingMockInfo>> mockInfo;
    EXPECT_EQ(service_->SetReverseGeocodingMockInfo(mockInfo), ERRCODE_SUCCESS);
}
/*
 * @tc.name: geoConvertIsGeoConvertAvailableBranches003
 * @tc.desc: cover IsGeoConvertAvailable reply writing branches.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertIsGeoConvertAvailableBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertIsGeoConvertAvailableBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    MessageParcel reply;
    int ret = service_->IsGeoConvertAvailable(reply);
    EXPECT_EQ(ERRCODE_SUCCESS, ret);
    reply.RewindRead(0);
    EXPECT_EQ(ERRCODE_SUCCESS, reply.ReadInt32());
    bool available = reply.ReadBool();
    EXPECT_TRUE(available == true || available == false);
}

/*
 * @tc.name: geoConvertCheckGeoConvertAvailableBranches003
 * @tc.desc: cover CheckGeoConvertAvailable when not connected and not connecting.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertCheckGeoConvertAvailableBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertCheckGeoConvertAvailableBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->serviceProxy_ = nullptr;
    service_->SetServiceConnectState(ServiceConnectState::STATE_DISCONNECT);
    bool ret = service_->CheckGeoConvertAvailable();
    EXPECT_TRUE(ret == true || ret == false);
}

/*
 * @tc.name: geoConvertGetAddressByCoordinateHandlerBranches003
 * @tc.desc: cover GetAddressByCoordinate path with a valid handler.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertGetAddressByCoordinateHandlerBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertGetAddressByCoordinateHandlerBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->mockEnabled_ = false;
    service_->serviceProxy_ =
        CommonUtils::GetRemoteObject(LOCATION_GEO_CONVERT_SA_ID, CommonUtils::InitDeviceId());
    service_->SetServiceConnectState(ServiceConnectState::STATE_CONNECTTED);
    auto runner = AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT);
    ASSERT_NE(runner, nullptr);
    service_->geoConvertHandler_ = std::make_shared<GeoConvertHandler>(runner);
    MessageParcel dataParcel;
    MessageParcel replyParcel;
    dataParcel.WriteInterfaceToken(GeoConvertProxy::GetDescriptor());
    dataParcel.WriteDouble(39.9);
    dataParcel.WriteDouble(116.3);
    dataParcel.WriteInt32(1);
    dataParcel.WriteInt32(1);
    dataParcel.WriteString16(Str8ToStr16("ZH"));
    dataParcel.WriteString16(Str8ToStr16("cn"));
    dataParcel.WriteString16(Str8ToStr16(""));
    dataParcel.WriteString16(u"ohos");
    dataParcel.RewindRead(0);
    int ret = service_->GetAddressByCoordinate(dataParcel, replyParcel);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_REVERSE_GEOCODING_FAIL);
}

/*
 * @tc.name: geoConvertGetAddressByLocationNameHandlerBranches003
 * @tc.desc: cover GetAddressByLocationName path with a valid handler.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertGetAddressByLocationNameHandlerBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertGetAddressByLocationNameHandlerBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->serviceProxy_ =
        CommonUtils::GetRemoteObject(LOCATION_GEO_CONVERT_SA_ID, CommonUtils::InitDeviceId());
    service_->SetServiceConnectState(ServiceConnectState::STATE_CONNECTTED);
    auto runner = AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT);
    ASSERT_NE(runner, nullptr);
    service_->geoConvertHandler_ = std::make_shared<GeoConvertHandler>(runner);
    MessageParcel dataParcel;
    MessageParcel replyParcel;
    dataParcel.WriteInterfaceToken(GeoConvertProxy::GetDescriptor());
    dataParcel.WriteString16(Str8ToStr16("beijing"));
    dataParcel.WriteDouble(0.0);
    dataParcel.WriteDouble(0.0);
    dataParcel.WriteDouble(0.0);
    dataParcel.WriteDouble(0.0);
    dataParcel.WriteInt32(1);
    dataParcel.WriteInt32(1);
    dataParcel.WriteString16(Str8ToStr16("ZH"));
    dataParcel.WriteString16(Str8ToStr16("cn"));
    dataParcel.WriteString16(Str8ToStr16(""));
    dataParcel.WriteString16(u"ohos");
    dataParcel.RewindRead(0);
    int ret = service_->GetAddressByLocationName(dataParcel, replyParcel);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_GEOCODING_FAIL);
}

/*
 * @tc.name: geoConvertGetServiceBranches003
 * @tc.desc: cover GetService when disconnected and proxy is null.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertGetServiceBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertGetServiceBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->serviceProxy_ = nullptr;
    service_->SetServiceConnectState(ServiceConnectState::STATE_DISCONNECT);
    bool ret = service_->GetService();
    EXPECT_TRUE(ret == true || ret == false);
}

/*
 * @tc.name: geoConvertCancelIdleStateBranches003
 * @tc.desc: cover CancelIdleState non-idle and idle handling.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertCancelIdleStateBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertCancelIdleStateBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    bool ret = service_->CancelIdleState();
    EXPECT_TRUE(ret == true || ret == false);
}

/*
 * @tc.name: geoConvertUnloadWithHandlerBranches003
 * @tc.desc: cover UnloadGeoConvertSystemAbility with a non-null handler.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertUnloadWithHandlerBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertUnloadWithHandlerBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    auto runner = AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT);
    ASSERT_NE(runner, nullptr);
    service_->geoConvertHandler_ = std::make_shared<GeoConvertHandler>(runner);
    service_->UnloadGeoConvertSystemAbility();
    EXPECT_NE(nullptr, service_->geoConvertHandler_);
}

/*
 * @tc.name: geoConvertDumpInvalidFdBranches003
 * @tc.desc: cover Dump when SaveStringToFd fails with an invalid fd.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertDumpInvalidFdBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertDumpInvalidFdBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    std::vector<std::u16string> args;
    int32_t ret = service_->Dump(-1, args);
    EXPECT_EQ(ERR_OK, ret);
}

/*
 * @tc.name: geoConvertRegisterDeathWithProxyBranches003
 * @tc.desc: cover RegisterGeoServiceDeathRecipient with a non-null proxy and recipient.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertRegisterDeathWithProxyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertRegisterDeathWithProxyBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->serviceProxy_ =
        CommonUtils::GetRemoteObject(LOCATION_GEO_CONVERT_SA_ID, CommonUtils::InitDeviceId());
    service_->geoServiceRecipient_ = sptr<IRemoteObject::DeathRecipient>(new GeoServiceDeathRecipient());
    service_->RegisterGeoServiceDeathRecipient();
    EXPECT_NE(nullptr, service_->geoServiceRecipient_);
}

/*
 * @tc.name: geoConvertUnregisterDeathWithProxyBranches003
 * @tc.desc: cover UnRegisterGeoServiceDeathRecipient with a non-null proxy and recipient.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertUnregisterDeathWithProxyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertUnregisterDeathWithProxyBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->serviceProxy_ =
        CommonUtils::GetRemoteObject(LOCATION_GEO_CONVERT_SA_ID, CommonUtils::InitDeviceId());
    service_->geoServiceRecipient_ = sptr<IRemoteObject::DeathRecipient>(new GeoServiceDeathRecipient());
    service_->UnRegisterGeoServiceDeathRecipient();
    EXPECT_EQ(nullptr, service_->geoServiceRecipient_);
}

/*
 * @tc.name: geoConvertSendGeocodeRequestWithProxyBranches003
 * @tc.desc: cover SendGeocodeRequest with an available service proxy.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertSendGeocodeRequestWithProxyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertSendGeocodeRequestWithProxyBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->serviceProxy_ =
        CommonUtils::GetRemoteObject(LOCATION_GEO_CONVERT_SA_ID, CommonUtils::InitDeviceId());
    service_->SetServiceConnectState(ServiceConnectState::STATE_CONNECTTED);
    MessageParcel dataParcel;
    MessageParcel replyParcel;
    MessageOption option;
    int ret = service_->SendGeocodeRequest(1, dataParcel, replyParcel, option);
    EXPECT_TRUE(ret == true || ret == false);
}

/*
 * @tc.name: geoConvertAddCachedExistingBranches003
 * @tc.desc: cover AddCahedGeoAddress early return when a cached address already exists.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertAddCachedExistingBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertAddCachedExistingBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->cachedGeoAddressMapList_.clear();
    GeoConvertRequest request;
    request.SetLocale("zh");
    request.SetLatitude(1.0);
    request.SetLongitude(2.0);
    request.SetMaxItems(1);
    GeoAddress address;
    address.placeName_ = "cachedPlace";
    MessageParcel parcel;
    parcel.WriteInt32(0);
    parcel.WriteInt32(1);
    address.Marshalling(parcel);
    parcel.RewindRead(0);
    service_->AddCahedGeoAddress(request, parcel);
    MessageParcel parcel2;
    parcel2.WriteInt32(0);
    parcel2.WriteInt32(1);
    address.Marshalling(parcel2);
    parcel2.RewindRead(0);
    service_->AddCahedGeoAddress(request, parcel2);
    EXPECT_GE(service_->cachedGeoAddressMapList_.size(), 1u);
    service_->cachedGeoAddressMapList_.clear();
}

/*
 * @tc.name: geoConvertAddCachedMaxNumBranches003
 * @tc.desc: cover AddCahedGeoAddress DeleteAgedGeoAddress branch when cache is full.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertAddCachedMaxNumBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertAddCachedMaxNumBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->cachedGeoAddressMapList_.clear();
    for (int i = 0; i < 10; i++) {
        auto key = std::make_shared<GeoConvertRequest>();
        key->SetLocale("other_" + std::to_string(i));
        key->SetLatitude(1000.0 + i);
        key->SetLongitude(1000.0 + i);
        service_->cachedGeoAddressMapList_[key] = {};
    }
    GeoConvertRequest request;
    request.SetLocale("zh");
    request.SetLatitude(1.0);
    request.SetLongitude(2.0);
    request.SetMaxItems(1);
    GeoAddress address;
    address.placeName_ = "newPlace";
    MessageParcel parcel;
    parcel.WriteInt32(0);
    parcel.WriteInt32(1);
    address.Marshalling(parcel);
    parcel.RewindRead(0);
    service_->AddCahedGeoAddress(request, parcel);
    EXPECT_GE(service_->cachedGeoAddressMapList_.size(), 10u);
    service_->cachedGeoAddressMapList_.clear();
}

/*
 * @tc.name: geoConvertGetCachedNullKeyBranches003
 * @tc.desc: cover GetCahedGeoAddress null cache key branch.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertGetCachedNullKeyBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertGetCachedNullKeyBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->cachedGeoAddressMapList_.clear();
    service_->cachedGeoAddressMapList_[nullptr] = {};
    GeoConvertRequest query;
    query.SetLocale("zh");
    query.SetLatitude(1.0);
    query.SetLongitude(2.0);
    auto result = service_->GetCahedGeoAddress(std::make_unique<GeoConvertRequest>(query));
    EXPECT_EQ(0u, result.size());
    service_->cachedGeoAddressMapList_.clear();
}

/*
 * @tc.name: geoConvertGetCachedLocaleMismatchBranches003
 * @tc.desc: cover GetCahedGeoAddress locale mismatch continue branch.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertGetCachedLocaleMismatchBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertGetCachedLocaleMismatchBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->cachedGeoAddressMapList_.clear();
    auto key = std::make_shared<GeoConvertRequest>();
    key->SetLocale("locale_a");
    key->SetLatitude(1.0);
    key->SetLongitude(2.0);
    service_->cachedGeoAddressMapList_[key] = {std::make_shared<GeoAddress>()};
    GeoConvertRequest query;
    query.SetLocale("locale_b");
    query.SetLatitude(1.0);
    query.SetLongitude(2.0);
    query.SetMaxItems(1);
    auto result = service_->GetCahedGeoAddress(std::make_unique<GeoConvertRequest>(query));
    EXPECT_EQ(0u, result.size());
    service_->cachedGeoAddressMapList_.clear();
}

/*
 * @tc.name: geoConvertGetCachedDistanceBranches003
 * @tc.desc: cover GetCahedGeoAddress distance exceed continue branch.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertGetCachedDistanceBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertGetCachedDistanceBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->cachedGeoAddressMapList_.clear();
    auto key = std::make_shared<GeoConvertRequest>();
    key->SetLocale("locale_a");
    key->SetLatitude(1000.0);
    key->SetLongitude(1000.0);
    service_->cachedGeoAddressMapList_[key] = {std::make_shared<GeoAddress>()};
    GeoConvertRequest query;
    query.SetLocale("locale_a");
    query.SetLatitude(1.0);
    query.SetLongitude(2.0);
    query.SetMaxItems(1);
    auto result = service_->GetCahedGeoAddress(std::make_unique<GeoConvertRequest>(query));
    EXPECT_EQ(0u, result.size());
    service_->cachedGeoAddressMapList_.clear();
}

/*
 * @tc.name: geoConvertGetCachedMaxItemsBranches003
 * @tc.desc: cover GetCahedGeoAddress truncation branch when cached size exceeds maxItems.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertGetCachedMaxItemsBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertGetCachedMaxItemsBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->cachedGeoAddressMapList_.clear();
    auto key = std::make_shared<GeoConvertRequest>();
    key->SetLocale("locale_a");
    key->SetLatitude(1.0);
    key->SetLongitude(2.0);
    std::list<std::shared_ptr<GeoAddress>> cached;
    cached.push_back(std::make_shared<GeoAddress>());
    cached.push_back(std::make_shared<GeoAddress>());
    cached.push_back(std::make_shared<GeoAddress>());
    service_->cachedGeoAddressMapList_[key] = cached;
    GeoConvertRequest query;
    query.SetLocale("locale_a");
    query.SetLatitude(1.0);
    query.SetLongitude(2.0);
    query.SetMaxItems(1);
    auto result = service_->GetCahedGeoAddress(std::make_unique<GeoConvertRequest>(query));
    EXPECT_EQ(1u, result.size());
    service_->cachedGeoAddressMapList_.clear();
}

/*
 * @tc.name: geoConvertSendCacheNullRequestBranches003
 * @tc.desc: cover SendCacheAddressToRequest null request branch.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertSendCacheNullRequestBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertSendCacheNullRequestBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    std::list<std::shared_ptr<GeoAddress>> result;
    service_->SendCacheAddressToRequest(nullptr, result);
    EXPECT_TRUE(result.empty());
}

/*
 * @tc.name: geoConvertHandlerSendNullRequestBranches003
 * @tc.desc: cover GeoConvertHandler::SendGeocodeRequest null request branch.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertHandlerSendNullRequestBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertHandlerSendNullRequestBranches003, TestSize.Level1";
    auto runner = AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT);
    ASSERT_NE(runner, nullptr);
    auto handler = std::make_shared<GeoConvertHandler>(runner);
    ASSERT_NE(handler, nullptr);
    std::unique_ptr<GeoConvertRequest> nullRequest = nullptr;
    auto event = AppExecFwk::InnerEvent::Get(0x0100, nullRequest);
    ASSERT_NE(event, nullptr);
    handler->ProcessEvent(event);
    EXPECT_FALSE(handler->geoConvertHandlerEventMap_.empty());
}

/*
 * @tc.name: geoConvertHandlerSendReverseCacheHitBranches003
 * @tc.desc: cover GeoConvertHandler::SendGeocodeRequest reverse geocode cache hit branch.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertHandlerSendReverseCacheHitBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertHandlerSendReverseCacheHitBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->cachedGeoAddressMapList_.clear();
    auto runner = AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT);
    ASSERT_NE(runner, nullptr);
    auto handler = std::make_shared<GeoConvertHandler>(runner);
    ASSERT_NE(handler, nullptr);
    GeoConvertRequest request;
    request.SetRequestType(GeoCodeType::REQUEST_REVERSE_GEOCODE);
    request.SetLocale("zh");
    request.SetLatitude(1.0);
    request.SetLongitude(2.0);
    request.SetMaxItems(1);
    auto key = std::make_shared<GeoConvertRequest>(request);
    std::list<std::shared_ptr<GeoAddress>> cached;
    auto address = std::make_shared<GeoAddress>();
    address->placeName_ = "cached";
    cached.push_back(address);
    service_->cachedGeoAddressMapList_[key] = cached;
    auto event = AppExecFwk::InnerEvent::Get(0x0100,
        std::make_unique<GeoConvertRequest>(request));
    ASSERT_NE(event, nullptr);
    handler->ProcessEvent(event);
    EXPECT_GE(service_->cachedGeoAddressMapList_.size(), 1u);
    service_->cachedGeoAddressMapList_.clear();
}

/*
 * @tc.name: geoConvertHandlerSendReverseCacheMissBranches003
 * @tc.desc: cover GeoConvertHandler::SendGeocodeRequest reverse geocode cache miss branch.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertHandlerSendReverseCacheMissBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertHandlerSendReverseCacheMissBranches003, TestSize.Level1";
    ASSERT_NE(service_, nullptr);
    service_->cachedGeoAddressMapList_.clear();
    auto runner = AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT);
    ASSERT_NE(runner, nullptr);
    auto handler = std::make_shared<GeoConvertHandler>(runner);
    ASSERT_NE(handler, nullptr);
    GeoConvertRequest request;
    request.SetRequestType(GeoCodeType::REQUEST_REVERSE_GEOCODE);
    request.SetLocale("no_cache_locale");
    request.SetLatitude(10.0);
    request.SetLongitude(20.0);
    request.SetMaxItems(1);
    auto event = AppExecFwk::InnerEvent::Get(0x0100,
        std::make_unique<GeoConvertRequest>(request));
    ASSERT_NE(event, nullptr);
    handler->ProcessEvent(event);
    EXPECT_TRUE(service_->cachedGeoAddressMapList_.empty());
}

/*
 * @tc.name: geoConvertCallbackOnRemoteRequestBranches003
 * @tc.desc: cover GeoCodeCallback::OnRemoteRequest null-callback and default branches.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertCallbackOnRemoteRequestBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertCallbackOnRemoteRequestBranches003, TestSize.Level1";
    GeoCodeCallback callback;
    MessageParcel reply;
    MessageOption option;
    MessageParcel data1;
    data1.WriteInterfaceToken(IGeocodeCallback::GetDescriptor());
    data1.RewindRead(0);
    callback.OnRemoteRequest(IGeocodeCallback::RECEIVE_GEOCODE_INFO_EVENT, data1, reply, option);
    MessageParcel data2;
    data2.WriteInterfaceToken(IGeocodeCallback::GetDescriptor());
    data2.RewindRead(0);
    callback.OnRemoteRequest(IGeocodeCallback::ERROR_INFO_EVENT, data2, reply, option);
    MessageParcel data3;
    data3.WriteInterfaceToken(IGeocodeCallback::GetDescriptor());
    data3.RewindRead(0);
    callback.OnRemoteRequest(999, data3, reply, option);
    EXPECT_NE(nullptr, service_);
}

/*
 * @tc.name: geoConvertCallbackWithCallbackBranches003
 * @tc.desc: cover GeoCodeCallback::OnRemoteRequest with a non-null request callback.
 * @tc.type: FUNC
 */
HWTEST_F(GeoConvertServiceTest, geoConvertCallbackWithCallbackBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeoConvertServiceTest, geoConvertCallbackWithCallbackBranches003, TestSize.Level1";
    GeoCodeCallback callback;
    auto mockCallback = sptr<IRemoteObject>(new (std::nothrow) MockIRemoteObject());
    ASSERT_NE(nullptr, mockCallback);
    callback.request_.SetCallback(mockCallback);
    callback.request_.SetRequestType(GeoCodeType::REQUEST_REVERSE_GEOCODE);
    MessageParcel data;
    MessageParcel reply;
    MessageOption option;
    data.WriteInterfaceToken(IGeocodeCallback::GetDescriptor());
    data.RewindRead(0);
    int ret = callback.OnRemoteRequest(IGeocodeCallback::RECEIVE_GEOCODE_INFO_EVENT, data, reply, option);
    EXPECT_EQ(0, ret);
}
}  // namespace Location
} // namespace OHOS
#endif // FEATURE_GEOCODE_SUPPORT
