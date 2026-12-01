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

#include "audio_policy_server_extended_test.h"
#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"
#include <chrono>
#include "stream_flag_info.h"

#ifdef FEATURE_MULTIMODALINPUT_INPUT
#include "input_manager.h"
#endif

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

void GetPermission()
{
    constexpr int perNum = 10;
    const char *perms[perNum] = {
        "ohos.permission.MICROPHONE",
        "ohos.permission.MANAGE_INTELLIGENT_VOICE",
        "ohos.permission.MANAGE_AUDIO_CONFIG",
        "ohos.permission.MICROPHONE_CONTROL",
        "ohos.permission.MODIFY_AUDIO_SETTINGS",
        "ohos.permission.ACCESS_NOTIFICATION_POLICY",
        "ohos.permission.USE_BLUETOOTH",
        "ohos.permission.CAPTURE_VOICE_DOWNLINK_AUDIO",
        "ohos.permission.RECORD_VOICE_CALL",
        "ohos.permission.MANAGE_SYSTEM_AUDIO_EFFECTS",
    };

    NativeTokenInfoParams infoInstance = {
        .dcapsNum = 0,
        .permsNum = 10,
        .aclsNum = 0,
        .dcaps = nullptr,
        .perms = perms,
        .acls = nullptr,
        .processName = "audio_unit_test",
        .aplStr = "system_basic",
    };
    uint64_t tokenId = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId);
    OHOS::Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
}

class RemoteObjectTestStub : public IRemoteObject {
public:
    RemoteObjectTestStub() : IRemoteObject(u"IRemoteObject") {}
    int32_t GetObjectRefCount() { return 0; };
    int SendRequest(uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option) { return 0; };
    bool AddDeathRecipient(const sptr<DeathRecipient> &recipient) { return true; };
    bool RemoveDeathRecipient(const sptr<DeathRecipient> &recipient) { return true; };
    int Dump(int fd, const std::vector<std::u16string> &args) { return 0; };

    DECLARE_INTERFACE_DESCRIPTOR(u"RemoteObjectTestStub");
};

void AudioPolicyServerUnitTest::SetUpTestCase(void)
{
    GetPermission();
}

void AudioPolicyServerUnitTest::TearDownTestCase(void) {}
void AudioPolicyServerUnitTest::SetUp(void)
{
    audioPolicyServer_ = std::make_shared<AudioPolicyServer>(systemAbilityId_, runOnCreate_);
}

void AudioPolicyServerUnitTest::TearDown(void)
{
    audioPolicyServer_ = nullptr;
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_001
* @tc.desc  : Test OnAddSystemAbility.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_001, TestSize.Level4)
{
    int32_t systemAbilityId = BACKGROUND_TASK_MANAGER_SERVICE_ID;
    std::string deviceId = "test_device_id";
    audioPolicyServer_->OnAddSystemAbility(systemAbilityId, deviceId);
    EXPECT_TRUE(audioPolicyServer_->audioBackgroundManager_.backgroundTaskListener_ != nullptr);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_002
* @tc.desc  : Test RegisterDefaultVolumeTypeListener.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_002, TestSize.Level4)
{
    audioPolicyServer_->interruptService_.reset();
    audioPolicyServer_->RegisterDefaultVolumeTypeListener();
    EXPECT_TRUE(audioPolicyServer_->interruptService_ == nullptr);
}

