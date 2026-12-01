/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#include <atomic>
#include <thread>
#include "audio_policy_manager.h"
#include "sle_audio_device_manager.h"
#include <fuzzer/FuzzedDataProvider.h>
using namespace std;

namespace OHOS {
namespace AudioStandard {
const int32_t LIMITSIZE = 4;
const size_t THRESHOLD = 10;

class AudioManagerDeviceChangeCallbackFuzzTest : public AudioManagerDeviceChangeCallback {
public:
    AudioManagerDeviceChangeCallbackFuzzTest() {}
    void OnDeviceChange(const DeviceChangeAction &deviceChangeAction) override {}
};

class AudioPreferredOutputDeviceChangeCallbackFuzzTest : public AudioPreferredOutputDeviceChangeCallback {
public:
    AudioPreferredOutputDeviceChangeCallbackFuzzTest() {}
    void OnPreferredOutputDeviceUpdated(const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc) override {}
};

class AudioPreferredInputDeviceChangeCallbackFuzzTest : public AudioPreferredInputDeviceChangeCallback {
public:
    AudioPreferredInputDeviceChangeCallbackFuzzTest() {}
    void OnPreferredInputDeviceUpdated(const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc) override {};
};

class DeviceChangeWithInfoCallbackFuzzTest : public DeviceChangeWithInfoCallback {
public:
    DeviceChangeWithInfoCallbackFuzzTest() {}
    void OnDeviceChangeWithInfo(const uint32_t sessionId, const AudioDeviceDescriptor &deviceInfo,
        const AudioStreamDeviceChangeReasonExt reason, const AudioDeviceDescriptor &preDeviceInfo) override {}

    void OnRecreateStreamEvent(const uint32_t sessionId, const int32_t streamFlag,
        const AudioStreamDeviceChangeReasonExt reason) override {}
};

class AudioManagerAvailableDeviceChangeCallbackFuzzTest : public AudioManagerAvailableDeviceChangeCallback {
public:
    AudioManagerAvailableDeviceChangeCallbackFuzzTest() {}
    void OnAvailableDeviceChange(const AudioDeviceUsage usage, const DeviceChangeAction &deviceChangeAction) override {}
};

class AudioDeviceAnahsFuzzTest : public AudioDeviceAnahs {
public:
    AudioDeviceAnahsFuzzTest() {}

