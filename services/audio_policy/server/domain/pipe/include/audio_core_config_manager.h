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
#ifndef AUDIO_CORE_CONFIG_MANAGER_H
#define AUDIO_CORE_CONFIG_MANAGER_H

#include <string>
#include <vector>
#include <set>
#include <unordered_map>
#include "singleton.h"
#include "audio_group_handle.h"
#include "audio_info.h"
#include "audio_device_descriptor.h"
#include "audio_utils.h"
#include "audio_errors.h"
#include "audio_definition_adapter_info.h"
#include "audio_device_manager.h"

namespace OHOS {
namespace AudioStandard {

struct RequiredPipeInfo {
    std::string adapterName;
    uint32_t routeFlag = AUDIO_FLAG_NONE;
};

class AudioCoreConfigManager {
public:
    static AudioCoreConfigManager& GetInstance()
    {
        static AudioCoreConfigManager instance;
        return instance;
    }
    bool Init(bool isRefresh = false);
    
    void OnAudioPolicyConfigXmlParsingCompleted();

    // custom parser callback
    void OnXmlParsingCompleted(const std::unordered_map<ClassType, std::list<AudioModuleInfo>> &xmldata);
    void OnAudioLatencyParsed(uint64_t latency);
    void OnFastFormatParsed(AudioSampleFormat format);
    void OnSinkLatencyParsed(uint32_t latency);
    void OnVolumeGroupParsed(std::unordered_map<std::string, std::string>& volumeGroupData);
    void OnInterruptGroupParsed(std::unordered_map<std::string, std::string>& interruptGroupData);
    void OnGlobalConfigsParsed(PolicyGlobalConfigs &globalConfigs);
    void OnVoipConfigParsed(bool enableFastVoip);
    void OnUpdateRouteSupport(bool isSupported);
    void OnUpdateAnahsSupport(std::string anahsShowType);
    void OnUpdateEac3Support(bool isSupported);
    void OnHasEarpieceParsed(bool hasEarpiece);
    void OnMultSupMode(bool supportMultSupMode);
    void OnSupportUltraFast(bool supportUltraFast);
    void OnSupportArmUsbUltraFast(bool supportArmUsbUltraFast);
    void OnIsSupportIndependentPipe(bool isSupportIndependentPipe);

    void SetEcEnableState(bool ecEnableState);
    
    // update
    void SetNormalVoipFlag(const bool &normalVoipFlag);
    void UpdateStreamPropInfo(const std::string &adapterName, const std::string &pipeName,
        const std::list<DeviceStreamInfo> &deviceStreamInfo, const std::list<std::string> &supportDevices,
        const std::string &networkId);
    void ClearStreamPropInfo(const std::string &adapterName, const std::string &pipeName,
        const std::string &networkId);
    void UpdateDynamicCapturerConfig(ClassType type, const AudioModuleInfo moduleInfo);

    // query
    bool GetModuleListByType(ClassType type, std::list<AudioModuleInfo>& moduleList);
    void GetDeviceClassInfo(std::unordered_map<ClassType, std::list<AudioModuleInfo>> &deviceClassInfo);
    std::string GetGroupName(const std::string& deviceName, const GroupType type);
    int32_t GetMaxRendererInstances();
    int32_t GetMaxCapturersInstances();
    int32_t GetMaxFastRenderersInstances();
    bool IsSupportInnerCaptureOffload();
    bool IsSupportIndependentPipe();
    int32_t GetVoipRendererFlag(const std::string &sinkPortName, const std::string &networkId,
        const AudioSamplingRate &samplingRate);
    bool GetNormalVoipFlag();
    int32_t GetAudioLatencyFromXml() const;
    AudioSampleFormat GetFastFormat() const;
    uint32_t GetSinkLatencyFromXml() const;
    void GetAudioAdapterInfos(std::unordered_map<AudioAdapterType, std::shared_ptr<PolicyAdapterInfo>> &adapterInfoMap);
    void GetVolumeGroupData(std::unordered_map<std::string, std::string>& volumeGroupData);
    void GetInterruptGroupData(std::unordered_map<std::string, std::string>& interruptGroupData);
    void GetGlobalConfigs(PolicyGlobalConfigs &globalConfigs);
    int32_t GetHwEncodingTypeMaxBitrate();
    void SetHwEncodingTypeMaxBitrate(int32_t maxBitrate);
    bool CheckAudioRendererStreamInfoSupport(const AudioStreamInfo &streamInfo);
    bool CheckRendererGeneralParamsValid(const AudioStreamInfo &streamInfo);
    bool CheckHwEncodingBitrateSupport(const AudioStreamInfo &streamInfo);
    bool GetVoipConfig();
    bool GetUpdateRouteSupport();
    bool GetAdapterInfoFlag();
    bool GetAdapterInfoByType(AudioAdapterType type, std::shared_ptr<PolicyAdapterInfo> &info);
    bool IsSupportedDeviceTypeByAdapterType(AudioAdapterType adapterType, DeviceType deviceType);
    bool GetHasEarpiece();
    bool GetUltraFastFlag();
    bool CheckDeviceSupportUltraFast(DeviceType deviceType, AudioPipeRole role);
    bool GetArmUsbUltraFastFlag();
    bool GetTrueUltraFastFlag();
    void CheckTrueUltraFastPipe();
    bool GetUltraFastFlag(const std::string &adapterName, AudioPipeRole role);
    // Match ultra-fast flags and stream profiles from XML; ARM USB uses device source parameters.
    bool IsUltraFastRecordingDeviceSupported(const AudioStreamInfo &streamInfo,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices);
    bool IsFastStreamSupported(AudioStreamInfo &streamInfo,
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc);
    bool GetFastStreamSupport(AudioStreamInfo &streamInfo, std::shared_ptr<AdapterDeviceInfo> &deviceInfo);
    uint32_t GetStreamPropInfoSize(const std::string &adapterName, const std::string &pipeName,
        const std::string &networkId);