constexpr int32_t TEST_DEVICE_ID = 1001;
static AudioDeviceDescriptor& CurrentActiveDevice()
{
    auto descs = AudioRouterSelectStrategy::GetInstance().GetCurrentOutputDevice(SYSTEM_UID);
    auto desc = descs.empty() || !descs.back() ? make_shared<AudioDeviceDescriptor>() : descs.back();
    if (desc->deviceId_ == 0) {
        desc->deviceId_ = TEST_DEVICE_ID;
        AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
        AudioRouterSelectStrategy::GetInstance().UpdateCurrentOutputDevice(SYSTEM_UID, {desc});
    }
    desc = AudioDeviceManager::GetAudioDeviceManager().FindConnectedDeviceById(desc->deviceId_);
    return *desc;
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_003
* @tc.desc  : Test ChangeVolumeOnVoiceAssistant.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_003, TestSize.Level4)
{
    const std::string testMac = "11:22:33:44:55:66";
    AudioActiveDevice::GetInstance().AddActiveBtDevice(testMac);
    bool isEnable = true;
    AudioAdapterManager::GetInstance().SetAbsVolumeScene(testMac, isEnable, 0);
    AudioStreamType streamInFocus = AudioStreamType::STREAM_VOICE_ASSISTANT;
    CurrentActiveDevice().deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    CurrentActiveDevice().macAddress_ = testMac;
    audioPolicyServer_->ChangeVolumeOnVoiceAssistant(streamInFocus);
    EXPECT_EQ(streamInFocus, AudioStreamType::STREAM_MUSIC);

    isEnable = false;
    AudioAdapterManager::GetInstance().SetAbsVolumeScene(testMac, isEnable, 0);
    streamInFocus = AudioStreamType::STREAM_VOICE_ASSISTANT;
    audioPolicyServer_->ChangeVolumeOnVoiceAssistant(streamInFocus);
    EXPECT_EQ(streamInFocus, AudioStreamType::STREAM_VOICE_ASSISTANT);

    CurrentActiveDevice().deviceType_ = DEVICE_TYPE_NEARLINK;
    audioPolicyServer_->ChangeVolumeOnVoiceAssistant(streamInFocus);
    EXPECT_EQ(streamInFocus, AudioStreamType::STREAM_MUSIC);

    streamInFocus = AudioStreamType::STREAM_ALARM;
    audioPolicyServer_->ChangeVolumeOnVoiceAssistant(streamInFocus);
    EXPECT_EQ(streamInFocus, AudioStreamType::STREAM_ALARM);
    AudioActiveDevice::GetInstance().RemoveActiveBtDevice(testMac);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_ChangeVolumeOnVoiceAssistant_001
* @tc.desc  : Test ChangeVolumeOnVoiceAssistant: non-VOICE_ASSISTANT stream unchanged (early return).
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_ChangeVolumeOnVoiceAssistant_001, TestSize.Level1)
{
    CurrentActiveDevice().deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    AudioStreamType streamInFocus = AudioStreamType::STREAM_ALARM;
    audioPolicyServer_->ChangeVolumeOnVoiceAssistant(streamInFocus);
    EXPECT_EQ(streamInFocus, AudioStreamType::STREAM_ALARM);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_ChangeVolumeOnVoiceAssistant_002
* @tc.desc  : Test ChangeVolumeOnVoiceAssistant: A2DP + absVolume -> STREAM_MUSIC.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_ChangeVolumeOnVoiceAssistant_002, TestSize.Level1)
{
    const std::string testMac = "11:22:33:44:55:66";
    AudioActiveDevice::GetInstance().AddActiveBtDevice(testMac);
    AudioAdapterManager::GetInstance().SetAbsVolumeScene(testMac, true, 0);
    CurrentActiveDevice().deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    AudioStreamType streamInFocus = AudioStreamType::STREAM_VOICE_ASSISTANT;
    audioPolicyServer_->ChangeVolumeOnVoiceAssistant(streamInFocus);
    EXPECT_EQ(streamInFocus, AudioStreamType::STREAM_MUSIC);
    AudioAdapterManager::GetInstance().SetAbsVolumeScene(testMac, false, 0);
    AudioActiveDevice::GetInstance().RemoveActiveBtDevice(testMac);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_ChangeVolumeOnVoiceAssistant_003
* @tc.desc  : Test ChangeVolumeOnVoiceAssistant: A2DP without absVolume -> unchanged.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_ChangeVolumeOnVoiceAssistant_003, TestSize.Level1)
{
    const std::string testMac = "11:22:33:44:55:66";
    AudioActiveDevice::GetInstance().AddActiveBtDevice(testMac);
    AudioAdapterManager::GetInstance().SetAbsVolumeScene(testMac, false, 0);
    CurrentActiveDevice().deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    AudioStreamType streamInFocus = AudioStreamType::STREAM_VOICE_ASSISTANT;
    audioPolicyServer_->ChangeVolumeOnVoiceAssistant(streamInFocus);
    EXPECT_EQ(streamInFocus, AudioStreamType::STREAM_VOICE_ASSISTANT);
    AudioActiveDevice::GetInstance().RemoveActiveBtDevice(testMac);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_ChangeVolumeOnVoiceAssistant_004
* @tc.desc  : Test ChangeVolumeOnVoiceAssistant: NEARLINK + sleVoiceFlag false -> STREAM_MUSIC.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_ChangeVolumeOnVoiceAssistant_004, TestSize.Level1)
{
    CurrentActiveDevice().deviceType_ = DEVICE_TYPE_NEARLINK;
    audioPolicyServer_->sleVoiceFlagFromNearlink_ = false;
    AudioStreamType streamInFocus = AudioStreamType::STREAM_VOICE_ASSISTANT;
    audioPolicyServer_->ChangeVolumeOnVoiceAssistant(streamInFocus);
    EXPECT_EQ(streamInFocus, AudioStreamType::STREAM_MUSIC);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_ChangeVolumeOnVoiceAssistant_005
* @tc.desc  : Test ChangeVolumeOnVoiceAssistant: NEARLINK + sleVoiceFlag true -> STREAM_VOICE_CALL.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_ChangeVolumeOnVoiceAssistant_005, TestSize.Level1)
{
    CurrentActiveDevice().deviceType_ = DEVICE_TYPE_NEARLINK;
    audioPolicyServer_->sleVoiceFlagFromNearlink_ = true;
    AudioStreamType streamInFocus = AudioStreamType::STREAM_VOICE_ASSISTANT;
    audioPolicyServer_->ChangeVolumeOnVoiceAssistant(streamInFocus);
    EXPECT_EQ(streamInFocus, AudioStreamType::STREAM_VOICE_CALL);
    audioPolicyServer_->sleVoiceFlagFromNearlink_ = false;
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_SetSleVoiceStatusFlag_001
* @tc.desc  : Test SetSleVoiceStatusFlag with NEARLINK SA uid saves flag.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_SetSleVoiceStatusFlag_001, TestSize.Level1)
{
    int32_t selfUid = getuid();
    setuid(7030); // UID_NEARLINK_SA
    int32_t ret = audioPolicyServer_->SetSleVoiceStatusFlag(true);
    setuid(selfUid);
    EXPECT_NE(ret, ERR_PERMISSION_DENIED);
    EXPECT_TRUE(audioPolicyServer_->sleVoiceFlagFromNearlink_);
    audioPolicyServer_->sleVoiceFlagFromNearlink_ = false;
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_SetSleVoiceStatusFlag_002
* @tc.desc  : Test SetSleVoiceStatusFlag with non-allowed uid is denied and flag unchanged.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_SetSleVoiceStatusFlag_002, TestSize.Level1)
{
    int32_t selfUid = getuid();
    setuid(9999); // non-allowed uid
    int32_t ret = audioPolicyServer_->SetSleVoiceStatusFlag(true);
    setuid(selfUid);
    EXPECT_EQ(ret, ERR_PERMISSION_DENIED);
    EXPECT_FALSE(audioPolicyServer_->sleVoiceFlagFromNearlink_);
}

