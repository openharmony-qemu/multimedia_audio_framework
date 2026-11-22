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
        // const.* product properties cannot be written at run time, so the unit test
        // forces the master switch on through the dedicated test hook.
        AudioStreamSplitManager::SetStreamSplitEnabledForTest(true);
        oldAsyncHandler_ = AudioCoreService::GetCoreService()->GetAsyncActionHandler();
        auto handler = std::make_shared<AsyncActionHandler>("SplitUnitTestHandler");
        AudioCoreService::GetCoreService()->SetAsyncActionHandler(handler);
    }

    void TearDown() override
    {
        AudioStreamSplitManager::StopSplit(SplitExitReason::USER_EXIT);
        AudioStreamSplitManager::HandleBluetoothSinkCallUpdated(false);
        AudioStreamSplitManager::SetSplitSupported(true);
        AudioStreamSplitManager::SetStreamSplitEnabledForTest(false);
        AudioCoreService::GetCoreService()->SetAsyncActionHandler(oldAsyncHandler_);
        AudioZoneUnitTestBase::TearDown();
    }

private:
    std::shared_ptr<AsyncActionHandler> oldAsyncHandler_;
};

HWTEST_F(AudioStreamSplitUnitTest, SingleSplitReplacementReleasesOldZone, TestSize.Level1)
{
    auto first = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, first), SUCCESS);
    auto previous = AudioStreamSplitManager::GetSplitStatus();
    auto second = SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SECOND_TEST_UID, second), SUCCESS);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().uid, SECOND_TEST_UID);
    EXPECT_FALSE(AudioZoneService::GetInstance().CheckZoneExist(previous.zoneId));
    EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, OUTPUT_DEVICE), 0);
}

HWTEST_F(AudioStreamSplitUnitTest, SameDeviceReplacementRemainsRoutable, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SECOND_TEST_UID, device), SUCCESS);
    auto state = AudioStreamSplitManager::GetSplitStatus();
    auto devices = AudioZoneService::GetInstance().FetchOutputDevices(state.zoneId, STREAM_USAGE_MEDIA,
        SECOND_TEST_UID, ROUTER_TYPE_NONE);
    ASSERT_FALSE(devices.empty());
    EXPECT_TRUE(devices[0]->IsSameDeviceDesc(*device));
}

HWTEST_F(AudioStreamSplitUnitTest, InvalidReplacementPreservesSplit, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto previous = AudioStreamSplitManager::GetSplitStatus();
    auto remote = SplitDevice(DEVICE_TYPE_SPEAKER);
    remote->networkId_ = "remote";
    EXPECT_EQ(AudioStreamSplitManager::StartSplit(SECOND_TEST_UID, remote), ERR_INVALID_PARAM);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().zoneId, previous.zoneId);
    EXPECT_EQ(AudioStreamSplitManager::StartSplit(INVALID_UID, device), ERR_INVALID_PARAM);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().uid, SPLIT_TEST_UID);
}

HWTEST_F(AudioStreamSplitUnitTest, SplitFlagsFollowLifecycle, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto state = AudioStreamSplitManager::GetSplitStatus();
    ASSERT_NE(state.splitDevice, nullptr);
    EXPECT_TRUE(state.splitDevice->isSupportSplit_);
    EXPECT_TRUE(AudioStreamSplitManager::IsStreamSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA));
    EXPECT_FALSE(AudioStreamSplitManager::IsStreamSplit(SECOND_TEST_UID, STREAM_USAGE_MEDIA));
    EXPECT_FALSE(AudioStreamSplitManager::IsStreamSplit(SPLIT_TEST_UID, STREAM_USAGE_NOTIFICATION));
    AudioStreamSplitManager::StopSplit(SplitExitReason::USER_EXIT);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
    EXPECT_FALSE(AudioStreamSplitManager::IsStreamSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA));
}

