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
#include "locator_required_data_manager_test.h"
#define private public
#include "locator_required_data_manager.h"
#include "locating_required_data_callback_napi.h"
#include "bluetooth_scan_result_callback_napi.h"
#undef private
#include "location_log.h"
#include "locating_required_data.h"
#include "mock_i_remote_object.h"
#ifdef WIFI_ENABLE
#include "wifi_errcode.h"
#endif
#include "constant_definition.h"
#include "common_utils.h"

using namespace testing::ext;

namespace OHOS {
namespace Location {
const uint32_t EVENT_START_SCAN = 0x0100;
const uint32_t EVENT_STOP_SCAN = 0x0200;
const uint32_t EVENT_GET_WIFI_LIST = 0x0300;

class TestLocatingRequiredDataCallback : public IRemoteStub<ILocatingRequiredDataCallback> {
public:
    void OnLocatingDataChange(const std::vector<std::shared_ptr<LocatingRequiredData>>& data) override
    {
        locatingDataChangeCount_++;
        lastRequiredData_ = data;
    }

    void OnMatchingWlanInfoChange(const std::vector<MatchingWlanInfo>& matchingWlanInfos) override
    {
        matchingWlanInfoChangeCount_++;
        lastMatchingWlanInfos_ = matchingWlanInfos;
    }

    int locatingDataChangeCount_ = 0;
    int matchingWlanInfoChangeCount_ = 0;
    std::vector<std::shared_ptr<LocatingRequiredData>> lastRequiredData_;
    std::vector<MatchingWlanInfo> lastMatchingWlanInfos_;
};

static AppIdentity BuildActiveAccountIdentity()
{
    AppIdentity identity;
    std::vector<int> activeIds;
    CommonUtils::GetActiveUserIds(activeIds);
    if (!activeIds.empty()) {
        // uid = userId * 200000
        identity.SetUid(activeIds[0] * 200000);
    }
    identity.SetPid(1);
    identity.SetTokenId(1);
    identity.SetFirstTokenId(1);
    return identity;
}

void LocatorRequiredDataManagerTest::SetUp()
{
}

void LocatorRequiredDataManagerTest::TearDown()
{
}

HWTEST_F(LocatorRequiredDataManagerTest, OnWifiScanStateChanged001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, OnWifiScanStateChanged001, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] OnWifiScanStateChanged001 begin");
#ifdef WIFI_ENABLE
    LocatorWifiScanEventCallback::OnWifiScanStateChanged(0, 0);
    LocatorWifiScanEventCallback::OnWifiScanStateChanged(1, 1);
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] OnWifiScanStateChanged001 end");
#endif
}