#ifdef FEATURE_MULTIMODALINPUT_INPUT
/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_004
* @tc.desc  : Test RegisterVolumeKeyEvents.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_004, TestSize.Level4)
{
    int32_t keyType = OHOS::MMI::KeyEvent::KEYCODE_MUTE;
    int32_t ret = audioPolicyServer_->RegisterVolumeKeyEvents(keyType);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);
}
#endif

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_005
* @tc.desc  : Test CreateRendererClient.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_005, TestSize.Level4)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();
    audioPolicyServer_->eventEntry_ = audioPolicyServer_->coreService_->GetEventEntry();
    audioPolicyServer_->eventEntry_->NotifyServiceReady();

    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    StreamFlagInfo flagInfo;
    flagInfo.audioFlag = 1;
    uint32_t sessionId = 1;
    std::string networkId = "";
    audioPolicyServer_->CreateRendererClient(streamDesc, flagInfo, sessionId, networkId);
    EXPECT_EQ(streamDesc->bundleName_, "");
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_006
* @tc.desc  : Test RegisterTracker.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_006, TestSize.Level4)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();
    audioPolicyServer_->eventEntry_ = audioPolicyServer_->coreService_->GetEventEntry();

    int32_t modeIn = static_cast<int32_t>(AudioMode::AUDIO_MODE_PLAYBACK);
    AudioStreamChangeInfo streamChangeInfoIn;
    EXPECT_EQ(audioPolicyServer_->RegisterTracker(modeIn, streamChangeInfoIn, nullptr), ERR_INVALID_PARAM);

    modeIn = static_cast<int32_t>(AudioMode::AUDIO_MODE_RECORD);
    EXPECT_EQ(audioPolicyServer_->RegisterTracker(modeIn, streamChangeInfoIn, nullptr), ERR_INVALID_PARAM);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_007
* @tc.desc  : Test UpdateTracker.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_007, TestSize.Level4)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();
    audioPolicyServer_->eventEntry_ = audioPolicyServer_->coreService_->GetEventEntry();

    int32_t modeIn = static_cast<int32_t>(AudioMode::AUDIO_MODE_RECORD);
    AudioStreamChangeInfo streamChangeInfoIn;
    EXPECT_EQ(audioPolicyServer_->UpdateTracker(modeIn, streamChangeInfoIn), SUCCESS);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_008
* @tc.desc  : Test RegisterClientDeathRecipient.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_008, TestSize.Level4)
{
    sptr<IRemoteObject> object = new RemoteObjectTestStub();
    AudioPolicyServer::DeathRecipientId id = AudioPolicyServer::DeathRecipientId::TRACKER_CLIENT;
    audioPolicyServer_->RegisterClientDeathRecipient(object, id);

    pid_t pid = IPCSkeleton::GetCallingPid();
    audioPolicyServer_->clientDiedListenerState_.push_back(pid);
    audioPolicyServer_->RegisterClientDeathRecipient(object, id);

    id = AudioPolicyServer::DeathRecipientId::LISTENER_CLIENT;
    audioPolicyServer_->RegisterClientDeathRecipient(object, id);

    audioPolicyServer_->clientDiedListenerState_.clear();
    audioPolicyServer_->RegisterClientDeathRecipient(object, id);
    EXPECT_TRUE(audioPolicyServer_->clientDiedListenerState_.empty());
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_009
* @tc.desc  : Test RegisteredStreamListenerClientDied.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_009, TestSize.Level4)
{
    audioPolicyServer_->interruptService_ = std::make_shared<AudioInterruptService>();
    audioPolicyServer_->audioPolicyServerHandler_ = DelayedSingleton<AudioPolicyServerHandler>::GetInstance();
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();
    audioPolicyServer_->eventEntry_ = audioPolicyServer_->coreService_->GetEventEntry();

    pid_t pid = 1;
    pid_t uid = 1;
    audioPolicyServer_->lastMicMuteSettingPid_ = 0;
    EXPECT_NO_THROW(audioPolicyServer_->RegisteredStreamListenerClientDied(pid, uid));

    audioPolicyServer_->interruptService_.reset();
    audioPolicyServer_->audioPolicyServerHandler_.reset();
    audioPolicyServer_->lastMicMuteSettingPid_ = pid;
    EXPECT_NO_THROW(audioPolicyServer_->RegisteredStreamListenerClientDied(pid, uid));
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_010
* @tc.desc  : Test PermStateChangeCallback.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_010, TestSize.Level4)
{
    Security::AccessToken::PermStateChangeScope scopeInfo;
    sptr<AudioPolicyServer> server = new AudioPolicyServer(systemAbilityId_, runOnCreate_);
    auto callback = std::make_shared<AudioPolicyServer::PerStateChangeCbCustomizeCallback>(scopeInfo, server);
    Security::AccessToken::PermStateChangeInfo result;
    EXPECT_NO_THROW(callback->PermStateChangeCallback(result));

    bool targetMuteState = true;
    uint32_t targetTokenId = 1;
    int32_t appUid = 1;
    EXPECT_NO_THROW(callback->UpdateMicPrivacyByCapturerState(targetMuteState, targetTokenId, appUid));
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_011
* @tc.desc  : Test UnsetAvailableDeviceChangeCallback.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_011, TestSize.Level4)
{
    audioPolicyServer_->audioPolicyServerHandler_ = DelayedSingleton<AudioPolicyServerHandler>::GetInstance();

    int32_t clientId = 1;
    int32_t usage = static_cast<int32_t>(AudioDeviceUsage::MEDIA_OUTPUT_DEVICES);
    EXPECT_EQ(audioPolicyServer_->UnsetAvailableDeviceChangeCallback(clientId, usage), SUCCESS);

    audioPolicyServer_->audioPolicyServerHandler_.reset();
    EXPECT_EQ(audioPolicyServer_->UnsetAvailableDeviceChangeCallback(clientId, usage), SUCCESS);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_012
* @tc.desc  : Test SendVolumeKeyEventToRssWhenAccountsChanged.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_012, TestSize.Level4)
{
    audioPolicyServer_->audioPolicyServerHandler_ = DelayedSingleton<AudioPolicyServerHandler>::GetInstance();
    EXPECT_NO_THROW(audioPolicyServer_->SendVolumeKeyEventToRssWhenAccountsChanged());

    audioPolicyServer_->audioPolicyServerHandler_.reset();
    EXPECT_NO_THROW(audioPolicyServer_->SendVolumeKeyEventToRssWhenAccountsChanged());
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_013
* @tc.desc  : Test SetAudioSessionScene.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_013, TestSize.Level4)
{
    audioPolicyServer_->interruptService_ = std::make_shared<AudioInterruptService>();
    int32_t audioSessionScene = static_cast<int32_t>(AudioSessionScene::MEDIA);
    EXPECT_EQ(audioPolicyServer_->SetAudioSessionScene(audioSessionScene), SUCCESS);

    audioPolicyServer_->interruptService_.reset();
    EXPECT_EQ(audioPolicyServer_->SetAudioSessionScene(audioSessionScene), ERR_UNKNOWN);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_014
* @tc.desc  : Test GetDefaultOutputDevice.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_014, TestSize.Level4)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();
    audioPolicyServer_->eventEntry_ = audioPolicyServer_->coreService_->GetEventEntry();

    int32_t deviceType = static_cast<int32_t>(DeviceType::DEVICE_TYPE_NONE);
    EXPECT_EQ(audioPolicyServer_->GetDefaultOutputDevice(deviceType), SUCCESS);

    audioPolicyServer_->eventEntry_.reset();
    EXPECT_EQ(audioPolicyServer_->GetDefaultOutputDevice(deviceType), ERR_UNKNOWN);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_016
