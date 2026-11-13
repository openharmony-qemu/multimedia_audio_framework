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
#include "audio_stream_collector.h"
#include "audio_errors.h"
#include "audio_select_interface_service.h"
#include "default_router.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
namespace {
constexpr int32_t SPLIT_TEST_UID = 10001;
constexpr int32_t SECOND_TEST_UID = 10002;
constexpr uint32_t CALL_STREAM_ID = 100;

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
        auto &collector = AudioStreamCollector::GetAudioStreamCollector();
        collector.RegisteredTrackerClientDied(SPLIT_TEST_UID, 0);
        collector.RegisteredTrackerClientDied(SECOND_TEST_UID, 0);
        AudioZoneUnitTestBase::TearDown();
    }

    void StartCall()
    {
        AudioStreamChangeInfo changeInfo {};
        changeInfo.audioRendererChangeInfo.clientUID = SPLIT_TEST_UID;
        changeInfo.audioRendererChangeInfo.sessionId = CALL_STREAM_ID;
        changeInfo.audioRendererChangeInfo.rendererState = RENDERER_RUNNING;
        changeInfo.audioRendererChangeInfo.rendererInfo.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
        AudioMode mode = AUDIO_MODE_PLAYBACK;
        AudioStreamCollector::GetAudioStreamCollector().RegisterTracker(mode, changeInfo, nullptr);
        auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO);
        device->pairDeviceDescriptor_ = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_SCO,
            INPUT_DEVICE);
        device->pairDeviceDescriptor_->isSupportMultiZone_ = true;
        ASSERT_EQ(AudioStreamSplitManager::GetInstance().StartSplit(SPLIT_TEST_UID,
            STREAM_USAGE_VOICE_COMMUNICATION, CALL_STREAM_ID, device), SUCCESS);
    }

private:
    std::shared_ptr<AsyncActionHandler> oldAsyncHandler_;
};

HWTEST_F(AudioStreamSplitUnitTest, SingleSplitReplacementReleasesOldZone, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto first = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, first), SUCCESS);
    auto previous = manager.GetSplitStatus();
    auto second = SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES);
    ASSERT_EQ(manager.StartSplit(SECOND_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, second), SUCCESS);
    EXPECT_EQ(manager.GetSplitStatus().uid, SECOND_TEST_UID);
    EXPECT_FALSE(AudioZoneService::GetInstance().CheckZoneExist(previous.zoneId));
    EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, OUTPUT_DEVICE), 0);
}

HWTEST_F(AudioStreamSplitUnitTest, SameDeviceReplacementRemainsRoutable, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, device), SUCCESS);
    ASSERT_EQ(manager.StartSplit(SECOND_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, device), SUCCESS);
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
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, device), SUCCESS);
    auto previous = manager.GetSplitStatus();
    auto remote = SplitDevice(DEVICE_TYPE_SPEAKER);
    remote->networkId_ = "remote";
    EXPECT_EQ(manager.StartSplit(SECOND_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, remote), ERR_INVALID_PARAM);
    EXPECT_EQ(manager.GetSplitStatus().zoneId, previous.zoneId);
    EXPECT_EQ(manager.StartSplit(INVALID_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, device), ERR_INVALID_PARAM);
    EXPECT_EQ(manager.GetSplitStatus().uid, SPLIT_TEST_UID);
}

HWTEST_F(AudioStreamSplitUnitTest, SplitFlagsFollowLifecycle, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, device), SUCCESS);
    auto state = manager.GetSplitStatus();
    ASSERT_NE(state.device, nullptr);
    EXPECT_TRUE(state.device->isSupportSplit_);
    EXPECT_TRUE(state.device->isSplitDevice_);
    EXPECT_TRUE(manager.IsStreamSplit(SPLIT_TEST_UID, INVALID_STREAM_ID, STREAM_USAGE_MEDIA));
    EXPECT_FALSE(manager.IsStreamSplit(SECOND_TEST_UID, INVALID_STREAM_ID, STREAM_USAGE_MEDIA));
    EXPECT_FALSE(manager.IsStreamSplit(SPLIT_TEST_UID, INVALID_STREAM_ID, STREAM_USAGE_NOTIFICATION));
    manager.StopSplit(SplitExitReason::USER_EXIT);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
    EXPECT_FALSE(manager.IsStreamSplit(SPLIT_TEST_UID, INVALID_STREAM_ID, STREAM_USAGE_MEDIA));
}