    int32_t OnExtPnpDeviceStatusChanged(std::string anahsStatus, std::string anahsShowType) override
    {
        return 0;
    }
};

class AudioQueryDeviceVolumeBehaviorCallbackFuzzTest : public AudioQueryDeviceVolumeBehaviorCallback {
public:
    AudioQueryDeviceVolumeBehaviorCallbackFuzzTest() {}
    VolumeBehavior OnQueryDeviceVolumeBehavior() override
    {
        VolumeBehavior volumeBehavior;
        return volumeBehavior;
    }
};

class AudioManagerDeviceInfoUpdateCallbackFuzzTest : public AudioManagerDeviceInfoUpdateCallback {
public:
    void OnDeviceInfoUpdate(const DeviceChangeAction &deviceChangeAction){};
};

class SystemVolumeChangeByFilterCallbackFuzzTest : public SystemVolumeChangeByFilterCallback {
public:
    SystemVolumeChangeByFilterCallbackFuzzTest() {}
    void OnSystemVolumeChangeByFilter(const VolumeEvent &volumeEvent) override {}
};

void AudioPolicyManagerOneFuzzTest(FuzzedDataProvider& fdp)
{
    bool block = fdp.ConsumeBool();
    sptr<IAudioPolicy> Ap_gsp = AudioPolicyManager::GetInstance().GetAudioPolicyManagerProxy();
    CallbackChange callbackChange = static_cast<CallbackChange>(fdp.ConsumeIntegral<int32_t>());
    pid_t pid = fdp.ConsumeIntegral<pid_t>();
    uid_t uid = fdp.ConsumeIntegral<uid_t>();
    AudioServerDiedCallBack func;
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    int32_t volumeLevel = fdp.ConsumeIntegral<int32_t>();
    int32_t volumePercentage = fdp.ConsumeIntegral<int32_t>();
    int32_t volumeFlag = fdp.ConsumeIntegral<int32_t>();
    int32_t appUid = fdp.ConsumeIntegral<int32_t>();
    bool muted = fdp.ConsumeBool();
    bool isMute = fdp.ConsumeBool();
    int32_t zoneId = fdp.ConsumeIntegral<int32_t>();
    uid = fdp.ConsumeIntegral<int32_t>();
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    AudioRingerMode ringMode = static_cast<AudioRingerMode>(fdp.ConsumeIntegral<int32_t>());
    AudioScene scene = static_cast<AudioScene>(fdp.ConsumeIntegral<int32_t>());

    AudioPolicyManager::GetInstance().GetAudioPolicyManagerProxy(block);
    AudioPolicyManager::GetInstance().RegisterPolicyCallbackClientFunc(Ap_gsp);
    AudioPolicyManager::GetInstance().RecoverAudioPolicyCallbackClient();
    AudioPolicyManager::GetInstance().SetCallbackStreamInfo(callbackChange);
    AudioPolicyManager::GetInstance().AudioPolicyServerDied(pid, uid);
    AudioPolicyManager::GetInstance().RegisterServerDiedCallBack(func);
    AudioPolicyManager::GetInstance().GetMaxVolumeLevel(volumeType);
    AudioPolicyManager::GetInstance().GetMinVolumeLevel(volumeType);
    AudioPolicyManager::GetInstance().SetSelfAppVolumeLevel(volumeLevel, volumeFlag);
    AudioPolicyManager::GetInstance().SetSystemAppVolumePercentageForUid(appUid, volumePercentage);
    AudioPolicyManager::GetInstance().SetAppVolumeMuted(appUid, muted, volumeFlag);
    AudioPolicyManager::GetInstance().IsAppVolumeMute(appUid, muted, isMute);
    AudioPolicyManager::GetInstance().SetAdjustVolumeForZone(zoneId);
    AudioPolicyManager::GetInstance().SetSystemVolumeLevel(volumeType, volumeLevel, volumeFlag, uid, zoneId);
    AudioPolicyManager::GetInstance().SetSystemVolumeLevelWithDevice(volumeType, volumeLevel, deviceType, volumeFlag);
    AudioPolicyManager::GetInstance().SetRingerMode(ringMode);
    AudioPolicyManager::GetInstance().GetRingerMode();
    AudioPolicyManager::GetInstance().SetAudioScene(scene);
    AudioPolicyManager::GetInstance().SetMicrophoneMute(isMute);
    AudioPolicyManager::GetInstance().SetMicrophoneMuteAudioConfig(isMute);
}

void AudioPolicyManagerTwoFuzzTest(FuzzedDataProvider& fdp)
{
    int32_t volumeLevel = fdp.ConsumeIntegral<int32_t>();
    int32_t volumePercentage = fdp.ConsumeIntegral<int32_t>();
    int32_t appUid = fdp.ConsumeIntegral<int32_t>();
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    int32_t uid = fdp.ConsumeIntegral<int32_t>();
    bool mute = fdp.ConsumeBool();
    bool isLegacy = fdp.ConsumeBool();
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    int32_t streamId = fdp.ConsumeIntegral<int32_t>();
    float volume = fdp.ConsumeFloatingPoint<float>();
    StreamUsage streamUsage = static_cast<StreamUsage>(fdp.ConsumeIntegral<int32_t>());
    AudioStreamInfo streamInfo;
    SourceType source = static_cast<SourceType>(fdp.ConsumeIntegral<int32_t>());
    std::list<std::pair<AudioInterrupt, AudioFocuState>> focusInfoList;
    int32_t zoneId = fdp.ConsumeIntegral<int32_t>();
    CallbackChange callbackChange = static_cast<CallbackChange>(fdp.ConsumeIntegral<int32_t>());
    bool enable = fdp.ConsumeBool();
    bool block = fdp.ConsumeBool();
    AudioRendererInfo rendererInfo;
    AudioCapturerInfo capturerInfo;
    int32_t clientId = fdp.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioFocusInfoChangeCallback> callback;

    AudioPolicyManager::GetInstance().GetSelfAppVolumeLevel(volumeLevel);
    AudioPolicyManager::GetInstance().GetSelfAppVolumePercentage(volumePercentage);
    AudioPolicyManager::GetInstance().GetSystemAppVolumePercentageForUid(appUid, volumePercentage);
    AudioPolicyManager::GetInstance().GetSystemVolumeLevel(volumeType, uid);
    AudioPolicyManager::GetInstance().SetStreamMute(volumeType, mute, isLegacy, deviceType);
    AudioPolicyManager::GetInstance().GetStreamMute(volumeType);
    AudioPolicyManager::GetInstance().SetLowPowerVolume(streamId, volume);
    AudioPolicyManager::GetInstance().GetLowPowerVolume(streamId);
    AudioPolicyManager::GetInstance().GetSingleStreamVolume(streamId);
    AudioPolicyManager::GetInstance().IsStreamActive(volumeType);
    AudioPolicyManager::GetInstance().IsStreamActiveByStreamUsage(streamUsage);
    AudioPolicyManager::GetInstance().IsFastPlaybackSupported(streamInfo, streamUsage);
    AudioPolicyManager::GetInstance().IsFastRecordingSupported(streamInfo, source);
    AudioPolicyManager::GetInstance().GetAudioFocusInfoList(focusInfoList, zoneId);
    AudioPolicyManager::GetInstance().SetClientCallbacksEnable(callbackChange, enable, block);
    AudioPolicyManager::GetInstance().SetCallbackRendererInfo(rendererInfo);
    AudioPolicyManager::GetInstance().SetCallbackCapturerInfo(capturerInfo, -1);
    AudioPolicyManager::GetInstance().RegisterFocusInfoChangeCallback(clientId, callback);
    AudioPolicyManager::GetInstance().UnregisterFocusInfoChangeCallback(clientId);
}

void AudioPolicyManagerThreeFuzzTest(FuzzedDataProvider& fdp)
{
    int32_t appUid = fdp.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioManagerActiveVolumeTypeChangeCallback> volumeTypeChangeCallback;
    std::shared_ptr<AudioManagerAppVolumeChangeCallback> appVolumeChangeCallback;
    int32_t clientId = fdp.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioRingerModeCallback> ringerModeCallback;
    API_VERSION api_v = static_cast<API_VERSION>(fdp.ConsumeIntegral<int32_t>());
    std::shared_ptr<AudioManagerMicrophoneBlockedCallback> microphoneBlockedCallback;
    std::shared_ptr<AudioManagerAudioSceneChangedCallback> audioSceneChangedCallback;
    std::shared_ptr<AudioManagerMicStateChangeCallback> micStateChangeCallback;
    uint32_t sessionID = fdp.ConsumeIntegral<uint32_t>();
    std::shared_ptr<AudioInterruptCallback> interruptCallback;
    uint32_t clientUid = fdp.ConsumeIntegral<int32_t>();
    int32_t zoneId = fdp.ConsumeIntegral<int32_t>();
    int32_t displayId = fdp.ConsumeIntegral<int32_t>();
    int32_t mode = fdp.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioQueryClientTypeCallback> audioQueryClientTypeCallback;
    std::shared_ptr<AudioQueryBundleNameListCallback> audioQueryBundleNameListCallback;
    AudioInterrupt audioInterrupt;
    bool isUpdatedAudioStrategy = fdp.ConsumeBool();

    AudioPolicyManager::GetInstance().SetActiveVolumeTypeCallback(volumeTypeChangeCallback);
    AudioPolicyManager::GetInstance().UnsetActiveVolumeTypeCallback(volumeTypeChangeCallback);
    AudioPolicyManager::GetInstance().SetSelfAppVolumeChangeCallback(appVolumeChangeCallback);
    AudioPolicyManager::GetInstance().UnsetSelfAppVolumeCallback(appVolumeChangeCallback);
    AudioPolicyManager::GetInstance().UnsetAppVolumeCallbackForUid(appVolumeChangeCallback);
    AudioPolicyManager::GetInstance().SetAppVolumeChangeCallbackForUid(appUid, appVolumeChangeCallback);
    AudioPolicyManager::GetInstance().SetRingerModeCallback(clientId, ringerModeCallback, api_v);
    AudioPolicyManager::GetInstance().UnsetRingerModeCallback(clientId);
    AudioPolicyManager::GetInstance().UnsetRingerModeCallback(clientId, ringerModeCallback);
    AudioPolicyManager::GetInstance().SetMicrophoneBlockedCallback(clientId, microphoneBlockedCallback);
    AudioPolicyManager::GetInstance().UnsetMicrophoneBlockedCallback(clientId, microphoneBlockedCallback);
    AudioPolicyManager::GetInstance().SetAudioSceneChangeCallback(clientId, audioSceneChangedCallback);
    AudioPolicyManager::GetInstance().UnsetAudioSceneChangeCallback(audioSceneChangedCallback);
    AudioPolicyManager::GetInstance().SetMicStateChangeCallback(clientId, micStateChangeCallback);
    AudioPolicyManager::GetInstance().UnsetMicStateChangeCallback(micStateChangeCallback);
    AudioPolicyManager::GetInstance().SetAudioInterruptCallback(sessionID, interruptCallback, clientUid, zoneId);
    AudioPolicyManager::GetInstance().UnsetAudioInterruptCallback(sessionID, zoneId);
    AudioPolicyManager::GetInstance().SetQueryClientTypeCallback(audioQueryClientTypeCallback);
    AudioPolicyManager::GetInstance().SetQueryBundleNameListCallback(audioQueryBundleNameListCallback);
    AudioPolicyManager::GetInstance().ActivateAudioInterrupt(audioInterrupt, zoneId, isUpdatedAudioStrategy);
    AudioPolicyManager::GetInstance().DeactivateAudioInterrupt(audioInterrupt, zoneId);
    AudioPolicyManager::GetInstance().ActivatePreemptMode();
    AudioPolicyManager::GetInstance().SetAudioManagerInterruptCallback(clientId, interruptCallback);
    AudioPolicyManager::GetInstance().UnsetAudioManagerInterruptCallback(clientId);
    AudioPolicyManager::GetInstance().SetAppConcurrencyMode(appUid, mode);
    AudioPolicyManager::GetInstance().SetAppSilentOnDisplay(displayId);
}

void AudioPolicyManagerFourFuzzTest(FuzzedDataProvider& fdp)
{
    int32_t clientId = fdp.ConsumeIntegral<int32_t>();
    AudioInterrupt audioInterrupt;
    int32_t zoneId = fdp.ConsumeIntegral<int32_t>();
    int32_t clientPid = fdp.ConsumeIntegral<int32_t>();
    int32_t uid = fdp.ConsumeIntegral<int32_t>();
    std::shared_ptr<VolumeKeyEventCallback> volumeKeyEventCallback;
    std::shared_ptr<VolumeKeyEventCallback> volumeDegreeEventCallback;
    API_VERSION api_v = static_cast<API_VERSION>(fdp.ConsumeIntegral<int32_t>());
    std::shared_ptr<SystemVolumeChangeCallback> systemVolumeChangeCallback;
    std::shared_ptr<AudioRendererStateChangeCallback> audioRendererStateChangeCallback;
    std::vector<std::shared_ptr<AudioRendererStateChangeCallback>> audioRendererStateChangeCallbacks;
    std::shared_ptr<AudioCapturerStateChangeCallback> audioCapturerStateChangeCallback;
    AudioMode mode = AUDIO_MODE_PLAYBACK;
    AudioStreamChangeInfo streamChangeInfo;
    std::shared_ptr<AudioClientTracker> clientTrackerObj;
    AudioRendererInfo rendererInfo;
    AudioCapturerInfo capturerInfo;
    std::shared_ptr<AudioStreamDescriptor> streamDesc;
    uint32_t flag = fdp.ConsumeIntegral<uint32_t>();
    StreamFlagInfo flagInfo;
    flagInfo.audioFlag = flag;
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    std::string networkId = "netWorkId";

    AudioPolicyManager::GetInstance().RequestAudioFocus(clientId, audioInterrupt);
    AudioPolicyManager::GetInstance().AbandonAudioFocus(clientId, audioInterrupt);
    AudioPolicyManager::GetInstance().GetStreamInFocus(zoneId);
    AudioPolicyManager::GetInstance().GetStreamInFocusByUid(uid, zoneId);
    AudioPolicyManager::GetInstance().GetSessionInfoInFocus(audioInterrupt, zoneId);
    AudioPolicyManager::GetInstance().SetVolumeKeyEventCallback(clientPid, volumeKeyEventCallback, api_v);
    AudioPolicyManager::GetInstance().UnsetVolumeKeyEventCallback(volumeKeyEventCallback);
    AudioPolicyManager::GetInstance().SetSystemVolumeChangeCallback(clientPid, systemVolumeChangeCallback);
    AudioPolicyManager::GetInstance().UnsetSystemVolumeChangeCallback(systemVolumeChangeCallback);
    AudioPolicyManager::GetInstance().RegisterAudioRendererEventListener(audioRendererStateChangeCallback);
    AudioPolicyManager::GetInstance().UnregisterAudioRendererEventListener(audioRendererStateChangeCallbacks);
    AudioPolicyManager::GetInstance().UnregisterAudioRendererEventListener(audioRendererStateChangeCallback);
    AudioPolicyManager::GetInstance().RegisterAudioCapturerEventListener(clientPid, audioCapturerStateChangeCallback);
    AudioPolicyManager::GetInstance().UnregisterAudioCapturerEventListener(clientPid);
    AudioPolicyManager::GetInstance().RegisterTracker(mode, streamChangeInfo, clientTrackerObj);
    AudioPolicyManager::GetInstance().UpdateTracker(mode, streamChangeInfo);
    AudioPolicyManager::GetInstance().CreateRendererClient(streamDesc, flagInfo, sessionId, networkId);
    AudioPolicyManager::GetInstance().CreateCapturerClient(streamDesc, flag, sessionId);
    AudioPolicyManager::GetInstance().SetVolumeDegreeCallback(clientPid, volumeDegreeEventCallback, api_v);
    AudioPolicyManager::GetInstance().UnsetVolumeDegreeCallback(volumeDegreeEventCallback);
}

void AudioPolicyManagerFiveFuzzTest(FuzzedDataProvider& fdp)
{
    int32_t clientUid = fdp.ConsumeIntegral<int32_t>();
    StreamSetState streamSetState = static_cast<StreamSetState>(fdp.ConsumeIntegral<int32_t>());
    StreamUsage streamUsage = static_cast<StreamUsage>(fdp.ConsumeIntegral<int32_t>());
    std::string networkId = "networkId";
    std::vector<sptr<VolumeGroupInfo>> infos;
    int32_t groupId = fdp.ConsumeIntegral<int32_t>();
    std::string key = "key";
    std::string uri = "uri";
    int32_t clientPid = fdp.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioRendererPolicyServiceDiedCallback> audioRendererPolicyServiceDiedCallback;
    std::shared_ptr<AudioCapturerPolicyServiceDiedCallback> audioCapturerPolicyServiceDiedCallback;
    VolumeAdjustType adjustType = static_cast<VolumeAdjustType>(fdp.ConsumeIntegral<int32_t>());
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    int32_t volumeLevel = fdp.ConsumeIntegral<int32_t>();
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    SupportedEffectConfig supportedEffectConfig;
    std::shared_ptr<AudioDeviceDescriptor> desc;
    int32_t sessionId = fdp.ConsumeIntegral<int32_t>();

    AudioPolicyManager::GetInstance().UpdateStreamState(clientUid, streamSetState, streamUsage);
    AudioPolicyManager::GetInstance().GetVolumeGroupInfos(networkId, infos);
    AudioPolicyManager::GetInstance().GetNetworkIdByGroupId(groupId, networkId);
    AudioPolicyManager::GetInstance().SetSystemSoundUri(key, uri);
    AudioPolicyManager::GetInstance().GetSystemSoundUri(key);
    AudioPolicyManager::GetInstance().GetMinStreamVolume();
    AudioPolicyManager::GetInstance().GetMaxStreamVolume();
    AudioPolicyManager::GetInstance().RegisterAudioPolicyServerDiedCb(clientPid,
        audioRendererPolicyServiceDiedCallback);
    AudioPolicyManager::GetInstance().RegisterAudioPolicyServerDiedCb(clientPid,
        audioCapturerPolicyServiceDiedCallback);
    AudioPolicyManager::GetInstance().UnregisterAudioPolicyServerDiedCb(clientPid);
    AudioPolicyManager::GetInstance().GetMaxRendererInstances();
    AudioPolicyManager::GetInstance().IsVolumeUnadjustable();
    AudioPolicyManager::GetInstance().AdjustVolumeByStep(adjustType);
    AudioPolicyManager::GetInstance().AdjustSystemVolumeByStep(volumeType, adjustType);
    AudioPolicyManager::GetInstance().GetSystemVolumeInDb(volumeType, volumeLevel, deviceType);
    AudioPolicyManager::GetInstance().QueryEffectSceneMode(supportedEffectConfig);
    AudioPolicyManager::GetInstance().GetHardwareOutputSamplingRate(desc);
    AudioPolicyManager::GetInstance().GetAudioCapturerMicrophoneDescriptors(sessionId);
    AudioPolicyManager::GetInstance().GetAvailableMicrophones();
}

void AudioPolicyManagerSixFuzzTest(FuzzedDataProvider& fdp)
{
    std::string macAddress = "macAddress";
    bool support = fdp.ConsumeBool();
    int32_t volume = fdp.ConsumeIntegral<int32_t>();
    bool updateUi = fdp.ConsumeBool();
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    std::shared_ptr<AudioDeviceDescriptor> descriptor;
    CastType castType = static_cast<CastType>(fdp.ConsumeIntegral<int32_t>());
    std::shared_ptr<AudioDistributedRoutingRoleCallback> audioDistributedRoutingRoleCallback;
    std::string address = "address";
    bool enable = fdp.ConsumeBool();
    std::shared_ptr<AudioDeviceDescriptor> selectedAudioDevice;
    std::shared_ptr<AudioSpatializationEnabledChangeCallback> audioSpatializationEnabledChangeCallback;
    std::shared_ptr<AudioSpatializationEnabledChangeForCurrentDeviceCallback> currentDeviceCallback;
    std::shared_ptr<AudioHeadTrackingEnabledChangeCallback> audioHeadTrackingEnabledChangeCallback;
    std::shared_ptr<AudioNnStateChangeCallback> audioNnStateChangeCallback;

    AudioPolicyManager::GetInstance().SetDeviceAbsVolumeSupported(macAddress, support, volume);
    AudioPolicyManager::GetInstance().SetA2dpDeviceVolume(macAddress, volume, updateUi);
    AudioPolicyManager::GetInstance().SetNearlinkDeviceVolume(macAddress, volumeType, volume, updateUi);
    AudioPolicyManager::GetInstance().ConfigDistributedRoutingRole(descriptor, castType);
    AudioPolicyManager::GetInstance().SetDistributedRoutingRoleCallback(audioDistributedRoutingRoleCallback);
    AudioPolicyManager::GetInstance().UnsetDistributedRoutingRoleCallback();
    AudioPolicyManager::GetInstance().IsSpatializationEnabled();
    AudioPolicyManager::GetInstance().IsSpatializationEnabled(address);
    AudioPolicyManager::GetInstance().IsSpatializationEnabledForCurrentDevice();
    AudioPolicyManager::GetInstance().SetSpatializationEnabled(enable);
    AudioPolicyManager::GetInstance().SetSpatializationEnabled(selectedAudioDevice, enable);
    AudioPolicyManager::GetInstance().IsHeadTrackingEnabled();
    AudioPolicyManager::GetInstance().IsHeadTrackingEnabled(address);
    AudioPolicyManager::GetInstance().SetHeadTrackingEnabled(enable);
    AudioPolicyManager::GetInstance().SetHeadTrackingEnabled(selectedAudioDevice, enable);
    AudioPolicyManager::GetInstance().RegisterSpatializationEnabledEventListener(
        audioSpatializationEnabledChangeCallback);
    AudioPolicyManager::GetInstance().RegisterSpatializationEnabledForCurrentDeviceEventListener(currentDeviceCallback);
    AudioPolicyManager::GetInstance().RegisterHeadTrackingEnabledEventListener(audioHeadTrackingEnabledChangeCallback);
    AudioPolicyManager::GetInstance().RegisterNnStateEventListener(audioNnStateChangeCallback);
    AudioPolicyManager::GetInstance().UnregisterSpatializationEnabledEventListener();
    AudioPolicyManager::GetInstance().UnregisterSpatializationEnabledForCurrentDeviceEventListener();
    AudioPolicyManager::GetInstance().UnregisterHeadTrackingEnabledEventListener();
    AudioPolicyManager::GetInstance().UnregisterNnStateEventListener();
}

void AudioPolicyManagerSevenFuzzTest(FuzzedDataProvider& fdp)
{
    std::string address = "address";
    AudioSpatialDeviceState audioSpatialDeviceState;
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    std::set<int32_t> pids;
    int32_t pid = fdp.ConsumeIntegral<int32_t>();
    pids.insert(pid);
    bool highResExist = fdp.ConsumeBool();
    AudioSessionStrategy strategy;
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    SourceType sourceType = static_cast<SourceType>(fdp.ConsumeIntegral<int32_t>());
    bool isRunning = fdp.ConsumeBool();
    std::shared_ptr<AudioSessionCallback> audioSessionCallback;
    AudioSessionScene audioSessionScene = static_cast<AudioSessionScene>(fdp.ConsumeIntegral<int32_t>());
    std::shared_ptr<AudioSessionStateChangedCallback> stateChangedCallback;

    AudioPolicyManager::GetInstance().IsHeadTrackingSupported();
    AudioPolicyManager::GetInstance().IsHeadTrackingSupportedForDevice(address);
    AudioPolicyManager::GetInstance().UpdateSpatialDeviceState(audioSpatialDeviceState);
    AudioPolicyManager::GetInstance().GetConverterConfig();
    AudioPolicyManager::GetInstance().IsHighResolutionExist();
    AudioPolicyManager::GetInstance().SetHighResolutionExist(highResExist);
    AudioPolicyManager::GetInstance().ActivateAudioSession(strategy);
    AudioPolicyManager::GetInstance().DeactivateAudioSession();
    AudioPolicyManager::GetInstance().IsAudioSessionActivated();
    AudioPolicyManager::GetInstance().SetInputDevice(deviceType, sessionId, sourceType, isRunning);
    AudioPolicyManager::GetInstance().SetAudioSessionCallback(audioSessionCallback);
    AudioPolicyManager::GetInstance().UnsetAudioSessionCallback();
    AudioPolicyManager::GetInstance().UnsetAudioSessionCallback(audioSessionCallback);
    AudioPolicyManager::GetInstance().SetAudioSessionScene(audioSessionScene);
    AudioPolicyManager::GetInstance().SetAudioSessionStateChangeCallback(stateChangedCallback);
    AudioPolicyManager::GetInstance().UnsetAudioSessionStateChangeCallback();
    AudioPolicyManager::GetInstance().UnsetAudioSessionStateChangeCallback(stateChangedCallback);
}

void AudioPolicyManagerEightFuzzTest(FuzzedDataProvider& fdp)
{
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    std::shared_ptr<AudioSessionCurrentDeviceChangedCallback> deviceChangedCallback;
    AudioSpatializationSceneType spatializationSceneType =
        static_cast<AudioSpatializationSceneType>(fdp.ConsumeIntegral<int32_t>());
    int32_t deviceId = fdp.ConsumeIntegral<int32_t>();
    std::string macAddress = "macAddress";
    std::shared_ptr<HeadTrackingDataRequestedChangeCallback> HTDRcallback;
    std::shared_ptr<AudioDeviceRefiner> audioDeviceRefiner;
    std::shared_ptr<AudioClientInfoMgrCallback> audioClientInfoMgrCallback;
    AudioStreamChangeInfo streamChangeInfo;
    int32_t sessionId = fdp.ConsumeIntegral<int32_t>();
    bool isMuted = fdp.ConsumeBool();
    int32_t appUid = fdp.ConsumeIntegral<int32_t>();

    AudioPolicyManager::GetInstance().GetDefaultOutputDevice(deviceType);
    AudioPolicyManager::GetInstance().SetDefaultOutputDevice(deviceType);
    AudioPolicyManager::GetInstance().SetAudioSessionCurrentDeviceChangeCallback(deviceChangedCallback);
    AudioPolicyManager::GetInstance().UnsetAudioSessionCurrentDeviceChangeCallback();
    AudioPolicyManager::GetInstance().UnsetAudioSessionCurrentDeviceChangeCallback(deviceChangedCallback);
    AudioPolicyManager::GetInstance().GetSpatializationSceneType();
    AudioPolicyManager::GetInstance().SetSpatializationSceneType(spatializationSceneType);
    AudioPolicyManager::GetInstance().GetMaxAmplitude(deviceId);
    AudioPolicyManager::GetInstance().DisableSafeMediaVolume();
    AudioPolicyManager::GetInstance().IsHeadTrackingDataRequested(macAddress);
    AudioPolicyManager::GetInstance().RegisterHeadTrackingDataRequestedEventListener(macAddress, HTDRcallback);
    AudioPolicyManager::GetInstance().UnregisterHeadTrackingDataRequestedEventListener(macAddress);
    AudioPolicyManager::GetInstance().SetAudioDeviceRefinerCallback(audioDeviceRefiner);
    AudioPolicyManager::GetInstance().UnsetAudioDeviceRefinerCallback();
    AudioPolicyManager::GetInstance().SetAudioClientInfoMgrCallback(audioClientInfoMgrCallback);
    AudioPolicyManager::GetInstance().ResetClientTrackerStubMap();
    AudioPolicyManager::GetInstance().CheckAndRemoveClientTrackerStub(AUDIO_MODE_PLAYBACK, streamChangeInfo);
    AudioPolicyManager::GetInstance().RemoveClientTrackerStub(sessionId);
    AudioPolicyManager::GetInstance().SetAppRingMuted(appUid, isMuted);
}

void AudioPolicyManagerNiNeFuzzTest(FuzzedDataProvider& fdp)
{
    bool isMute = fdp.ConsumeBool();
    int32_t clientUid = fdp.ConsumeIntegral<int32_t>();
    PolicyType type = static_cast<PolicyType>(fdp.ConsumeIntegral<int32_t>());
    std::string countryCode = "countryCode";
    int32_t ltonetype = fdp.ConsumeIntegral<int32_t>();
    vector<shared_ptr<AudioRendererChangeInfo>> audioRendererChangeInfos;
    vector<shared_ptr<AudioCapturerChangeInfo>> audioCapturerChangeInfos;
    StreamUsage streamUsage = static_cast<StreamUsage>(fdp.ConsumeIntegral<int32_t>());
    std::string address = "address";
    int32_t volumeDegree = fdp.ConsumeIntegral<int32_t>();
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(fdp.ConsumeIntegral<int32_t>());
    int32_t volumeFlag = fdp.ConsumeIntegral<int32_t>();
    uid_t uid = fdp.ConsumeIntegral<uid_t>();

    AudioPolicyManager::GetInstance().SetMicrophoneMutePersistent(isMute, type);
    AudioPolicyManager::GetInstance().GetPersistentMicMuteState();
    AudioPolicyManager::GetInstance().IsMicrophoneMute();
    AudioPolicyManager::GetInstance().GetAudioScene();
    AudioPolicyManager::GetInstance().GetSystemActiveVolumeType(clientUid);
    AudioPolicyManager::GetInstance().GetSupportedTones(countryCode);
    AudioPolicyManager::GetInstance().GetToneConfig(ltonetype, countryCode);
    AudioPolicyManager::GetInstance().GetCurrentRendererChangeInfos(audioRendererChangeInfos);
    AudioPolicyManager::GetInstance().GetCurrentCapturerChangeInfos(audioCapturerChangeInfos);
    AudioPolicyManager::GetInstance().GetSpatializationState(streamUsage);
    AudioPolicyManager::GetInstance().IsSpatializationSupported();
    AudioPolicyManager::GetInstance().IsSpatializationSupportedForDevice(address);
    AudioPolicyManager::GetInstance().SetSystemVolumeDegree(volumeType, volumeDegree, volumeFlag, uid);
    AudioPolicyManager::GetInstance().GetSystemVolumeDegree(volumeType, uid);
    AudioPolicyManager::GetInstance().GetMinVolumeDegree(volumeType);
}

void AudioPolicyManagerDeviceOneFuzzTest(FuzzedDataProvider& fdp)
{
    sptr<AudioRendererFilter> audioRendererFilter;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors;
    int32_t uid = fdp.ConsumeIntegral<int32_t>();
    sptr<AudioCapturerFilter> audioCapturerFilter;
    AudioDeviceUsage audioDevUsage = static_cast<AudioDeviceUsage>(fdp.ConsumeIntegral<int32_t>());
    DeviceFlag deviceFlag = static_cast<DeviceFlag>(fdp.ConsumeIntegral<int32_t>());
    AudioRendererInfo rendererInfo;
    bool forceNoBTPermission = fdp.ConsumeBool();
    AudioCapturerInfo capturerInfo;
    bool active = fdp.ConsumeBool();
    int32_t clientId = fdp.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioManagerDeviceChangeCallback> audioManagerDeviceChangeCallback;
    std::shared_ptr<AudioPreferredOutputDeviceChangeCallback> outputDeviceChangeCallback;
    std::shared_ptr<AudioPreferredInputDeviceChangeCallback> inputDeviceChangeCallback;

    AudioPolicyManager::GetInstance().SelectOutputDevice(audioRendererFilter, audioDeviceDescriptors);
    AudioPolicyManager::GetInstance().SelectInputDevice(audioCapturerFilter, audioDeviceDescriptors);
    AudioPolicyManager::GetInstance().ExcludeOutputDevices(audioDevUsage, audioDeviceDescriptors);
    AudioPolicyManager::GetInstance().UnexcludeOutputDevices(audioDevUsage, audioDeviceDescriptors);
    AudioPolicyManager::GetInstance().GetExcludedDevices(audioDevUsage);
    AudioPolicyManager::GetInstance().GetDevices(deviceFlag);
    AudioPolicyManager::GetInstance().GetDevicesInner(deviceFlag);
    AudioPolicyManager::GetInstance().GetPreferredOutputDeviceDescriptors(rendererInfo, forceNoBTPermission);
    AudioPolicyManager::GetInstance().GetPreferredInputDeviceDescriptors(capturerInfo);
    AudioPolicyManager::GetInstance().GetOutputDevice(audioRendererFilter);
    AudioPolicyManager::GetInstance().GetInputDevice(audioCapturerFilter);
    AudioPolicyManager::GetInstance().SetDeviceActive(DEVICE_TYPE_SPEAKER, active, uid);
    AudioPolicyManager::GetInstance().GetActiveOutputDevice();
    AudioPolicyManager::GetInstance().GetDmDeviceType();
    AudioPolicyManager::GetInstance().GetActiveInputDevice();
    AudioPolicyManager::GetInstance().SetDeviceChangeCallback(clientId, deviceFlag, audioManagerDeviceChangeCallback);
    AudioPolicyManager::GetInstance().UnsetDeviceChangeCallback(clientId, deviceFlag, audioManagerDeviceChangeCallback);
    AudioPolicyManager::GetInstance().SetPreferredOutputDeviceChangeCallback(rendererInfo, outputDeviceChangeCallback);
    AudioPolicyManager::GetInstance().SetPreferredInputDeviceChangeCallback(capturerInfo, inputDeviceChangeCallback);
    AudioPolicyManager::GetInstance().UnsetPreferredOutputDeviceChangeCallback(outputDeviceChangeCallback);
    AudioPolicyManager::GetInstance().UnsetPreferredInputDeviceChangeCallback(inputDeviceChangeCallback);
}

void AudioPolicyManagerDeviceTwoFuzzTest(FuzzedDataProvider& fdp)
{
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>();
    std::weak_ptr<DeviceChangeWithInfoCallback> deviceChangeWithInfoCallback;
    AudioDeviceUsage audioDevUsage = static_cast<AudioDeviceUsage>(fdp.ConsumeIntegral<int32_t>());
    int32_t clientId = fdp.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioManagerAvailableDeviceChangeCallback> AMADCCallback;
    bool active = fdp.ConsumeBool();
    std::string address = "address";
    int32_t uid = fdp.ConsumeIntegral<int32_t>();
    AudioStreamChangeInfo streamChangeInfo;
    AudioStreamDeviceChangeReasonExt reason;
    PreferredType preferredType = static_cast<PreferredType>(fdp.ConsumeIntegral<int32_t>());
    std::shared_ptr<AudioDeviceDescriptor> desc;
    std::shared_ptr<AudioDeviceAnahs> audioDeviceAnahs;
    bool isConnected = fdp.ConsumeBool();
    DeviceInfoUpdateCommand command = static_cast<DeviceInfoUpdateCommand>(fdp.ConsumeIntegral<int32_t>());
    std::shared_ptr<SleAudioOperationCallback> sleAudioOperationCallback;
    std::shared_ptr<PreferredDeviceSetCallback> preferredDeviceSetCallback;

    AudioPolicyManager::GetInstance().RegisterDeviceChangeWithInfoCallback(sessionId, deviceChangeWithInfoCallback);
    AudioPolicyManager::GetInstance().UnregisterDeviceChangeWithInfoCallback(sessionId);
    AudioPolicyManager::GetInstance().GetAvailableDevices(audioDevUsage);
    AudioPolicyManager::GetInstance().SetAvailableDeviceChangeCallback(clientId, audioDevUsage, AMADCCallback);
    AudioPolicyManager::GetInstance().UnsetAvailableDeviceChangeCallback(clientId, audioDevUsage);
    AudioPolicyManager::GetInstance().SetCallDeviceActive(DEVICE_TYPE_SPEAKER, active, address, uid);
    AudioPolicyManager::GetInstance().GetActiveBluetoothDevice();
    AudioPolicyManager::GetInstance().TriggerFetchDevice(reason);
    AudioPolicyManager::GetInstance().SetPreferredDevice(preferredType, desc, uid);
    AudioPolicyManager::GetInstance().SetAudioDeviceAnahsCallback(audioDeviceAnahs);
    AudioPolicyManager::GetInstance().UnsetAudioDeviceAnahsCallback();
    AudioPolicyManager::GetInstance().SetDeviceConnectionStatus(desc, isConnected);
    AudioPolicyManager::GetInstance().UpdateDeviceInfo(desc, command);
    AudioPolicyManager::GetInstance().SetSleAudioOperationCallback(sleAudioOperationCallback);
    AudioPolicyManager::GetInstance().RegisterPreferredDeviceSetCallback(preferredDeviceSetCallback);
    AudioPolicyManager::GetInstance().UnregisterPreferredDeviceSetCallback(preferredDeviceSetCallback);
}

void AudioPolicyManagerIsDeviceActiveFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    InternalDeviceType deviceType = static_cast<InternalDeviceType>(fdp.ConsumeIntegral<int32_t>());
    audioPolicyManager.IsDeviceActive(deviceType);
}

void AudioPolicyManagerUnsetDeviceChangeCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    int32_t clientId = fdp.ConsumeIntegral<int32_t>();
    DeviceFlag flag = static_cast<DeviceFlag>(fdp.ConsumeIntegral<int32_t>());
    std::shared_ptr<AudioManagerDeviceChangeCallback> cb = std::make_shared<AudioManagerDeviceChangeCallbackFuzzTest>();
    audioPolicyManager.audioPolicyClientStubCB_ = new(std::nothrow) AudioPolicyClientStubImpl();

