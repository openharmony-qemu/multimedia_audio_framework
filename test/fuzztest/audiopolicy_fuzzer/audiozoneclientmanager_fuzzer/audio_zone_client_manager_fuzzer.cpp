/*
* Copyright (c) 2024-2025 Huawei Device Co., Ltd.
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

#include "audio_log.h"
#include "audio_zone.h"
#include "audio_zone_client_manager.h"
#include "audio_zone_service.h"
#include <fuzzer/FuzzedDataProvider.h>
using namespace std;

namespace OHOS {
namespace AudioStandard {

const size_t THRESHOLD = 10;
void AudioZoneClientManagerGetInstanceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioZoneClientManager &audioZoneClientManager = AudioZoneClientManager::GetInstance();
    audioZoneClientManager.GetInstance();
}

void AudioZoneClientManagerRegisterAudioZoneClientFuzzTest(FuzzedDataProvider& fdp)
{
    AudioZoneClientManager &audioZoneClientManager = AudioZoneClientManager::GetInstance();
    pid_t clientPid = fdp.ConsumeIntegral<pid_t>();
    sptr<IStandardAudioZoneClient> client = nullptr;
    audioZoneClientManager.RegisterAudioZoneClient(clientPid, client);
}

void AudioZoneClientManagerUnRegisterAudioZoneClientFuzzTest(FuzzedDataProvider& fdp)
{
    AudioZoneClientManager &audioZoneClientManager = AudioZoneClientManager::GetInstance();
    pid_t clientPid = fdp.ConsumeIntegral<pid_t>();
    audioZoneClientManager.UnRegisterAudioZoneClient(clientPid);
}

void AudioZoneClientManagerDispatchEventFuzzTest(FuzzedDataProvider& fdp)
{
    AudioZoneClientManager &audioZoneClientManager = AudioZoneClientManager::GetInstance();
    std::shared_ptr<AudioZoneEvent> event;
    audioZoneClientManager.DispatchEvent(event);
}

void AudioZoneClientManagerSendZoneAddEventFuzzTest(FuzzedDataProvider& fdp)
{
    AudioZoneClientManager &audioZoneClientManager = AudioZoneClientManager::GetInstance();
    pid_t clientPid = fdp.ConsumeIntegral<pid_t>();
    std::shared_ptr<AudioZoneDescriptor> descriptor;
    audioZoneClientManager.SendZoneAddEvent(clientPid, descriptor);
}

void AudioZoneClientManagerSendZoneRemoveEventFuzzTest(FuzzedDataProvider& fdp)
{
    AudioZoneClientManager &audioZoneClientManager = AudioZoneClientManager::GetInstance();
    pid_t clientPid = fdp.ConsumeIntegral<pid_t>();
    int32_t zoneId = fdp.ConsumeIntegral<int32_t>();
    audioZoneClientManager.SendZoneRemoveEvent(clientPid, zoneId);
}

void AudioZoneClientManagerSendZoneChangeEventFuzzTest(FuzzedDataProvider& fdp)
{
    std::vector<AudioZoneChangeReason> audioZoneChangeReason {
        AudioZoneChangeReason::UNKNOWN,
        AudioZoneChangeReason::BIND_NEW_DEVICE,
        AudioZoneChangeReason::BIND_NEW_APP,
        AudioZoneChangeReason::UNBIND_APP
    };
    AudioZoneChangeReason reason =
        static_cast<AudioZoneChangeReason>(fdp.ConsumeIntegral<int32_t>() % audioZoneChangeReason.size());
    AudioZoneClientManager &audioZoneClientManager = AudioZoneClientManager::GetInstance();
    pid_t clientPid = fdp.ConsumeIntegral<pid_t>();
    std::shared_ptr<AudioZoneDescriptor> descriptor;
    audioZoneClientManager.SendZoneChangeEvent(clientPid, descriptor, reason);
}

void AudioZoneClientManagerSendZoneInterruptEventFuzzTest(FuzzedDataProvider& fdp)
{
    std::vector<AudioZoneInterruptReason> audioZoneInterruptReason {
        AudioZoneInterruptReason::UNKNOWN,
        AudioZoneInterruptReason::LOCAL_INTERRUPT,
        AudioZoneInterruptReason::REMOTE_INJECT,
        AudioZoneInterruptReason::RELEASE_AUDIO_ZONE,
        AudioZoneInterruptReason::BIND_APP_TO_ZONE,
        AudioZoneInterruptReason::UNBIND_APP_FROM_ZONE,
    };
    AudioZoneClientManager &audioZoneClientManager = AudioZoneClientManager::GetInstance();
    pid_t clientPid = fdp.ConsumeIntegral<pid_t>();
    int32_t zoneId = fdp.ConsumeIntegral<int32_t>();
    std::string deviceTag = "test";
    AudioZoneInterruptReason reason =
        static_cast<AudioZoneInterruptReason>(fdp.ConsumeIntegral<int32_t>() % audioZoneInterruptReason.size());
    std::list<std::pair<AudioInterrupt, AudioFocuState>> interrupts;
    audioZoneClientManager.SendZoneInterruptEvent(clientPid, zoneId, deviceTag, interrupts, reason);
}

void AudioZoneClientManagerSetSystemVolumeLevelFuzzTest(FuzzedDataProvider& fdp)
{
    AudioZoneClientManager &audioZoneClientManager = AudioZoneClientManager::GetInstance();
    pid_t clientPid = fdp.ConsumeIntegral<pid_t>();
    int32_t zoneId = fdp.ConsumeIntegral<int32_t>();
    int32_t volumeLevel = fdp.ConsumeIntegral<int32_t>();
    int32_t volumeDegree = fdp.ConsumeIntegral<int32_t>();
    VolumeScale volume = {volumeLevel, volumeDegree};
    int32_t volumeFlag = fdp.ConsumeIntegral<int32_t>();
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    audioZoneClientManager.SetSystemVolumeLevel(clientPid, zoneId, deviceType, volumeType, volume, volumeFlag);
}

void AudioZoneClientManagerGetSystemVolumeLevelFuzzTest(FuzzedDataProvider& fdp)
{
    AudioZoneClientManager &audioZoneClientManager = AudioZoneClientManager::GetInstance();
    pid_t clientPid = fdp.ConsumeIntegral<pid_t>();
    int32_t zoneId = fdp.ConsumeIntegral<int32_t>();
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    audioZoneClientManager.GetSystemVolumeLevel(clientPid, zoneId, deviceType, volumeType);
}

void AudioZoneClientManagerSetSystemVolumeDegreeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioZoneClientManager &audioZoneClientManager = AudioZoneClientManager::GetInstance();
    pid_t clientPid = fdp.ConsumeIntegral<pid_t>();
    int32_t zoneId = fdp.ConsumeIntegral<int32_t>();
    AudioVolumeType volumeType  = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    int32_t volumeLevel = fdp.ConsumeIntegral<int32_t>();
    int32_t volumeDegree = fdp.ConsumeIntegral<int32_t>();
    VolumeScale volume = {volumeLevel, volumeDegree};
    int32_t volumeFlag  = fdp.ConsumeIntegral<int32_t>();
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    audioZoneClientManager.SetSystemVolumeLevel(clientPid, zoneId, deviceType, volumeType, volume, volumeFlag);
}

void AudioZoneClientManagerGetSystemVolumeDegreeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioZoneClientManager &audioZoneClientManager = AudioZoneClientManager::GetInstance();
    pid_t clientPid = fdp.ConsumeIntegral<pid_t>();
    int32_t zoneId = fdp.ConsumeIntegral<int32_t>();
    AudioVolumeType volumeType  = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    audioZoneClientManager.GetSystemVolumeDegree(clientPid, zoneId, deviceType, volumeType);
}

void Test(FuzzedDataProvider& fdp)
{
    auto func = fdp.PickValueInArray({
    AudioZoneClientManagerGetInstanceFuzzTest,
    AudioZoneClientManagerRegisterAudioZoneClientFuzzTest,
    AudioZoneClientManagerUnRegisterAudioZoneClientFuzzTest,
    AudioZoneClientManagerDispatchEventFuzzTest,
    AudioZoneClientManagerSendZoneAddEventFuzzTest,
    AudioZoneClientManagerSendZoneRemoveEventFuzzTest,
    AudioZoneClientManagerSendZoneChangeEventFuzzTest,
    AudioZoneClientManagerSendZoneInterruptEventFuzzTest,
    AudioZoneClientManagerSetSystemVolumeLevelFuzzTest,
    AudioZoneClientManagerGetSystemVolumeLevelFuzzTest,
    AudioZoneClientManagerSetSystemVolumeDegreeFuzzTest,
    AudioZoneClientManagerGetSystemVolumeDegreeFuzzTest,
    });
    func(fdp);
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
