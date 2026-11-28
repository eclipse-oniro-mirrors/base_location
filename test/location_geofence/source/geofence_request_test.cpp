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

#include "geofence_request_test.h"
#include "location_log.h"

using namespace testing::ext;
namespace OHOS {
namespace Location {
void GeofenceRequestTest::SetUp()
{
}

void GeofenceRequestTest::TearDown()
{
}

HWTEST_F(GeofenceRequestTest, SetGeofenceTransitionEventTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, SetGeofenceTransitionEventTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] SetGeofenceTransitionEventTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    gnssGeofenceRequest->SetGeofenceTransitionEvent(Location::GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER);
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] SetGeofenceTransitionEventTest001 end");
}

HWTEST_F(GeofenceRequestTest, SetGeofenceTransitionEventListTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, SetGeofenceTransitionEventListTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] SetGeofenceTransitionEventListTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    std::vector<Location::GeofenceTransitionEvent> statusList;
    statusList.push_back(Location::GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER);
    gnssGeofenceRequest->SetGeofenceTransitionEventList(statusList);
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] SetGeofenceTransitionEventListTest001 end");
}

HWTEST_F(GeofenceRequestTest, GetUidTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, GetUidTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] GetUidTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    gnssGeofenceRequest->GetUid();
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] GetUidTest001 end");
}

HWTEST_F(GeofenceRequestTest, SetAppAliveStatusTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, SetAppAliveStatusTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] SetAppAliveStatusTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    gnssGeofenceRequest->SetAppAliveStatus(true);
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] SetAppAliveStatusTest001 end");
}

HWTEST_F(GeofenceRequestTest, GetAppAliveStatusTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, GetAppAliveStatusTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] GetAppAliveStatusTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    gnssGeofenceRequest->GetAppAliveStatus();
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] GetAppAliveStatusTest001 end");
}

HWTEST_F(GeofenceRequestTest, GetRequestExpirationTimeStampTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, GetRequestExpirationTimeStampTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] GetRequestExpirationTimeStampTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    gnssGeofenceRequest->GetRequestExpirationTimeStamp();
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] GetRequestExpirationTimeStampTest001 end");
}

HWTEST_F(GeofenceRequestTest, GetTransitionCallbackRecipientTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, GetTransitionCallbackRecipientTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] GetTransitionCallbackRecipientTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    gnssGeofenceRequest->GetTransitionCallbackRecipient();
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] GetTransitionCallbackRecipientTest001 end");
}

HWTEST_F(GeofenceRequestTest, ReadFromParcelTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, ReadFromParcelTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] ReadFromParcelTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    Parcel data;
    gnssGeofenceRequest->ReadFromParcel(data);
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] ReadFromParcelTest001 end");
}

HWTEST_F(GeofenceRequestTest, UnmarshallingSharedTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, UnmarshallingSharedTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] UnmarshallingSharedTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    Parcel data;
    gnssGeofenceRequest->UnmarshallingShared(data);
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] UnmarshallingSharedTest001 end");
}

HWTEST_F(GeofenceRequestTest, UnmarshallingTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, UnmarshallingTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] UnmarshallingTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    Parcel data;
    gnssGeofenceRequest->Unmarshalling(data);
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] UnmarshallingTest001 end");
}

HWTEST_F(GeofenceRequestTest, ToJsonTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, UnmarshallingTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] UnmarshallingTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    nlohmann::json jsonObject;
    gnssGeofenceRequest->ToJson(jsonObject);
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] UnmarshallingTest001 end");
}

HWTEST_F(GeofenceRequestTest, ConvertTransitionEventInfoTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, ConvertTransitionEventInfoTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] ConvertTransitionEventInfoTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequestParam = std::make_shared<Location::GeofenceRequest>();
    nlohmann::json jsonObject;
    jsonObject["transitionStatusList"] = {1, 2, 4};
    gnssGeofenceRequest->ConvertTransitionEventInfo(gnssGeofenceRequestParam, jsonObject);
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] ConvertTransitionEventInfoTest001 end");
}