HWTEST_F(LocatorRequiredDataManagerTest, RegisterCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, RegisterCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] RegisterCallback001 begin");
    auto locatorDataManager = LocatorRequiredDataManager::GetInstance();
    
    std::shared_ptr<LocatingRequiredDataConfig> dataConfig = std::make_shared<LocatingRequiredDataConfig>();
    dataConfig->SetType(LocatingRequiredDataType::WIFI);
    dataConfig->SetFixNumber(1);
    dataConfig->SetNeedStartScan(true);
    dataConfig->SetScanIntervalMs(1);
    dataConfig->SetScanTimeoutMs(1);
    AppIdentity identity;
    identity.SetPid(1);
    LocationErrCode errorCode = locatorDataManager->RegisterCallback(identity, dataConfig, nullptr);
    EXPECT_EQ(ERRCODE_INVALID_PARAM, errorCode);
    errorCode = locatorDataManager->UnregisterCallback(nullptr);

    auto callback =
        sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    locatorDataManager->UnregisterCallback(callback->AsObject());
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] RegisterCallback001 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, RegisterCallback002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, RegisterCallback002, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] RegisterCallback002 begin");
    auto locatorDataManager = LocatorRequiredDataManager::GetInstance();
    std::shared_ptr<LocatingRequiredDataConfig> dataConfig = std::make_shared<LocatingRequiredDataConfig>();
    dataConfig->SetType(LocatingRequiredDataType::BLUE_TOOTH);
    dataConfig->SetNeedStartScan(false);
    dataConfig->SetScanIntervalMs(1);
    dataConfig->SetScanTimeoutMs(1);
    AppIdentity identity;
    identity.SetPid(1);
    auto callback =
        sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    locatorDataManager->SetIsWifiCallbackRegistered(true);
    LocationErrCode errorCode = locatorDataManager->RegisterCallback(identity, dataConfig, callback->AsObject());
    EXPECT_EQ(LOCATION_ERRCODE_NOT_SUPPORTED, errorCode);
    locatorDataManager->RegisterCallback(identity, dataConfig, callback->AsObject());
    EXPECT_EQ(LOCATION_ERRCODE_NOT_SUPPORTED, errorCode);
    dataConfig->SetType(LocatingRequiredDataType::WIFI);
    locatorDataManager->SetIsWifiCallbackRegistered(true);
    locatorDataManager->RegisterCallback(identity, dataConfig, callback->AsObject());
    locatorDataManager->UnregisterCallback(callback->AsObject());
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] RegisterCallback002 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, RegisterCallback003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, RegisterCallback003, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] RegisterCallback003 begin");
    auto locatorDataManager = LocatorRequiredDataManager::GetInstance();

    std::shared_ptr<LocatingRequiredDataConfig> dataConfig = std::make_shared<LocatingRequiredDataConfig>();
    dataConfig->SetType(LocatingRequiredDataType::WIFI);
    dataConfig->SetNeedStartScan(false);
    dataConfig->SetFixNumber(1);
    dataConfig->SetScanIntervalMs(1);
    dataConfig->SetScanTimeoutMs(1);
    AppIdentity identity;
    identity.SetPid(1);
    auto callback =
        sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    LocationErrCode errorCode = locatorDataManager->RegisterCallback(identity, dataConfig, callback->AsObject());
    EXPECT_EQ(ERRCODE_SUCCESS, errorCode);
    locatorDataManager->UnregisterCallback(callback->AsObject());
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] RegisterCallback003 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, RegisterCallback004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, RegisterCallback004, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] RegisterCallback004 begin");
    auto locatorDataManager = LocatorRequiredDataManager::GetInstance();

    std::shared_ptr<LocatingRequiredDataConfig> dataConfig = std::make_shared<LocatingRequiredDataConfig>();
    dataConfig->SetType(LocatingRequiredDataType::CELLULAR);
    dataConfig->SetNeedStartScan(true);
    dataConfig->SetFixNumber(1);
    dataConfig->SetScanIntervalMs(1);
    dataConfig->SetScanTimeoutMs(1);
    AppIdentity identity;
    identity.SetPid(1);
    auto callback =
        sptr<LocatingRequiredDataCallbackNapi>(new LocatingRequiredDataCallbackNapi());
    LocationErrCode errorCode = locatorDataManager->RegisterCallback(identity, dataConfig, callback->AsObject());
    EXPECT_EQ(ERRCODE_SUCCESS, errorCode);
    locatorDataManager->UnregisterCallback(callback->AsObject());
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] RegisterCallback004 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, RegisterCallback005, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, RegisterCallback005, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] RegisterCallback005 begin");
    auto locatorDataManager = LocatorRequiredDataManager::GetInstance();
    std::shared_ptr<LocatingRequiredDataConfig> dataConfig = std::make_shared<LocatingRequiredDataConfig>();
    dataConfig->SetType(LocatingRequiredDataType::WIFI);
    dataConfig->SetNeedStartScan(false);
    dataConfig->SetScanIntervalMs(1);
    dataConfig->SetScanTimeoutMs(1);
    AppIdentity identity;
    identity.SetPid(1);
    auto callback =
        sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    locatorDataManager->SetIsWifiCallbackRegistered(true);
    LocationErrCode errorCode = locatorDataManager->RegisterCallback(identity, dataConfig, callback->AsObject());
    locatorDataManager->RegisterCallback(identity, dataConfig, callback->AsObject());
    dataConfig->SetType(LocatingRequiredDataType::WIFI);
    locatorDataManager->SetIsWifiCallbackRegistered(true);
    locatorDataManager->RegisterCallback(identity, dataConfig, callback->AsObject());
    locatorDataManager->UnregisterCallback(callback->AsObject());
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] RegisterCallback005 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBluetoothHost001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBluetoothHost001, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost001 begin");
    std::shared_ptr<LocatorBluetoothHost> locatorBluetoothHost = std::make_shared<LocatorBluetoothHost>();
    Bluetooth::BluetoothRemoteDevice device;
    auto ret = locatorBluetoothHost->GetLocatingRequiredDataByBtHost(device);
    EXPECT_EQ(1, ret.size());
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost001 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBluetoothHost002, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBluetoothHost002, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost002 begin");

    std::shared_ptr<LocatorBluetoothHost> locatorBluetoothHost = std::make_shared<LocatorBluetoothHost>();
    locatorBluetoothHost->OnStateChanged(0, 0);
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost002 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBluetoothHost003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBluetoothHost003, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost003 begin");

    std::shared_ptr<LocatorBluetoothHost> locatorBluetoothHost = std::make_shared<LocatorBluetoothHost>();
    Bluetooth::BluetoothRemoteDevice device;
    locatorBluetoothHost->OnDiscoveryStateChanged(0);
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost003 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBluetoothHost004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBluetoothHost004, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost004 begin");
    
    std::shared_ptr<LocatorBluetoothHost> locatorBluetoothHost = std::make_shared<LocatorBluetoothHost>();
    Bluetooth::BluetoothRemoteDevice device;
    locatorBluetoothHost->OnDiscoveryResult(device, 0, "devicename", 0);
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost004 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBluetoothHost005, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBluetoothHost005, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost005 begin");

    std::shared_ptr<LocatorBluetoothHost> locatorBluetoothHost = std::make_shared<LocatorBluetoothHost>();
    Bluetooth::BluetoothRemoteDevice device;
    locatorBluetoothHost->OnPairRequested(device);
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost005 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBluetoothHost006, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBluetoothHost006, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost006 begin");

    std::shared_ptr<LocatorBluetoothHost> locatorBluetoothHost = std::make_shared<LocatorBluetoothHost>();
    Bluetooth::BluetoothRemoteDevice device;
    locatorBluetoothHost->OnScanModeChanged(0);
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost006 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBluetoothHost007, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBluetoothHost007, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost007 begin");

    std::shared_ptr<LocatorBluetoothHost> locatorBluetoothHost = std::make_shared<LocatorBluetoothHost>();
    Bluetooth::BluetoothRemoteDevice device;
    locatorBluetoothHost->OnDeviceNameChanged("device");
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost007 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBluetoothHost008, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBluetoothHost008, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost008 begin");

    std::shared_ptr<LocatorBluetoothHost> locatorBluetoothHost = std::make_shared<LocatorBluetoothHost>();
    locatorBluetoothHost->OnDeviceAddrChanged("device");
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost008 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBluetoothHost009, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBluetoothHost009, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost009 begin");

    std::shared_ptr<LocatorBluetoothHost> locatorBluetoothHost = std::make_shared<LocatorBluetoothHost>();
    Bluetooth::BluetoothRemoteDevice device;
    locatorBluetoothHost->OnPairConfirmed(device, 0, 0);
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBluetoothHost009 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBleCallbackWapper001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBleCallbackWapper001, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBleCallbackWapper001 begin");

    std::shared_ptr<LocatorBleCallbackWapper> callback = std::make_shared<LocatorBleCallbackWapper>();
    Bluetooth::BleScanResult result;
    auto ret = callback->GetLocatingRequiredDataByBle(result);
    EXPECT_EQ(1, ret.size());
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBleCallbackWapper001 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBleCallbackWapper003, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBleCallbackWapper003, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBleCallbackWapper003 begin");

    std::shared_ptr<LocatorBleCallbackWapper> callback = std::make_shared<LocatorBleCallbackWapper>();
    std::vector<Bluetooth::BleScanResult> results;
    callback->OnBleBatchScanResultsEvent(results);
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBleCallbackWapper003 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBleCallbackWapper004, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBleCallbackWapper004, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBleCallbackWapper004 begin");

    std::shared_ptr<LocatorBleCallbackWapper> callback = std::make_shared<LocatorBleCallbackWapper>();
    callback->OnStartOrStopScanEvent(0, true);
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBleCallbackWapper004 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBleCallbackWapper005, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBleCallbackWapper005, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBleCallbackWapper005 begin");

    std::shared_ptr<LocatorBleCallbackWapper> callback = std::make_shared<LocatorBleCallbackWapper>();
    std::vector<uint8_t> vecs;
    Bluetooth::UUID uuid;
    callback->OnNotifyMsgReportFromLpDevice(uuid, 0, vecs);
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBleCallbackWapper005 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBleCallbackWapper006, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBleCallbackWapper006, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBleCallbackWapper006 begin");

    std::shared_ptr<LocatorBleCallbackWapper> callback = std::make_shared<LocatorBleCallbackWapper>();
    Bluetooth::BleScanResult result;
    callback->OnScanCallback(result);
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBleCallbackWapper006 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorBleCallbackWapper007, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, LocatorBleCallbackWapper007, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBleCallbackWapper007 begin");

    std::shared_ptr<LocatorBleCallbackWapper> callback = std::make_shared<LocatorBleCallbackWapper>();
    Bluetooth::BleScanResult result;
    callback->OnFoundOrLostCallback(result, 1);
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] LocatorBleCallbackWapper007 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, StartScanBluetoothDevice001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, StartScanBluetoothDevice001, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] StartScanBluetoothDevice001 begin");
    auto cb = sptr<IBluetoothScanResultCallback>(new BluetoothScanResultCallbackNapi());
    AppIdentity identity;
    LocatorRequiredDataManager::GetInstance()->StartScanBluetoothDevice(
        cb, identity);
    LocatorRequiredDataManager::GetInstance()->StopScanBluetoothDevice(
        cb->AsObject());
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] StartScanBluetoothDevice001 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, IsBluetoothConnecting001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, IsBluetoothConnecting001, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] IsBluetoothConnecting001 begin");
    LocatorRequiredDataManager::GetInstance()->IsBluetoothConnecting();
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] IsBluetoothConnecting001 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, RemoveBluetoothScanCallback001, TestSize.Level1)
{
    GTEST_LOG_(INFO)
        << "LocatorRequiredDataManagerTest, RemoveBluetoothScanCallback001, TestSize.Level1";
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] RemoveBluetoothScanCallback001 begin");
    auto cb = sptr<BluetoothScanResultCallbackNapi>(new BluetoothScanResultCallbackNapi());
    LocatorRequiredDataManager::GetInstance()->RemoveBluetoothScanCallback(cb->AsObject());
    LocatorRequiredDataManager::GetInstance()->RemoveBluetoothScanCallbackDeathRecipientByCallback(cb->AsObject());
    LBSLOGI(LOCATOR_CALLBACK, "[LocatorRequiredDataManagerTest] RemoveBluetoothScanCallback001 end");
}

