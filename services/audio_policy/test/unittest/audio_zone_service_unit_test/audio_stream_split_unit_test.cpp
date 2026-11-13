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
#include "audio_zone_unit_test_base.h"
#include "audio_stream_split_manager.h"
#include "audio_core_service.h"
#include "audio_errors.h"
#include "audio_select_interface_service.h"
#include "default_router.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
namespace {
constexpr int32_t SPLIT_TEST_UID = 10001;
constexpr int32_t SECOND_TEST_UID = 10002;

std::shared_ptr<AudioDeviceDescriptor> SplitDevice(DeviceType type)
{
    auto device = std::make_shared<AudioDeviceDescriptor>(type, OUTPUT_DEVICE);
    device->networkId_ = LOCAL_NETWORK_ID;
    device->isSupportMultiZone_ = true;
    return device;
}
} // namespace

class AudioStreamSplitUnitTest : public AudioZoneUnitTestBase {
public:
    void SetUp() override
    {
        AudioZoneUnitTestBase::SetUp();
        oldAsyncHandler_ = AudioCoreService::GetCoreService()->GetAsyncActionHandler();
        auto handler = std::make_shared<AsyncActionHandler>("SplitUnitTestHandler");
        AudioCoreService::GetCoreService()->SetAsyncActionHandler(handler);
    }

    void TearDown() override
    {
        AudioStreamSplitManager::GetInstance().StopSplit(SplitExitReason::USER_EXIT);
        AudioCoreService::GetCoreService()->SetAsyncActionHandler(oldAsyncHandler_);
        AudioZoneUnitTestBase::TearDown();
    }

private:
    std::shared_ptr<AsyncActionHandler> oldAsyncHandler_;
};

HWTEST_F(AudioStreamSplitUnitTest, SingleSplitReplacementReleasesOldZone, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto first = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, first), SUCCESS);
    auto previous = manager.GetSplitStatus();
    auto second = SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES);
    ASSERT_EQ(manager.StartSplit(SECOND_TEST_UID, second), SUCCESS);
    EXPECT_EQ(manager.GetSplitStatus().uid, SECOND_TEST_UID);
    EXPECT_FALSE(AudioZoneService::GetInstance().CheckZoneExist(previous.zoneId));
    EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, OUTPUT_DEVICE), 0);
}

HWTEST_F(AudioStreamSplitUnitTest, SameDeviceReplacementRemainsRoutable, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    ASSERT_EQ(manager.StartSplit(SECOND_TEST_UID, device), SUCCESS);
    auto state = manager.GetSplitStatus();
    auto devices = AudioZoneService::GetInstance().FetchOutputDevices(state.zoneId, STREAM_USAGE_MEDIA,
        SECOND_TEST_UID, ROUTER_TYPE_NONE);
    ASSERT_FALSE(devices.empty());
    EXPECT_TRUE(devices[0]->IsSameDeviceDesc(*device));
}

HWTEST_F(AudioStreamSplitUnitTest, InvalidReplacementPreservesSplit, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto previous = manager.GetSplitStatus();
    auto remote = SplitDevice(DEVICE_TYPE_SPEAKER);
    remote->networkId_ = "remote";
    EXPECT_EQ(manager.StartSplit(SECOND_TEST_UID, remote), ERR_INVALID_PARAM);
    EXPECT_EQ(manager.GetSplitStatus().zoneId, previous.zoneId);
    EXPECT_EQ(manager.StartSplit(INVALID_UID, device), ERR_INVALID_PARAM);
    EXPECT_EQ(manager.GetSplitStatus().uid, SPLIT_TEST_UID);
}

HWTEST_F(AudioStreamSplitUnitTest, SplitFlagsFollowLifecycle, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto state = manager.GetSplitStatus();
    ASSERT_NE(state.device, nullptr);
    EXPECT_TRUE(state.device->isSupportSplit_);
    EXPECT_TRUE(state.device->isSplitDevice_);
    EXPECT_TRUE(manager.IsStreamSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA));
    EXPECT_FALSE(manager.IsStreamSplit(SECOND_TEST_UID, STREAM_USAGE_MEDIA));
    EXPECT_FALSE(manager.IsStreamSplit(SPLIT_TEST_UID, STREAM_USAGE_NOTIFICATION));
    manager.StopSplit(SplitExitReason::USER_EXIT);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
    EXPECT_FALSE(manager.IsStreamSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA));
}