HWTEST_F(AudioStreamSplitUnitTest, CallSplitMatchesOnlyItsStream, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    StartCall();
    EXPECT_TRUE(manager.IsStreamSplit(SPLIT_TEST_UID, CALL_STREAM_ID, STREAM_USAGE_VOICE_COMMUNICATION));
    EXPECT_FALSE(manager.IsStreamSplit(SPLIT_TEST_UID, CALL_STREAM_ID + 1, STREAM_USAGE_VOICE_COMMUNICATION));
    EXPECT_FALSE(manager.IsStreamSplit(SPLIT_TEST_UID, CALL_STREAM_ID, STREAM_USAGE_MEDIA));
    auto state = manager.GetSplitStatus();
    ASSERT_EQ(state.boundDevices.size(), 2u);
    EXPECT_TRUE(state.boundDevices[0]->isSplitDevice_);
    EXPECT_TRUE(state.boundDevices[1]->isSplitDevice_);
}

HWTEST_F(AudioStreamSplitUnitTest, PauseRetainsBindingAndAppExitReclaimsIt, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID,
        SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES)), SUCCESS);
    manager.HandleStreamState(SPLIT_TEST_UID, 1, STREAM_USAGE_MEDIA, RENDERER_PAUSED);
    manager.HandleStreamState(SPLIT_TEST_UID, 1, STREAM_USAGE_MEDIA, RENDERER_STOPPED);
    EXPECT_EQ(manager.GetSplitStatus().uid, SPLIT_TEST_UID);
    manager.HandleAppExit(SECOND_TEST_UID);
    EXPECT_EQ(manager.GetSplitStatus().uid, SPLIT_TEST_UID);
    manager.HandleAppExit(SPLIT_TEST_UID);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, DeviceOfflineMatchesIdentity, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, device), SUCCESS);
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
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, bluetooth), SUCCESS);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> candidates = {
        bluetooth, SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO), wired};
    DefaultRouter router;
    router.ClearConflictDevice(candidates, ROUTER_TYPE_PRIVACY_PRIORITY);
    ASSERT_EQ(candidates.size(), 1u);
    EXPECT_TRUE(candidates[0]->IsSameDeviceDesc(*wired));
}

HWTEST_F(AudioStreamSplitUnitTest, CallSplitBindsCaptureAndEndsWithCurrentCall, TestSize.Level1)
{
    ASSERT_NO_FATAL_FAILURE(StartCall());
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto state = manager.GetSplitStatus();
    EXPECT_TRUE(manager.IsCallSplit());
    EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID,
        STREAM_USAGE_VOICE_COMMUNICATION, INPUT_DEVICE), state.zoneId);
    EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID,
        STREAM_USAGE_MEDIA, OUTPUT_DEVICE), 0);
    manager.HandleStreamState(SPLIT_TEST_UID, CALL_STREAM_ID + 1,
        STREAM_USAGE_VOICE_COMMUNICATION, RENDERER_STOPPED);
    EXPECT_TRUE(manager.IsCallSplit());
    manager.HandleStreamState(SPLIT_TEST_UID, CALL_STREAM_ID, STREAM_USAGE_VOICE_COMMUNICATION, RENDERER_RELEASED);
    EXPECT_FALSE(manager.IsCallSplit());
}

