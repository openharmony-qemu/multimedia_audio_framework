/*
* Copyright (c) 2025-2026 Huawei Device Co., Ltd.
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
#include <cstring>
#include "audio_log.h"
#include "audio_info.h"
#include "audio_volume.h"
#include <fuzzer/FuzzedDataProvider.h>
namespace OHOS {
namespace AudioStandard {
using namespace std;

const size_t THRESHOLD = 10;
static int32_t NUM_2 = 2;

const vector<AudioStreamType> AudioStreamTypeVec = {
    STREAM_DEFAULT,
    STREAM_VOICE_CALL,
    STREAM_MUSIC,
    STREAM_RING,
    STREAM_MEDIA,
    STREAM_VOICE_ASSISTANT,
    STREAM_SYSTEM,
    STREAM_ALARM,
    STREAM_NOTIFICATION,
    STREAM_BLUETOOTH_SCO,
    STREAM_ENFORCED_AUDIBLE,
    STREAM_DTMF,
    STREAM_TTS,
    STREAM_ACCESSIBILITY,
    STREAM_RECORDING,
    STREAM_MOVIE,
    STREAM_GAME,
    STREAM_SPEECH,
    STREAM_SYSTEM_ENFORCED,
    STREAM_ULTRASONIC,
    STREAM_WAKEUP,
    STREAM_VOICE_MESSAGE,
    STREAM_NAVIGATION,
    STREAM_INTERNAL_FORCE_STOP,
    STREAM_SOURCE_VOICE_CALL,
    STREAM_VOICE_COMMUNICATION,
    STREAM_VOICE_RING,
    STREAM_VOICE_CALL_ASSISTANT,
    STREAM_CAMCORDER,
    STREAM_APP,
    STREAM_TYPE_MAX,
    STREAM_ALL,
};

void GetVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t sessionId = 1;
    uint32_t index = fdp.ConsumeIntegral<uint32_t>() % AudioStreamTypeVec.size();
    int32_t volumeType = AudioStreamTypeVec[index];
    uint32_t pipeId = fdp.ConsumeIntegral<uint32_t>();
    struct VolumeValues volumes = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    float volume = AudioVolume::GetInstance()->GetVolume(sessionId, volumeType, pipeId, &volumes);
}

void GetDoNotDisturbStatusVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t index = fdp.ConsumeIntegral<uint32_t>() % AudioStreamTypeVec.size();
    int32_t volumeType = AudioStreamTypeVec[index];
    int32_t appUid = fdp.ConsumeIntegral<int32_t>();
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    AudioVolume* audioVolumeTest = AudioVolume::GetInstance();
    audioVolumeTest->isDoNotDisturbStatus_ = fdp.ConsumeIntegral<uint8_t>() % NUM_2;
    bool isSystemApp = fdp.ConsumeIntegral<uint8_t>() % NUM_2;
    VkbMode isVKB = static_cast<VkbMode>(fdp.ConsumeIntegral<uint8_t>() % NUM_2);
    audioVolumeTest->streamVolume_.clear();
    audioVolumeTest->streamVolume_.insert({sessionId,
        std::make_shared<StreamVolume>(0, 0, 0, 0, 0, isSystemApp, 0, isVKB)});
    audioVolumeTest->GetDoNotDisturbStatusVolume(volumeType, appUid, sessionId);
}

void SetDoNotDisturbStatusWhiteListVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    std::vector<std::map<std::string, std::string>> doNotDisturbStatusWhiteList;
    std::map<std::string, std::string> obj;
    obj["123"] = "1";
    doNotDisturbStatusWhiteList.push_back(obj);
    int32_t volumeType = fdp.ConsumeIntegral<int32_t>();
    int32_t appUid = fdp.ConsumeIntegral<int32_t>();
    int32_t sessionId = fdp.ConsumeIntegral<int32_t>();
    AudioVolume::GetInstance()->SetDoNotDisturbStatusWhiteListVolume(doNotDisturbStatusWhiteList);
    AudioVolume::GetInstance()->GetDoNotDisturbStatusVolume(volumeType, appUid, sessionId);
}

void SetDoNotDisturbStatusFuzzTest(FuzzedDataProvider& fdp)
{
    bool isDoNotDisturbStatus = fdp.ConsumeIntegral<uint8_t>() % NUM_2;
    AudioVolume::GetInstance()->SetDoNotDisturbStatus(isDoNotDisturbStatus);
}

void GetStreamVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    float lowPowerFactor = fdp.ConsumeFloatingPoint<float>();
    AudioVolume::GetInstance()->SetStreamVolumeLowPowerFactor(sessionId, lowPowerFactor);
    AudioVolume::GetInstance()->GetStreamVolume(sessionId);
}

void GetHistoryVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    AudioVolume::GetInstance()->GetHistoryVolume(sessionId);
}

void SetHistoryVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    float volume = fdp.ConsumeFloatingPoint<float>();
    AudioVolume::GetInstance()->SetHistoryVolume(sessionId, volume);
    AudioVolume::GetInstance()->GetHistoryVolume(sessionId);
}

void SaveAdjustStreamVolumeInfoFuzzTest(FuzzedDataProvider& fdp)
{
    AudioVolume *audioVolume = AudioVolume::GetInstance();
    if (audioVolume == nullptr) {
        return;
    }
    float volume = fdp.ConsumeFloatingPoint<float>();
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    std::string invocationTime  = GetTime();
    int32_t adjustStreamVolumeCount = static_cast<int32_t>(AdjustStreamVolume::DUCK_VOLUME_INFO) + 1;
    AdjustStreamVolume adjustStreamVolume =
        static_cast<AdjustStreamVolume>(fdp.ConsumeIntegral<uint8_t>() % adjustStreamVolumeCount);
    uint32_t code = static_cast<uint32_t>(adjustStreamVolume);
    audioVolume->SaveAdjustStreamVolumeInfo(volume, sessionId, invocationTime, code);
}

void GetStreamVolumeInfoFuzzTest(FuzzedDataProvider& fdp)
{
    AudioVolume *audioVolume = AudioVolume::GetInstance();
    if (audioVolume == nullptr) {
        return;
    }
    float volume = fdp.ConsumeFloatingPoint<float>();
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    std::string invocationTime  = GetTime();
    uint32_t code = fdp.ConsumeIntegral<uint32_t>();
    audioVolume->SaveAdjustStreamVolumeInfo(volume, sessionId, invocationTime, code);
    int32_t adjustStreamVolumeCount = static_cast<int32_t>(AdjustStreamVolume::DUCK_VOLUME_INFO) + 1;
    AdjustStreamVolume adjustStreamVolume =
        static_cast<AdjustStreamVolume>(fdp.ConsumeIntegral<uint8_t>() % adjustStreamVolumeCount);
    AdjustStreamVolume volumeType = static_cast<AdjustStreamVolume>(adjustStreamVolume);
    audioVolume->GetStreamVolumeInfo(volumeType);
}

void GetAppVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioVolume* audioVolumeTest = AudioVolume::GetInstance();
    int32_t appUid = fdp.ConsumeIntegral<int32_t>();
    int32_t adjustStreamVolumeCount = static_cast<int32_t>(AudioVolumeMode::AUDIOSTREAM_VOLUMEMODE_APP_INDIVIDUAL) + 1;
    AudioVolumeMode mode = static_cast<AudioVolumeMode>(fdp.ConsumeIntegral<uint8_t>() % adjustStreamVolumeCount);
    audioVolumeTest->appVolume_.clear();
    audioVolumeTest->GetAppVolume(appUid, mode);
}

void SetAppVolumeMuteFuzzTest(FuzzedDataProvider& fdp)
{
    AudioVolume* audioVolumeTest = AudioVolume::GetInstance();
    int32_t appUid = fdp.ConsumeIntegral<int32_t>();
    bool isMuted = fdp.ConsumeIntegral<int32_t>() % NUM_2;
    audioVolumeTest->appVolume_.clear();
    audioVolumeTest->streamVolume_.clear();
    audioVolumeTest->SetAppVolumeMute(appUid, isMuted);
}

void SetAppVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioVolume* audioVolumeTest = AudioVolume::GetInstance();
    int32_t appUid = fdp.ConsumeIntegral<int32_t>();
    float volume = fdp.ConsumeFloatingPoint<float>();
    int32_t volumeLevel = fdp.ConsumeIntegral<int32_t>();
    bool isMuted = fdp.ConsumeIntegral<int32_t>() % NUM_2;
    AppVolume appVolume(appUid, volume, volumeLevel, isMuted);
    appVolume.totalVolume_ = fdp.ConsumeIntegral<int32_t>();
    audioVolumeTest->appVolume_.clear();
    audioVolumeTest->streamVolume_.clear();
    audioVolumeTest->SetAppVolume(appVolume);
}

void SetDefaultAppVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    AudioVolume* audioVolumeTest = AudioVolume::GetInstance();
    int32_t level = fdp.ConsumeIntegral<int32_t>();
    audioVolumeTest->SetDefaultAppVolume(level);
}

void SetSystemVolume1FuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t pipeId = fdp.ConsumeIntegral<uint32_t>();
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    float volume = fdp.ConsumeFloatingPoint<float>();
    int32_t volumeLevel = fdp.ConsumeIntegral<int32_t>();
    bool isMuted = fdp.ConsumeIntegral<int32_t>() % NUM_2;
    PipeVolume pipeVolume(pipeId, volumeType, volume, volumeLevel, isMuted);
    AudioVolume::GetInstance()->SetPipeVolume(pipeVolume);
}

void SetSystemVolumeMuteFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t pipeId = fdp.ConsumeIntegral<uint32_t>();
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    bool isMuted = fdp.ConsumeIntegral<int32_t>() % NUM_2;
    AudioVolume::GetInstance()->SetPipeVolumeMute(pipeId, volumeType, isMuted);
}

void ConvertStreamTypeStrToIntFuzzTest(FuzzedDataProvider& fdp)
{
    std::vector<std::string> streamTypeVec = {"ring", "test"};
    uint32_t streamTypeCount = fdp.ConsumeIntegral<uint32_t>() % streamTypeVec.size();
    std::string streamType = streamTypeVec[streamTypeCount];
    AudioVolume::GetInstance()->ConvertStreamTypeStrToInt(streamType);
}

void IsSameVolumeFuzzTest(FuzzedDataProvider& fdp)
{
    float x = fdp.ConsumeFloatingPoint<float>();
    float y = fdp.ConsumeFloatingPoint<float>();
    AudioVolume::GetInstance()->IsSameVolume(x, y);
}

void DumpFuzzTest(FuzzedDataProvider& fdp)
{
    std::string dumpString = "abc";
    AudioVolume::GetInstance()->Dump(dumpString);
}

void MonitorFuzzTest(FuzzedDataProvider& fdp)
{
    AudioVolume *audioVolume = AudioVolume::GetInstance();
    if (audioVolume == nullptr) {
        return;
    }
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    int32_t streamType = fdp.ConsumeIntegral<int32_t>();
    int32_t streamUsage = fdp.ConsumeIntegral<int32_t>();
    int32_t uid = fdp.ConsumeIntegral<int32_t>();
    int32_t pid = fdp.ConsumeIntegral<int32_t>();
    bool isSystemApp = fdp.ConsumeIntegral<int32_t>() % NUM_2;
    int32_t mode = fdp.ConsumeIntegral<int32_t>();
    VkbMode isVKB = static_cast<VkbMode>(fdp.ConsumeIntegral<uint8_t>() % NUM_2);
    audioVolume->streamVolume_.clear();
    audioVolume->streamVolume_.insert({sessionId,
        std::make_shared<StreamVolume>(sessionId, streamType, streamUsage, uid, pid, isSystemApp, mode, isVKB)});
    audioVolume->Monitor(sessionId, fdp.ConsumeIntegral<int32_t>() % NUM_2);
}

void SetFadeoutStateFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t streamIndex = fdp.ConsumeIntegral<uint32_t>();
    int32_t fadePauseStateCount = static_cast<int32_t>(FadePauseState::INVALID_STATE) + 1;
    uint32_t fadeoutState = static_cast<FadePauseState>(fdp.ConsumeIntegral<uint8_t>() % fadePauseStateCount);
    AudioVolume::GetInstance()->SetFadeoutState(streamIndex, fadeoutState);
}

void GetFadeoutStateFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t streamIndex = fdp.ConsumeIntegral<uint32_t>();
    AudioVolume::GetInstance()->fadeoutState_.clear();
    AudioVolume::GetInstance()->GetFadeoutState(streamIndex);
}

void RemoveFadeoutStateFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t streamIndex = fdp.ConsumeIntegral<uint32_t>();
    int32_t fadePauseStateCount = static_cast<int32_t>(FadePauseState::INVALID_STATE) + 1;
    uint32_t fadeoutState = static_cast<FadePauseState>(fdp.ConsumeIntegral<uint8_t>() % fadePauseStateCount);
    AudioVolume::GetInstance()->SetFadeoutState(streamIndex, fadeoutState);
    AudioVolume::GetInstance()->RemoveFadeoutState(streamIndex);
}

void SetStopFadeoutStateFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t streamIndex = fdp.ConsumeIntegral<uint32_t>();
    int32_t fadePauseStateCount = static_cast<int32_t>(FadePauseState::INVALID_STATE) + 1;
    uint32_t fadeoutState = static_cast<FadePauseState>(fdp.ConsumeIntegral<uint8_t>() % fadePauseStateCount);
    AudioVolume::GetInstance()->SetStopFadeoutState(streamIndex, fadeoutState);
}

void GetStopFadeoutStateFuzzTest(FuzzedDataProvider& fdp)
{
    AudioVolume *audioVolume = AudioVolume::GetInstance();
    if (audioVolume == nullptr) {
        return;
    }
    uint32_t streamIndex = fdp.ConsumeIntegral<uint32_t>();
    audioVolume->GetStopFadeoutState(streamIndex);
}

void RemoveStopFadeoutStateFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t streamIndex = fdp.ConsumeIntegral<uint32_t>();
    int32_t fadePauseStateCount = static_cast<int32_t>(FadePauseState::INVALID_STATE) + 1;
    uint32_t fadeoutState = static_cast<FadePauseState>(fdp.ConsumeIntegral<uint8_t>() % fadePauseStateCount);
    AudioVolume::GetInstance()->SetStopFadeoutState(streamIndex, fadeoutState);
    AudioVolume::GetInstance()->RemoveStopFadeoutState(streamIndex);
}

void SetOffloadEnableFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t streamIndex = fdp.ConsumeIntegral<uint32_t>();
    int32_t offloadEnable = fdp.ConsumeIntegral<int32_t>();
    AudioVolume::GetInstance()->SetOffloadEnable(streamIndex, offloadEnable);
}

void GetOffloadEnableFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t streamIndex = fdp.ConsumeIntegral<uint32_t>();
    AudioVolume::GetInstance()->GetOffloadEnable(streamIndex);
}

void SetOffloadTypeFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t streamIndex = fdp.ConsumeIntegral<uint32_t>();
    int32_t offloadType = fdp.ConsumeIntegral<int32_t>();
    AudioVolume::GetInstance()->SetOffloadType(streamIndex, offloadType);
}

void GetOffloadTypeFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t streamIndex = fdp.ConsumeIntegral<uint32_t>();
    AudioVolume::GetInstance()->GetOffloadType(streamIndex);
}

void SetDualStreamVolumeMuteFuzzTest(FuzzedDataProvider& fdp)
{
    AudioVolume* audioVolumeTest = AudioVolume::GetInstance();
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    int32_t streamType = fdp.ConsumeIntegral<int32_t>();
    int32_t streamUsage = fdp.ConsumeIntegral<int32_t>();
    int32_t uid = fdp.ConsumeIntegral<int32_t>();
    int32_t pid = fdp.ConsumeIntegral<int32_t>();
    bool isSystemApp = fdp.ConsumeIntegral<uint8_t>() % NUM_2;
    int32_t mode = fdp.ConsumeIntegral<int32_t>();
    VkbMode isVKB = static_cast<VkbMode>(fdp.ConsumeIntegral<uint8_t>() % NUM_2);
    audioVolumeTest->streamVolume_.clear();
    audioVolumeTest->streamVolume_.insert({sessionId,
        std::make_shared<StreamVolume>(sessionId, streamType, streamUsage, uid, pid, isSystemApp, mode, isVKB)});
    bool isDualMuted = fdp.ConsumeIntegral<uint8_t>() % NUM_2;
    audioVolumeTest->SetDualStreamVolumeMute(sessionId, isDualMuted);
}

void SetAppRingMutedFuzzTest(FuzzedDataProvider& fdp)
{
    AudioVolume* audioVolumeTest = AudioVolume::GetInstance();
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    int32_t appUid = fdp.ConsumeIntegral<int32_t>();
    int32_t streamUsage = fdp.ConsumeIntegral<int32_t>();
    int32_t pid = fdp.ConsumeIntegral<int32_t>();
    bool isSystemApp = fdp.ConsumeIntegral<uint8_t>() % NUM_2;
    int32_t mode = fdp.ConsumeIntegral<int32_t>();
    VkbMode isVKB = static_cast<VkbMode>(fdp.ConsumeIntegral<uint8_t>() % NUM_2);
    audioVolumeTest->streamVolume_.clear();
    audioVolumeTest->streamVolume_.insert({sessionId,
        std::make_shared<StreamVolume>(sessionId, STREAM_RING, streamUsage, appUid, pid, isSystemApp, mode, isVKB)});
    bool isMuted = fdp.ConsumeIntegral<uint8_t>() % NUM_2;
    audioVolumeTest->SetAppRingMuted(appUid, isMuted);
}

void GetDurationMsFuzzTest(FuzzedDataProvider& fdp)
{
    AudioVolume* audioVolumeTest = AudioVolume::GetInstance();
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    int32_t streamType = fdp.ConsumeIntegral<int32_t>();
    int32_t streamUsage = fdp.ConsumeIntegral<int32_t>();
    int32_t uid = fdp.ConsumeIntegral<int32_t>();
    int32_t pid = fdp.ConsumeIntegral<int32_t>();
    bool isSystemApp = fdp.ConsumeIntegral<uint8_t>() % NUM_2;
    int32_t mode = fdp.ConsumeIntegral<int32_t>();
    VkbMode isVKB = static_cast<VkbMode>(fdp.ConsumeIntegral<uint8_t>() % NUM_2);
    audioVolumeTest->streamVolume_.clear();
    audioVolumeTest->streamVolume_.insert({sessionId,
        std::make_shared<StreamVolume>(sessionId, streamType, streamUsage, uid, pid, isSystemApp, mode, isVKB)});
    float volume = fdp.ConsumeFloatingPoint<float>();
    uint32_t durationMs = fdp.ConsumeIntegral<uint32_t>();
    audioVolumeTest->SetHistoryVolume(sessionId, volume, durationMs);
    audioVolumeTest->GetDurationMs(sessionId);
}

void GetDoNotDisturbStaVolInternalFuzzTest(FuzzedDataProvider& fdp)
{
    AudioVolume* audioVolumeTest = AudioVolume::GetInstance();
    int32_t volumeType = fdp.ConsumeIntegral<int32_t>();
    int32_t appUid = fdp.ConsumeIntegral<int32_t>();
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    bool isDoNotDisturb = fdp.ConsumeIntegral<uint8_t>() % NUM_2;
    audioVolumeTest->SetDoNotDisturbStatus(isDoNotDisturb);
    audioVolumeTest->GetDoNotDisturbStatusVolumeInternal(volumeType, appUid, sessionId);
}

void Test(FuzzedDataProvider& fdp)
{
    auto func = fdp.PickValueInArray({
    GetVolumeFuzzTest,
    GetDoNotDisturbStatusVolumeFuzzTest,
    SetDoNotDisturbStatusWhiteListVolumeFuzzTest,
    SetDoNotDisturbStatusFuzzTest,
    GetStreamVolumeFuzzTest,
    GetHistoryVolumeFuzzTest,
    SetHistoryVolumeFuzzTest,
    SaveAdjustStreamVolumeInfoFuzzTest,
    GetStreamVolumeInfoFuzzTest,
    GetAppVolumeFuzzTest,
    SetAppVolumeMuteFuzzTest,
    SetAppVolumeFuzzTest,
    SetDefaultAppVolumeFuzzTest,
    SetSystemVolume1FuzzTest,
    SetSystemVolumeMuteFuzzTest,
    ConvertStreamTypeStrToIntFuzzTest,
    IsSameVolumeFuzzTest,
    DumpFuzzTest,
    MonitorFuzzTest,
    SetFadeoutStateFuzzTest,
    GetFadeoutStateFuzzTest,
    RemoveFadeoutStateFuzzTest,
    SetStopFadeoutStateFuzzTest,
    GetStopFadeoutStateFuzzTest,
    RemoveStopFadeoutStateFuzzTest,
    SetOffloadEnableFuzzTest,
    GetOffloadEnableFuzzTest,
    SetOffloadTypeFuzzTest,
    GetOffloadTypeFuzzTest,
    SetDualStreamVolumeMuteFuzzTest,
    SetAppRingMutedFuzzTest,
    GetDurationMsFuzzTest,
    GetDoNotDisturbStaVolInternalFuzzTest,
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
