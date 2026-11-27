/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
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
#define LOG_TAG "TaiheParamUtils"
#endif

#include "taihe_param_utils.h"
#include "audio_stream_info.h"
#include "audio_log.h"
#include "taihe_audio_enum.h"
#include <unistd.h>
#include <fcntl.h>

namespace ANI::Audio {

const int64_t MAX_HRTF_LENGTH = 10 * 1024 * 1024; // 10MB

const std::vector<OHOS::AudioStandard::DeviceRole> DEVICE_ROLE_SET = {
    OHOS::AudioStandard::DEVICE_ROLE_NONE,
    OHOS::AudioStandard::INPUT_DEVICE,
    OHOS::AudioStandard::OUTPUT_DEVICE
};

const std::vector<OHOS::AudioStandard::DeviceType> DEVICE_TYPE_SET = {
    OHOS::AudioStandard::DEVICE_TYPE_NONE,
    OHOS::AudioStandard::DEVICE_TYPE_INVALID,
    OHOS::AudioStandard::DEVICE_TYPE_EARPIECE,
    OHOS::AudioStandard::DEVICE_TYPE_SPEAKER,
    OHOS::AudioStandard::DEVICE_TYPE_WIRED_HEADSET,
    OHOS::AudioStandard::DEVICE_TYPE_WIRED_HEADPHONES,
    OHOS::AudioStandard::DEVICE_TYPE_BLUETOOTH_SCO,
    OHOS::AudioStandard::DEVICE_TYPE_BLUETOOTH_A2DP,
    OHOS::AudioStandard::DeviceType::DEVICE_TYPE_BT_SPP,
    OHOS::AudioStandard::DeviceType::DEVICE_TYPE_NEARLINK_PORT,
    OHOS::AudioStandard::DEVICE_TYPE_MIC,
    OHOS::AudioStandard::DEVICE_TYPE_WAKEUP,
    OHOS::AudioStandard::DEVICE_TYPE_USB_HEADSET,
    OHOS::AudioStandard::DEVICE_TYPE_DP,
    OHOS::AudioStandard::DEVICE_TYPE_REMOTE_CAST,
    OHOS::AudioStandard::DEVICE_TYPE_USB_DEVICE,
    OHOS::AudioStandard::DEVICE_TYPE_REMOTE_DAUDIO,
    OHOS::AudioStandard::DEVICE_TYPE_USB_ARM_HEADSET,
    OHOS::AudioStandard::DEVICE_TYPE_FILE_SINK,
    OHOS::AudioStandard::DEVICE_TYPE_FILE_SOURCE,
    OHOS::AudioStandard::DEVICE_TYPE_EXTERN_CABLE,
    OHOS::AudioStandard::DEVICE_TYPE_HDMI,
    OHOS::AudioStandard::DEVICE_TYPE_ACCESSORY,
    OHOS::AudioStandard::DEVICE_TYPE_NEARLINK,
    OHOS::AudioStandard::DEVICE_TYPE_HEARING_AID,
    OHOS::AudioStandard::DEVICE_TYPE_DEFAULT
};

constexpr uint32_t PLAYBACK_CAPTURE_MODE_DEFAULT = 0x0;
constexpr uint32_t PLAYBACK_CAPTURE_MODE_MEDIA = 0x1;
constexpr uint32_t PLAYBACK_CAPTURE_MODE_ONLY_VOIP = 0x4000;
constexpr uint32_t PLAYBACK_CAPTURE_MODE_EXCLUDING_SELF = 0x8000;

bool IsValidPlaybackCaptureMode(uint32_t mode)
{
    return mode == PLAYBACK_CAPTURE_MODE_DEFAULT || mode == PLAYBACK_CAPTURE_MODE_MEDIA ||
        mode == PLAYBACK_CAPTURE_MODE_EXCLUDING_SELF || mode == PLAYBACK_CAPTURE_MODE_ONLY_VOIP ||
        mode == (PLAYBACK_CAPTURE_MODE_EXCLUDING_SELF | PLAYBACK_CAPTURE_MODE_MEDIA);
}

void InitPlaybackCaptureConfig(OHOS::AudioStandard::AudioPlaybackCaptureConfig &config, uint32_t mode)
{
    config = OHOS::AudioStandard::AudioPlaybackCaptureConfig();
    auto &filterOptions = config.filterOptions;
    filterOptions.usageFilterMode = OHOS::AudioStandard::FilterMode::INCLUDE;
    filterOptions.pidFilterMode = OHOS::AudioStandard::FilterMode::INCLUDE;

    if (mode == PLAYBACK_CAPTURE_MODE_ONLY_VOIP) {
        filterOptions.usages.push_back(OHOS::AudioStandard::STREAM_USAGE_VOICE_COMMUNICATION);
        filterOptions.usages.push_back(OHOS::AudioStandard::STREAM_USAGE_VIDEO_COMMUNICATION);
        return;
    }
    filterOptions.usages.push_back(OHOS::AudioStandard::STREAM_USAGE_UNKNOWN);
    filterOptions.usages.push_back(OHOS::AudioStandard::STREAM_USAGE_MEDIA);
    filterOptions.usages.push_back(OHOS::AudioStandard::STREAM_USAGE_MUSIC);
    filterOptions.usages.push_back(OHOS::AudioStandard::STREAM_USAGE_MOVIE);
    filterOptions.usages.push_back(OHOS::AudioStandard::STREAM_USAGE_GAME);
    filterOptions.usages.push_back(OHOS::AudioStandard::STREAM_USAGE_AUDIOBOOK);
    if ((mode & PLAYBACK_CAPTURE_MODE_MEDIA) == 0) {
        filterOptions.usages.push_back(OHOS::AudioStandard::STREAM_USAGE_NAVIGATION);
        filterOptions.usages.push_back(OHOS::AudioStandard::STREAM_USAGE_ALARM);
        filterOptions.usages.push_back(OHOS::AudioStandard::STREAM_USAGE_NOTIFICATION);
        filterOptions.usages.push_back(OHOS::AudioStandard::STREAM_USAGE_VOICE_ASSISTANT);
    }

    if ((mode & PLAYBACK_CAPTURE_MODE_EXCLUDING_SELF) != 0) {
        filterOptions.pids.push_back(getpid());
        filterOptions.pidFilterMode = OHOS::AudioStandard::FilterMode::EXCLUDE;
    }
}
const std::unordered_map<OHOS::AudioStandard::AudioSamplingRate, AudioSamplingRate> gNativeToAniAudioSamplingRate = {
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_8000, AudioSamplingRate::key_t::SAMPLE_RATE_8000},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_11025, AudioSamplingRate::key_t::SAMPLE_RATE_11025},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_12000, AudioSamplingRate::key_t::SAMPLE_RATE_12000},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_16000, AudioSamplingRate::key_t::SAMPLE_RATE_16000},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_22050, AudioSamplingRate::key_t::SAMPLE_RATE_22050},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_24000, AudioSamplingRate::key_t::SAMPLE_RATE_24000},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_32000, AudioSamplingRate::key_t::SAMPLE_RATE_32000},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_44100, AudioSamplingRate::key_t::SAMPLE_RATE_44100},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_48000, AudioSamplingRate::key_t::SAMPLE_RATE_48000},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_64000, AudioSamplingRate::key_t::SAMPLE_RATE_64000},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_88200, AudioSamplingRate::key_t::SAMPLE_RATE_88200},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_96000, AudioSamplingRate::key_t::SAMPLE_RATE_96000},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_176400, AudioSamplingRate::key_t::SAMPLE_RATE_176400},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_192000, AudioSamplingRate::key_t::SAMPLE_RATE_192000},
    {OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_384000, AudioSamplingRate::key_t::SAMPLE_RATE_384000},
};

const std::unordered_map<OHOS::AudioStandard::AudioChannel, AudioChannel> gNativeToAniAudioChannel = {
    {OHOS::AudioStandard::AudioChannel::MONO, AudioChannel::key_t::CHANNEL_1},
    {OHOS::AudioStandard::AudioChannel::STEREO, AudioChannel::key_t::CHANNEL_2},
    {OHOS::AudioStandard::AudioChannel::CHANNEL_3, AudioChannel::key_t::CHANNEL_3},
    {OHOS::AudioStandard::AudioChannel::CHANNEL_4, AudioChannel::key_t::CHANNEL_4},
    {OHOS::AudioStandard::AudioChannel::CHANNEL_5, AudioChannel::key_t::CHANNEL_5},
    {OHOS::AudioStandard::AudioChannel::CHANNEL_6, AudioChannel::key_t::CHANNEL_6},
};

