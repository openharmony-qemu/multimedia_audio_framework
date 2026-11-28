/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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
#define LOG_TAG "OHAudioStreamBuilder"
#endif

#include <memory>
#include "native_audiostreambuilder.h"
#include "OHAudioStreamBuilder.h"
#include "OHAudioCapturer.h"
#include "audio_utils.h"
#include "ipc_skeleton.h"
#ifdef API_METRICS_ENABLE
#include "histogram_plugin_macros.h"
#endif

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B82

using OHOS::AudioStandard::OHAudioStreamBuilder;
using OHOS::AudioStandard::AudioSampleFormat;
using OHOS::AudioStandard::StreamUsage;
using OHOS::AudioStandard::AudioEncodingType;
using OHOS::AudioStandard::ContentType;
using OHOS::AudioStandard::SourceType;
using OHOS::AudioStandard::InterruptMode;
using OHOS::AudioStandard::AudioChannelLayout;
using OHOS::AudioStandard::AudioPrivacyType;
using OHOS::AudioStandard::AudioVolumeMode;

static const int32_t RENDERER_TYPE = 1;
static const int32_t CAPTURER_TYPE = 2;
constexpr int32_t UNDEFINED_SIZE = -1;

static OHOS::AudioStandard::OHAudioStreamBuilder *convertBuilder(OH_AudioStreamBuilder *builder)
{
    return reinterpret_cast<OHOS::AudioStandard::OHAudioStreamBuilder*>(builder);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetSamplingRate(OH_AudioStreamBuilder *builder, int32_t rate)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetSamplingRate(rate);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetChannelCount(OH_AudioStreamBuilder *builder, int32_t channelCount)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetChannelCount(channelCount);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetSampleFormat(OH_AudioStreamBuilder *builder,
    OH_AudioStream_SampleFormat format)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    AudioSampleFormat sampleFormat = (AudioSampleFormat)format;
    return audioStreamBuilder->SetSampleFormat(sampleFormat);
}