HWTEST_F(AudioStreamSplitUnitTest, MediaSplitCoversMediaUsageSetOnly, TestSize.Level1)
{
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP)), SUCCESS);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitType, SplitType::MEDIA);
    EXPECT_FALSE(AudioStreamSplitManager::IsCallSplitActive());
    auto zoneId = AudioStreamSplitManager::GetSplitStatus().zoneId;
    for (const auto usage : {STREAM_USAGE_MEDIA, STREAM_USAGE_MOVIE, STREAM_USAGE_GAME,
        STREAM_USAGE_AUDIOBOOK, STREAM_USAGE_NAVIGATION, STREAM_USAGE_VOICE_MESSAGE,
        STREAM_USAGE_VOICE_ASSISTANT}) {
        EXPECT_TRUE(AudioStreamSplitManager::IsSplitUsage(usage));
        EXPECT_TRUE(AudioStreamSplitManager::IsStreamSplit(SPLIT_TEST_UID, usage));
        EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID, usage, OUTPUT_DEVICE), zoneId);
    }
    // Call usages are splittable, but a media split never moves them into its zone.
    for (const auto usage : {STREAM_USAGE_VOICE_COMMUNICATION, STREAM_USAGE_VIDEO_COMMUNICATION}) {
        EXPECT_TRUE(AudioStreamSplitManager::IsSplitUsage(usage));
        EXPECT_FALSE(AudioStreamSplitManager::IsStreamSplit(SPLIT_TEST_UID, usage));
        EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID, usage, OUTPUT_DEVICE), 0);
    }
    for (const auto usage : {STREAM_USAGE_VOICE_MODEM_COMMUNICATION, STREAM_USAGE_NOTIFICATION,
        STREAM_USAGE_RINGTONE}) {
        EXPECT_FALSE(AudioStreamSplitManager::IsSplitUsage(usage));
        EXPECT_FALSE(AudioStreamSplitManager::IsStreamSplit(SPLIT_TEST_UID, usage));
        EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID, usage, OUTPUT_DEVICE), 0);
    }
}

HWTEST_F(AudioStreamSplitUnitTest, AppExitReclaimsSplitOnlyForOwner, TestSize.Level1)
{
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES)), SUCCESS);
    AudioStreamSplitManager::HandleAppExit(SECOND_TEST_UID);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().uid, SPLIT_TEST_UID);
    AudioStreamSplitManager::HandleAppExit(SPLIT_TEST_UID);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, DeviceOfflineMatchesIdentity, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto other = *device;
    other.macAddress_ = "other-device";
    AudioStreamSplitManager::HandleDeviceOffline(other);
    EXPECT_NE(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
    AudioStreamSplitManager::HandleDeviceOffline(*device);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, WirelessDeviceConflictsWithLocalEndpoints, TestSize.Level1)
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
    auto bluetooth = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    auto wired = SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, bluetooth), SUCCESS);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> candidates = {
        bluetooth, SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO), wired};
    DefaultRouter router;
    router.ClearConflictDevice(candidates, ROUTER_TYPE_PRIVACY_PRIORITY);
    ASSERT_EQ(candidates.size(), 1u);
    EXPECT_TRUE(candidates[0]->IsSameDeviceDesc(*wired));
}

HWTEST_F(AudioStreamSplitUnitTest, ConflictSelectionStopsSplitAndReportsStreamSplitError, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto previous = AudioStreamSplitManager::GetSplitStatus();
    sptr<AudioRendererFilter> filter = new AudioRendererFilter();
    filter->uid = SECOND_TEST_UID;
    filter->rendererInfo.streamUsage = STREAM_USAGE_MEDIA;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc = {device};
    int32_t splitResult = SUCCESS;
    EXPECT_EQ(AudioSelectInterfaceService::GetInstance().RefreshSelectedDeviceForSplit(
        filter, selectedDesc, splitResult), SUCCESS);
    EXPECT_EQ(splitResult, DEVICE_CONFLICT_WITH_STREAM_SPLIT);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
    EXPECT_FALSE(AudioZoneService::GetInstance().CheckZoneExist(previous.zoneId));
}