HWTEST_F(GeofenceRequestTest, ConvertWantAgentInfoTest001, TestSize.Level0)
{
        GTEST_LOG_(INFO)
        << "GeofenceSdkTest, ConvertWantAgentInfoTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_SDK_TEST, "[GeofenceRequestTest] ConvertWantAgentInfoTest001 begin");
    std::shared_ptr<GeofenceRequest> gnssGeofenceRequest = std::make_shared<GeofenceRequest>();
    std::shared_ptr<GeofenceRequest> gnssGeofenceRequestParam = std::make_shared<GeofenceRequest>();
    nlohmann::json wantAgentObject;
    wantAgentObject["appIndex"] = 0;
    nlohmann::json wantObject;
    wantObject["abilityName"] = "MainAbility";
    wantObject["bundleName"] = "bundleName";
    wantObject["uri"] = "122";
    wantAgentObject["wants"] = {wantObject};
    nlohmann::json jsonObject;
    jsonObject["wantAgent"] = wantAgentObject;
    gnssGeofenceRequest->ConvertWantAgentInfo(gnssGeofenceRequestParam, jsonObject);
    LBSLOGI(GEOFENCE_SDK_TEST, "[GeofenceRequestTest] ConvertWantAgentInfoTest001 end");
}

HWTEST_F(GeofenceRequestTest, ConvertGeofenceRequestInfoTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, ConvertGeofenceRequestInfoTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] ConvertGeofenceRequestInfoTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequestParam = std::make_shared<Location::GeofenceRequest>();
    nlohmann::json jsonObject;
    jsonObject["scenario"] = 1;
    jsonObject["loiterTimeMs"] = 1000;
    jsonObject["fenceId"] = 1;
    jsonObject["uid"] = 1001;
    jsonObject["appAliveStatus"] = true;
    jsonObject["fenceExtensionAbilityName"] = "fenceExtensionAbilityName";
    jsonObject["requestExpirationTimeStamp"] = 1000000;
    jsonObject["bundleName"] = "bundleName";
    gnssGeofenceRequest->ConvertGeofenceRequestInfo(gnssGeofenceRequestParam, jsonObject);
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] ConvertGeofenceRequestInfoTest001 end");
}

HWTEST_F(GeofenceRequestTest, FromJsonTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceRequestTest, FromJsonTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] FromJsonTest001 begin");
    std::shared_ptr<Location::GeofenceRequest> gnssGeofenceRequest = std::make_shared<Location::GeofenceRequest>();
    nlohmann::json jsonObject;
    jsonObject["scenario"] = 1;
    jsonObject["loiterTimeMs"] = 1000;
    jsonObject["fenceId"] = 1;
    jsonObject["uid"] = 1001;
    jsonObject["appAliveStatus"] = true;
    jsonObject["fenceExtensionAbilityName"] = "fenceExtensionAbilityName";
    jsonObject["requestExpirationTimeStamp"] = 1000000;
    jsonObject["bundleName"] = "bundleName";
    nlohmann::json fenceJsonObject;
    fenceJsonObject["latitude "] = 30;
    fenceJsonObject["longitude "] = 120;
    fenceJsonObject["radius "] = 1000;
    fenceJsonObject["expiration "] = 1000;
    fenceJsonObject["coordinateSystemType "] = 1;
    jsonObject["geofence"] = fenceJsonObject;

    gnssGeofenceRequest->FromJson(jsonObject);
    LBSLOGI(GEOFENCE_REQUEST_TEST, "[GeofenceRequestTest] FromJsonTest001 end");
}