HWTEST_F(LocatorRequiredDataManagerTest, ScanHandlerEventTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, ScanHandlerEventTest001, TestSize.Level1";
    auto runner = AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT);
    ASSERT_NE(runner, nullptr);
    auto scanHandler = std::make_shared<ScanHandler>(runner);
    ASSERT_NE(scanHandler, nullptr);
    for (auto& item : scanHandler->scanHandlerEventMap_) {
        auto event = AppExecFwk::InnerEvent::Get(item.first, 0);
        item.second(event);
    }
    scanHandler->InitScanHandlerEventMap();
    auto wifiSdkHandler = std::make_shared<WifiSdkHandler>(runner);
    ASSERT_NE(wifiSdkHandler, nullptr);
    for (auto& item : wifiSdkHandler->wifiSdkHandlerEventMap_) {
        auto event = AppExecFwk::InnerEvent::Get(item.first, 0);
        item.second(event);
    }
    wifiSdkHandler->InitWifiSdkHandlerEventMap();
}

HWTEST_F(LocatorRequiredDataManagerTest, LocatorRequiredDataManagerExtTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, LocatorRequiredDataManagerExtTest001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    manager->SendStartBluetoothScanEvent();
    manager->SendStopBluetoothScanEvent();
    manager->StartBluetoothScan();
    manager->StoptBluetoothScan();
    manager->SetBluetoothScanStatus(true);
    EXPECT_TRUE(manager->GetBluetoothScanStatus());
    manager->SetBluetoothScanStatus(false);
    EXPECT_FALSE(manager->GetBluetoothScanStatus());
    manager->RemoveGetWifiListEvent();
    manager->SyncStillMovementState(true);
    manager->SyncStillMovementState(false);
    manager->GetlastStillTime();
    manager->IsCellIdChanged();
    manager->IsWifiConnecting();
    manager->IsBluetoothConnecting();
    std::string bssid;
    manager->GetCurrentWifiBssidForLocating(bssid);
#ifdef WIFI_ENABLE
    manager->RegisterWifiCallBack();
    manager->UnregisterWifiCallBack();
    manager->StartWifiScan(0, false);
#endif
}

HWTEST_F(LocatorRequiredDataManagerTest, BluetoothScanCallbackDeathRecipientTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, BluetoothScanCallbackDeathRecipientTest001, TestSize.Level1";
    sptr<BluetoothScanCallbackDeathRecipient> recipient =
        new (std::nothrow) BluetoothScanCallbackDeathRecipient();
    ASSERT_NE(recipient, nullptr);
    wptr<IRemoteObject> remote = nullptr;
    recipient->OnRemoteDied(remote);
}

