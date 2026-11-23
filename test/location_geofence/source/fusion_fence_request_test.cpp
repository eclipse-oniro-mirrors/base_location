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

#include "fusion_fence_request_test.h"
#include <new>
#include <parcel.h>
#include "ipc_object_stub.h"
#include "location_log.h"

using namespace testing::ext;
namespace OHOS {
namespace Location {
void FusionFenceRequestTest::SetUp()
{
}

void FusionFenceRequestTest::TearDown()
{
}

HWTEST_F(FusionFenceRequestTest, FusionFencePointTest001, TestSize.Level0)
{
    FusionFencePoint point;
    point.latitude = 12.34;
    point.longitude = 56.78;
    Parcel parcel;
    EXPECT_TRUE(point.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFencePoint readPoint;
    EXPECT_TRUE(readPoint.ReadFromParcel(parcel));
    EXPECT_DOUBLE_EQ(readPoint.latitude, point.latitude);
    EXPECT_DOUBLE_EQ(readPoint.longitude, point.longitude);
}

HWTEST_F(FusionFenceRequestTest, FusionFenceCellInfoTest001, TestSize.Level0)
{
    FusionFenceCellInfo cellInfo;
    cellInfo.timeSinceBoot = 1;
    cellInfo.cellId = 2;
    cellInfo.lac = 3;
    cellInfo.mcc = 4;
    cellInfo.mnc = 5;
    cellInfo.rat = 6;
    cellInfo.signalIntensity = 7;
    cellInfo.arfcn = 8;
    cellInfo.pci = 9;
    cellInfo.tac = 10;
    cellInfo.additionsMap["key1"] = "value1";
    cellInfo.additionsMap["key2"] = "value2";
    Parcel parcel;
    EXPECT_TRUE(cellInfo.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceCellInfo readCellInfo;
    EXPECT_TRUE(readCellInfo.ReadFromParcel(parcel));
    EXPECT_EQ(readCellInfo.cellId, cellInfo.cellId);
    EXPECT_EQ(readCellInfo.additionsMap.size(), cellInfo.additionsMap.size());
}

HWTEST_F(FusionFenceRequestTest, FusionFenceCellInfoTest002, TestSize.Level0)
{
    Parcel parcel;
    parcel.WriteInt64(1);
    parcel.WriteInt64(2);
    parcel.WriteInt32(3);
    parcel.WriteInt32(4);
    parcel.WriteInt32(5);
    parcel.WriteInt32(6);
    parcel.WriteInt32(7);
    parcel.WriteInt32(8);
    parcel.WriteInt32(9);
    parcel.WriteInt32(10);
    parcel.WriteInt32(101);
    parcel.RewindRead(0);
    FusionFenceCellInfo readCellInfo;
    EXPECT_TRUE(readCellInfo.ReadFromParcel(parcel));
    EXPECT_EQ(readCellInfo.cellId, 2);
}

HWTEST_F(FusionFenceRequestTest, FusionFenceCellTest001, TestSize.Level0)
{
    FusionFenceCell cell;
    FusionFenceCellInfo cellInfo;
    cellInfo.cellId = 100;
    cell.cellInfos.push_back(cellInfo);
    Parcel parcel;
    EXPECT_TRUE(cell.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceCell readCell;
    EXPECT_TRUE(readCell.ReadFromParcel(parcel));
    EXPECT_EQ(readCell.cellInfos.size(), 1);
}

HWTEST_F(FusionFenceRequestTest, FusionFenceCellTest002, TestSize.Level0)
{
    Parcel parcel;
    parcel.WriteInt32(1001);
    parcel.RewindRead(0);
    FusionFenceCell readCell;
    EXPECT_FALSE(readCell.ReadFromParcel(parcel));
}

HWTEST_F(FusionFenceRequestTest, WirelessSignalFeatureTest001, TestSize.Level0)
{
    WirelessSignalFeature feature;
    feature.rssiAvg = -50;
    feature.rssiStandardDeviation = 1.5;
    feature.mac.push_back("aa:bb:cc:dd:ee:ff");
    Parcel parcel;
    EXPECT_TRUE(feature.Marshalling(parcel));
    parcel.RewindRead(0);
    WirelessSignalFeature readFeature;
    EXPECT_TRUE(readFeature.ReadFromParcel(parcel));
    EXPECT_EQ(readFeature.mac.size(), 1);
}

HWTEST_F(FusionFenceRequestTest, WirelessSignalFeatureTest002, TestSize.Level0)
{
    Parcel parcel;
    parcel.WriteInt32(-50);
    parcel.WriteDouble(1.5);
    parcel.WriteInt32(151);
    parcel.RewindRead(0);
    WirelessSignalFeature readFeature;
    EXPECT_FALSE(readFeature.ReadFromParcel(parcel));
}

HWTEST_F(FusionFenceRequestTest, FusionFenceWifiTest001, TestSize.Level0)
{
    FusionFenceWifi wifi;
    wifi.type = WIFI_FINGERPRINT_SEMANTIC;
    WirelessSignalFeature feature;
    feature.rssiAvg = -60;
    wifi.wifiFeatures.push_back(feature);
    Parcel parcel;
    EXPECT_TRUE(wifi.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceWifi readWifi;
    EXPECT_TRUE(readWifi.ReadFromParcel(parcel));
    EXPECT_EQ(readWifi.wifiFeatures.size(), 1);
}

HWTEST_F(FusionFenceRequestTest, FusionFenceWifiTest002, TestSize.Level0)
{
    Parcel parcel;
    parcel.WriteInt32(1);
    parcel.WriteInt32(151);
    parcel.RewindRead(0);
    FusionFenceWifi readWifi;
    EXPECT_FALSE(readWifi.ReadFromParcel(parcel));
}

HWTEST_F(FusionFenceRequestTest, FusionFenceGnssTest001, TestSize.Level0)
{
    FusionFenceGnss gnss;
    gnss.gnssFenceType = GNSS_FENCE_CIRCULAR;
    gnss.circularFence = std::make_shared<Geofence>();
    FusionFencePoint point;
    point.latitude = 1.0;
    point.longitude = 2.0;
    gnss.polygon.push_back(point);
    Parcel parcel;
    EXPECT_TRUE(gnss.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceGnss readGnss;
    EXPECT_TRUE(readGnss.ReadFromParcel(parcel));
    EXPECT_EQ(readGnss.polygon.size(), 1);
}

HWTEST_F(FusionFenceRequestTest, FusionFenceGnssTest002, TestSize.Level0)
{
    FusionFenceGnss gnss;
    gnss.gnssFenceType = GNSS_FENCE_POLYGON;
    gnss.circularFence = nullptr;
    Parcel parcel;
    EXPECT_TRUE(gnss.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceGnss readGnss;
    EXPECT_TRUE(readGnss.ReadFromParcel(parcel));
    EXPECT_EQ(readGnss.circularFence, nullptr);
}

HWTEST_F(FusionFenceRequestTest, FusionFenceGnssTest003, TestSize.Level0)
{
    Parcel parcel;
    parcel.WriteInt32(1);
    parcel.WriteInt32(0);
    parcel.WriteInt32(11);
    parcel.RewindRead(0);
    FusionFenceGnss readGnss;
    EXPECT_FALSE(readGnss.ReadFromParcel(parcel));
}

HWTEST_F(FusionFenceRequestTest, FusionFenceTransitionTest001, TestSize.Level0)
{
    FusionFenceTransition transition;
    transition.identifier = "identifier";
    transition.scene = AIRPORT;
    transition.transitionEvent = GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_ENTER;
    Parcel parcel;
    EXPECT_TRUE(transition.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceTransition readTransition;
    EXPECT_TRUE(readTransition.ReadFromParcel(parcel));
    EXPECT_EQ(readTransition.identifier, transition.identifier);
}

HWTEST_F(FusionFenceRequestTest, FusionFenceTransitionTest002, TestSize.Level0)
{
    FusionFenceTransition transition;
    transition.identifier = "identifier";
    Parcel parcel;
    EXPECT_TRUE(transition.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceTransition* readTransition = FusionFenceTransition::Unmarshalling(parcel);
    EXPECT_NE(readTransition, nullptr);
    delete readTransition;
}

HWTEST_F(FusionFenceRequestTest, FusionFenceRequestSetterGetterTest001, TestSize.Level0)
{
    FusionFenceRequest request;
    request.SetIdentifier("identifier");
    EXPECT_EQ(request.GetIdentifier(), "identifier");
    request.SetScene(TRAIN_STATION);
    EXPECT_EQ(request.GetScene(), TRAIN_STATION);
    request.SetFenceType(1);
    EXPECT_EQ(request.GetFenceType(), 1);
    request.SetPoiType("poi");
    EXPECT_EQ(request.GetPoiType(), "poi");
    FusionFencePoint point;
    point.latitude = 3.0;
    point.longitude = 4.0;
    request.SetPoiLocation(point);
    EXPECT_DOUBLE_EQ(request.GetPoiLocation().latitude, 3.0);
    request.SetMonitorTransitionEvents(2);
    EXPECT_EQ(request.GetMonitorTransitionEvents(), 2);
    request.SetLoiterTimeMs(1000);
    EXPECT_EQ(request.GetLoiterTimeMs(), 1000);
    request.SetExpirationMs(2000);
    EXPECT_EQ(request.GetExpirationMs(), 2000);
    request.SetTransitionCallback(nullptr);
    EXPECT_EQ(request.GetTransitionCallback(), nullptr);
    request.SetBundleName("bundle");
    EXPECT_EQ(request.GetBundleName(), "bundle");
    request.SetUid(1);
    EXPECT_EQ(request.GetUid(), 1);
    request.SetPid(2);
    EXPECT_EQ(request.GetPid(), 2);
    request.SetTokenId(3);
    EXPECT_EQ(request.GetTokenId(), 3);
    request.SetTokenIdEx(4);
    EXPECT_EQ(request.GetTokenIdEx(), 4);
    request.SetFirstTokenId(5);
    EXPECT_EQ(request.GetFirstTokenId(), 5);
}

HWTEST_F(FusionFenceRequestTest, FusionFenceRequestFenceTest001, TestSize.Level0)
{
    FusionFenceRequest request;
    std::vector<std::shared_ptr<FusionFenceGnss>> gnssFences;
    gnssFences.push_back(std::make_shared<FusionFenceGnss>());
    request.SetGnssFences(gnssFences);
    EXPECT_EQ(request.GetGnssFences().size(), 1);
    std::vector<std::shared_ptr<FusionFenceCell>> cellFences;
    cellFences.push_back(std::make_shared<FusionFenceCell>());
    request.SetCellFences(cellFences);
    EXPECT_EQ(request.GetCellFences().size(), 1);
    std::vector<std::shared_ptr<FusionFenceWifi>> wifiFences;
    wifiFences.push_back(std::make_shared<FusionFenceWifi>());
    request.SetWifiFences(wifiFences);
    EXPECT_EQ(request.GetWifiFences().size(), 1);
}

HWTEST_F(FusionFenceRequestTest, FusionFenceRequestCopyTest001, TestSize.Level0)
{
    FusionFenceRequest request;
    request.SetIdentifier("identifier");
    request.SetScene(SHOP);
    request.SetUid(10);
    FusionFenceRequest copyRequest(request);
    EXPECT_EQ(copyRequest.GetIdentifier(), "identifier");
    EXPECT_EQ(copyRequest.GetScene(), SHOP);
    EXPECT_EQ(copyRequest.GetUid(), 10);
}

HWTEST_F(FusionFenceRequestTest, FusionFenceRequestMarshallingTest001, TestSize.Level0)
{
    FusionFenceRequest request;
    request.SetIdentifier("identifier");
    request.SetScene(AIRPORT);
    request.SetFenceType(1);
    request.SetPoiType("poi");
    FusionFencePoint point;
    point.latitude = 5.0;
    point.longitude = 6.0;
    request.SetPoiLocation(point);
    request.SetMonitorTransitionEvents(1);
    request.SetLoiterTimeMs(100);
    std::vector<std::shared_ptr<FusionFenceGnss>> gnssFences;
    gnssFences.push_back(std::make_shared<FusionFenceGnss>());
    request.SetGnssFences(gnssFences);
    std::vector<std::shared_ptr<FusionFenceCell>> cellFences;
    cellFences.push_back(std::make_shared<FusionFenceCell>());
    request.SetCellFences(cellFences);
    std::vector<std::shared_ptr<FusionFenceWifi>> wifiFences;
    wifiFences.push_back(std::make_shared<FusionFenceWifi>());
    request.SetWifiFences(wifiFences);
    request.SetExpirationMs(200);
    sptr<IRemoteObject> callback = new (std::nothrow) IPCObjectStub(u"fusion_fence_request_test");
    ASSERT_NE(callback, nullptr);
    request.SetTransitionCallback(callback);
    Parcel parcel;
    EXPECT_TRUE(request.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceRequest readRequest;
    EXPECT_TRUE(readRequest.ReadFromParcel(parcel));
    EXPECT_EQ(readRequest.GetIdentifier(), request.GetIdentifier());
    EXPECT_EQ(readRequest.GetGnssFences().size(), 1);
    EXPECT_EQ(readRequest.GetCellFences().size(), 1);
    EXPECT_EQ(readRequest.GetWifiFences().size(), 1);
}

HWTEST_F(FusionFenceRequestTest, FusionFenceRequestUnmarshallingTest001, TestSize.Level0)
{
    FusionFenceRequest request;
    sptr<IRemoteObject> callback = new (std::nothrow) IPCObjectStub(u"fusion_fence_request_test");
    ASSERT_NE(callback, nullptr);
    request.SetTransitionCallback(callback);
    Parcel parcel;
    EXPECT_TRUE(request.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceRequest* readRequest = FusionFenceRequest::Unmarshalling(parcel);
    EXPECT_NE(readRequest, nullptr);
    delete readRequest;
}

HWTEST_F(FusionFenceRequestTest, FusionFenceRequestFenceArrayTest001, TestSize.Level0)
{
    Parcel parcel;
    parcel.WriteString("identifier");
    parcel.WriteInt32(1);
    parcel.WriteInt32(1);
    parcel.WriteString("poi");
    parcel.WriteDouble(0.0);
    parcel.WriteDouble(0.0);
    parcel.WriteInt32(0);
    parcel.WriteInt64(0);
    parcel.WriteInt32(31);
    parcel.RewindRead(0);
    FusionFenceRequest request;
    EXPECT_FALSE(request.ReadFromParcel(parcel));
}

static void WriteFusionFenceBasicFields(Parcel& parcel)
{
    parcel.WriteString("identifier");
    parcel.WriteInt32(static_cast<int32_t>(AIRPORT));
    parcel.WriteInt32(1);
    parcel.WriteString("poi");
    parcel.WriteDouble(1.0);
    parcel.WriteDouble(2.0);
    parcel.WriteInt32(1);
    parcel.WriteInt64(100);
}

/*
 * @tc.name: FusionFenceCellInfoEmptyMapBranches003
 * @tc.desc: Marshalling/ReadFromParcel with an empty additions map.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceCellInfoEmptyMapBranches003, TestSize.Level0)
{
    FusionFenceCellInfo info {};
    info.timeSinceBoot = 1;
    info.cellId = 2;
    info.lac = 3;
    info.mcc = 4;
    info.mnc = 5;
    info.rat = 6;
    info.signalIntensity = 7;
    info.arfcn = 8;
    info.pci = 9;
    info.tac = 10;
    Parcel parcel;
    EXPECT_TRUE(info.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceCellInfo readInfo {};
    EXPECT_TRUE(readInfo.ReadFromParcel(parcel));
    EXPECT_TRUE(readInfo.additionsMap.empty());
    EXPECT_EQ(readInfo.cellId, info.cellId);
}

/*
 * @tc.name: FusionFenceCellInfoMaxMapBranches003
 * @tc.desc: ReadFromParcel clamps an oversized additions map to 100 entries.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceCellInfoMaxMapBranches003, TestSize.Level0)
{
    FusionFenceCellInfo info {};
    for (int32_t i = 0; i < 101; i++) {
        info.additionsMap["k" + std::to_string(i)] = "v" + std::to_string(i);
    }
    Parcel parcel;
    EXPECT_TRUE(info.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceCellInfo readInfo {};
    EXPECT_TRUE(readInfo.ReadFromParcel(parcel));
    EXPECT_EQ(static_cast<int32_t>(readInfo.additionsMap.size()), 100);
}

/*
 * @tc.name: FusionFenceCellEmptyBranches003
 * @tc.desc: Marshalling/ReadFromParcel with an empty cell info list.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceCellEmptyBranches003, TestSize.Level0)
{
    FusionFenceCell cell {};
    Parcel parcel;
    EXPECT_TRUE(cell.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceCell readCell {};
    EXPECT_TRUE(readCell.ReadFromParcel(parcel));
    EXPECT_TRUE(readCell.cellInfos.empty());
}

/*
 * @tc.name: FusionFenceCellNegativeSizeBranches003
 * @tc.desc: ReadFromParcel with a negative size reads no cells.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceCellNegativeSizeBranches003, TestSize.Level0)
{
    Parcel parcel;
    parcel.WriteInt32(-1);
    parcel.RewindRead(0);
    FusionFenceCell readCell {};
    EXPECT_TRUE(readCell.ReadFromParcel(parcel));
    EXPECT_TRUE(readCell.cellInfos.empty());
}

/*
 * @tc.name: WirelessSignalFeatureEmptyMacBranches003
 * @tc.desc: Marshalling/ReadFromParcel with an empty mac list.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, WirelessSignalFeatureEmptyMacBranches003, TestSize.Level0)
{
    WirelessSignalFeature feature {};
    feature.rssiAvg = -40;
    feature.rssiStandardDeviation = 0.5;
    Parcel parcel;
    EXPECT_TRUE(feature.Marshalling(parcel));
    parcel.RewindRead(0);
    WirelessSignalFeature readFeature {};
    EXPECT_TRUE(readFeature.ReadFromParcel(parcel));
    EXPECT_TRUE(readFeature.mac.empty());
    EXPECT_EQ(readFeature.rssiAvg, feature.rssiAvg);
}

/*
 * @tc.name: WirelessSignalFeatureMaxMacBranches003
 * @tc.desc: Marshalling/ReadFromParcel at the max mac list boundary.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, WirelessSignalFeatureMaxMacBranches003, TestSize.Level0)
{
    WirelessSignalFeature feature {};
    for (int32_t i = 0; i < 150; i++) {
        feature.mac.push_back("mac" + std::to_string(i));
    }
    Parcel parcel;
    EXPECT_TRUE(feature.Marshalling(parcel));
    parcel.RewindRead(0);
    WirelessSignalFeature readFeature {};
    EXPECT_TRUE(readFeature.ReadFromParcel(parcel));
    EXPECT_EQ(static_cast<int32_t>(readFeature.mac.size()), 150);
}

/*
 * @tc.name: FusionFenceWifiFeatureReadFailBranches003
 * @tc.desc: FusionFenceWifi::ReadFromParcel fails when a feature exceeds mac limit.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceWifiFeatureReadFailBranches003, TestSize.Level0)
{
    Parcel parcel;
    parcel.WriteInt32(static_cast<int32_t>(WIFI_FINGERPRINT_SEMANTIC));
    parcel.WriteInt32(1);
    parcel.WriteInt32(-50);
    parcel.WriteDouble(1.5);
    parcel.WriteInt32(151);
    parcel.RewindRead(0);
    FusionFenceWifi readWifi {};
    EXPECT_FALSE(readWifi.ReadFromParcel(parcel));
}

/*
 * @tc.name: FusionFenceWifiEmptyBranches003
 * @tc.desc: Marshalling/ReadFromParcel with an empty wifi feature list.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceWifiEmptyBranches003, TestSize.Level0)
{
    FusionFenceWifi wifi {};
    wifi.type = WIFI_FINGERPRINT_LOCATION;
    Parcel parcel;
    EXPECT_TRUE(wifi.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceWifi readWifi {};
    EXPECT_TRUE(readWifi.ReadFromParcel(parcel));
    EXPECT_TRUE(readWifi.wifiFeatures.empty());
    EXPECT_EQ(readWifi.type, wifi.type);
}

/*
 * @tc.name: FusionFenceGnssCircularBranches003
 * @tc.desc: Marshalling/ReadFromParcel with a circular fence and no polygon.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceGnssCircularBranches003, TestSize.Level0)
{
    FusionFenceGnss gnss {};
    gnss.gnssFenceType = GNSS_FENCE_CIRCULAR;
    gnss.circularFence = std::make_shared<Geofence>();
    Parcel parcel;
    EXPECT_TRUE(gnss.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceGnss readGnss {};
    EXPECT_TRUE(readGnss.ReadFromParcel(parcel));
    EXPECT_TRUE(readGnss.circularFence != nullptr);
    EXPECT_TRUE(readGnss.polygon.empty());
}

/*
 * @tc.name: FusionFenceGnssPolygonMaxBranches003
 * @tc.desc: Marshalling/ReadFromParcel at the max polygon boundary.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceGnssPolygonMaxBranches003, TestSize.Level0)
{
    FusionFenceGnss gnss {};
    gnss.gnssFenceType = GNSS_FENCE_POLYGON;
    for (int32_t i = 0; i < 10; i++) {
        FusionFencePoint point;
        point.latitude = i;
        point.longitude = i + 1;
        gnss.polygon.push_back(point);
    }
    Parcel parcel;
    EXPECT_TRUE(gnss.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceGnss readGnss {};
    EXPECT_TRUE(readGnss.ReadFromParcel(parcel));
    EXPECT_EQ(static_cast<int32_t>(readGnss.polygon.size()), 10);
}

/*
 * @tc.name: FusionFenceGnssPolygonTooLargeBranches003
 * @tc.desc: ReadFromParcel rejects a polygon larger than the limit.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceGnssPolygonTooLargeBranches003, TestSize.Level0)
{
    Parcel parcel;
    parcel.WriteInt32(static_cast<int32_t>(GNSS_FENCE_POLYGON));
    parcel.WriteInt32(0);
    parcel.WriteInt32(11);
    parcel.RewindRead(0);
    FusionFenceGnss readGnss {};
    EXPECT_FALSE(readGnss.ReadFromParcel(parcel));
}

/*
 * @tc.name: FusionFenceTransitionUnmarshalBranches003
 * @tc.desc: Unmarshalling a valid transition returns populated fields.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceTransitionUnmarshalBranches003, TestSize.Level0)
{
    FusionFenceTransition transition;
    transition.identifier = "id";
    transition.scene = SHOP;
    transition.transitionEvent = GeofenceTransitionEvent::GEOFENCE_TRANSITION_EVENT_EXIT;
    Parcel parcel;
    EXPECT_TRUE(transition.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceTransition* readTransition = FusionFenceTransition::Unmarshalling(parcel);
    ASSERT_TRUE(readTransition != nullptr);
    EXPECT_EQ(readTransition->identifier, transition.identifier);
    EXPECT_EQ(readTransition->scene, transition.scene);
    delete readTransition;
}

/*
 * @tc.name: FusionFenceRequestEmptyMarshalBranches003
 * @tc.desc: Marshalling/ReadFromParcel a default request with no fences.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceRequestEmptyMarshalBranches003, TestSize.Level0)
{
    FusionFenceRequest request;
    sptr<IRemoteObject> callback = new (std::nothrow) IPCObjectStub(u"fusion_empty");
    ASSERT_TRUE(callback != nullptr);
    request.SetTransitionCallback(callback);
    Parcel parcel;
    EXPECT_TRUE(request.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceRequest readRequest;
    EXPECT_TRUE(readRequest.ReadFromParcel(parcel));
    EXPECT_TRUE(readRequest.GetIdentifier().empty());
    EXPECT_TRUE(readRequest.GetGnssFences().empty());
    EXPECT_TRUE(readRequest.GetCellFences().empty());
    EXPECT_TRUE(readRequest.GetWifiFences().empty());
    EXPECT_EQ(readRequest.GetExpirationMs(), 0);
}

/*
 * @tc.name: FusionFenceRequestNullFenceBranches003
 * @tc.desc: A null fence element is marshalled as absent and skipped on read.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceRequestNullFenceBranches003, TestSize.Level0)
{
    FusionFenceRequest request;
    sptr<IRemoteObject> callback = new (std::nothrow) IPCObjectStub(u"fusion_null_fence");
    ASSERT_TRUE(callback != nullptr);
    request.SetTransitionCallback(callback);
    std::vector<std::shared_ptr<FusionFenceGnss>> gnssFences;
    gnssFences.push_back(nullptr);
    request.SetGnssFences(gnssFences);
    Parcel parcel;
    EXPECT_TRUE(request.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceRequest readRequest;
    EXPECT_TRUE(readRequest.ReadFromParcel(parcel));
    EXPECT_TRUE(readRequest.GetGnssFences().empty());
}

/*
 * @tc.name: FusionFenceRequestGnssTooLargeBranches003
 * @tc.desc: ReadFromParcel rejects an oversized gnss fence array.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceRequestGnssTooLargeBranches003, TestSize.Level0)
{
    Parcel parcel;
    WriteFusionFenceBasicFields(parcel);
    parcel.WriteInt32(31);
    parcel.RewindRead(0);
    FusionFenceRequest request;
    EXPECT_FALSE(request.ReadFromParcel(parcel));
}

/*
 * @tc.name: FusionFenceRequestCellTooLargeBranches003
 * @tc.desc: ReadFromParcel rejects an oversized cell fence array.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceRequestCellTooLargeBranches003, TestSize.Level0)
{
    Parcel parcel;
    WriteFusionFenceBasicFields(parcel);
    parcel.WriteInt32(0);
    parcel.WriteInt32(31);
    parcel.RewindRead(0);
    FusionFenceRequest request;
    EXPECT_FALSE(request.ReadFromParcel(parcel));
}

/*
 * @tc.name: FusionFenceRequestWifiTooLargeBranches003
 * @tc.desc: ReadFromParcel rejects an oversized wifi fence array.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceRequestWifiTooLargeBranches003, TestSize.Level0)
{
    Parcel parcel;
    WriteFusionFenceBasicFields(parcel);
    parcel.WriteInt32(0);
    parcel.WriteInt32(0);
    parcel.WriteInt32(31);
    parcel.RewindRead(0);
    FusionFenceRequest request;
    EXPECT_FALSE(request.ReadFromParcel(parcel));
}

/*
 * @tc.name: FusionFenceRequestCellFenceReadFailBranches003
 * @tc.desc: ReadFromParcel fails when an individual cell fence cannot be read.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceRequestCellFenceReadFailBranches003, TestSize.Level0)
{
    Parcel parcel;
    WriteFusionFenceBasicFields(parcel);
    parcel.WriteInt32(0);
    parcel.WriteInt32(1);
    parcel.WriteInt32(1);
    parcel.WriteInt32(1001);
    parcel.RewindRead(0);
    FusionFenceRequest request;
    EXPECT_FALSE(request.ReadFromParcel(parcel));
}

/*
 * @tc.name: FusionFenceRequestUnmarshalFailBranches003
 * @tc.desc: Unmarshalling returns null when fence array size is invalid.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceRequestUnmarshalFailBranches003, TestSize.Level0)
{
    Parcel parcel;
    WriteFusionFenceBasicFields(parcel);
    parcel.WriteInt32(31);
    parcel.RewindRead(0);
    FusionFenceRequest* request = FusionFenceRequest::Unmarshalling(parcel);
    EXPECT_TRUE(request == nullptr);
}

/*
 * @tc.name: FusionFenceRequestRoundTripBranches003
 * @tc.desc: Full marshalling round trip preserves fences and basic fields.
 * @tc.type: FUNC
 */
HWTEST_F(FusionFenceRequestTest, FusionFenceRequestRoundTripBranches003, TestSize.Level0)
{
    FusionFenceRequest request;
    request.SetIdentifier("roundtrip");
    request.SetScene(SUBWAY);
    request.SetFenceType(static_cast<int32_t>(FUSION_FENCE_GNSS));
    request.SetPoiType("poi");
    FusionFencePoint point;
    point.latitude = 7.0;
    point.longitude = 8.0;
    request.SetPoiLocation(point);
    request.SetMonitorTransitionEvents(3);
    request.SetLoiterTimeMs(500);
    std::vector<std::shared_ptr<FusionFenceGnss>> gnssFences;
    gnssFences.push_back(std::make_shared<FusionFenceGnss>());
    request.SetGnssFences(gnssFences);
    std::vector<std::shared_ptr<FusionFenceCell>> cellFences;
    cellFences.push_back(std::make_shared<FusionFenceCell>());
    request.SetCellFences(cellFences);
    std::vector<std::shared_ptr<FusionFenceWifi>> wifiFences;
    wifiFences.push_back(std::make_shared<FusionFenceWifi>());
    request.SetWifiFences(wifiFences);
    request.SetExpirationMs(900);
    sptr<IRemoteObject> callback = new (std::nothrow) IPCObjectStub(u"fusion_roundtrip");
    ASSERT_TRUE(callback != nullptr);
    request.SetTransitionCallback(callback);
    Parcel parcel;
    EXPECT_TRUE(request.Marshalling(parcel));
    parcel.RewindRead(0);
    FusionFenceRequest* readRequest = FusionFenceRequest::Unmarshalling(parcel);
    ASSERT_TRUE(readRequest != nullptr);
    EXPECT_EQ(readRequest->GetIdentifier(), request.GetIdentifier());
    EXPECT_EQ(readRequest->GetScene(), request.GetScene());
    EXPECT_EQ(static_cast<int32_t>(readRequest->GetGnssFences().size()), 1);
    EXPECT_EQ(static_cast<int32_t>(readRequest->GetCellFences().size()), 1);
    EXPECT_EQ(static_cast<int32_t>(readRequest->GetWifiFences().size()), 1);
    delete readRequest;
}
} // namespace Location
} // namespace OHOS