/*
 * @tc.name: FromJsonInvalidInputTest001
 * @tc.desc: cover FromJson null/non-object input and null geofence branches.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceRequestTest, FromJsonInvalidInputTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceRequestTest, FromJsonInvalidInputTest001, TestSize.Level1";
    std::shared_ptr<Location::GeofenceRequest> request = std::make_shared<Location::GeofenceRequest>();
    nlohmann::json nullJson;
    EXPECT_EQ(request->FromJson(nullJson), nullptr);

    nlohmann::json arrayJson = nlohmann::json::array();
    EXPECT_EQ(request->FromJson(arrayJson), nullptr);

    nlohmann::json geofenceNullJson;
    geofenceNullJson["geofence"] = nullptr;
    auto result = request->FromJson(geofenceNullJson);
    ASSERT_NE(result, nullptr);
    EXPECT_DOUBLE_EQ(result->GetGeofence().latitude, 0.0);
}

/*
 * @tc.name: ConvertGeoFenceInfoViaJsonTest001
 * @tc.desc: cover ConvertGeoFenceInfo valid numeric fields through public FromJson.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceRequestTest, ConvertGeoFenceInfoViaJsonTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceRequestTest, ConvertGeoFenceInfoViaJsonTest001, TestSize.Level1";
    std::shared_ptr<Location::GeofenceRequest> request = std::make_shared<Location::GeofenceRequest>();
    nlohmann::json jsonObject;
    nlohmann::json geofenceObj;
    geofenceObj["latitude"] = 30.5;
    geofenceObj["longitude"] = 120.5;
    geofenceObj["radius"] = 100.0;
    geofenceObj["expiration"] = 3600.0;
    geofenceObj["coordinateSystemType"] = 1;
    jsonObject["geofence"] = geofenceObj;
    auto result = request->FromJson(jsonObject);
    ASSERT_NE(result, nullptr);
    EXPECT_DOUBLE_EQ(result->GetGeofence().latitude, 30.5);
    EXPECT_DOUBLE_EQ(result->GetGeofence().longitude, 120.5);
    EXPECT_DOUBLE_EQ(result->GetGeofence().radius, 100.0);
    EXPECT_DOUBLE_EQ(result->GetGeofence().expiration, 3600.0);
    EXPECT_EQ(result->GetGeofence().coordinateSystemType, Location::CoordinateSystemType::WGS84);
}

/*
 * @tc.name: ConvertGeofenceRequestInfoExtTest001
 * @tc.desc: cover ConvertGeofenceRequestInfoExt pid/tokenId/tokenIdEx/firstTokenId branches.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceRequestTest, ConvertGeofenceRequestInfoExtTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceRequestTest, ConvertGeofenceRequestInfoExtTest001, TestSize.Level1";
    std::shared_ptr<Location::GeofenceRequest> request = std::make_shared<Location::GeofenceRequest>();
    nlohmann::json jsonObject;
    jsonObject["pid"] = 11;
    jsonObject["tokenId"] = 12;
    jsonObject["tokenIdEx"] = 13;
    jsonObject["firstTokenId"] = 14;
    request->ConvertGeofenceRequestInfoExt(request, jsonObject);
    EXPECT_EQ(request->GetPid(), 11);
    EXPECT_EQ(request->GetTokenId(), 12u);
    EXPECT_EQ(request->GetTokenIdEx(), 13u);
    EXPECT_EQ(request->GetFirstTokenId(), 14u);
    EXPECT_TRUE(request->IsTokenIdValid());
}

/*
 * @tc.name: ConvertGeofenceRequestInfoInvalidTypeTest001
 * @tc.desc: cover ConvertGeofenceRequestInfo type-mismatch branches (values ignored).
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceRequestTest, ConvertGeofenceRequestInfoInvalidTypeTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceRequestTest, ConvertGeofenceRequestInfoInvalidTypeTest001, TestSize.Level1";
    std::shared_ptr<Location::GeofenceRequest> request = std::make_shared<Location::GeofenceRequest>();
    nlohmann::json jsonObject;
    jsonObject["scenario"] = "string";
    jsonObject["loiterTimeMs"] = "string";
    jsonObject["fenceId"] = "string";
    jsonObject["uid"] = "string";
    jsonObject["bundleName"] = 123;
    jsonObject["appAliveStatus"] = "string";
    jsonObject["fenceExtensionAbilityName"] = 123;
    jsonObject["requestExpirationTimeStamp"] = "string";
    request->ConvertGeofenceRequestInfo(request, jsonObject);
    EXPECT_EQ(request->GetScenario(), -1);
    EXPECT_EQ(request->GetLoiterTimeMs(), 0);
    EXPECT_EQ(request->GetFenceId(), -1);
    EXPECT_EQ(request->GetUid(), 0);
    EXPECT_EQ(request->GetBundleName(), "");
    EXPECT_EQ(request->GetFenceExtensionAbilityName(), "");
}

/*
 * @tc.name: ConvertTransitionEventInfoInvalidTest001
 * @tc.desc: cover ConvertTransitionEventInfo non-array and non-integer element branches.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceRequestTest, ConvertTransitionEventInfoInvalidTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceRequestTest, ConvertTransitionEventInfoInvalidTest001, TestSize.Level1";
    std::shared_ptr<Location::GeofenceRequest> request = std::make_shared<Location::GeofenceRequest>();
    nlohmann::json notArray;
    notArray["transitionStatusList"] = "string";
    request->ConvertTransitionEventInfo(request, notArray);
    EXPECT_EQ(request->GetGeofenceTransitionEventList().size(), 0u);

    nlohmann::json mixedArray;
    mixedArray["transitionStatusList"] = {1, "invalid", 2};
    request->ConvertTransitionEventInfo(request, mixedArray);
    EXPECT_EQ(request->GetGeofenceTransitionEventList().size(), 2u);
}

/*
 * @tc.name: MarshallingTooManyTransitionsTest001
 * @tc.desc: cover Marshalling branch where transition list exceeds MAX_TRANSITION_SIZE.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceRequestTest, MarshallingTooManyTransitionsTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceRequestTest, MarshallingTooManyTransitionsTest001, TestSize.Level1";
    Location::GeofenceRequest request;
    for (int i = 0; i < 6 + 1; i++) {
        request.SetGeofenceTransitionEvent(Location::GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER);
    }
    Parcel parcel;
    EXPECT_FALSE(request.Marshalling(parcel));
}

/*
 * @tc.name: ReadFromParcelTooManyTransitionsTest001
 * @tc.desc: cover ReadFromParcel early return when transition size exceeds MAX_TRANSITION_SIZE.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceRequestTest, ReadFromParcelTooManyTransitionsTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceRequestTest, ReadFromParcelTooManyTransitionsTest001, TestSize.Level1";
    Parcel parcel;
    parcel.WriteInt32(1);
    parcel.WriteInt32(2);
    parcel.WriteInt32(3);
    parcel.WriteDouble(1.0);
    parcel.WriteDouble(2.0);
    parcel.WriteDouble(3.0);
    parcel.WriteDouble(4.0);
    parcel.WriteInt32(1);
    parcel.WriteInt32(6 + 1);
    parcel.RewindRead(0);

    Location::GeofenceRequest request;
    request.ReadFromParcel(parcel);
    EXPECT_EQ(request.GetFenceId(), 1);
    EXPECT_EQ(request.GetScenario(), 2);
    EXPECT_EQ(request.GetLoiterTimeMs(), 3);
    EXPECT_EQ(request.GetGeofenceTransitionEventList().size(), 0u);
}

/*
 * @tc.name: ToJsonWantAgentNullTest001
 * @tc.desc: cover ToJson wantAgent null branch and field serialization.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceRequestTest, ToJsonWantAgentNullTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceRequestTest, ToJsonWantAgentNullTest001, TestSize.Level1";
    Location::GeofenceRequest request;
    request.SetScenario(7);
    request.SetFenceId(8);
    request.SetBundleName("bundle");
    request.SetUid(9);
    request.SetPid(10);
    request.SetTokenId(11);
    request.SetTokenIdEx(12);
    request.SetFirstTokenId(13);
    request.SetAppAliveStatus(false);
    request.SetRequestExpirationTimeStamp(1000);
    nlohmann::json jsonObject;
    EXPECT_TRUE(request.ToJson(jsonObject));
    EXPECT_EQ(jsonObject["scenario"], 7);
    EXPECT_EQ(jsonObject["fenceId"], 8);
    EXPECT_EQ(jsonObject["bundleName"], "bundle");
    EXPECT_EQ(jsonObject["uid"], 9);
    EXPECT_EQ(jsonObject["pid"], 10);
    EXPECT_EQ(jsonObject["tokenId"], 11);
    EXPECT_EQ(jsonObject["tokenIdEx"], 12);
    EXPECT_EQ(jsonObject["firstTokenId"], 13);
    EXPECT_EQ(jsonObject["appAliveStatus"], false);
    EXPECT_EQ(jsonObject["requestExpirationTimeStamp"], 1000);
    EXPECT_EQ(jsonObject["wantAgent"], "");
}

/*
 * @tc.name: FromJsonFullFieldsTest001
 * @tc.desc: cover FromJson full field conversion including ext token fields.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceRequestTest, FromJsonFullFieldsTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceRequestTest, FromJsonFullFieldsTest001, TestSize.Level1";
    std::shared_ptr<Location::GeofenceRequest> request = std::make_shared<Location::GeofenceRequest>();
    nlohmann::json jsonObject;
    jsonObject["scenario"] = 1;
    jsonObject["loiterTimeMs"] = 1000;
    jsonObject["fenceId"] = 2;
    jsonObject["uid"] = 1001;
    jsonObject["pid"] = 1002;
    jsonObject["tokenId"] = 1003;
    jsonObject["tokenIdEx"] = 1004;
    jsonObject["firstTokenId"] = 1005;
    jsonObject["appAliveStatus"] = false;
    jsonObject["fenceExtensionAbilityName"] = "extAbility";
    jsonObject["requestExpirationTimeStamp"] = 1000000;
    jsonObject["bundleName"] = "bundleName";
    jsonObject["transitionStatusList"] = {1, 2};
    nlohmann::json fenceJsonObject;
    fenceJsonObject["latitude"] = 30.0;
    fenceJsonObject["longitude"] = 120.0;
    fenceJsonObject["radius"] = 1000.0;
    fenceJsonObject["expiration"] = 1000.0;
    fenceJsonObject["coordinateSystemType"] = 1;
    jsonObject["geofence"] = fenceJsonObject;

    auto result = request->FromJson(jsonObject);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->GetScenario(), 1);
    EXPECT_EQ(result->GetLoiterTimeMs(), 1000);
    EXPECT_EQ(result->GetFenceId(), 2);
    EXPECT_EQ(result->GetUid(), 1001);
    EXPECT_EQ(result->GetPid(), 1002);
    EXPECT_EQ(result->GetTokenId(), 1003u);
    EXPECT_EQ(result->GetTokenIdEx(), 1004u);
    EXPECT_EQ(result->GetFirstTokenId(), 1005u);
    EXPECT_FALSE(result->GetAppAliveStatus());
    EXPECT_EQ(result->GetFenceExtensionAbilityName(), "extAbility");
    EXPECT_EQ(result->GetRequestExpirationTimeStamp(), 1000000);
    EXPECT_EQ(result->GetBundleName(), "bundleName");
    EXPECT_EQ(result->GetGeofenceTransitionEventList().size(), 2u);
    EXPECT_DOUBLE_EQ(result->GetGeofence().latitude, 30.0);
    EXPECT_DOUBLE_EQ(result->GetGeofence().longitude, 120.0);
}
} // namespace Location
} // namespace OHOS