* @tc.desc  : Test IsAllowedPlayback.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_016, TestSize.Level4)
{
    int32_t uid = 1;
    int32_t pid = 1;
    uint32_t sessionId = 1;
    bool isAllowed = false;
    int32_t streamUsage = 1;
    bool silentControl = false;
    EXPECT_EQ(audioPolicyServer_->IsAllowedPlayback(uid, pid, sessionId, streamUsage,
        isAllowed, silentControl), SUCCESS);

    streamUsage = static_cast<int32_t>(StreamUsage::STREAM_USAGE_MAX) + 1;
    EXPECT_EQ(audioPolicyServer_->IsAllowedPlayback(uid, pid, sessionId, streamUsage,
        isAllowed, silentControl), ERR_NOT_SUPPORTED);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_017
* @tc.desc  : Test SetCallbackStreamUsageInfo.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_017, TestSize.Level4)
{
    audioPolicyServer_->audioPolicyServerHandler_ = DelayedSingleton<AudioPolicyServerHandler>::GetInstance();
    std::set<int32_t> streamUsages = {static_cast<int32_t>(StreamUsage::STREAM_USAGE_MEDIA),
        static_cast<int32_t>(StreamUsage::STREAM_USAGE_ALARM)};
    EXPECT_EQ(audioPolicyServer_->SetCallbackStreamUsageInfo(streamUsages), SUCCESS);

    audioPolicyServer_->audioPolicyServerHandler_.reset();
    EXPECT_EQ(audioPolicyServer_->SetCallbackStreamUsageInfo(streamUsages), AUDIO_ERR);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_018
* @tc.desc  : Test ShouldNotifyForLegacyVolume.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_018, TestSize.Level4)
{
    VolumeUtils::SetLegacyVolumeNotificationLevel(-1);
    EXPECT_FALSE(audioPolicyServer_->audioVolumeManager_.ShouldNotifyForLegacyVolume(15));
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_019
* @tc.desc  : Test ShouldNotifyForLegacyVolume with unchecked state.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_019, TestSize.Level4)
{
    VolumeUtils::SetLegacyVolumeNotificationLevel(5);
    audioPolicyServer_->audioVolumeManager_.audioPolicyManager_.SetLegacyHighVolumeCheckTime(0);
    EXPECT_TRUE(audioPolicyServer_->audioVolumeManager_.ShouldNotifyForLegacyVolume(10));
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: AudioPolicyServer_020
* @tc.desc  : Test ShouldNotifyForLegacyVolume with checked state.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_020, TestSize.Level4)
{
    VolumeUtils::SetLegacyVolumeNotificationLevel(5);
    int64_t currentTime = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    audioPolicyServer_->audioVolumeManager_.audioPolicyManager_.SetLegacyHighVolumeCheckTime(currentTime);
    EXPECT_TRUE(audioPolicyServer_->audioVolumeManager_.ShouldNotifyForLegacyVolume(10));
}