HWTEST_F(AudioStreamSplitUnitTest, PlainRestoreKeepsSplit, TestSize.Level1)
{
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP)), SUCCESS);
    sptr<AudioRendererFilter> filter = new AudioRendererFilter();
    filter->uid = SPLIT_TEST_UID;
    filter->rendererInfo.streamUsage = STREAM_USAGE_MEDIA;
    auto noneDevice = SplitDevice(DEVICE_TYPE_NONE);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc = {noneDevice};
    int32_t splitResult = SUCCESS;
    EXPECT_EQ(AudioSelectInterfaceService::GetInstance().RefreshSelectedDeviceForSplit(
        filter, selectedDesc, splitResult), SUCCESS);
    EXPECT_EQ(splitResult, SUCCESS);
    EXPECT_NE(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, SplitRestoreOnlyStopsOwnerSplit, TestSize.Level1)
{
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP)), SUCCESS);
    sptr<AudioRendererFilter> other = new AudioRendererFilter();
    other->uid = SECOND_TEST_UID;
    AudioSelectInterfaceService::GetInstance().StopSplitForRestore(other);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().uid, SPLIT_TEST_UID);
    EXPECT_NE(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
    sptr<AudioRendererFilter> owner = new AudioRendererFilter();
    owner->uid = SPLIT_TEST_UID;
    AudioSelectInterfaceService::GetInstance().StopSplitForRestore(owner);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, CallSplitBindsCallUsagesOnly, TestSize.Level1)
{
    EXPECT_EQ(AudioStreamSplitManager::GetSplitType(STREAM_USAGE_VOICE_COMMUNICATION), SplitType::CALL);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitType(STREAM_USAGE_VIDEO_COMMUNICATION), SplitType::CALL);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitType(STREAM_USAGE_MEDIA), SplitType::MEDIA);
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device, SplitType::CALL), SUCCESS);
    auto state = AudioStreamSplitManager::GetSplitStatus();
    EXPECT_EQ(state.splitType, SplitType::CALL);
    EXPECT_TRUE(AudioStreamSplitManager::IsCallSplitActive());
    EXPECT_TRUE(AudioStreamSplitManager::IsStreamSplit(SPLIT_TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION));
    EXPECT_TRUE(AudioStreamSplitManager::IsStreamSplit(SPLIT_TEST_UID, STREAM_USAGE_VIDEO_COMMUNICATION));
    // Media of the same application stays on the default route during a call split.
    EXPECT_FALSE(AudioStreamSplitManager::IsStreamSplit(SPLIT_TEST_UID, STREAM_USAGE_MEDIA));
    EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID,
        STREAM_USAGE_VOICE_COMMUNICATION, OUTPUT_DEVICE), state.zoneId);
    EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID,
        STREAM_USAGE_VIDEO_COMMUNICATION, OUTPUT_DEVICE), state.zoneId);
    EXPECT_EQ(AudioZoneService::GetInstance().FindAudioZone(SPLIT_TEST_UID, STREAM_USAGE_MEDIA, OUTPUT_DEVICE), 0);
}

HWTEST_F(AudioStreamSplitUnitTest, CallSplitConflictKeepsBindingAndReportsCallSplitError, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device, SplitType::CALL), SUCCESS);
    auto previous = AudioStreamSplitManager::GetSplitStatus();
    sptr<AudioRendererFilter> filter = new AudioRendererFilter();
    filter->uid = SECOND_TEST_UID;
    filter->rendererInfo.streamUsage = STREAM_USAGE_MEDIA;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc = {device};
    int32_t splitResult = SUCCESS;
    EXPECT_EQ(AudioSelectInterfaceService::GetInstance().RefreshSelectedDeviceForSplit(
        filter, selectedDesc, splitResult), DEVICE_CONFLICT_WITH_CALL_SPLIT);
    EXPECT_EQ(splitResult, DEVICE_CONFLICT_WITH_CALL_SPLIT);
    // The call split is not terminated and its zone is kept.
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().zoneId, previous.zoneId);
    EXPECT_TRUE(AudioZoneService::GetInstance().CheckZoneExist(previous.zoneId));
}