HWTEST_F(AudioStreamSplitUnitTest, SplitCoversMediaUsageSetOnly, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP)), SUCCESS);
    auto zoneId = manager.GetSplitStatus().zoneId;
    for (const auto usage : {STREAM_USAGE_MEDIA, STREAM_USAGE_MOVIE, STREAM_USAGE_GAME,
        STREAM_USAGE_AUDIOBOOK, STREAM_USAGE_NAVIGATION, STREAM_USAGE_VOICE_MESSAGE,
        STREAM_USAGE_VOICE_ASSISTANT}) {
        EXPECT_TRUE(AudioStreamSplitManager::IsSplitUsage(usage));
        EXPECT_TRUE(manager.IsStreamSplit(SPLIT_TEST_UID, usage));
        EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID, usage, OUTPUT_DEVICE), zoneId);
    }
    for (const auto usage : {STREAM_USAGE_VOICE_COMMUNICATION, STREAM_USAGE_VIDEO_COMMUNICATION,
        STREAM_USAGE_VOICE_MODEM_COMMUNICATION, STREAM_USAGE_NOTIFICATION, STREAM_USAGE_RINGTONE}) {
        EXPECT_FALSE(AudioStreamSplitManager::IsSplitUsage(usage));
        EXPECT_FALSE(manager.IsStreamSplit(SPLIT_TEST_UID, usage));
        EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID, usage, OUTPUT_DEVICE), 0);
    }
}

HWTEST_F(AudioStreamSplitUnitTest, AppExitReclaimsSplitOnlyForOwner, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES)), SUCCESS);
    manager.HandleAppExit(SECOND_TEST_UID);
    EXPECT_EQ(manager.GetSplitStatus().uid, SPLIT_TEST_UID);
    manager.HandleAppExit(SPLIT_TEST_UID);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, DeviceOfflineMatchesIdentity, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto other = *device;
    other.macAddress_ = "other-device";
    manager.HandleDeviceOffline(other);
    EXPECT_NE(manager.GetSplitStatus().device, nullptr);
    manager.HandleDeviceOffline(*device);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, ShortRangeConflictsAndLocalEndpoints, TestSize.Level1)
{
    auto first = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    auto second = SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO);
    EXPECT_TRUE(AudioStreamSplitManager::DevicesConflict(*first, *second));
    second->deviceType_ = DEVICE_TYPE_NEARLINK;
    EXPECT_TRUE(AudioStreamSplitManager::DevicesConflict(*first, *second));
    second->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    second->macAddress_ = "another-device";
    EXPECT_TRUE(AudioStreamSplitManager::DevicesConflict(*first, *second));
    second->deviceType_ = DEVICE_TYPE_SPEAKER;
    EXPECT_FALSE(AudioStreamSplitManager::DevicesConflict(*first, *second));
    second->networkId_ = "remote";
    EXPECT_FALSE(AudioStreamSplitManager::DevicesConflict(*first, *second));
}

HWTEST_F(AudioStreamSplitUnitTest, RoutingKeepsNonConflictingPrivacyCandidates, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto bluetooth = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    auto wired = SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, bluetooth), SUCCESS);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> candidates = {
        bluetooth, SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO), wired};
    DefaultRouter router;
    router.ClearConflictDevice(candidates, ROUTER_TYPE_PRIVACY_PRIORITY);
    ASSERT_EQ(candidates.size(), 1u);
    EXPECT_TRUE(candidates[0]->IsSameDeviceDesc(*wired));
}

HWTEST_F(AudioStreamSplitUnitTest, ConflictSelectionStopsSplitAndReportsStreamSplitError, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto previous = manager.GetSplitStatus();
    sptr<AudioRendererFilter> filter = new AudioRendererFilter();
    filter->uid = SECOND_TEST_UID;
    filter->rendererInfo.streamUsage = STREAM_USAGE_MEDIA;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc = {device};
    int32_t splitResult = SUCCESS;
    EXPECT_EQ(AudioSelectInterfaceService::GetInstance().RefreshSelectedDeviceForSplit(
        filter, selectedDesc, splitResult), SUCCESS);
    EXPECT_EQ(splitResult, DEVICE_CONFLICT_WITH_STREAM_SPLIT);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
    EXPECT_FALSE(AudioZoneService::GetInstance().CheckZoneExist(previous.zoneId));
}