/**
* @tc.name  : Test AudioPolicyServer IsDeviceSupportLoopback.
* @tc.number: AudioPolicyServer_IsDeviceSupportLoopback_003
* @tc.desc  : Test IsDeviceSupportLoopback with unsupported device type.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_IsDeviceSupportLoopback_003, TestSize.Level1)
{
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    bool result = audioPolicyServer_->IsDeviceSupportLoopback(device);
    device->deviceType_ = DEVICE_TYPE_USB_HEADSET;
    result = audioPolicyServer_->IsDeviceSupportLoopback(device);
    device->deviceType_ = DEVICE_TYPE_SPEAKER;
    result = audioPolicyServer_->IsDeviceSupportLoopback(device);
    EXPECT_FALSE(result);
}

/**
* @tc.name  : Test AudioPolicyServer GetLoopbackSupportedDevicePairs.
* @tc.number: AudioPolicyServer_GetLoopbackSupportedDevicePairs_001
* @tc.desc  : Test GetLoopbackSupportedDevicePairs with empty devices.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_GetLoopbackSupportedDevicePairs_001, TestSize.Level1)
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> inputDevices;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> outputDevices;
    int32_t ret = ERROR;
    int32_t result = audioPolicyServer_->GetLoopbackSupportedDevicePairs(inputDevices, outputDevices, ret);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_EQ(ret, ERROR);
}

/**
* @tc.name  : Test AudioPolicyServer GetLoopbackSupportedDevicePairs.
* @tc.number: AudioPolicyServer_GetLoopbackSupportedDevicePairs_002
* @tc.desc  : Test GetLoopbackSupportedDevicePairs with normal case.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_GetLoopbackSupportedDevicePairs_002, TestSize.Level2)
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> inputDevices;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> outputDevices;
    int32_t ret = ERROR;
    auto result = audioPolicyServer_->GetLoopbackSupportedDevicePairs(inputDevices, outputDevices, ret);
    EXPECT_EQ(result, SUCCESS);
}

/**
* @tc.name  : Test AudioPolicyServer GetLoopbackPreferredDevicePair.
* @tc.number: AudioPolicyServer_GetLoopbackPreferredDevicePair_002
* @tc.desc  : Test GetLoopbackPreferredDevicePair with no supported output device.
*/
HWTEST_F(AudioPolicyServerUnitTest, AudioPolicyServer_GetLoopbackPreferredDevicePair_002, TestSize.Level2)
{
    std::shared_ptr<AudioDeviceDescriptor> inputDevice;
    std::shared_ptr<AudioDeviceDescriptor> outputDevice;
    int32_t ret = SUCCESS;
    int32_t result = audioPolicyServer_->GetLoopbackPreferredDevicePair(false, inputDevice, outputDevice, ret);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_EQ(ret, ERR_DEVICE_NOT_SUPPORTED);
}

/**
 * @tc.name  : GetActiveStreamRendererInfosForDevice_HigherPriorityStream
 * @tc.number: GetActiveStreamRendererInfosForDevice_001
 * @tc.desc  : Test GetActiveStreamRendererInfosForDevice with voice communication stream on matching device
 */
HWTEST_F(AudioPolicyServerUnitTest, GetActiveStreamRendererInfosForDevice_HigherPriorityStream, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    deviceDesc->networkId_ = LOCAL_NETWORK_ID;

    auto streamDevice = std::make_shared<AudioDeviceDescriptor>();
    streamDevice->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDevice->networkId_ = LOCAL_NETWORK_ID;

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->streamStatus_ = AudioStreamStatus::STREAM_STATUS_STARTED;
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    streamDesc->rendererInfo_.contentType = CONTENT_TYPE_SPEECH;
    streamDesc->AddNewDevice(streamDevice);

    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    pipeInfo->pipeRole_ = PIPE_ROLE_OUTPUT;
    pipeInfo->streamDescriptors_.push_back(streamDesc);

    audioPolicyServer_->coreService_->pipeManager_->curPipeList_.push_back(pipeInfo);

    std::vector<AudioRendererInfo> rendererInfos;
    auto ret = audioPolicyServer_->coreService_->GetActiveStreamRendererInfosForDevice(deviceDesc, rendererInfos);
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_EQ(rendererInfos.size(), 1);
    EXPECT_EQ(rendererInfos[0].streamUsage, STREAM_USAGE_VOICE_COMMUNICATION);

    audioPolicyServer_->coreService_->pipeManager_->curPipeList_.pop_back();
}

/**
 * @tc.name  : GetActiveStreamRendererInfosForDevice_LowerPriorityStream
 * @tc.number: GetActiveStreamRendererInfosForDevice_002
 * @tc.desc  : Test GetActiveStreamRendererInfosForDevice with notification stream on matching device
 */
HWTEST_F(AudioPolicyServerUnitTest, GetActiveStreamRendererInfosForDevice_LowerPriorityStream, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    deviceDesc->networkId_ = LOCAL_NETWORK_ID;

    auto streamDevice = std::make_shared<AudioDeviceDescriptor>();
    streamDevice->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDevice->networkId_ = LOCAL_NETWORK_ID;

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->streamStatus_ = AudioStreamStatus::STREAM_STATUS_STARTED;
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_NOTIFICATION;
    streamDesc->rendererInfo_.contentType = CONTENT_TYPE_PROMPT;
    streamDesc->AddNewDevice(streamDevice);

    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    pipeInfo->pipeRole_ = PIPE_ROLE_OUTPUT;
    pipeInfo->streamDescriptors_.push_back(streamDesc);

    audioPolicyServer_->coreService_->pipeManager_->curPipeList_.push_back(pipeInfo);

    std::vector<AudioRendererInfo> rendererInfos;
    auto ret = audioPolicyServer_->coreService_->GetActiveStreamRendererInfosForDevice(deviceDesc, rendererInfos);
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_EQ(rendererInfos.size(), 1);
    EXPECT_EQ(rendererInfos[0].streamUsage, STREAM_USAGE_NOTIFICATION);

    audioPolicyServer_->coreService_->pipeManager_->curPipeList_.pop_back();
}

/**
 * @tc.name  : GetActiveStreamRendererInfosForDevice_NoMatchingStream
 * @tc.number: GetActiveStreamRendererInfosForDevice_003
 * @tc.desc  : Test GetActiveStreamRendererInfosForDevice returns empty when no stream matches device
 */
HWTEST_F(AudioPolicyServerUnitTest, GetActiveStreamRendererInfosForDevice_NoMatchingStream, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    deviceDesc->networkId_ = LOCAL_NETWORK_ID;

    auto streamDevice = std::make_shared<AudioDeviceDescriptor>();
    streamDevice->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDevice->networkId_ = LOCAL_NETWORK_ID;

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->streamStatus_ = AudioStreamStatus::STREAM_STATUS_STARTED;
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    streamDesc->rendererInfo_.contentType = CONTENT_TYPE_SPEECH;
    streamDesc->AddNewDevice(streamDevice);

    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    pipeInfo->pipeRole_ = PIPE_ROLE_OUTPUT;
    pipeInfo->streamDescriptors_.push_back(streamDesc);

    audioPolicyServer_->coreService_->pipeManager_->curPipeList_.push_back(pipeInfo);

    std::vector<AudioRendererInfo> rendererInfos;
    auto ret = audioPolicyServer_->coreService_->GetActiveStreamRendererInfosForDevice(deviceDesc, rendererInfos);
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_TRUE(rendererInfos.empty());

    audioPolicyServer_->coreService_->pipeManager_->curPipeList_.pop_back();
}