    audioPolicyManager.UnsetDeviceChangeCallback(clientId, flag, cb);
}

void AudioPolicyManagerSetPreferredInputDeviceChangeCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;

    std::shared_ptr<AudioPreferredInputDeviceChangeCallback> callback =
        std::make_shared<AudioPreferredInputDeviceChangeCallbackFuzzTest>();
    audioPolicyManager.audioPolicyClientStubCB_ = new(std::nothrow) AudioPolicyClientStubImpl();
    AudioCapturerInfo capturerInfo;
    audioPolicyManager.isAudioPolicyClientRegisted_ = fdp.ConsumeBool();
    audioPolicyManager.SetPreferredInputDeviceChangeCallback(capturerInfo, callback);
}

void AudioPolicyManagerUnsetPreferredOutputDeviceChangeCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    audioPolicyManager.audioPolicyClientStubCB_ = new(std::nothrow) AudioPolicyClientStubImpl();
    std::shared_ptr<AudioPreferredOutputDeviceChangeCallback> callback =
        std::make_shared<AudioPreferredOutputDeviceChangeCallbackFuzzTest>();
    audioPolicyManager.UnsetPreferredOutputDeviceChangeCallback(callback);
}

void AudioPolicyManagerUnsetPreferredInputDeviceChangeCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    audioPolicyManager.audioPolicyClientStubCB_ = new(std::nothrow) AudioPolicyClientStubImpl();
    std::shared_ptr<AudioPreferredInputDeviceChangeCallback> callback =
        std::make_shared<AudioPreferredInputDeviceChangeCallbackFuzzTest>();
    audioPolicyManager.UnsetPreferredInputDeviceChangeCallback(callback);
}