OH_AudioStream_Result OH_AudioStreamBuilder_SetFrameSizeInCallback(OH_AudioStreamBuilder *builder,
    int32_t frameSize)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetPreferredFrameSize(frameSize);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetEncodingType(OH_AudioStreamBuilder *builder,
    OH_AudioStream_EncodingType encodingType)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    AudioEncodingType type = (AudioEncodingType)encodingType;
    return audioStreamBuilder->SetEncodingType(type);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetPlaybackCaptureMode(OH_AudioStreamBuilder *builder,
    uint32_t mode)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");

    if (mode != AUDIOSTREAM_PLAYBACKCAPTURE_MODE_DEFAULT && mode != AUDIOSTREAM_PLAYBACKCAPTURE_MODE_MEDIA &&
        mode != AUDIOSTREAM_PLAYBACKCAPTURE_MODE_EXCLUDING_SELF &&
        mode != (AUDIOSTREAM_PLAYBACKCAPTURE_MODE_EXCLUDING_SELF | AUDIOSTREAM_PLAYBACKCAPTURE_MODE_MEDIA)) {
        AUDIO_WARNING_LOG("Invalid param: playbackCapture mode:%{public}d", mode);
        return AUDIOSTREAM_ERROR_INVALID_PARAM;
    }

    return audioStreamBuilder->SetPlaybackCaptureMode(mode);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetLatencyMode(OH_AudioStreamBuilder *builder,
    OH_AudioStream_LatencyMode latencyMode)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    int32_t innerLatencyMode = static_cast<int32_t>(latencyMode);
    return audioStreamBuilder->SetLatencyMode(innerLatencyMode);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererKeepRunning(OH_AudioStreamBuilder* builder, bool keepRunning)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetRendererKeepRunning(keepRunning);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetKeepActiveOnSilence(OH_AudioStreamBuilder* builder, bool keepActive)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "Parameter verification failed. keepActive parameter value is invalid.");
    return audioStreamBuilder->SetKeepActiveOnSilence(keepActive);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetChannelLayout(OH_AudioStreamBuilder *builder,
    OH_AudioChannelLayout channelLayout)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    AudioChannelLayout layout = (AudioChannelLayout)channelLayout;
    return audioStreamBuilder->SetChannelLayout(layout);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererInfo(OH_AudioStreamBuilder *builder,
    OH_AudioStream_Usage usage)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetRendererInfo(static_cast<StreamUsage>(usage));
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetVolumeMode(OH_AudioStreamBuilder* builder,
    OH_AudioStream_VolumeMode volumeMode)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetAudioVolumeMode(static_cast<AudioVolumeMode>(volumeMode));
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererCallback(OH_AudioStreamBuilder *builder,
    OH_AudioRenderer_Callbacks callbacks, void *userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetRendererCallback(callbacks, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerInfo(OH_AudioStreamBuilder *builder,
    OH_AudioStream_SourceType sourceType)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    SourceType type = (SourceType)sourceType;
    return audioStreamBuilder->SetSourceType(type);
}


OH_AudioStream_Result OH_AudioStreamBuilder_Create(OH_AudioStreamBuilder **builder, OH_AudioStream_Type type)
{
    if (builder == nullptr) {
        AUDIO_ERR_LOG("builder is nullptr");
        return AUDIOSTREAM_SUCCESS;
    }

    int32_t streamType = type == AUDIOSTREAM_TYPE_RENDERER ? RENDERER_TYPE : CAPTURER_TYPE;
    OHAudioStreamBuilder *streamBuilder = new OHAudioStreamBuilder(streamType);

    *builder = (OH_AudioStreamBuilder*)streamBuilder;

    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerCallback(OH_AudioStreamBuilder *builder,
    OH_AudioCapturer_Callbacks callbacks, void *userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");

    return audioStreamBuilder->SetCapturerCallback(callbacks, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerReadDataCallback(OH_AudioStreamBuilder* builder,
    OH_AudioCapturer_OnReadDataCallback callback, void* userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetCapturerReadDataCallback(callback, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerDeviceChangeCallback(OH_AudioStreamBuilder* builder,
    OH_AudioCapturer_OnDeviceChangeCallback callback, void* userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetCapturerStreamEventCallback(callback, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerErrorCallback(OH_AudioStreamBuilder *builder,
    OH_AudioCapturer_OnErrorCallback callback, void *userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetCapturerErrorCallback(callback, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerWillMuteWhenInterrupted(OH_AudioStreamBuilder* builder,
    bool muteWhenInterrupted)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetMuteWhenInterrupted(muteWhenInterrupted);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererOutputDeviceChangeCallback(OH_AudioStreamBuilder *builder,
    OH_AudioRenderer_OutputDeviceChangeCallback callback, void *userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");

    return audioStreamBuilder->SetRendererOutputDeviceChangeCallback(callback, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererPrivacy(OH_AudioStreamBuilder* builder,
    OH_AudioStream_PrivacyType privacy)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");

    if (privacy != AUDIO_STREAM_PRIVACY_TYPE_PUBLIC && privacy != AUDIO_STREAM_PRIVACY_TYPE_PRIVATE &&
        privacy != AUDIO_STREAM_PRIVACY_TYPE_SHARED) {
        AUDIO_WARNING_LOG("Invalid param: privacy type");
        return AUDIOSTREAM_ERROR_INVALID_PARAM;
    }

    return audioStreamBuilder->SetRendererPrivacy((AudioPrivacyType)privacy);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetWriteDataWithMetadataCallback(OH_AudioStreamBuilder *builder,
    OH_AudioRenderer_WriteDataWithMetadataCallback callback, void *userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetWriteDataWithMetadataCallback(callback, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererWriteDataCallback(OH_AudioStreamBuilder* builder,
    OH_AudioRenderer_OnWriteDataCallback callback, void* userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetRendererWriteDataCallback(callback, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererWriteDataCallbackAdvanced(OH_AudioStreamBuilder* builder,
    OH_AudioRenderer_OnWriteDataCallbackAdvanced callback, void* userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetRendererWriteDataCallbackAdvanced(callback, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererInterruptCallback(OH_AudioStreamBuilder *builder,
    OH_AudioRenderer_OnInterruptCallback callback, void *userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetRendererInterruptEventCallback(callback, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererErrorCallback(OH_AudioStreamBuilder *builder,
    OH_AudioRenderer_OnErrorCallback callback, void *userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetRendererErrorCallback(callback, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_GenerateRenderer(OH_AudioStreamBuilder *builder,
    OH_AudioRenderer **audioRenderer)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->Generate(audioRenderer);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerInterruptCallback(OH_AudioStreamBuilder *builder,
    OH_AudioCapturer_OnInterruptCallback callback, void *userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetCapturerInterruptCallback(callback, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_GenerateCapturer(OH_AudioStreamBuilder *builder,
    OH_AudioCapturer **audioCapturer)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->Generate(audioCapturer);
}

OH_AudioStream_Result OH_AudioStreamBuilder_Destroy(OH_AudioStreamBuilder *builder)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    if (audioStreamBuilder != nullptr) {
        delete audioStreamBuilder;
        audioStreamBuilder = nullptr;
        return AUDIOSTREAM_SUCCESS;
    }
    return AUDIOSTREAM_ERROR_ILLEGAL_STATE;
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererInterruptMode(OH_AudioStreamBuilder* builder,
    OH_AudioInterrupt_Mode mode)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    CHECK_AND_RETURN_RET_LOG((mode == AUDIOSTREAM_INTERRUPT_MODE_SHARE ||
        mode == AUDIOSTREAM_INTERRUPT_MODE_INDEPENDENT), AUDIOSTREAM_ERROR_INVALID_PARAM, "mode is invalid");
    InterruptMode interruptMode = static_cast<InterruptMode>(mode);
    return audioStreamBuilder->SetInterruptMode(interruptMode);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetRendererFastStatusChangeCallback(OH_AudioStreamBuilder* builder,
    OH_AudioRenderer_OnFastStatusChange callback, void* userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    CHECK_AND_RETURN_RET_LOG(callback != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "callback is nullptr");
    return audioStreamBuilder->SetRendererFastStatusChangeCallback(callback, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerFastStatusChangeCallback(OH_AudioStreamBuilder* builder,
    OH_AudioCapturer_OnFastStatusChange callback, void* userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    CHECK_AND_RETURN_RET_LOG(callback != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "callback is nullptr");
    return audioStreamBuilder->SetCapturerFastStatusChangeCallback(callback, userData);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetSensitiveRecordPermitCallback(OH_AudioStreamBuilder* builder,
    OH_AudioCapturer_SensitiveRecordPermitCallback callback, void* userData)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    CHECK_AND_RETURN_RET_LOG(callback != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "callback is nullptr");
    return audioStreamBuilder->SetCapturerSensitiveRecordPermitCallback(callback, userData);
}
  
OH_AudioStream_Result OH_AudioStreamBuilder_SetCapturerLoopbackEffectEnabled(
    OH_AudioStreamBuilder* builder, bool enabled)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetCapturerLoopbackEffectEnabled(enabled);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetCellularRecordSecurityParams(OH_AudioStreamBuilder* builder,
    const char* cellularRecordPhoneNum, const char* cellularRecordToken)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetCellularRecordSecurityParams(cellularRecordPhoneNum, cellularRecordToken);
}

OH_AudioStream_Result OH_AudioStreamBuilder_SetOffloadAllowed(OH_AudioStreamBuilder* builder, bool allowed)
{
    OHAudioStreamBuilder *audioStreamBuilder = convertBuilder(builder);
    CHECK_AND_RETURN_RET_LOG(audioStreamBuilder != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "convert builder failed");
    return audioStreamBuilder->SetOffloadAllowed(allowed);
}

namespace OHOS {
namespace AudioStandard {

OHAudioStreamBuilder::OHAudioStreamBuilder(const int32_t type) : streamType_(RENDERER_TYPE)
{
    AUDIO_INFO_LOG("OHAudioStreamBuilder created, type is %{public}d", type);
    streamType_ = type;
}

OHAudioStreamBuilder::~OHAudioStreamBuilder()
{
    AUDIO_INFO_LOG("OHAudioStreamBuilder destroyed, type is %{public}d", streamType_);
}

OH_AudioStream_Result OHAudioStreamBuilder::SetSamplingRate(int32_t rate)
{
    switch (rate) {
        case AudioSamplingRate::SAMPLE_RATE_8000:
        case AudioSamplingRate::SAMPLE_RATE_11025:
        case AudioSamplingRate::SAMPLE_RATE_12000:
        case AudioSamplingRate::SAMPLE_RATE_16000:
        case AudioSamplingRate::SAMPLE_RATE_22050:
        case AudioSamplingRate::SAMPLE_RATE_24000:
        case AudioSamplingRate::SAMPLE_RATE_32000:
        case AudioSamplingRate::SAMPLE_RATE_44100:
        case AudioSamplingRate::SAMPLE_RATE_48000:
        case AudioSamplingRate::SAMPLE_RATE_64000:
        case AudioSamplingRate::SAMPLE_RATE_88200:
        case AudioSamplingRate::SAMPLE_RATE_96000:
        case AudioSamplingRate::SAMPLE_RATE_176400:
        case AudioSamplingRate::SAMPLE_RATE_192000:
        case AudioSamplingRate::SAMPLE_RATE_384000:
            AUDIO_DEBUG_LOG("samplingRate input value is valid");
            break;
        default:
            if (streamType_ == RENDERER_TYPE &&
                (rate >= SAMPLE_RATE_8000 && rate <= SAMPLE_RATE_384000 &&
                rate % SAMPLE_RATE_RESOLUTION_10 == 0)) {
                AUDIO_INFO_LOG("custom samplingRate %{public}d", rate);
                customSampleRate_ = static_cast<uint32_t>(rate);
                samplingRate_ = SAMPLE_RATE_8000;
                return AUDIOSTREAM_SUCCESS;
            }
            AUDIO_ERR_LOG("samplingRate input value is invalid");
            return AUDIOSTREAM_ERROR_INVALID_PARAM;
    }
    customSampleRate_ = 0;
    samplingRate_ = rate;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetChannelCount(int32_t channelCount)
{
    switch (channelCount) {
        case AudioChannel::MONO:
        case AudioChannel::STEREO:
        case AudioChannel::CHANNEL_3:
        case AudioChannel::CHANNEL_4:
        case AudioChannel::CHANNEL_5:
        case AudioChannel::CHANNEL_6:
        case AudioChannel::CHANNEL_7:
        case AudioChannel::CHANNEL_8:
        case AudioChannel::CHANNEL_9:
        case AudioChannel::CHANNEL_10:
        case AudioChannel::CHANNEL_11:
        case AudioChannel::CHANNEL_12:
        case AudioChannel::CHANNEL_13:
        case AudioChannel::CHANNEL_14:
        case AudioChannel::CHANNEL_15:
        case AudioChannel::CHANNEL_16:
            AUDIO_DEBUG_LOG("channelCount input value is valid");
            break;
        default:
            AUDIO_ERR_LOG("channelCount input value is invalid");
            return AUDIOSTREAM_ERROR_INVALID_PARAM;
    }
    channelCount_ = channelCount;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetSampleFormat(AudioSampleFormat sampleFormat)
{
    sampleFormat_ = sampleFormat;
    return AUDIOSTREAM_SUCCESS;
}


OH_AudioStream_Result OHAudioStreamBuilder::SetPreferredFrameSize(int32_t frameSize)
{
    preferredFrameSize_ = frameSize;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetRendererInfo(StreamUsage usage)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != CAPTURER_TYPE && usage != StreamUsage::STREAM_USAGE_UNKNOWN,
        AUDIOSTREAM_ERROR_INVALID_PARAM, "Error, invalid type input");
    usage_ = usage;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetAudioVolumeMode(AudioVolumeMode volumeMode)
{
    switch (volumeMode) {
        case AUDIOSTREAM_VOLUMEMODE_SYSTEM_GLOBAL:
        case AUDIOSTREAM_VOLUMEMODE_APP_INDIVIDUAL:
            break;
        default:
            AUDIO_ERR_LOG("AudioVolumeMode input value is invalid");
            return AUDIOSTREAM_ERROR_INVALID_PARAM;
    }
    volumeMode_ = volumeMode;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetEncodingType(AudioEncodingType encodingType)
{
    encodingType_ = encodingType;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetPlaybackCaptureMode(uint32_t mode)
{
    modernInnerCapturer_ = true;
    sourceType_ = SOURCE_TYPE_PLAYBACK_CAPTURE;
    playbackCaptureMode_ = mode;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetSourceType(SourceType type)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != RENDERER_TYPE && type != SOURCE_TYPE_INVALID && !modernInnerCapturer_,
        AUDIOSTREAM_ERROR_INVALID_PARAM, "Error, invalid type input");

    sourceType_ = type;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetMuteWhenInterrupted(bool muteWhenInterrupted)
{
    strategy_ = muteWhenInterrupted ? InterruptStrategy::MUTE : InterruptStrategy::DEFAULT;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetLatencyMode(int32_t latencyMode)
{
    latencyMode_ = latencyMode;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetChannelLayout(AudioChannelLayout channelLayout)
{
    channelLayout_ = channelLayout;
    return AUDIOSTREAM_SUCCESS;
}

void OHAudioStreamBuilder::ConfigureRenderer(OHAudioRenderer *audioRenderer)
{
    OHOS::AudioStandard::ObjectRefMap<OHOS::AudioStandard::OHAudioRenderer>::Insert(audioRenderer);
    audioRenderer->SetRendererWriteDataCallbackType(writeDataCallbackType_);
    audioRenderer->SetRendererInterruptEventCallbackType(interruptCallbackType_);
    audioRenderer->SetRendererErrorCallbackType(errorCallbackType_);
    audioRenderer->SetRendererCallback(rendererCallbacks_, userData_, metadataUserData_);
    audioRenderer->SetRendererOutputDeviceChangeCallback(outputDeviceChangecallback_, outputDeviceChangeuserData_);
    audioRenderer->SetInterruptMode(interruptMode_);
    audioRenderer->SetRendererFastStatusChangeCallback(
        rendererFastStatusChangeCallback_, rendererFastStatusChangeUserData_);
}

OH_AudioStream_Result OHAudioStreamBuilder::Generate(OH_AudioRenderer **renderer)
{
    AUDIO_INFO_LOG("Generate OHAudioRenderer");
    CHECK_AND_RETURN_RET_LOG(streamType_ == RENDERER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM, "StreamType invalid");
    CHECK_AND_RETURN_RET_LOG(renderer != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM, "Error, renderer is nullptr");

    AudioStreamInfo streamInfo = {
        (AudioSamplingRate)samplingRate_,
        encodingType_,
        sampleFormat_,
        (AudioChannel)channelCount_,
        channelLayout_
    };
    streamInfo.customSampleRate = customSampleRate_;

    AudioRendererInfo rendererInfo = {
        CONTENT_TYPE_UNKNOWN,
        usage_,
        latencyMode_,
        volumeMode_
    };

    if (latencyMode_ == AUDIOSTREAM_LATENCY_MODE_ULTRA_FAST) {
        CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifyPermission(USE_ULTRA_FAST_AUDIO_STREAM_PERMISSION,
            IPCSkeleton::GetCallingTokenID()), AUDIOSTREAM_ERROR_PERMISSION_DENIED_ULTRA_FAST,
            "Permission denied for ultra fast playback");
        CHECK_AND_RETURN_RET_LOG(OHAudioRenderer::IsDeviceSupportUltraFast(),
            AUDIOSTREAM_ERROR_UNSUPPORTED_ULTRA_FAST, "Ultra fast playback not supported");
        rendererInfo.originalFlag = AUDIO_FLAG_TRUE_ULTRA_FAST;
    }

    rendererInfo.playerType = PLAYER_TYPE_OH_AUDIO_RENDERER;
    rendererInfo.keepRunning = keepRunning_;
    rendererInfo.isOffloadAllowed = offloadAllowed_;
    rendererInfo.keepActiveOnSilence = keepActiveOnSilence_;

    AudioRendererOptions options = {
        streamInfo,
        rendererInfo,
        privacyType_
    };

    OHAudioRenderer *audioRenderer = new OHAudioRenderer();
    if (audioRenderer != nullptr && audioRenderer->Initialize(options)) {
        ConfigureRenderer(audioRenderer);
        *renderer = (OH_AudioRenderer*)audioRenderer;
        if (preferredFrameSize_ != UNDEFINED_SIZE) {
            audioRenderer->SetPreferredFrameSize(preferredFrameSize_);
        }
        return AUDIOSTREAM_SUCCESS;
    }
    AUDIO_ERR_LOG("Create OHAudioRenderer failed");
    delete audioRenderer;
    audioRenderer = nullptr;
    return AUDIOSTREAM_ERROR_INVALID_PARAM;
}

void OHAudioStreamBuilder::ConfigureCapturer(OHAudioCapturer *audioCapturer)
{
    OHOS::AudioStandard::ObjectRefMap<OHOS::AudioStandard::OHAudioCapturer>::Insert(audioCapturer);
    audioCapturer->SetCapturerReadDataCallbackType(readDataCallbackType_);
    audioCapturer->SetCapturerStreamEventCallbackType(streamEventCallbackType_);
    audioCapturer->SetCapturerInterruptEventCallbackType(interruptCallbackType_);
    audioCapturer->SetCapturerErrorCallbackType(errorCallbackType_);
    audioCapturer->SetCapturerCallback(capturerCallbacks_, userData_);
    audioCapturer->SetCapturerWillMuteWhenInterrupted(strategy_);
    audioCapturer->SetCapturerFastStatusChangeCallback(
        capturerFastStatusChangeCallback_, capturerFastStatusChangeUserData_);
    audioCapturer->SetCapturerSensitiveRecordPermitCallback(
        sensitiveRecordPermitCallback_, sensitiveRecordPermitUserData_);
}

void OHAudioStreamBuilder::InitPlaybackCaptureConfig(AudioPlaybackCaptureConfig &config,
    uint32_t mode)
{
    std::vector<StreamUsage> &usages = config.filterOptions.usages;
    if (mode & AUDIOSTREAM_PLAYBACKCAPTURE_MODE_MEDIA) {
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_UNKNOWN);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_MEDIA);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_MUSIC);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_MOVIE);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_GAME);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_AUDIOBOOK);
    } else {
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_UNKNOWN);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_MEDIA);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_MUSIC);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_MOVIE);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_GAME);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_AUDIOBOOK);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_NAVIGATION);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_ALARM);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_NOTIFICATION);
        usages.push_back(AudioStandard::StreamUsage::STREAM_USAGE_VOICE_ASSISTANT);
    }

    if (mode & AUDIOSTREAM_PLAYBACKCAPTURE_MODE_EXCLUDING_SELF) {
        config.filterOptions.pids.push_back(getpid());
        config.filterOptions.pidFilterMode = FilterMode::EXCLUDE;
    }
}

OH_AudioStream_Result OHAudioStreamBuilder::Generate(OH_AudioCapturer **capturer)
{
    AUDIO_INFO_LOG("Generate OHAudioCapturer");
    CHECK_AND_RETURN_RET_LOG(streamType_ == CAPTURER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "Error, invalid type input");
    CHECK_AND_RETURN_RET_LOG(capturer != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "Error, capturer is nullptr");
    if (latencyMode_ == AUDIOSTREAM_LATENCY_MODE_ULTRA_FAST) {
        CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifyPermission(USE_ULTRA_FAST_AUDIO_STREAM_PERMISSION,
            static_cast<uint32_t>(IPCSkeleton::GetSelfTokenID())),
            AUDIOSTREAM_ERROR_PERMISSION_DENIED_ULTRA_FAST, "Ultra fast recording permission denied");
    }
    if (sourceType_ == SOURCE_TYPE_VOICE_DOWNLINK) {
        CHECK_AND_RETURN_RET_LOG(sensitiveRecordPermitCallback_ != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM,
            "Error, capturer for downlink stream must set SensitiveRecordPermitCallback");
    }
    AudioStreamInfo streamInfo = {
        (AudioSamplingRate)samplingRate_,
        encodingType_,
        sampleFormat_,
        (AudioChannel)channelCount_,
        channelLayout_
    };

    AudioCapturerInfo capturerInfo = {
        sourceType_,
        latencyMode_ == AUDIOSTREAM_LATENCY_MODE_ULTRA_FAST ? AUDIO_FLAG_ULTRA_FAST : latencyMode_
    };
    capturerInfo.loopBackEffectEnabled = loopBackEffectEnabled_;

    capturerInfo.cellularRecordPhoneNum = cellularRecordPhoneNum_;
    capturerInfo.cellularRecordToken = cellularRecordToken_;

    AudioCapturerOptions options = {
        streamInfo,
        capturerInfo
    };

    if (modernInnerCapturer_) {
        InitPlaybackCaptureConfig(options.playbackCaptureConfig, playbackCaptureMode_);
        options.staticPlaybackCaptureConfig.isModernInnerCapturer = true;
        options.staticPlaybackCaptureConfig.playbackCaptureMode = playbackCaptureMode_;
    }

    OHAudioCapturer *audioCapturer = new OHAudioCapturer();
    if (audioCapturer != nullptr && audioCapturer->Initialize(options)) {
        ConfigureCapturer(audioCapturer);
        if (capturer == nullptr) {
            AUDIO_ERR_LOG("capturer is nullptr");
            delete audioCapturer;
            audioCapturer = nullptr;
            return AUDIOSTREAM_ERROR_INVALID_PARAM;
        }
        *capturer = (OH_AudioCapturer*)audioCapturer;
        return AUDIOSTREAM_SUCCESS;
    }
    AUDIO_ERR_LOG("Create OHAudioCapturer failed");
    delete audioCapturer;
    audioCapturer = nullptr;
    return AUDIOSTREAM_ERROR_INVALID_PARAM;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetRendererCallback(OH_AudioRenderer_Callbacks callbacks, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != CAPTURER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetRendererCallback Error, invalid type input");
    writeDataCallbackType_ = WRITE_DATA_CALLBACK_WITHOUT_RESULT;
    interruptCallbackType_ = INTERRUPT_EVENT_CALLBACK_COMBINED;
    errorCallbackType_ = ERROR_CALLBACK_COMBINED;
    rendererCallbacks_.callbacks = callbacks;
    userData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetCapturerCallback(OH_AudioCapturer_Callbacks callbacks, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != RENDERER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetCapturerCallback Error, invalid type input");
    readDataCallbackType_ = READ_DATA_CALLBACK_WITHOUT_RESULT;
    streamEventCallbackType_ = STREAM_EVENT_CALLBACK_COMBINED;
    interruptCallbackType_ = INTERRUPT_EVENT_CALLBACK_COMBINED;
    errorCallbackType_ = ERROR_CALLBACK_COMBINED;
    capturerCallbacks_.callbacks = callbacks;
    userData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetRendererOutputDeviceChangeCallback(
    OH_AudioRenderer_OutputDeviceChangeCallback callback, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != CAPTURER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetRendererCallback Error, invalid type input");
    outputDeviceChangecallback_ = callback;
    outputDeviceChangeuserData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetRendererPrivacy(AudioPrivacyType privacyType)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != CAPTURER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetRendererPrivacy Error, invalid type input");
    privacyType_ = privacyType;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetInterruptMode(InterruptMode mode)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ == RENDERER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "Error, invalid type input");
    interruptMode_ = mode;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetWriteDataWithMetadataCallback(
    OH_AudioRenderer_WriteDataWithMetadataCallback callback, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != CAPTURER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetRendererCallback Error, invalid type input");
    rendererCallbacks_.writeDataWithMetadataCallback = callback;
    metadataUserData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetRendererWriteDataCallback(
    OH_AudioRenderer_OnWriteDataCallback callback, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != CAPTURER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "Set renderer callback error, invalid type input.");
    writeDataCallbackType_ = WRITE_DATA_CALLBACK_WITH_RESULT;
    rendererCallbacks_.onWriteDataCallback = callback;
    userData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetRendererWriteDataCallbackAdvanced(
    OH_AudioRenderer_OnWriteDataCallbackAdvanced callback, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != CAPTURER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "Set renderer callback error, invalid type input.");
    writeDataCallbackType_ = WRITE_DATA_CALLBACK_ADVANCED;
    rendererCallbacks_.onWriteDataCallbackAdavanced = callback;
    userData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetRendererInterruptEventCallback(
    OH_AudioRenderer_OnInterruptCallback callback, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != CAPTURER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "Set renderer callback error, invalid type input.");
    interruptCallbackType_ = INTERRUPT_EVENT_CALLBACK_SEPERATED;
    rendererCallbacks_.onInterruptEventCallback = callback;
    userData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetRendererErrorCallback(OH_AudioRenderer_OnErrorCallback callback,
    void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != CAPTURER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "Set renderer callback error, invalid type input.");
    errorCallbackType_ = ERROR_CALLBACK_SEPERATED;
    rendererCallbacks_.onErrorCallback = callback;
    userData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetRendererFastStatusChangeCallback(
    OH_AudioRenderer_OnFastStatusChange callback, void* userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != CAPTURER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetRendererFastStatusChangeCallback Error, invalid type input");
    rendererFastStatusChangeCallback_ = callback;
    rendererFastStatusChangeUserData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetRendererKeepRunning(bool keepRunning)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != CAPTURER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetRendererKeepRunning error, invalid type input.");
    keepRunning_ = keepRunning;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetOffloadAllowed(bool allowed)
{
#ifdef API_METRICS_ENABLE
    HISTOGRAM_BOOLEAN("AudioKit.AudioRouter.SetOffloadEnable.ApiCall", true);
#endif
    CHECK_AND_RETURN_RET_LOG(streamType_ == RENDERER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetOffloadAllowed error, invalid type input.");
    offloadAllowed_ = allowed;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetKeepActiveOnSilence(bool keepActive)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ == RENDERER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "Parameter verification failed. keepActive parameter value is invalid.");
    keepActiveOnSilence_ = keepActive;
#ifdef API_METRICS_ENABLE
    HISTOGRAM_BOOLEAN("AudioKit.AudioRouter.KeepActiveOnSilence.ApiCall", keepActive);
#endif
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetCapturerInterruptCallback(
    OH_AudioCapturer_OnInterruptCallback callback, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != RENDERER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetCapturerInterrupt error, invalid type input.");
    interruptCallbackType_ = INTERRUPT_EVENT_CALLBACK_SEPERATED;
    capturerCallbacks_.onInterruptEventCallback = callback;
    userData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetCapturerErrorCallback(
    OH_AudioCapturer_OnErrorCallback callback, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != RENDERER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetCapturerInterrupt error, invalid type input.");
    errorCallbackType_ = ERROR_CALLBACK_SEPERATED;
    capturerCallbacks_.onErrorCallback = callback;
    userData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetCapturerReadDataCallback(
    OH_AudioCapturer_OnReadDataCallback callback, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != RENDERER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetCapturerReadDataCallback error, invalid type input.");
    readDataCallbackType_ = READ_DATA_CALLBACK_WITH_RESULT;
    capturerCallbacks_.onReadDataCallback = callback;
    userData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetCapturerStreamEventCallback(
    OH_AudioCapturer_OnDeviceChangeCallback callback, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != RENDERER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetCapturerStreamEventCallback error, invalid type input.");
    streamEventCallbackType_ = STREAM_EVENT_CALLBACK_SEPERATED;
    capturerCallbacks_.onDeviceChangeCallback = callback;
    userData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetCapturerFastStatusChangeCallback(
    OH_AudioCapturer_OnFastStatusChange callback, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != RENDERER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetCapturerFastStatusChangeCallback Error, invalid type input");
    capturerFastStatusChangeCallback_ = callback;
    capturerFastStatusChangeUserData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetCapturerSensitiveRecordPermitCallback(
    OH_AudioCapturer_SensitiveRecordPermitCallback callback, void *userData)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != RENDERER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetCapturerSensitiveRecordPermitCallback Error, invalid type input");
    CHECK_AND_RETURN_RET_LOG(callback != nullptr, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetCapturerSensitiveRecordPermitCallback Error, callback is nullptr");
    sensitiveRecordPermitCallback_ = callback;
    sensitiveRecordPermitUserData_ = userData;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetCapturerLoopbackEffectEnabled(bool enabled)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ == CAPTURER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetCapturerLoopbackEffectEnabled error, invalid type input.");
    loopBackEffectEnabled_ = enabled;
    return AUDIOSTREAM_SUCCESS;
}

OH_AudioStream_Result OHAudioStreamBuilder::SetCellularRecordSecurityParams(const char* cellularRecordPhoneNum,
    const char* cellularRecordToken)
{
    CHECK_AND_RETURN_RET_LOG(streamType_ != RENDERER_TYPE, AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetCellularRecordSecurityParams error, invalid type input.");
    CHECK_AND_RETURN_RET_LOG(cellularRecordPhoneNum != nullptr && cellularRecordToken != nullptr,
        AUDIOSTREAM_ERROR_INVALID_PARAM,
        "SetCellularRecordSecurityParams error, cellularRecordPhoneNum or cellularRecordToken is nullptr.");
    cellularRecordPhoneNum_ = cellularRecordPhoneNum;
    cellularRecordToken_ = cellularRecordToken;
    return AUDIOSTREAM_SUCCESS;
}

}  // namespace AudioStandard
}  // namespace OHOS