HWTEST_F(AudioStreamSplitUnitTest, PlainRestoreKeepsSplit, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP)), SUCCESS);
    sptr<AudioRendererFilter> filter = new AudioRendererFilter();
    filter->uid = SPLIT_TEST_UID;
    filter->rendererInfo.streamUsage = STREAM_USAGE_MEDIA;
    auto noneDevice = SplitDevice(DEVICE_TYPE_NONE);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc = {noneDevice};
    int32_t splitResult = SUCCESS;
    EXPECT_EQ(AudioSelectInterfaceService::GetInstance().RefreshSelectedDeviceForSplit(
        filter, selectedDesc, splitResult), SUCCESS);
    EXPECT_EQ(splitResult, SUCCESS);
    EXPECT_NE(manager.GetSplitStatus().device, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, SplitRestoreOnlyStopsOwnerSplit, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP)), SUCCESS);
    sptr<AudioRendererFilter> other = new AudioRendererFilter();
    other->uid = SECOND_TEST_UID;
    AudioSelectInterfaceService::GetInstance().StopSplitForRestore(other);
    EXPECT_EQ(manager.GetSplitStatus().uid, SPLIT_TEST_UID);
    EXPECT_NE(manager.GetSplitStatus().device, nullptr);
    sptr<AudioRendererFilter> owner = new AudioRendererFilter();
    owner->uid = SPLIT_TEST_UID;
    AudioSelectInterfaceService::GetInstance().StopSplitForRestore(owner);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, CallSplitRequestIsRejected, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    sptr<AudioRendererFilter> filter = new AudioRendererFilter();
    filter->uid = SPLIT_TEST_UID;
    filter->rendererInfo.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc = {device};
    EXPECT_EQ(AudioSelectInterfaceService::GetInstance().SelectOutputDeviceForSplit(filter, selectedDesc,
        filter->rendererInfo.streamUsage, false), ERR_INVALID_PARAM);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, StaleWearTimerCannotReclaimReplacement, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto first = SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, first), SUCCESS);
    first->deviceCategory_ = BT_UNWEAR_HEADPHONE;
    manager.HandleDeviceInfoUpdated(*first, CATEGORY_UPDATE);
    uint64_t stale = manager.GetSplitStatus().generation;
    auto second = SplitDevice(DEVICE_TYPE_SPEAKER);
    ASSERT_EQ(manager.StartSplit(SECOND_TEST_UID, second), SUCCESS);
    second->deviceCategory_ = BT_UNWEAR_HEADPHONE;
    manager.HandleDeviceInfoUpdated(*second, CATEGORY_UPDATE);
    manager.HandleWearTimeout(stale);
    EXPECT_EQ(manager.GetSplitStatus().uid, SECOND_TEST_UID);
    manager.HandleWearTimeout(manager.GetSplitStatus().generation);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, StatusSnapshotCannotMutateOwnedDevice, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES)), SUCCESS);
    auto snapshot = manager.GetSplitStatus();
    snapshot.device->deviceType_ = DEVICE_TYPE_NONE;
    EXPECT_EQ(manager.GetSplitStatus().device->deviceType_, DEVICE_TYPE_WIRED_HEADPHONES);
    manager.StopSplit(SplitExitReason::USER_EXIT);
    manager.StopSplit(SplitExitReason::USER_EXIT);
    EXPECT_EQ(manager.GetSplitStatus().uid, INVALID_UID);
}

HWTEST_F(AudioStreamSplitUnitTest, WearRecoveryRetainsSplitAndTimeoutEndsIt, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto zoneId = manager.GetSplitStatus().zoneId;
    device->deviceCategory_ = BT_UNWEAR_HEADPHONE;
    manager.HandleDeviceInfoUpdated(*device, CATEGORY_UPDATE);
    auto unworn = manager.GetSplitStatus();
    EXPECT_TRUE(unworn.unworn);
    EXPECT_EQ(unworn.zoneId, zoneId);
    device->deviceCategory_ = BT_HEADPHONE;
    manager.HandleDeviceInfoUpdated(*device, CATEGORY_UPDATE);
    manager.HandleWearTimeout(unworn.generation);
    EXPECT_FALSE(manager.GetSplitStatus().unworn);
    EXPECT_EQ(manager.GetSplitStatus().zoneId, zoneId);
    device->deviceCategory_ = BT_UNWEAR_HEADPHONE;
    manager.HandleDeviceInfoUpdated(*device, CATEGORY_UPDATE);
    manager.HandleWearTimeout(manager.GetSplitStatus().generation);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, MultipointSuspensionRetainsBinding, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto zoneId = manager.GetSplitStatus().zoneId;
    device->connectState_ = SUSPEND_CONNECTED;
    manager.HandleDeviceInfoUpdated(*device, CONNECTSTATE_UPDATE);
    EXPECT_TRUE(manager.GetSplitStatus().suspended);
    EXPECT_EQ(manager.GetSplitStatus().zoneId, zoneId);
    device->connectState_ = CONNECTED;
    manager.HandleDeviceInfoUpdated(*device, CONNECTSTATE_UPDATE);
    EXPECT_FALSE(manager.GetSplitStatus().suspended);
    EXPECT_EQ(manager.GetSplitStatus().zoneId, zoneId);
}

HWTEST_F(AudioStreamSplitUnitTest, UnavailableZoneServiceDoesNotCreateSplit, TestSize.Level1)
{
    AudioZoneService::GetInstance().DeInit();
    auto &manager = AudioStreamSplitManager::GetInstance();
    EXPECT_EQ(manager.StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES)), ERR_OPERATION_FAILED);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
}
} // namespace AudioStandard
} // namespace OHOS