void AudioPolicyManagerRegisterDeviceChangeWithInfoCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    audioPolicyManager.audioPolicyClientStubCB_ = new(std::nothrow) AudioPolicyClientStubImpl();
    std::shared_ptr<DeviceChangeWithInfoCallback> callbackByshared =
        std::make_shared<DeviceChangeWithInfoCallbackFuzzTest>();
    std::weak_ptr<DeviceChangeWithInfoCallback> callback = callbackByshared;
    uint32_t sessionID = fdp.ConsumeIntegral<uint32_t>();
    audioPolicyManager.isAudioPolicyClientRegisted_ = fdp.ConsumeBool();
    audioPolicyManager.RegisterDeviceChangeWithInfoCallback(sessionID, callback);
}

void AudioPolicyManagerUnregisterDeviceChangeWithInfoCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    audioPolicyManager.audioPolicyClientStubCB_ = new(std::nothrow) AudioPolicyClientStubImpl();
    uint32_t sessionID = fdp.ConsumeIntegral<uint32_t>();
    audioPolicyManager.UnregisterDeviceChangeWithInfoCallback(sessionID);
}

void AudioPolicyManagerSetAvailableDeviceChangeCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    int32_t clientId = fdp.ConsumeIntegral<int32_t>();
    AudioDeviceUsage usage = static_cast<AudioDeviceUsage>(fdp.ConsumeIntegral<int32_t>());
    std::shared_ptr<AudioManagerAvailableDeviceChangeCallback> callback =
        make_shared<AudioManagerAvailableDeviceChangeCallbackFuzzTest>();

    audioPolicyManager.SetAvailableDeviceChangeCallback(clientId, usage, callback);
}

