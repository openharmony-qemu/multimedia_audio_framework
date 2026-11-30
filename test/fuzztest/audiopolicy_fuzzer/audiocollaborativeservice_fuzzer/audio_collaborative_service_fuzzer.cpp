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

#include <fstream>

#include "audio_log.h"
#include "audio_collaborative_service.h"
#include <fuzzer/FuzzedDataProvider.h>
using namespace std;

namespace OHOS {
namespace AudioStandard {

const size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;
static const std::string AUDIO_COLLABORATIVE_SERVICE_LABEL = "COLLABORATIVE";
static const std::string BLUETOOTH_EFFECT_CHAIN_NAME = "EFFECTCHAIN_COLLABORATIVE";
typedef void (*TestPtr)();

void AudioCollaborativeServiceUpdateCurrentDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCollaborativeService &audioCollaborativeService = AudioCollaborativeService::GetAudioCollaborativeService();
    AudioDeviceDescriptor selectedAudioDevice;
    selectedAudioDevice.macAddress_ = "8C-32-23-23-6C-12";
    audioCollaborativeService.curDeviceAddress_ = "test_address";
    selectedAudioDevice.deviceType_ = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    bool isEnabled = fdp.ConsumeBool();
    if (isEnabled) {
        audioCollaborativeService.addressToCollaborativeEnabledMap_.insert(
            std::make_pair(selectedAudioDevice.macAddress_,
            static_cast<CollaborativeState>(fdp.ConsumeIntegral<int32_t>())));
    } else {
        audioCollaborativeService.addressToCollaborativeEnabledMap_.clear();
    }
    audioCollaborativeService.UpdateCurrentDevice(selectedAudioDevice);
    selectedAudioDevice.deviceType_ = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    audioCollaborativeService.UpdateCurrentDevice(selectedAudioDevice);
}

void AudioCollaborativeServiceIsCollaborativePlaybackSupportedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCollaborativeService &audioCollaborativeService = AudioCollaborativeService::GetAudioCollaborativeService();
    std::vector<std::string> applyVec;
    EffectChain effectChain(BLUETOOTH_EFFECT_CHAIN_NAME, applyVec, AUDIO_COLLABORATIVE_SERVICE_LABEL);
    std::vector<EffectChain> effectChains;
    effectChains.push_back(effectChain);
    audioCollaborativeService.isCollaborativePlaybackSupported_ = fdp.ConsumeBool();
    audioCollaborativeService.Init(effectChains);
    audioCollaborativeService.IsCollaborativePlaybackSupported();
}

void AudioCollaborativeServiceIsCollaborativePlaybackSupportedForDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCollaborativeService &audioCollaborativeService = AudioCollaborativeService::GetAudioCollaborativeService();
    std::shared_ptr<AudioDeviceDescriptor> selectedAudioDevice = std::make_shared<AudioDeviceDescriptor>();
    if (selectedAudioDevice == nullptr) {
        AUDIO_ERR_LOG("selectedAudioDevice is nullptr");
        return;
    }
    selectedAudioDevice->macAddress_ = static_cast<std::string>(fdp.ConsumeIntegral<int32_t>());
    audioCollaborativeService.isCollaborativePlaybackSupported_ = fdp.ConsumeBool();
    audioCollaborativeService.IsCollaborativePlaybackSupportedForDevice(selectedAudioDevice);
}

void AudioCollaborativeServiceUpdateCollaborativeProductIdFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCollaborativeService &audioCollaborativeService = AudioCollaborativeService::GetAudioCollaborativeService();
    std::string prodcutId = static_cast<std::string>(fdp.ConsumeIntegral<int32_t>());
    audioCollaborativeService.UpdateCollaborativeProductId(prodcutId);
}

