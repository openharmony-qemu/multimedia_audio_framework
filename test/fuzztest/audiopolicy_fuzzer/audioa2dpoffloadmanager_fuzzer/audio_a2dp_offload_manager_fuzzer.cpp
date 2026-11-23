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
#include "bluetooth_host.h"
#include <fuzzer/FuzzedDataProvider.h>
namespace OHOS {
namespace AudioStandard {
using namespace std;

const size_t THRESHOLD = 10;
const uint32_t MAX_COUNT = 10;
const uint32_t MAX_DEVICE_ADDRESS_LENGTH = 64;
shared_ptr<AudioA2dpOffloadManager> manager;
using FuzzTestFunc = void (*)(FuzzedDataProvider&);

vector<int32_t> ConsumeSessionIds(FuzzedDataProvider& fdp)
{
    vector<int32_t> sessionIds;
    uint32_t sessionCount = fdp.ConsumeIntegral<uint8_t>() % MAX_COUNT;
    for (uint32_t i = 0; i < sessionCount; ++i) {
        sessionIds.push_back(fdp.ConsumeIntegral<int32_t>());
    }
    return sessionIds;
}

void OnStop()
{
    Bluetooth::BluetoothHost::GetDefaultHost().Close();
}

vector<DeviceType> DeviceTypeVec = {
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

void OffloadStopPlayingFuzzTest(FuzzedDataProvider& fdp)
{
    constexpr int32_t stateCount = static_cast<int32_t>(BluetoothOffloadState::A2DP_OFFLOAD) + 1;
    BluetoothOffloadState state = static_cast<BluetoothOffloadState>(fdp.ConsumeIntegral<uint8_t>() % stateCount);
    manager->SetA2dpOffloadFlag(state);
    std::vector<int32_t> sessionIds = ConsumeSessionIds(fdp);
    manager->OffloadStopPlaying(sessionIds);
}

void OffloadStartPlayingFuzzTest(FuzzedDataProvider& fdp)
{
    constexpr int32_t stateCount = static_cast<int32_t>(BluetoothOffloadState::A2DP_OFFLOAD) + 1;
    BluetoothOffloadState state = static_cast<BluetoothOffloadState>(fdp.ConsumeIntegral<uint8_t>() % stateCount);
    manager->SetA2dpOffloadFlag(state);
    std::vector<int32_t> sessionIds = ConsumeSessionIds(fdp);
    constexpr int32_t a2dpOffloadConnectionStateCount =
        static_cast<int32_t>(A2dpOffloadConnectionState::CONNECTION_STATUS_TIMEOUT) + 1;
    A2dpOffloadConnectionState currentOffloadConnectionState =
        static_cast<A2dpOffloadConnectionState>(fdp.ConsumeIntegral<uint8_t>() % a2dpOffloadConnectionStateCount);
    manager->audioA2dpOffloadFlag_.SetCurrentOffloadConnectedState(currentOffloadConnectionState);
    manager->OffloadStartPlaying(sessionIds);
}

constexpr int32_t TEST_DEVICE_ID = 1001;
static void PutCurrentOutputDevice(AudioDeviceDescriptor &desc)
{
    if (desc.deviceId_ < 1) {
        desc.deviceId_ = TEST_DEVICE_ID;
    }
    auto dev = AudioDeviceManager::GetAudioDeviceManager().FindConnectedDeviceById(desc.deviceId_);
    if (!dev) {
        dev = make_shared<AudioDeviceDescriptor>(desc);
        AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(dev);
    }
    AudioRouterSelectStrategy::GetInstance().UpdateCurrentOutputDevice(SYSTEM_UID, {dev});
}

void HandleA2dpDeviceOutOffloadFuzzTest(FuzzedDataProvider& fdp)
{
    AudioDeviceDescriptor descriptor;
    descriptor.deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    descriptor.deviceId_ = fdp.ConsumeIntegral<int32_t>();
    PutCurrentOutputDevice(descriptor);
    constexpr int32_t stateCount = static_cast<int32_t>(BluetoothOffloadState::A2DP_OFFLOAD) + 1;
    BluetoothOffloadState a2dpOffloadFlag =
        static_cast<BluetoothOffloadState>(fdp.ConsumeIntegral<uint8_t>() % stateCount);
    std::vector<int32_t> allRunningSessions = ConsumeSessionIds(fdp);
    manager->HandleA2dpDeviceOutOffload(a2dpOffloadFlag, allRunningSessions);
}

void GetA2dpOffloadCodecAndSendToDspFuzzTest(FuzzedDataProvider& fdp)
{
    AudioDeviceDescriptor deviceDescriptor;
    deviceDescriptor.deviceType_ = fdp.ConsumeBool() ? DEVICE_TYPE_SPEAKER : DEVICE_TYPE_BLUETOOTH_A2DP;
    deviceDescriptor.deviceId_ = fdp.ConsumeIntegral<int32_t>();
    PutCurrentOutputDevice(deviceDescriptor);
    manager->GetA2dpOffloadCodecAndSendToDsp();
}

void OnA2dpPlayingStateChangedFuzzTest(FuzzedDataProvider& fdp)
{
    const std::string deviceAddress = fdp.ConsumeBool() ? manager->a2dpOffloadDeviceAddress_ :
        fdp.ConsumeRandomLengthString(MAX_DEVICE_ADDRESS_LENGTH);
    int32_t playingState = fdp.ConsumeIntegral<int32_t>();
    constexpr int32_t currentOffloadConnectionStateCount =
        static_cast<int32_t>(A2dpOffloadConnectionState::CONNECTION_STATUS_TIMEOUT) + 1;
    A2dpOffloadConnectionState currentOffloadConnectionState =
        static_cast<A2dpOffloadConnectionState>(fdp.ConsumeIntegral<uint8_t>() % currentOffloadConnectionStateCount);
    manager->audioA2dpOffloadFlag_.SetCurrentOffloadConnectedState(currentOffloadConnectionState);
    manager->OnA2dpPlayingStateChanged(deviceAddress, playingState);
}

void HandleA2dpDeviceInOffloadFuzzTest(FuzzedDataProvider& fdp)
{
    constexpr int32_t stateCount = static_cast<int32_t>(BluetoothOffloadState::A2DP_OFFLOAD) + 1;
    BluetoothOffloadState state = static_cast<BluetoothOffloadState>(fdp.ConsumeIntegral<uint8_t>() % stateCount);
    manager->SetA2dpOffloadFlag(state);
    AudioDeviceDescriptor deviceDescriptor;
    deviceDescriptor.deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    deviceDescriptor.deviceId_ = fdp.ConsumeIntegral<int32_t>();
    PutCurrentOutputDevice(deviceDescriptor);
    constexpr int32_t currentOffloadConnectionStateCount =
        static_cast<int32_t>(A2dpOffloadConnectionState::CONNECTION_STATUS_TIMEOUT) + 1;
    A2dpOffloadConnectionState currentOffloadConnectionState =
        static_cast<A2dpOffloadConnectionState>(fdp.ConsumeIntegral<uint8_t>() % currentOffloadConnectionStateCount);
    manager->audioA2dpOffloadFlag_.SetCurrentOffloadConnectedState(currentOffloadConnectionState);
    constexpr int32_t a2dpOffloadFlagCount = static_cast<int32_t>(BluetoothOffloadState::A2DP_OFFLOAD) + 1;
    BluetoothOffloadState a2dpOffloadFlag =
        static_cast<BluetoothOffloadState>(fdp.ConsumeIntegral<uint8_t>() % a2dpOffloadFlagCount);
    std::vector<int32_t> allRunningSessions = ConsumeSessionIds(fdp);
    manager->HandleA2dpDeviceInOffload(a2dpOffloadFlag, allRunningSessions);
}

void IsA2dpOffloadConnectingFuzzTest(FuzzedDataProvider& fdp)
{
    manager->connectionTriggerSessionIds_ = ConsumeSessionIds(fdp);
    constexpr int32_t currentOffloadConnectionStateCount =
        static_cast<int32_t>(A2dpOffloadConnectionState::CONNECTION_STATUS_TIMEOUT) + 1;
    A2dpOffloadConnectionState currentOffloadConnectionState =
        static_cast<A2dpOffloadConnectionState>(fdp.ConsumeIntegral<uint8_t>() % currentOffloadConnectionStateCount);
    manager->audioA2dpOffloadFlag_.SetCurrentOffloadConnectedState(currentOffloadConnectionState);
    manager->IsA2dpOffloadConnecting(fdp.ConsumeIntegral<int32_t>());
}

void ConnectA2dpOffloadFuzzTest(FuzzedDataProvider& fdp)
{
    const std::string deviceAddress = fdp.ConsumeRandomLengthString(MAX_DEVICE_ADDRESS_LENGTH);
    std::vector<int32_t> sessionIds = ConsumeSessionIds(fdp);
    constexpr int32_t currentOffloadConnectionStateCount =
        static_cast<int32_t>(A2dpOffloadConnectionState::CONNECTION_STATUS_TIMEOUT) + 1;
    A2dpOffloadConnectionState currentOffloadConnectionState =
        static_cast<A2dpOffloadConnectionState>(fdp.ConsumeIntegral<uint8_t>() % currentOffloadConnectionStateCount);
    manager->audioA2dpOffloadFlag_.SetCurrentOffloadConnectedState(currentOffloadConnectionState);
    manager->ConnectA2dpOffload(deviceAddress, sessionIds);
}

void WaitForConnectionCompletedFuzzTest(FuzzedDataProvider& fdp)
{
    manager->connectionTriggerSessionIds_ = ConsumeSessionIds(fdp);
    constexpr int32_t currentOffloadConnectionStateCount =
        static_cast<int32_t>(A2dpOffloadConnectionState::CONNECTION_STATUS_TIMEOUT) + 1;
    A2dpOffloadConnectionState currentOffloadConnectionState =
        static_cast<A2dpOffloadConnectionState>(fdp.ConsumeIntegral<uint8_t>() % currentOffloadConnectionStateCount);
    manager->audioA2dpOffloadFlag_.SetCurrentOffloadConnectedState(currentOffloadConnectionState);
    manager->IsA2dpOffloadConnected();
    manager->WaitForConnectionCompleted();
}

void UpdateA2dpOffloadFlagForSpatializationChangedFuzzTest(FuzzedDataProvider& fdp)
{
    DeviceType deviceType = DeviceTypeVec[fdp.ConsumeIntegral<uint8_t>() % DeviceTypeVec.size()];
    manager->UpdateA2dpOffloadFlagForSpatializationChanged(deviceType);
}

void UpdateA2dpOffloadFlagForStartStreamFuzzTest(FuzzedDataProvider& fdp)
{
    int32_t startSessionId = fdp.ConsumeIntegral<int32_t>();
    manager->UpdateA2dpOffloadFlagForStartStream(startSessionId);
}

void GetSpatialAudioFuzzTest(FuzzedDataProvider& fdp)
{
    bool getSpatialFromService = fdp.ConsumeBool();
    int32_t sessionId = fdp.ConsumeIntegral<int32_t>();
    StreamUsage usage = static_cast<StreamUsage>(
        fdp.ConsumeIntegral<uint8_t>() % (static_cast<int32_t>(STREAM_USAGE_MAX) + 1));
    std::unordered_map<uint32_t, bool> sessionIDToSpatializationEnabledMap;
    uint32_t mapSize = fdp.ConsumeIntegral<uint8_t>() % MAX_COUNT;
    for (uint32_t i = 0; i < mapSize; ++i) {
        uint32_t key = fdp.ConsumeIntegral<uint32_t>();
        bool value = fdp.ConsumeBool();
        sessionIDToSpatializationEnabledMap[key] = value;
    }
    manager->GetSpatialAudio(getSpatialFromService, sessionId, usage, sessionIDToSpatializationEnabledMap);
}

void UpdateA2dpOffloadFlagInternalFuzzTest(FuzzedDataProvider& fdp)
{
    std::vector<Bluetooth::A2dpStreamInfo> allRunningA2dpInfos;
    uint32_t infosSize = fdp.ConsumeIntegral<uint8_t>() % MAX_COUNT;
    for (uint32_t i = 0; i < infosSize; ++i) {
        Bluetooth::A2dpStreamInfo info;
        info.sessionId = fdp.ConsumeIntegral<int32_t>();
        info.streamType = fdp.ConsumeIntegral<int32_t>();
        info.isSpatialAudio = fdp.ConsumeBool();
        allRunningA2dpInfos.push_back(info);
    }
    std::vector<int32_t> allRunningSessions;
    uint32_t sessionsSize = fdp.ConsumeIntegral<uint8_t>() % MAX_COUNT;
    for (uint32_t i = 0; i < sessionsSize; ++i) {
        allRunningSessions.push_back(fdp.ConsumeIntegral<int32_t>());
    }
    DeviceType deviceType = DeviceTypeVec[fdp.ConsumeIntegral<uint8_t>() % DeviceTypeVec.size()];
    manager->UpdateA2dpOffloadFlagInternal(allRunningA2dpInfos, allRunningSessions, deviceType);
}

void Test(FuzzedDataProvider& fdp)
{
    FuzzTestFunc func = fdp.PickValueInArray({
        OffloadStartPlayingFuzzTest,
        OffloadStopPlayingFuzzTest,
        HandleA2dpDeviceOutOffloadFuzzTest,
        HandleA2dpDeviceInOffloadFuzzTest,
        GetA2dpOffloadCodecAndSendToDspFuzzTest,
        OnA2dpPlayingStateChangedFuzzTest,
        IsA2dpOffloadConnectingFuzzTest,
        ConnectA2dpOffloadFuzzTest,
        WaitForConnectionCompletedFuzzTest,
        UpdateA2dpOffloadFlagForSpatializationChangedFuzzTest,
        UpdateA2dpOffloadFlagForStartStreamFuzzTest,
        GetSpatialAudioFuzzTest,
        UpdateA2dpOffloadFlagInternalFuzzTest,
    });
    func(fdp);
    OnStop();
}
void Init()
{
    manager = std::make_shared<AudioA2dpOffloadManager>();
    manager->Init();
}
} // namespace AudioStandard
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }
    FuzzedDataProvider fdp(data, size);
    OHOS::AudioStandard::Test(fdp);
    return 0;
}
extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
    OHOS::AudioStandard::Init();
    return 0;
}