const std::unordered_map<OHOS::AudioStandard::AudioSampleFormat, AudioSampleFormat> gNativeToAniAudioSampleFormat = {
    {OHOS::AudioStandard::AudioSampleFormat::SAMPLE_U8, AudioSampleFormat::key_t::SAMPLE_FORMAT_U8},
    {OHOS::AudioStandard::AudioSampleFormat::SAMPLE_S16LE, AudioSampleFormat::key_t::SAMPLE_FORMAT_S16LE},
    {OHOS::AudioStandard::AudioSampleFormat::SAMPLE_S24LE, AudioSampleFormat::key_t::SAMPLE_FORMAT_S24LE},
    {OHOS::AudioStandard::AudioSampleFormat::SAMPLE_S32LE, AudioSampleFormat::key_t::SAMPLE_FORMAT_S32LE},
    {OHOS::AudioStandard::AudioSampleFormat::SAMPLE_F32LE, AudioSampleFormat::key_t::SAMPLE_FORMAT_F32LE},
};

int32_t TaiheParamUtils::GetRendererInfo(OHOS::AudioStandard::AudioRendererInfo &rendererInfo,
    AudioRendererInfo const &in)
{
    int32_t intValue = in.usage.get_value();
    if (TaiheAudioEnum::IsLegalInputArgumentStreamUsage(intValue)) {
        rendererInfo.streamUsage = static_cast<OHOS::AudioStandard::StreamUsage>(intValue);
    } else {
        rendererInfo.streamUsage = OHOS::AudioStandard::StreamUsage::STREAM_USAGE_INVALID;
    }

    rendererInfo.rendererFlags = in.rendererFlags;

    if (in.volumeMode.has_value()) {
        intValue = in.volumeMode.value().get_value();
        AUDIO_INFO_LOG("volume mode = %{public}d", intValue);
        if (TaiheAudioEnum::IsLegalInputArgumentVolumeMode(intValue)) {
            rendererInfo.volumeMode = static_cast<OHOS::AudioStandard::AudioVolumeMode>(intValue);
        } else {
            AUDIO_INFO_LOG("AudioVolumeMode is invalid parameter");
            return AUDIO_INVALID_PARAM;
        }
    }
    return AUDIO_OK;
}