/**
 * @tc.name  : GetActiveStreamRendererInfosForDevice_NullDeviceDesc
 * @tc.number: GetActiveStreamRendererInfosForDevice_004
 * @tc.desc  : Test GetActiveStreamRendererInfosForDevice returns error when deviceDesc is nullptr
 */
HWTEST_F(AudioPolicyServerUnitTest, GetActiveStreamRendererInfosForDevice_NullDeviceDesc, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    std::vector<AudioRendererInfo> rendererInfos;
    auto ret = audioPolicyServer_->coreService_->GetActiveStreamRendererInfosForDevice(nullptr, rendererInfos);
    EXPECT_EQ(ret, ERR_NULL_POINTER);
}

/**
 * @tc.name  : GetAppBackGroundState_PermissionDenied
 * @tc.number: GetAppBackGroundState_001
 * @tc.desc  : Test permission denied when callingUid != MEDIA_SERVICE_UID and pid != callingPid
 */
HWTEST_F(AudioPolicyServerUnitTest, GetAppBackGroundState_PermissionDenied, TestSize.Level1)
{
    int32_t TEST_INVALID_PID = 0;
    bool isBack = false;
    int32_t result = audioPolicyServer_->GetAppBackGroundState(TEST_INVALID_PID, isBack);
    EXPECT_EQ(result, ERR_PERMISSION_DENIED);
}

/**
 * @tc.name  : GetAppBackGroundState_PidMatchesCallingUid
 * @tc.number: GetAppBackGroundState_002
 * @tc.desc  : Test bypassing permission check when uid == MEDIA_SERVICE_UID
 */
HWTEST_F(AudioPolicyServerUnitTest, GetAppBackGroundState_PidMatchesCallingUid, TestSize.Level1)
{
    int32_t selfUid = getuid();
    setuid(1041);
    bool isBack = false;
    int32_t callingPid = IPCSkeleton::GetCallingPid();
    int32_t result = audioPolicyServer_->GetAppBackGroundState(callingPid, isBack);
    EXPECT_NE(result, ERR_PERMISSION_DENIED);
    setuid(selfUid);
}

/**
 * @tc.name  : GetAppBackGroundState_PidMatchesCallingPid
 * @tc.number: GetAppBackGroundState_003
 * @tc.desc  : Test bypassing permission check when pid == callingPid
 */
HWTEST_F(AudioPolicyServerUnitTest, GetAppBackGroundState_PidMatchesCallingPid, TestSize.Level1)
{
    bool isBack = false;
    int32_t callingPid = getpid();
    int32_t result = audioPolicyServer_->GetAppBackGroundState(callingPid, isBack);
    EXPECT_NE(result, ERR_PERMISSION_DENIED);
}

/**
* @tc.name  : Test AudioPolicyServer.
* @tc.number: SetAudioSceneInternal_002
* @tc.desc  : Test SetAudioSceneInternal with isInternal false.
*/
HWTEST_F(AudioPolicyServerUnitTest, SetAudioSceneInternal_002, TestSize.Level4)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();
    audioPolicyServer_->eventEntry_ = audioPolicyServer_->coreService_->GetEventEntry();
    int32_t ret = audioPolicyServer_->SetAudioSceneInternal(AUDIO_SCENE_PHONE_CALL, 1, 1, false);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test AudioPolicyServer.
 * @tc.number: CheckScoState_001
 * @tc.desc  : Test CheckScoState with null streamDesc and forceUpdate=true does not crash.
 */
HWTEST_F(AudioPolicyServerUnitTest, CheckScoState_001, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = nullptr;
    EXPECT_NO_THROW(audioPolicyServer_->coreService_->CheckScoState(streamDesc, true));
}

/**
 * @tc.name  : Test AudioPolicyServer.
 * @tc.number: CheckScoState_002
 * @tc.desc  : Test CheckScoState when !forceUpdate and scene is voice-call related.
 */
HWTEST_F(AudioPolicyServerUnitTest, CheckScoState_002, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    auto &sm = AudioSceneManager::GetInstance();
    auto backupScene = sm.audioScene_;
    sm.audioScene_ = AUDIO_SCENE_PHONE_CALL;

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->streamStatus_ = STREAM_STATUS_STARTED;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;

    EXPECT_NO_THROW(audioPolicyServer_->coreService_->CheckScoState(streamDesc, false));

    sm.audioScene_ = backupScene;
}

/**
 * @tc.name  : Test AudioPolicyServer.
 * @tc.number: CheckScoState_003
 * @tc.desc  : Test CheckScoState skips SCO update when forceUpdate=true and stream is not started
 *             with BLUETOOTH_SCO device selected (the skipUpdateScoState guard).
 */
HWTEST_F(AudioPolicyServerUnitTest, CheckScoState_003, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    auto &sm = AudioSceneManager::GetInstance();
    auto backupScene = sm.audioScene_;
    sm.audioScene_ = AUDIO_SCENE_DEFAULT;

    auto &dm = AudioDeviceManager::GetAudioDeviceManager();
    auto backupDevices = dm.connectedDevices_;
    auto scoDev = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_SCO, OUTPUT_DEVICE);
    scoDev->connectState_ = CONNECTED;
    dm.connectedDevices_ = {scoDev};

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->streamStatus_ = STREAM_STATUS_NEW;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    auto device = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_SCO, OUTPUT_DEVICE);
    streamDesc->newDeviceDescs_.push_back(device);

    EXPECT_NO_THROW(audioPolicyServer_->coreService_->CheckScoState(streamDesc, true));

    dm.connectedDevices_ = backupDevices;
    sm.audioScene_ = backupScene;
}

