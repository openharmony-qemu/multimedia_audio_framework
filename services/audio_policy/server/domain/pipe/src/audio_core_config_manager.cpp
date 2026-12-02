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
#ifndef LOG_TAG
#define LOG_TAG "AudioCoreConfigManager"
#endif

#include "audio_core_config_manager.h"
#include "audio_utils.h"

#include <algorithm>

#include "audio_policy_config_parser.h"
#include "audio_source_strategy_parser.h"
#include "audio_policy_utils.h"
#include "audio_device_utils.h"
#include "audio_core_service.h"
#include "audio_bus_selector.h"

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B84
namespace OHOS {
namespace AudioStandard {

constexpr int32_t MS_PER_S = 1000;
static const unsigned int BUFFER_CALC_20MS = (20 * SOURCE_PERIOD_SIZE);
static const char* MAX_RENDERERS_NAME = "maxRenderers";
static const char* MAX_CAPTURERS_NAME = "maxCapturers";
static const char* MAX_FAST_RENDERERS_NAME = "maxFastRenderers";
static const char* OFFLOAD_INNER_CAPTURE_SUPPORT_NAME = "offloadInnerCaptureSupport";
static const char* TTS_OUT_SUPPORT_NAME = "ttsOutSupport";

const int32_t DEFAULT_MAX_OUTPUT_NORMAL_INSTANCES = 128;
const int32_t DEFAULT_MAX_INPUT_NORMAL_INSTANCES = 16;
const int32_t DEFAULT_MAX_FAST_NORMAL_INSTANCES = 6;

const uint32_t PC_MIC_CHANNEL_NUM = 4;
const uint32_t HEADPHONE_CHANNEL_NUM = 2;

const uint32_t FRAMES_PER_SEC = 50;
constexpr uint32_t SUPPORT_FAST_AND_ULTRA_FAST = 1;

// next: configed in xml
const std::set<AudioSampleFormat> FAST_OUTPUT_SUPPORTED_FORMATS = {
    SAMPLE_S16LE,
    SAMPLE_S32LE,
    SAMPLE_F32LE
};

const std::map<DeviceType, ClassType> dynamicCaptureConfigMap = {
    { DEVICE_TYPE_USB_ARM_HEADSET, ClassType::TYPE_USB },
};

static AudioSamplingRate SelectMatchingSampleRate(const std::list<std::shared_ptr<PipeStreamPropInfo>> matchInfos,
    AudioSamplingRate sampleRate)
{
    CHECK_AND_RETURN_RET_LOG(!matchInfos.empty(), AudioSamplingRate::SAMPLE_RATE_8000, "matchInfos is empty");
    AudioSamplingRate selectResult = AudioSamplingRate::SAMPLE_RATE_8000;
    for (auto &streamProp : matchInfos) {
        CHECK_AND_CONTINUE(streamProp != nullptr);
        selectResult = static_cast<AudioSamplingRate>(streamProp->sampleRate_);
        CHECK_AND_RETURN_RET(selectResult < sampleRate, selectResult);
    }
    return selectResult;
}

bool AudioCoreConfigManager::Init(bool isRefresh)
{
    if (xmlHasLoaded_ && !isRefresh) {
        AUDIO_WARNING_LOG("Unexpected Duplicate Load AudioPolicyConfig!");
        return false;
    }
    std::unique_ptr<AudioPolicyConfigParser> audioPolicyConfigParser = make_unique<AudioPolicyConfigParser>(*this);
    CHECK_AND_RETURN_RET_LOG(audioPolicyConfigParser != nullptr, false, "AudioPolicyConfigParser create failed");
    bool ret = audioPolicyConfigParser->LoadConfiguration();
    if (!ret) {
        AudioPolicyUtils::GetInstance().WriteServiceStartupError("Audio Policy Config Load Configuration failed");
        AUDIO_ERR_LOG("Audio Policy Config Load Configuration failed");
        return ret;
    }

    std::unique_ptr<AudioSourceStrategyParser> audioSourceStrategyParser = make_unique<AudioSourceStrategyParser>();
    CHECK_AND_RETURN_RET_LOG(audioSourceStrategyParser != nullptr, false, "AudioSourceStrategyParser create failed");
    ret = audioSourceStrategyParser->LoadConfig();
    if (ret == false) {
        AudioPolicyUtils::GetInstance().WriteServiceStartupError("Audio SourceStrategy Load Configuration failed");
        AUDIO_ERR_LOG("Audio SourceStrategy Load Configuration failed");
    }

    xmlHasLoaded_ = true;
    return ret;
}

void AudioCoreConfigManager::SetEcEnableState(bool ecEnableState)
{
    ecEnableState_ = ecEnableState;
}

void AudioCoreConfigManager::OnAudioPolicyConfigXmlParsingCompleted()
{
    AUDIO_INFO_LOG("AdapterInfo num [%{public}zu]", audioPolicyConfig_.adapterInfoMap.size());
    CHECK_AND_RETURN_LOG(!audioPolicyConfig_.adapterInfoMap.empty(),
        "Parse audio policy xml failed, received data is empty");

    audioPolicyConfig_.Reorganize();
    CheckTrueUltraFastPipe();
    isAdapterInfoMap_.store(true);
}

void AudioCoreConfigManager::CheckTrueUltraFastPipe()
{
    supportTrueUltraFast_ = false;
    for (auto &adapterIt : audioPolicyConfig_.adapterInfoMap) {
        for (auto &pipeInfo : adapterIt.second->pipeInfos) {
            if (pipeInfo->role_ == PIPE_ROLE_OUTPUT &&
                (pipeInfo->supportFlags_ & AUDIO_OUTPUT_FLAG_ULTRA_FAST)) {
                supportTrueUltraFast_ = true;
                break;
            }
        }
        if (supportTrueUltraFast_) { break; }
    }
    AUDIO_INFO_LOG("supportTrueUltraFast_ = %{public}d", supportTrueUltraFast_);
}

void AudioCoreConfigManager::OnXmlParsingCompleted(
    const std::unordered_map<ClassType, std::list<AudioModuleInfo>> &xmlData)
{
    AUDIO_INFO_LOG("device class num [%{public}zu]", xmlData.size());
    CHECK_AND_RETURN_LOG(!xmlData.empty(), "failed to parse xml file. Received data is empty");

    deviceClassInfo_ = xmlData;
}

void AudioCoreConfigManager::OnAudioLatencyParsed(uint64_t latency)
{
    audioLatencyInMsec_ = latency;
}

void AudioCoreConfigManager::OnFastFormatParsed(AudioSampleFormat format)
{
    fastFormat_ = format;
    AUDIO_INFO_LOG("fast format is %{public}d", fastFormat_);
}

AudioSampleFormat AudioCoreConfigManager::GetFastFormat() const
{
    return fastFormat_;
}

void AudioCoreConfigManager::OnSinkLatencyParsed(uint32_t latency)
{
    sinkLatencyInMsec_ = latency;
}

void AudioCoreConfigManager::OnVolumeGroupParsed(std::unordered_map<std::string, std::string>& volumeGroupData)
{
    AUDIO_INFO_LOG("group data num [%{public}zu]", volumeGroupData.size());
    CHECK_AND_RETURN_LOG(!volumeGroupData.empty(), "failed to parse xml file. Received data is empty");

    volumeGroupData_ = volumeGroupData;
}

void AudioCoreConfigManager::OnInterruptGroupParsed(std::unordered_map<std::string, std::string>& interruptGroupData)
{
    AUDIO_INFO_LOG("group data num [%{public}zu]", interruptGroupData.size());
    CHECK_AND_RETURN_LOG(!interruptGroupData.empty(), "failed to parse xml file. Received data is empty");

    interruptGroupData_ = interruptGroupData;
}

void AudioCoreConfigManager::OnUpdateRouteSupport(bool isSupported)
{
    isUpdateRouteSupported_ = isSupported;
}

void AudioCoreConfigManager::OnGlobalConfigsParsed(PolicyGlobalConfigs &globalConfigs)
{
    globalConfigs_ = globalConfigs;
}

void AudioCoreConfigManager::OnVoipConfigParsed(bool enableFastVoip)
{
    enableFastVoip_ = enableFastVoip;
}

void AudioCoreConfigManager::OnMultSupMode(bool supportMultSupMode)
{
    supportMultSupMode_ = supportMultSupMode;
}

void AudioCoreConfigManager::OnUpdateAnahsSupport(std::string anahsShowType)
{
    AUDIO_INFO_LOG("show type: %{public}s", anahsShowType.c_str());
    AudioCoreService::GetCoreService()->OnUpdateAnahsSupport(anahsShowType);
}

void AudioCoreConfigManager::OnUpdateEac3Support(bool isSupported)
{
    isSupportEac3_ = isSupported;
}

void AudioCoreConfigManager::OnHasEarpieceParsed(bool hasEarpiece)
{
    hasEarpiece_ = hasEarpiece;
    audioDeviceManager_.UpdateEarpieceStatus(hasEarpiece_);
    AUDIO_INFO_LOG("hasEarpiece_:%{public}s", hasEarpiece_ ? "true" : "false");
}

void AudioCoreConfigManager::OnSupportUltraFast(bool supportUltraFast)
{
    supportUltraFast_ = supportUltraFast;
}

void AudioCoreConfigManager::OnSupportArmUsbUltraFast(bool supportArmUsbUltraFast)
{
    supportArmUsbUltraFast_ = supportArmUsbUltraFast;
}

static void ConvertDeviceStreamInfoToStreamPropInfo(const DeviceStreamInfo &deviceStreamInfo,
    std::list<std::shared_ptr<PipeStreamPropInfo>> &streamPropInfos)
{
    for (const auto &rate : deviceStreamInfo.samplingRate) {
        for (const auto &layout : deviceStreamInfo.channelLayout) {
            std::shared_ptr<PipeStreamPropInfo> streamProp = std::make_shared<PipeStreamPropInfo>();
            CHECK_AND_RETURN_LOG(streamProp != nullptr, "alloc fail");
            streamProp->format_ = deviceStreamInfo.format;
            streamProp->sampleRate_ = static_cast<uint32_t>(rate);
            streamProp->channelLayout_ = layout;
            streamProp->channels_ = ConvertLayoutToAudioChannel(layout);
            streamProp->bufferSize_ = AudioDefinitionPolicyUtils::PcmFormatToBytes(streamProp->format_) *
                streamProp->sampleRate_ * streamProp->channels_ / FRAMES_PER_SEC * SOURCE_PERIOD_SIZE;
            streamPropInfos.push_back(streamProp);
            AUDIO_INFO_LOG("convert result: channelLayout[%{public}" PRIu64 "], channels[%{public}d], "
                "samplingRate[%{public}d], format[%{public}d]", streamProp->channelLayout_, streamProp->channels_,
                streamProp->sampleRate_, streamProp->format_);
        }
    }
}

void AudioCoreConfigManager::UpdateStreamPropInfo(const std::string &adapterName, const std::string &pipeName,
    const std::list<DeviceStreamInfo> &deviceStreamInfo, const std::list<std::string> &supportDevices,
    const std::string &networkId)
{
    CHECK_AND_RETURN_LOG(deviceStreamInfo.size() > 0, "deviceStreamInfo is empty");
    std::list<std::shared_ptr<PipeStreamPropInfo>> streamProps;
    for (auto &deviceStream : deviceStreamInfo) {
        std::list<std::shared_ptr<PipeStreamPropInfo>> tmpStreamProps;
        ConvertDeviceStreamInfoToStreamPropInfo(deviceStream, tmpStreamProps);
        streamProps.splice(streamProps.end(), tmpStreamProps);
    }
    for (auto &streamProp : streamProps) {
        for (auto &deviceName : supportDevices) {
            CHECK_AND_CONTINUE_LOG(streamProp != nullptr, "streamProp is nullptr");
            streamProp->supportDevices_.push_back(deviceName);
        }
    }

    AUDIO_INFO_LOG("start to update streamProps for: %{public}s, networkId: %{public}s", pipeName.c_str(),
        GetEncryptStr(networkId).c_str());
    audioPolicyConfig_.UpdateDynamicStreamProps(adapterName, pipeName, streamProps, networkId);
}

void AudioCoreConfigManager::ClearStreamPropInfo(const std::string &adapterName, const std::string &pipeName,
    const std::string &networkId)
{
    AUDIO_INFO_LOG("start to clear streamProps for: %{public}s, networkId: %{public}s", pipeName.c_str(),
        GetEncryptStr(networkId).c_str());
    audioPolicyConfig_.ClearDynamicStreamProps(adapterName, pipeName, networkId);
}

void AudioCoreConfigManager::SetNormalVoipFlag(const bool &normalVoipFlag)
{
    normalVoipFlag_ = normalVoipFlag;
}


bool AudioCoreConfigManager::GetNormalVoipFlag()
{
    return normalVoipFlag_;
}

bool AudioCoreConfigManager::GetModuleListByType(ClassType type, std::list<AudioModuleInfo>& moduleList)
{
    auto modulesPos = deviceClassInfo_.find(type);
    if (modulesPos != deviceClassInfo_.end()) {
        moduleList = modulesPos->second;
        return true;
    }
    return false;
}

void AudioCoreConfigManager::UpdateDynamicCapturerConfig(ClassType type, const AudioModuleInfo moduleInfo)
{
    dynamicCapturerConfig_[type] = moduleInfo;
}

void AudioCoreConfigManager::GetDeviceClassInfo(
    std::unordered_map<ClassType, std::list<AudioModuleInfo>> &deviceClassInfo)
{
    deviceClassInfo = deviceClassInfo_;
}

std::string AudioCoreConfigManager::GetGroupName(const std::string& deviceName, const GroupType type)
{
    std::string groupName = GROUP_NAME_NONE;
    if (type == VOLUME_TYPE) {
        auto iter = volumeGroupData_.find(deviceName);
        if (iter != volumeGroupData_.end()) {
            groupName = iter->second;
        }
    } else {
        auto iter = interruptGroupData_.find(deviceName);
        if (iter != interruptGroupData_.end()) {
            groupName = iter->second;
        }
    }
    return groupName;
}

int32_t AudioCoreConfigManager::GetMaxRendererInstances()
{
    for (auto commonConfig : globalConfigs_.commonConfigs_) {
        if (commonConfig.name_ != MAX_RENDERERS_NAME) {
            continue;
        }
        int32_t convertValue = 0;
        AUDIO_INFO_LOG("Max instance is %{public}s", commonConfig.value_.c_str());
        CHECK_AND_RETURN_RET_LOG(StringConverter(commonConfig.value_, convertValue),
            DEFAULT_MAX_OUTPUT_NORMAL_INSTANCES,
            "convert invalid configInfo.value_: %{public}s", commonConfig.value_.c_str());
        return convertValue;
    }
    return DEFAULT_MAX_OUTPUT_NORMAL_INSTANCES;
}

int32_t AudioCoreConfigManager::GetMaxCapturersInstances()
{
    for (auto commonConfig : globalConfigs_.commonConfigs_) {
        if (commonConfig.name_ != MAX_CAPTURERS_NAME) {
            continue;
        }
        int32_t convertValue = 0;
        AUDIO_INFO_LOG("Max input normal instance is %{public}s", commonConfig.value_.c_str());
        CHECK_AND_RETURN_RET_LOG(StringConverter(commonConfig.value_, convertValue),
            DEFAULT_MAX_INPUT_NORMAL_INSTANCES,
            "convert invalid configInfo.value_: %{public}s", commonConfig.value_.c_str());
        return convertValue;
    }
    return DEFAULT_MAX_INPUT_NORMAL_INSTANCES;
}

int32_t AudioCoreConfigManager::GetMaxFastRenderersInstances()
{
    for (auto commonConfig : globalConfigs_.commonConfigs_) {
        if (commonConfig.name_ != MAX_FAST_RENDERERS_NAME) {
            continue;
        }
        int32_t convertValue = 0;
        AUDIO_INFO_LOG("Max Fast Renderer instance is %{public}s", commonConfig.value_.c_str());
        CHECK_AND_RETURN_RET_LOG(StringConverter(commonConfig.value_, convertValue),
            DEFAULT_MAX_FAST_NORMAL_INSTANCES,
            "convert invalid configInfo.value_: %{public}s", commonConfig.value_.c_str());
        return convertValue;
    }
    return DEFAULT_MAX_FAST_NORMAL_INSTANCES;
}

bool AudioCoreConfigManager::IsSupportInnerCaptureOffload()
{
    if (isSupportInnerCaptureOffload_.has_value()) {
        return isSupportInnerCaptureOffload_.value();
    }

    for (const auto& commonConfig : globalConfigs_.commonConfigs_) {
        if (commonConfig.name_ != OFFLOAD_INNER_CAPTURE_SUPPORT_NAME) {
            continue;
        }
        AUDIO_INFO_LOG("Offload capture supported value is %{public}s", commonConfig.value_.c_str());
        isSupportInnerCaptureOffload_ = (commonConfig.value_ == "true");
        return isSupportInnerCaptureOffload_.value();
    }
    isSupportInnerCaptureOffload_ = false;
    return isSupportInnerCaptureOffload_.value();
}

void AudioCoreConfigManager::OnIsSupportIndependentPipe(bool isSupportIndependentPipe)
{
    isSupportIndependentPipe_ = isSupportIndependentPipe;
}

bool AudioCoreConfigManager::IsSupportIndependentPipe()
{
    return isSupportIndependentPipe_;
}

int32_t AudioCoreConfigManager::GetVoipRendererFlag(const std::string &sinkPortName, const std::string &networkId,
    const AudioSamplingRate &samplingRate)
{
    // VoIP stream has three mode for different products.
    if (enableFastVoip_ && (sinkPortName == PRIMARY_SPEAKER && !IsRemote(networkId))) {
        if (samplingRate != SAMPLE_RATE_48000 && samplingRate != SAMPLE_RATE_16000) {
            return AUDIO_FLAG_NORMAL;
        }
        return AUDIO_FLAG_VOIP_FAST;
    } else if (!normalVoipFlag_ && (sinkPortName == PRIMARY_SPEAKER) && (!IsRemote(networkId))) {
        AUDIO_INFO_LOG("Direct VoIP mode is supported for the device");
        return AUDIO_FLAG_VOIP_DIRECT;
    }

    return AUDIO_FLAG_NORMAL;
}

int32_t AudioCoreConfigManager::GetAudioLatencyFromXml() const
{
    return audioLatencyInMsec_;
}

uint32_t AudioCoreConfigManager::GetSinkLatencyFromXml() const
{
    return sinkLatencyInMsec_;
}

void AudioCoreConfigManager::GetAudioAdapterInfos(
    std::unordered_map<AudioAdapterType, std::shared_ptr<PolicyAdapterInfo>> &adapterInfoMap)
{
    audioPolicyConfig_.GetAudioAdapterInfos(adapterInfoMap);
}

void AudioCoreConfigManager::GetVolumeGroupData(std::unordered_map<std::string, std::string>& volumeGroupData)
{
    volumeGroupData = volumeGroupData_;
}

void AudioCoreConfigManager::GetInterruptGroupData(std::unordered_map<std::string, std::string>& interruptGroupData)
{
    interruptGroupData = interruptGroupData_;
}

void AudioCoreConfigManager::GetGlobalConfigs(PolicyGlobalConfigs &globalConfigs)
{
    globalConfigs = globalConfigs_;
}

int32_t AudioCoreConfigManager::GetHwEncodingTypeMaxBitrate()
{
    return globalConfigs_.hwEncodingTypeMaxBitrate;
}

void AudioCoreConfigManager::SetHwEncodingTypeMaxBitrate(int32_t maxBitrate)
{
    globalConfigs_.hwEncodingTypeMaxBitrate = maxBitrate;
}

bool AudioCoreConfigManager::CheckRendererGeneralParamsValid(const AudioStreamInfo &streamInfo)
{
    CHECK_AND_RETURN_RET_LOG(Util::IsFormatValid(streamInfo.format) && Util::IsEncodingTypeValid(streamInfo.encoding) &&
        ((streamInfo.customSampleRate == 0 && Util::IsSamplingRateValid(streamInfo.samplingRate)) ||
        (streamInfo.customSampleRate != 0 && Util::IsCustomSampleRateValid(streamInfo.customSampleRate))) &&
        Util::IsPlaybackChannelRelatedInfoValid(streamInfo.encoding, streamInfo.channels, streamInfo.channelLayout),
        false, "Unsupported audio renderer parameter");
    return true;
}

bool AudioCoreConfigManager::CheckHwEncodingBitrateSupport(const AudioStreamInfo &streamInfo)
{
    if (!IsHWDecodingType(streamInfo.encoding) || streamInfo.bitrate == -1) {
        return true;
    }
    CHECK_AND_RETURN_RET_LOG(streamInfo.bitrate > 0, false,
        "bitrate must be greater than 0 or equal to -1(skip check)");
    int32_t maxBitrate = GetHwEncodingTypeMaxBitrate();
    CHECK_AND_RETURN_RET_LOG(maxBitrate > 0, false, "Max bitrate not configured");
    CHECK_AND_RETURN_RET_LOG(streamInfo.bitrate <= maxBitrate, false,
        "Bitrate %{public}d exceeds max bitrate %{public}d, not supported",
        streamInfo.bitrate, maxBitrate);
    return true;
}

bool AudioCoreConfigManager::CheckAudioRendererStreamInfoSupport(const AudioStreamInfo &streamInfo)
{
    CHECK_AND_RETURN_RET(CheckRendererGeneralParamsValid(streamInfo), false);
    return CheckHwEncodingBitrateSupport(streamInfo);
}

bool AudioCoreConfigManager::GetVoipConfig()
{
    return enableFastVoip_;
}

bool AudioCoreConfigManager::GetUpdateRouteSupport()
{
    return isUpdateRouteSupported_;
}

bool AudioCoreConfigManager::GetAdapterInfoFlag()
{
    return isAdapterInfoMap_.load();
}

bool AudioCoreConfigManager::GetAdapterInfoByType(AudioAdapterType type, std::shared_ptr<PolicyAdapterInfo> &info)
{
    std::unordered_map<AudioAdapterType, std::shared_ptr<PolicyAdapterInfo>> adapterInfoMap;
    audioPolicyConfig_.GetAudioAdapterInfos(adapterInfoMap);
    auto it = adapterInfoMap.find(type);
    if (it == adapterInfoMap.end()) {
        AUDIO_ERR_LOG("can not find adapter info");
        return false;
    }
    info = it->second;
    return true;
}

bool AudioCoreConfigManager::IsSupportedDeviceTypeByAdapterType(AudioAdapterType adapterType, DeviceType deviceType)
{
    auto it = supportedDeviceTypeCache_.find(adapterType);
    if (it != supportedDeviceTypeCache_.end()) {
        return it->second.count(deviceType) > 0;
    }
    std::set<DeviceType> devices;
    std::shared_ptr<PolicyAdapterInfo> info = audioPolicyConfig_.GetAdapterInfo(adapterType);
    CHECK_AND_RETURN_RET(info != nullptr, false);
    for (const auto &dev : info->deviceInfos) {
        if (dev != nullptr) {
            devices.insert(dev->type_);
        }
    }
    supportedDeviceTypeCache_[adapterType] = devices;
    return devices.count(deviceType) > 0;
}

bool AudioCoreConfigManager::GetHasEarpiece()
{
    return hasEarpiece_;
}

bool AudioCoreConfigManager::GetUltraFastFlag()
{
    return supportUltraFast_;
}

bool AudioCoreConfigManager::GetTrueUltraFastFlag()
{
    return supportTrueUltraFast_;
}

bool AudioCoreConfigManager::CheckDeviceSupportUltraFast(DeviceType deviceType, AudioPipeRole role)
{
    AUDIO_INFO_LOG("Device type: %{public}d", deviceType);
    auto it = g_trueUltraFastDeviceToAdapter.find(deviceType);
    if (it == g_trueUltraFastDeviceToAdapter.end()) {
        return false;
    }
    for (auto &adapterIt : audioPolicyConfig_.adapterInfoMap) {
        if (adapterIt.second->adapterName != it->second) {
            continue;
        }
        for (auto &pipeInfo : adapterIt.second->pipeInfos) {
            uint32_t ultraFastFlag = (role == PIPE_ROLE_OUTPUT) ? static_cast<uint32_t>(AUDIO_OUTPUT_FLAG_ULTRA_FAST)
                                                                : static_cast<uint32_t>(AUDIO_INPUT_FLAG_ULTRA_FAST);
            if (pipeInfo->role_ == role && (pipeInfo->supportFlags_ & ultraFastFlag)) {
                return true;
            }
        }
    }
    return false;
}

bool AudioCoreConfigManager::GetArmUsbUltraFastFlag()
{
    return supportArmUsbUltraFast_;
}

bool AudioCoreConfigManager::GetUltraFastFlag(const std::string &adapterName, AudioPipeRole role)
{
    CHECK_AND_RETURN_RET(role == PIPE_ROLE_INPUT && (adapterName == "primary" || adapterName == "usb"), false);
    auto adapter = audioPolicyConfig_.GetAdapterInfo(PolicyAdapterInfo::GetAdapterType(adapterName));
    CHECK_AND_RETURN_RET(adapter != nullptr, false);
    for (const auto &pipe : adapter->pipeInfos) {
        if (pipe != nullptr && pipe->role_ == role && pipe->supportFlags_ == AUDIO_INPUT_FLAG_ULTRA_FAST) {
            return true;
        }
    }
    return false;
}

bool AudioCoreConfigManager::IsUltraFastRecordingDeviceSupported(const AudioStreamInfo &streamInfo,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices)
{
    CHECK_AND_RETURN_RET(streamInfo.encoding == ENCODING_PCM, false);
    for (const auto &device : devices) {
        CHECK_AND_CONTINUE(device != nullptr && device->deviceRole_ == INPUT_DEVICE &&
            !device->IsRemote());
        auto deviceInfo = audioPolicyConfig_.GetAdapterDeviceInfo(device->deviceType_, INPUT_DEVICE,
            device->networkId_, AUDIO_INPUT_FLAG_ULTRA_FAST, 0, "", device->isUnidirectional_);
        CHECK_AND_CONTINUE(deviceInfo != nullptr && !deviceInfo->isSimulated_);
        auto pipe = deviceInfo->supportPipeMap_.find(AUDIO_INPUT_FLAG_ULTRA_FAST);
        CHECK_AND_CONTINUE(pipe != deviceInfo->supportPipeMap_.end() && pipe->second != nullptr &&
            pipe->second->role_ == PIPE_ROLE_INPUT &&
            pipe->second->supportFlags_ == AUDIO_INPUT_FLAG_ULTRA_FAST);
        if (device->deviceType_ == DEVICE_TYPE_USB_ARM_HEADSET) {
            // Require both source_fast and source_ufast, consistent with ARM USB playback.
            return device->GetDeviceSupportMmap() == SUPPORT_FAST_AND_ULTRA_FAST;
        }
        AudioSampleFormat tempFormat = streamInfo.format;
        CHECK_AND_RETURN_RET(tempFormat == SAMPLE_S16LE, false);
        AudioChannelLayout tempLayout = streamInfo.channelLayout;
        if (tempLayout == CH_LAYOUT_UNKNOWN) {
            tempLayout = ConvertAudioChannelToLayout(streamInfo.channels);
        }
        CHECK_AND_CONTINUE(tempLayout != CH_LAYOUT_UNKNOWN);
        tempLayout = (tempLayout == CH_LAYOUT_MONO) ? CH_LAYOUT_STEREO : tempLayout;
        for (const auto &prop : pipe->second->streamPropInfos_) {
            CHECK_AND_CONTINUE(prop != nullptr);
            CHECK_AND_CONTINUE(prop->sampleRate_ == streamInfo.samplingRate && prop->channelLayout_ == tempLayout);
            return true;
        }
    }
    return false;
}

bool AudioCoreConfigManager::IsFastStreamSupported(AudioStreamInfo &streamInfo,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc)
{
    bool isSupported = false;
    uint32_t audioFlag;
    std::shared_ptr<AdapterDeviceInfo> deviceInfo = nullptr;

    for (auto &audioDeviceDescriptor : desc) {
        CHECK_AND_CONTINUE_LOG(audioDeviceDescriptor != nullptr, "audioDeviceDescriptor is nullptr");
        if (audioDeviceDescriptor->deviceRole_ == INPUT_DEVICE) {
            audioFlag = AUDIO_INPUT_FLAG_FAST;
        } else if (audioDeviceDescriptor->deviceRole_ == OUTPUT_DEVICE) {
            audioFlag = AUDIO_OUTPUT_FLAG_FAST;
        } else {
            continue;
        }

        deviceInfo = audioPolicyConfig_.GetAdapterDeviceInfo(audioDeviceDescriptor->deviceType_,
            audioDeviceDescriptor->deviceRole_, audioDeviceDescriptor->networkId_, audioFlag,
            0, "", audioDeviceDescriptor->isUnidirectional_);
        if (deviceInfo == nullptr) {
            continue;
        }
        isSupported = GetFastStreamSupport(streamInfo, deviceInfo);
        if (isSupported) {
            break;
        }
    }

    return isSupported;
}

bool AudioCoreConfigManager::GetFastStreamSupport(AudioStreamInfo &streamInfo,
    std::shared_ptr<AdapterDeviceInfo> &deviceInfo)
{
    CHECK_AND_RETURN_RET_LOG(deviceInfo != nullptr, false, "deviceInfo is nullptr");
    if (deviceInfo->role_ != INPUT_DEVICE && deviceInfo->role_ != OUTPUT_DEVICE) {
        return false;
    }

    bool isOutput = (deviceInfo->role_ == OUTPUT_DEVICE);
    uint32_t fastFlag = isOutput ?
        static_cast<uint32_t>(AUDIO_OUTPUT_FLAG_FAST) :
        static_cast<uint32_t>(AUDIO_INPUT_FLAG_FAST);

    for (auto &pipeIt : deviceInfo->supportPipeMap_) {
        if (pipeIt.second == nullptr) {
            continue;
        }
        if (pipeIt.second->supportFlags_ != fastFlag) {
            continue;
        }

        // consider the logic of path support under format conversion
        AudioSampleFormat tempFormat = streamInfo.format;
        AudioChannelLayout tempLayout = streamInfo.channelLayout;

        if (isOutput) {
            CHECK_AND_RETURN_RET(tempFormat == SAMPLE_S32LE || tempFormat == SAMPLE_F32LE ||
                tempFormat == SAMPLE_S16LE, false);
        } else {
            CHECK_AND_RETURN_RET(tempFormat == SAMPLE_S16LE, false);
        }

        tempLayout = (tempLayout == CH_LAYOUT_MONO) ? CH_LAYOUT_STEREO : tempLayout;

        for (auto it = pipeIt.second->streamPropInfos_.begin(); it != pipeIt.second->streamPropInfos_.end(); ++it) {
            CHECK_AND_CONTINUE((*it)->sampleRate_ == streamInfo.samplingRate && (*it)->channelLayout_ == tempLayout);
            return true;
        }
    }

    return false;
}

uint32_t AudioCoreConfigManager::GetStreamPropInfoSize(const std::string &adapterName, const std::string &pipeName,
    const std::string &networkId)
{
    uint32_t size = audioPolicyConfig_.GetConfigStreamPropsSize(adapterName, pipeName);
    CHECK_AND_RETURN_RET(size == 0, size);
    AUDIO_INFO_LOG("no stream prop config, get dynamic size");
    return audioPolicyConfig_.GetDynamicStreamPropsSize(adapterName, pipeName, networkId);
}

uint32_t AudioCoreConfigManager::GetRouteFlag(std::shared_ptr<AudioStreamDescriptor> &desc)
{
    // device -> adapter -> flag -> stream
    uint32_t flag = AUDIO_FLAG_NONE; // input or output? default?
    auto newDeviceDesc = desc->newDeviceDescs_.front();
    std::shared_ptr<AdapterDeviceInfo> deviceInfo = audioPolicyConfig_.GetAdapterDeviceInfo(newDeviceDesc->deviceType_,
        newDeviceDesc->deviceRole_, newDeviceDesc->networkId_, desc->audioFlag_, newDeviceDesc->a2dpOffloadFlag_,
        "", newDeviceDesc->isUnidirectional_);
    CHECK_AND_RETURN_RET_LOG(deviceInfo != nullptr, flag, "Find device failed; use none flag");

    if (desc->audioMode_ == AUDIO_MODE_RECORD && desc->audioFlag_ == AUDIO_INPUT_FLAG_ULTRA_FAST) {
        return deviceInfo->supportPipeMap_.count(AUDIO_INPUT_FLAG_ULTRA_FAST) != 0 ?
            AUDIO_INPUT_FLAG_ULTRA_FAST : AUDIO_INPUT_FLAG_NORMAL;
    }

    for (auto &pipeIt : deviceInfo->supportPipeMap_) {
        if ((desc->audioMode_ == static_cast<AudioMode>(pipeIt.second->role_)) && (desc->audioFlag_ & pipeIt.first)) {
            if (pipeIt.first == (AUDIO_INPUT_FLAG_FAST | AUDIO_INPUT_FLAG_VOIP) &&
                desc->GetSourceType() != SOURCE_TYPE_VOICE_COMMUNICATION) {
                AUDIO_INFO_LOG("source type is not voice communication, can not use fast voip input flag");
                continue;
            }
            if (pipeIt.first == (AUDIO_OUTPUT_FLAG_FAST | AUDIO_OUTPUT_FLAG_VOIP) &&
                desc->GetRenderUsage() != STREAM_USAGE_VOICE_COMMUNICATION &&
                desc->GetRenderUsage() != STREAM_USAGE_VIDEO_COMMUNICATION) {
                AUDIO_INFO_LOG("stream usage is not voip, skip fast voip output flag");
                continue;
            }
            flag = pipeIt.first;
            break;
        }
    }
    if (flag == AUDIO_FLAG_NONE) {
        flag = desc->audioMode_ == AUDIO_MODE_PLAYBACK ?
            static_cast<uint32_t>(AUDIO_OUTPUT_FLAG_NORMAL) : static_cast<uint32_t>(AUDIO_INPUT_FLAG_NORMAL);
    }
    AUDIO_INFO_LOG("SessionID: %{public}d, flag:0x%{public}x, target flag:0x%{public}x", desc->sessionId_,
        desc->audioFlag_, flag);
    return flag;
}

void AudioCoreConfigManager::GetTargetSourceTypeAndMatchingFlag(SourceType source, bool &useMatchingPropInfo)
{
    switch (source) {
        case SOURCE_TYPE_VOICE_RECOGNITION:
            useMatchingPropInfo = true;
            break;
        case SOURCE_TYPE_VOICE_COMMUNICATION:
        case SOURCE_TYPE_VOICE_TRANSCRIPTION:
            useMatchingPropInfo = ecEnableState_ ? false : true;
            break;
        case SOURCE_TYPE_VOICE_CALL:
            break;
        case SOURCE_TYPE_CAMCORDER:
            break;
        case SOURCE_TYPE_UNPROCESSED:
            useMatchingPropInfo = ecEnableState_ ? false : true;
            break;
#ifdef MULTI_BUS_ENABLE
        case SOURCE_TYPE_UNPROCESSED_VOICE_ASSISTANT:
            useMatchingPropInfo = true;
            break;
#endif
        default:
            break;
    }
}

AudioSampleFormat AudioCoreConfigManager::ParseFormat(const std::string format)
{
    auto it = AudioDefinitionPolicyUtils::formatStrToEnum.find(format);
    if (it != AudioDefinitionPolicyUtils::formatStrToEnum.end()) {
        return AudioDefinitionPolicyUtils::formatStrToEnum[format];
    }
    AUDIO_WARNING_LOG("invalid format:%{public}s, use default SAMPLE_S16LE", format.c_str());
    return SAMPLE_S16LE;
}
void AudioCoreConfigManager::CheckDynamicCapturerConfig(std::shared_ptr<AudioStreamDescriptor> desc,
    std::shared_ptr<PipeStreamPropInfo> &info)
{
    CHECK_AND_RETURN_LOG(desc != nullptr && desc->newDeviceDescs_.size() > 0 &&
        desc->newDeviceDescs_[0] != nullptr, "invalid streamDesc");
    auto it = dynamicCaptureConfigMap.find(desc->newDeviceDescs_.front()->deviceType_);
    if (it != dynamicCaptureConfigMap.end()) {
        auto config = dynamicCapturerConfig_.find(it->second);
        if (config != dynamicCapturerConfig_.end()) {
            AUDIO_INFO_LOG("use dynamic config for %{public}d", it->first);
            CHECK_AND_RETURN_LOG(StringConverter(config->second.rate, info->sampleRate_),
                "convert invalid sampleRate_: %{public}s", config->second.rate.c_str());
            info->format_ = ParseFormat(config->second.format);
            uint32_t channels = 0;
            CHECK_AND_RETURN_LOG(StringConverter(config->second.channels, channels),
                "convert invalid channels: %{public}s", config->second.channels.c_str());
            uint64_t channelLayout = 0;
            CHECK_AND_RETURN_LOG(StringConverter(config->second.channelLayout, channelLayout),
                "convert invalid channelLayout: %{public}s", config->second.channelLayout.c_str());
            CHECK_AND_RETURN(channelLayout != static_cast<uint64_t>(CH_LAYOUT_UNKNOWN));
            info->channels_ = static_cast<AudioChannel>(channels);
            info->channelLayout_ = static_cast<AudioChannelLayout>(channelLayout);
        }
    }
}

std::shared_ptr<PipeStreamPropInfo> AudioCoreConfigManager::GetAvailableStreamPropInfoForDevice(
    const std::list<std::shared_ptr<PipeStreamPropInfo>> &streamPropInfos, DeviceType deviceType)
{
    CHECK_AND_RETURN_RET_LOG(!streamPropInfos.empty(), nullptr, "streamPropInfos is empty");
    for (const auto &streamPropInfo : streamPropInfos) {
        if (streamPropInfo == nullptr) {
            continue;
        }
        auto it = streamPropInfo->supportDeviceMap_.find(deviceType);
        if (it != streamPropInfo->supportDeviceMap_.end()) {
            return streamPropInfo;
        }
    }
    return streamPropInfos.front();
}

std::shared_ptr<PipeStreamPropInfo> AudioCoreConfigManager::GetArmUsbUltraFastRecordProp(
    const std::shared_ptr<AudioDeviceDescriptor> &device, const std::shared_ptr<AdapterPipeInfo> &pipe)
{
    const auto &streamInfos = device->GetAudioStreamInfo();
    CHECK_AND_RETURN_RET_LOG(!streamInfos.empty(), nullptr, "ARM USB stream info is empty");
    auto deviceInfo = streamInfos.back();
    CHECK_AND_RETURN_RET_LOG(!deviceInfo.samplingRate.empty(), nullptr, "ARM USB sampling rate is empty");
    const uint64_t sampleRate = *deviceInfo.samplingRate.begin();
    const auto layout = deviceInfo.GetMainChannelLayout();
    const auto channels = ConvertLayoutToAudioChannel(layout);
    CHECK_AND_RETURN_RET_LOG(AudioDefinitionPolicyUtils::enumToFormatStr.count(deviceInfo.format) != 0,
        nullptr, "Invalid ARM USB sample format");
    const auto bytesPerSample = AudioPolicyUtils::GetInstance().PcmFormatToBytes(deviceInfo.format);
    const uint64_t spanFrames = sampleRate * ULTRA_FAST_CAPTURE_PERIOD_US / AUDIO_US_PER_S;
    CHECK_AND_RETURN_RET_LOG(layout != CH_LAYOUT_UNKNOWN && channels > CHANNEL_UNKNOW && bytesPerSample > 0 &&
        spanFrames > 0 && spanFrames * AUDIO_US_PER_S == sampleRate * ULTRA_FAST_CAPTURE_PERIOD_US,
        nullptr, "Invalid ARM USB ultra fast stream info: rate=%{public}" PRIu64
        ", format=%{public}u, channels=%{public}u, layout=%{public}" PRIu64
        ", sampleBytes=%{public}u, spanFrames=%{public}" PRIu64,
        sampleRate, static_cast<uint32_t>(deviceInfo.format), static_cast<uint32_t>(channels),
        static_cast<uint64_t>(layout), bytesPerSample, spanFrames);
    auto prop = GetAvailableStreamPropInfoForDevice(pipe->streamPropInfos_, device->deviceType_);
    CHECK_AND_RETURN_RET_LOG(prop != nullptr, nullptr, "ARM USB ultra fast stream prop is empty");
    auto result = std::make_shared<PipeStreamPropInfo>(*prop);
    result->sampleRate_ = static_cast<uint32_t>(sampleRate);
    result->format_ = deviceInfo.format;
    result->channelLayout_ = layout;
    result->channels_ = channels;
    result->bufferSize_ = spanFrames * channels * bytesPerSample;
    return result;
}

void AudioCoreConfigManager::GetStreamPropInfoForRecord(
    std::shared_ptr<AudioStreamDescriptor> desc, std::shared_ptr<AdapterPipeInfo> adapterPipeInfo,
    std::shared_ptr<PipeStreamPropInfo> &info, const AudioStreamInfo &streamInfo)
{
    CHECK_AND_RETURN_LOG(desc != nullptr, "stream desc is nullptr");
    CHECK_AND_RETURN_LOG(adapterPipeInfo != nullptr, "adapterPipeInfo is nullptr");
    if (desc->routeFlag_ & (AUDIO_INPUT_FLAG_FAST | AUDIO_INPUT_FLAG_ULTRA_FAST)) {
        AudioStreamInfo temp(streamInfo.samplingRate, ENCODING_PCM, desc->streamInfo_.format, streamInfo.channels);
        const bool isArmUsbUltraFast = desc->routeFlag_ == AUDIO_INPUT_FLAG_ULTRA_FAST &&
            desc->GetMainNewDeviceType() == DEVICE_TYPE_USB_ARM_HEADSET;
        auto fastStreamPropinfo = isArmUsbUltraFast ?
            GetArmUsbUltraFastRecordProp(desc->newDeviceDescs_.front(), adapterPipeInfo) :
            GetStreamPropInfoFromPipe(adapterPipeInfo, temp);
        if (fastStreamPropinfo != nullptr) {
            AUDIO_INFO_LOG("Find fast streamPropInfo from %{public}s", adapterPipeInfo->name_.c_str());
            // Use *ptr to get copy and avoid modify the source data from XML
            *info = *fastStreamPropinfo;
            return;
        }
        AUDIO_WARNING_LOG("Find streamPropInfo %{public}s failed, choose normal route", adapterPipeInfo->name_.c_str());
        desc->routeFlag_ = AUDIO_INPUT_FLAG_NORMAL;
        adapterPipeInfo = GetNormalRecordAdapterInfo(desc);
        CHECK_AND_RETURN_LOG(adapterPipeInfo != nullptr, "Get adapter info for normal capture failed");
    }

    CHECK_AND_RETURN_LOG(!desc->newDeviceDescs_.empty() && desc->newDeviceDescs_.front() != nullptr,
        "newDeviceDescs is empty");
    auto firstStreamPropInfo = GetAvailableStreamPropInfoForDevice(adapterPipeInfo->streamPropInfos_,
        desc->newDeviceDescs_.front()->deviceType_);
    CHECK_AND_RETURN_LOG(firstStreamPropInfo != nullptr, "Get firstStreamPropInfo for normal capture failed");
#ifdef MULTI_BUS_ENABLE
    CHECK_AND_RETURN_LOG(!IsUnprocVoiceAsstMultiChRej(desc->capturerInfo_.sourceType, streamInfo.channels),
        "multichannel rejected, channels:%{public}d, sourceType:%{public}d",
        streamInfo.channels, desc->capturerInfo_.sourceType);
#endif
    // Use *ptr to get copy and avoid modify the source data from XML
    *info = *firstStreamPropInfo;
    bool useMatchingPropInfo = false;
    GetTargetSourceTypeAndMatchingFlag(desc->capturerInfo_.sourceType, useMatchingPropInfo);
    if (useMatchingPropInfo) {
        AudioStreamInfo temp(streamInfo.samplingRate, ENCODING_PCM, desc->streamInfo_.format, streamInfo.channels);
        auto streamProp = GetStreamPropInfoFromPipe(adapterPipeInfo, temp);
        if (streamProp != nullptr) {
            // Use *ptr to get copy and avoid modify the source data from XML
            *info = *streamProp;
        }
    }

    CheckDynamicCapturerConfig(desc, info);

    if (ecEnableState_) {
        if (desc->newDeviceDescs_.front() != nullptr &&
            desc->newDeviceDescs_.front()->deviceType_ != DEVICE_TYPE_MIC &&
            info->channels_ == PC_MIC_CHANNEL_NUM) {
            // only built-in mic can use 4 channel, update later by using xml to describe
            info->channels_ = static_cast<AudioChannel>(HEADPHONE_CHANNEL_NUM);
            info->channelLayout_ = CH_LAYOUT_STEREO;
        }
    }

#ifndef IS_EMULATOR
    // need change to use profile for all devices later
    if (isUpdateRouteSupported_) {
        uint32_t sampleFormatBits = AudioPolicyUtils::GetInstance().PcmFormatToBytes(info->format_);
        info->bufferSize_ = BUFFER_CALC_20MS * info->sampleRate_ / static_cast<uint32_t>(MS_PER_S)
            * info->channels_ * sampleFormatBits;
    }
#endif
}

std::shared_ptr<AdapterPipeInfo> AudioCoreConfigManager::GetNormalRecordAdapterInfo(
    std::shared_ptr<AudioStreamDescriptor> desc)
{
    CHECK_AND_RETURN_RET_LOG(desc != nullptr && desc->newDeviceDescs_.size() > 0 &&
        desc->newDeviceDescs_.front() != nullptr, nullptr, "Invalid device desc");
    std::shared_ptr<AudioDeviceDescriptor> deviceDesc = desc->newDeviceDescs_.front();

    // Get adapter info for device
    std::shared_ptr<AdapterDeviceInfo> deviceInfo = audioPolicyConfig_.GetAdapterDeviceInfo(deviceDesc->deviceType_,
        deviceDesc->deviceRole_, deviceDesc->networkId_, AUDIO_INPUT_FLAG_NORMAL, deviceDesc->a2dpOffloadFlag_,
        "", deviceDesc->isUnidirectional_);
    CHECK_AND_RETURN_RET_LOG(deviceInfo != nullptr, nullptr, "Find device failed, none streamProp");

    // Get support pipes for normal stream
    auto pipeIt = deviceInfo->supportPipeMap_.find(AUDIO_INPUT_FLAG_NORMAL);
    CHECK_AND_RETURN_RET_LOG(pipeIt != deviceInfo->supportPipeMap_.end(), nullptr, "Flag not supported");

    return pipeIt->second;
}

bool AudioCoreConfigManager::PreferMultiChannelPipe(std::shared_ptr<AudioStreamDescriptor> &desc)
{
    CHECK_AND_RETURN_RET_LOG(desc != nullptr && desc->newDeviceDescs_.size() > 0 &&
        desc->newDeviceDescs_.front() != nullptr, false, "Invalid device desc");
    auto newDeviceDesc = desc->newDeviceDescs_.front();
    std::shared_ptr<AdapterDeviceInfo> deviceInfo = audioPolicyConfig_.GetAdapterDeviceInfo(newDeviceDesc->deviceType_,
        newDeviceDesc->deviceRole_, newDeviceDesc->networkId_, desc->audioFlag_, newDeviceDesc->a2dpOffloadFlag_,
        "", newDeviceDesc->isUnidirectional_);
    if (deviceInfo == nullptr) {
        AUDIO_ERR_LOG("deviceInfo == nullptr");
        return false;
    }

    auto pipeIt = deviceInfo->supportPipeMap_.find(AUDIO_OUTPUT_FLAG_MULTICHANNEL);
    if (pipeIt != deviceInfo->supportPipeMap_.end() && pipeIt->second != nullptr) {
        AUDIO_INFO_LOG("adapterType:%{public}d", pipeIt->second->GetAdapterType());
        if (pipeIt->second->GetAdapterType() != OHOS::AudioStandard::AudioAdapterType::TYPE_PRIMARY) {
            return true;
        }
    }
    return false;
}

#ifdef MULTI_BUS_ENABLE
void AudioCoreConfigManager::GetStreamPropInfo(std::shared_ptr<AudioStreamDescriptor> &desc,
    std::shared_ptr<PipeStreamPropInfo> &info,
    const std::vector<std::string> &busAddresses)
{
    // Vehicle system scenario enter
    CHECK_AND_RETURN_LOG(desc != nullptr, "StreamDesc is null, none streamProp");
    if (desc->audioMode_ == AUDIO_MODE_RECORD ||
        !AudioPolicyUtils::GetInstance().IsMultiBusDevice(desc->GetMainNewDeviceType())) {
        GetStreamPropInfo(desc, info);
        return;
    }
    CHECK_AND_RETURN_LOG(!busAddresses.empty(), "BusAddresses is empty, config abnormal for vehicle.");

    auto newDeviceDesc = desc->newDeviceDescs_.front();
    CHECK_AND_RETURN_LOG(newDeviceDesc != nullptr, "DeviceDesc is null, none streamDrop");

    std::shared_ptr<AdapterDeviceInfo> deviceInfo = audioPolicyConfig_.GetAdapterDeviceInfo(newDeviceDesc->deviceType_,
        newDeviceDesc->deviceRole_, newDeviceDesc->networkId_, desc->audioFlag_, newDeviceDesc->a2dpOffloadFlag_,
        "", newDeviceDesc->isUnidirectional_);
    CHECK_AND_RETURN_LOG(deviceInfo != nullptr, "Find device failed, none streamProp");

    std::shared_ptr<PolicyAdapterInfo> adapterInfoPtr = deviceInfo->adapterInfo_.lock();
    CHECK_AND_RETURN_LOG(adapterInfoPtr != nullptr, "Find adapter info failed, none streamProp");

    std::unordered_map<std::string, std::shared_ptr<AdapterPipeInfo>> pipeInfoMap;
    for (const auto &pipeName : deviceInfo->supportPipes_) {
        std::shared_ptr<AdapterPipeInfo> pipeInfo = adapterInfoPtr->GetPipeInfoByName(pipeName);
        CHECK_AND_CONTINUE(pipeInfo != nullptr);
        pipeInfoMap[pipeInfo->paProp_.busAddress_] = pipeInfo;
    }

    auto findPipe = [&pipeInfoMap](const std::string &busAddress) -> std::shared_ptr<AdapterPipeInfo> {
        auto it = pipeInfoMap.find(busAddress);
        if (it != pipeInfoMap.end()) {
            return it->second;
        }
        return nullptr;
    };

    for (const auto &busAddress : busAddresses) {
        // First, locate the pipe based on the busAddress name,
        // then check whether the stream information matches the PipeStreamPropInfo under the pipe.
        std::shared_ptr<AdapterPipeInfo> pipeInfo = findPipe(busAddress);
        CHECK_AND_CONTINUE(pipeInfo != nullptr);

        AudioStreamInfo temp = desc->streamInfo_;
        UpdateBasicStreamInfo(desc, pipeInfo, temp);

        AUDIO_INFO_LOG(
            "Bus: %{public}s, AudioStreamInfo: samplingRate[%{public}d], format[%{public}d], channels[%{public}d].",
            busAddress.c_str(), temp.samplingRate, temp.format, temp.channels);
        if (MatchStreamPropInfo(info, pipeInfo, temp)) {
            AUDIO_INFO_LOG("Pipe stream prop info match success: %{public}s.", busAddress.c_str());
            return;
        }
    }

    AUDIO_INFO_LOG("Find streamPropInfo failed, choose first pipe.");
    std::shared_ptr<AdapterPipeInfo> pipeInfo = findPipe(busAddresses[0]);
    if (!pipeInfo || pipeInfo->streamPropInfos_.empty()) {
        AUDIO_ERR_LOG("Failed to find pipe with bus: %{public}s.", busAddresses[0].c_str());
        return;
    }
    info = pipeInfo->streamPropInfos_.front();
}
#endif

void AudioCoreConfigManager::GetStreamPropInfo(std::shared_ptr<AudioStreamDescriptor> &desc,
    std::shared_ptr<PipeStreamPropInfo> &info)
{
    auto newDeviceDesc = desc->newDeviceDescs_.front();
    std::shared_ptr<AdapterDeviceInfo> deviceInfo = audioPolicyConfig_.GetAdapterDeviceInfo(newDeviceDesc->deviceType_,
        newDeviceDesc->deviceRole_, newDeviceDesc->networkId_, desc->audioFlag_,
        newDeviceDesc->a2dpOffloadFlag_, newDeviceDesc->macAddress_, newDeviceDesc->isUnidirectional_);
    CHECK_AND_RETURN_LOG(deviceInfo != nullptr, "Find device failed, none streamProp");

    auto pipeIt = deviceInfo->supportPipeMap_.find(desc->routeFlag_);
    CHECK_AND_RETURN_LOG(pipeIt != deviceInfo->supportPipeMap_.end(), "Find no support pipe for stream %{public}u, "
        "route %{public}u", desc->GetSessionId(), desc->GetRoute());

    if (desc->IsPlaybackHwDecoding()) {
        info = pipeIt->second->streamPropInfos_.front();
        return;
    }

    AudioStreamInfo temp = desc->streamInfo_;
    UpdateBasicStreamInfo(desc, pipeIt->second, temp);

    if (desc->audioMode_ == AUDIO_MODE_RECORD) {
        GetStreamPropInfoForRecord(desc, pipeIt->second, info, temp);
        return;
    }

    // dynamic
    if (pipeIt->second->name_ == "multichannel_output") {
        auto streamProp = GetStreamPropInfoForMultiChannel(desc, pipeIt->second, temp.channelLayout);
        if (streamProp != nullptr) {
            info = streamProp;
            return;
        }
    }

    bool matchState = MatchStreamPropInfo(info, pipeIt->second, temp, newDeviceDesc->networkId_);
    CHECK_AND_RETURN(!matchState);

    if (SupportImplicitConversion(desc)) {
        info = pipeIt->second->streamPropInfos_.front();
        return;
    }

    GetStreamPropInfoWithFallback(desc, deviceInfo, info, newDeviceDesc);
}

void AudioCoreConfigManager::GetStreamPropInfoWithFallback(std::shared_ptr<AudioStreamDescriptor> &desc,
    std::shared_ptr<AdapterDeviceInfo> &deviceInfo, std::shared_ptr<PipeStreamPropInfo> &info,
    std::shared_ptr<AudioDeviceDescriptor> &newDeviceDesc)
{
    desc->routeFlag_ = desc->audioMode_ == AUDIO_MODE_PLAYBACK ?
        static_cast<uint32_t>(AUDIO_OUTPUT_FLAG_NORMAL) :
        static_cast<uint32_t>(AUDIO_INPUT_FLAG_NORMAL);
    auto pipeIt = deviceInfo->supportPipeMap_.find(desc->routeFlag_);
    AudioStreamInfo streamInfo(desc->streamInfo_.samplingRate, ENCODING_PCM, desc->streamInfo_.format,
        desc->streamInfo_.channels);
    auto streamProp = GetStreamPropInfoFromPipe(pipeIt->second, streamInfo, newDeviceDesc->networkId_);
    if (streamProp != nullptr) {
        AUDIO_INFO_LOG("Select primary attribute");
        info = streamProp;
        return;
    }

    if (!pipeIt->second->streamPropInfos_.empty()) {
        AUDIO_INFO_LOG("Select primary first attribute");
        info = pipeIt->second->streamPropInfos_.front();
        return;
    }
    AUDIO_ERR_LOG("Pipe:%{public}s Not Support StreamProp", pipeIt->second->name_.c_str());
}

bool AudioCoreConfigManager::GetSupportMultSupMode()
{
    return supportMultSupMode_;
}

void AudioCoreConfigManager::UpdateStreamSampleInfo(std::shared_ptr<AudioStreamDescriptor> desc,
    AudioStreamInfo &streamInfo)
{
    if (!desc->IsRecording() || desc->routeFlag_ != (AUDIO_INPUT_FLAG_VOIP | AUDIO_INPUT_FLAG_FAST)) {
        return;
    }

    /* voip fast support resample, but hal only support 16k or 48k, so need config hal
       16k or 48k first here, then do resample in endpoint */
    if ((desc->streamInfo_.samplingRate != SAMPLE_RATE_16000) &&
        (desc->streamInfo_.samplingRate != SAMPLE_RATE_48000)) {
        streamInfo.samplingRate = SAMPLE_RATE_48000;
    }
}

void AudioCoreConfigManager::UpdateBasicStreamInfo(std::shared_ptr<AudioStreamDescriptor> desc,
    std::shared_ptr<AdapterPipeInfo> pipeInfo, AudioStreamInfo &streamInfo)
{
    if (desc == nullptr || pipeInfo == nullptr) {
        AUDIO_WARNING_LOG("null desc or pipeInfo!");
        return;
    }

    if ((desc->IsRecording() && desc->routeFlag_ == (AUDIO_INPUT_FLAG_VOIP | AUDIO_INPUT_FLAG_FAST)) ||
        (desc->IsPlayback() && desc->routeFlag_ == (AUDIO_OUTPUT_FLAG_VOIP | AUDIO_OUTPUT_FLAG_FAST))) {
        streamInfo.channels = desc->streamInfo_.channels == MONO ? STEREO : desc->streamInfo_.channels;
    }

    if (desc->IsRecording() && (desc->routeFlag_ == AUDIO_INPUT_FLAG_FAST ||
        desc->routeFlag_ == AUDIO_INPUT_FLAG_ULTRA_FAST)) {
        streamInfo.channels = desc->streamInfo_.channels == MONO ? STEREO : desc->streamInfo_.channels;
    }

    UpdateStreamSampleInfo(desc, streamInfo);

    if (pipeInfo->streamPropInfos_.empty()) {
        AUDIO_WARNING_LOG("streamPropInfos_ is empty!");
        return;
    }

    if (desc->IsPlayback() && (desc->routeFlag_ == AUDIO_OUTPUT_FLAG_FAST ||
        desc->routeFlag_ == AUDIO_OUTPUT_FLAG_ULTRA_FAST)) {
        std::shared_ptr<PipeStreamPropInfo> propInfo = pipeInfo->streamPropInfos_.front();
        if (propInfo == nullptr) {
            AUDIO_WARNING_LOG("propInfo is null!");
            return;
        }
        if (FAST_OUTPUT_SUPPORTED_FORMATS.count(streamInfo.format)) {
            streamInfo.format = propInfo->format_; // for s32 or s16
        }
        streamInfo.channels = desc->streamInfo_.channels == MONO ? STEREO : desc->streamInfo_.channels;
    }
}

std::shared_ptr<PipeStreamPropInfo> AudioCoreConfigManager::GetSuitableStreamPropInfo(const AudioSampleFormat &format,
    uint32_t sampleRate, std::list<std::shared_ptr<PipeStreamPropInfo>> &dynamicStreamPropInfos)
{
    for (auto &streamProp : dynamicStreamPropInfos) {
        CHECK_AND_RETURN_RET(!(streamProp && streamProp->sampleRate_ >= sampleRate &&
            streamProp->format_ >= format), streamProp);
    }

    return dynamicStreamPropInfos.back();
}

std::list<std::shared_ptr<PipeStreamPropInfo>> AudioCoreConfigManager::SelectStreamPropInfo(
    std::list<std::shared_ptr<PipeStreamPropInfo>> &streamPropInfos,
    const std::function<bool(std::shared_ptr<PipeStreamPropInfo>)> &limitFunc)
{
    std::list<std::shared_ptr<PipeStreamPropInfo>> res;
    for (auto &streamProp : streamPropInfos) {
        CHECK_AND_CONTINUE(limitFunc(streamProp));
        res.push_back(streamProp);
    }
    return res;
}

void AudioCoreConfigManager::SortStreamPropInfosBySampleRate(
    std::list<std::shared_ptr<PipeStreamPropInfo>> &dynamicStreamPropInfos)
{
    dynamicStreamPropInfos.sort([](const auto &a, const auto &b) {
        if (a == nullptr) {
            return true;
        } else if (b == nullptr) {
            return false;
        } else if (a->sampleRate_ == b->sampleRate_) {
            return a->format_ < b->format_;
        } else {
            return a->sampleRate_ < b->sampleRate_;
        }
    });
}

std::shared_ptr<PipeStreamPropInfo> AudioCoreConfigManager::GetDynamicStreamPropInfoFromPipe(
    std::shared_ptr<AdapterPipeInfo> &info, AudioStreamInfo matchStreamInfo, const std::string &networkId)
{
    CHECK_AND_RETURN_RET(info != nullptr, nullptr);
    std::list<std::shared_ptr<PipeStreamPropInfo>> dynamicStreamPropInfos = info->GetDynamicStreamPropInfos(networkId);
    CHECK_AND_RETURN_RET(!dynamicStreamPropInfos.empty(), nullptr);

    AUDIO_INFO_LOG("use dynamic streamProp, networkId: %{public}s, matchStreamInfo: channelLayout[%{public}" PRIu64
        "], channels[%{public}d], samplingRate[%{public}d], format[%{public}d]", GetEncryptStr(networkId).c_str(),
        matchStreamInfo.channelLayout, matchStreamInfo.channels, matchStreamInfo.samplingRate,
        matchStreamInfo.format);

    SortStreamPropInfosBySampleRate(dynamicStreamPropInfos);

    std::list<std::shared_ptr<PipeStreamPropInfo>> matchInfos;
    std::function<bool(std::shared_ptr<PipeStreamPropInfo>)> limitFunc;
    // first match channelLayout
    limitFunc = [&matchStreamInfo](std::shared_ptr<PipeStreamPropInfo> streamPropInfo) {
        CHECK_AND_RETURN_RET(streamPropInfo != nullptr, false);
        return streamPropInfo->channelLayout_ == matchStreamInfo.channelLayout;
    };
    matchInfos = SelectStreamPropInfo(dynamicStreamPropInfos, limitFunc);
    // second match channels, when channelLayout mismatching, use streamProp with largest channels
    if (matchInfos.empty()) {
        AUDIO_INFO_LOG("not match channelLayout, match channels");
        matchStreamInfo.channels = AudioChannel::STEREO;
        for (auto streamProp : dynamicStreamPropInfos) {
            CHECK_AND_CONTINUE(streamProp != nullptr);
            matchStreamInfo.channels = streamProp->channels_ > matchStreamInfo.channels ?
                streamProp->channels_ : matchStreamInfo.channels;
        }
        limitFunc = [&matchStreamInfo](std::shared_ptr<PipeStreamPropInfo> streamPropInfo) {
            CHECK_AND_RETURN_RET(streamPropInfo != nullptr, false);
            return streamPropInfo->channels_ == matchStreamInfo.channels;
        };
        matchInfos = SelectStreamPropInfo(dynamicStreamPropInfos, limitFunc);
    }

    // third match sampleRate
    if (matchInfos.empty()) {
        AUDIO_INFO_LOG("not match channels, just match sampleRate");
        matchInfos = dynamicStreamPropInfos;
    }
    matchStreamInfo.samplingRate = SelectMatchingSampleRate(matchInfos, matchStreamInfo.samplingRate);
    limitFunc = [&matchStreamInfo](std::shared_ptr<PipeStreamPropInfo> streamPropInfo) {
        CHECK_AND_RETURN_RET(streamPropInfo != nullptr, false);
        return streamPropInfo->sampleRate_ == matchStreamInfo.samplingRate;
    };
    matchInfos = SelectStreamPropInfo(matchInfos, limitFunc);

    return !matchInfos.empty() ?
        GetSuitableStreamPropInfo(matchStreamInfo.format, matchStreamInfo.samplingRate, matchInfos) :
        GetSuitableStreamPropInfo(matchStreamInfo.format, matchStreamInfo.samplingRate, dynamicStreamPropInfos);
}

std::shared_ptr<PipeStreamPropInfo> AudioCoreConfigManager::GetDynamicStreamPropInfoFromPipeForViVid(
    std::shared_ptr<AdapterPipeInfo> &info, AudioStreamInfo streamInfo, const std::string &networkId)
{
    CHECK_AND_RETURN_RET_LOG(info != nullptr, nullptr, "info is null");
    std::list<std::shared_ptr<PipeStreamPropInfo>> dynamicStreamPropInfos = info->GetDynamicStreamPropInfos(networkId);
    CHECK_AND_RETURN_RET_LOG(!dynamicStreamPropInfos.empty(), nullptr, "dynamicStreamPropInfos is empty");
    std::vector<std::pair<AudioChannel, AudioChannelLayout>> channelLayouts = {
        {CHANNEL_12, CH_LAYOUT_7POINT1POINT4},
        {CHANNEL_8, CH_LAYOUT_5POINT1POINT2}
    };
    AudioStreamInfo matchStreamInfo = streamInfo;
    for (auto layout : channelLayouts) {
        // first match channelLayout
        for (auto &streamProp : dynamicStreamPropInfos) {
            CHECK_AND_CONTINUE(streamProp != nullptr);
            if (streamProp->channelLayout_ == layout.second) {
                matchStreamInfo.channels = layout.first;
                matchStreamInfo.channelLayout = layout.second;
                AUDIO_INFO_LOG("match layout as %{public}llx", static_cast<unsigned long long>(layout.second));
                return GetDynamicStreamPropInfoFromPipe(info, matchStreamInfo, networkId);
            }
        }
    }
    return GetDynamicStreamPropInfoFromPipe(info, matchStreamInfo, networkId);
}

bool AudioCoreConfigManager::MatchStreamPropInfo(std::shared_ptr<PipeStreamPropInfo> &info,
    std::shared_ptr<AdapterPipeInfo> &adapterPipeInfo, const AudioStreamInfo &streamInfo,
    const std::string &networkId)
{
    AudioStreamInfo temp(streamInfo.samplingRate, streamInfo.encoding, streamInfo.format, streamInfo.channels,
        streamInfo.channelLayout);
    std::shared_ptr<PipeStreamPropInfo> streamProp = GetStreamPropInfoFromPipe(adapterPipeInfo, temp, networkId);
    if (streamProp != nullptr) {
        info = streamProp;
        return true;
    }
    return false;
}

std::shared_ptr<PipeStreamPropInfo> AudioCoreConfigManager::GetStreamPropInfoFromPipe(
    std::shared_ptr<AdapterPipeInfo> &info, const AudioStreamInfo &streamInfo, const std::string &networkId)
{
    CHECK_AND_RETURN_RET_LOG(info != nullptr, nullptr, "info is nullptr");
    // use dynamic streamprop
    if (info->GetDynamicStreamPropInfosSize(networkId) != 0) {
        if (streamInfo.encoding == AudioEncodingType::ENCODING_AUDIOVIVID) {
            return GetDynamicStreamPropInfoFromPipeForViVid(info, streamInfo, networkId);
        } else {
            AudioStreamInfo matchStreamInfo = streamInfo;
            return GetDynamicStreamPropInfoFromPipe(info, matchStreamInfo, networkId);
        }
    }

    // use xml config streamprop
    AudioSampleFormat format = streamInfo.format;
    uint32_t sampleRate = static_cast<uint32_t>(streamInfo.samplingRate);
    AudioChannel channels = streamInfo.channels;
#ifdef MULTI_BUS_ENABLE
    for (const auto &streamProp : info->streamPropInfos_) {
        if (streamProp->channels_ == channels) {
            return streamProp;
        }
    }
    for (const auto &streamProp : info->streamPropInfos_) {
        if (streamProp->channels_ > AudioCahnnel::STEREO &&
            channels > AudioCahnnel::STEREO) {
            return streamProp;
        }
    }
#else
    for (auto &streamProp : info->streamPropInfos_) {
        if (streamProp->format_ == format &&
            streamProp->sampleRate_ == sampleRate &&
            streamProp->channels_ == channels) {
            return streamProp;
        }
    }
#endif
    return nullptr;
}

bool AudioCoreConfigManager::SupportImplicitConversion(std::shared_ptr<AudioStreamDescriptor> &desc)
{
    CHECK_AND_RETURN_RET_LOG(desc != nullptr, false, "desc is nullptr");
    uint32_t routeFlag = desc->routeFlag_;
    bool isOutput = desc->IsPlayback();
    // arm device fast router support implicit conversion
    if (isOutput && ((routeFlag & AUDIO_OUTPUT_FLAG_FAST) || (routeFlag & AUDIO_OUTPUT_FLAG_ULTRA_FAST)) &&
        desc->GetMainNewDeviceType() == DEVICE_TYPE_USB_ARM_HEADSET) {
        AUDIO_INFO_LOG("Arm usb fast playback support, sessionId:%{public}d", desc->GetSessionId());
        return true;
    }
    if (isOutput) {
        if ((routeFlag & AUDIO_OUTPUT_FLAG_NORMAL) ||
            ((routeFlag & AUDIO_OUTPUT_FLAG_DIRECT) && (routeFlag & AUDIO_OUTPUT_FLAG_HD)) ||
            (routeFlag & AUDIO_OUTPUT_FLAG_MULTICHANNEL) ||
            (routeFlag & AUDIO_OUTPUT_FLAG_LOWPOWER) ||
            (routeFlag & AUDIO_OUTPUT_FLAG_VOICE_CALL_ASSISTANT)) {
            return true;
        }
    } else {
        if ((routeFlag & AUDIO_INPUT_FLAG_NORMAL) ||
            (routeFlag & AUDIO_INPUT_FLAG_WAKEUP)) {
            return true;
        }
    }
    return false;
}

DirectPlaybackMode AudioCoreConfigManager::GetDirectPlaybackSupport(std::shared_ptr<AudioDeviceDescriptor> desc,
    const AudioStreamInfo &streamInfo)
{
    std::shared_ptr<AdapterDeviceInfo> deviceInfo = audioPolicyConfig_.GetAdapterDeviceInfo(
        desc->deviceType_, desc->deviceRole_, desc->networkId_, AUDIO_FLAG_NONE,
        0, "", desc->isUnidirectional_);
    CHECK_AND_RETURN_RET_LOG(deviceInfo != nullptr, DIRECT_PLAYBACK_NOT_SUPPORTED, "Find device failed");
    CHECK_AND_RETURN_RET_LOG(streamInfo.encoding != ENCODING_EAC3 || desc->deviceType_ == DEVICE_TYPE_HDMI ||
        desc->deviceType_ == DEVICE_TYPE_LINE_DIGITAL, DIRECT_PLAYBACK_NOT_SUPPORTED, "Not support eac3");

    if ((streamInfo.encoding == ENCODING_EAC3) &&
        (desc->deviceType_ == DEVICE_TYPE_HDMI || desc->deviceType_ == DEVICE_TYPE_LINE_DIGITAL)) {
        for (auto &pipeIt : deviceInfo->supportPipeMap_) {
            if (pipeIt.second != nullptr && pipeIt.second->supportEncodingEac3_ &&
                IsStreamPropMatch(streamInfo, pipeIt.second->streamPropInfos_)) {
                AUDIO_INFO_LOG("Support encoding type eac3");
                return DIRECT_PLAYBACK_BITSTREAM_SUPPORTED;
            }
        }
        AUDIO_INFO_LOG("Not support eac3");
    }

    if (streamInfo.encoding == ENCODING_PCM) {
        for (auto &pipeIt : deviceInfo->supportPipeMap_) {
            if ((pipeIt.first & AUDIO_OUTPUT_FLAG_DIRECT) && pipeIt.second != nullptr &&
                IsStreamPropMatch(streamInfo, pipeIt.second->streamPropInfos_)) {
                AUDIO_INFO_LOG("Support encoding type pcm");
                return DIRECT_PLAYBACK_PCM_SUPPORTED;
            }
        }
        AUDIO_INFO_LOG("Not support pcm");
    }

    return DIRECT_PLAYBACK_NOT_SUPPORTED;
}

bool AudioCoreConfigManager::IsStreamPropMatch(const AudioStreamInfo &streamInfo,
    std::list<std::shared_ptr<PipeStreamPropInfo>> &infos)
{
    for (auto info : infos) {
        if (info != nullptr && info->format_ == streamInfo.format && info->sampleRate_ == streamInfo.samplingRate &&
            info->channels_ == streamInfo.channels) {
            return true;
        }
    }
    return false;
}

std::shared_ptr<PipeStreamPropInfo> AudioCoreConfigManager::GetStreamPropInfoForMultiChannel(
    std::shared_ptr<AudioStreamDescriptor> &desc, std::shared_ptr<AdapterPipeInfo> &info,
    AudioChannelLayout channelLayout)
{
    auto tempStreamProp = info->streamPropInfos_.front();

    // for collaboration playback need convert t0 4 channel.
    if (desc->isNearLinkCollaborationEnable_) {
        tempStreamProp->bufferSize_ = ((tempStreamProp->bufferSize_ * static_cast<uint32_t>(CHANNEL_4)) /
            static_cast<uint32_t>(tempStreamProp->channels_));
        tempStreamProp->channels_ = CHANNEL_4;
        tempStreamProp->channelLayout_ = CH_LAYOUT_QUAD;
        tempStreamProp->isCollaborationEnable_ = true;
        AUDIO_INFO_LOG("GetStreamPropInfoForMultiChannel isCollaborationEnable_ true");
        return tempStreamProp;
    }
    tempStreamProp->isCollaborationEnable_ = false;

    // for audiovivid, need convert to 5.1.2 channelLayout
    if (desc->streamInfo_.encoding == AudioEncodingType::ENCODING_AUDIOVIVID) {
        tempStreamProp->bufferSize_ = ((tempStreamProp->bufferSize_ * static_cast<uint32_t>(CHANNEL_8)) /
            static_cast<uint32_t>(tempStreamProp->channels_));
        tempStreamProp->channels_ = CHANNEL_8;
        tempStreamProp->channelLayout_ = CH_LAYOUT_5POINT1POINT2;
    }

    // for pcm, need match channelLayout
    if (desc->streamInfo_.encoding == AudioEncodingType::ENCODING_PCM) {
        for (auto &streamProp : info->streamPropInfos_) {
            if (streamProp && streamProp->channelLayout_ == channelLayout) {
                tempStreamProp = streamProp;
                break;
            }
        }
    }

    if (Util::IsEnhancedRoutingSupported()) {
        DeviceType deviceType = desc->GetMainNewDeviceType();
        if (AudioPolicyManagerFactory::GetAudioPolicyManager().
            IsChannelLayoutSupportedForDspEffect(tempStreamProp->channelLayout_, deviceType)) {
            return tempStreamProp;
        }
    } else {
        if (AudioPolicyManagerFactory::GetAudioPolicyManager().
            IsChannelLayoutSupportedForDspEffect(tempStreamProp->channelLayout_)) {
            return tempStreamProp;
        }
    }

    AUDIO_INFO_LOG("not support channelLayout:%{public}" PRIu64, tempStreamProp->channelLayout_);
    // use default 5.1 channelLayout for multi channel pipe
    tempStreamProp->bufferSize_ =
        ((tempStreamProp->bufferSize_ * static_cast<uint32_t>(CHANNEL_6)) /
        static_cast<uint32_t>(tempStreamProp->channels_));
    tempStreamProp->channels_ = CHANNEL_6;
    tempStreamProp->channelLayout_ = CH_LAYOUT_5POINT1;
    return tempStreamProp;
}

bool AudioCoreConfigManager::IsMultichannelPlaybackSupported(AudioStreamInfo &streamInfo,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc)
{
    bool isSupported = false;
    for (auto &audioDeviceDescriptor : desc) {
        CHECK_AND_CONTINUE_LOG(audioDeviceDescriptor != nullptr, "audioDeviceDescriptor is nullptr");

        isSupported = GetPlaybackStreamSupport(streamInfo, AUDIO_OUTPUT_FLAG_MULTICHANNEL,
            audioDeviceDescriptor);

        CHECK_AND_BREAK_LOG(!isSupported, "Support MultichannelPlayback");
    }

    return isSupported;
}

bool AudioCoreConfigManager::GetPlaybackStreamSupport(AudioStreamInfo &streamInfo, uint32_t flag,
    std::shared_ptr<AudioDeviceDescriptor> &audioDeviceDesc)
{
    std::shared_ptr<AdapterDeviceInfo> deviceInfo = nullptr;

    deviceInfo = audioPolicyConfig_.GetAdapterDeviceInfo(audioDeviceDesc->deviceType_,
        audioDeviceDesc->deviceRole_, audioDeviceDesc->networkId_, flag,
        0, "", audioDeviceDesc->isUnidirectional_);
    CHECK_AND_RETURN_RET_LOG(deviceInfo != nullptr, false, "Find device failed");

    for (auto &pipeIt : deviceInfo->supportPipeMap_) {
        CHECK_AND_CONTINUE(pipeIt.second != nullptr);

        CHECK_AND_CONTINUE(pipeIt.second->supportFlags_ & flag);
        CHECK_AND_RETURN_RET(!pipeIt.second->needUidCheck_, false);
        
        // consider the logic of path support under format conversion
        AudioSampleFormat tempFormat = streamInfo.format;
        AudioChannelLayout tempLayout = streamInfo.channelLayout;

        for (auto it = pipeIt.second->streamPropInfos_.begin(); it != pipeIt.second->streamPropInfos_.end(); ++it) {
            CHECK_AND_RETURN_RET((*it)->format_ != tempFormat || (*it)->sampleRate_ != streamInfo.samplingRate ||
                (*it)->channelLayout_ != tempLayout, true);
        }
    }
    return false;
}

bool AudioCoreConfigManager::IsDirectPlaybackSupported(AudioStreamInfo &streamInfo,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc, int32_t usage)
{
    std::shared_ptr<AdapterDeviceInfo> deviceInfo = nullptr;

    for (auto &audioDeviceDescriptor : desc) {
        CHECK_AND_CONTINUE_LOG(audioDeviceDescriptor != nullptr, "audioDeviceDescriptor is nullptr");

        deviceInfo = audioPolicyConfig_.GetAdapterDeviceInfo(audioDeviceDescriptor->deviceType_,
            audioDeviceDescriptor->deviceRole_, audioDeviceDescriptor->networkId_, AUDIO_OUTPUT_FLAG_HD,
            0, "", audioDeviceDescriptor->isUnidirectional_);
        CHECK_AND_RETURN_RET_LOG(deviceInfo != nullptr, false, "Find device failed");

        DirectPlaybackMode mode = GetDirectPlaybackSupport(audioDeviceDescriptor, streamInfo);

        CHECK_AND_RETURN_RET(mode == DIRECT_PLAYBACK_NOT_SUPPORTED, true);
    }

    return false;
}

bool AudioCoreConfigManager::IsOffloadPlaybackSupported(AudioStreamInfo &streamInfo,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc, int32_t usage)
{
    CHECK_AND_RETURN_RET(usage == STREAM_USAGE_MUSIC || usage == STREAM_USAGE_AUDIOBOOK, false);

    bool isSupported = false;
    for (auto &audioDeviceDescriptor : desc) {
        CHECK_AND_CONTINUE_LOG(audioDeviceDescriptor != nullptr, "audioDeviceDescriptor is nullptr");

        isSupported = GetPlaybackStreamSupport(streamInfo, AUDIO_OUTPUT_FLAG_LOWPOWER,
            audioDeviceDescriptor);
        CHECK_AND_BREAK_LOG(!isSupported, "Support OffloadPlayback");
    }

    return isSupported;
}

bool AudioCoreConfigManager::NeedUidCheckForOffloadPipe(const std::shared_ptr<AudioStreamDescriptor> &desc)
{
    CHECK_AND_RETURN_RET_LOG(desc != nullptr, false, "desc is nullptr");
    CHECK_AND_RETURN_RET_LOG(!desc->newDeviceDescs_.empty(), false, "newDeviceDescs is empty");
    auto newDeviceDesc = desc->newDeviceDescs_.front();
    CHECK_AND_RETURN_RET_LOG(newDeviceDesc != nullptr, false, "newDeviceDesc is nullptr");
    std::shared_ptr<AdapterDeviceInfo> deviceInfo = audioPolicyConfig_.GetAdapterDeviceInfo(newDeviceDesc->deviceType_,
        newDeviceDesc->deviceRole_, newDeviceDesc->networkId_, desc->routeFlag_,
        0, "", newDeviceDesc->isUnidirectional_);
    CHECK_AND_RETURN_RET(deviceInfo != nullptr, false);

    for (const auto &[flag, pipeInfo] : deviceInfo->supportPipeMap_) {
        CHECK_AND_CONTINUE(pipeInfo != nullptr);
        CHECK_AND_CONTINUE((flag & AUDIO_OUTPUT_FLAG_LOWPOWER) == AUDIO_OUTPUT_FLAG_LOWPOWER);
        if (pipeInfo->needUidCheck_) {
            return true;
        }
    }
    return false;
}

bool AudioCoreConfigManager::IsDeviceSimulated(std::shared_ptr<AudioDeviceDescriptor> desc)
{
    CHECK_AND_RETURN_RET_LOG(desc != nullptr, false, "desc is nullptr");
    CHECK_AND_RETURN_RET(desc->deviceType_ != DEVICE_TYPE_REMOTE_CAST, false);
    std::shared_ptr<AdapterDeviceInfo> deviceInfo = audioPolicyConfig_.GetAdapterDeviceInfo(
        desc->deviceType_, desc->deviceRole_, desc->networkId_, AUDIO_FLAG_NONE,
        0, "", desc->isUnidirectional_);
    CHECK_AND_RETURN_RET(deviceInfo != nullptr, false);
    return deviceInfo->isSimulated_;
}

void AudioCoreConfigManager::AddRequiredPipe(const RequiredPipeInfo &pipeInfo)
{
    requiredPipes_.push_back(pipeInfo);
    AUDIO_INFO_LOG("Add required pipe, adapter: %{public}s, routeFlag: %{public}u",
        pipeInfo.adapterName.c_str(), pipeInfo.routeFlag);
}

std::vector<RequiredPipeInfo> AudioCoreConfigManager::GetRequiredPipes()
{
    return requiredPipes_;
}
}
}