static int32_t GetCapturerStreamInfo(OHOS::AudioStandard::AudioStreamInfo &audioStreamInfo,
    AudioStreamInfo const &streamInfo)
{
    int32_t intValue = TaiheParamUtils::GetIntValueFromSamplingRateUnion(streamInfo.samplingRate);
    if (!TaiheParamUtils::IsValidAudioSamplingRate(intValue)) {
        AUDIO_ERR_LOG("invaild samplingRate");
        return AUDIO_ERR;
    }
    audioStreamInfo.samplingRate = static_cast<OHOS::AudioStandard::AudioSamplingRate>(intValue);
    audioStreamInfo.channels =
        static_cast<OHOS::AudioStandard::AudioChannel>(streamInfo.channels.get_value());
    audioStreamInfo.format =
        static_cast<OHOS::AudioStandard::AudioSampleFormat>(streamInfo.sampleFormat.get_value());
    audioStreamInfo.encoding =
        static_cast<OHOS::AudioStandard::AudioEncodingType>(streamInfo.encodingType.get_value());
    if (streamInfo.channelLayout.has_value()) {
        audioStreamInfo.channelLayout =
            static_cast<OHOS::AudioStandard::AudioChannelLayout>(streamInfo.channelLayout.value().get_value());
    }
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetStreamInfo(OHOS::AudioStandard::AudioStreamInfo &audioStreamInfo,
    AudioCapturerOptions const &options)
{
    return GetCapturerStreamInfo(audioStreamInfo, options.streamInfo);
}

int32_t TaiheParamUtils::GetStreamInfo(OHOS::AudioStandard::AudioStreamInfo &audioStreamInfo,
    AudioCapturerMicInOptions const &options)
{
    CHECK_AND_RETURN_RET_LOG(options.streamInfo.has_value(), AUDIO_ERR, "streamInfo is empty");
    return GetCapturerStreamInfo(audioStreamInfo, options.streamInfo.value());
}

int32_t TaiheParamUtils::GetStreamInfo(OHOS::AudioStandard::AudioStreamInfo &audioStreamInfo,
    AudioRendererOptions const &options)
{
    int32_t intValue = GetIntValueFromSamplingRateUnion(options.streamInfo.samplingRate);
    if (IsValidAudioSamplingRate(intValue)) {
        audioStreamInfo.samplingRate = static_cast<OHOS::AudioStandard::AudioSamplingRate>(intValue);
    } else if (IsRendererCustomSampleRateValid(intValue)) {
        // When using custom sample rate, set samplingRate to a valid enum value as placeholder.
        // The actual rate is stored in customSampleRate field.
        audioStreamInfo.samplingRate = OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_8000;
        audioStreamInfo.customSampleRate = static_cast<uint32_t>(intValue);
    } else {
        AUDIO_ERR_LOG("invaild samplingRate");
        return AUDIO_ERR;
    }
    audioStreamInfo.channels =
        static_cast<OHOS::AudioStandard::AudioChannel>(options.streamInfo.channels.get_value());
    audioStreamInfo.format =
        static_cast<OHOS::AudioStandard::AudioSampleFormat>(options.streamInfo.sampleFormat.get_value());
    audioStreamInfo.encoding =
        static_cast<OHOS::AudioStandard::AudioEncodingType>(options.streamInfo.encodingType.get_value());
    if (options.streamInfo.channelLayout.has_value()) {
        audioStreamInfo.channelLayout =
            static_cast<OHOS::AudioStandard::AudioChannelLayout>(options.streamInfo.channelLayout.value().get_value());
    }
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetMicInStreamInfo(OHOS::AudioStandard::AudioStreamInfo &audioStreamInfo,
    AudioStreamInfo const &in)
{
    int32_t intValue = GetIntValueFromSamplingRateUnion(in.samplingRate);
    if (!IsValidAudioSamplingRate(intValue)) {
        AUDIO_ERR_LOG("invaild micIn samplingRate");
        return AUDIO_ERR;
    }
    audioStreamInfo.samplingRate = static_cast<OHOS::AudioStandard::AudioSamplingRate>(intValue);
    audioStreamInfo.channels =
        static_cast<OHOS::AudioStandard::AudioChannel>(in.channels.get_value());
    audioStreamInfo.format =
        static_cast<OHOS::AudioStandard::AudioSampleFormat>(in.sampleFormat.get_value());
    audioStreamInfo.encoding =
        static_cast<OHOS::AudioStandard::AudioEncodingType>(in.encodingType.get_value());
    if (in.channelLayout.has_value()) {
        audioStreamInfo.channelLayout =
            static_cast<OHOS::AudioStandard::AudioChannelLayout>(in.channelLayout.value().get_value());
    }
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetEcStreamInfo(OHOS::AudioStandard::AudioStreamInfo &audioStreamInfo,
    AudioStreamInfo const &in)
{
    return GetMicInStreamInfo(audioStreamInfo, in);
}

int32_t TaiheParamUtils::GetCapturerInfo(OHOS::AudioStandard::AudioCapturerInfo &audioCapturerInfo,
    AudioCapturerInfo const &in)
{
    int32_t intValue = in.source.get_value();
    CHECK_AND_RETURN_RET_LOG(TaiheAudioEnum::IsLegalCapturerType(intValue),
        AUDIO_ERR, "Invailed captureType");
    audioCapturerInfo.sourceType = static_cast<OHOS::AudioStandard::SourceType>(intValue);
    audioCapturerInfo.capturerFlags = in.capturerFlags;
    return AUDIO_OK;
}

template<typename CapturerOptions>
static int32_t GetPreferredInputDeviceImpl(OHOS::AudioStandard::AudioCapturerOptions *opts,
    CapturerOptions const &options)
{
    CHECK_AND_RETURN_RET_LOG(opts != nullptr, AUDIO_ERR, "opts is nullptr");
    CHECK_AND_RETURN_RET(options.preferredInputDevice.has_value(), AUDIO_OK);
    auto device = std::make_shared<OHOS::AudioStandard::AudioDeviceDescriptor>();
    CHECK_AND_RETURN_RET_LOG(device != nullptr, AUDIO_ERR, "No memory");

    bool argTransFlag = false;
    int32_t status = TaiheParamUtils::GetAudioDeviceDescriptor(
        device, argTransFlag, options.preferredInputDevice.value());
    CHECK_AND_RETURN_RET(status == AUDIO_OK, status);
    CHECK_AND_RETURN_RET_LOG(argTransFlag, AUDIO_INVALID_PARAM, "PreferInputDevice argTransFlag is false");

    opts->preferredInputDevice = *device;
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetPreferredInputDevice(OHOS::AudioStandard::AudioCapturerOptions *opts,
    AudioCapturerOptions const &options)
{
    return GetPreferredInputDeviceImpl(opts, options);
}

int32_t TaiheParamUtils::GetPreferredInputDevice(OHOS::AudioStandard::AudioCapturerOptions *opts,
    AudioCapturerMicInOptions const &options)
{
    return GetPreferredInputDeviceImpl(opts, options);
}

static int32_t GetPlaybackCaptureMode(OHOS::AudioStandard::AudioCapturerOptions *opts,
    AudioCapturerOptions const &options)
{
    CHECK_AND_RETURN_RET_LOG(opts != nullptr, AUDIO_ERR, "opts is nullptr");
    CHECK_AND_RETURN_RET(options.playbackCaptureMode.has_value(), AUDIO_OK);

    int32_t mode = options.playbackCaptureMode.value().get_value();
    CHECK_AND_RETURN_RET_LOG(mode >= 0 && IsValidPlaybackCaptureMode(static_cast<uint32_t>(mode)),
        AUDIO_INVALID_PARAM, "Invalid playbackCaptureMode");

    opts->capturerInfo.sourceType = OHOS::AudioStandard::SOURCE_TYPE_PLAYBACK_CAPTURE;
    InitPlaybackCaptureConfig(opts->playbackCaptureConfig, static_cast<uint32_t>(mode));
    opts->staticPlaybackCaptureConfig.isModernInnerCapturer = true;
    opts->staticPlaybackCaptureConfig.playbackCaptureMode = mode;
    CHECK_AND_RETURN_RET(options.playbackCaptureUid.has_value(), AUDIO_OK);
    opts->playbackCaptureConfig.filterOptions.playbackCaptureUid = options.playbackCaptureUid.value();
    return AUDIO_OK;
}

template<typename CapturerOptions>
static int32_t GetCapturerSubStreamOptions(OHOS::AudioStandard::AudioCapturerOptions *opts,
    CapturerOptions const &options)
{
    CHECK_AND_RETURN_RET_LOG(opts != nullptr, AUDIO_ERR, "opts is nullptr");
    int32_t status = AUDIO_OK;
    if (options.processedStreamInfo.has_value()) {
        status = TaiheParamUtils::GetMicInStreamInfo(opts->streamInfo, options.processedStreamInfo.value());
        CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "Parse ProcessedStreamInfo failed");
    }

    if (options.micInStreamInfo.has_value()) {
        OHOS::AudioStandard::AudioStreamInfo *targetMicInStreamInfo = &(opts->micInStreamInfo);
        if (opts->capturerInfo.sourceType == OHOS::AudioStandard::SOURCE_TYPE_UNPROCESSED_VOICE_ASSISTANT) {
            targetMicInStreamInfo = &(opts->streamInfo);
            AUDIO_INFO_LOG("ParseCapturerOptions, sourceType is UNPROCESSED_VOICE_ASSISTANT, "
                "micInStreamInfo is mapped to streamInfo");
        }
        status = TaiheParamUtils::GetMicInStreamInfo(*targetMicInStreamInfo, options.micInStreamInfo.value());
        CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "Parse MicInStreamInfo failed");
    }

    if (options.ecStreamInfo.has_value()) {
        status = TaiheParamUtils::GetEcStreamInfo(opts->ecStreamInfo, options.ecStreamInfo.value());
        CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "Parse EcStreamInfo failed");
    }

    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetCapturerOptions(OHOS::AudioStandard::AudioCapturerOptions *opts,
    AudioCapturerOptions const &options)
{
    CHECK_AND_RETURN_RET_LOG(opts != nullptr, AUDIO_ERR, "opts is nullptr");
    int32_t status = AUDIO_OK;
    status = GetStreamInfo(opts->streamInfo, options);
    CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "ParseStreamInfo failed");

    status = GetCapturerInfo(opts->capturerInfo, options.capturerInfo);
    CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "ParseCapturerInfo failed");
    
    status = GetPreferredInputDevice(opts, options);
    CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "Parse PreferredInputDevice failed");

    status = GetCapturerSubStreamOptions(opts, options);
    CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "Parse CapturerSubStreamOptions failed");

    status = GetPlaybackCaptureMode(opts, options);
    CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "ParsePlaybackCaptureMode failed");

    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetCapturerMicInConfig(OHOS::AudioStandard::AudioCapturerOptions *opts,
    AudioCapturerMicInOptions const &options)
{
    CHECK_AND_RETURN_RET_LOG(opts != nullptr, AUDIO_ERR, "opts is nullptr");
    int32_t status = AUDIO_OK;
    if (options.streamInfo.has_value()) {
        status = GetStreamInfo(opts->streamInfo, options);
        CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "ParseStreamInfo failed");
    }

    status = GetCapturerInfo(opts->capturerInfo, options.capturerInfo);
    CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "ParseCapturerInfo failed");

    status = GetPreferredInputDevice(opts, options);
    CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "Parse PreferredInputDevice failed");

    status = GetCapturerSubStreamOptions(opts, options);
    CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "Parse CapturerSubStreamOptions failed");

    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetRendererOptions(OHOS::AudioStandard::AudioRendererOptions *opts,
    AudioRendererOptions const &options)
{
    CHECK_AND_RETURN_RET_LOG(opts != nullptr, AUDIO_ERR, "opts is nullptr");
    int32_t status = AUDIO_OK;
    status = GetRendererInfo(opts->rendererInfo, options.rendererInfo);
    CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "Parse RendererInfo failed");

    status = GetStreamInfo(opts->streamInfo, options);
    CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "Parse StreamInfo failed");

    if (options.privacyType.has_value()) {
        opts->privacyType = static_cast<OHOS::AudioStandard::AudioPrivacyType>(options.privacyType.value().get_value());
    }

    if (options.originalAppIdInfo.has_value()) {
        status = GetAppInfo(opts->appInfo, options.originalAppIdInfo.value());
        CHECK_AND_RETURN_RET_LOG(status == AUDIO_OK, status, "Parse AppIdInfo failed");
    }

    if (options.offloadAllowed.has_value()) {
        opts->rendererInfo.isOffloadAllowed = options.offloadAllowed.value();
    }

    if (options.keepActiveOnSilence.has_value()) {
        opts->rendererInfo.keepActiveOnSilence = options.keepActiveOnSilence.value();
    }
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetAppInfo(OHOS::AudioStandard::AppInfo &appInfo, AppIdInfo const &options)
{
    appInfo.appUid = options.appUid;
    appInfo.appPid = options.appPid;

    CHECK_AND_RETURN_RET_LOG(options.appTokenId >= 0, AUDIO_INVALID_PARAM, "appTokenId is invalid negative value");
    appInfo.appTokenId = static_cast<uint32_t>(options.appTokenId);

    CHECK_AND_RETURN_RET_LOG(options.appFullTokenId >= 0, AUDIO_INVALID_PARAM,
        "appFullTokenId is invalid negative value");
    appInfo.appFullTokenId = static_cast<uint64_t>(options.appFullTokenId);

    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetSpatialDeviceState(OHOS::AudioStandard::AudioSpatialDeviceState *spatialDeviceState,
    AudioSpatialDeviceState in)
{
    CHECK_AND_RETURN_RET_LOG(spatialDeviceState != nullptr, AUDIO_ERR, "spatialDeviceState is nullptr");
    spatialDeviceState->address = std::string(in.address);
    spatialDeviceState->isSpatializationSupported = in.isSpatializationSupported;
    spatialDeviceState->isHeadTrackingSupported = in.isHeadTrackingSupported;
    int32_t intValue = in.spatialDeviceType.get_value();
    if (!((intValue >= OHOS::AudioStandard::AudioSpatialDeviceType::EARPHONE_TYPE_NONE) &&
        (intValue <= OHOS::AudioStandard::AudioSpatialDeviceType::EARPHONE_TYPE_OTHERS))) {
        AUDIO_ERR_LOG("Get spatialDeviceType failed");
        return AUDIO_INVALID_PARAM;
    }
    spatialDeviceState->spatialDeviceType = static_cast<OHOS::AudioStandard::AudioSpatialDeviceType>(intValue);
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetAudioHRTFDescriptor(int32_t *fd, int64_t *length,
    AudioHRTFAnonymousDescriptor hrtfDescriptor)
{
    if (fd == nullptr || length == nullptr) {
        AUDIO_ERR_LOG("GetAudioHRTFDescriptor: fd or length is nullptr");
        return AUDIO_ERR;
    }
    if (hrtfDescriptor.fd < 0) {
        AUDIO_ERR_LOG("GetAudioHRTFDescriptor: fd is invalid");
        return AUDIO_ERR;
    }
    if (fcntl(hrtfDescriptor.fd, F_GETFL) == -1) {
        AUDIO_ERR_LOG("GetAudioHRTFDescriptor: fd is invalid or not accessible, errno=%{public}d", errno);
        return AUDIO_ERR;
    }
    if (hrtfDescriptor.length <= 0 || hrtfDescriptor.length > MAX_HRTF_LENGTH) {
        AUDIO_ERR_LOG("GetAudioHRTFDescriptor: length is invalid");
        return AUDIO_ERR;
    }
    *fd = hrtfDescriptor.fd;
    *length = hrtfDescriptor.length;
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetAudioDeviceDescriptor(
    std::shared_ptr<OHOS::AudioStandard::AudioDeviceDescriptor> &selectedAudioDevice,
    bool &argTransFlag, AudioDeviceDescriptor in)
{
    CHECK_AND_RETURN_RET_LOG(selectedAudioDevice != nullptr, AUDIO_INVALID_PARAM, "selectedAudioDevice is null");
    argTransFlag = true;
    int32_t intValue = in.deviceRole.get_value();
    if (std::find(DEVICE_ROLE_SET.begin(), DEVICE_ROLE_SET.end(), intValue) == DEVICE_ROLE_SET.end()) {
        argTransFlag = false;
        return AUDIO_INVALID_PARAM;
    }
    selectedAudioDevice->deviceRole_ = static_cast<OHOS::AudioStandard::DeviceRole>(intValue);

    intValue = in.deviceType.get_value();
    if (std::find(DEVICE_TYPE_SET.begin(), DEVICE_TYPE_SET.end(), intValue) == DEVICE_TYPE_SET.end()) {
        argTransFlag = false;
        return AUDIO_INVALID_PARAM;
    }
    selectedAudioDevice->deviceType_ = static_cast<OHOS::AudioStandard::DeviceType>(intValue);

    selectedAudioDevice->networkId_ = std::string(in.networkId);

    if (in.dmDeviceType.has_value()) {
        selectedAudioDevice->dmDeviceType_ = static_cast<uint16_t>(in.dmDeviceType.value());
    }

    selectedAudioDevice->displayName_ = std::string(in.displayName);

    selectedAudioDevice->interruptGroupId_ = in.interruptGroupId;

    selectedAudioDevice->volumeGroupId_ = in.volumeGroupId;

    selectedAudioDevice->macAddress_ = std::string(in.address);

    selectedAudioDevice->deviceId_ = in.id;
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetAudioDeviceDescriptorVector(
    std::vector<std::shared_ptr<OHOS::AudioStandard::AudioDeviceDescriptor>> &deviceDescriptorsVector,
    bool &argTransFlag, array_view<AudioDeviceDescriptor> in)
{
    if (in.size() == 0) {
        deviceDescriptorsVector = {};
        AUDIO_INFO_LOG("Error: AudioDeviceDescriptor vector is NULL!");
    }

    for (AudioDeviceDescriptor &element : in) {
        std::shared_ptr<OHOS::AudioStandard::AudioDeviceDescriptor> selectedAudioDevice =
            std::make_shared<OHOS::AudioStandard::AudioDeviceDescriptor>();
        int32_t ret = GetAudioDeviceDescriptor(selectedAudioDevice, argTransFlag, element);
        if (ret != AUDIO_OK) {
            AUDIO_ERR_LOG("GetAudioDeviceDescriptor failed");
        }
        if (!argTransFlag) {
            return AUDIO_OK;
        }
        deviceDescriptorsVector.emplace_back(selectedAudioDevice);
    }
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetAudioDeviceTypeVector(
    std::vector<OHOS::AudioStandard::DeviceType> &deviceTypeVector, array_view<DeviceType> in)
{
    if (in.empty()) {
        deviceTypeVector = {};
        AUDIO_ERR_LOG("DeviceTypeVector vector is empty!");
        return AUDIO_INVALID_PARAM;
    }

    for (DeviceType &element : in) {
        int32_t intValue = element.get_value();
        if (std::find(DEVICE_TYPE_SET.begin(), DEVICE_TYPE_SET.end(), intValue) == DEVICE_TYPE_SET.end()) {
            AUDIO_INFO_LOG("Undefined device type: %{public}d", intValue);
            return AUDIO_INVALID_PARAM;
        }
        deviceTypeVector.emplace_back(static_cast<OHOS::AudioStandard::DeviceType>(intValue));
    }
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetAudioCapturerInfo(OHOS::AudioStandard::AudioCapturerInfo &capturerInfo,
    AudioCapturerInfo const &in)
{
    int32_t intValue = in.source.get_value();
    if (TaiheAudioEnum::IsValidSourceType(intValue)) {
        capturerInfo.sourceType = static_cast<OHOS::AudioStandard::SourceType>(intValue);
    } else {
        capturerInfo.sourceType = OHOS::AudioStandard::SourceType::SOURCE_TYPE_INVALID;
    }

    capturerInfo.capturerFlags = in.capturerFlags;
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetAudioCapturerFilter(OHOS::sptr<OHOS::AudioStandard::AudioCapturerFilter>
    &audioCapturerFilter, AudioCapturerFilter const &in)
{
    audioCapturerFilter = new(std::nothrow) OHOS::AudioStandard::AudioCapturerFilter();
    CHECK_AND_RETURN_RET_LOG(audioCapturerFilter != nullptr, AUDIO_INVALID_PARAM, "audioCapturerFilter is null");
    if (in.uid.has_value()) {
        audioCapturerFilter->uid = in.uid.value();
    }
    if (in.capturerInfo.has_value()) {
        int32_t ret = GetCapturerInfo(audioCapturerFilter->capturerInfo, in.capturerInfo.value());
        if (ret != AUDIO_OK) {
            AUDIO_ERR_LOG("GetCapturerInfo failed");
        }
    }
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetAudioRendererFilter(
    OHOS::sptr<OHOS::AudioStandard::AudioRendererFilter> &audioRendererFilter,
    bool &argTransFlag, AudioRendererFilter const &in)
{
    argTransFlag = true;
    audioRendererFilter = new(std::nothrow) OHOS::AudioStandard::AudioRendererFilter();
    CHECK_AND_RETURN_RET_LOG(audioRendererFilter != nullptr, AUDIO_INVALID_PARAM, "audioRendererFilter is null");
    if (in.uid.has_value()) {
        audioRendererFilter->uid = in.uid.value();
    }

    if (in.rendererInfo.has_value()) {
        int32_t ret = GetRendererInfo(audioRendererFilter->rendererInfo, in.rendererInfo.value());
        if (ret != AUDIO_OK) {
            AUDIO_ERR_LOG("GetCapturerInfo failed");
        }
    }

    if (in.rendererId.has_value()) {
        audioRendererFilter->streamId = in.rendererId.value();
    }

    if (in.blockFirstOverrode.has_value()) {
        audioRendererFilter->blockFirstOverrode = in.blockFirstOverrode.value();
    }

    if (in.isSplitCastMode.has_value()) {
        audioRendererFilter->isSplitCastMode = in.isSplitCastMode.value();
    }
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetAudioSessionStrategy(OHOS::AudioStandard::AudioSessionStrategy &audioSessionStrategy,
    AudioSessionStrategy const &in)
{
    int32_t intValue = in.concurrencyMode.get_value();
    audioSessionStrategy.concurrencyMode = static_cast<OHOS::AudioStandard::AudioConcurrencyMode>(intValue);
    return AUDIO_OK;
}

int32_t TaiheParamUtils::UniqueEffectPropertyData(OHOS::AudioStandard::AudioEffectPropertyArray &propertyArray)
{
    CHECK_AND_RETURN_RET_LOG(!propertyArray.property.empty(), 0, "propertyArray.property is empty");
    int32_t propSize = static_cast<int32_t>(propertyArray.property.size());
    std::set<std::string> classSet;
    for (int32_t i = 0; i < propSize; i++) {
        if (propertyArray.property[i].category != "" && propertyArray.property[i].name != "") {
            classSet.insert(propertyArray.property[i].name);
        }
    }
    return static_cast<int32_t>(classSet.size());
}

int32_t TaiheParamUtils::GetEffectPropertyArray(OHOS::AudioStandard::AudioEffectPropertyArray &propertyArray,
    array_view<AudioEffectProperty> in)
{
    OHOS::AudioStandard::AudioEffectPropertyArray effectArray;
    OHOS::AudioStandard::AudioEffectPropertyArray enhanceArray;
    for (const auto &inProperty : in) {
        OHOS::AudioStandard::AudioEffectProperty prop = {
            .name = std::string(inProperty.name),
            .category = std::string(inProperty.category),
            .flag = static_cast<OHOS::AudioStandard::EffectFlag>(inProperty.flag.get_value()),
        };
        propertyArray.property.emplace_back(prop);
        if (prop.flag == OHOS::AudioStandard::EffectFlag::RENDER_EFFECT_FLAG) {
            effectArray.property.push_back(prop);
        } else if (prop.flag == OHOS::AudioStandard::EffectFlag::CAPTURE_EFFECT_FLAG) {
            enhanceArray.property.push_back(prop);
        }
    }

    int32_t effectSize = UniqueEffectPropertyData(effectArray);
    CHECK_AND_RETURN_RET_LOG(effectSize == static_cast<int32_t>(effectArray.property.size()),
        AUDIO_INVALID_PARAM, "audio effect property array exist duplicate data");

    int32_t enhanceSize = UniqueEffectPropertyData(enhanceArray);
    CHECK_AND_RETURN_RET_LOG(enhanceSize == static_cast<int32_t>(enhanceArray.property.size()),
        AUDIO_INVALID_PARAM, "audio enhance property array exist duplicate data");

    int32_t size = static_cast<int32_t>(propertyArray.property.size());
    CHECK_AND_RETURN_RET_LOG(size > 0 && size <= OHOS::AudioStandard::AUDIO_EFFECT_COUNT_UPPER_LIMIT,
        AUDIO_INVALID_PARAM, "Audio enhance property array size invalid");
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetExtraParametersSubKV(std::vector<std::pair<std::string, std::string>> &subKV,
    map_view<string, string> in)
{
    for (const auto &[key, value] : in) {
        std::pair<std::string, std::string> pair;
        pair.first = std::string(key);
        pair.second = std::string(value);
        subKV.push_back(pair);
    }
    return AUDIO_OK;
}

int32_t TaiheParamUtils::GetIntValueFromSamplingRateUnion(AudioSamplingRateOrInt const &samplingRate)
{
    switch (samplingRate.get_tag()) {
        case AudioSamplingRateOrInt::tag_t::type_enum:
            return samplingRate.get_type_enum_ptr()->get_value();
        case AudioSamplingRateOrInt::tag_t::type_int:
            return *samplingRate.get_type_int_ptr();
        default:
            AUDIO_ERR_LOG("GetIntValueFromSamplingRateUnion unknown tag");
            return 0;
    }
}

bool TaiheParamUtils::IsRendererCustomSampleRateValid(int32_t sampleRate)
{
    return ((sampleRate >= OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_8000 &&
        sampleRate <= OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_384000 &&
        sampleRate % OHOS::AudioStandard::SAMPLE_RATE_RESOLUTION_10 == 0) ||
        (sampleRate == static_cast<int32_t>(OHOS::AudioStandard::AudioSamplingRate::SAMPLE_RATE_11025)));
}

bool TaiheParamUtils::IsValidAudioSamplingRate(int32_t sampleRate)
{
    for (auto rate : OHOS::AudioStandard::AUDIO_SUPPORTED_SAMPLING_RATES) {
        if (static_cast<int32_t>(rate) == sampleRate) {
            return true;
        }
    }
    return false;
}

AudioSamplingRateOrInt TaiheParamUtils::ToTaiheAudioSamplingRate(
    OHOS::AudioStandard::AudioSamplingRate audioSamplingRate)
{
    auto itr = gNativeToAniAudioSamplingRate.find(audioSamplingRate);
    if (itr == gNativeToAniAudioSamplingRate.end()) {
        AUDIO_ERR_LOG("ToTaiheAudioSamplingRate fail");
        return AudioSamplingRateOrInt::make_type_enum(AudioSamplingRate::key_t::SAMPLE_RATE_8000);
    }
    return AudioSamplingRateOrInt::make_type_enum(itr->second);
}

AudioChannel TaiheParamUtils::ToTaiheAudioChannel(OHOS::AudioStandard::AudioChannel audioChannel)
{
    auto itr = gNativeToAniAudioChannel.find(audioChannel);
    if (itr == gNativeToAniAudioChannel.end()) {
        AUDIO_ERR_LOG("ToTaiheAudioChannel fail");
        return AudioChannel::key_t::CHANNEL_1;
    }
    return itr->second;
}

AudioSampleFormat TaiheParamUtils::ToTaiheAudioSampleFormat(OHOS::AudioStandard::AudioSampleFormat audioSampleFormat)
{
    auto itr = gNativeToAniAudioSampleFormat.find(audioSampleFormat);
    if (itr == gNativeToAniAudioSampleFormat.end()) {
        AUDIO_ERR_LOG("ToTaiheAudioSampleFormat fail");
        return AudioSampleFormat::key_t::SAMPLE_FORMAT_INVALID;
    }
    return itr->second;
}

AudioStreamInfo TaiheParamUtils::ToTaiheAudioStreamInfo(std::shared_ptr<OHOS::AudioStandard::AudioStreamInfo> &src)
{
    AudioSamplingRateOrInt samplingRateUnion = AudioSamplingRateOrInt::make_type_int(0);
    if (src->customSampleRate != 0) {
        samplingRateUnion = AudioSamplingRateOrInt::make_type_int(static_cast<int32_t>(src->customSampleRate));
    } else {
        samplingRateUnion = ToTaiheAudioSamplingRate(src->samplingRate);
    }
    AudioStreamInfo streamInfo = {
        .samplingRate = samplingRateUnion,
        .channels = ToTaiheAudioChannel(src->channels),
        .sampleFormat = ToTaiheAudioSampleFormat(src->format),
        .encodingType = TaiheAudioEnum::ToTaiheAudioEncodingType(src->encoding),
        .channelLayout = taihe::optional<AudioChannelLayout>(std::in_place_t{},
            TaiheAudioEnum::ToTaiheAudioChannelLayout(src->channelLayout)),
    };
    return streamInfo;
}

AudioTimestampInfo TaiheParamUtils::ToTaiheAudioTimestampInfo(OHOS::AudioStandard::Timestamp &src)
{
    static const int64_t secToNano = 1000000000;
    int64_t time = src.time.tv_sec * secToNano + src.time.tv_nsec;
    AudioTimestampInfo audioTimestampInfo = {
        .framePos = static_cast<int64_t>(src.framePosition),
        .timestamp = time,
    };
    return audioTimestampInfo;
}

AudioRendererInfo TaiheParamUtils::ToTaiheRendererInfo(const OHOS::AudioStandard::AudioRendererInfo &rendererInfo)
{
    AudioVolumeMode volumeMode = TaiheAudioEnum::ToTaiheAudioVolumeMode(rendererInfo.volumeMode);
    AudioRendererInfo result = {
        .usage = TaiheAudioEnum::ToTaiheStreamUsage(rendererInfo.streamUsage),
        .rendererFlags = rendererInfo.rendererFlags,
        .volumeMode = taihe::optional<AudioVolumeMode>(std::in_place_t{}, volumeMode),
    };
    return result;
}

AudioRendererChangeInfo TaiheParamUtils::ToTaiheAudioRendererChangeInfo(
    const std::shared_ptr<OHOS::AudioStandard::AudioRendererChangeInfo> &src)
{
    AudioRendererChangeInfo changeInfo = {
        .streamId = src->sessionId,
        .clientUid = src->clientUID,
        .rendererInfo = ToTaiheRendererInfo(src->rendererInfo),
        .rendererState = TaiheAudioEnum::ToTaiheAudioState(src->rendererState),
        .deviceDescriptors = SetValueDeviceInfo(src->outputDeviceInfo),
    };
    return changeInfo;
}

AudioCapturerInfo TaiheParamUtils::ToTaiheCapturerInfo(const OHOS::AudioStandard::AudioCapturerInfo &capturerInfo)
{
    AudioCapturerInfo result = {
        .source = TaiheAudioEnum::ToTaiheSourceType(capturerInfo.sourceType),
        .capturerFlags = capturerInfo.capturerFlags,
    };
    return result;
}

AudioCapturerChangeInfo TaiheParamUtils::ToTaiheAudioCapturerChangeInfo(
    const std::shared_ptr<OHOS::AudioStandard::AudioCapturerChangeInfo> &src)
{
    AudioCapturerChangeInfo changeInfo = {
        .streamId = src->sessionId,
        .clientUid = src->clientUID,
        .capturerInfo = ToTaiheCapturerInfo(src->capturerInfo),
        .capturerState = TaiheAudioEnum::ToTaiheAudioState(src->capturerState),
        .deviceDescriptors = SetValueDeviceInfo(src->inputDeviceInfo),
        .muted = taihe::optional<bool>(std::in_place_t{}, src->muted),
    };
    return changeInfo;
}

VolumeGroupInfo TaiheParamUtils::ToTaiheVolumeGroupInfo(const OHOS::sptr<OHOS::AudioStandard::VolumeGroupInfo>
    &src)
{
    VolumeGroupInfo volumeGroupInfo = {
        .networkId = ToTaiheString(src->networkId_),
        .groupId = src->volumeGroupId_,
        .mappingId = src->mappingId_,
        .groupName = ToTaiheString(src->groupName_),
        .type = TaiheAudioEnum::ToTaiheConnectType(src->connectType_),
    };
    return volumeGroupInfo;
}

string TaiheParamUtils::ToTaiheString(const std::string &src)
{
    return ::taihe::string(src);
}

taihe::array<AudioEffectProperty> TaiheParamUtils::ToTaiheEffectPropertyArray(
    const OHOS::AudioStandard::AudioEffectPropertyArray &propertyArray)
{
    std::vector<AudioEffectProperty> resultVec;
    for (const auto &property : propertyArray.property) {
        AudioEffectProperty result = {
            .name = taihe::string(property.name),
            .category = taihe::string(property.category),
            .flag = TaiheAudioEnum::ToTaiheEffectFlag(property.flag),
        };
        resultVec.emplace_back(result);
    }
    return taihe::array<AudioEffectProperty>(resultVec);
}

AudioSpatialEnabledStateForDevice TaiheParamUtils::ToTaiheAudioSpatialEnabledStateForDevice(
    const OHOS::AudioStandard::AudioSpatialEnabledStateForDevice &audioSpatialEnabledStateForDevice)
{
    AudioSpatialEnabledStateForDevice spatialEnabledStateForDevice = {
        .deviceDescriptor = SetDeviceDescriptor(audioSpatialEnabledStateForDevice.deviceDescriptor),
        .enabled = audioSpatialEnabledStateForDevice.enabled,
    };
    return spatialEnabledStateForDevice;
}

AudioSessionDeactivatedEvent TaiheParamUtils::ToTaiheSessionDeactivatedEvent(
    const OHOS::AudioStandard::AudioSessionDeactiveEvent &audioSessionDeactiveEvent)
{
    AudioSessionDeactivatedEvent sessionDeactiveEvent = {
        .reason = TaiheAudioEnum::ToTaiheSessionDeactiveReason(audioSessionDeactiveEvent.deactiveReason),
    };
    return sessionDeactiveEvent;
}

MicStateChangeEvent TaiheParamUtils::SetValueMicStateChange(
    const OHOS::AudioStandard::MicStateChangeEvent &micStateChangeEvent)
{
    MicStateChangeEvent taihemicStateChangeEvent {
        .mute = micStateChangeEvent.mute,
    };
    return taihemicStateChangeEvent;
}

DeviceBlockStatusInfo TaiheParamUtils::SetValueBlockedDeviceAction(
    const OHOS::AudioStandard::MicrophoneBlockedInfo &microphoneBlockedInfo)
{
    DeviceBlockStatusInfo taiheDeviceBlockStatusInfo {
        .blockStatus = TaiheAudioEnum::ToTaiheDeviceBlockStatus(microphoneBlockedInfo.blockStatus),
        .devices = TaiheParamUtils::SetDeviceDescriptors(microphoneBlockedInfo.devices),
    };

    return taiheDeviceBlockStatusInfo;
}

VolumeEvent TaiheParamUtils::SetValueVolumeEvent(const OHOS::AudioStandard::VolumeEvent &volumeEvent)
{
    OHOS::AudioStandard::AudioStreamType audioVolumeType =
        static_cast<OHOS::AudioStandard::AudioStreamType>(volumeEvent.volumeType);
    VolumeEvent taiheVolumeEvent {
        .volumeType = TaiheAudioEnum::GetJsAudioVolumeType(audioVolumeType),
        .volume = volumeEvent.volume,
        .updateUi = volumeEvent.updateUi,
        .volumeGroupId = volumeEvent.volumeGroupId,
        .networkId = ::taihe::string(volumeEvent.networkId),
        .volumeMode = taihe::optional<AudioVolumeMode>(std::in_place_t{},
            TaiheAudioEnum::GetJsAudioVolumeMode(volumeEvent.volumeMode)),
        .percentage = taihe::optional<int32_t>(std::in_place_t{}, volumeEvent.volumeDegree),
        .appUid = taihe::optional<int32_t>(std::in_place_t{}, volumeEvent.appUid),
    };
    return taiheVolumeEvent;
}

StreamVolumeEvent TaiheParamUtils::SetValueStreamVolumeEvent(const OHOS::AudioStandard::StreamVolumeEvent &volumeEvent)
{
    StreamVolumeEvent taiheStreamVolumeEvent {
        .streamUsage = TaiheAudioEnum::ToTaiheStreamUsage(volumeEvent.streamUsage),
        .volume = volumeEvent.volume,
        .updateUi = volumeEvent.updateUi,
    };
    return taiheStreamVolumeEvent;
}

taihe::array<StreamUsage> TaiheParamUtils::SetValueStreamUsageArray(
    const std::vector<OHOS::AudioStandard::StreamUsage> &streamUsageArray)
{
    std::vector<StreamUsage> result;
    for (const auto &streamUsage : streamUsageArray) {
        result.emplace_back(TaiheAudioEnum::GetJsStreamUsage(streamUsage));
    }
    return taihe::array<StreamUsage>(result);
}

taihe::array<AudioVolumeType> TaiheParamUtils::SetValueAudioVolumeTypeArray(
    const std::vector<OHOS::AudioStandard::AudioVolumeType> &volumeTypeArray)
{
    std::vector<AudioVolumeType> result;
    for (const auto &volumeType : volumeTypeArray) {
        result.emplace_back(TaiheAudioEnum::GetJsAudioVolumeType(volumeType));
    }
    return taihe::array<AudioVolumeType>(result);
}

AudioCapturerChangeInfo TaiheParamUtils::SetAudioCapturerChangeInfoDescriptors(
    const OHOS::AudioStandard::AudioCapturerChangeInfo &changeInfo)
{
    AudioCapturerChangeInfo audioCapturerChangeInfo {
        .streamId = changeInfo.sessionId,
        .clientUid = changeInfo.clientUID,
        .capturerInfo = ToTaiheCapturerInfo(changeInfo.capturerInfo),
        .capturerState = TaiheAudioEnum::ToTaiheAudioState(changeInfo.capturerState),
        .deviceDescriptors = SetValueDeviceInfo(changeInfo.inputDeviceInfo),
        .muted = taihe::optional<bool>(std::in_place_t{}, changeInfo.muted),
    };
    return audioCapturerChangeInfo;
}

taihe::array<AudioStreamInfo> TaiheParamUtils::ToTaiheAudioStreamInfosArray(
    const std::list<OHOS::AudioStandard::AudioStreamInfo> &audioStreamInfos)
{
    std::vector<AudioStreamInfo> result;
    for (const auto &audioStreamInfo : audioStreamInfos) {
        auto audioStreamInfoPtr = std::make_shared<OHOS::AudioStandard::AudioStreamInfo>(audioStreamInfo);
        result.emplace_back(ToTaiheAudioStreamInfo(audioStreamInfoPtr));
    }
    return taihe::array<AudioStreamInfo>(result);
}

AudioDeviceDescriptor TaiheParamUtils::SetDeviceDescriptor(
    const OHOS::AudioStandard::AudioDeviceDescriptor &deviceInfo)
{
    std::vector<int32_t> sampleRatesVec;
    sampleRatesVec.reserve(deviceInfo.GetDeviceStreamInfo().samplingRate.size());
    for (const auto &samplingRate : deviceInfo.GetDeviceStreamInfo().samplingRate) {
        sampleRatesVec.emplace_back(static_cast<int32_t>(samplingRate));
    }
    std::vector<int32_t> channelCountsVec;
    std::set<OHOS::AudioStandard::AudioChannel> channelSet = deviceInfo.GetDeviceStreamInfo().GetChannels();
    channelCountsVec.reserve(channelSet.size());
    for (const auto &channel : channelSet) {
        channelCountsVec.emplace_back(static_cast<int32_t>(channel));
    }
    std::vector<int32_t> channelMasksVec = {deviceInfo.channelMasks_};
    std::vector<int32_t> channelIndexMasksVec = {deviceInfo.channelIndexMasks_};
    std::vector<AudioEncodingType> encodingVec = {
        TaiheAudioEnum::ToTaiheAudioEncodingType(deviceInfo.GetDeviceStreamInfo().encoding)
    };
    taihe::array<AudioEncodingType> encodingArray = taihe::array<AudioEncodingType>(encodingVec);
    taihe::array<AudioStreamInfo> audioStreamInfosArray = ToTaiheAudioStreamInfosArray(deviceInfo.capabilities_);
    AudioDeviceDescriptor taiheDescriptor {
        .deviceRole = TaiheAudioEnum::ToTaiheDeviceRole(deviceInfo.deviceRole_),
        .deviceType = TaiheAudioEnum::ToTaiheDeviceType(deviceInfo.deviceType_),
        .id = deviceInfo.deviceId_,
        .name = taihe::string(deviceInfo.deviceName_),
        .address = taihe::string(deviceInfo.macAddress_),
        .sampleRates = taihe::array<int32_t>(sampleRatesVec),
        .channelCounts = taihe::array<int32_t>(channelCountsVec),
        .channelMasks = taihe::array<int32_t>(channelMasksVec),
        .networkId = taihe::string(deviceInfo.networkId_),
        .interruptGroupId = deviceInfo.interruptGroupId_,
        .volumeGroupId = deviceInfo.volumeGroupId_,
        .displayName = taihe::string(deviceInfo.displayName_),
        .encodingTypes = optional<taihe::array<AudioEncodingType>>(std::in_place_t{}, encodingArray),
        .spatializationSupported = optional<bool>(std::in_place_t{}, deviceInfo.spatializationSupported_),
        .dmDeviceType = optional<int32_t>(std::in_place_t{}, static_cast<int32_t>(deviceInfo.dmDeviceType_)),
        .highQualityRecordingSupported = optional<bool>(std::in_place_t{}, deviceInfo.highQualityRecordingSupported_),
        .model = optional<taihe::string>(std::in_place_t{}, deviceInfo.model_),
        .capabilities = optional<taihe::array<AudioStreamInfo>>(std::in_place_t{}, audioStreamInfosArray),
        // A descriptor that was just created may not have the cached flag computed yet, so the
        // capability is derived on demand instead of trusting the field alone.
        .isSupportSplitCastMode = optional<bool>(std::in_place_t{},
            deviceInfo.isSupportSplit_ || deviceInfo.IsSplitSupported()),
    };
    return taiheDescriptor;
}

DeviceChangeAction TaiheParamUtils::SetValueDeviceChangeAction(const OHOS::AudioStandard::DeviceChangeAction &action)
{
    DeviceChangeAction deviceChangeAction {
        .type = TaiheAudioEnum::ToTaiheDeviceChangeType(action.type),
        .deviceDescriptors = TaiheParamUtils::SetDeviceDescriptors(action.deviceDescriptors),
    };
    return deviceChangeAction;
}

AudioSessionStateChangedEvent TaiheParamUtils::SetValueAudioSessionStateChangedEvent(
    const OHOS::AudioStandard::AudioSessionStateChangedEvent &event)
{
    AudioSessionStateChangedEvent sessionStateChangedEvent {
        .stateChangeHint = TaiheAudioEnum::ToTaiheAudioSessionStateChangeHint(event.stateChangeHint),
    };
    return sessionStateChangedEvent;
}

CurrentOutputDeviceChangedEvent TaiheParamUtils::SetValueCurrentOutputDeviceChangedEvent(
    const OHOS::AudioStandard::CurrentOutputDeviceChangedEvent &event)
{
    CurrentOutputDeviceChangedEvent currentOutputDeviceChangedEvent {
        .devices = TaiheParamUtils::SetDeviceDescriptors(event.devices),
        .changeReason = TaiheAudioEnum::ToTaiheAudioStreamDeviceChangeReason(event.changeReason),
        .recommendedAction = TaiheAudioEnum::ToTaiheOutputDeviceChangeRecommendedAction(event.recommendedAction),
        .preDevices = TaiheParamUtils::SetDeviceDescriptors(event.preDevices),
    };
    return currentOutputDeviceChangedEvent;
}

taihe::array<AudioDeviceDescriptor> TaiheParamUtils::SetDeviceDescriptors(
    const std::vector<std::shared_ptr<OHOS::AudioStandard::AudioDeviceDescriptor>> &deviceDescriptors)
{
    std::vector<AudioDeviceDescriptor> result;
    for (const auto &deviceDescriptor : deviceDescriptors) {
        if (deviceDescriptor != nullptr) {
            result.emplace_back(SetDeviceDescriptor(deviceDescriptor));
        }
    }
    return taihe::array<AudioDeviceDescriptor>(result);
}

void TaiheParamUtils::ConvertDeviceInfoToAudioDeviceDescriptor(
    std::shared_ptr<OHOS::AudioStandard::AudioDeviceDescriptor> audioDeviceDescriptor,
    const OHOS::AudioStandard::AudioDeviceDescriptor &deviceInfo)
{
    CHECK_AND_RETURN_LOG(audioDeviceDescriptor != nullptr, "audioDeviceDescriptor is nullptr");
    audioDeviceDescriptor->deviceRole_ = deviceInfo.deviceRole_;
    audioDeviceDescriptor->deviceType_ = deviceInfo.deviceType_;
    audioDeviceDescriptor->deviceId_ = deviceInfo.deviceId_;
    audioDeviceDescriptor->channelMasks_ = deviceInfo.channelMasks_;
    audioDeviceDescriptor->channelIndexMasks_ = deviceInfo.channelIndexMasks_;
    audioDeviceDescriptor->deviceName_ = deviceInfo.deviceName_;
    audioDeviceDescriptor->macAddress_ = deviceInfo.macAddress_;
    audioDeviceDescriptor->interruptGroupId_ = deviceInfo.interruptGroupId_;
    audioDeviceDescriptor->volumeGroupId_ = deviceInfo.volumeGroupId_;
    audioDeviceDescriptor->networkId_ = deviceInfo.networkId_;
    audioDeviceDescriptor->displayName_ = deviceInfo.displayName_;
    audioDeviceDescriptor->model_ = deviceInfo.model_;
    audioDeviceDescriptor->audioStreamInfo_ = deviceInfo.audioStreamInfo_;
    audioDeviceDescriptor->capabilities_ = deviceInfo.capabilities_;
}

taihe::array<AudioDeviceDescriptor> TaiheParamUtils::SetValueDeviceInfo(
    const OHOS::AudioStandard::AudioDeviceDescriptor &deviceInfo)
{
    std::vector<AudioDeviceDescriptor> emptyResult;
    std::vector<std::shared_ptr<OHOS::AudioStandard::AudioDeviceDescriptor>> deviceDescriptors;
    std::shared_ptr<OHOS::AudioStandard::AudioDeviceDescriptor> audioDeviceDescriptor =
        std::make_shared<OHOS::AudioStandard::AudioDeviceDescriptor>();
    CHECK_AND_RETURN_RET_LOG(audioDeviceDescriptor != nullptr, array<AudioDeviceDescriptor>(emptyResult),
        "audioDeviceDescriptor malloc failed");
    ConvertDeviceInfoToAudioDeviceDescriptor(audioDeviceDescriptor, deviceInfo);
    deviceDescriptors.push_back(std::move(audioDeviceDescriptor));
    return SetDeviceDescriptors(deviceDescriptors);
}

taihe::array<AudioRendererChangeInfo> TaiheParamUtils::SetRendererChangeInfos(
    const std::vector<std::shared_ptr<OHOS::AudioStandard::AudioRendererChangeInfo>> &changeInfos)
{
    std::vector<AudioRendererChangeInfo> result;
    for (const auto &changeInfo : changeInfos) {
        if (changeInfo != nullptr) {
            result.emplace_back(ToTaiheAudioRendererChangeInfo(changeInfo));
        }
    }
    return taihe::array<AudioRendererChangeInfo>(result);
}

taihe::array<AudioCapturerChangeInfo> TaiheParamUtils::SetCapturerChangeInfos(
    const std::vector<std::shared_ptr<OHOS::AudioStandard::AudioCapturerChangeInfo>> &changeInfos)
{
    std::vector<AudioCapturerChangeInfo> result;
    for (const auto &changeInfo : changeInfos) {
        if (changeInfo != nullptr) {
            result.emplace_back(ToTaiheAudioCapturerChangeInfo(changeInfo));
        }
    }
    return taihe::array<AudioCapturerChangeInfo>(result);
}

taihe::array<AudioEffectMode> TaiheParamUtils::SetEffectInfo(
    const OHOS::AudioStandard::AudioSceneEffectInfo &audioSceneEffectInfo)
{
    std::vector<AudioEffectMode> result;
    for (const auto &mode : audioSceneEffectInfo.mode) {
        result.emplace_back(TaiheAudioEnum::ToTaiheAudioEffectMode(mode));
    }
    return taihe::array<AudioEffectMode>(result);
}

taihe::array<VolumeGroupInfo> TaiheParamUtils::SetVolumeGroupInfos(
    const std::vector<OHOS::sptr<OHOS::AudioStandard::VolumeGroupInfo>> &volumeGroupInfos)
{
    std::vector<VolumeGroupInfo> result;
    for (const auto &volumeGroupInfo : volumeGroupInfos) {
        if (volumeGroupInfo != nullptr) {
            result.emplace_back(ToTaiheVolumeGroupInfo(volumeGroupInfo));
        }
    }
    return taihe::array<VolumeGroupInfo>(result);
}

SoundCardInfo TaiheParamUtils::ToTaiheSoundCardInfo(const OHOS::AudioStandard::SoundCardInfo &soundCardInfo)
{
    SoundCardInfo result = {
        .name = ToTaiheString(soundCardInfo.name),
        .vendor = ToTaiheString(soundCardInfo.vendor),
        .model = ToTaiheString(soundCardInfo.model),
        .busAddress = ToTaiheString(soundCardInfo.busAddress),
        .driver = ToTaiheString(soundCardInfo.driver),
        .cardId = optional<taihe::string>(std::in_place_t{}, ToTaiheString(soundCardInfo.cardId)),
        .cardType = optional<SoundCardType>(std::in_place_t{},
            SoundCardType::from_value(static_cast<int32_t>(soundCardInfo.cardType))),
    };
    return result;
}

taihe::array<SoundCardInfo> TaiheParamUtils::ToTaiheSoundCardInfos(
    const std::vector<OHOS::AudioStandard::SoundCardInfo> &soundCardInfos)
{
    std::vector<SoundCardInfo> result;
    for (const auto &soundCardInfo : soundCardInfos) {
        result.emplace_back(ToTaiheSoundCardInfo(soundCardInfo));
    }
    return taihe::array<SoundCardInfo>(result);
}

taihe::array<taihe::string> TaiheParamUtils::ToTaiheArrayString(const std::vector<std::string> &src)
{
    std::vector<::taihe::string> vec;
    for (const auto &item : src) {
        vec.emplace_back(item);
    }
    return taihe::array<string>(vec);
}

taihe::array<uint8_t> TaiheParamUtils::ToTaiheArrayBuffer(uint8_t *src, size_t srcLen)
{
    if (src == nullptr || srcLen == 0) {
        return taihe::array<uint8_t>(0);
    }
    return taihe::array<uint8_t>(copy_data_t{}, src, srcLen);
}

bool TaiheParamUtils::IsSameRef(std::shared_ptr<uintptr_t> src, std::shared_ptr<uintptr_t> dst)
{
    CHECK_AND_RETURN_RET_LOG(src != nullptr, false, "src is null");
    CHECK_AND_RETURN_RET_LOG(dst != nullptr, false, "dst is null");
    std::shared_ptr<taihe::callback<void()>> srcPtr = std::reinterpret_pointer_cast<taihe::callback<void()>>(src);
    std::shared_ptr<taihe::callback<void()>> dstPtr = std::reinterpret_pointer_cast<taihe::callback<void()>>(dst);
    CHECK_AND_RETURN_RET_LOG(srcPtr != nullptr, false, "srcPtr is null");
    CHECK_AND_RETURN_RET_LOG(dstPtr != nullptr, false, "dstPtr is null");
    return *srcPtr == *dstPtr;
}

AudioDeviceDescriptor TaiheParamUtils::MakeEmptyDeviceDescriptor()
{
    AudioDeviceDescriptor emptyDescriptor {
        .deviceRole = DeviceRole::key_t::INPUT_DEVICE,
        .deviceType = DeviceType::key_t::INVALID,
        .id = 0,
        .name = "",
        .address = "",
        .sampleRates = taihe::array<int32_t>(0),
        .channelCounts = taihe::array<int32_t>(0),
        .channelMasks = taihe::array<int32_t>(0),
        .networkId = "",
        .interruptGroupId = 0,
        .volumeGroupId = 0,
        .displayName = "",
        .encodingTypes = optional<taihe::array<AudioEncodingType>>(std::nullopt),
        .spatializationSupported = optional<bool>(std::nullopt),
        .dmDeviceType = optional<int32_t>(std::nullopt),
        .highQualityRecordingSupported = optional<bool>(std::nullopt),
        .model = optional<taihe::string>(std::nullopt),
        .capabilities = optional<taihe::array<AudioStreamInfo>>(std::nullopt),
    };
    return emptyDescriptor;
}

CurrentInputDeviceChangedEvent TaiheParamUtils::SetValueCurrentInputDeviceChangedEvent(
    const OHOS::AudioStandard::CurrentInputDeviceChangedEvent &event)
{
    CurrentInputDeviceChangedEvent currentInputDeviceChangedEvent {
        .devices = TaiheParamUtils::SetDeviceDescriptors(event.devices),
        .changeReason = TaiheAudioEnum::ToTaiheAudioStreamDeviceChangeReason(event.changeReason),
    };
    return currentInputDeviceChangedEvent;
}

taihe::array<ActiveStreamVolumeInfo> TaiheParamUtils::ToTaiheActiveStreamsVolumeInfo(
    const std::vector<OHOS::AudioStandard::ActiveStreamVolumeInfo> &activeStreamsVolumeInfo)
{
    std::vector<ActiveStreamVolumeInfo> result;
    for (const auto &activeStreamVolumeInfo : activeStreamsVolumeInfo) {
        result.emplace_back(ToTaiheActiveStreamVolumeInfo(activeStreamVolumeInfo));
    }
    return taihe::array<ActiveStreamVolumeInfo>(result);
}

ActiveStreamVolumeInfo TaiheParamUtils::ToTaiheActiveStreamVolumeInfo(
    const OHOS::AudioStandard::ActiveStreamVolumeInfo &src)
{
    ActiveStreamVolumeInfo activeStreamVolumeInfo = {
        .volumeType = TaiheAudioEnum::GetJsAudioVolumeType(src.volumeType_),
        .appVolume = src.systemAppVolumePercentage_,
        .clientUid = src.clientUid_,
    };
    return activeStreamVolumeInfo;
}

SystemRecordControllerChangeInfo TaiheParamUtils::ToTaiheSystemRecordControllerChangeInfo(
    const OHOS::AudioStandard::SystemRecordControllerChangeInfo &changeInfo)
{
    SystemRecordControllerChangeInfo result = {
        .enabled = changeInfo.enabled,
        .uid = changeInfo.uid,
        .sourceType = TaiheAudioEnum::ToTaiheSourceType(changeInfo.sourceType),
    };
    return result;
}
} // namespace ANI::Audio