/**
 * @tc.name  : Test AudioPolicyServer.
 * @tc.number: CheckScoState_004
 * @tc.desc  : Test CheckScoState proceeds with SCO update when forceUpdate=true and stream is started
 *             with BLUETOOTH_SCO device (skipUpdateScoState is false).
 */
HWTEST_F(AudioPolicyServerUnitTest, CheckScoState_004, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    auto &sm = AudioSceneManager::GetInstance();
    auto backupScene = sm.audioScene_;
    sm.audioScene_ = AUDIO_SCENE_DEFAULT;

    auto &dm = AudioDeviceManager::GetAudioDeviceManager();
    auto backupDevices = dm.connectedDevices_;
    auto scoDev = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_SCO, OUTPUT_DEVICE);
    scoDev->connectState_ = CONNECTED;
    dm.connectedDevices_ = {scoDev};

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->streamStatus_ = STREAM_STATUS_STARTED;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    auto device = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_SCO, OUTPUT_DEVICE);
    streamDesc->newDeviceDescs_.push_back(device);

    EXPECT_NO_THROW(audioPolicyServer_->coreService_->CheckScoState(streamDesc, true));

    dm.connectedDevices_ = backupDevices;
    sm.audioScene_ = backupScene;
}

/**
 * @tc.name  : Test AudioPolicyServer.
 * @tc.number: CheckScoState_005
 * @tc.desc  : Test CheckScoState does not skip SCO update when forceUpdate=true and stream is not
 *             started but device is not BLUETOOTH_SCO (skipUpdateScoState is false).
 */
HWTEST_F(AudioPolicyServerUnitTest, CheckScoState_005, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    auto &sm = AudioSceneManager::GetInstance();
    auto backupScene = sm.audioScene_;
    sm.audioScene_ = AUDIO_SCENE_DEFAULT;

    auto &dm = AudioDeviceManager::GetAudioDeviceManager();
    auto backupDevices = dm.connectedDevices_;
    auto scoDev = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_SCO, OUTPUT_DEVICE);
    scoDev->connectState_ = CONNECTED;
    dm.connectedDevices_ = {scoDev};

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->streamStatus_ = STREAM_STATUS_NEW;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    auto device = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    streamDesc->newDeviceDescs_.push_back(device);

    EXPECT_NO_THROW(audioPolicyServer_->coreService_->CheckScoState(streamDesc, true));

    dm.connectedDevices_ = backupDevices;
    sm.audioScene_ = backupScene;
}

/**
 * @tc.name  : Test AudioPolicyServer.
 * @tc.number: CheckScoState_006
 * @tc.desc  : Test CheckScoState skips cleanup path for record mode stream that is not started
 *             with SCO-supporting source type (VOICE_RECOGNITION) when forceUpdate=true
 *             (device activation path, not a pause/stop/release action).
 */
HWTEST_F(AudioPolicyServerUnitTest, CheckScoState_006, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    auto &sm = AudioSceneManager::GetInstance();
    auto backupScene = sm.audioScene_;
    sm.audioScene_ = AUDIO_SCENE_DEFAULT;

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->streamStatus_ = STREAM_STATUS_NEW;
    streamDesc->audioMode_ = AUDIO_MODE_RECORD;
    streamDesc->capturerInfo_.sourceType = SOURCE_TYPE_VOICE_RECOGNITION;
    streamDesc->sessionId_ = 9999;
    auto device = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    streamDesc->newDeviceDescs_.push_back(device);

    EXPECT_NO_THROW(audioPolicyServer_->coreService_->CheckScoState(streamDesc, true));

    sm.audioScene_ = backupScene;
}

/**
 * @tc.name  : Test AudioPolicyServer.
 * @tc.number: CheckScoState_007
 * @tc.desc  : Test CheckScoState skips record cleanup when stream is started.
 */
HWTEST_F(AudioPolicyServerUnitTest, CheckScoState_007, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    auto &sm = AudioSceneManager::GetInstance();
    auto backupScene = sm.audioScene_;
    sm.audioScene_ = AUDIO_SCENE_DEFAULT;

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->streamStatus_ = STREAM_STATUS_STARTED;
    streamDesc->audioMode_ = AUDIO_MODE_RECORD;
    streamDesc->capturerInfo_.sourceType = SOURCE_TYPE_VOICE_RECOGNITION;
    streamDesc->sessionId_ = 9999;
    auto device = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    streamDesc->newDeviceDescs_.push_back(device);

    EXPECT_NO_THROW(audioPolicyServer_->coreService_->CheckScoState(streamDesc, true));

    sm.audioScene_ = backupScene;
}

/**
 * @tc.name  : Test AudioPolicyServer.
 * @tc.number: CheckScoState_008
 * @tc.desc  : Test CheckScoState skips record cleanup when audioMode is playback.
 */
HWTEST_F(AudioPolicyServerUnitTest, CheckScoState_008, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    auto &sm = AudioSceneManager::GetInstance();
    auto backupScene = sm.audioScene_;
    sm.audioScene_ = AUDIO_SCENE_DEFAULT;

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->streamStatus_ = STREAM_STATUS_NEW;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc->sessionId_ = 9999;
    auto device = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    streamDesc->newDeviceDescs_.push_back(device);

    EXPECT_NO_THROW(audioPolicyServer_->coreService_->CheckScoState(streamDesc, true));

    sm.audioScene_ = backupScene;
}

constexpr int32_t TEST_SCO_DEVICE_ID = 2001;
constexpr int32_t TEST_CAPTURER_CLEANUP_SESSION_ID = 9876;

