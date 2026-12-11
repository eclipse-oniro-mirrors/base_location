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
#include "gnss_floor_callback_test.h"

#include <chrono>
#include <cstdlib>
#include <string>
#include <vector>

#define private public
#include "gnss_event_callback.h"
#undef private
#include "accesstoken_kit.h"
#include "location.h"
#include "nativetoken_kit.h"
#include "parameters.h"
#include "permission_manager.h"
#include "token_setproc.h"

using namespace testing;
using namespace testing::ext;

namespace OHOS {
namespace Location {
namespace {
constexpr const char* SYSPARAM_DEVICE_TYPE = "const.product.devicetype";
constexpr int64_t FLOOR_EXPIRED_OFFSET_MS = 2000;

#define NOT_CAR_ENV (!GnssFloorCallbackTest::IsCarEnv())

sptr<GnssEventCallback> CreateCallback()
{
    return new (std::nothrow) GnssEventCallback();
}

std::vector<std::string> AttachFloor(GnssEventCallback *callback, const std::string &sentence)
{
    auto location = std::make_shared<Location>();
    callback->floorData_ = sentence;
    callback->AddFloorInfoToLocation(location);
    return location->GetAdditions();
}
} // namespace

bool GnssFloorCallbackTest::IsCarEnv()
{
    return system::GetParameter(SYSPARAM_DEVICE_TYPE, "") == "car";
}

void GnssFloorCallbackTest::SetUp()
{
    MockNativePermission();
}

void GnssFloorCallbackTest::TearDown()
{}

void GnssFloorCallbackTest::MockNativePermission()
{
    const char *perms[] = {
        ACCESS_LOCATION.c_str(), ACCESS_APPROXIMATELY_LOCATION.c_str(),
        ACCESS_BACKGROUND_LOCATION.c_str(), MANAGE_SECURE_SETTINGS.c_str(),
    };
    NativeTokenInfoParams infoInstance = {
        .dcapsNum = 0,
        .permsNum = 4,
        .aclsNum = 0,
        .dcaps = nullptr,
        .perms = perms,
        .acls = nullptr,
        .processName = "GnssFloorCallbackTest",
        .aplStr = "system_basic",
    };
    uint64_t tokenId = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId);
    Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
}

void GnssFloorCallbackTest::ExpireFloorCache(GnssEventCallback *callback)
{
    int64_t nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    callback->lastFloorDataTime_ = nowMs - FLOOR_EXPIRED_OFFSET_MS;
}

HWTEST_F(GnssFloorCallbackTest, ParseFloorDataInfoCacheAndStrip001, TestSize.Level0)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    std::string nmea = "$FloorDataInfo,0,P1,90$GPGGA,131546.00,2252.9,N,11351.9,E,1,0,99,16,M,,M,,*72";
    callback->ParseFloorDataInfo(nmea);
    EXPECT_EQ("$FloorDataInfo,0,P1,90", callback->floorData_);
    EXPECT_EQ(std::string::npos, nmea.find("$FloorDataInfo"));
    EXPECT_EQ(0, nmea.find("$GPGGA"));
}

HWTEST_F(GnssFloorCallbackTest, ParseFloorDataInfoNoFloor002, TestSize.Level1)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    std::string nmea = "$GPGGA,131546.00,2252.9,N,11351.9,E,1,0,99,16,M,,M,,*72";
    callback->ParseFloorDataInfo(nmea);
    EXPECT_TRUE(callback->floorData_.empty());
    EXPECT_EQ(0, nmea.find("$GPGGA"));
}

HWTEST_F(GnssFloorCallbackTest, ParseFloorDataInfoTailSentence003, TestSize.Level1)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    std::string nmea = "$GPGGA,131546.00*72$FloorDataInfo,0,P1,90";
    callback->ParseFloorDataInfo(nmea);
    EXPECT_EQ("$FloorDataInfo,0,P1,90", callback->floorData_);
    EXPECT_EQ(std::string::npos, nmea.find("$FloorDataInfo"));
}

HWTEST_F(GnssFloorCallbackTest, ParseFloorDataInfoTrailingWhitespace004, TestSize.Level1)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    std::string nmea = "$FloorDataInfo,0,P1,90\r\n$GPGGA,131546.00*72";
    callback->ParseFloorDataInfo(nmea);
    EXPECT_EQ("$FloorDataInfo,0,P1,90", callback->floorData_);
}

HWTEST_F(GnssFloorCallbackTest, ParseFloorDataInfoWithPvtchipPrefix005, TestSize.Level1)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    std::string nmea = "$PVTCHIP,1684818946000,1,113.8,22.8,10.5,385,32,26"
        "$FloorDataInfo,0,P1,90$GPGGA,131546.00*72";
    callback->ParseFloorDataInfo(nmea);
    EXPECT_EQ("$FloorDataInfo,0,P1,90", callback->floorData_);
}