void AudioPolicyManagerSetAudioDeviceAnahsCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    audioPolicyManager.audioPolicyClientStubCB_ = new(std::nothrow) AudioPolicyClientStubImpl();
    bool isNullptr = fdp.ConsumeBool();
    if (isNullptr) {
        audioPolicyManager.audioPolicyClientStubCB_ = nullptr;
    }
    std::shared_ptr<AudioDeviceAnahs> callback = make_shared<AudioDeviceAnahsFuzzTest>();

    audioPolicyManager.SetAudioDeviceAnahsCallback(callback);
}

void AudioPolicyManagerSetSleAudioOperationCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    std::shared_ptr<SleAudioOperationCallback> callback(&SleAudioDeviceManager::GetInstance(),
        [](SleAudioOperationCallback *) {});

    audioPolicyManager.SetSleAudioOperationCallback(callback);
}

void AudioPolicyManagerAddUidStreamsToAudioZoneFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    int32_t zoneId = fdp.ConsumeIntegral<int32_t>();
    const auto count = fdp.ConsumeIntegral<uint8_t>();
    std::set<AudioZoneStream> streams;
    for (uint8_t i = 0; i < count; ++i) {
        StreamUsage usage = static_cast<StreamUsage>(fdp.ConsumeIntegral<int32_t>());
        streams.insert(AudioZoneStream(usage));
    }

    audioPolicyManager.AddUidStreamsToAudioZone(zoneId, fdp.ConsumeIntegral<int32_t>(), streams);
}

