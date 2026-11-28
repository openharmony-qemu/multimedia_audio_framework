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
#define LOG_TAG "HpaeNodeCommon"
#endif

#include <cinttypes>
#include <iomanip>
#include <sstream>
#include "hpae_node_common.h"
#include "audio_errors.h"
#include "audio_engine_log.h"
#include "stream_dfx_manager.h"
#include "audio_collaboration_manager.h"
#include "audio_address_secure_hash.h"

namespace OHOS {
namespace AudioStandard {
namespace HPAE {
static constexpr uint64_t TIME_US_PER_S = 1000000;
static constexpr float MAX_SINK_VOLUME_LEVEL = 1.0;
static constexpr uint32_t MS_PER_SECOND = 1000;
static constexpr uint32_t FRAME_LENGTH_LIMIT = 38400;

static std::map<AudioStreamType, HpaeProcessorType> g_streamTypeToSceneTypeMap = {
    {STREAM_MUSIC, HPAE_SCENE_MUSIC},
    {STREAM_GAME, HPAE_SCENE_GAME},
    {STREAM_MOVIE, HPAE_SCENE_MOVIE},
    {STREAM_GAME, HPAE_SCENE_GAME},
    {STREAM_SPEECH, HPAE_SCENE_SPEECH},
    {STREAM_VOICE_RING, HPAE_SCENE_RING},
    {STREAM_VOICE_COMMUNICATION, HPAE_SCENE_VOIP_DOWN},
    {STREAM_MEDIA, HPAE_SCENE_OTHERS}
};

static std::map<AudioEffectScene, HpaeProcessorType> g_effectSceneToProcessorTypeMap = {
    {SCENE_OTHERS, HPAE_SCENE_OTHERS},
    {SCENE_MUSIC, HPAE_SCENE_MUSIC},
    {SCENE_MOVIE, HPAE_SCENE_MOVIE},
    {SCENE_GAME, HPAE_SCENE_GAME},
    {SCENE_SPEECH, HPAE_SCENE_SPEECH},
    {SCENE_RING, HPAE_SCENE_RING},
    {SCENE_VOIP_DOWN, HPAE_SCENE_VOIP_DOWN},
    {SCENE_COLLABORATIVE, HPAE_SCENE_COLLABORATIVE}
};

static std::unordered_map<SourceType, HpaeProcessorType> g_sourceTypeToSceneTypeMap = {
    {SOURCE_TYPE_MIC, HPAE_SCENE_RECORD},
    {SOURCE_TYPE_CAMCORDER, HPAE_SCENE_RECORD},
    {SOURCE_TYPE_VOICE_CALL, HPAE_SCENE_VOIP_UP},
    {SOURCE_TYPE_VOICE_COMMUNICATION, HPAE_SCENE_VOIP_UP},
    {SOURCE_TYPE_VOICE_TRANSCRIPTION, HPAE_SCENE_PRE_ENHANCE},
    {SOURCE_TYPE_VOICE_MESSAGE, HPAE_SCENE_VOICE_MESSAGE},
    {SOURCE_TYPE_VOICE_RECOGNITION, HPAE_SCENE_RECOGNITION}
};

static std::unordered_set<HpaeProcessorType> g_processorTypeNeedEcSet = {
    HPAE_SCENE_VOIP_UP,
    HPAE_SCENE_PRE_ENHANCE,
    HPAE_SCENE_RECOGNITION,
};

static std::unordered_set<HpaeProcessorType> g_processorTypeNeedMicRefSet = {
    HPAE_SCENE_VOIP_UP,
    HPAE_SCENE_RECORD,
};

static std::unordered_map<HpaeProcessorType, AudioEnhanceScene> g_processorTypeToSceneTypeMap = {
    {HPAE_SCENE_RECORD, SCENE_RECORD},
    {HPAE_SCENE_VOIP_UP, SCENE_VOIP_UP},
    {HPAE_SCENE_PRE_ENHANCE, SCENE_PRE_ENHANCE},
    {HPAE_SCENE_VOICE_MESSAGE, SCENE_VOICE_MESSAGE},
    {HPAE_SCENE_RECOGNITION, SCENE_RECOGNITION},
};

static std::unordered_map<HpaeSessionState, std::string> g_sessionStateToStrMap = {
    {HPAE_SESSION_NEW, "NEW"},
    {HPAE_SESSION_PREPARED, "PREPARED"},
    {HPAE_SESSION_RUNNING, "RUNNING"},
    {HPAE_SESSION_PAUSING, "PAUSING"},
    {HPAE_SESSION_PAUSED, "PAUSED"},
    {HPAE_SESSION_STOPPING, "STOPPING"},
    {HPAE_SESSION_STOPPED, "STOPPED"},
    {HPAE_SESSION_RELEASED, "RELEASED"}
};

static std::unordered_map<StreamManagerState, std::string> g_streamMgrStateToStrMap = {
    {STREAM_MANAGER_NEW, "NEW"},
    {STREAM_MANAGER_IDLE, "IDLE"},
    {STREAM_MANAGER_RUNNING, "RUNNING"},
    {STREAM_MANAGER_SUSPENDED, "SUSPENDED"},
    {STREAM_MANAGER_RELEASED, "RELEASED"}
};

static std::map<std::string, uint32_t> g_formatFromParserStrToEnum = {
    {"s16", SAMPLE_S16LE},
    {"s16le", SAMPLE_S16LE},
    {"s24", SAMPLE_S24LE},
    {"s24le", SAMPLE_S24LE},
    {"s32", SAMPLE_S32LE},
    {"s32le", SAMPLE_S32LE},
    {"f32", SAMPLE_F32LE},
    {"f32le", SAMPLE_F32LE},
};

static std::map<uint32_t, std::string> g_formatFromParserEnumToStr = {
    {SAMPLE_S16LE, "s16le"},
    {SAMPLE_S24LE, "s24le"},
    {SAMPLE_S32LE, "s32le"},
    {SAMPLE_F32LE, "f32le"},
};

static std::unordered_map<std::string, AudioPipeType> g_deviceClassToPipeMap = {
    {"primary", PIPE_TYPE_OUT_NORMAL},
    {"a2dp", PIPE_TYPE_OUT_NORMAL},
    {"remote", PIPE_TYPE_OUT_NORMAL},
    {"dp", PIPE_TYPE_OUT_NORMAL},
    {"multichannel", PIPE_TYPE_OUT_MULTICHANNEL},
    {"voip", PIPE_TYPE_OUT_DIRECT_NORMAL},
    {"direct", PIPE_TYPE_OUT_DIRECT_NORMAL},
    {"primary_voice_call_assistant", PIPE_TYPE_OUT_VOICE_CALL_ASSISTANT},
};

static std::map<HpaeSessionState, RendererState> g_hapeToRendererStateMap = {
    {HPAE_SESSION_INVALID, RENDERER_INVALID},
    {HPAE_SESSION_NEW, RENDERER_NEW},
    {HPAE_SESSION_PREPARED, RENDERER_PREPARED},
    {HPAE_SESSION_RUNNING, RENDERER_RUNNING},
    {HPAE_SESSION_PAUSING, RENDERER_PAUSED},
    {HPAE_SESSION_PAUSED, RENDERER_PAUSED},
    {HPAE_SESSION_STOPPING, RENDERER_STOPPED},
    {HPAE_SESSION_STOPPED, RENDERER_STOPPED},
    {HPAE_SESSION_RELEASED, RENDERER_RELEASED},
};

static std::map<HpaeSessionState, CapturerState> g_hapeToCapturerStateMap = {
    {HPAE_SESSION_INVALID, CAPTURER_INVALID},
    {HPAE_SESSION_NEW, CAPTURER_NEW},
    {HPAE_SESSION_PREPARED, CAPTURER_PREPARED},
    {HPAE_SESSION_RUNNING, CAPTURER_RUNNING},
    {HPAE_SESSION_PAUSING, CAPTURER_PAUSED},
    {HPAE_SESSION_PAUSED, CAPTURER_PAUSED},
    {HPAE_SESSION_STOPPING, CAPTURER_STOPPED},
    {HPAE_SESSION_STOPPED, CAPTURER_STOPPED},
    {HPAE_SESSION_RELEASED, CAPTURER_RELEASED},
};

AudioPipeType ConvertDeviceClassToPipe(const std::string &deviceClass)
{
    auto item = g_deviceClassToPipeMap.find(deviceClass);
    if (item == g_deviceClassToPipeMap.end()) {
        return PIPE_TYPE_UNKNOWN;
    }
    return item->second;
}

std::string ConvertSessionState2Str(HpaeSessionState state)
{
    if (g_sessionStateToStrMap.find(state) == g_sessionStateToStrMap.end()) {
        return "UNKNOWN";
    }
    return g_sessionStateToStrMap[state];
}

std::string ConvertStreamManagerState2Str(StreamManagerState state)
{
    if (g_streamMgrStateToStrMap.find(state) == g_streamMgrStateToStrMap.end()) {
        return "UNKNOWN";
    }
    return g_streamMgrStateToStrMap[state];
}

HpaeProcessorType TransStreamTypeToSceneType(AudioStreamType streamType)
{
    if (g_streamTypeToSceneTypeMap.find(streamType) == g_streamTypeToSceneTypeMap.end()) {
        return HPAE_SCENE_EFFECT_NONE;
    } else {
        return g_streamTypeToSceneTypeMap[streamType];
    }
}

HpaeProcessorType TransEffectSceneToSceneType(AudioEffectScene effectScene)
{
    if (g_effectSceneToProcessorTypeMap.find(effectScene) == g_effectSceneToProcessorTypeMap.end()) {
        return HPAE_SCENE_EFFECT_NONE;
    } else {
        return g_effectSceneToProcessorTypeMap[effectScene];
    }
}

DeviceType GetDeviceType(CollaborationState isCollaborationEnabled)
{
    switch (isCollaborationEnabled) {
        case COLLABORATION_BLUETOOTH_OPEN:
            return DEVICE_TYPE_BLUETOOTH_A2DP;
        case COLLABORATION_NEARLINK_OPEN:
            return DEVICE_TYPE_NEARLINK;
        default:
            return DEVICE_TYPE_INVALID;
    }
}

void TransNodeInfoForCollaboration(HpaeNodeInfo &nodeInfo, CollaborationState isCollaborationEnabled)
{
    AudioCollaborationManager *audioCollaborationManager = AudioCollaborationManager::GetInstance();
    CHECK_AND_RETURN_LOG(audioCollaborationManager != nullptr, "null audioCollaborationManager");
    if ((isCollaborationEnabled == COLLABORATION_BLUETOOTH_OPEN ||
        isCollaborationEnabled == COLLABORATION_NEARLINK_OPEN) && nodeInfo.sceneType != HPAE_SCENE_COLLABORATIVE) {
        if (audioCollaborationManager->IsStreamUsageSupported(GetDeviceType(isCollaborationEnabled),
            nodeInfo.effectInfo.streamUsage)) {
            nodeInfo.effectInfo.lastEffectScene = nodeInfo.effectInfo.effectScene;
            nodeInfo.effectInfo.effectScene = SCENE_COLLABORATIVE;
            nodeInfo.sceneType = HPAE_SCENE_COLLABORATIVE;
            AUDIO_INFO_LOG("collaboration enabled, effectScene from %{public}d, sceneType changed to %{public}d",
                nodeInfo.effectInfo.lastEffectScene, nodeInfo.sceneType);
        }
    } else if (isCollaborationEnabled == COLLABORATION_CLOSE) {
        RecoverNodeInfoForCollaboration(nodeInfo);
    }
}

HpaeProcessorType TransSourceTypeToSceneType(SourceType sourceType)
{
    if (g_sourceTypeToSceneTypeMap.find(sourceType) == g_sourceTypeToSceneTypeMap.end()) {
        return HPAE_SCENE_EFFECT_NONE;
    } else {
        return g_sourceTypeToSceneTypeMap[sourceType];
    }
}

bool CheckSceneTypeNeedEc(HpaeProcessorType processorType)
{
    return g_processorTypeNeedEcSet.find(processorType) != g_processorTypeNeedEcSet.end();
}

bool CheckSceneTypeNeedMicRef(HpaeProcessorType processorType)
{
    return g_processorTypeNeedMicRefSet.find(processorType) != g_processorTypeNeedMicRefSet.end();
}

static std::unordered_map<HpaeProcessorType, std::string> g_processorTypeToEffectSceneTypeMap = {
    {HPAE_SCENE_DEFAULT, "HPAE_SCENE_DEFAULT"},
    {HPAE_SCENE_OTHERS, "SCENE_OTHERS"},
    {HPAE_SCENE_MUSIC, "SCENE_MUSIC"},
    {HPAE_SCENE_GAME, "SCENE_GAME"},
    {HPAE_SCENE_MOVIE, "SCENE_MOVIE"},
    {HPAE_SCENE_SPEECH, "SCENE_SPEECH"},
    {HPAE_SCENE_RING, "SCENE_RING"},
    {HPAE_SCENE_VOIP_DOWN, "SCENE_VOIP_DOWN"},
    {HPAE_SCENE_COLLABORATIVE, "SCENE_COLLABORATIVE"}};

std::string TransProcessorTypeToSceneType(HpaeProcessorType processorType)
{
    if (g_processorTypeToEffectSceneTypeMap.find(processorType) == g_processorTypeToEffectSceneTypeMap.end()) {
        return "SCENE_EXTRA";
    } else {
        return g_processorTypeToEffectSceneTypeMap[processorType];
    }
}

bool CheckHpaeNodeInfoIsSame(HpaeNodeInfo &preNodeInfo, HpaeNodeInfo &curNodeInfo)
{
    uint32_t preEffectiveRate = preNodeInfo.GetEffectiveSampleRate();
    uint32_t curEffectiveRate = curNodeInfo.GetEffectiveSampleRate();
    return preNodeInfo.channels == curNodeInfo.channels &&  //&& preNodeInfo.format == curNodeInfo.format todo
           preEffectiveRate == curEffectiveRate &&
           preNodeInfo.channelLayout == curNodeInfo.channelLayout;
}

std::string TransNodeInfoToStringKey(HpaeNodeInfo& nodeInfo)
{
    uint32_t effectiveRate = nodeInfo.GetEffectiveSampleRate();
    // frameLen is part of the key: converter/output buffers are sized by frameLen, so sessions
    // with identical rate/channels/format but different spans must not share a cached converter
    // frozen at another session's frameLen (cross-session buffer overrun).
    std::string nodeKey = std::to_string(nodeInfo.sourceBufferType) + "_" +
                          std::to_string(effectiveRate) + "_" +
                          std::to_string(nodeInfo.channels) + "_" +
                          std::to_string(nodeInfo.format) + "_" +
                          std::to_string(nodeInfo.channelLayout) + "_" +
                          std::to_string(nodeInfo.frameLen);
    return nodeKey;
}

AudioEnhanceScene TransProcessType2EnhanceScene(const HpaeProcessorType &processorType)
{
    if (g_processorTypeToSceneTypeMap.find(processorType) == g_processorTypeToSceneTypeMap.end()) {
        return SCENE_NONE;
    } else {
        return g_processorTypeToSceneTypeMap[processorType];
    }
}

size_t ConvertUsToFrameCount(uint64_t usTime, const HpaeNodeInfo &nodeInfo)
{
    uint32_t effectiveRate = nodeInfo.GetEffectiveSampleRate();
    return usTime * effectiveRate / TIME_US_PER_S / nodeInfo.frameLen;
}

uint64_t ConvertDatalenToUs(size_t bufferSize, const HpaeNodeInfo &nodeInfo)
{
    uint32_t effectiveRate = nodeInfo.GetEffectiveSampleRate();
    if (nodeInfo.channels == 0 || GetSizeFromFormat(nodeInfo.format) == 0 || effectiveRate == 0) {
        AUDIO_ERR_LOG("invalid nodeInfo");
        return 0;
    }

    double samples = static_cast<double>(bufferSize) /
                     (nodeInfo.channels * GetSizeFromFormat(nodeInfo.format));
    double seconds = samples / static_cast<double>(effectiveRate);
    double microseconds = seconds * TIME_US_PER_S;

    return static_cast<uint64_t>(microseconds);
}

AudioSampleFormat TransFormatFromStringToEnum(std::string format)
{
    return static_cast<AudioSampleFormat>(g_formatFromParserStrToEnum[format]);
}

int32_t TransModuleInfoToHpaeSinkInfo(const AudioModuleInfo &audioModuleInfo, HpaeSinkInfo &sinkInfo)
{
    if (g_formatFromParserStrToEnum.find(audioModuleInfo.format) == g_formatFromParserStrToEnum.end()) {
        AUDIO_ERR_LOG("openaudioport failed,format:%s not supported", audioModuleInfo.format.c_str());
        return ERROR;
    }
    sinkInfo.deviceNetId = audioModuleInfo.networkId;
    sinkInfo.deviceClass = audioModuleInfo.className;
    sinkInfo.suspendTime = audioModuleInfo.suspendIdleTimeout;
    AUDIO_INFO_LOG("HpaeManager::deviceNetId: %s, deviceClass: %s, suspend_time: %{public}u",
        sinkInfo.deviceNetId.c_str(),
        sinkInfo.deviceClass.c_str(),
        sinkInfo.suspendTime);
    sinkInfo.adapterName = audioModuleInfo.adapterName;
    sinkInfo.lib = audioModuleInfo.lib;
    sinkInfo.splitMode = audioModuleInfo.extra;
    sinkInfo.filePath = audioModuleInfo.fileName;

    sinkInfo.samplingRate = static_cast<AudioSamplingRate>(StringToNum(audioModuleInfo.rate));
    sinkInfo.format = static_cast<AudioSampleFormat>(TransFormatFromStringToEnum(audioModuleInfo.format));
    sinkInfo.channels = static_cast<AudioChannel>(StringToNum(audioModuleInfo.channels));
    sinkInfo.macAddress = audioModuleInfo.macAddress;
    sinkInfo.busAddress = audioModuleInfo.busAddress;
    int32_t bufferSize = static_cast<int32_t>(StringToNum(audioModuleInfo.bufferSize));
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(sinkInfo.channels != CHANNEL_UNKNOW && sinkInfo.format != INVALID_WIDTH, ERROR,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(static_cast<int32_t>(getappuid()),
            BuildErrorCode(ProblemCategory::FAULT_NO_SOUND, OperationType::PLAY,
                BusinessScenario::SEND_DATA, ERR_INVALID_PARAM),
            "sink channels or format is invalid", false),
        "sink channels or format is invalid");
    sinkInfo.frameLen = static_cast<size_t>(bufferSize) / (sinkInfo.channels *
                                static_cast<size_t>(GetSizeFromFormat(sinkInfo.format)));
    sinkInfo.channelLayout = static_cast<uint64_t>(StringToNum(audioModuleInfo.channelLayout));
    sinkInfo.deviceType = static_cast<int32_t>(StringToNum(audioModuleInfo.deviceType));
    sinkInfo.volume = MAX_SINK_VOLUME_LEVEL;
    sinkInfo.openMicSpeaker = static_cast<uint32_t>(StringToNum(audioModuleInfo.OpenMicSpeaker));
    sinkInfo.renderInIdleState = static_cast<uint32_t>(StringToNum(audioModuleInfo.renderInIdleState));
    sinkInfo.offloadEnable = static_cast<uint32_t>(StringToNum(audioModuleInfo.offloadEnable));
    sinkInfo.sinkLatency = static_cast<uint32_t>(StringToNum(audioModuleInfo.sinkLatency));
    sinkInfo.fixedLatency = static_cast<uint32_t>(StringToNum(audioModuleInfo.fixedLatency));
    sinkInfo.deviceName = audioModuleInfo.name;
    sinkInfo.routeFlag = audioModuleInfo.routeFlag;
    sinkInfo.isUltraFast = (ULTRA_FAST_DEVICE_CLASSES.count(sinkInfo.deviceClass) > 0);
    if (audioModuleInfo.needEmptyChunk) {
        sinkInfo.needEmptyChunk = audioModuleInfo.needEmptyChunk.value();
    }
    AUDIO_INFO_LOG("sink info ch: %{public}u, channelLayout: %{public}" PRIu64 ", routeFlag: %{public}u",
        sinkInfo.channels,
        sinkInfo.channelLayout,
        sinkInfo.routeFlag);
    return SUCCESS;
}

int32_t TransModuleInfoToHpaeSourceInfo(const AudioModuleInfo &audioModuleInfo, HpaeSourceInfo &sourceInfo)
{
    if (g_formatFromParserStrToEnum.find(audioModuleInfo.format) == g_formatFromParserStrToEnum.end()) {
        AUDIO_ERR_LOG("openaudioport failed,format:%{public}s not supported", audioModuleInfo.format.c_str());
        return ERROR;
    }
    sourceInfo.deviceNetId = audioModuleInfo.networkId;
    sourceInfo.deviceClass = audioModuleInfo.className;
    sourceInfo.busAddress = audioModuleInfo.busAddress;
    sourceInfo.adapterName = audioModuleInfo.adapterName;
    sourceInfo.sourceName = audioModuleInfo.name;  // built_in_mic
    sourceInfo.deviceName = audioModuleInfo.name;
    sourceInfo.sourceType = static_cast<SourceType>(StringToNum(audioModuleInfo.sourceType));
    sourceInfo.filePath = audioModuleInfo.fileName;
    int32_t bufferSize = static_cast<int32_t>(StringToNum(audioModuleInfo.bufferSize));
    sourceInfo.channels = static_cast<AudioChannel>(StringToNum(audioModuleInfo.channels));
    sourceInfo.format = TransFormatFromStringToEnum(audioModuleInfo.format);
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(sourceInfo.channels != CHANNEL_UNKNOW && sourceInfo.format != INVALID_WIDTH,
        ERROR, StreamDfxManager::GetInstance().SendAudioErrorEvent(static_cast<int32_t>(getappuid()),
            BuildErrorCode(ProblemCategory::FAULT_NO_SOUND, OperationType::RECORD,
                BusinessScenario::SEND_DATA, ERR_INVALID_PARAM),
            "source channels or format is invalid", false),
        "source channels or format is invalid");
    sourceInfo.frameLen = static_cast<size_t>(bufferSize) / (sourceInfo.channels *
                                static_cast<size_t>(GetSizeFromFormat(sourceInfo.format)));
    sourceInfo.samplingRate = static_cast<AudioSamplingRate>(StringToNum(audioModuleInfo.rate));
    sourceInfo.channelLayout = static_cast<uint64_t>(StringToNum(audioModuleInfo.channelLayout));
    sourceInfo.deviceType = static_cast<int32_t>(StringToNum(audioModuleInfo.deviceType));
    sourceInfo.volume = MAX_SINK_VOLUME_LEVEL;  // 1.0f;
    sourceInfo.macAddress = audioModuleInfo.macAddress;

    sourceInfo.ecType = static_cast<HpaeEcType>(StringToNum(audioModuleInfo.ecType));
    sourceInfo.ecAdapterName = audioModuleInfo.ecAdapter;
    sourceInfo.ecSamplingRate = static_cast<AudioSamplingRate>(StringToNum(audioModuleInfo.ecSamplingRate));
    sourceInfo.ecFormat = TransFormatFromStringToEnum(audioModuleInfo.ecFormat);
    sourceInfo.ecChannels = static_cast<AudioChannel>(StringToNum(audioModuleInfo.ecChannels));
    sourceInfo.ecFrameLen = FRAME_LEN_20MS * (sourceInfo.ecSamplingRate / MS_PER_SECOND);

    sourceInfo.micRef = static_cast<HpaeMicRefSwitch>(StringToNum(audioModuleInfo.openMicRef));
    sourceInfo.micRefSamplingRate = static_cast<AudioSamplingRate>(StringToNum(audioModuleInfo.micRefRate));
    sourceInfo.micRefFormat = TransFormatFromStringToEnum(audioModuleInfo.micRefFormat);
    sourceInfo.micRefChannels = static_cast<AudioChannel>(StringToNum(audioModuleInfo.micRefChannels));
    sourceInfo.openMicSpeaker = static_cast<uint32_t>(StringToNum(audioModuleInfo.OpenMicSpeaker));
    sourceInfo.micRefFrameLen = FRAME_LEN_20MS * (sourceInfo.micRefSamplingRate / MS_PER_SECOND);
    sourceInfo.micInSamplingRate = static_cast<AudioSamplingRate>(StringToNum(audioModuleInfo.micInRate));
    sourceInfo.micInFormat = TransFormatFromStringToEnum(audioModuleInfo.micInFormat);
    sourceInfo.micInChannels = static_cast<AudioChannel>(StringToNum(audioModuleInfo.micInChannels));
    sourceInfo.routeFlag = audioModuleInfo.routeFlag;
    sourceInfo.isUltraFast = (audioModuleInfo.routeFlag & AUDIO_INPUT_FLAG_ULTRA_FAST) != 0;
    return SUCCESS;
}

bool CheckSourceInfoIsDifferent(const HpaeSourceInfo &info, const HpaeSourceInfo &oldInfo)
{
    auto getKey = [](const HpaeSourceInfo &sourceInfo) {
        return std::tie(
            sourceInfo.deviceNetId,
            sourceInfo.deviceClass,
            sourceInfo.adapterName,
            sourceInfo.sourceName,
            sourceInfo.sourceType,
            sourceInfo.filePath,
            sourceInfo.deviceName,
            sourceInfo.frameLen,
            sourceInfo.samplingRate,
            sourceInfo.format,
            sourceInfo.channels,
            sourceInfo.channelLayout,
            sourceInfo.deviceType,
            sourceInfo.volume,
            sourceInfo.openMicSpeaker,
            sourceInfo.ecType,
            sourceInfo.ecFrameLen,
            sourceInfo.ecSamplingRate,
            sourceInfo.ecFormat,
            sourceInfo.ecChannels,
            sourceInfo.micRef,
            sourceInfo.micRefFrameLen,
            sourceInfo.micRefSamplingRate,
            sourceInfo.micRefFormat,
            sourceInfo.micRefChannels,
            sourceInfo.micInSamplingRate,
            sourceInfo.micInFormat,
            sourceInfo.micInChannels,
            sourceInfo.routeFlag);
    };
    return getKey(info) != getKey(oldInfo);
}

std::string EncryptMacAddress(const std::string &address)
{
    const int32_t hexWidth = 2;
    unsigned char hash[SHA256_DIGEST_LENGTH];
    AudioAddressSecureHash::AudioSecureHashAlgo(reinterpret_cast<const unsigned char *>(address.c_str()),
        address.size(), hash);
    std::stringstream ss;
    for (int32_t i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
        ss << std::hex << std::setw(hexWidth) << std::setfill('0') << static_cast<int32_t>(hash[i]);
    }
    return ss.str();
}

void PrintAudioModuleInfo(const AudioModuleInfo &audioModuleInfo)
{
    AUDIO_INFO_LOG("rate: %{public}s ch: %{public}s buffersize: %{public}s "
        "format: %{public}s name: %{public}s  lib: %{public}s "
        "deviceType: %{public}s  className: %{public}s  adapterName: %{public}s "
        "OpenMicSpeaker: %{public}s networkId: %{public}s fileName: %{public}s "
        "fixedLatency: %{public}s sinkLatency: %{public}s renderInIdleState: %{public}s "
        "sceneName: %{public}s sourceType: %{public}s offloadEnable: %{public}s",
        audioModuleInfo.rate.c_str(), audioModuleInfo.channels.c_str(), audioModuleInfo.bufferSize.c_str(),
        audioModuleInfo.format.c_str(), audioModuleInfo.name.c_str(), audioModuleInfo.lib.c_str(),
        audioModuleInfo.deviceType.c_str(), audioModuleInfo.className.c_str(), audioModuleInfo.adapterName.c_str(),
        audioModuleInfo.OpenMicSpeaker.c_str(), audioModuleInfo.networkId.c_str(), audioModuleInfo.fileName.c_str(),
        audioModuleInfo.fixedLatency.c_str(), audioModuleInfo.sinkLatency.c_str(),
        audioModuleInfo.renderInIdleState.c_str(),
        audioModuleInfo.sceneName.c_str(), audioModuleInfo.sourceType.c_str(), audioModuleInfo.offloadEnable.c_str());
}

std::string TransFormatFromEnumToString(AudioSampleFormat format)
{
    CHECK_AND_RETURN_RET_LOG(
        g_formatFromParserEnumToStr.find(format) != g_formatFromParserEnumToStr.end(), "",
        "error param format");
    return g_formatFromParserEnumToStr[format];
}

void RecoverNodeInfoForCollaboration(HpaeNodeInfo &nodeInfo)
{
    if (nodeInfo.effectInfo.effectScene == SCENE_COLLABORATIVE) {
        nodeInfo.effectInfo.effectScene = nodeInfo.effectInfo.lastEffectScene;
        nodeInfo.sceneType = TransEffectSceneToSceneType(nodeInfo.effectInfo.effectScene);
        AUDIO_INFO_LOG("collaboration disabled, effectScene changed to %{public}d, sceneType changed to %{public}d",
            nodeInfo.effectInfo.effectScene, nodeInfo.sceneType);
    }
}

void TransStreamInfoToStreamDumpInfo(const std::unordered_map<uint32_t, HpaeSessionInfo> &streamInfoMap,
    std::vector<HpaeInputOutputInfo> &dumpInfo)
{
    std::transform(streamInfoMap.begin(), streamInfoMap.end(), std::back_inserter(dumpInfo),
        [](const auto &pair) {
            const HpaeSessionInfo &sessionInfo = pair.second;
            std::string config;
            TransDeviceInfoToString(sessionInfo.streamInfo, config);
            return HpaeInputOutputInfo {
                .sessionId = sessionInfo.streamInfo.sessionId,
                .deviceName = sessionInfo.streamInfo.deviceName,
                .uid = sessionInfo.streamInfo.uid,
                .pid = sessionInfo.streamInfo.pid,
                .tokenId = sessionInfo.streamInfo.tokenId,
                .offloadEnable = sessionInfo.offloadEnable,
                .privacyType = sessionInfo.streamInfo.privacyType,
                .config = config,
                .state = sessionInfo.state,
                .startTime = sessionInfo.startTime,
                .pipeType = sessionInfo.streamInfo.pipeType,
                .spanSizeInFrame = static_cast<uint32_t>(sessionInfo.streamInfo.frameLen)
            };
        });
}

int32_t CheckStreamInfo(const HpaeStreamInfo &streamInfo)
{
    if (streamInfo.frameLen == 0) {
        AUDIO_ERR_LOG("FrameLen is 0.");
        return ERROR;
    } else if (streamInfo.frameLen > FRAME_LENGTH_LIMIT) {
        AUDIO_ERR_LOG("FrameLen is over-sized.");
        return ERROR;
    }
    // Geometry guard: nodes allocate per-frame buffers as frameLen * channels *
    // GetSizeFromFormat(format), so an out-of-range enum (e.g. the default
    // CHANNEL_UNKNOW / INVALID_WIDTH) yields a zero-size buffer and a null
    // conversion target in HpaeSinkInputNode::DoProcess. Policy-level support
    // sets (RENDERER/CAPTURER_SUPPORTED_CHANNELS) are checked upstream.
    if (streamInfo.channels == CHANNEL_UNKNOW || streamInfo.channels > CHANNEL_16) {
        AUDIO_ERR_LOG("Invalid channels %{public}u", static_cast<uint32_t>(streamInfo.channels));
        return ERROR;
    }
    if (GetSizeFromFormat(streamInfo.format) == 0) {
        AUDIO_ERR_LOG("Invalid format %{public}u", static_cast<uint32_t>(streamInfo.format));
        return ERROR;
    }
    return SUCCESS;
}

int32_t CheckFramelen(const HpaeSinkInfo &sinkInfo)
{
    if (sinkInfo.frameLen == 0) {
        AUDIO_ERR_LOG("FrameLen is 0.");
        return ERROR;
    } else if (sinkInfo.frameLen > FRAME_LENGTH_LIMIT) {
        AUDIO_ERR_LOG("FrameLen is over-sized.");
        return ERROR;
    }
    return SUCCESS;
}

int32_t CheckSourceInfoFramelen(const HpaeSourceInfo &sourceInfo)
{
    if (sourceInfo.frameLen == 0) {
        AUDIO_ERR_LOG("FrameLen is 0.");
        return ERROR;
    } else if (sourceInfo.frameLen > FRAME_LENGTH_LIMIT) {
        AUDIO_ERR_LOG("FrameLen is over-sized.");
        return ERROR;
    }
    return SUCCESS;
}

void ConfigNodeInfo(HpaeNodeInfo &nodeInfo, const HpaeStreamInfo &streamInfo)
{
    nodeInfo.channels = streamInfo.channels;
    nodeInfo.format = streamInfo.format;
    nodeInfo.frameLen = streamInfo.frameLen;
    nodeInfo.streamType = streamInfo.streamType;
    nodeInfo.sessionId = streamInfo.sessionId;
    nodeInfo.customSampleRate = streamInfo.customSampleRate;
    nodeInfo.channelLayout = static_cast<AudioChannelLayout>(streamInfo.channelLayout);
    nodeInfo.samplingRate = static_cast<AudioSamplingRate>(streamInfo.samplingRate);
    nodeInfo.effectInfo = streamInfo.effectInfo;
    nodeInfo.fadeType = streamInfo.fadeType;
    nodeInfo.sourceType = streamInfo.sourceType;
    nodeInfo.keepRunning = streamInfo.keepRunning;
    nodeInfo.keepActiveOnSilence = streamInfo.keepActiveOnSilence;
}

void TransSinkInfoToNodeInfo(const HpaeSinkInfo &sinkInfo, const std::weak_ptr<INodeCallback> &statusCallback,
    HpaeNodeInfo &nodeInfo)
{
    nodeInfo.channels = sinkInfo.channels;
    nodeInfo.format = sinkInfo.format;
    nodeInfo.frameLen = sinkInfo.frameLen;
    nodeInfo.nodeId = 0;
    nodeInfo.samplingRate = sinkInfo.samplingRate;
    nodeInfo.sceneType = HPAE_SCENE_EFFECT_OUT;
    nodeInfo.deviceNetId = sinkInfo.deviceNetId;
    nodeInfo.deviceClass = sinkInfo.deviceClass;
    nodeInfo.macAddress = sinkInfo.macAddress;
    nodeInfo.deviceName = sinkInfo.deviceName;
    nodeInfo.busAddress = sinkInfo.busAddress;
    nodeInfo.statusCallback = statusCallback;
}

size_t CalculateFrameLenBySampleRate(const uint32_t sampleRate)
{
    size_t frameLen = static_cast<size_t>(FRAME_LEN_20MS) * sampleRate / MS_PER_SECOND * SOURCE_PERIOD_SIZE;
    AUDIO_DEBUG_LOG("CalculateFrameLenBySampleRate: unified 20ms, sampleRate=%{public}u, frameLen=%{public}zu",
        sampleRate, frameLen);
    return frameLen;
}

size_t CalculateFrameLenBySampleRate(const AudioSamplingRate sampleRate)
{
    return CalculateFrameLenBySampleRate(static_cast<uint32_t>(sampleRate));
}

AudioSamplingRate SnapUpToSupportedSampleRate(AudioSamplingRate sampleRate)
{
    if (sampleRate <= AudioSamplingRate::SAMPLE_RATE_48000) {
        return AudioSamplingRate::SAMPLE_RATE_48000;
    }
    if (sampleRate <= AudioSamplingRate::SAMPLE_RATE_96000) {
        return AudioSamplingRate::SAMPLE_RATE_96000;
    }
    return AudioSamplingRate::SAMPLE_RATE_192000;
}

RendererState ConvertHpaeToRendererState(HpaeSessionState state)
{
    auto it = g_hapeToRendererStateMap.find(state);
    if (it != g_hapeToRendererStateMap.end()) {
        return it->second;
    }
    return RENDERER_INVALID;
}

CapturerState ConvertHpaeToCapturerState(HpaeSessionState state)
{
    auto it = g_hapeToCapturerStateMap.find(state);
    if (it != g_hapeToCapturerStateMap.end()) {
        return it->second;
    }
    return CAPTURER_INVALID;
}
}  // namespace HPAE
}  // namespace AudioStandard
}  // namespace OHOS