/**
 * @tc.name  : Test AudioPolicyServer.
 * @tc.number: CheckScoState_009
 * @tc.desc  : Test CheckScoState triggers cleanup for record mode stream that is not started
 *             with SCO-supporting source type when forceUpdate=false (pause/stop/release path):
 *             recognition input device is cleared and microphone descriptor is removed.
 */
HWTEST_F(AudioPolicyServerUnitTest, CheckScoState_009, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    auto &sm = AudioSceneManager::GetInstance();
    auto backupScene = sm.audioScene_;
    sm.audioScene_ = AUDIO_SCENE_DEFAULT;

    auto &dm = AudioDeviceManager::GetAudioDeviceManager();
    auto backupDevices = dm.connectedDevices_;
    auto scoDev = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_SCO, INPUT_DEVICE);
    scoDev->connectState_ = CONNECTED;
    scoDev->deviceId_ = TEST_SCO_DEVICE_ID;
    dm.connectedDevices_ = {scoDev};

    auto &strategy = AudioRouterSelectStrategy::GetInstance();
    strategy.SetRecognitionInputDevice(scoDev);
    auto &micDesc = audioPolicyServer_->coreService_->audioMicrophoneDescriptor_;
    micDesc.AddAudioCapturerMicrophoneDescriptor(TEST_CAPTURER_CLEANUP_SESSION_ID, DEVICE_TYPE_NONE);

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->streamStatus_ = STREAM_STATUS_NEW;
    streamDesc->audioMode_ = AUDIO_MODE_RECORD;
    streamDesc->capturerInfo_.sourceType = SOURCE_TYPE_VOICE_RECOGNITION;
    streamDesc->sessionId_ = TEST_CAPTURER_CLEANUP_SESSION_ID;
    auto device = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    streamDesc->newDeviceDescs_.push_back(device);

    EXPECT_EQ(strategy.GetRecognitionInputDevice()->deviceType_, DEVICE_TYPE_BLUETOOTH_SCO);
    EXPECT_FALSE(micDesc.GetAudioCapturerMicrophoneDescriptors(
        TEST_CAPTURER_CLEANUP_SESSION_ID).empty());

    audioPolicyServer_->coreService_->CheckScoState(streamDesc, false);

    EXPECT_NE(strategy.GetRecognitionInputDevice()->deviceType_, DEVICE_TYPE_BLUETOOTH_SCO);
    EXPECT_TRUE(micDesc.GetAudioCapturerMicrophoneDescriptors(
        TEST_CAPTURER_CLEANUP_SESSION_ID).empty());

    strategy.SetRecognitionInputDevice(nullptr);
    micDesc.RemoveAudioCapturerMicrophoneDescriptorBySessionID(TEST_CAPTURER_CLEANUP_SESSION_ID);
    dm.connectedDevices_ = backupDevices;
    sm.audioScene_ = backupScene;
}

/**
 * @tc.name  : Test AudioPolicyServer.
 * @tc.number: CheckScoState_010
 * @tc.desc  : Test CheckScoState skips cleanup for record mode stream that is not started
 *             with SCO-supporting source type when forceUpdate=true (device activation path):
 *             recognition input device and microphone descriptor are both kept.
 */
HWTEST_F(AudioPolicyServerUnitTest, CheckScoState_010, TestSize.Level1)
{
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();

    auto &sm = AudioSceneManager::GetInstance();
    auto backupScene = sm.audioScene_;
    sm.audioScene_ = AUDIO_SCENE_DEFAULT;

    auto &dm = AudioDeviceManager::GetAudioDeviceManager();
    auto backupDevices = dm.connectedDevices_;
    auto scoDev = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_SCO, INPUT_DEVICE);
    scoDev->connectState_ = CONNECTED;
    scoDev->deviceId_ = TEST_SCO_DEVICE_ID;
    dm.connectedDevices_ = {scoDev};

    auto &strategy = AudioRouterSelectStrategy::GetInstance();
    strategy.SetRecognitionInputDevice(scoDev);
    auto &micDesc = audioPolicyServer_->coreService_->audioMicrophoneDescriptor_;
    micDesc.AddAudioCapturerMicrophoneDescriptor(TEST_CAPTURER_CLEANUP_SESSION_ID, DEVICE_TYPE_NONE);

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->streamStatus_ = STREAM_STATUS_NEW;
    streamDesc->audioMode_ = AUDIO_MODE_RECORD;
    streamDesc->capturerInfo_.sourceType = SOURCE_TYPE_VOICE_RECOGNITION;
    streamDesc->sessionId_ = TEST_CAPTURER_CLEANUP_SESSION_ID;
    auto device = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    streamDesc->newDeviceDescs_.push_back(device);

    EXPECT_EQ(strategy.GetRecognitionInputDevice()->deviceType_, DEVICE_TYPE_BLUETOOTH_SCO);
    EXPECT_FALSE(micDesc.GetAudioCapturerMicrophoneDescriptors(
        TEST_CAPTURER_CLEANUP_SESSION_ID).empty());

    audioPolicyServer_->coreService_->CheckScoState(streamDesc, true);

    EXPECT_EQ(strategy.GetRecognitionInputDevice()->deviceType_, DEVICE_TYPE_BLUETOOTH_SCO);
    EXPECT_FALSE(micDesc.GetAudioCapturerMicrophoneDescriptors(
        TEST_CAPTURER_CLEANUP_SESSION_ID).empty());

    strategy.SetRecognitionInputDevice(nullptr);
    micDesc.RemoveAudioCapturerMicrophoneDescriptorBySessionID(TEST_CAPTURER_CLEANUP_SESSION_ID);
    dm.connectedDevices_ = backupDevices;
    sm.audioScene_ = backupScene;
}
} // AudioStandard
} // OHOS