HWTEST_F(AudioStreamSplitUnitTest, CallSplitSelectOfOwnerUsageIsNotConflict, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device, SplitType::CALL), SUCCESS);
    sptr<AudioRendererFilter> filter = new AudioRendererFilter();
    filter->uid = SPLIT_TEST_UID;
    filter->rendererInfo.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc = {device};
    int32_t splitResult = SUCCESS;
    EXPECT_EQ(AudioSelectInterfaceService::GetInstance().RefreshSelectedDeviceForSplit(
        filter, selectedDesc, splitResult), SUCCESS);
    EXPECT_EQ(splitResult, SUCCESS);
    EXPECT_TRUE(AudioStreamSplitManager::IsCallSplitActive());
}

HWTEST_F(AudioStreamSplitUnitTest, CallEndReclaimsCallSplitOnlyForOwner, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device, SplitType::CALL), SUCCESS);
    auto zoneId = AudioStreamSplitManager::GetSplitStatus().zoneId;
    AudioStreamSplitManager::HandleCallStreamStateChanged(SECOND_TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION, false);
    EXPECT_TRUE(AudioStreamSplitManager::IsCallSplitActive());
    AudioStreamSplitManager::HandleCallStreamStateChanged(SPLIT_TEST_UID, STREAM_USAGE_VIDEO_COMMUNICATION, false);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
    EXPECT_FALSE(AudioZoneService::GetInstance().CheckZoneExist(zoneId));
}

HWTEST_F(AudioStreamSplitUnitTest, NewCallOfOtherUidPreemptsCallSplit, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device, SplitType::CALL), SUCCESS);
    auto zoneId = AudioStreamSplitManager::GetSplitStatus().zoneId;
    AudioStreamSplitManager::HandleCallStreamStateChanged(SPLIT_TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION, true);
    EXPECT_TRUE(AudioStreamSplitManager::IsCallSplitActive());
    AudioStreamSplitManager::HandleCallStreamStateChanged(SECOND_TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION, true);
    EXPECT_FALSE(AudioStreamSplitManager::IsCallSplitActive());
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
    EXPECT_FALSE(AudioZoneService::GetInstance().CheckZoneExist(zoneId));
}

HWTEST_F(AudioStreamSplitUnitTest, CallStateChangeLeavesMediaSplitUntouched, TestSize.Level1)
{
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP)), SUCCESS);
    auto zoneId = AudioStreamSplitManager::GetSplitStatus().zoneId;
    AudioStreamSplitManager::HandleCallStreamStateChanged(SECOND_TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION, true);
    AudioStreamSplitManager::HandleCallStreamStateChanged(SPLIT_TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION, false);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().zoneId, zoneId);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitType, SplitType::MEDIA);
}

HWTEST_F(AudioStreamSplitUnitTest, StaleWearTimerCannotReclaimReplacement, TestSize.Level1)
{
    auto first = SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, first), SUCCESS);
    first->deviceCategory_ = BT_UNWEAR_HEADPHONE;
    AudioStreamSplitManager::HandleDeviceInfoUpdated(*first, CATEGORY_UPDATE);
    uint64_t stale = AudioStreamSplitManager::GetSplitStatus().generation;
    auto second = SplitDevice(DEVICE_TYPE_SPEAKER);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SECOND_TEST_UID, second), SUCCESS);
    second->deviceCategory_ = BT_UNWEAR_HEADPHONE;
    AudioStreamSplitManager::HandleDeviceInfoUpdated(*second, CATEGORY_UPDATE);
    AudioStreamSplitManager::HandleWearTimeout(stale);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().uid, SECOND_TEST_UID);
    AudioStreamSplitManager::HandleWearTimeout(AudioStreamSplitManager::GetSplitStatus().generation);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, StatusSnapshotCannotMutateOwnedDevice, TestSize.Level1)
{
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES)), SUCCESS);
    auto snapshot = AudioStreamSplitManager::GetSplitStatus();
    snapshot.splitDevice->deviceType_ = DEVICE_TYPE_NONE;
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice->deviceType_, DEVICE_TYPE_WIRED_HEADPHONES);
    AudioStreamSplitManager::StopSplit(SplitExitReason::USER_EXIT);
    AudioStreamSplitManager::StopSplit(SplitExitReason::USER_EXIT);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().uid, INVALID_UID);
}