HWTEST_F(AudioStreamSplitUnitTest, NewCallPreemptsCallButPreservesMediaSplit, TestSize.Level1)
{
    ASSERT_NO_FATAL_FAILURE(StartCall());
    auto &manager = AudioStreamSplitManager::GetInstance();
    manager.HandleStreamState(SECOND_TEST_UID, CALL_STREAM_ID + 1,
        STREAM_USAGE_VOICE_MODEM_COMMUNICATION, RENDERER_RUNNING);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID,
        SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES)), SUCCESS);
    manager.HandleStreamState(SECOND_TEST_UID, CALL_STREAM_ID + 2,
        STREAM_USAGE_VOICE_MODEM_COMMUNICATION, RENDERER_RUNNING);
    EXPECT_EQ(manager.GetSplitStatus().uid, SPLIT_TEST_UID);
}

HWTEST_F(AudioStreamSplitUnitTest, StaleWearTimerCannotReclaimReplacement, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto first = SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, first), SUCCESS);
    first->deviceCategory_ = BT_UNWEAR_HEADPHONE;
    manager.HandleDeviceInfoUpdated(*first, CATEGORY_UPDATE);
    uint64_t stale = manager.GetSplitStatus().generation;
    auto second = SplitDevice(DEVICE_TYPE_SPEAKER);
    ASSERT_EQ(manager.StartSplit(SECOND_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, second), SUCCESS);
    second->deviceCategory_ = BT_UNWEAR_HEADPHONE;
    manager.HandleDeviceInfoUpdated(*second, CATEGORY_UPDATE);
    manager.HandleWearTimeout(stale);
    EXPECT_EQ(manager.GetSplitStatus().uid, SECOND_TEST_UID);
    manager.HandleWearTimeout(manager.GetSplitStatus().generation);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, CallConflictHasNoSelectionSideEffects, TestSize.Level1)
{
    ASSERT_NO_FATAL_FAILURE(StartCall());
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto previous = manager.GetSplitStatus();
    sptr<AudioRendererFilter> filter = new AudioRendererFilter();
    filter->uid = SECOND_TEST_UID;
    filter->rendererInfo.streamUsage = STREAM_USAGE_MEDIA;
    auto &selection = AudioSelectInterfaceService::GetInstance();
    bool previousBlock = selection.GetBlockFirstOverrode();
    filter->blockFirstOverrode = !previousBlock;
    EXPECT_EQ(selection.SelectOutputDevice(filter, {previous.device}, SELECT_STRATEGY_INDEPENDENT),
        DEVICE_CONFLICT_WITH_CALL_SPLIT);
    EXPECT_EQ(selection.GetBlockFirstOverrode(), previousBlock);
    EXPECT_EQ(manager.GetSplitStatus().zoneId, previous.zoneId);
}

HWTEST_F(AudioStreamSplitUnitTest, StatusSnapshotCannotMutateOwnedDevice, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID,
        SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES)), SUCCESS);
    auto snapshot = manager.GetSplitStatus();
    snapshot.device->deviceType_ = DEVICE_TYPE_NONE;
    EXPECT_EQ(manager.GetSplitStatus().device->deviceType_, DEVICE_TYPE_WIRED_HEADPHONES);
    manager.StopSplit(SplitExitReason::USER_EXIT);
    manager.StopSplit(SplitExitReason::USER_EXIT);
    EXPECT_EQ(manager.GetSplitStatus().uid, INVALID_UID);
}

HWTEST_F(AudioStreamSplitUnitTest, WearRecoveryAndManualResume, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, device), SUCCESS);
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
    manager.HandleStreamState(SPLIT_TEST_UID, 1, STREAM_USAGE_MEDIA, RENDERER_RUNNING);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, MultipointSuspensionRetainsBinding, TestSize.Level1)
{
    auto &manager = AudioStreamSplitManager::GetInstance();
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID, device), SUCCESS);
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
    EXPECT_EQ(manager.StartSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, INVALID_STREAM_ID,
        SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES)), ERR_OPERATION_FAILED);
    EXPECT_EQ(manager.GetSplitStatus().device, nullptr);
}
} // namespace AudioStandard
} // namespace OHOS
