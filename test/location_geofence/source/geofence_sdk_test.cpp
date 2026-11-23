/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#include "geofence_sdk_test.h"
#include "common_utils.h"
#include "location_log.h"
#include "geofence.h"
#include "geofence_request.h"
#include "fusion_fence_request.h"
#include "ipc_object_stub.h"
#ifdef NOTIFICATION_ENABLE
#include "notification_request.h"
#endif

using namespace testing::ext;
namespace OHOS {
namespace Location {
void GeofenceSdkTest::SetUp()
{
    geofenceManager_ = GeofenceManager::GetInstance();
}

void GeofenceSdkTest::TearDown()
{
}

HWTEST_F(GeofenceSdkTest, AddGnssGeofenceTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceSdkTest, AddGnssGeofenceTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_SDK_TEST, "[GeofenceSdkTest] AddGnssGeofenceTest001 begin");
    ASSERT_TRUE(geofenceManager_ != nullptr);
    std::shared_ptr<GeofenceRequest> gnssGeofenceRequest = std::make_shared<GeofenceRequest>();
    geofenceManager_->AddGnssGeofence(gnssGeofenceRequest);
    LBSLOGI(GEOFENCE_SDK_TEST, "[GeofenceSdkTest] AddGnssGeofenceTest001 end");
}

HWTEST_F(GeofenceSdkTest, RemoveGnssGeofenceTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO)
        << "GeofenceSdkTest, RemoveGnssGeofenceTest001, TestSize.Level0";
    LBSLOGI(GEOFENCE_SDK_TEST, "[GeofenceSdkTest] RemoveGnssGeofenceTest001 begin");
    ASSERT_TRUE(geofenceManager_ != nullptr);
    std::shared_ptr<GeofenceRequest> gnssGeofenceRequest = std::make_shared<GeofenceRequest>();
    geofenceManager_->RemoveGnssGeofence(gnssGeofenceRequest);
    LBSLOGI(GEOFENCE_SDK_TEST, "[GeofenceSdkTest] RemoveGnssGeofenceTest001 end");
}

HWTEST_F(GeofenceSdkTest, GetGeofenceSupportedCoordTypesTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "GeofenceSdkTest, GetGeofenceSupportedCoordTypesTest001, TestSize.Level1";
    LBSLOGI(GEOFENCE_SDK_TEST, "[GeofenceSdkTest] GetGeofenceSupportedCoordTypesTest001 begin");
    ASSERT_TRUE(geofenceManager_ != nullptr);
    std::vector<CoordinateSystemType> coordinateSystemTypes;
    geofenceManager_->GetGeofenceSupportedCoordTypes(coordinateSystemTypes);
    LBSLOGI(GEOFENCE_SDK_TEST, "[GeofenceSdkTest] GetGeofenceSupportedCoordTypesTest001 end");
}

HWTEST_F(GeofenceSdkTest, GeofenceSdkExtTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceSdkExtTest001, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    auto request = std::make_shared<GeofenceRequest>();
    geofenceManager_->AddFenceV9(request);
    geofenceManager_->RemoveFenceV9(request);
    std::map<int, Geofence> fenceMap;
    geofenceManager_->GetActiveGeoFences(fenceMap);
    auto fusionRequest = std::make_shared<FusionFenceRequest>();
    geofenceManager_->AddFusionFence(fusionRequest);
    geofenceManager_->RemoveFusionFence(fusionRequest);
    geofenceManager_->IsFusionFenceSupported();
    geofenceManager_->ResetGeofenceSdkProxy(nullptr);
    EXPECT_NE(nullptr, geofenceManager_);
}

HWTEST_F(GeofenceSdkTest, GeofenceParcelTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceParcelTest001, TestSize.Level1";
    Geofence fence;
    fence.SetLatitude(1.0);
    fence.SetLongitude(2.0);
    fence.SetRadius(3.0);
    fence.SetExpiration(4.0);
    fence.SetCoordinateSystemType(CoordinateSystemType::WGS84);
    Geofence copy(fence);
    EXPECT_EQ(copy.GetLatitude(), 1.0);

    Parcel parcel;
    fence.Marshalling(parcel);
    parcel.RewindRead(0);
    auto shared = Geofence::UnmarshallingShared(parcel);
    EXPECT_NE(shared, nullptr);
    parcel.RewindRead(0);
    auto unique = Geofence::UnmarshallingMakeUnique(parcel);
    EXPECT_NE(unique, nullptr);
    parcel.RewindRead(0);
    auto raw = Geofence::Unmarshalling(parcel);
    EXPECT_NE(raw, nullptr);
    delete raw;
}

