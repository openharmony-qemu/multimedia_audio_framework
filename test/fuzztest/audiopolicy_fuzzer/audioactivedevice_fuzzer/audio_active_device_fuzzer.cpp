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

#include <iostream>
#include <cstddef>
#include <cstdint>
#include "audio_info.h"
#include "audio_policy_server.h"
#include "audio_policy_service.h"
#include "audio_device_info.h"
#include "audio_utils.h"
#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"
#include "access_token.h"
#include "audio_channel_blend.h"
#include "volume_ramp.h"
#include "audio_speed.h"

#include "audio_policy_utils.h"
#include "audio_stream_descriptor.h"
#include "audio_limiter_manager.h"
#include "dfx_msg_manager.h"
#include "hpae_manager.h"
#include "bluetooth_host.h"
#include <fuzzer/FuzzedDataProvider.h>
namespace OHOS {
namespace AudioStandard {
using namespace std;

const size_t THRESHOLD = 10;
constexpr size_t MAX_MAC_ADDRESS_LENGTH = 17;
std::shared_ptr<AudioActiveDevice> audioActiveDevice;

const DeviceRole DeviceRoleVec[] = {
    DEVICE_ROLE_NONE,
    INPUT_DEVICE,
    OUTPUT_DEVICE,
    DEVICE_ROLE_MAX,
};

const DeviceType DeviceTypeVec[] = {
    DEVICE_TYPE_NONE,
    DEVICE_TYPE_INVALID,
    DEVICE_TYPE_EARPIECE,
    DEVICE_TYPE_SPEAKER,
    DEVICE_TYPE_WIRED_HEADSET,
    DEVICE_TYPE_WIRED_HEADPHONES,
    DEVICE_TYPE_BLUETOOTH_SCO,
    DEVICE_TYPE_BLUETOOTH_A2DP,
    DEVICE_TYPE_BLUETOOTH_A2DP_IN,
    DEVICE_TYPE_MIC,
    DEVICE_TYPE_WAKEUP,
    DEVICE_TYPE_USB_HEADSET,
    DEVICE_TYPE_DP,
    DEVICE_TYPE_REMOTE_CAST,
    DEVICE_TYPE_USB_DEVICE,
    DEVICE_TYPE_ACCESSORY,
    DEVICE_TYPE_REMOTE_DAUDIO,
    DEVICE_TYPE_HDMI,
    DEVICE_TYPE_LINE_DIGITAL,
    DEVICE_TYPE_NEARLINK,
    DEVICE_TYPE_NEARLINK_IN,
    DEVICE_TYPE_FILE_SINK,
    DEVICE_TYPE_FILE_SOURCE,
    DEVICE_TYPE_EXTERN_CABLE,
    DEVICE_TYPE_DEFAULT,
    DEVICE_TYPE_USB_ARM_HEADSET,
    DEVICE_TYPE_MAX,
};

const SourceType g_testSourceTypes[] = {
    SOURCE_TYPE_INVALID,
    SOURCE_TYPE_MIC,
    SOURCE_TYPE_VOICE_RECOGNITION,
    SOURCE_TYPE_PLAYBACK_CAPTURE,
    SOURCE_TYPE_WAKEUP,
    SOURCE_TYPE_VOICE_CALL,
    SOURCE_TYPE_VOICE_COMMUNICATION,
    SOURCE_TYPE_ULTRASONIC,
    SOURCE_TYPE_VIRTUAL_CAPTURE,
    SOURCE_TYPE_VOICE_MESSAGE,
    SOURCE_TYPE_REMOTE_CAST,
    SOURCE_TYPE_VOICE_TRANSCRIPTION,
    SOURCE_TYPE_CAMCORDER,
    SOURCE_TYPE_UNPROCESSED,
    SOURCE_TYPE_EC,
    SOURCE_TYPE_MIC_REF,
    SOURCE_TYPE_LIVE,
    SOURCE_TYPE_MAX,
};

void OnStop()
{
    Bluetooth::BluetoothHost::GetDefaultHost().Close();
}

void GetActiveA2dpDeviceStreamInfoFuzzTest(FuzzedDataProvider& fdp)
{
    AudioStreamInfo streamInfoA2dp;
    std::string macAddress = fdp.ConsumeRandomLengthString(MAX_MAC_ADDRESS_LENGTH);
    audioActiveDevice->GetActiveA2dpDeviceStreamInfo(macAddress, streamInfoA2dp);
    AudioStreamInfo streamInfoA2dpIn;
    audioActiveDevice->GetActiveA2dpInDeviceStreamInfo(streamInfoA2dpIn);
}

void GetMaxAmplitudeFuzzTest(FuzzedDataProvider& fdp)
{
    int32_t deviceId = fdp.ConsumeBool()
        ? AudioRouterSelectStrategy::GetInstance().Get1stCurrentInputDevice().deviceId_
        : fdp.ConsumeIntegral<int32_t>();
    AudioInterrupt audioInterrupt {};
    audioActiveDevice->GetMaxAmplitude(deviceId, audioInterrupt);
}

constexpr int32_t TEST_DEVICE_ID = 1001;
constexpr int32_t TEST_INPUT_DEVICE_ID = 1002;
static void PutCurrentOutputDevice(AudioDeviceDescriptor &desc)
{
    if (desc.deviceId_ < 1) {
        desc.deviceId_ = TEST_DEVICE_ID;
    }
    auto dev = AudioDeviceManager::GetAudioDeviceManager().FindConnectedDeviceById(desc.deviceId_);
    if (!dev) {
        dev = make_shared<AudioDeviceDescriptor>(desc);
        AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(dev);
    } else {
        dev->deviceType_ = desc.deviceType_;
        dev->deviceRole_ = desc.deviceRole_;
    }
    AudioRouterSelectStrategy::GetInstance().UpdateCurrentOutputDevice(SYSTEM_UID, {dev});
}

void IsDirectSupportedDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    DeviceType deviceType = fdp.PickValueInArray(DeviceTypeVec);
    DeviceRole role = fdp.PickValueInArray(DeviceRoleVec);
    AudioDeviceDescriptor audioDeviceDescriptor(deviceType, role);
    PutCurrentOutputDevice(audioDeviceDescriptor);
    audioActiveDevice->IsDirectSupportedDevice();
}

void IsDeviceActiveFuzzTest(FuzzedDataProvider& fdp)
{
    DeviceType deviceType = fdp.PickValueInArray(DeviceTypeVec);
    DeviceRole role = fdp.PickValueInArray(DeviceRoleVec);
    AudioDeviceDescriptor audioDeviceDescriptor(deviceType, role);
    PutCurrentOutputDevice(audioDeviceDescriptor);
    deviceType = fdp.PickValueInArray(DeviceTypeVec);
    audioActiveDevice->IsDeviceActive(deviceType);
}

static void PutCurrentInputDevice(DeviceType deviceType = DEVICE_TYPE_MIC, int32_t uid = SYSTEM_UID)
{
    auto dev = AudioDeviceManager::GetAudioDeviceManager().FindConnectedDeviceById(TEST_INPUT_DEVICE_ID);
    if (!dev) {
        dev = make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_MIC, INPUT_DEVICE);
        dev->deviceId_ = TEST_INPUT_DEVICE_ID;
        AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(dev);
    }
    dev->deviceType_ = deviceType;
    AudioRouterSelectStrategy::GetInstance().UpdateCurrentInputDevice(uid, {dev});
}