void AudioPolicyManagerRemoveUidStreamsFromAudioZoneFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    int32_t zoneId = fdp.ConsumeIntegral<int32_t>();
    const auto count = fdp.ConsumeIntegral<uint8_t>();
    std::set<AudioZoneStream> streams;
    for (uint8_t i = 0; i < count; ++i) {
        StreamUsage usage = static_cast<StreamUsage>(fdp.ConsumeIntegral<int32_t>());
        streams.insert(AudioZoneStream(usage));
    }

    audioPolicyManager.RemoveUidStreamsFromAudioZone(zoneId, fdp.ConsumeIntegral<int32_t>(), streams);
}

void AudioPolicyManagerRestoreOutputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    DeviceType devType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    std::string macAddress = "test";
    sptr<AudioRendererFilter> filter;
    audioPolicyManager.SelectPrivateDevice(devType, macAddress);
    audioPolicyManager.ForceSelectDevice(devType, macAddress, filter);
    audioPolicyManager.SetActiveHfpDevice(macAddress);
    audioPolicyManager.RestoreOutputDevice(filter);
}

void AudioPolicyManagerSelectInputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    std::shared_ptr<AudioDeviceDescriptor> audioDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    audioPolicyManager.SelectInputDevice(audioDeviceDescriptor);
}

