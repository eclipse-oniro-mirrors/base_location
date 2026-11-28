/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#include "skiing_mode_location_session_manager_test.h"

#include "location_log.h"
#include "location.h"

using namespace testing::ext;
namespace OHOS {
namespace Location {

void SkiingModeLocationSessionManagerTest::SetUp()
{
    skiingSessionManager_ = SkiingModeLocationSessionManager::GetInstance();
    EXPECT_NE(nullptr, skiingSessionManager_);
}

void SkiingModeLocationSessionManagerTest::TearDown()
{
    skiingSessionManager_ = nullptr;
}

HWTEST_F(SkiingModeLocationSessionManagerTest, OnGnssStateChangedTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, OnGnssStateChangedTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] OnGnssStateChangedTest001 begin");
    skiingSessionManager_->OnGnssStateChanged(true);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] OnGnssStateChangedTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, OnGnssStateChangedTest002, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, OnGnssStateChangedTest002, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] OnGnssStateChangedTest002 begin");
    skiingSessionManager_->OnGnssStateChanged(false);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] OnGnssStateChangedTest002 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, StartSkiingTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, StartSkiingTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] StartSkiingTest001 begin");
    std::string packageName = "StartSkiingTest001";
    sptr<IRemoteObject> callback = nullptr;
    skiingSessionManager_->StartSkiing(packageName, callback);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] StartSkiingTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, StartSkiingTest002, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, StartSkiingTest002, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] StartSkiingTest002 begin");
    std::string packageName = "StartSkiingTest002";
    sptr<IRemoteObject> callback = nullptr;
    skiingSessionManager_->StartSkiing(packageName, callback);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] StartSkiingTest002 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, StopSkiingTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, StopSkiingTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] StopSkiingTest001 begin");
    std::string packageName = "StopSkiingTest001";
    sptr<IRemoteObject> callback = nullptr;
    skiingSessionManager_->StopSkiing(packageName, callback);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] StopSkiingTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, StopSkiingTest002, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, StopSkiingTest002, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] StopSkiingTest002 begin");
    std::string packageName = "NonExistSession";
    sptr<IRemoteObject> callback = nullptr;
    skiingSessionManager_->StopSkiing(packageName, callback);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] StopSkiingTest002 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, UpdateSkiingLocationTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, UpdateSkiingLocationTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] UpdateSkiingLocationTest001 begin");
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->SetLocationSourceType(LocationSourceType::SKIING_TYPE);
    skiingSessionManager_->UpdateSkiingLocation(location);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] UpdateSkiingLocationTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, UpdateSkiingLocationTest002, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, UpdateSkiingLocationTest002, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] UpdateSkiingLocationTest002 begin");
    std::unique_ptr<Location> location = std::make_unique<Location>();
    location->SetLocationSourceType(LocationSourceType::GNSS_TYPE);
    skiingSessionManager_->UpdateSkiingLocation(location);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] UpdateSkiingLocationTest002 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, GetSkiingRunningModeTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, GetSkiingRunningModeTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] GetSkiingRunningModeTest001 begin");
    bool result = skiingSessionManager_->GetSkiingRunningMode();
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] GetSkiingRunningModeTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, GetAvailableTrajectoryRangesTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, GetAvailableTrajectoryRangesTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] GetAvailableTrajectoryRangesTest001 begin");
    std::string packageName = "GetAvailableTrajectoryRangesTest001";
    int32_t uid = 1004;
    auto ranges = skiingSessionManager_->GetAvailableTrajectoryRanges(packageName, uid);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] GetAvailableTrajectoryRangesTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, GetAvailableTrajectoryRangesTest002, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, GetAvailableTrajectoryRangesTest002, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] GetAvailableTrajectoryRangesTest002 begin");
    std::string packageName = "NonExistPackage";
    int32_t uid = 9999;
    auto ranges = skiingSessionManager_->GetAvailableTrajectoryRanges(packageName, uid);
    EXPECT_EQ(0, ranges.size());
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] GetAvailableTrajectoryRangesTest002 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, UpdateLastTrajectoryTimeTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, UpdateLastTrajectoryTimeTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] UpdateLastTrajectoryTimeTest001 begin");
    std::string packageName = "UpdateLastTrajectoryTimeTest001";
    int32_t uid = 1005;
    int64_t lastTime = 5000;
    skiingSessionManager_->UpdateLastTrajectoryTime(packageName, uid, lastTime);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] UpdateLastTrajectoryTimeTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, UpdateLastTrajectoryTimeTest002, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, UpdateLastTrajectoryTimeTest002, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] UpdateLastTrajectoryTimeTest002 begin");
    std::string packageName = "UpdateLastTrajectoryTimeTest002";
    int32_t uid = 1006;
    int64_t lastTime = -1;
    skiingSessionManager_->UpdateLastTrajectoryTime(packageName, uid, lastTime);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] UpdateLastTrajectoryTimeTest002 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, GetLastTrajectoryTimeTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, GetLastTrajectoryTimeTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] GetLastTrajectoryTimeTest001 begin");
    std::string packageName = "GetLastTrajectoryTimeTest001";
    int32_t uid = 1007;
    int64_t lastTime = skiingSessionManager_->GetLastTrajectoryTime(packageName, uid);
    EXPECT_EQ(-1, lastTime);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] GetLastTrajectoryTimeTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, GetLastTrajectoryTimeTest002, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, GetLastTrajectoryTimeTest002, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] GetLastTrajectoryTimeTest002 begin");
    std::string packageName = "GetLastTrajectoryTimeTest002";
    int32_t uid = 1008;
    int64_t updateTime = 6000;
    skiingSessionManager_->UpdateLastTrajectoryTime(packageName, uid, updateTime);
    int64_t lastTime = skiingSessionManager_->GetLastTrajectoryTime(packageName, uid);
    EXPECT_EQ(updateTime, lastTime);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] GetLastTrajectoryTimeTest002 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, MergeRangesTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, MergeRangesTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] MergeRangesTest001 begin");
    std::vector<std::pair<int64_t, int64_t>> ranges;
    skiingSessionManager_->MergeRanges(ranges);
    EXPECT_EQ(0, ranges.size());
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] MergeRangesTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, MergeRangesTest002, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, MergeRangesTest002, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] MergeRangesTest002 begin");
    std::vector<std::pair<int64_t, int64_t>> ranges = {{1, 5}};
    skiingSessionManager_->MergeRanges(ranges);
    EXPECT_EQ(1, ranges.size());
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] MergeRangesTest002 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, MergeRangesTest003, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, MergeRangesTest003, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] MergeRangesTest003 begin");
    std::vector<std::pair<int64_t, int64_t>> ranges = {{1, 5}, {3, 7}, {10, 15}};
    skiingSessionManager_->MergeRanges(ranges);
    EXPECT_EQ(2, ranges.size());
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] MergeRangesTest003 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, ClearInactiveSessionsTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, ClearInactiveSessionsTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] ClearInactiveSessionsTest001 begin");
    skiingSessionManager_->ClearInactiveSessions();
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] ClearInactiveSessionsTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, GetInstanceTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, GetInstanceTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] GetInstanceTest001 begin");
    auto instance1 = SkiingModeLocationSessionManager::GetInstance();
    auto instance2 = SkiingModeLocationSessionManager::GetInstance();
    EXPECT_EQ(instance1, instance2);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] GetInstanceTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, StartAndStopSkiingTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, StartAndStopSkiingTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] StartAndStopSkiingTest001 begin");
    std::string packageName = "StartAndStopSkiingTest001";
    sptr<IRemoteObject> callback = nullptr;
    skiingSessionManager_->StartSkiing(packageName, callback);
    skiingSessionManager_->StopSkiing(packageName, callback);
    auto ranges = skiingSessionManager_->GetAvailableTrajectoryRanges(packageName, uid);
    EXPECT_GE(ranges.size(), 0);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] StartAndStopSkiingTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, OnGnssStateAndStartSkiingTest001, TestSize.Level0)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, OnGnssStateAndStartSkiingTest001, TestSize.Level0";
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] OnGnssStateAndStartSkiingTest001 begin");
    skiingSessionManager_->OnGnssStateChanged(false);
    std::string packageName = "OnGnssStateAndStartSkiingTest001";
    sptr<IRemoteObject> callback = nullptr;
    skiingSessionManager_->StartSkiing(packageName, callback);
    skiingSessionManager_->OnGnssStateChanged(true);
    LBSLOGI(SKIING_SESSION_MANAGER, "[SkiingModeLocationSessionManagerTest] OnGnssStateAndStartSkiingTest001 end");
}

HWTEST_F(SkiingModeLocationSessionManagerTest, SkiingCallbackTest001, TestSize.Level1)
{
    GTEST_LOG_(INFO) << "SkiingModeLocationSessionManagerTest, SkiingCallbackTest001, TestSize.Level1";
    SkiingInfoCallback::OnLastReportTimeUpdated("packageName", 100, 123);
    SkiingCallbackDeathRecipient recipient("packageName");
    recipient.OnRemoteDied(nullptr);
    auto runner = AppExecFwk::EventRunner::Create(true, AppExecFwk::ThreadMode::FFRT);
    ASSERT_NE(runner, nullptr);
    auto handler = std::make_shared<SkiingSessionHandler>(runner);
    EXPECT_NE(nullptr, handler);
}
} // namespace Location
} // namespace OHOS