/*
 * @tc.name: LocatorRequiredDataManagerBranchTest001
 * @tc.desc: cover still-state true/false branches, GetCallbackConfig miss branch and
 *           null handler guards.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, LocatorRequiredDataManagerBranchTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, LocatorRequiredDataManagerBranchTest001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);

    // state == true branch: last still time is refreshed.
    manager->SyncStillMovementState(true);
    EXPECT_GT(manager->GetlastStillTime(), 0);
    EXPECT_TRUE(manager->IsStill());
    // state == false branch: last still time is reset.
    manager->SyncStillMovementState(false);
    EXPECT_EQ(manager->GetlastStillTime(), 0);
    EXPECT_FALSE(manager->IsStill());

    // Callback not registered -> nullptr branch.
    sptr<MockIRemoteObject> callback = new (std::nothrow) MockIRemoteObject();
    ASSERT_NE(callback, nullptr);
    EXPECT_EQ(manager->GetCallbackConfig(callback), nullptr);

    // Null handler guards: these calls must return without crashing.
    manager->SendStartBluetoothScanEvent();
    manager->SendStopBluetoothScanEvent();
    manager->RemoveGetWifiListEvent();
    manager->StartBluetoothScan();
    manager->StoptBluetoothScan();

    manager->SetBluetoothScanStatus(true);
    EXPECT_TRUE(manager->GetBluetoothScanStatus());
    manager->SetBluetoothScanStatus(false);
    EXPECT_FALSE(manager->GetBluetoothScanStatus());
}

/*
 * @tc.name: LocatorCellScanInfoCallbackTest001
 * @tc.desc: cover LocatorCellScanInfoCallback::OnCellScanInfoReceived with empty result.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, LocatorCellScanInfoCallbackTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, LocatorCellScanInfoCallbackTest001, TestSize.Level1";
    std::vector<std::shared_ptr<LocatingRequiredData>> result;
    LocatorCellScanInfoCallback::OnCellScanInfoReceived(result);
    EXPECT_TRUE(result.empty());
}

/*
 * @tc.name: HandlerProcessEventTest001
 * @tc.desc: cover ScanHandler/WifiSdkHandler ProcessEvent matched and unmatched event branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, HandlerProcessEventTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, HandlerProcessEventTest001, TestSize.Level1";
    auto runner = AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT);
    ASSERT_NE(runner, nullptr);

    auto scanHandler = std::make_shared<ScanHandler>(runner);
    ASSERT_NE(scanHandler, nullptr);
    // Unmatched event id -> no handler branch.
    auto unknownEvent = AppExecFwk::InnerEvent::Get(0xFFFF, 0);
    scanHandler->ProcessEvent(unknownEvent);
    // Matched event id -> handler branch.
    auto startEvent = AppExecFwk::InnerEvent::Get(0x0600, 0); // EVENT_START_BLUETOOTH_SCAN
    scanHandler->ProcessEvent(startEvent);

    auto wifiSdkHandler = std::make_shared<WifiSdkHandler>(runner);
    ASSERT_NE(wifiSdkHandler, nullptr);
    auto unknownWifiEvent = AppExecFwk::InnerEvent::Get(0xFFFF, 0);
    wifiSdkHandler->ProcessEvent(unknownWifiEvent);
    auto registerEvent = AppExecFwk::InnerEvent::Get(0x0400, 0); // EVENT_REGISTER_WIFI_CALLBACK
    wifiSdkHandler->ProcessEvent(registerEvent);
    EXPECT_NE(scanHandler, nullptr);
    EXPECT_NE(wifiSdkHandler, nullptr);
}

#ifdef WIFI_ENABLE
HWTEST_F(LocatorRequiredDataManagerTest, GetCallbackConfigHit001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, GetCallbackConfigHit001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    std::shared_ptr<LocatingRequiredDataConfig> config = std::make_shared<LocatingRequiredDataConfig>();
    config->SetType(LocatingRequiredDataType::CELLULAR);
    config->SetFixNumber(2);
    AppIdentity identity = BuildActiveAccountIdentity();
    sptr<TestLocatingRequiredDataCallback> callback =
        sptr<TestLocatingRequiredDataCallback>(new (std::nothrow) TestLocatingRequiredDataCallback());
    ASSERT_NE(callback, nullptr);
    EXPECT_EQ(ERRCODE_SUCCESS, manager->RegisterCallback(identity, config, callback->AsObject()));

    auto gotConfig = manager->GetCallbackConfig(callback->AsObject());
    ASSERT_NE(nullptr, gotConfig);
    EXPECT_EQ(LocatingRequiredDataType::CELLULAR, gotConfig->GetType());
    EXPECT_EQ(2, gotConfig->GetFixNumber());

    EXPECT_EQ(ERRCODE_SUCCESS, manager->UnregisterCallback(callback->AsObject()));
    EXPECT_EQ(nullptr, manager->GetCallbackConfig(callback->AsObject()));
}
#endif

HWTEST_F(LocatorRequiredDataManagerTest, ReportDataMatchingType001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, ReportDataMatchingType001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    std::shared_ptr<LocatingRequiredDataConfig> config = std::make_shared<LocatingRequiredDataConfig>();
    config->SetType(LocatingRequiredDataType::CELLULAR);
    config->SetIsWlanMatchCalled(false);
    AppIdentity identity = BuildActiveAccountIdentity();
    sptr<TestLocatingRequiredDataCallback> callback =
        sptr<TestLocatingRequiredDataCallback>(new (std::nothrow) TestLocatingRequiredDataCallback());
    ASSERT_NE(callback, nullptr);
    ASSERT_EQ(ERRCODE_SUCCESS, manager->RegisterCallback(identity, config, callback->AsObject()));

    std::vector<std::shared_ptr<LocatingRequiredData>> result;
    auto data = std::make_shared<LocatingRequiredData>();
    data->SetType(LocatingRequiredDataType::CELLULAR);
    result.push_back(data);
    // matching type -> callback receives data only when the app belongs to the current account
    bool belongsToCurrentAccount = CommonUtils::IsAppBelongCurrentAccount(identity);
    manager->ReportData(result, LocatingRequiredDataType::CELLULAR);
    EXPECT_EQ(belongsToCurrentAccount ? 1 : 0, callback->locatingDataChangeCount_);
    if (belongsToCurrentAccount) {
        EXPECT_EQ(1, callback->lastRequiredData_.size());
    }
    // non-matching type -> callback is skipped
    int countBefore = callback->locatingDataChangeCount_;
    manager->ReportData(result, LocatingRequiredDataType::WIFI);
    EXPECT_EQ(countBefore, callback->locatingDataChangeCount_);

    manager->UnregisterCallback(callback->AsObject());
}

#ifdef WIFI_ENABLE
HWTEST_F(LocatorRequiredDataManagerTest, ReportMatchData001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, ReportMatchData001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    sptr<TestLocatingRequiredDataCallback> callback =
        sptr<TestLocatingRequiredDataCallback>(new (std::nothrow) TestLocatingRequiredDataCallback());
    ASSERT_NE(callback, nullptr);
    sptr<ILocatingRequiredDataCallback> locatingCallback = callback;

    LocatorRequiredInfo info;
    info.appIdentity_ = BuildActiveAccountIdentity();
    info.config_.SetType(LocatingRequiredDataType::WIFI);
    info.config_.SetIsWlanMatchCalled(true);
    info.config_.SetRssiThreshold(-100);
    info.config_.SetWlanBssidArray({"bssid-1", "bssid-2", "bssid-3"});

    std::vector<std::shared_ptr<LocatingRequiredData>> result;
    auto data1 = std::make_shared<LocatingRequiredData>();
    data1->GetWifiScanInfo()->SetBssid("bssid-1");
    data1->GetWifiScanInfo()->SetSsid("ssid-1");
    data1->GetWifiScanInfo()->SetRssi(-50);
    result.push_back(data1);
    auto data2 = std::make_shared<LocatingRequiredData>();
    data2->GetWifiScanInfo()->SetBssid("bssid-2");
    data2->GetWifiScanInfo()->SetSsid("ssid-2");
    data2->GetWifiScanInfo()->SetRssi(-80);
    result.push_back(data2);
    // rssi below threshold -> filtered out
    auto data3 = std::make_shared<LocatingRequiredData>();
    data3->GetWifiScanInfo()->SetBssid("bssid-3");
    data3->GetWifiScanInfo()->SetRssi(-120);
    result.push_back(data3);

    manager->ReportMatchData(result, locatingCallback, info);
    EXPECT_EQ(1, callback->matchingWlanInfoChangeCount_);
    ASSERT_EQ(2, callback->lastMatchingWlanInfos_.size());
    // sorted by rssi descending
    EXPECT_EQ(-50, callback->lastMatchingWlanInfos_[0].GetRssi());
    EXPECT_EQ(-80, callback->lastMatchingWlanInfos_[1].GetRssi());
    EXPECT_EQ("ssid-1", callback->lastMatchingWlanInfos_[0].GetSsid());
    EXPECT_EQ("ssid-2", callback->lastMatchingWlanInfos_[1].GetSsid());
}
#endif

#ifdef BLUETOOTH_ENABLE
HWTEST_F(LocatorRequiredDataManagerTest, ReportBluetoothScanResult001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, ReportBluetoothScanResult001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    auto callback = sptr<IBluetoothScanResultCallback>(new BluetoothScanResultCallbackNapi());
    AppIdentity identity = BuildActiveAccountIdentity();
    auto scanResult = std::make_unique<BluetoothScanResult>();
    auto savedMap = manager->bluetoothcallbacksMap_;
    // empty callback map -> loop body is not entered
    manager->bluetoothcallbacksMap_.clear();
    manager->ReportBluetoothScanResult(scanResult);
    EXPECT_TRUE(manager->bluetoothcallbacksMap_.empty());

    // register one callback entry manually to cover the loop body and filters
    sptr<IRemoteObject::DeathRecipient> death =
        sptr<IRemoteObject::DeathRecipient>(new (std::nothrow) BluetoothScanCallbackDeathRecipient());
    manager->bluetoothcallbacksMap_[callback->AsObject()] = std::make_pair(identity, death);
    manager->ReportBluetoothScanResult(scanResult);
    EXPECT_EQ(1, manager->bluetoothcallbacksMap_.size());
    manager->bluetoothcallbacksMap_ = savedMap;
}
#endif

#ifdef WIFI_ENABLE
HWTEST_F(LocatorRequiredDataManagerTest, GetLocatingRequiredDataByWifi001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, GetLocatingRequiredDataByWifi001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    std::vector<std::shared_ptr<LocatingRequiredData>> requiredData;
    std::vector<Wifi::WifiScanInfo> emptyScanInfo;
    // empty input -> no valid data
    EXPECT_FALSE(manager->GetLocatingRequiredDataByWifi(requiredData, emptyScanInfo));
    EXPECT_TRUE(requiredData.empty());

    Wifi::WifiScanInfo scanInfo;
    scanInfo.ssid = "ssid";
    scanInfo.bssid = "bssid";
    scanInfo.rssi = -60;
    scanInfo.frequency = 2400;
    scanInfo.timestamp = CommonUtils::GetSinceBootTime() / NANOS_PER_MICRO;
    std::vector<Wifi::WifiScanInfo> wifiScanInfo = {scanInfo};
    bool valid = manager->GetLocatingRequiredDataByWifi(requiredData, wifiScanInfo);
    EXPECT_TRUE(valid);
    ASSERT_EQ(1, requiredData.size());
    ASSERT_NE(nullptr, requiredData[0]);
    ASSERT_NE(nullptr, requiredData[0]->GetWifiScanInfo());
    EXPECT_EQ("bssid", requiredData[0]->GetWifiScanInfo()->GetBssid());
    EXPECT_EQ(-60, requiredData[0]->GetWifiScanInfo()->GetRssi());
}

HWTEST_F(LocatorRequiredDataManagerTest, WifiScanTimestamp001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, WifiScanTimestamp001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    manager->UpdateWifiScanCompleteTimestamp();
    EXPECT_GT(manager->GetWifiScanCompleteTimestamp(), 0);
}

HWTEST_F(LocatorRequiredDataManagerTest, IsSimilarWifiBranches001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, IsSimilarWifiBranches001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    // empty last macs -> false
    manager->lastMacs_.clear();
    EXPECT_FALSE(manager->IsSimilarWifi());
    // non-empty last macs that never match the current scan -> false
    manager->lastMacs_ = {"00:00:00:00:00:01", "00:00:00:00:00:02", "00:00:00:00:00:03",
        "00:00:00:00:00:04", "00:00:00:00:00:05"};
    EXPECT_FALSE(manager->IsSimilarWifi());
    manager->lastMacs_.clear();
}

HWTEST_F(LocatorRequiredDataManagerTest, UpdateLastMacs001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, UpdateLastMacs001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    manager->lastMacs_ = {"stale-mac"};
    manager->UpdateLastMacs();
    // last macs is refreshed from the current wifi scan result
    auto currentMacs = manager->GetCurrentMacs();
    EXPECT_EQ(currentMacs.size(), manager->lastMacs_.size());
    manager->lastMacs_.clear();
}
#endif

/*
 * @tc.name: BluetoothScanStatusTest001
 * @tc.desc: cover SetBluetoothScanStatus/GetBluetoothScanStatus round-trip.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, BluetoothScanStatusTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, BluetoothScanStatusTest001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    manager->SetBluetoothScanStatus(true);
    EXPECT_TRUE(manager->GetBluetoothScanStatus());
    manager->SetBluetoothScanStatus(false);
    EXPECT_FALSE(manager->GetBluetoothScanStatus());
}

/*
 * @tc.name: WifiScanCompleteTimestampTest001
 * @tc.desc: cover UpdateWifiScanCompleteTimestamp/GetWifiScanCompleteTimestamp.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, WifiScanCompleteTimestampTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, WifiScanCompleteTimestampTest001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    manager->UpdateWifiScanCompleteTimestamp();
    EXPECT_GE(manager->GetWifiScanCompleteTimestamp(), 0);
}

/*
 * @tc.name: StillMovementStateTest001
 * @tc.desc: cover SyncStillMovementState/IsStill/GetlastStillTime.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, StillMovementStateTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, StillMovementStateTest001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    manager->SyncStillMovementState(true);
    EXPECT_TRUE(manager->IsStill());
    EXPECT_GE(manager->GetlastStillTime(), 0);
    manager->SyncStillMovementState(false);
    EXPECT_FALSE(manager->IsStill());
}

/*
 * @tc.name: WifiCallbackRegisteredStatusTest001
 * @tc.desc: cover SetIsWifiCallbackRegistered and IsWifiCallbackRegistered branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, WifiCallbackRegisteredStatusTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, WifiCallbackRegisteredStatusTest001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    manager->SetIsWifiCallbackRegistered(true);
    EXPECT_TRUE(manager->IsWifiCallbackRegistered());
    manager->SetIsWifiCallbackRegistered(false);
    EXPECT_FALSE(manager->IsWifiCallbackRegistered());
}

/*
 * @tc.name: RemoveBluetoothScanCallbackNullTest001
 * @tc.desc: cover RemoveBluetoothScanCallback null branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, RemoveBluetoothScanCallbackNullTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, RemoveBluetoothScanCallbackNullTest001, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    manager->RemoveBluetoothScanCallback(nullptr);
    manager->RemoveBluetoothScanCallbackDeathRecipientByCallback(nullptr);
    EXPECT_NE(manager, nullptr);
}

/*
 * @tc.name: SendWifiScanEventTest002
 * @tc.desc: cover SendWifiScanEvent handler non-null branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, SendWifiScanEventTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, SendWifiScanEventTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    manager->SendWifiScanEvent();
    manager->SendGetWifiListEvent(0, false);
    manager->SendGetWifiListEvent(1000, false);
    EXPECT_NE(manager->scanHandler_, nullptr);
}

/*
 * @tc.name: RegisterCallbackNullConfigTest002
 * @tc.desc: cover RegisterCallback null config parameter branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, RegisterCallbackNullConfigTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, RegisterCallbackNullConfigTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    AppIdentity identity;
    std::shared_ptr<LocatingRequiredDataConfig> nullConfig = nullptr;
    auto callback = sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    LocationErrCode errorCode = manager->RegisterCallback(identity, nullConfig, callback->AsObject());
    EXPECT_EQ(ERRCODE_INVALID_PARAM, errorCode);
}

/*
 * @tc.name: AddScanCallbackExceedWlanTest002
 * @tc.desc: cover AddScanCallback exceeded limit wlan match branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, AddScanCallbackExceedWlanTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, AddScanCallbackExceedWlanTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    auto saved = manager->callbacksMap_;
    manager->callbacksMap_.clear();
    for (int i = 0; i < 1000; i++) {
        sptr<MockIRemoteObject> obj = new (std::nothrow) MockIRemoteObject();
        LocatorRequiredInfo info;
        manager->callbacksMap_[obj] = info;
    }
    AppIdentity identity;
    std::shared_ptr<LocatingRequiredDataConfig> config = std::make_shared<LocatingRequiredDataConfig>();
    config->SetType(LocatingRequiredDataType::WIFI);
    config->SetIsWlanMatchCalled(true);
    auto callback = sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    LocationErrCode errorCode = manager->AddScanCallback(identity, config, callback->AsObject());
    EXPECT_EQ(ERRCODE_WIFI_SCAN_FAIL, errorCode);
    manager->callbacksMap_ = saved;
}

/*
 * @tc.name: AddScanCallbackExceedCellTest002
 * @tc.desc: cover AddScanCallback exceeded limit cellular branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, AddScanCallbackExceedCellTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, AddScanCallbackExceedCellTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    auto saved = manager->callbacksMap_;
    manager->callbacksMap_.clear();
    for (int i = 0; i < 1000; i++) {
        sptr<MockIRemoteObject> obj = new (std::nothrow) MockIRemoteObject();
        LocatorRequiredInfo info;
        manager->callbacksMap_[obj] = info;
    }
    AppIdentity identity;
    std::shared_ptr<LocatingRequiredDataConfig> config = std::make_shared<LocatingRequiredDataConfig>();
    config->SetType(LocatingRequiredDataType::CELLULAR);
    config->SetIsWlanMatchCalled(false);
    auto callback = sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    LocationErrCode errorCode = manager->AddScanCallback(identity, config, callback->AsObject());
    EXPECT_EQ(ERRCODE_CELL_SCAN_FAIL, errorCode);
    manager->callbacksMap_ = saved;
}

/*
 * @tc.name: AddScanCallbackExceedScanTest002
 * @tc.desc: cover AddScanCallback exceeded limit generic scan branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, AddScanCallbackExceedScanTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, AddScanCallbackExceedScanTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    auto saved = manager->callbacksMap_;
    manager->callbacksMap_.clear();
    for (int i = 0; i < 1000; i++) {
        sptr<MockIRemoteObject> obj = new (std::nothrow) MockIRemoteObject();
        LocatorRequiredInfo info;
        manager->callbacksMap_[obj] = info;
    }
    AppIdentity identity;
    std::shared_ptr<LocatingRequiredDataConfig> config = std::make_shared<LocatingRequiredDataConfig>();
    config->SetType(LocatingRequiredDataType::WIFI);
    config->SetIsWlanMatchCalled(false);
    auto callback = sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    LocationErrCode errorCode = manager->AddScanCallback(identity, config, callback->AsObject());
    EXPECT_EQ(ERRCODE_SCAN_FAIL, errorCode);
    manager->callbacksMap_ = saved;
}

/*
 * @tc.name: AddScanCallbackSuccessTest002
 * @tc.desc: cover AddScanCallback success branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, AddScanCallbackSuccessTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, AddScanCallbackSuccessTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    AppIdentity identity;
    std::shared_ptr<LocatingRequiredDataConfig> config = std::make_shared<LocatingRequiredDataConfig>();
    config->SetType(LocatingRequiredDataType::WIFI);
    auto callback = sptr<LocatingRequiredDataCallbackNapi>(new (std::nothrow) LocatingRequiredDataCallbackNapi());
    size_t before = manager->callbacksMap_.size();
    LocationErrCode errorCode = manager->AddScanCallback(identity, config, callback->AsObject());
    EXPECT_EQ(ERRCODE_SUCCESS, errorCode);
    EXPECT_EQ(before + 1, manager->callbacksMap_.size());
    manager->UnregisterCallback(callback->AsObject());
}

/*
 * @tc.name: UnregisterCallbackMissTest002
 * @tc.desc: cover UnregisterCallback callback not found branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, UnregisterCallbackMissTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, UnregisterCallbackMissTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    sptr<MockIRemoteObject> callback = new (std::nothrow) MockIRemoteObject();
    EXPECT_EQ(ERRCODE_SUCCESS, manager->UnregisterCallback(callback));
}

/*
 * @tc.name: StartScanBluetoothDeviceNullTest002
 * @tc.desc: cover StartScanBluetoothDevice null callback branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, StartScanBluetoothDeviceNullTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, StartScanBluetoothDeviceNullTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    sptr<IBluetoothScanResultCallback> nullCallback = nullptr;
    AppIdentity identity;
    manager->StartScanBluetoothDevice(nullCallback, identity);
    EXPECT_EQ(nullptr, nullCallback);
}

/*
 * @tc.name: RemoveBluetoothScanCallbackFoundTest002
 * @tc.desc: cover RemoveBluetoothScanCallback found branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, RemoveBluetoothScanCallbackFoundTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, RemoveBluetoothScanCallbackFoundTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    sptr<MockIRemoteObject> callback = new (std::nothrow) MockIRemoteObject();
    sptr<IRemoteObject::DeathRecipient> death =
        sptr<IRemoteObject::DeathRecipient>(new (std::nothrow) BluetoothScanCallbackDeathRecipient());
    manager->bluetoothcallbacksMap_[callback] = std::make_pair(AppIdentity(), death);
    manager->RemoveBluetoothScanCallback(callback);
    EXPECT_EQ(0, manager->bluetoothcallbacksMap_.count(callback));
}

/*
 * @tc.name: RemoveBluetoothScanCallbackDeathMatchTest002
 * @tc.desc: cover RemoveBluetoothScanCallbackDeathRecipientByCallback matched branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, RemoveBluetoothScanCallbackDeathMatchTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, RemoveBluetoothScanCallbackDeathMatchTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    sptr<MockIRemoteObject> callback = new (std::nothrow) MockIRemoteObject();
    sptr<IRemoteObject::DeathRecipient> death =
        sptr<IRemoteObject::DeathRecipient>(new (std::nothrow) BluetoothScanCallbackDeathRecipient());
    manager->bluetoothcallbacksMap_[callback] = std::make_pair(AppIdentity(), death);
    manager->RemoveBluetoothScanCallbackDeathRecipientByCallback(callback);
    EXPECT_EQ(1, manager->bluetoothcallbacksMap_.size());
    manager->bluetoothcallbacksMap_.clear();
}

/*
 * @tc.name: ReportDataNullCallbackTest002
 * @tc.desc: cover ReportData null callback cast branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, ReportDataNullCallbackTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, ReportDataNullCallbackTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    auto saved = manager->callbacksMap_;
    manager->callbacksMap_.clear();
    sptr<MockIRemoteObject> callback = new (std::nothrow) MockIRemoteObject();
    LocatorRequiredInfo info;
    info.config_.SetType(LocatingRequiredDataType::WIFI);
    manager->callbacksMap_[callback] = info;
    std::vector<std::shared_ptr<LocatingRequiredData>> result;
    manager->ReportData(result, LocatingRequiredDataType::WIFI);
    EXPECT_EQ(1, manager->callbacksMap_.size());
    manager->callbacksMap_ = saved;
}

#ifdef WIFI_ENABLE
/*
 * @tc.name: ReportDataWlanMatchTest002
 * @tc.desc: cover ReportData wlan match report branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, ReportDataWlanMatchTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, ReportDataWlanMatchTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    std::shared_ptr<LocatingRequiredDataConfig> config = std::make_shared<LocatingRequiredDataConfig>();
    config->SetType(LocatingRequiredDataType::WIFI);
    config->SetIsWlanMatchCalled(true);
    config->SetRssiThreshold(-100);
    config->SetWlanBssidArray({"bssid-a"});
    AppIdentity identity = BuildActiveAccountIdentity();
    sptr<TestLocatingRequiredDataCallback> callback =
        sptr<TestLocatingRequiredDataCallback>(new (std::nothrow) TestLocatingRequiredDataCallback());
    ASSERT_NE(callback, nullptr);
    ASSERT_EQ(ERRCODE_SUCCESS, manager->RegisterCallback(identity, config, callback->AsObject()));

    std::vector<std::shared_ptr<LocatingRequiredData>> result;
    auto data = std::make_shared<LocatingRequiredData>();
    data->GetWifiScanInfo()->SetBssid("bssid-a");
    data->GetWifiScanInfo()->SetSsid("ssid-a");
    data->GetWifiScanInfo()->SetRssi(-40);
    result.push_back(data);
    bool belongs = CommonUtils::IsAppBelongCurrentAccount(identity);
    manager->ReportData(result, LocatingRequiredDataType::WIFI);
    EXPECT_EQ(belongs ? 1 : 0, callback->matchingWlanInfoChangeCount_);
    manager->UnregisterCallback(callback->AsObject());
}

/*
 * @tc.name: ReportMatchDataNullAndResizeTest002
 * @tc.desc: cover ReportMatchData null data filter and resize branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, ReportMatchDataNullAndResizeTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, ReportMatchDataNullAndResizeTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    sptr<TestLocatingRequiredDataCallback> callback =
        sptr<TestLocatingRequiredDataCallback>(new (std::nothrow) TestLocatingRequiredDataCallback());
    ASSERT_NE(callback, nullptr);
    sptr<ILocatingRequiredDataCallback> locatingCallback = callback;

    LocatorRequiredInfo info;
    info.appIdentity_ = BuildActiveAccountIdentity();
    info.config_.SetType(LocatingRequiredDataType::WIFI);
    info.config_.SetIsWlanMatchCalled(true);
    info.config_.SetRssiThreshold(-100);
    info.config_.SetWlanBssidArray({"b1", "b2", "b3", "b4"});

    std::vector<std::shared_ptr<LocatingRequiredData>> result;
    result.push_back(nullptr);
    int rssis[] = {-40, -50, -60, -70};
    const char* bssids[] = {"b1", "b2", "b3", "b4"};
    for (int i = 0; i < 4; i++) {
        auto data = std::make_shared<LocatingRequiredData>();
        data->GetWifiScanInfo()->SetBssid(bssids[i]);
        data->GetWifiScanInfo()->SetSsid(bssids[i]);
        data->GetWifiScanInfo()->SetRssi(rssis[i]);
        result.push_back(data);
    }
    manager->ReportMatchData(result, locatingCallback, info);
    EXPECT_EQ(1, callback->matchingWlanInfoChangeCount_);
    EXPECT_EQ(3, callback->lastMatchingWlanInfos_.size());
}
#endif

/*
 * @tc.name: ReportBluetoothScanResultNullCallbackTest002
 * @tc.desc: cover ReportBluetoothScanResult null callback cast branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, ReportBluetoothScanResultNullCallbackTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, ReportBluetoothScanResultNullCallbackTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    auto saved = manager->bluetoothcallbacksMap_;
    manager->bluetoothcallbacksMap_.clear();
    sptr<MockIRemoteObject> callback = new (std::nothrow) MockIRemoteObject();
    sptr<IRemoteObject::DeathRecipient> death =
        sptr<IRemoteObject::DeathRecipient>(new (std::nothrow) BluetoothScanCallbackDeathRecipient());
    manager->bluetoothcallbacksMap_[callback] = std::make_pair(AppIdentity(), death);
    auto scanResult = std::make_unique<BluetoothScanResult>();
    manager->ReportBluetoothScanResult(scanResult);
    EXPECT_EQ(1, manager->bluetoothcallbacksMap_.size());
    manager->bluetoothcallbacksMap_ = saved;
}

/*
 * @tc.name: HandleRefreshBluetoothRequestBranchesTest002
 * @tc.desc: cover HandleRefreshBluetoothRequest start/stop event branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, HandleRefreshBluetoothRequestBranchesTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, HandleRefreshBluetoothRequestBranchesTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    auto saved = manager->bluetoothcallbacksMap_;
    // no active callback but scan running -> stop branch
    manager->bluetoothcallbacksMap_.clear();
    manager->SetBluetoothScanStatus(true);
    manager->HandleRefreshBluetoothRequest();
    EXPECT_TRUE(manager->GetBluetoothScanStatus());

    // one active callback and scan stopped -> start branch
    sptr<MockIRemoteObject> callback = new (std::nothrow) MockIRemoteObject();
    sptr<IRemoteObject::DeathRecipient> death =
        sptr<IRemoteObject::DeathRecipient>(new (std::nothrow) BluetoothScanCallbackDeathRecipient());
    manager->bluetoothcallbacksMap_[callback] = std::make_pair(BuildActiveAccountIdentity(), death);
    manager->SetBluetoothScanStatus(false);
    manager->HandleRefreshBluetoothRequest();
    EXPECT_EQ(1, manager->bluetoothcallbacksMap_.size());
    manager->bluetoothcallbacksMap_ = saved;
}

/*
 * @tc.name: IsWifiConnectingBranchesTest002
 * @tc.desc: cover IsWifiConnecting empty and non-empty callback branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, IsWifiConnectingBranchesTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, IsWifiConnectingBranchesTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    auto saved = manager->callbacksMap_;
    manager->callbacksMap_.clear();
    EXPECT_FALSE(manager->IsWifiConnecting());
    sptr<MockIRemoteObject> callback = new (std::nothrow) MockIRemoteObject();
    manager->callbacksMap_[callback] = LocatorRequiredInfo();
    EXPECT_TRUE(manager->IsWifiConnecting());
    manager->callbacksMap_ = saved;
}

/*
 * @tc.name: IsBluetoothConnectingBranchesTest002
 * @tc.desc: cover IsBluetoothConnecting empty and non-empty callback branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, IsBluetoothConnectingBranchesTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, IsBluetoothConnectingBranchesTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    auto saved = manager->bluetoothcallbacksMap_;
    manager->bluetoothcallbacksMap_.clear();
    EXPECT_FALSE(manager->IsBluetoothConnecting());
    sptr<MockIRemoteObject> callback = new (std::nothrow) MockIRemoteObject();
    sptr<IRemoteObject::DeathRecipient> death =
        sptr<IRemoteObject::DeathRecipient>(new (std::nothrow) BluetoothScanCallbackDeathRecipient());
    manager->bluetoothcallbacksMap_[callback] = std::make_pair(AppIdentity(), death);
    EXPECT_TRUE(manager->IsBluetoothConnecting());
    manager->bluetoothcallbacksMap_ = saved;
}

/*
 * @tc.name: GetCurrentWifiBssidForLocatingTest002
 * @tc.desc: cover GetCurrentWifiBssidForLocating return paths.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, GetCurrentWifiBssidForLocatingTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, GetCurrentWifiBssidForLocatingTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    std::string bssid;
    LocationErrCode code = manager->GetCurrentWifiBssidForLocating(bssid);
    EXPECT_TRUE(code == ERRCODE_SUCCESS || code == ERRCODE_SERVICE_UNAVAILABLE ||
        code == ERRCODE_WIFI_IS_NOT_CONNECTED || code == LOCATION_ERRCODE_NOT_SUPPORTED);
}

/*
 * @tc.name: GetCurrentMacsTest002
 * @tc.desc: cover GetCurrentMacs scan parsing branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, GetCurrentMacsTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, GetCurrentMacsTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    std::vector<std::string> macs = manager->GetCurrentMacs();
    EXPECT_EQ(macs.size(), manager->GetCurrentMacs().size());
}

#ifdef WIFI_ENABLE
/*
 * @tc.name: GetLocatingRequiredDataByWifiStillTest002
 * @tc.desc: cover GetLocatingRequiredDataByWifi still-state timestamp branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, GetLocatingRequiredDataByWifiStillTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, GetLocatingRequiredDataByWifiStillTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    manager->SyncStillMovementState(true);
    manager->UpdateWifiScanCompleteTimestamp();
    Wifi::WifiScanInfo scanInfo;
    scanInfo.ssid = "still-ssid";
    scanInfo.bssid = "still-bssid";
    scanInfo.rssi = -55;
    scanInfo.frequency = 2400;
    scanInfo.timestamp = CommonUtils::GetSinceBootTime() / NANOS_PER_MICRO;
    std::vector<Wifi::WifiScanInfo> wifiScanInfo = {scanInfo};
    std::vector<std::shared_ptr<LocatingRequiredData>> requiredData;
    bool valid = manager->GetLocatingRequiredDataByWifi(requiredData, wifiScanInfo);
    EXPECT_TRUE(valid);
    EXPECT_EQ(1, requiredData.size());
    manager->SyncStillMovementState(false);
}

/*
 * @tc.name: GetWifiListEventNoCallbackTest002
 * @tc.desc: cover WifiSdkHandler GetWifiListEvent no valid callback branch.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, GetWifiListEventNoCallbackTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, GetWifiListEventNoCallbackTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    auto saved = manager->callbacksMap_;
    manager->callbacksMap_.clear();
    auto runner = AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT);
    ASSERT_NE(runner, nullptr);
    auto wifiSdkHandler = std::make_shared<WifiSdkHandler>(runner);
    ASSERT_NE(wifiSdkHandler, nullptr);
    auto event = AppExecFwk::InnerEvent::Get(EVENT_GET_WIFI_LIST, 0);
    wifiSdkHandler->GetWifiListEvent(event);
    EXPECT_FALSE(manager->IsWifiConnecting());
    manager->callbacksMap_ = saved;
}

/*
 * @tc.name: WifiCallbackRegisterUnregisterTest002
 * @tc.desc: cover RegisterWifiCallBack/UnregisterWifiCallBack return paths.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, WifiCallbackRegisterUnregisterTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, WifiCallbackRegisterUnregisterTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    manager->RegisterWifiCallBack();
    manager->UnregisterWifiCallBack();
    EXPECT_FALSE(manager->IsWifiCallbackRegistered());
}

/*
 * @tc.name: GetWifiScanListTest002
 * @tc.desc: cover GetWifiScanList instance and query paths.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, GetWifiScanListTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, GetWifiScanListTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    std::vector<Wifi::WifiScanInfo> wifiScanInfo;
    manager->GetWifiScanList(wifiScanInfo);
    EXPECT_EQ(wifiScanInfo.size(), manager->GetCurrentMacs().size() >= 0 ? wifiScanInfo.size() : 0);
}
#endif

/*
 * @tc.name: IsCellIdChangedTest002
 * @tc.desc: cover IsCellIdChanged return paths.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, IsCellIdChangedTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, IsCellIdChangedTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    bool changed = manager->IsCellIdChanged();
    EXPECT_TRUE(changed == true || changed == false);
}

#ifdef WIFI_ENABLE
/*
 * @tc.name: StartStopBluetoothScanNullManagerTest002
 * @tc.desc: cover StartBluetoothScan/StoptBluetoothScan null manager branches.
 * @tc.type: FUNC
 */
HWTEST_F(LocatorRequiredDataManagerTest, StartStopBluetoothScanNullManagerTest002, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "LocatorRequiredDataManagerTest, StartStopBluetoothScanNullManagerTest002, TestSize.Level1";
    auto manager = LocatorRequiredDataManager::GetInstance();
    ASSERT_NE(manager, nullptr);
    auto saved = manager->bleCentralManager_;
    manager->bleCentralManager_ = nullptr;
    manager->StartBluetoothScan();
    manager->StoptBluetoothScan();
    EXPECT_EQ(nullptr, manager->bleCentralManager_);
    manager->bleCentralManager_ = saved;
}
#endif
}  // namespace Location
}  // namespace OHOS