HWTEST_F(AudioStreamSplitUnitTest, WearRecoveryRetainsSplitAndTimeoutEndsIt, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto zoneId = AudioStreamSplitManager::GetSplitStatus().zoneId;
    device->deviceCategory_ = BT_UNWEAR_HEADPHONE;
    AudioStreamSplitManager::HandleDeviceInfoUpdated(*device, CATEGORY_UPDATE);
    auto unworn = AudioStreamSplitManager::GetSplitStatus();
    EXPECT_TRUE(unworn.unworn);
    EXPECT_EQ(unworn.zoneId, zoneId);
    device->deviceCategory_ = BT_HEADPHONE;
    AudioStreamSplitManager::HandleDeviceInfoUpdated(*device, CATEGORY_UPDATE);
    AudioStreamSplitManager::HandleWearTimeout(unworn.generation);
    EXPECT_FALSE(AudioStreamSplitManager::GetSplitStatus().unworn);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().zoneId, zoneId);
    device->deviceCategory_ = BT_UNWEAR_HEADPHONE;
    AudioStreamSplitManager::HandleDeviceInfoUpdated(*device, CATEGORY_UPDATE);
    AudioStreamSplitManager::HandleWearTimeout(AudioStreamSplitManager::GetSplitStatus().generation);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, MultipointSuspensionRetainsBinding, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto zoneId = AudioStreamSplitManager::GetSplitStatus().zoneId;
    device->connectState_ = SUSPEND_CONNECTED;
    AudioStreamSplitManager::HandleDeviceInfoUpdated(*device, CONNECTSTATE_UPDATE);
    EXPECT_TRUE(AudioStreamSplitManager::GetSplitStatus().suspended);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().zoneId, zoneId);
    device->connectState_ = CONNECTED;
    AudioStreamSplitManager::HandleDeviceInfoUpdated(*device, CONNECTSTATE_UPDATE);
    EXPECT_FALSE(AudioStreamSplitManager::GetSplitStatus().suspended);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().zoneId, zoneId);
}

HWTEST_F(AudioStreamSplitUnitTest, BluetoothSinkCallClosesSplitPathAndResumes, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto zoneId = AudioStreamSplitManager::GetSplitStatus().zoneId;
    AudioStreamSplitManager::HandleBluetoothSinkCallUpdated(true);
    auto paused = AudioStreamSplitManager::GetSplitStatus();
    EXPECT_TRUE(paused.phoneAsBtSinkInCall);
    EXPECT_EQ(paused.uid, SPLIT_TEST_UID);
    EXPECT_EQ(paused.zoneId, zoneId);
    EXPECT_TRUE(AudioZoneService::GetInstance().FetchOutputDevices(zoneId, STREAM_USAGE_MEDIA,
        SPLIT_TEST_UID, ROUTER_TYPE_NONE).empty());
    AudioStreamSplitManager::HandleBluetoothSinkCallUpdated(false);
    auto resumed = AudioStreamSplitManager::GetSplitStatus();
    EXPECT_FALSE(resumed.phoneAsBtSinkInCall);
    EXPECT_EQ(resumed.zoneId, zoneId);
    auto devices = AudioZoneService::GetInstance().FetchOutputDevices(zoneId, STREAM_USAGE_MEDIA,
        SPLIT_TEST_UID, ROUTER_TYPE_NONE);
    ASSERT_FALSE(devices.empty());
    EXPECT_TRUE(devices[0]->IsSameDeviceDesc(*device));
}

HWTEST_F(AudioStreamSplitUnitTest, SplitStartedDuringBluetoothSinkCallStaysClosed, TestSize.Level1)
{
    AudioStreamSplitManager::HandleBluetoothSinkCallUpdated(true);
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto state = AudioStreamSplitManager::GetSplitStatus();
    EXPECT_TRUE(state.phoneAsBtSinkInCall);
    EXPECT_TRUE(AudioZoneService::GetInstance().CheckZoneExist(state.zoneId));
    EXPECT_TRUE(AudioZoneService::GetInstance().FetchOutputDevices(state.zoneId, STREAM_USAGE_MEDIA,
        SPLIT_TEST_UID, ROUTER_TYPE_NONE).empty());
    AudioStreamSplitManager::HandleBluetoothSinkCallUpdated(false);
    EXPECT_FALSE(AudioZoneService::GetInstance().FetchOutputDevices(state.zoneId, STREAM_USAGE_MEDIA,
        SPLIT_TEST_UID, ROUTER_TYPE_NONE).empty());
}