HWTEST_F(GnssFloorCallbackTest, ReportNmeaFloorCache001, TestSize.Level1)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<IGnssCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    std::string nmea = "$FloorDataInfo,0,P1,90$GPGGA,131546.00*72";
    callback->ReportNmea(0, nmea, static_cast<int32_t>(nmea.length()));
    auto *impl = static_cast<GnssEventCallback *>(callback.GetRefPtr());
    EXPECT_EQ("$FloorDataInfo,0,P1,90", impl->floorData_);
}

HWTEST_F(GnssFloorCallbackTest, AddFloorInfoV1001, TestSize.Level0)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    auto additions = AttachFloor(callback.GetRefPtr(), "$FloorDataInfo,0,P1,90");
    EXPECT_EQ(size_t(3), additions.size());
    EXPECT_EQ("autoFloor:0", additions[0]);
    EXPECT_EQ("autoFloorInfo:P1", additions[1]);
    EXPECT_EQ("autoFloorAcc:90", additions[2]);
}

HWTEST_F(GnssFloorCallbackTest, AddFloorInfoV2002, TestSize.Level1)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    auto additions = AttachFloor(callback.GetRefPtr(), "$FloorDataInfo,0,G,90,-3:B3|-2:B2|-1:B1|0:G,address,E88");
    EXPECT_EQ(size_t(6), additions.size());
    EXPECT_EQ("autoFloorList:-3:B3|-2:B2|-1:B1|0:G", additions[3]);
    EXPECT_EQ("autoLocationAddress:address", additions[4]);
    EXPECT_EQ("autoBuildingId:E88", additions[5]);
}

HWTEST_F(GnssFloorCallbackTest, AddFloorInfoChineseValue003, TestSize.Level1)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    auto additions = AttachFloor(callback.GetRefPtr(), "$FloorDataInfo,0,G,90,-3:B3|0:G,苏州研究所,E88");
    EXPECT_EQ(size_t(6), additions.size());
    EXPECT_EQ("autoLocationAddress:苏州研究所", additions[4]);
}

HWTEST_F(GnssFloorCallbackTest, AddFloorInfoUnsupportedFieldCount004, TestSize.Level1)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    for (const char *sentence : {
        "$FloorDataInfo,0,P1,90,B2-3F",
        "$FloorDataInfo,0,P1,90,B2-3F,address",
        "$FloorDataInfo,0,P1,90,B2-3F,address,E88,extra",
        "$FloorDataInfo,0,P1",
    }) {
        EXPECT_TRUE(AttachFloor(callback.GetRefPtr(), sentence).empty()) << sentence;
    }
}

HWTEST_F(GnssFloorCallbackTest, AddFloorInfoExpired005, TestSize.Level0)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    callback->floorData_ = "$FloorDataInfo,0,P1,90";
    ExpireFloorCache(callback.GetRefPtr());
    auto additions = AttachFloor(callback.GetRefPtr(), "$FloorDataInfo,0,P1,90");
    EXPECT_TRUE(additions.empty());
}

HWTEST_F(GnssFloorCallbackTest, AddFloorInfoEmptyCache006, TestSize.Level1)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    auto additions = AttachFloor(callback.GetRefPtr(), "");
    EXPECT_TRUE(additions.empty());
}

HWTEST_F(GnssFloorCallbackTest, AddFloorInfoInvalidField007, TestSize.Level1)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    for (const char *sentence : {"$FloorDataInfo,,P1,90", "$FloorDataInfo,0,P1,"}) {
        EXPECT_TRUE(AttachFloor(callback.GetRefPtr(), sentence).empty()) << sentence;
    }
}

HWTEST_F(GnssFloorCallbackTest, AddFloorInfoEmptyFloorinfo008, TestSize.Level1)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    auto additions = AttachFloor(callback.GetRefPtr(), "$FloorDataInfo,0,,90");
    EXPECT_EQ(size_t(3), additions.size());
    EXPECT_EQ("autoFloorInfo:", additions[1]);
}

HWTEST_F(GnssFloorCallbackTest, AddFloorInfoNullLocation009, TestSize.Level1)
{
    if (NOT_CAR_ENV) {
        GTEST_LOG_(INFO) << "skip: floor feature only on car device";
        return;
    }
    sptr<GnssEventCallback> callback = CreateCallback();
    ASSERT_NE(nullptr, callback);
    std::shared_ptr<Location> location = nullptr;
    callback->floorData_ = "$FloorDataInfo,0,P1,90";
    callback->AddFloorInfoToLocation(location);
    SUCCEED();
}
} // namespace Location
} // namespace OHOS
#endif // FEATURE_GNSS_SUPPORT