void AudioActiveDeviceNotifyUserSelectionEventToBtFuzzTest(FuzzedDataProvider& fdp)
{
    std::shared_ptr<AudioDeviceDescriptor> audioDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    if (audioActiveDevice == nullptr || audioDeviceDescriptor == nullptr) {
        return;
    }
    audioDeviceDescriptor->deviceType_ = fdp.PickValueInArray(DeviceTypeVec);
    PutCurrentInputDevice(fdp.PickValueInArray(DeviceTypeVec));
    StreamUsage streamUsage = STREAM_USAGE_ALARM;
    audioActiveDevice->NotifyUserSelectionEventToBt(audioDeviceDescriptor, streamUsage);
}

void AudioActiveDeviceGetCurrentOutputDeviceCategoryFuzzTest(FuzzedDataProvider& fdp)
{
    if (audioActiveDevice == nullptr) {
        return;
    }
    audioActiveDevice->GetCurrentInputDeviceMacAddr();
    audioActiveDevice->GetCurrentOutputDeviceCategory();
}

void AudioActiveDeviceNotifyUserDisSelectionEventToBtFuzzTest(FuzzedDataProvider& fdp)
{
    std::shared_ptr<AudioDeviceDescriptor> audioDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    if (audioActiveDevice == nullptr || audioDeviceDescriptor == nullptr) {
        return;
    }
    audioDeviceDescriptor->deviceType_ = fdp.PickValueInArray(DeviceTypeVec);
    PutCurrentInputDevice(fdp.PickValueInArray(DeviceTypeVec));
    audioActiveDevice->NotifyUserDisSelectionEventToBt(audioDeviceDescriptor);
}