HWTEST_F(AudioStreamSplitUnitTest, HearingAidConnectedRejectsAndStopsSplit, TestSize.Level1)
{
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP)), SUCCESS);
    auto zoneId = AudioStreamSplitManager::GetSplitStatus().zoneId;
    AudioStreamSplitManager::SetSplitSupported(false);
    EXPECT_FALSE(AudioStreamSplitManager::IsSplitSupported());
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
    EXPECT_FALSE(AudioZoneService::GetInstance().CheckZoneExist(zoneId));
    EXPECT_EQ(AudioStreamSplitManager::StartSplit(SECOND_TEST_UID,
        SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES)), ERR_NOT_SUPPORTED);
    AudioStreamSplitManager::SetSplitSupported(true);
    EXPECT_TRUE(AudioStreamSplitManager::IsSplitSupported());
    EXPECT_EQ(AudioStreamSplitManager::StartSplit(SECOND_TEST_UID, SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES)), SUCCESS);
}

HWTEST_F(AudioStreamSplitUnitTest, UnavailableZoneServiceDoesNotCreateSplit, TestSize.Level1)
{
    AudioZoneService::GetInstance().DeInit();
    EXPECT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID,
        SplitDevice(DEVICE_TYPE_WIRED_HEADPHONES)), ERR_OPERATION_FAILED);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, MediaSplitNeverPreemptsCallSplit, TestSize.Level1)
{
    auto callDevice = SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, callDevice, SplitType::CALL), SUCCESS);
    auto callZone = AudioStreamSplitManager::GetSplitStatus().zoneId;
    EXPECT_EQ(AudioStreamSplitManager::StartSplit(SECOND_TEST_UID, SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP)),
        DEVICE_CONFLICT_WITH_CALL_SPLIT);
    auto state = AudioStreamSplitManager::GetSplitStatus();
    EXPECT_EQ(state.splitType, SplitType::CALL);
    EXPECT_EQ(state.uid, SPLIT_TEST_UID);
    EXPECT_EQ(state.zoneId, callZone);
    EXPECT_TRUE(AudioZoneService::GetInstance().CheckZoneExist(callZone));
}

HWTEST_F(AudioStreamSplitUnitTest, CallSplitStillPreemptsMediaSplit, TestSize.Level1)
{
    auto mediaDevice = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, mediaDevice), SUCCESS);
    auto mediaZone = AudioStreamSplitManager::GetSplitStatus().zoneId;
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SECOND_TEST_UID, SplitDevice(DEVICE_TYPE_BLUETOOTH_SCO),
        SplitType::CALL), SUCCESS);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitType, SplitType::CALL);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().uid, SECOND_TEST_UID);
    EXPECT_FALSE(AudioZoneService::GetInstance().CheckZoneExist(mediaZone));
}

HWTEST_F(AudioStreamSplitUnitTest, OwnerReselectOfSplitEndpointIsNotConflict, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto zoneId = AudioStreamSplitManager::GetSplitStatus().zoneId;
    sptr<AudioRendererFilter> owner = new AudioRendererFilter();
    owner->uid = SPLIT_TEST_UID;
    owner->rendererInfo.streamUsage = STREAM_USAGE_MEDIA;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> selectedDesc = {device};
    int32_t splitResult = SUCCESS;
    EXPECT_EQ(AudioSelectInterfaceService::GetInstance().RefreshSelectedDeviceForSplit(
        owner, selectedDesc, splitResult), SUCCESS);
    EXPECT_EQ(splitResult, SUCCESS);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().zoneId, zoneId);
    // Another uid selecting the same endpoint still conflicts and ends the media split.
    sptr<AudioRendererFilter> other = new AudioRendererFilter();
    other->uid = SECOND_TEST_UID;
    other->rendererInfo.streamUsage = STREAM_USAGE_MEDIA;
    splitResult = SUCCESS;
    EXPECT_EQ(AudioSelectInterfaceService::GetInstance().RefreshSelectedDeviceForSplit(
        other, selectedDesc, splitResult), SUCCESS);
    EXPECT_EQ(splitResult, DEVICE_CONFLICT_WITH_STREAM_SPLIT);
    EXPECT_EQ(AudioStreamSplitManager::GetSplitStatus().splitDevice, nullptr);
}