void AudioPolicyManagerSetDeviceInfoUpdateCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    int32_t clientId = fdp.ConsumeIntegral<int32_t>();
    audioPolicyManager.audioPolicyClientStubCB_ = new(std::nothrow) AudioPolicyClientStubImpl();
    audioPolicyManager.isAudioPolicyClientRegisted_.store(true);
    const std::shared_ptr<AudioManagerDeviceInfoUpdateCallback> callback =
        std::make_shared<AudioManagerDeviceInfoUpdateCallbackFuzzTest>();
    audioPolicyManager.SetDeviceInfoUpdateCallback(clientId, callback);
}

void AudioPolicyManagerUnsetDeviceInfoUpdateCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    int32_t clientId = fdp.ConsumeIntegral<int32_t>();
    std::shared_ptr<AudioManagerDeviceInfoUpdateCallback> cb =
        std::make_shared<AudioManagerDeviceInfoUpdateCallbackFuzzTest>();
    audioPolicyManager.audioPolicyClientStubCB_ = new(std::nothrow) AudioPolicyClientStubImpl();
    audioPolicyManager.UnsetDeviceInfoUpdateCallback(clientId, cb);
}

void AudioPolicyManagerGetSelectedInputDeviceFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    audioPolicyManager.ClearSelectedInputDevice();
    audioPolicyManager.GetSelectedInputDevice();
}