    uint32_t GetRouteFlag(std::shared_ptr<AudioStreamDescriptor> &desc);
    void GetStreamPropInfo(std::shared_ptr<AudioStreamDescriptor> &desc, std::shared_ptr<PipeStreamPropInfo> &info);
#ifdef MULTI_BUS_ENABLE
    void GetStreamPropInfo(std::shared_ptr<AudioStreamDescriptor> &desc, std::shared_ptr<PipeStreamPropInfo> &info,
                           const std::vector<std::string> &busAddresses);
#endif
    std::shared_ptr<PipeStreamPropInfo> GetStreamPropInfoFromPipe(std::shared_ptr<AdapterPipeInfo> &info,
        const AudioStreamInfo &streamInfo, const std::string &networkId = LOCAL_NETWORK_ID);
    bool MatchStreamPropInfo(std::shared_ptr<PipeStreamPropInfo> &info,
        std::shared_ptr<AdapterPipeInfo> &adapterPipeInfo, const AudioStreamInfo &streamInfo,
        const std::string &networkId = LOCAL_NETWORK_ID);
    bool SupportImplicitConversion(std::shared_ptr<AudioStreamDescriptor> &desc);
    void GetTargetSourceTypeAndMatchingFlag(SourceType source, bool &useMatchingPropInfo);
    DirectPlaybackMode GetDirectPlaybackSupport(std::shared_ptr<AudioDeviceDescriptor> desc,
        const AudioStreamInfo &streamInfo);
    bool GetPlaybackStreamSupport(AudioStreamInfo &streamInfo, uint32_t flag,
        std::shared_ptr<AudioDeviceDescriptor> &audioDeviceDesc);
    bool IsMultichannelPlaybackSupported(AudioStreamInfo &streamInfo,
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc);
    bool IsDirectPlaybackSupported(AudioStreamInfo &streamInfo,
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc, int32_t usage);
    bool IsOffloadPlaybackSupported(AudioStreamInfo &streamInfo,
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc, int32_t usage);
    bool NeedUidCheckForOffloadPipe(const std::shared_ptr<AudioStreamDescriptor> &desc);
    bool IsStreamPropMatch(const AudioStreamInfo &streamInfo, std::list<std::shared_ptr<PipeStreamPropInfo>> &infos);
    bool GetSupportMultSupMode();
    bool PreferMultiChannelPipe(std::shared_ptr<AudioStreamDescriptor> &desc);
    std::shared_ptr<PipeStreamPropInfo> GetStreamPropInfoForMultiChannel(
        std::shared_ptr<AudioStreamDescriptor> &desc, std::shared_ptr<AdapterPipeInfo> &info,
        AudioChannelLayout channelLayout);
    std::shared_ptr<PipeStreamPropInfo> GetAvailableStreamPropInfoForDevice(
        const std::list<std::shared_ptr<PipeStreamPropInfo>> &streamPropInfos, DeviceType deviceType);
    AudioPolicyConfigData &GetAudioPolicyConfigData() const { return audioPolicyConfig_; }
    bool IsDeviceSimulated(std::shared_ptr<AudioDeviceDescriptor> desc);

    void AddRequiredPipe(const RequiredPipeInfo &pipeInfo);
    std::vector<RequiredPipeInfo> GetRequiredPipes();