void AudioActiveDeviceNotifyUserSelectionEventForInputFuzzTest(FuzzedDataProvider& fdp)
{
    std::shared_ptr<AudioDeviceDescriptor> audioDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    if (audioActiveDevice == nullptr || audioDeviceDescriptor == nullptr) {
        return;
    }
    audioDeviceDescriptor->deviceType_ = fdp.PickValueInArray(DeviceTypeVec);
    PutCurrentInputDevice(fdp.PickValueInArray(DeviceTypeVec));
    SourceType sourceType = fdp.PickValueInArray(g_testSourceTypes);
    audioActiveDevice->NotifyUserSelectionEventForInput(audioDeviceDescriptor, sourceType);
}

void AudioActiveDeviceIsDeviceInVectorFuzzTest(FuzzedDataProvider& fdp)
{
    if (audioActiveDevice == nullptr) {
        return;
    }
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>();
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> descs;
    descs.push_back(desc);
    audioActiveDevice->IsDeviceInVector(desc, descs);
}

void AudioActiveDeviceReleaseActiveDeviceRouteFuzzTest(FuzzedDataProvider& fdp)
{
    if (audioActiveDevice == nullptr) {
        return;
    }
    InternalDeviceType deviceType = static_cast<InternalDeviceType>(fdp.ConsumeIntegral<int32_t>());
    DeviceFlag deviceFlag = static_cast<DeviceFlag>(fdp.ConsumeIntegral<int32_t>());
    std::string networkI = "testnetworkI";
    audioActiveDevice->ReleaseActiveDeviceRoute(deviceType, deviceFlag, networkI);
}

void AudioActiveDeviceUpdateVolumeTypeDeviceMapFuzzTest(FuzzedDataProvider& fdp)
{
    if (audioActiveDevice == nullptr) {
        return;
    }
    std::shared_ptr<AudioStreamDescriptor> desc = std::make_shared<AudioStreamDescriptor>();
    std::shared_ptr<AudioDeviceDescriptor> descriptor = std::make_shared<AudioDeviceDescriptor>();
    desc->newDeviceDescs_.clear();
    desc->newDeviceDescs_.push_back(descriptor);
    desc->rendererInfo_.streamUsage = static_cast<StreamUsage>(fdp.ConsumeIntegral<int32_t>());
    audioActiveDevice->UpdateVolumeTypeDeviceMap(desc);
}

void AudioActiveDeviceUpdateStreamUsageDeviceMapFuzzTest(FuzzedDataProvider& fdp)
{
    if (audioActiveDevice == nullptr) {
        return;
    }
    std::shared_ptr<AudioStreamDescriptor> desc = std::make_shared<AudioStreamDescriptor>();
    std::shared_ptr<AudioDeviceDescriptor> descriptor = std::make_shared<AudioDeviceDescriptor>();
    desc->newDeviceDescs_.clear();
    desc->newDeviceDescs_.push_back(descriptor);
    desc->rendererInfo_.streamUsage = static_cast<StreamUsage>(fdp.ConsumeIntegral<int32_t>());
    audioActiveDevice->UpdateStreamUsageDeviceMap(desc);
}

void AudioActiveDeviceIsDeviceInActiveOutputDevicesFuzzTest(FuzzedDataProvider& fdp)
{
    if (audioActiveDevice == nullptr) {
        return;
    }
    DeviceType type = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    bool isRemote = fdp.ConsumeBool();
    audioActiveDevice->IsDeviceInActiveOutputDevices(type, isRemote);

    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>();
    audioActiveDevice->IsDeviceInActiveOutputDevices(desc);
}

void AudioActiveDeviceIsAvailableFrontDeviceInVectorFuzzTest(FuzzedDataProvider& fdp)
{
    if (audioActiveDevice == nullptr) {
        return;
    }
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> descs;
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>();
    descs.push_back(desc);
    audioActiveDevice->IsAvailableFrontDeviceInVector(descs);
}

void AudioActiveDeviceGetDeviceForVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    if (audioActiveDevice == nullptr) {
        return;
    }
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>();
    audioActiveDevice->audioConnectedDevice_.connectedDevices_.push_back(desc);
    audioActiveDevice->GetDeviceForVolume(volumeType);

    StreamUsage usage = static_cast<StreamUsage>(fdp.ConsumeIntegral<int32_t>());
    audioActiveDevice->streamUsageDeviceMap_.insert({usage,
        audioActiveDevice->audioConnectedDevice_.connectedDevices_});
    audioActiveDevice->GetDeviceForVolume(usage);
    audioActiveDevice->GetDeviceForVolume();

    int32_t appUid = fdp.ConsumeIntegral<int32_t>();
    audioActiveDevice->GetDeviceForVolume(appUid);
}

void AudioActiveDeviceGetActiveDeviceForVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    if (audioActiveDevice == nullptr) {
        return;
    }
    int32_t appUid = fdp.ConsumeIntegral<int32_t>();
    audioActiveDevice->GetActiveDeviceForVolume(appUid);
}

void AudioActiveDeviceGetRealUidFuzzTest(FuzzedDataProvider& fdp)
{
    if (audioActiveDevice == nullptr) {
        return;
    }
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->callerUid_ = fdp.ConsumeIntegral<int32_t>();
    audioActiveDevice->GetRealUid(streamDesc);
}

void AudioActiveDeviceGetActiveOutputDevicesFuzzTest(FuzzedDataProvider& fdp)
{
    if (audioActiveDevice == nullptr) {
        return;
    }
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>();
    audioActiveDevice->activeOutputDevices_.push_back(desc);
    audioActiveDevice->GetActiveOutputDevices();
}

void AudioDeviceDescriptorSetClientInfoFuzzTest(FuzzedDataProvider& fdp)
{
    AudioDeviceDescriptor deviceDescriptor;
    AudioDeviceDescriptor::ClientInfo clientInfo;
    deviceDescriptor.GetDeviceCategory();
    deviceDescriptor.SetClientInfo(clientInfo);
}

void AudioDeviceDescriptorGetKeyFuzzTest(FuzzedDataProvider& fdp)
{
    AudioDeviceDescriptor deviceDescriptor;
    deviceDescriptor.GetKey();
}

void AudioDeviceDescriptorFixApiCompatibilityFuzzTest(FuzzedDataProvider& fdp)
{
    AudioDeviceDescriptor deviceDescriptor;
    int apiVersion = fdp.ConsumeIntegral<int>();
    DeviceRole deviceRole = static_cast<DeviceRole>(fdp.ConsumeIntegral<int32_t>());
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    int32_t deviceId = fdp.ConsumeIntegral<int32_t>();
    DeviceStreamInfo streamInfo;
    std::list<DeviceStreamInfo> streamInfos;
    streamInfos.push_back(streamInfo);
    deviceDescriptor.FixApiCompatibility(apiVersion, deviceRole, deviceType, deviceId, streamInfos);
}

void Test(FuzzedDataProvider& fdp)
{
    auto func = fdp.PickValueInArray({
        GetActiveA2dpDeviceStreamInfoFuzzTest,
        GetMaxAmplitudeFuzzTest,
        IsDirectSupportedDeviceFuzzTest,
        IsDeviceActiveFuzzTest,
        AudioActiveDeviceGetCurrentOutputDeviceCategoryFuzzTest,
        AudioActiveDeviceNotifyUserSelectionEventToBtFuzzTest,
        AudioActiveDeviceNotifyUserDisSelectionEventToBtFuzzTest,
        AudioActiveDeviceNotifyUserSelectionEventForInputFuzzTest,
        AudioActiveDeviceIsDeviceInVectorFuzzTest,
        AudioActiveDeviceReleaseActiveDeviceRouteFuzzTest,
        AudioActiveDeviceUpdateVolumeTypeDeviceMapFuzzTest,
        AudioActiveDeviceUpdateStreamUsageDeviceMapFuzzTest,
        AudioActiveDeviceIsDeviceInActiveOutputDevicesFuzzTest,
        AudioActiveDeviceIsAvailableFrontDeviceInVectorFuzzTest,
        AudioActiveDeviceGetDeviceForVolumeFuzzTest,
        AudioActiveDeviceGetActiveDeviceForVolumeFuzzTest,
        AudioActiveDeviceGetRealUidFuzzTest,
        AudioActiveDeviceGetActiveOutputDevicesFuzzTest,
        AudioDeviceDescriptorSetClientInfoFuzzTest,
        AudioDeviceDescriptorFixApiCompatibilityFuzzTest,
        AudioDeviceDescriptorGetKeyFuzzTest,
    });
    func(fdp);
    OnStop();
}

void Init()
{
    // Reset harness-owned state so inputs do not accumulate devices or volume mappings.
    audioActiveDevice = std::make_shared<AudioActiveDevice>();
    AudioConnectedDevice::GetInstance().connectedDevices_.clear();
    AudioDeviceManager::GetAudioDeviceManager().connectedDevices_.clear();
    AudioDeviceDescriptor outputDevice(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    PutCurrentOutputDevice(outputDevice);
    PutCurrentInputDevice();
}
} // namespace AudioStandard
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }
    OHOS::AudioStandard::Init();
    FuzzedDataProvider fdp(data, size);
    OHOS::AudioStandard::Test(fdp);
    return 0;
}