void AudioPolicyManagerPreferBluetoothAndNearlinkRecordFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    BluetoothAndNearlinkPreferredRecordCategory category =
        static_cast<BluetoothAndNearlinkPreferredRecordCategory>(fdp.ConsumeIntegral<int32_t>());
    audioPolicyManager.PreferBluetoothAndNearlinkRecord(category);
    audioPolicyManager.GetPreferBluetoothAndNearlinkRecord();
}

void AudioPolicyManagerSetDeviceVolumeBehaviorFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    std::string networkId = "networkId";
    DeviceType deviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    VolumeBehavior volumeBehavior;
    audioPolicyManager.SetDeviceVolumeBehavior(networkId, deviceType, volumeBehavior);
}

void AudioPolicyManagerSetQueryDeviceVolumeBehaviorCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    std::shared_ptr<AudioQueryDeviceVolumeBehaviorCallback> callback =
        std::make_shared<AudioQueryDeviceVolumeBehaviorCallbackFuzzTest>();
    audioPolicyManager.SetQueryDeviceVolumeBehaviorCallback(callback);
}

void AudioPolicyManagerPersonalizedFuzzTest(FuzzedDataProvider& fdp)
{
    bool enable = fdp.ConsumeBool();
    std::shared_ptr<AudioDeviceDescriptor> selectedAudioDevice;
    std::string address = "test_address";
    int32_t fd = fdp.ConsumeIntegral<int32_t>();
    int64_t length = fdp.ConsumeIntegral<int64_t>();
    std::shared_ptr<AudioPersonalizedSpatializationEnabledChangeCallback> callback;

    AudioPolicyManager::GetInstance().SetPersonalizedSpatializationEnabled(selectedAudioDevice, enable);
    AudioPolicyManager::GetInstance().IsPersonalizedSpatializationEnabled(address);
    AudioPolicyManager::GetInstance().DownloadPersonalizedHRTF(fd, length);
    AudioPolicyManager::GetInstance().RegisterPersonalizedSpatializationEnabledEventListener(callback);
    AudioPolicyManager::GetInstance().IsPersonalizedSpatializationSupported();
    AudioPolicyManager::GetInstance().UnregisterPersonalizedSpatializationEnabledEventListener();
}

void AudioPolicyManagerSetSystemVolumeChangeByFilterCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    int32_t clientPid = fdp.ConsumeIntegral<int32_t>();
    SystemVolumeFilter filter;
    filter.uid = fdp.ConsumeIntegral<int32_t>();
    std::shared_ptr<SystemVolumeChangeByFilterCallback> callback =
        std::make_shared<SystemVolumeChangeByFilterCallbackFuzzTest>();
    audioPolicyManager.audioPolicyClientStubCB_ = new(std::nothrow) AudioPolicyClientStubImpl();
    audioPolicyManager.isAudioPolicyClientRegisted_ = fdp.ConsumeBool();
    audioPolicyManager.SetSystemVolumeChangeByFilterCallback(clientPid, filter, callback);
}

void AudioPolicyManagerUnsetSystemVolumeChangeByFilterCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    AudioPolicyManager audioPolicyManager;
    audioPolicyManager.audioPolicyClientStubCB_ = new(std::nothrow) AudioPolicyClientStubImpl();
    bool isNullptr = fdp.ConsumeBool();
    std::shared_ptr<SystemVolumeChangeByFilterCallback> callback;
    if (!isNullptr) {
        callback = std::make_shared<SystemVolumeChangeByFilterCallbackFuzzTest>();
    }
    audioPolicyManager.UnsetSystemVolumeChangeByFilterCallback(callback);
}

void Test(FuzzedDataProvider& fdp)
{
    auto func = fdp.PickValueInArray({
    AudioPolicyManagerOneFuzzTest,
    AudioPolicyManagerTwoFuzzTest,
    AudioPolicyManagerThreeFuzzTest,
    AudioPolicyManagerFourFuzzTest,
    AudioPolicyManagerFiveFuzzTest,
    AudioPolicyManagerSixFuzzTest,
    AudioPolicyManagerSevenFuzzTest,
    AudioPolicyManagerEightFuzzTest,
    AudioPolicyManagerNiNeFuzzTest,
    AudioPolicyManagerDeviceOneFuzzTest,
    AudioPolicyManagerDeviceTwoFuzzTest,
    AudioPolicyManagerIsDeviceActiveFuzzTest,
    AudioPolicyManagerUnsetDeviceChangeCallbackFuzzTest,
    AudioPolicyManagerSetPreferredInputDeviceChangeCallbackFuzzTest,
    AudioPolicyManagerUnsetPreferredOutputDeviceChangeCallbackFuzzTest,
    AudioPolicyManagerUnsetPreferredInputDeviceChangeCallbackFuzzTest,
    AudioPolicyManagerRegisterDeviceChangeWithInfoCallbackFuzzTest,
    AudioPolicyManagerUnregisterDeviceChangeWithInfoCallbackFuzzTest,
    AudioPolicyManagerSetAvailableDeviceChangeCallbackFuzzTest,
    AudioPolicyManagerSetAudioDeviceAnahsCallbackFuzzTest,
    AudioPolicyManagerSetSleAudioOperationCallbackFuzzTest,
    AudioPolicyManagerAddUidStreamsToAudioZoneFuzzTest,
    AudioPolicyManagerRemoveUidStreamsFromAudioZoneFuzzTest,
    AudioPolicyManagerRestoreOutputDeviceFuzzTest,
    AudioPolicyManagerSelectInputDeviceFuzzTest,
    AudioPolicyManagerSetDeviceInfoUpdateCallbackFuzzTest,
    AudioPolicyManagerUnsetDeviceInfoUpdateCallbackFuzzTest,
    AudioPolicyManagerGetSelectedInputDeviceFuzzTest,
    AudioPolicyManagerPreferBluetoothAndNearlinkRecordFuzzTest,
    AudioPolicyManagerSetDeviceVolumeBehaviorFuzzTest,
    AudioPolicyManagerSetQueryDeviceVolumeBehaviorCallbackFuzzTest,
    AudioPolicyManagerPersonalizedFuzzTest,
    AudioPolicyManagerSetSystemVolumeChangeByFilterCallbackFuzzTest,
    AudioPolicyManagerUnsetSystemVolumeChangeByFilterCallbackFuzzTest,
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