void AudioCollaborativeServiceIsCollaborativePlaybackEnabledForDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCollaborativeService &audioCollaborativeService = AudioCollaborativeService::GetAudioCollaborativeService();
    std::shared_ptr<AudioDeviceDescriptor> selectedAudioDevice = std::make_shared<AudioDeviceDescriptor>();
    if (selectedAudioDevice == nullptr) {
        AUDIO_ERR_LOG("selectedAudioDevice is nullptr");
        return;
    }
    selectedAudioDevice->macAddress_ = "8C-32-23-23-6C-12";
    bool isEnabled = fdp.ConsumeBool();
    if (isEnabled) {
        audioCollaborativeService.addressToCollaborativeEnabledMap_.insert(
            std::make_pair(selectedAudioDevice->macAddress_,
            static_cast<CollaborativeState>(fdp.ConsumeIntegral<int32_t>())));
    } else {
        audioCollaborativeService.addressToCollaborativeEnabledMap_.clear();
    }
    audioCollaborativeService.IsCollaborativePlaybackEnabledForDevice(selectedAudioDevice);
}

void AudioCollaborativeServiceSetCollaborativePlaybackEnabledForDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCollaborativeService &audioCollaborativeService = AudioCollaborativeService::GetAudioCollaborativeService();
    std::shared_ptr<AudioDeviceDescriptor> selectedAudioDevice = std::make_shared<AudioDeviceDescriptor>();
    bool enabled = fdp.ConsumeBool();
    audioCollaborativeService.SetCollaborativePlaybackEnabledForDevice(selectedAudioDevice, enabled);
}

void AudioCollaborativeServiceIsCollaborativePlaybackSupportedSimpleFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCollaborativeService &audioCollaborativeService = AudioCollaborativeService::GetAudioCollaborativeService();
    audioCollaborativeService.isCollaborativePlaybackSupported_ = fdp.ConsumeBool();
    bool result = audioCollaborativeService.IsCollaborativePlaybackSupported();
}

void AudioCollaborativeServiceUpdateCollaborativeStateRealFuzzTest(FuzzedDataProvider& fdp)
{
    AudioCollaborativeService &audioCollaborativeService = AudioCollaborativeService::GetAudioCollaborativeService();
    audioCollaborativeService.isCollaborativePlaybackSupported_ = fdp.ConsumeBool();
    audioCollaborativeService.isCollaborativeStateEnabled_ =
        static_cast<CollaborationState>(fdp.ConsumeIntegral<int32_t>());
    audioCollaborativeService.curDeviceAddress_ = "8C-32-23-23-6C-12";
    bool isEnabled = fdp.ConsumeBool();
    if (isEnabled) {
        audioCollaborativeService.addressToCollaborativeEnabledMap_.insert(
            std::make_pair(audioCollaborativeService.curDeviceAddress_,
            static_cast<CollaborativeState>(fdp.ConsumeIntegral<int32_t>())));
    } else {
        audioCollaborativeService.addressToCollaborativeEnabledMap_.clear();
    }
    audioCollaborativeService.UpdateCollaborativeStateReal();
}

void Test(FuzzedDataProvider& fdp)
{
    auto func = fdp.PickValueInArray({
    AudioCollaborativeServiceIsCollaborativePlaybackSupportedFuzzTest,
    AudioCollaborativeServiceIsCollaborativePlaybackSupportedForDeviceFuzzTest,
    AudioCollaborativeServiceUpdateCollaborativeProductIdFuzzTest,
    AudioCollaborativeServiceUpdateCurrentDeviceFuzzTest,
    AudioCollaborativeServiceSetCollaborativePlaybackEnabledForDeviceFuzzTest,
    AudioCollaborativeServiceIsCollaborativePlaybackEnabledForDeviceFuzzTest,
    AudioCollaborativeServiceUpdateCollaborativeStateRealFuzzTest,
    AudioCollaborativeServiceIsCollaborativePlaybackSupportedSimpleFuzzTest,
    });
    func(fdp);
}
} // namespace AudioStandard
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::AudioStandard::FUZZ_INPUT_SIZE_THRESHOLD) {
        return 0;
    }
    FuzzedDataProvider fdp(data, size);
    OHOS::AudioStandard::Test(fdp);
    return 0;
}