HWTEST_F(AudioStreamSplitUnitTest, SplitEndpointCarriesSplitDeviceMark, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto state = AudioStreamSplitManager::GetSplitStatus();
    ASSERT_NE(state.splitDevice, nullptr);
    EXPECT_TRUE(state.splitDevice->isSplitDevice_);
    ASSERT_FALSE(state.boundDevices.empty());
    EXPECT_TRUE(state.boundDevices[0]->isSplitDevice_);
}

HWTEST_F(AudioStreamSplitUnitTest, SplitSyncsZoneDeviceInfo, TestSize.Level1)
{
    const std::string mac = "AA:BB:CC:DD:EE:01";
    // The connected list owns the descriptor instance that a zone reuses when the same device
    // is bound. It is refreshed on connect only, so it may still say the headset is in the case.
    auto connectedDevice = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    connectedDevice->macAddress_ = mac;
    connectedDevice->deviceCategory_ = BT_UNWEAR_HEADPHONE;
    AudioConnectedDevice::GetInstance().AddConnectedDevice(connectedDevice);
    ASSERT_FALSE(connectedDevice->isSupportSplit_);

    // The validated device describes the current state: the headset has been worn since connect.
    auto validatedDevice = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    validatedDevice->macAddress_ = mac;
    validatedDevice->deviceCategory_ = BT_HEADPHONE;
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, validatedDevice), SUCCESS);

    auto zoneDevices = AudioZoneService::GetInstance().GetAllOutputDevices(
        AudioStreamSplitManager::GetSplitStatus().zoneId);
    ASSERT_EQ(zoneDevices.size(), 1);
    // The zone and the pipe share the connected list instance, not the caller copy, so the
    // validated device info must have been pushed onto that instance.
    EXPECT_EQ(zoneDevices[0].get(), connectedDevice.get());
    EXPECT_EQ(zoneDevices[0]->deviceCategory_, BT_HEADPHONE);
    EXPECT_TRUE(zoneDevices[0]->isSupportSplit_);
    EXPECT_FALSE(zoneDevices[0]->isSplitDevice_);
    AudioConnectedDevice::GetInstance().DelConnectedDevice(LOCAL_NETWORK_ID,
        DEVICE_TYPE_BLUETOOTH_A2DP, mac, OUTPUT_DEVICE);
}

HWTEST_F(AudioStreamSplitUnitTest, ZoneDeviceInfoFollowsDeviceUpdates, TestSize.Level1)
{
    auto device = SplitDevice(DEVICE_TYPE_BLUETOOTH_A2DP);
    ASSERT_EQ(AudioStreamSplitManager::StartSplit(SPLIT_TEST_UID, device), SUCCESS);
    auto zoneId = AudioStreamSplitManager::GetSplitStatus().zoneId;

    auto categoryUpdate = std::make_shared<AudioDeviceDescriptor>(*device);
    categoryUpdate->deviceCategory_ = BT_UNWEAR_HEADPHONE;
    AudioStreamDeviceChangeReasonExt reason{AudioStreamDeviceChangeReasonExt::ExtEnum::UNKNOWN};
    EXPECT_TRUE(AudioZoneService::GetInstance().UpdateDevicesListInfo(categoryUpdate, CATEGORY_UPDATE, reason));

    // A device update must reach the zone instance the pipe routes with, including the
    // capability derived from the updated fields.
    auto zoneDevices = AudioZoneService::GetInstance().GetAllOutputDevices(zoneId);
    ASSERT_EQ(zoneDevices.size(), 1);
    EXPECT_EQ(zoneDevices[0]->deviceCategory_, BT_UNWEAR_HEADPHONE);
    EXPECT_FALSE(zoneDevices[0]->isSupportSplit_);
}
} // namespace AudioStandard
} // namespace OHOS