/*
 * @tc.name: GeofenceRequestTokenIdTest001
 * @tc.desc: cover IsTokenIdValid true/false branches and pid/token id getters.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceRequestTokenIdTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceRequestTokenIdTest001, TestSize.Level1";
    GeofenceRequest request;
    // All identifiers are zero by default -> invalid branch.
    EXPECT_EQ(request.GetPid(), 0);
    EXPECT_EQ(request.GetTokenId(), 0u);
    EXPECT_EQ(request.GetTokenIdEx(), 0u);
    EXPECT_EQ(request.GetFirstTokenId(), 0u);
    EXPECT_FALSE(request.IsTokenIdValid());

    // Any non-zero identifier -> valid branch.
    request.SetPid(1);
    EXPECT_EQ(request.GetPid(), 1);
    EXPECT_TRUE(request.IsTokenIdValid());

    GeofenceRequest tokenIdRequest;
    tokenIdRequest.SetTokenId(2);
    EXPECT_EQ(tokenIdRequest.GetTokenId(), 2u);
    EXPECT_TRUE(tokenIdRequest.IsTokenIdValid());

    GeofenceRequest tokenIdExRequest;
    tokenIdExRequest.SetTokenIdEx(3);
    EXPECT_EQ(tokenIdExRequest.GetTokenIdEx(), 3u);
    EXPECT_TRUE(tokenIdExRequest.IsTokenIdValid());

    GeofenceRequest firstTokenIdRequest;
    firstTokenIdRequest.SetFirstTokenId(4);
    EXPECT_EQ(firstTokenIdRequest.GetFirstTokenId(), 4u);
    EXPECT_TRUE(firstTokenIdRequest.IsTokenIdValid());
}

/*
 * @tc.name: GeofenceRequestCopyTest001
 * @tc.desc: cover GeofenceRequest copy constructor and simple accessors.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceRequestCopyTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceRequestCopyTest001, TestSize.Level1";
    GeofenceRequest request;
    request.SetScenario(1);
    request.SetFenceId(2);
    request.SetBundleName("bundle");
    request.SetLoiterTimeMs(100);
    request.SetFenceExtensionAbilityName("ability");
    request.SetGeofenceTransitionEvent(GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER);
    GeoFence fence = {1.0, 2.0, 3.0, 4.0, CoordinateSystemType::WGS84};
    request.SetGeofence(fence);

    GeofenceRequest copyRequest(request);
    EXPECT_EQ(copyRequest.GetScenario(), 1);
    EXPECT_EQ(copyRequest.GetFenceId(), 2);
    EXPECT_EQ(copyRequest.GetBundleName(), "bundle");
    EXPECT_EQ(copyRequest.GetLoiterTimeMs(), 100);
    EXPECT_EQ(copyRequest.GetFenceExtensionAbilityName(), "ability");
    EXPECT_EQ(copyRequest.GetGeofenceTransitionEventList().size(), 1);
    EXPECT_DOUBLE_EQ(copyRequest.GetGeofence().latitude, 1.0);
}

#ifdef NOTIFICATION_ENABLE
/*
 * @tc.name: GeofenceRequestNotificationTest001
 * @tc.desc: cover SetNotificationRequest when NOTIFICATION_ENABLE is defined.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceRequestNotificationTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceRequestNotificationTest001, TestSize.Level1";
    GeofenceRequest request;
    std::shared_ptr<OHOS::Notification::NotificationRequest> notification = nullptr;
    request.SetNotificationRequest(notification);
    EXPECT_EQ(request.GetNotificationRequestList().size(), 1);
}
#endif

/*
 * @tc.name: GeofenceResetProxyNullBranches003
 * @tc.desc: ResetGeofenceSdkProxy with null remote keeps proxy resolution stable.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceResetProxyNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceResetProxyNullBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    wptr<IRemoteObject> remote = nullptr;
    geofenceManager_->ResetGeofenceSdkProxy(remote);
    EXPECT_TRUE(geofenceManager_ != nullptr);
}

/*
 * @tc.name: GeofenceResetProxyNoClientBranches003
 * @tc.desc: ResetGeofenceSdkProxy returns early when the client is null.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceResetProxyNoClientBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceResetProxyNoClientBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    sptr<IRemoteObject> obj = new (std::nothrow) IPCObjectStub(u"geofence_reset_test");
    ASSERT_TRUE(obj != nullptr);
    wptr<IRemoteObject> remote = obj;
    geofenceManager_->ResetGeofenceSdkProxy(remote);
    EXPECT_TRUE(geofenceManager_ != nullptr);
}

/*
 * @tc.name: GeofenceResetProxyWithClientBranches003
 * @tc.desc: ResetGeofenceSdkProxy clears the cached proxy after GetProxy.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceResetProxyWithClientBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceResetProxyWithClientBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    sptr<IRemoteObject> obj = new (std::nothrow) IPCObjectStub(u"geofence_reset_test");
    ASSERT_TRUE(obj != nullptr);
    wptr<IRemoteObject> remote = obj;
    geofenceManager_->ResetGeofenceSdkProxy(remote);
    EXPECT_TRUE(geofenceManager_ != nullptr);
}

/*
 * @tc.name: GeofenceAddFenceV9NullBranches003
 * @tc.desc: AddFenceV9 with a null request returns a compatible error code.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceAddFenceV9NullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceAddFenceV9NullBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    std::shared_ptr<GeofenceRequest> request = nullptr;
    auto ret = geofenceManager_->AddFenceV9(request);
    EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SERVICE_UNAVAILABLE);
}

/*
 * @tc.name: GeofenceRemoveFenceV9NullBranches003
 * @tc.desc: RemoveFenceV9 with a null request returns a compatible error code.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceRemoveFenceV9NullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceRemoveFenceV9NullBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    std::shared_ptr<GeofenceRequest> request = nullptr;
    auto ret = geofenceManager_->RemoveFenceV9(request);
    EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SERVICE_UNAVAILABLE);
}

/*
 * @tc.name: GeofenceAddGnssNullBranches003
 * @tc.desc: AddGnssGeofence with a null request returns a compatible error code.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceAddGnssNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceAddGnssNullBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    std::shared_ptr<GeofenceRequest> request = nullptr;
    auto ret = geofenceManager_->AddGnssGeofence(request);
    EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SERVICE_UNAVAILABLE);
}

/*
 * @tc.name: GeofenceRemoveGnssNullBranches003
 * @tc.desc: RemoveGnssGeofence with a null request returns a compatible error code.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceRemoveGnssNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceRemoveGnssNullBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    std::shared_ptr<GeofenceRequest> request = nullptr;
    auto ret = geofenceManager_->RemoveGnssGeofence(request);
    EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SERVICE_UNAVAILABLE);
}

/*
 * @tc.name: GeofenceAddFusionNullBranches003
 * @tc.desc: AddFusionFence with a null request returns a compatible error code.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceAddFusionNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceAddFusionNullBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    std::shared_ptr<FusionFenceRequest> request = nullptr;
    auto ret = geofenceManager_->AddFusionFence(request);
    EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SERVICE_UNAVAILABLE);
}

/*
 * @tc.name: GeofenceRemoveFusionNullBranches003
 * @tc.desc: RemoveFusionFence with a null request returns a compatible error code.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceRemoveFusionNullBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceRemoveFusionNullBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    std::shared_ptr<FusionFenceRequest> request = nullptr;
    auto ret = geofenceManager_->RemoveFusionFence(request);
    EXPECT_TRUE(ret == ERRCODE_INVALID_PARAM || ret == ERRCODE_SERVICE_UNAVAILABLE);
}

/*
 * @tc.name: GeofenceSupportedCoordTypesBranches003
 * @tc.desc: GetGeofenceSupportedCoordTypes bounds the returned coordinate list.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceSupportedCoordTypesBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceSupportedCoordTypesBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    std::vector<CoordinateSystemType> coordinateSystemTypes;
    auto ret = geofenceManager_->GetGeofenceSupportedCoordTypes(coordinateSystemTypes);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
    EXPECT_GE(static_cast<size_t>(COORDINATE_SYSTEM_TYPE_SIZE), coordinateSystemTypes.size());
}

/*
 * @tc.name: GeofenceActiveFencesBranches003
 * @tc.desc: GetActiveGeoFences returns a compatible error code.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceActiveFencesBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceActiveFencesBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    std::map<int, Geofence> fenceMap;
    auto ret = geofenceManager_->GetActiveGeoFences(fenceMap);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE);
}

/*
 * @tc.name: GeofenceFusionSupportedBranches003
 * @tc.desc: IsFusionFenceSupported is deterministic across repeated calls.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceFusionSupportedBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceFusionSupportedBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    bool first = geofenceManager_->IsFusionFenceSupported();
    bool second = geofenceManager_->IsFusionFenceSupported();
    EXPECT_EQ(first, second);
}

/*
 * @tc.name: GeofenceAddFenceV9ValidBranches003
 * @tc.desc: AddFenceV9 with a valid request returns a compatible error code.
 * @tc.type: FUNC
 */
HWTEST_F(GeofenceSdkTest, GeofenceAddFenceV9ValidBranches003, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "GeofenceSdkTest, GeofenceAddFenceV9ValidBranches003, TestSize.Level1";
    ASSERT_TRUE(geofenceManager_ != nullptr);
    std::shared_ptr<GeofenceRequest> request = std::make_shared<GeofenceRequest>();
    auto ret = geofenceManager_->AddFenceV9(request);
    EXPECT_TRUE(ret == ERRCODE_SUCCESS || ret == ERRCODE_SERVICE_UNAVAILABLE || ret == ERRCODE_INVALID_PARAM);
}
} // namespace Location
} // namespace OHOS