    AudioCoreConfigManager() : audioDeviceManager_(AudioDeviceManager::GetAudioDeviceManager()),
        audioPolicyConfig_(AudioPolicyConfigData::GetInstance())
    {
    }
    ~AudioCoreConfigManager()
    {
    }
private:
    void UpdateStreamSampleInfo(std::shared_ptr<AudioStreamDescriptor> desc,
                                AudioStreamInfo &streamInfo);
    void UpdateBasicStreamInfo(std::shared_ptr<AudioStreamDescriptor> desc, std::shared_ptr<AdapterPipeInfo> pipeInfo,
        AudioStreamInfo &streamInfo);
    void GetStreamPropInfoForRecord(std::shared_ptr<AudioStreamDescriptor> desc,
        std::shared_ptr<AdapterPipeInfo> adapterPipeInfo, std::shared_ptr<PipeStreamPropInfo> &info,
        const AudioStreamInfo &streamInfo);
    void GetStreamPropInfoWithFallback(std::shared_ptr<AudioStreamDescriptor> &desc,
        std::shared_ptr<AdapterDeviceInfo> &deviceInfo, std::shared_ptr<PipeStreamPropInfo> &info,
        std::shared_ptr<AudioDeviceDescriptor> &newDeviceDesc);
    std::shared_ptr<PipeStreamPropInfo> GetArmUsbUltraFastRecordProp(
        const std::shared_ptr<AudioDeviceDescriptor> &device, const std::shared_ptr<AdapterPipeInfo> &pipe);
    std::shared_ptr<AdapterPipeInfo> GetNormalRecordAdapterInfo(std::shared_ptr<AudioStreamDescriptor> desc);
    std::list<std::shared_ptr<PipeStreamPropInfo>> SelectStreamPropInfo(
        std::list<std::shared_ptr<PipeStreamPropInfo>> &streamPropInfos,
        const std::function<bool(std::shared_ptr<PipeStreamPropInfo>)> &limitFunc);
    void SortStreamPropInfosBySampleRate(std::list<std::shared_ptr<PipeStreamPropInfo>> &dynamicStreamPropInfos);
    std::shared_ptr<PipeStreamPropInfo> GetSuitableStreamPropInfo(const AudioSampleFormat &format,
        uint32_t sampleRate, std::list<std::shared_ptr<PipeStreamPropInfo>> &dynamicStreamPropInfos);
    std::shared_ptr<PipeStreamPropInfo> GetDynamicStreamPropInfoFromPipe(std::shared_ptr<AdapterPipeInfo> &info,
        AudioStreamInfo matchStreamInfo, const std::string &networkId);
    AudioSampleFormat ParseFormat(const std::string format);
    void CheckDynamicCapturerConfig(std::shared_ptr<AudioStreamDescriptor> desc,
        std::shared_ptr<PipeStreamPropInfo> &info);
    std::shared_ptr<PipeStreamPropInfo> GetDynamicStreamPropInfoFromPipeForViVid(
        std::shared_ptr<AdapterPipeInfo> &info, AudioStreamInfo streamInfo, const std::string &networkId);

    bool xmlHasLoaded_ = false;
    bool ecEnableState_ = false;

    std::unordered_map<ClassType, std::list<AudioModuleInfo>> deviceClassInfo_ = {};
    std::unordered_map<ClassType, AudioModuleInfo> dynamicCapturerConfig_ = {};
    bool hasEarpiece_ = false;
    bool isUpdateRouteSupported_ = true;
    bool isSupportEac3_ = false;
    std::unordered_map<std::string, std::string> volumeGroupData_;
    std::unordered_map<std::string, std::string> interruptGroupData_;
    PolicyGlobalConfigs globalConfigs_;
    bool enableFastVoip_ = false;
    uint64_t audioLatencyInMsec_ = 50;
    uint32_t sinkLatencyInMsec_ {0};
    AudioSampleFormat fastFormat_ = SAMPLE_S16LE;
    bool normalVoipFlag_ = false;
    bool supportMultSupMode_ = false;
    bool supportUltraFast_ = false;
    bool supportArmUsbUltraFast_ = false;
    bool supportTrueUltraFast_ = false;
    bool isSupportIndependentPipe_ = false;

    std::atomic<bool> isAdapterInfoMap_ = false;
    AudioDeviceManager &audioDeviceManager_;

    AudioPolicyConfigData &audioPolicyConfig_;

    std::optional<float> isSupportInnerCaptureOffload_ = std::nullopt;
    std::vector<RequiredPipeInfo> requiredPipes_;
    std::unordered_map<AudioAdapterType, std::set<DeviceType>> supportedDeviceTypeCache_;
};

} // namespace AudioStandard
} // namespace OHOS

#endif // AUDIO_CORE_CONFIG_MANAGER_H
