/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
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
#define LOG_TAG "NapiParamUtils"
#endif

#include "napi_param_utils.h"
#include "napi_audio_enum.h"
#include "audio_effect.h"
#include <unistd.h>
#include "securec.h"
#ifdef API_METRICS_ENABLE
#include "histogram_plugin_macros.h"
#endif

namespace OHOS {
namespace AudioStandard {
namespace {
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

void InitPlaybackCaptureConfig(AudioPlaybackCaptureConfig &config, uint32_t mode)
{
    config = AudioPlaybackCaptureConfig();
    auto &filterOptions = config.filterOptions;
    filterOptions.usageFilterMode = FilterMode::INCLUDE;
    filterOptions.pidFilterMode = FilterMode::INCLUDE;

    if (mode == PLAYBACK_CAPTURE_MODE_ONLY_VOIP) {
        filterOptions.usages.push_back(STREAM_USAGE_VOICE_COMMUNICATION);
        filterOptions.usages.push_back(STREAM_USAGE_VIDEO_COMMUNICATION);
        return;
    }
    filterOptions.usages.push_back(STREAM_USAGE_UNKNOWN);
    filterOptions.usages.push_back(STREAM_USAGE_MEDIA);
    filterOptions.usages.push_back(STREAM_USAGE_MUSIC);
    filterOptions.usages.push_back(STREAM_USAGE_MOVIE);
    filterOptions.usages.push_back(STREAM_USAGE_GAME);
    filterOptions.usages.push_back(STREAM_USAGE_AUDIOBOOK);
    if ((mode & PLAYBACK_CAPTURE_MODE_MEDIA) == 0) {
        filterOptions.usages.push_back(STREAM_USAGE_NAVIGATION);
        filterOptions.usages.push_back(STREAM_USAGE_ALARM);
        filterOptions.usages.push_back(STREAM_USAGE_NOTIFICATION);
        filterOptions.usages.push_back(STREAM_USAGE_VOICE_ASSISTANT);
    }

    if ((mode & PLAYBACK_CAPTURE_MODE_EXCLUDING_SELF) != 0) {
        filterOptions.pids.push_back(getpid());
        filterOptions.pidFilterMode = FilterMode::EXCLUDE;
    }
}
} // namespace

const std::vector<DeviceRole> DEVICE_ROLE_SET = {
    DEVICE_ROLE_NONE,
    INPUT_DEVICE,
    OUTPUT_DEVICE
};

const std::vector<DeviceType> DEVICE_TYPE_SET = {
    DEVICE_TYPE_NONE,
    DEVICE_TYPE_INVALID,
    DEVICE_TYPE_EARPIECE,
    DEVICE_TYPE_SPEAKER,
    DEVICE_TYPE_WIRED_HEADSET,
    DEVICE_TYPE_WIRED_HEADPHONES,
    DEVICE_TYPE_BLUETOOTH_SCO,
    DEVICE_TYPE_BLUETOOTH_A2DP,
    DEVICE_TYPE_BT_SPP,
    DEVICE_TYPE_NEARLINK_PORT,
    DEVICE_TYPE_MIC,
    DEVICE_TYPE_WAKEUP,
    DEVICE_TYPE_USB_HEADSET,
    DEVICE_TYPE_DP,
    DEVICE_TYPE_REMOTE_CAST,
    DEVICE_TYPE_USB_DEVICE,
    DEVICE_TYPE_HDMI,
    DEVICE_TYPE_LINE_DIGITAL,
    DEVICE_TYPE_REMOTE_DAUDIO,
    DEVICE_TYPE_USB_ARM_HEADSET,
    DEVICE_TYPE_FILE_SINK,
    DEVICE_TYPE_FILE_SOURCE,
    DEVICE_TYPE_EXTERN_CABLE,
    DEVICE_TYPE_HDMI,
    DEVICE_TYPE_ACCESSORY,
    DEVICE_TYPE_NEARLINK,
    DEVICE_TYPE_HEARING_AID,
    DEVICE_TYPE_WIRED_MICIN,
    DEVICE_TYPE_DEFAULT
};

napi_value NapiParamUtils::GetUndefinedValue(napi_env env)
{
    napi_value result {};
    napi_get_undefined(env, &result);
    return result;
}

napi_status NapiParamUtils::GetParam(const napi_env &env, napi_callback_info info, size_t &argc, napi_value *args)
{
    napi_value thisVar = nullptr;
    void *data;
    return napi_get_cb_info(env, info, &argc, args, &thisVar, &data);
}

napi_status NapiParamUtils::GetValueInt32(const napi_env &env, int32_t &value, napi_value in)
{
    napi_status status = napi_get_value_int32(env, in, &value);
    CHECK_AND_RETURN_RET(status == napi_ok, status);
    return status;
}

napi_status NapiParamUtils::SetValueInt32(const napi_env &env, const int32_t &value, napi_value &result)
{
    napi_status status = napi_create_int32(env, value, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueInt32 napi_create_int32 failed");
    return status;
}

napi_status NapiParamUtils::GetValueInt32(const napi_env &env, const std::string &fieldStr,
    int32_t &value, napi_value in)
{
    napi_value jsValue = nullptr;
    napi_status status = napi_get_named_property(env, in, fieldStr.c_str(), &jsValue);
    CHECK_AND_RETURN_RET(status == napi_ok, status);
    status = GetValueInt32(env, value, jsValue);
    return status;
}

napi_status NapiParamUtils::SetValueInt32(const napi_env &env, const std::string &fieldStr,
    const int32_t value, napi_value &result)
{
    napi_value jsValue = nullptr;
    napi_status status = SetValueInt32(env, value, jsValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueInt32 napi_create_int32 failed");
    status = napi_set_named_property(env, result, fieldStr.c_str(), jsValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueInt32 napi_create_int32 failed");
    return status;
}

napi_status NapiParamUtils::GetValueUInt32(const napi_env &env, uint32_t &value, napi_value in)
{
    napi_status status = napi_get_value_uint32(env, in, &value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetValueUInt32 napi_get_value_uint32 failed");
    return status;
}

napi_status NapiParamUtils::SetValueUInt32(const napi_env &env, const uint32_t &value, napi_value &result)
{
    napi_status status = napi_create_uint32(env, value, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueUInt32 napi_create_uint32 failed");
    return status;
}

napi_status NapiParamUtils::GetValueDouble(const napi_env &env, double &value, napi_value in)
{
    napi_status status = napi_get_value_double(env, in, &value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetValueDouble napi_get_value_double failed");
    return status;
}

napi_status NapiParamUtils::SetValueDouble(const napi_env &env, const double &value, napi_value &result)
{
    napi_status status = napi_create_double(env, value, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueDouble napi_create_double failed");
    return status;
}

napi_status NapiParamUtils::GetValueDouble(const napi_env &env, const std::string &fieldStr,
    double &value, napi_value in)
{
    napi_value jsValue = nullptr;
    napi_status status = napi_get_named_property(env, in, fieldStr.c_str(), &jsValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetValueDouble napi_get_named_property failed");
    status = GetValueDouble(env, value, jsValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetValueDouble failed");
    return status;
}

napi_status NapiParamUtils::SetValueDouble(const napi_env &env, const std::string &fieldStr,
    const double value, napi_value &result)
{
    napi_value jsValue = nullptr;
    napi_status status = SetValueDouble(env, value, jsValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueDouble SetValueDouble failed");
    status = napi_set_named_property(env, result, fieldStr.c_str(), jsValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueDouble napi_set_named_property failed");
    return status;
}

std::string NapiParamUtils::GetPropertyString(napi_env env, napi_value value, const std::string &fieldStr)
{
    std::string invalid = "";
    bool exist = false;
    napi_status status = napi_has_named_property(env, value, fieldStr.c_str(), &exist);
    if (status != napi_ok || !exist) {
        AUDIO_ERR_LOG("can not find %{public}s property", fieldStr.c_str());
        return invalid;
    }

    napi_value item = nullptr;
    if (napi_get_named_property(env, value, fieldStr.c_str(), &item) != napi_ok) {
        AUDIO_ERR_LOG("get %{public}s property fail", fieldStr.c_str());
        return invalid;
    }

    return GetStringArgument(env, item);
}

std::string NapiParamUtils::GetStringArgument(napi_env env, napi_value value)
{
    std::string strValue = "";
    size_t bufLength = 0;
    napi_status status = napi_get_value_string_utf8(env, value, nullptr, 0, &bufLength);
    if (status == napi_ok && bufLength > 0 && bufLength < PATH_MAX) {
        strValue.reserve(bufLength + 1);
        strValue.resize(bufLength);
        status = napi_get_value_string_utf8(env, value, strValue.data(), bufLength + 1, &bufLength);
        if (status == napi_ok) {
            AUDIO_DEBUG_LOG("argument = %{public}s", strValue.c_str());
        }
    }
    return strValue;
}

napi_status NapiParamUtils::SetValueString(const napi_env &env, const std::string &stringValue, napi_value &result)
{
    napi_status status = napi_create_string_utf8(env, stringValue.c_str(), NAPI_AUTO_LENGTH, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueString napi_create_string_utf8 failed");
    return status;
}

napi_status NapiParamUtils::SetValueString(const napi_env &env, const std::string &fieldStr,
    const std::string &stringValue, napi_value &result)
{
    napi_value value = nullptr;
    napi_status status = SetValueString(env, stringValue.c_str(), value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueString failed");
    status = napi_set_named_property(env, result, fieldStr.c_str(), value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueString napi_set_named_property failed");
    return status;
}

napi_status NapiParamUtils::GetValueBoolean(const napi_env &env, bool &boolValue, napi_value in)
{
    napi_status status = napi_get_value_bool(env, in, &boolValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetValueBoolean napi_get_boolean failed");
    return status;
}

napi_status NapiParamUtils::SetValueBoolean(const napi_env &env, const bool boolValue, napi_value &result)
{
    napi_status status = napi_get_boolean(env, boolValue, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueBoolean napi_get_boolean failed");
    return status;
}

napi_status NapiParamUtils::GetValueBoolean(const napi_env &env, const std::string &fieldStr,
    bool &boolValue, napi_value in)
{
    napi_value jsValue = nullptr;
    napi_status status = napi_get_named_property(env, in, fieldStr.c_str(), &jsValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetValueBoolean napi_get_named_property failed");
    status = GetValueBoolean(env, boolValue, jsValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetValueBoolean failed");
    return status;
}

napi_status NapiParamUtils::SetValueBoolean(const napi_env &env, const std::string &fieldStr,
    const bool boolValue, napi_value &result)
{
    napi_value value = nullptr;
    napi_status status = SetValueBoolean(env, boolValue, value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueBoolean SetValueBoolean failed");
    status = napi_set_named_property(env, result, fieldStr.c_str(), value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "napi_set_named_property failed");
    return status;
}

napi_status NapiParamUtils::GetValueInt64(const napi_env &env, int64_t &value, napi_value in)
{
    napi_status status = napi_get_value_int64(env, in, &value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetValueInt64 napi_get_value_int64 failed");
    return status;
}

napi_status NapiParamUtils::SetValueInt64(const napi_env &env, const int64_t &value, napi_value &result)
{
    napi_status status = napi_create_int64(env, value, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueInt64 napi_create_int64 failed");
    return status;
}

napi_status NapiParamUtils::GetValueInt64(const napi_env &env, const std::string &fieldStr,
    int64_t &value, napi_value in)
{
    napi_value jsValue = nullptr;
    napi_status status = napi_get_named_property(env, in, fieldStr.c_str(), &jsValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetValueInt64 napi_get_named_property failed");
    status = GetValueInt64(env, value, jsValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetValueInt64 failed");
    return status;
}

napi_status NapiParamUtils::SetValueInt64(const napi_env &env, const std::string &fieldStr,
    const int64_t value, napi_value &result)
{
    napi_value jsValue = nullptr;
    napi_status status = SetValueInt64(env, value, jsValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueInt64 failed");
    status = napi_set_named_property(env, result, fieldStr.c_str(), jsValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueInt64 napi_set_named_property failed");
    return status;
}

napi_status NapiParamUtils::GetArrayBuffer(const napi_env &env, void* &data, size_t &length, napi_value in)
{
    napi_status status = napi_get_arraybuffer_info(env, in, &data, &length);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetArrayBuffer napi_get_arraybuffer_info failed");
    return status;
}

napi_status NapiParamUtils::CreateArrayBuffer(const napi_env &env, const std::string &fieldStr, size_t bufferLen,
    uint8_t *bufferData, napi_value &result)
{
    napi_value value = nullptr;

    napi_status status = napi_create_arraybuffer(env, bufferLen, reinterpret_cast<void **>(&bufferData), &value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "napi_create_arraybuffer failed");
    status = napi_set_named_property(env, result, fieldStr.c_str(), value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "napi_set_named_property failed");

    return status;
}

napi_status NapiParamUtils::CreateArrayBuffer(const napi_env &env, const size_t bufferLen,
    const uint8_t *bufferData, napi_value &result)
{
    uint8_t *native = nullptr;
    napi_status status = napi_create_arraybuffer(env, bufferLen, reinterpret_cast<void **>(&native), &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "napi_create_arraybuffer failed");
    if (memcpy_s(native, bufferLen, bufferData, bufferLen)) {
        result = nullptr;
    }
    return status;
}

void NapiParamUtils::ConvertDeviceInfoToAudioDeviceDescriptor(
    std::shared_ptr<AudioDeviceDescriptor> audioDeviceDescriptor, const AudioDeviceDescriptor &deviceInfo)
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

napi_status NapiParamUtils::GetRendererOptions(const napi_env &env, AudioRendererOptions *opts, napi_value in)
{
    napi_value res = nullptr;

    napi_status status = napi_get_named_property(env, in, "rendererInfo", &res);
    if (status == napi_ok) {
        GetRendererInfo(env, &(opts->rendererInfo), res);
    }

    status = napi_get_named_property(env, in, "streamInfo", &res);
    if (status == napi_ok) {
        GetStreamInfo(env, &(opts->streamInfo), res);
    }

    status = napi_get_named_property(env, in, "originalAppIdInfo", &res);
    if (status == napi_ok) {
        GetAppInfo(env, &(opts->appInfo), res);
    }

    int32_t intValue = {};
    status = GetValueInt32(env, "privacyType", intValue, in);
    if (status == napi_ok) {
        opts->privacyType = static_cast<AudioPrivacyType>(intValue);
    }

    bool hasProperty = false;
    status = napi_has_named_property(env, in, "offloadAllowed", &hasProperty);
    if (status == napi_ok && hasProperty) {
        GetValueBoolean(env, "offloadAllowed", opts->rendererInfo.isOffloadAllowed, in);
#ifdef API_METRICS_ENABLE
        HISTOGRAM_BOOLEAN("AudioKit.AudioRouter.SetOffloadEnable.ApiCall", true);
#endif
    }
    bool hasKeepActiveOnSilence = false;
    napi_status hasStatus = napi_has_named_property(env, in, "keepActiveOnSilence", &hasKeepActiveOnSilence);
    if (hasStatus == napi_ok && hasKeepActiveOnSilence) {
        GetValueBoolean(env, "keepActiveOnSilence", opts->rendererInfo.keepActiveOnSilence, in);
    }
    return napi_ok;
}

napi_status NapiParamUtils::GetAppInfo(const napi_env &env, AppInfo *appInfo, napi_value in)
{
    napi_valuetype valueType = napi_undefined;
    napi_typeof(env, in, &valueType);
    CHECK_AND_RETURN_RET_LOG(valueType == napi_object, napi_invalid_arg,
        "GetAppInfo failed, valueType is not object");

    int32_t intValue = {0};
    napi_status status = GetValueInt32(env, "appUid", intValue, in);
    if (status == napi_ok) {
        appInfo->appUid = intValue;
    }

    status = GetValueInt32(env, "appPid", intValue, in);
    if (status == napi_ok) {
        appInfo->appPid = intValue;
    }

    napi_value res = nullptr;
    status = napi_get_named_property(env, in, "appTokenId", &res);
    if (status == napi_ok) {
        uint32_t uintValue = {0};
        status = GetValueUInt32(env, uintValue, res);
        if (status == napi_ok) {
            appInfo->appTokenId = uintValue;
        }
    }

    int64_t int64Value = {0};
    status = GetValueInt64(env, "appFullTokenId", int64Value, in);
    if (status == napi_ok) {
        CHECK_AND_RETURN_RET_LOG(int64Value >= 0, napi_invalid_arg, "appFullTokenId is invalid negative value");
        appInfo->appFullTokenId = static_cast<uint64_t>(int64Value);
    }

    return napi_ok;
}

napi_status NapiParamUtils::GetRendererInfo(const napi_env &env, AudioRendererInfo *rendererInfo, napi_value in)
{
    napi_valuetype valueType = napi_undefined;
    napi_typeof(env, in, &valueType);
    CHECK_AND_RETURN_RET_LOG(valueType == napi_object, napi_invalid_arg,
        "GetRendererInfo failed, vauleType is not object");

    int32_t intValue = {0};
    napi_status status = GetValueInt32(env, "content", intValue, in);
    if (status == napi_ok) {
        rendererInfo->contentType = static_cast<ContentType>(intValue);
    }

    status = GetValueInt32(env, "usage", intValue, in);
    if (status == napi_ok) {
        if (NapiAudioEnum::IsLegalInputArgumentStreamUsage(intValue)) {
            rendererInfo->streamUsage = static_cast<StreamUsage>(intValue);
        } else {
            rendererInfo->streamUsage = StreamUsage::STREAM_USAGE_INVALID;
        }
    }

    GetValueInt32(env, "rendererFlags", rendererInfo->rendererFlags, in);

    status = GetValueInt32(env, "volumeMode", intValue, in);
    if (status == napi_ok) {
        AUDIO_INFO_LOG("volume mode = %{public}d", intValue);
        if (NapiAudioEnum::IsLegalInputArgumentVolumeMode(intValue)) {
            rendererInfo->volumeMode = static_cast<AudioVolumeMode>(intValue);
        } else {
            AUDIO_INFO_LOG("AudioVolumeMode is invalid parameter");
            return napi_invalid_arg;
        }
    }

    return napi_ok;
}

napi_status NapiParamUtils::SetRendererInfo(const napi_env &env, const AudioRendererInfo &rendererInfo,
    napi_value &result)
{
    napi_status status = napi_create_object(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetRendererInfo napi_create_object failed");
    SetValueInt32(env, "content", static_cast<int32_t>(rendererInfo.contentType), result);
    SetValueInt32(env, "usage", static_cast<int32_t>(rendererInfo.streamUsage), result);
    SetValueInt32(env, "rendererFlags", rendererInfo.rendererFlags, result);
    SetValueInt32(env, "volumeMode", static_cast<int32_t>(rendererInfo.volumeMode), result);
    return napi_ok;
}

napi_status NapiParamUtils::ParseSamplingRate(const napi_env &env, AudioStreamInfo *streamInfo, napi_value in)
{
    int32_t intValue = {0};
    napi_status status = GetValueInt32(env, "samplingRate", intValue, in);
    // samplingRate is an optional field. If not present, keep default value and return napi_ok
    // to allow other fields in the same object to continue parsing
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, napi_ok, "samplingRate field not present");
#if !defined(ANDROID_PLATFORM) && !defined(IOS_PLATFORM)
    // Validate sample rate: 8000-384000, divisible by 10, or 11025
    constexpr int32_t SAMPLE_RATE_RESOLUTION_10 = 10;
    bool isValidRate = (intValue >= SAMPLE_RATE_8000 && intValue <= SAMPLE_RATE_384000 &&
        intValue % SAMPLE_RATE_RESOLUTION_10 == 0) || intValue == SAMPLE_RATE_11025;
    CHECK_AND_RETURN_RET_LOG(isValidRate, napi_generic_failure, "invalid samplingRate: %{public}d", intValue);
    // Check if it's a standard enum value
    bool isStandardEnum = false;
    for (const auto &rate : AUDIO_SUPPORTED_SAMPLING_RATES) {
        if (static_cast<int32_t>(rate) == intValue) {
            isStandardEnum = true;
            streamInfo->samplingRate = rate;
            break;
        }
    }

    // If not a standard enum value, treat as custom sample rate
    CHECK_AND_RETURN_RET(!isStandardEnum, napi_ok);
    streamInfo->samplingRate = SAMPLE_RATE_8000; // default fallback
    streamInfo->customSampleRate = static_cast<uint32_t>(intValue);
    AUDIO_INFO_LOG("custom sample rate: %{public}d", intValue);
#else
    if (intValue >= SAMPLE_RATE_8000 && intValue <= SAMPLE_RATE_384000) {
        streamInfo->samplingRate = static_cast<AudioSamplingRate>(intValue);
    } else {
        AUDIO_ERR_LOG("invalid samplingRate: %{public}d", intValue);
        return napi_generic_failure;
    }
#endif
    return napi_ok;
}

napi_status NapiParamUtils::GetStreamInfo(const napi_env &env, AudioStreamInfo *streamInfo, napi_value in)
{
    napi_status status = ParseSamplingRate(env, streamInfo, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetStreamInfo ParseSamplingRate failed");

    int32_t intValue = {0};
    status = GetValueInt32(env, "channels", intValue, in);
    if (status == napi_ok) {
        streamInfo->channels = static_cast<AudioChannel>(intValue);
    }

    status = GetValueInt32(env, "sampleFormat", intValue, in);
    if (status == napi_ok) {
        streamInfo->format = static_cast<OHOS::AudioStandard::AudioSampleFormat>(intValue);
    }

    status = GetValueInt32(env, "encodingType", intValue, in);
    if (status == napi_ok) {
        streamInfo->encoding = static_cast<AudioEncodingType>(intValue);
    }

    int64_t int64Value = 0;
    status = GetValueInt64(env, "channelLayout", int64Value, in);
    if (status == napi_ok) {
        streamInfo->channelLayout = static_cast<AudioChannelLayout>(int64Value);
    }

    return napi_ok;
}

napi_status NapiParamUtils::GetEcStreamInfo(const napi_env &env, AudioStreamInfo *ecStreamInfo, napi_value in)
{
    napi_status status = ParseSamplingRate(env, ecStreamInfo, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetEcStreamInfo ParseSamplingRate failed");
 
    int32_t intValue = {0};
    status = GetValueInt32(env, "channels", intValue, in);
    if (status == napi_ok) {
        ecStreamInfo->channels = static_cast<AudioChannel>(intValue);
    }
 
    status = GetValueInt32(env, "sampleFormat", intValue, in);
    if (status == napi_ok) {
        ecStreamInfo->format = static_cast<OHOS::AudioStandard::AudioSampleFormat>(intValue);
    }
 
    status = GetValueInt32(env, "encodingType", intValue, in);
    if (status == napi_ok) {
        ecStreamInfo->encoding = static_cast<AudioEncodingType>(intValue);
    }
 
    int64_t int64Value = 0;
    status = GetValueInt64(env, "channelLayout", int64Value, in);
    if (status == napi_ok) {
        ecStreamInfo->channelLayout = static_cast<AudioChannelLayout>(int64Value);
    }

    return napi_ok;
}

napi_status NapiParamUtils::GetMicInStreamInfo(const napi_env &env, AudioStreamInfo *micInStreamInfo, napi_value in)
{
    return GetEcStreamInfo(env, micInStreamInfo, in);
}

napi_status NapiParamUtils::SetStreamInfo(const napi_env &env, const AudioStreamInfo &streamInfo, napi_value &result)
{
    napi_status status = napi_create_object(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetStreamInfo napi_create_object failed");
    int32_t samplingRateValue = streamInfo.customSampleRate != 0 ?
        static_cast<int32_t>(streamInfo.customSampleRate) : static_cast<int32_t>(streamInfo.samplingRate);
    SetValueInt32(env, "samplingRate", samplingRateValue, result);
    SetValueInt32(env, "channels", static_cast<int32_t>(streamInfo.channels), result);
    SetValueInt32(env, "sampleFormat", static_cast<int32_t>(streamInfo.format), result);
    SetValueInt32(env, "encodingType", static_cast<int32_t>(streamInfo.encoding), result);
    SetValueInt64(env, "channelLayout", static_cast<uint64_t>(streamInfo.channelLayout), result);

    return napi_ok;
}

napi_status NapiParamUtils::SetTimeStampInfo(const napi_env &env, const Timestamp &timestamp, napi_value &result)
{
    napi_status status = napi_create_object(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetTimeStampInfo napi_create_object failed");
    status = SetValueInt64(env, "framePos", static_cast<int64_t>(timestamp.framePosition), result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set framePos SetValueInt64 failed");
    static const int64_t secToNano = 1000000000;
    int64_t time = timestamp.time.tv_sec * secToNano + timestamp.time.tv_nsec;
    status = SetValueInt64(env, "timestamp", time, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set timestamp SetValueInt64 failed");
    return napi_ok;
}

napi_status NapiParamUtils::SetValueInt32Element(const napi_env &env, const std::string &fieldStr,
    const std::vector<int32_t> &values, napi_value &result)
{
    napi_value jsValues = nullptr;
    napi_status status = napi_create_array_with_length(env, values.size(), &jsValues);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueInt32Element napi_create_array_with_length failed");
    size_t count = 0;
    for (const auto &value : values) {
        napi_value jsValue = nullptr;
        status = SetValueInt32(env, value, jsValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueInt32Element SetValueInt32 failed");
        status = napi_set_element(env, jsValues, count, jsValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueInt32Element napi_set_element failed");
        count++;
    }
    status = napi_set_named_property(env, result, fieldStr.c_str(), jsValues);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueInt32Element napi_set_named_property failed");
    return status;
}

napi_status NapiParamUtils::ToJsAudioStreamInfo(const napi_env &env,
    const AudioStreamInfo &info, napi_value &result)
{
    napi_status status = napi_create_object(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ToJsAudioStreamInfo napi_create_object failed");

    napi_value value = nullptr;

    // samplingRate: return customSampleRate if set, otherwise return samplingRate enum value
    int32_t samplingRateValue = info.customSampleRate != 0 ?
        static_cast<int32_t>(info.customSampleRate) : static_cast<int32_t>(info.samplingRate);
    status = napi_create_int32(env, samplingRateValue, &value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Create samplingRate failed");
    status = napi_set_named_property(env, result, "samplingRate", value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set samplingRate failed");

    // encoding
    status = napi_create_int32(env, static_cast<int32_t>(info.encoding), &value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Create encoding failed");
    status = napi_set_named_property(env, result, "encoding", value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set encoding failed");

    // format
    status = napi_create_int32(env, static_cast<int32_t>(info.format), &value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Create format failed");
    status = napi_set_named_property(env, result, "format", value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set format failed");

    // channels
    status = napi_create_int32(env, static_cast<int32_t>(info.channels), &value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Create channels failed");
    status = napi_set_named_property(env, result, "channels", value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set channels failed");

    // channelLayout
    status = napi_create_int32(env, static_cast<int64_t>(info.channelLayout), &value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Create channelLayout failed");
    status = napi_set_named_property(env, result, "channelLayout", value);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set channelLayout failed");

    return napi_ok;
}

napi_status NapiParamUtils::ToJsAudioStreamInfosArray(const napi_env &env,
    const std::list<AudioStreamInfo> &capabilities, napi_value &result)
{
    napi_status status = napi_create_array_with_length(env, capabilities.size(), &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Create capabilities array failed");

    uint32_t index = 0;
    for (const auto &audioStreamInfo : capabilities) {
        napi_value jsAudioStreamInfo = nullptr;
        status = ToJsAudioStreamInfo(env, audioStreamInfo, jsAudioStreamInfo);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ToJsAudioStreamInfo failed");

        status = napi_set_element(env, result, index++, jsAudioStreamInfo);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set capabilities element failed");
    }

    return napi_ok;
}

napi_status NapiParamUtils::SetJsAudioStreamInfos(const napi_env &env,
    const std::list<AudioStreamInfo> &capabilities, napi_value &result)
{
    napi_value jsAudioStreamInfos = nullptr;
    napi_status status = ToJsAudioStreamInfosArray(env, capabilities, jsAudioStreamInfos);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ToJsAudioStreamInfosArray failed");

    status = napi_set_named_property(env, result, "capabilities", jsAudioStreamInfos);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set capabilities property failed");

    return napi_ok;
}

napi_status NapiParamUtils::SetDeviceDescriptor(const napi_env &env, const AudioDeviceDescriptor &deviceInfo,
    napi_value &result)
{
    napi_status status = napi_create_object(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetDeviceDescriptor napi_create_object failed");
    SetValueInt32(env, "deviceRole", static_cast<int32_t>(deviceInfo.deviceRole_), result);
    SetValueInt32(env, "deviceType", static_cast<int32_t>(deviceInfo.deviceType_), result);
    SetValueInt32(env, "id", static_cast<int32_t>(deviceInfo.deviceId_), result);
    SetValueString(env, "name", deviceInfo.deviceName_, result);
    SetValueString(env, "address", deviceInfo.macAddress_, result);
    SetValueString(env, "networkId", deviceInfo.networkId_, result);
    SetValueInt32(env, "dmDeviceType", static_cast<int32_t>(deviceInfo.dmDeviceType_), result);
    SetValueString(env, "displayName", deviceInfo.displayName_, result);
    SetValueString(env, "model", deviceInfo.model_, result);
    SetValueInt32(env, "interruptGroupId", static_cast<int32_t>(deviceInfo.interruptGroupId_), result);
    SetValueInt32(env, "volumeGroupId", static_cast<int32_t>(deviceInfo.volumeGroupId_), result);
    SetValueString(env, "dmDeviceInfo", deviceInfo.dmDeviceInfo_, result);
    // A descriptor that was just created may not have the cached flag computed yet, so the
    // capability is derived on demand instead of trusting the field alone.
    SetValueBoolean(env, "isSupportSplitCastMode", deviceInfo.isSupportSplit_ || deviceInfo.IsSplitSupported(), result);

    napi_value value = nullptr;
    napi_value sampleRates;
    napi_create_array_with_length(env, deviceInfo.GetDeviceStreamInfo().samplingRate.size(), &sampleRates);
    size_t count = 0;
    for (const auto &samplingRate : deviceInfo.GetDeviceStreamInfo().samplingRate) {
        napi_create_int32(env, samplingRate, &value);
        napi_set_element(env, sampleRates, count, value);
        count++;
    }
    napi_set_named_property(env, result, "sampleRates", sampleRates);

    napi_value channelCounts;
    std::set<AudioChannel> channelSet = deviceInfo.GetDeviceStreamInfo().GetChannels();
    napi_create_array_with_length(env, channelSet.size(), &channelCounts);
    count = 0;
    for (const auto &channels : channelSet) {
        napi_create_int32(env, channels, &value);
        napi_set_element(env, channelCounts, count, value);
        count++;
    }
    napi_set_named_property(env, result, "channelCounts", channelCounts);

    SetValueInt32Element(env, "channelMasks", {deviceInfo.channelMasks_}, result);
    SetValueInt32Element(env, "channelIndexMasks", {deviceInfo.channelIndexMasks_}, result);
    SetValueInt32Element(env, "encodingTypes", {deviceInfo.GetDeviceStreamInfo().encoding}, result);
    SetValueBoolean(env, "spatializationSupported", deviceInfo.spatializationSupported_, result);
    SetValueBoolean(env, "highQualityRecordingSupported", deviceInfo.highQualityRecordingSupported_, result);
    SetValueBoolean(env, "isUnidirectional", deviceInfo.isUnidirectional_, result);

    status = SetJsAudioStreamInfos(env, deviceInfo.capabilities_, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set capabilities property failed");
    return napi_ok;
}

napi_status NapiParamUtils::SetDeviceDescriptors(const napi_env &env,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescriptors, napi_value &result)
{
    napi_status status = napi_create_array_with_length(env, deviceDescriptors.size(), &result);
    for (size_t i = 0; i < deviceDescriptors.size(); i++) {
        if (deviceDescriptors[i] != nullptr) {
            napi_value valueParam = nullptr;
            SetDeviceDescriptor(env, deviceDescriptors[i], valueParam);
            napi_set_element(env, result, i, valueParam);
        }
    }
    return status;
}

napi_status NapiParamUtils::SetAudioSpatialEnabledStateForDevice(const napi_env &env,
    const AudioSpatialEnabledStateForDevice audioSpatialEnabledStateForDevice, napi_value &result)
{
    (void)napi_create_object(env, &result);
    napi_value jsArray;
    napi_status ret =
        NapiParamUtils::SetDeviceDescriptor(env, audioSpatialEnabledStateForDevice.deviceDescriptor, jsArray);
    CHECK_AND_RETURN_RET_LOG(ret == napi_ok, ret, "Set Device Descriptor fail");
    napi_set_named_property(env, result, "deviceDescriptor", jsArray);

    NapiParamUtils::SetValueBoolean(env, "enabled", audioSpatialEnabledStateForDevice.enabled, result);
    return napi_ok;
}

napi_status NapiParamUtils::SetPersonalizedSpatialEnabledStateForDevice(const napi_env &env,
    const AudioPersonalizedSpatialEnabledChangeForAnyDevice personalizedSpatialEnabledStateForDevice,
    napi_value &result)
{
    (void)napi_create_object(env, &result);
    napi_value jsArray;
    napi_status ret =
        NapiParamUtils::SetDeviceDescriptor(env, personalizedSpatialEnabledStateForDevice.deviceDescriptor, jsArray);
    CHECK_AND_RETURN_RET_LOG(ret == napi_ok, ret, "Set Device Descriptor fail");
    napi_set_named_property(env, result, "deviceDescriptor", jsArray);

    NapiParamUtils::SetValueBoolean(env, "enabled", personalizedSpatialEnabledStateForDevice.enabled, result);
    return napi_ok;
}

napi_status NapiParamUtils::SetValueDeviceInfo(const napi_env &env, const AudioDeviceDescriptor &deviceInfo,
    napi_value &result)
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescriptors;
    std::shared_ptr<AudioDeviceDescriptor> audioDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>();
    CHECK_AND_RETURN_RET_LOG(audioDeviceDescriptor != nullptr, napi_generic_failure,
        "audioDeviceDescriptor malloc failed");
    ConvertDeviceInfoToAudioDeviceDescriptor(audioDeviceDescriptor, deviceInfo);
    deviceDescriptors.push_back(std::move(audioDeviceDescriptor));
    SetDeviceDescriptors(env, deviceDescriptors, result);
    return napi_ok;
}

napi_status NapiParamUtils::SetInterruptEvent(const napi_env &env, const InterruptEvent &interruptEvent,
    napi_value &result)
{
    napi_create_object(env, &result);
    SetValueInt32(env, "eventType", static_cast<int32_t>(interruptEvent.eventType), result);
    SetValueInt32(env, "forceType", static_cast<int32_t>(interruptEvent.forceType), result);
    SetValueInt32(env, "hintType", static_cast<int32_t>(interruptEvent.hintType), result);
    return napi_ok;
}

napi_status NapiParamUtils::SetNativeAudioRendererDataInfo(const napi_env &env,
    const AudioRendererDataInfo &audioRendererDataInfo, napi_value &result)
{
    napi_status status = napi_create_object(env, &result);

    SetValueInt32(env, "flag", static_cast<int32_t>(audioRendererDataInfo.flag), result);
    CreateArrayBuffer(env, "buffer", audioRendererDataInfo.flag, audioRendererDataInfo.buffer, result);

    return status;
}

napi_status NapiParamUtils::GetCapturerInfo(const napi_env &env, AudioCapturerInfo *capturerInfo, napi_value in)
{
    int32_t intValue = {0};
    napi_status status = NapiParamUtils::GetValueInt32(env, "source", intValue, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetCapturerInfo GetValueInt32 source failed");
    CHECK_AND_RETURN_RET_LOG(NapiAudioEnum::IsLegalCapturerType(intValue),
        napi_generic_failure, "Invailed captureType");
    capturerInfo->sourceType = static_cast<SourceType>(intValue);

    status = NapiParamUtils::GetValueInt32(env, "capturerFlags", capturerInfo->capturerFlags, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetCapturerInfo GetValueInt32 capturerFlags failed");
    return status;
}

napi_status NapiParamUtils::SetCapturerInfo(const napi_env &env,
    const AudioCapturerInfo &capturerInfo, napi_value &result)
{
    napi_status status = napi_create_object(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetCapturerInfo napi_create_object failed");
    SetValueInt32(env, "source", static_cast<int32_t>(capturerInfo.sourceType), result);
    SetValueInt32(env, "capturerFlags", static_cast<int32_t>(capturerInfo.capturerFlags), result);

    return napi_ok;
}

napi_status NapiParamUtils::GetCaptureFilterOptionsVector(const napi_env &env,
    CaptureFilterOptions *filterOptions, napi_value in)
{
    napi_value usagesValue = nullptr;
    napi_status status = napi_get_named_property(env, in, "usages", &usagesValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, napi_ok, "GetUsages failed");

    uint32_t arrayLen = 0;
    napi_get_array_length(env, usagesValue, &arrayLen);

    if (arrayLen == 0) {
        filterOptions->usages = {};
        AUDIO_INFO_LOG("ParseCaptureFilterOptions get empty usage");
        return napi_ok;
    }

    for (size_t i = 0; i < static_cast<size_t>(arrayLen); i++) {
        napi_value element;
        if (napi_get_element(env, usagesValue, i, &element) == napi_ok) {
            int32_t val = {0};
            napi_get_value_int32(env, element, &val);
            filterOptions->usages.emplace_back(static_cast<StreamUsage>(val));
        }
    }

    return napi_ok;
}

napi_status NapiParamUtils::GetPlaybackCaptureConfig(const napi_env &env,
    AudioPlaybackCaptureConfig *captureConfig, napi_value in)
{
    napi_value res = nullptr;
    bool hasFilterOptions = false;
    napi_status status = napi_has_named_property(env, in, "filterOptions", &hasFilterOptions);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetPlaybackCaptureConfig has filterOptions failed");
    if (!hasFilterOptions) {
        AUDIO_INFO_LOG("ParsePlaybackCaptureConfig, without filterOptions");
        return napi_ok;
    }

    status = napi_get_named_property(env, in, "filterOptions", &res);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetPlaybackCaptureConfig get filterOptions failed");
    return GetCaptureFilterOptionsVector(env, &(captureConfig->filterOptions), res);
}

static napi_status GetPlaybackCaptureMode(const napi_env &env, AudioCapturerOptions *opts, napi_value in)
{
    bool hasPlaybackCaptureMode = false;
    napi_status status = napi_has_named_property(env, in, "playbackCaptureMode", &hasPlaybackCaptureMode);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetPlaybackCaptureMode has playbackCaptureMode failed");
    if (!hasPlaybackCaptureMode) {
        AUDIO_INFO_LOG("ParseCapturerOptions, without playbackCaptureMode");
        return napi_ok;
    }

    napi_value modeValue = nullptr;
    status = napi_get_named_property(env, in, "playbackCaptureMode", &modeValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetPlaybackCaptureMode get playbackCaptureMode failed");

    int32_t mode = 0;
    status = NapiParamUtils::GetValueInt32(env, mode, modeValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetPlaybackCaptureMode parse mode failed");
    CHECK_AND_RETURN_RET_LOG(mode >= 0 && IsValidPlaybackCaptureMode(static_cast<uint32_t>(mode)),
        napi_generic_failure, "Invalid playbackCaptureMode");

    opts->capturerInfo.sourceType = SOURCE_TYPE_PLAYBACK_CAPTURE;
    InitPlaybackCaptureConfig(opts->playbackCaptureConfig, static_cast<uint32_t>(mode));
    opts->staticPlaybackCaptureConfig.isModernInnerCapturer = true;
    opts->staticPlaybackCaptureConfig.playbackCaptureMode = mode;
    bool hasPlaybackCaptureUid = false;
    status = napi_has_named_property(env, in, "playbackCaptureUid", &hasPlaybackCaptureUid);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetPlaybackCaptureMode has playbackCaptureUid failed");
    if (!hasPlaybackCaptureUid) {
        AUDIO_INFO_LOG("ParseCapturerOptions, without playbackCaptureUid");
        return napi_ok;
    }
    napi_value uidValue = nullptr;
    status = napi_get_named_property(env, in, "playbackCaptureUid", &uidValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetPlaybackCaptureMode get playbackCaptureUid failed");

    int32_t uid = PLAYBACKCAPTURER_RECORD_ALL;
    status = NapiParamUtils::GetValueInt32(env, uid, uidValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetPlaybackCaptureMode parse uid failed");
    opts->playbackCaptureConfig.filterOptions.playbackCaptureUid = uid;
    return napi_ok;
}

static napi_status GetPlaybackCaptureConfigOptions(const napi_env &env, AudioCapturerOptions *opts, napi_value in)
{
    napi_value result = nullptr;
    bool hasPlaybackCaptureConfig = false;
    napi_status status = napi_has_named_property(env, in, "playbackCaptureConfig", &hasPlaybackCaptureConfig);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Parse playbackCaptureConfig failed");
    if (!hasPlaybackCaptureConfig) {
        AUDIO_INFO_LOG("ParseCapturerOptions, without playbackCaptureConfig");
        return napi_ok;
    }

    status = napi_get_named_property(env, in, "playbackCaptureConfig", &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get playbackCaptureConfig failed");
    status = NapiParamUtils::GetPlaybackCaptureConfig(env, &(opts->playbackCaptureConfig), result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ParsePlaybackCaptureConfig failed");
    return napi_ok;
}

napi_status NapiParamUtils::GetCapturerSubStreamOptions(
    const napi_env &env, AudioCapturerOptions *opts, napi_value in)
{
    napi_value result = nullptr;
    napi_status status = napi_ok;

    if (napi_get_named_property(env, in, "processedStreamInfo", &result) == napi_ok) {
        status = GetStreamInfo(env, &(opts->streamInfo), result);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ParseProcessedStreamInfo failed");
        CHECK_AND_RETURN_RET_LOG(opts->streamInfo.customSampleRate == 0, napi_generic_failure,
            "processedStreamInfo does not support custom sample rate");
    } else {
        AUDIO_INFO_LOG("ParseCapturerOptions, without processedStreamInfo");
    }

    if (napi_get_named_property(env, in, "micInStreamInfo", &result) == napi_ok) {
        AudioStreamInfo *targetMicInStreamInfo = &(opts->micInStreamInfo);
        if (opts->capturerInfo.sourceType == SOURCE_TYPE_UNPROCESSED_VOICE_ASSISTANT) {
            targetMicInStreamInfo = &(opts->streamInfo);
            AUDIO_INFO_LOG("ParseCapturerOptions, sourceType is UNPROCESSED_VOICE_ASSISTANT, "
                "micInStreamInfo is mapped to streamInfo");
        }
        status = GetMicInStreamInfo(env, targetMicInStreamInfo, result);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ParseMicInStreamInfo failed");
        CHECK_AND_RETURN_RET_LOG(targetMicInStreamInfo->customSampleRate == 0, napi_generic_failure,
            "micInStreamInfo does not support custom sample rate");
    } else {
        AUDIO_INFO_LOG("ParseCapturerOptions, without micInStreamInfo");
    }

    if (napi_get_named_property(env, in, "ecStreamInfo", &result) == napi_ok) {
        status = GetEcStreamInfo(env, &(opts->ecStreamInfo), result);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ParseEcStreamInfo failed");
        CHECK_AND_RETURN_RET_LOG(opts->ecStreamInfo.customSampleRate == 0, napi_generic_failure,
            "ecStreamInfo does not support custom sample rate");
    } else {
        AUDIO_INFO_LOG("ParseCapturerOptions, without ecStreamInfo");
    }

    status = GetPlaybackCaptureConfigOptions(env, opts, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ParsePlaybackCaptureConfig failed");

    return napi_ok;
}

static napi_status GetPreferredInputDevice(const napi_env &env, AudioCapturerOptions *opts, napi_value in)
{
    bool hasPreferredInputDevice = false;
    napi_status status = napi_has_named_property(env, in, "preferredInputDevice", &hasPreferredInputDevice);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "has preferInputDevice failed");
    if (!hasPreferredInputDevice) {
        AUDIO_INFO_LOG("ParseCapturerOptions, without preferredInputDevice");
        return napi_ok;
    }

    napi_value result = nullptr;
    status = napi_get_named_property(env, in, "preferredInputDevice", &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get preferInputDevice failed");
    auto device = std::make_shared<AudioDeviceDescriptor>();
    bool argTransFlag = false;
    status = NapiParamUtils::GetAudioDeviceDescriptor(env, device, argTransFlag, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Parse PreferInputDevice failed");
    CHECK_AND_RETURN_RET_LOG(argTransFlag, napi_generic_failure, "PreferInputDevice argTransFlag is false");
    opts->preferredInputDevice = device;
    return napi_ok;
}

napi_status NapiParamUtils::GetCapturerOptions(const napi_env &env, AudioCapturerOptions *opts, napi_value in)
{
    napi_value result = nullptr;
    napi_status status = napi_get_named_property(env, in, "streamInfo", &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get streamInfo name failed");

    status = GetStreamInfo(env, &(opts->streamInfo), result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ParseStreamInfo failed");
    CHECK_AND_RETURN_RET_LOG(opts->streamInfo.customSampleRate == 0, napi_generic_failure,
        "streamInfo does not support custom sample rate");

    status = napi_get_named_property(env, in, "capturerInfo", &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get capturerInfo name failed");

    status = GetCapturerInfo(env, &(opts->capturerInfo), result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ParseCapturerInfo failed");

    status = GetPreferredInputDevice(env, opts, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Parse preferredInputDevice failed");

    status = GetCapturerSubStreamOptions(env, opts, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ParseCapturerSubStreamOptions failed");

    status = GetActualUsingTokenId(env, opts, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ParseActualUsingTokenId failed");

    return GetPlaybackCaptureMode(env, opts, in);
}

napi_status NapiParamUtils::GetCapturerMicInConfig(const napi_env &env, AudioCapturerOptions *opts, napi_value in)
{
    napi_value result = nullptr;
    napi_status status = napi_get_named_property(env, in, "capturerInfo", &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get capturerInfo name failed");

    status = GetCapturerInfo(env, &(opts->capturerInfo), result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ParseCapturerInfo failed");

    status = GetPreferredInputDevice(env, opts, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Parse preferredInputDevice failed");

    status = GetCapturerSubStreamOptions(env, opts, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ParseCapturerSubStreamOptions failed");

    status = GetActualUsingTokenId(env, opts, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ParseActualUsingTokenId failed");

    return napi_ok;
}

napi_status NapiParamUtils::GetActualUsingTokenId(const napi_env &env, AudioCapturerOptions *opts, napi_value in)
{
    bool hasActualUsingTokenId = false;
    napi_status status = napi_has_named_property(env, in, "actualUsingTokenId", &hasActualUsingTokenId);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "has actualUsingTokenId failed");
    if (hasActualUsingTokenId) {
        napi_value tokenIdValue = nullptr;
        status = napi_get_named_property(env, in, "actualUsingTokenId", &tokenIdValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get actualUsingTokenId failed");
        int32_t signedTokenId = 0;
        status = NapiParamUtils::GetValueInt32(env, signedTokenId, tokenIdValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "parse actualUsingTokenId failed");
        CHECK_AND_RETURN_RET_LOG(signedTokenId >= 0, napi_invalid_arg,
            "actualUsingTokenId must not be negative");
        opts->actualUsingTokenId = static_cast<uint32_t>(signedTokenId);
    }
    return napi_ok;
}

napi_status NapiParamUtils::SetAudioCapturerChangeInfoDescriptors(const napi_env &env,
    const AudioCapturerChangeInfo &changeInfo, napi_value &result)
{
    napi_status status = napi_create_object(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "audioDeviceDescriptor malloc failed");
    SetValueInt32(env, "streamId", changeInfo.sessionId, result);
    SetValueInt32(env, "clientUid", changeInfo.clientUID, result);
    SetValueInt32(env, "capturerState", static_cast<int32_t>(changeInfo.capturerState), result);
    SetValueBoolean(env, "muted", changeInfo.muted, result);

    napi_value jsCapInfoObj = nullptr;
    SetCapturerInfo(env, changeInfo.capturerInfo, jsCapInfoObj);
    napi_set_named_property(env, result, "capturerInfo", jsCapInfoObj);

    napi_value deviceInfo = nullptr;
    SetValueDeviceInfo(env, changeInfo.inputDeviceInfo, deviceInfo);
    napi_set_named_property(env, result, "deviceDescriptors", deviceInfo);
    return status;
}

napi_status NapiParamUtils::SetMicrophoneDescriptor(const napi_env &env, const sptr<MicrophoneDescriptor> &micDesc,
    napi_value &result)
{
    napi_create_object(env, &result);
    napi_value jsPositionObj = nullptr;
    napi_value jsOrientationObj = nullptr;

    SetValueInt32(env, "id", micDesc->micId_, result);
    SetValueInt32(env, "deviceType", static_cast<int32_t>(micDesc->deviceType_), result);
    SetValueInt32(env, "groupId", micDesc->groupId_, result);
    SetValueInt32(env, "sensitivity", micDesc->sensitivity_, result);
    napi_create_object(env, &jsPositionObj);
    SetValueDouble(env, "x", micDesc->position_.x, jsPositionObj);
    SetValueDouble(env, "y", micDesc->position_.y, jsPositionObj);
    SetValueDouble(env, "z", micDesc->position_.z, jsPositionObj);
    napi_set_named_property(env, result, "position", jsPositionObj);

    napi_create_object(env, &jsOrientationObj);
    SetValueDouble(env, "x", micDesc->orientation_.x, jsOrientationObj);
    SetValueDouble(env, "y", micDesc->orientation_.y, jsOrientationObj);
    SetValueDouble(env, "z", micDesc->orientation_.z, jsOrientationObj);
    napi_set_named_property(env, result, "orientation", jsOrientationObj);
    return napi_ok;
}

napi_status NapiParamUtils::SetMicrophoneDescriptors(const napi_env &env,
    const std::vector<sptr<MicrophoneDescriptor>> &micDescs, napi_value &result)
{
    napi_status status = napi_create_array_with_length(env, micDescs.size(), &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "audioDeviceDescriptor malloc failed");
    int32_t index = 0;
    for (const auto &micDesc : micDescs) {
        napi_value valueParam = nullptr;
        SetMicrophoneDescriptor(env, micDesc, valueParam);
        napi_set_element(env, result, index, valueParam);
        index++;
    }
    return status;
}

napi_status NapiParamUtils::SetValueMicStateChange(const napi_env &env, const MicStateChangeEvent &micStateChangeEvent,
    napi_value &result)
{
    napi_create_object(env, &result);
    NapiParamUtils::SetValueBoolean(env, "mute", micStateChangeEvent.mute, result);
    return napi_ok;
}

napi_status NapiParamUtils::SetValueSystemRecordControllerChangeInfo(const napi_env &env,
    const SystemRecordControllerChangeInfo &changeInfo, napi_value &result)
{
    napi_status status = napi_create_object(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "napi_create_object failed");
    status = NapiParamUtils::SetValueBoolean(env, "enabled", changeInfo.enabled, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueBoolean failed");
    status = NapiParamUtils::SetValueInt32(env, "uid", changeInfo.uid, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueInt32 failed");
    status = NapiParamUtils::SetValueInt32(env, "sourceType", static_cast<int32_t>(changeInfo.sourceType), result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueInt32 failed");
    return status;
}

napi_status NapiParamUtils::SetVolumeGroupInfos(const napi_env &env,
    const std::vector<sptr<VolumeGroupInfo>> &volumeGroupInfos, napi_value &result)
{
    napi_value valueParam = nullptr;
    napi_status status = napi_create_array_with_length(env, volumeGroupInfos.size(), &result);
    for (size_t i = 0; i < volumeGroupInfos.size(); i++) {
        if (volumeGroupInfos[i] != nullptr) {
            (void)napi_create_object(env, &valueParam);
            SetValueString(env, "networkId", static_cast<std::string>(
                volumeGroupInfos[i]->networkId_), valueParam);
            SetValueInt32(env, "groupId", static_cast<int32_t>(
                volumeGroupInfos[i]->volumeGroupId_), valueParam);
            SetValueInt32(env, "mappingId", static_cast<int32_t>(
                volumeGroupInfos[i]->mappingId_), valueParam);
            SetValueString(env, "groupName", static_cast<std::string>(
                volumeGroupInfos[i]->groupName_), valueParam);
            SetValueInt32(env, "ConnectType", static_cast<int32_t>(
                volumeGroupInfos[i]->connectType_), valueParam);
            napi_set_element(env, result, i, valueParam);
        }
    }
    return status;
}

napi_status NapiParamUtils::SetValueVolumeEvent(const napi_env& env, const VolumeEvent &volumeEvent,
    napi_value &result)
{
    napi_create_object(env, &result);
    SetValueInt32(env, "volumeType",
        NapiAudioEnum::GetJsAudioVolumeType(static_cast<AudioStreamType>(volumeEvent.volumeType)), result);
    SetValueInt32(env, "volume", static_cast<int32_t>(volumeEvent.volume), result);
    SetValueBoolean(env, "updateUi", volumeEvent.updateUi, result);
    SetValueInt32(env, "volumeGroupId", volumeEvent.volumeGroupId, result);
    SetValueString(env, "networkId", volumeEvent.networkId, result);
    SetValueInt32(env, "volumeMode",
        NapiAudioEnum::GetJsAudioVolumeMode(static_cast<AudioVolumeMode>(volumeEvent.volumeMode)), result);
    SetValueInt32(env, "percentage", static_cast<int32_t>(volumeEvent.volumeDegree), result);
    SetValueInt32(env, "appUid", volumeEvent.appUid, result);
    return napi_ok;
}

napi_status NapiParamUtils::SetValueStreamVolumeEvent(const napi_env& env,
    const StreamVolumeEvent &volumeEvent, napi_value &result)
{
    napi_status status = napi_ok;
    napi_create_object(env, &result);
    SetValueInt32(env, "streamUsage",
        NapiAudioEnum::GetJsStreamUsage(volumeEvent.streamUsage), result);
    SetValueInt32(env, "volume", volumeEvent.volume, result);
    SetValueBoolean(env, "updateUi", volumeEvent.updateUi, result);
    SetValueInt32(env, "previousVolume", volumeEvent.previousVolume, result);

    return status;
}

napi_status NapiParamUtils::SetValueStreamUsageArray(const napi_env& env,
    const std::vector<StreamUsage> streamUsageArray, napi_value &result)
{
    size_t streamUsageNum = streamUsageArray.size();
    napi_create_array(env, &result);
    napi_status status = napi_ok;
    for (size_t idx = 0; idx < streamUsageNum; idx++) {
        napi_value jsValue;
        status = napi_create_int32(env, NapiAudioEnum::GetJsStreamUsage(streamUsageArray[idx]), &jsValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueStreamUsageArray napi_create_int32 failed");
        status = napi_set_element(env, result, idx, jsValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueStreamUsageArray napi_set_element failed");
    }
    return status;
}

napi_status NapiParamUtils::SetValueAudioVolumeTypeArray(const napi_env& env,
    const std::vector<AudioVolumeType> volumeTypeArray, napi_value &result)
{
    size_t volumeTypeNum = volumeTypeArray.size();
    napi_create_array(env, &result);
    napi_status status = napi_ok;
    for (size_t idx = 0; idx < volumeTypeNum; idx++) {
        napi_value jsValue;
        status = napi_create_int32(env, NapiAudioEnum::GetJsAudioVolumeType(volumeTypeArray[idx]), &jsValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueAudioVolumeTypeArray napi_create_int32 failed");
        status = napi_set_element(env, result, idx, jsValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueAudioVolumeTypeArray napi_set_element failed");
    }
    return status;
}

napi_status NapiParamUtils::GetAudioDeviceDescriptor(const napi_env &env,
    std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, bool &argTransFlag, napi_value in)
{
    int32_t intValue = 0;
    bool boolValue = false;
    argTransFlag = true;
    bool hasDeviceRole = true;
    bool hasNetworkId = true;
    napi_status status = napi_has_named_property(env, in, "deviceRole", &hasDeviceRole);
    status = napi_has_named_property(env, in, "networkId", &hasNetworkId);
    if (!hasDeviceRole || !hasNetworkId) {
        argTransFlag = false;
        return status;
    }

    CHECK_AND_RETURN_RET_LOG(selectedAudioDevice != nullptr, status, "selectedAudioDevice is nullptr");
    status = GetValueInt32(env, "deviceRole", intValue, in);
    if (status == napi_ok) {
        if (std::find(DEVICE_ROLE_SET.begin(), DEVICE_ROLE_SET.end(), intValue) == DEVICE_ROLE_SET.end()) {
            argTransFlag = false;
            return status;
        }
        selectedAudioDevice->deviceRole_ = static_cast<DeviceRole>(intValue);
    }

    status = GetValueInt32(env, "deviceType", intValue, in);
    if (status == napi_ok) {
        if (std::find(DEVICE_TYPE_SET.begin(), DEVICE_TYPE_SET.end(), intValue) == DEVICE_TYPE_SET.end()) {
            argTransFlag = false;
            return status;
        }
        selectedAudioDevice->deviceType_ = static_cast<DeviceType>(intValue);
    }

    selectedAudioDevice->networkId_ = GetPropertyString(env, in, "networkId");
    selectedAudioDevice->deviceName_ = GetPropertyString(env, in, "name");

    if (GetValueInt32(env, "dmDeviceType", intValue, in) == napi_ok) {
        selectedAudioDevice->dmDeviceType_ = static_cast<uint16_t>(intValue);
    }
    selectedAudioDevice->displayName_ = GetPropertyString(env, in, "displayName");
    if (GetValueInt32(env, "interruptGroupId", intValue, in) == napi_ok) {
        selectedAudioDevice->interruptGroupId_ = intValue;
    }
    if (GetValueInt32(env, "volumeGroupId", intValue, in) == napi_ok) {
        selectedAudioDevice->volumeGroupId_ = intValue;
    }
    selectedAudioDevice->macAddress_ = GetPropertyString(env, in, "address");
    selectedAudioDevice->deviceId_ = GetValueInt32(env, "id", intValue, in) == napi_ok ? intValue : 0;
    selectedAudioDevice->highQualityRecordingSupported_ =
        GetValueBoolean(env, "highQualityRecordingSupported", boolValue, in) == napi_ok ? boolValue : false;
    selectedAudioDevice->isUnidirectional_ =
        GetValueBoolean(env, "isUnidirectional", boolValue, in) == napi_ok ? boolValue : false;

    return napi_ok;
}

napi_status NapiParamUtils::GetAudioDeviceDescriptorVector(const napi_env &env,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescriptorsVector, bool &argTransFlag, napi_value in)
{
    uint32_t arrayLen = 0;
    napi_get_array_length(env, in, &arrayLen);
    if (arrayLen == 0) {
        deviceDescriptorsVector = {};
        AUDIO_INFO_LOG("Error: AudioDeviceDescriptor vector is NULL!");
    }

    for (size_t i = 0; i < arrayLen; i++) {
        napi_value element;
        napi_get_element(env, in, i, &element);
        std::shared_ptr<AudioDeviceDescriptor> selectedAudioDevice = std::make_shared<AudioDeviceDescriptor>();
        GetAudioDeviceDescriptor(env, selectedAudioDevice, argTransFlag, element);
        if (!argTransFlag) {
            return napi_ok;
        }
        deviceDescriptorsVector.push_back(selectedAudioDevice);
    }
    return napi_ok;
}

napi_status NapiParamUtils::GetAudioCapturerFilter(const napi_env &env, sptr<AudioCapturerFilter> &audioCapturerFilter,
    napi_value in)
{
    int32_t intValue = {0};
    audioCapturerFilter = new(std::nothrow) AudioCapturerFilter();

    napi_status status = GetValueInt32(env, "uid", intValue, in);
    if (audioCapturerFilter != nullptr && status == napi_ok) {
        audioCapturerFilter->uid = intValue;
    }

    napi_value tempValue = nullptr;
    if (audioCapturerFilter != nullptr && napi_get_named_property(env, in, "capturerInfo", &tempValue) == napi_ok) {
        GetCapturerInfo(env, &(audioCapturerFilter->capturerInfo), tempValue);
    }

    return napi_ok;
}

napi_status NapiParamUtils::GetAudioCapturerInfo(const napi_env &env, AudioCapturerInfo *capturerInfo, napi_value in)
{
    napi_valuetype valueType = napi_undefined;
    napi_typeof(env, in, &valueType);
    CHECK_AND_RETURN_RET_LOG(valueType == napi_object, napi_invalid_arg,
        "GetRendererInfo failed, vauleType is not object");

    int32_t intValue = {0};
    napi_value tempValue = nullptr;
    napi_status status = napi_get_named_property(env, in, "source", &tempValue);
    if (status == napi_ok) {
        GetValueInt32(env, intValue, tempValue);
        if (NapiAudioEnum::IsValidSourceType(intValue)) {
            capturerInfo->sourceType = static_cast<SourceType>(intValue);
        } else {
            capturerInfo->sourceType = SourceType::SOURCE_TYPE_INVALID;
        }
    }

    status = GetValueInt32(env, "capturerFlags", intValue, in);
    if (status == napi_ok) {
        capturerInfo->capturerFlags = intValue;
    }

    return napi_ok;
}

napi_status NapiParamUtils::GetAudioRendererFilter(const napi_env &env, sptr<AudioRendererFilter> &audioRendererFilter,
    bool &argTransFlag, napi_value in)
{
    napi_value tempValue = nullptr;
    int32_t intValue = {0};
    bool boolValue = false;
    argTransFlag = true;
    audioRendererFilter = new(std::nothrow) AudioRendererFilter();

    CHECK_AND_RETURN_RET_LOG(audioRendererFilter != nullptr, napi_ok, "audioRendererFilter is nullptr");
    napi_status status = GetValueInt32(env, "uid", intValue, in);
    if (status == napi_ok) {
        audioRendererFilter->uid = intValue;
    }

    if (napi_get_named_property(env, in, "rendererInfo", &tempValue) == napi_ok) {
        GetRendererInfo(env, &(audioRendererFilter->rendererInfo), tempValue);
    }

    status = GetValueInt32(env, "rendererId", intValue, in);
    if (status == napi_ok) {
        audioRendererFilter->streamId = intValue;
    }

    status = GetValueBoolean(env, "blockFirstOverrode", boolValue, in);
    if (status == napi_ok) {
        audioRendererFilter->blockFirstOverrode = boolValue;
    }

    status = GetValueBoolean(env, "isSplitCastMode", boolValue, in);
    if (status == napi_ok) {
        audioRendererFilter->isSplitCastMode = boolValue;
    }

    return napi_ok;
}

napi_status NapiParamUtils::GetAudioDeviceUsage(const napi_env &env, AudioDeviceUsage &audioDevUsage, napi_value in)
{
    napi_valuetype valueType = napi_undefined;
    napi_status status = napi_typeof(env, in, &valueType);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok && valueType == napi_number, napi_invalid_arg, "valueType invalid");

    int32_t intValue = 0;
    status = napi_get_value_int32(env, in, &intValue);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok && NapiAudioEnum::IsLegalDeviceUsage(intValue),
        napi_invalid_arg, "invalid deviceusage");

    audioDevUsage = static_cast<AudioDeviceUsage>(intValue);

    return napi_ok;
}

napi_status NapiParamUtils::GetAudioDeviceTypeArray(const napi_env &env, std::vector<DeviceType> &deviceTypeVector,
    napi_value in)
{
    uint32_t arrayLen = 0;
    napi_get_array_length(env, in, &arrayLen);
    if (arrayLen == 0) {
        deviceTypeVector = {};
        AUDIO_ERR_LOG("DeviceType vector is empty!");
        return napi_ok;
    }

    for (size_t i = 0; i < arrayLen; i++) {
        napi_value element;
        napi_get_element(env, in, i, &element);
        int32_t intValue = 0;
        napi_status status = GetValueInt32(env, intValue, element);
        if (status == napi_ok) {
            deviceTypeVector.push_back(static_cast<DeviceType>(intValue));
        }
    }
    return napi_ok;
}

napi_status NapiParamUtils::SetValueDeviceChangeAction(const napi_env& env, const DeviceChangeAction &action,
    napi_value &result)
{
    napi_create_object(env, &result);
    NapiParamUtils::SetValueInt32(env, "type", static_cast<int32_t>(action.type), result);

    napi_value jsArray;
    NapiParamUtils::SetDeviceDescriptors(env, action.deviceDescriptors, jsArray);
    napi_set_named_property(env, result, "deviceDescriptors", jsArray);
    return napi_ok;
}

napi_status NapiParamUtils::SetValueBlockedDeviceAction(const napi_env& env, const MicrophoneBlockedInfo &action,
    napi_value &result)
{
    napi_create_object(env, &result);
    NapiParamUtils::SetValueInt32(env, "blockStatus", static_cast<int32_t>(action.blockStatus), result);

    napi_value jsArray;
    NapiParamUtils::SetDeviceDescriptors(env, action.devices, jsArray);
    napi_set_named_property(env, result, "devices", jsArray);
    return napi_ok;
}

napi_status NapiParamUtils::SetRendererChangeInfos(const napi_env &env,
    const std::vector<std::shared_ptr<AudioRendererChangeInfo>> &changeInfos, napi_value &result)
{
    int32_t position = 0;
    napi_value jsChangeInfoObj = nullptr;
    napi_value jsRenInfoObj = nullptr;
    napi_create_array_with_length(env, changeInfos.size(), &result);
    for (const auto &changeInfo : changeInfos) {
        if (changeInfo) {
            napi_create_object(env, &jsChangeInfoObj);
            SetValueInt32(env, "streamId", changeInfo->sessionId, jsChangeInfoObj);
            SetValueInt32(env, "rendererState", static_cast<int32_t>(changeInfo->rendererState), jsChangeInfoObj);
            SetValueInt32(env, "clientUid", changeInfo->clientUID, jsChangeInfoObj);
            SetRendererInfo(env, changeInfo->rendererInfo, jsRenInfoObj);
            napi_set_named_property(env, jsChangeInfoObj, "rendererInfo", jsRenInfoObj);
            napi_value deviceInfo = nullptr;
            SetValueDeviceInfo(env, changeInfo->outputDeviceInfo, deviceInfo);
            napi_set_named_property(env, jsChangeInfoObj, "deviceDescriptors", deviceInfo);
            napi_set_element(env, result, position, jsChangeInfoObj);
            position++;
        }
    }
    return napi_ok;
}

napi_status NapiParamUtils::SetCapturerChangeInfos(const napi_env &env,
    const std::vector<std::shared_ptr<AudioCapturerChangeInfo>> &changeInfos, napi_value &result)
{
    int32_t position = 0;
    napi_value jsChangeInfoObj = nullptr;
    napi_create_array_with_length(env, changeInfos.size(), &result);
    for (const auto &changeInfo : changeInfos) {
        if (changeInfo) {
            SetAudioCapturerChangeInfoDescriptors(env, *changeInfo, jsChangeInfoObj);
            napi_set_element(env, result, position, jsChangeInfoObj);
            position++;
        }
    }
    return napi_ok;
}

napi_status NapiParamUtils::SetEffectInfo(const napi_env &env,
    const AudioSceneEffectInfo &audioSceneEffectInfo, napi_value &result)
{
    int32_t position = 0;
    napi_value jsEffectInofObj = nullptr;
    napi_create_array_with_length(env, audioSceneEffectInfo.mode.size(), &result);
    napi_create_object(env, &jsEffectInofObj);
    for (const auto &mode : audioSceneEffectInfo.mode) {
        SetValueUInt32(env, mode, jsEffectInofObj);
        napi_set_element(env, result, position, jsEffectInofObj);
        position++;
    }
    return napi_ok;
}

napi_status NapiParamUtils::GetAudioInterrupt(const napi_env &env, AudioInterrupt &audioInterrupt,
    napi_value in)
{
    int32_t propValue = -1;
    napi_status status = NapiParamUtils::GetValueInt32(env, "contentType", propValue, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetAudioInterrupt: Failed to retrieve contentType");
    audioInterrupt.contentType = static_cast<ContentType>(propValue);

    status = NapiParamUtils::GetValueInt32(env, "streamUsage", propValue, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetAudioInterrupt: Failed to retrieve streamUsage");
    audioInterrupt.streamUsage = static_cast<StreamUsage>(propValue);

    status = NapiParamUtils::GetValueBoolean(env, "pauseWhenDucked", audioInterrupt.pauseWhenDucked, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetAudioInterrupt: Failed to retrieve pauseWhenDucked");
    audioInterrupt.audioFocusType.streamType = AudioSystemManager::GetStreamType(audioInterrupt.contentType,
        audioInterrupt.streamUsage);
    return status;
}

napi_status NapiParamUtils::SetValueInterruptAction(const napi_env &env, const InterruptAction &interruptAction,
    napi_value &result)
{
    napi_create_object(env, &result);
    SetValueInt32(env, "actionType", static_cast<int32_t>(interruptAction.actionType), result);
    SetValueInt32(env, "type", static_cast<int32_t>(interruptAction.interruptType), result);
    SetValueInt32(env, "hint", static_cast<int32_t>(interruptAction.interruptHint), result);
    SetValueBoolean(env, "activated", interruptAction.activated, result);
    return napi_ok;
}

napi_status NapiParamUtils::GetSpatialDeviceState(napi_env env, AudioSpatialDeviceState *spatialDeviceState,
    napi_value in)
{
    napi_value res = nullptr;
    int32_t intValue = {0};
    napi_valuetype valueType = napi_undefined;
    napi_status status = napi_get_named_property(env, in, "address", &res);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Get address name failed");
    napi_typeof(env, res, &valueType);
    CHECK_AND_RETURN_RET_LOG(valueType == napi_string, napi_invalid_arg, "Get address type failed");
    spatialDeviceState->address = NapiParamUtils::GetStringArgument(env, res);

    status = GetValueBoolean(env, "isSpatializationSupported", spatialDeviceState->isSpatializationSupported, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Get isSpatializationSupported failed");

    status = GetValueBoolean(env, "isHeadTrackingSupported", spatialDeviceState->isHeadTrackingSupported, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Get isHeadTrackingSupported failed");

    status = GetValueInt32(env, "spatialDeviceType", intValue, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Get spatialDeviceType failed");
    CHECK_AND_RETURN_RET_LOG((intValue >= EARPHONE_TYPE_NONE) && (intValue <= EARPHONE_TYPE_OTHERS),
        napi_invalid_arg, "Get spatialDeviceType failed");
    spatialDeviceState->spatialDeviceType = static_cast<AudioSpatialDeviceType>(intValue);

    return napi_ok;
}

napi_status NapiParamUtils::GetExtraParametersSubKV(napi_env env,
    std::vector<std::pair<std::string, std::string>> &subKV, napi_value in)
{
    napi_value jsProNameList = nullptr;
    uint32_t jsProCount = 0;
    napi_status status = napi_get_property_names(env, in, &jsProNameList);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get property name failed");
    status = napi_get_array_length(env, jsProNameList, &jsProCount);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get subKeys length failed");

    napi_value jsProName = nullptr;
    napi_value jsProValue = nullptr;
    for (uint32_t i = 0; i < jsProCount; i++) {
        status = napi_get_element(env, jsProNameList, i, &jsProName);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get sub key failed");

        std::string strProName = NapiParamUtils::GetStringArgument(env, jsProName);
        status = napi_get_named_property(env, in, strProName.c_str(), &jsProValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get sub value failed");

        subKV.push_back(std::make_pair(strProName, NapiParamUtils::GetStringArgument(env, jsProValue)));
    }

    return napi_ok;
}

napi_status NapiParamUtils::GetExtraParametersVector(const napi_env &env,
    std::vector<std::string> &subKeys, napi_value in)
{
    uint32_t arrayLen = 0;
    napi_get_array_length(env, in, &arrayLen);

    for (uint32_t i = 0; i < arrayLen; i++) {
        napi_value element;
        if (napi_get_element(env, in, i, &element) == napi_ok) {
            subKeys.push_back(GetStringArgument(env, element));
        }
    }

    return napi_ok;
}

napi_status NapiParamUtils::SetExtraAudioParametersInfo(const napi_env &env,
    const std::vector<std::pair<std::string, std::string>> &extraParameters, napi_value &result)
{
    napi_status status = napi_create_object(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "malloc array buffer failed");

    for (auto it = extraParameters.begin(); it != extraParameters.end(); it++) {
        status = SetValueString(env, it->first, it->second, result);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "SetValueString failed");
    }

    return status;
}

napi_status NapiParamUtils::GetAudioSessionStrategy(const napi_env &env,
    AudioSessionStrategy &audioSessionStrategy, napi_value in)
{
    int32_t intValue = {0};
    napi_status status = napi_generic_failure;
    status = GetValueInt32(env, "concurrencyMode", intValue, in);
    if (status == napi_ok) {
        CHECK_AND_RETURN_RET_LOG((intValue >= static_cast<int32_t>(AudioConcurrencyMode::DEFAULT) &&
            intValue <= static_cast<int32_t>(AudioConcurrencyMode::PAUSE_OTHERS)),
            napi_generic_failure, "invalid concurrencyMode");
        audioSessionStrategy.concurrencyMode = static_cast<AudioConcurrencyMode>(intValue);
        return napi_ok;
    } else {
        AUDIO_ERR_LOG("invaild concurrencyMode");
        return napi_generic_failure;
    }
}

napi_status NapiParamUtils::SetAudioSessionDeactiveEvent(
    const napi_env &env, const AudioSessionDeactiveEvent &deactiveEvent, napi_value &result)
{
    napi_create_object(env, &result);
    SetValueInt32(env, "reason", static_cast<int32_t>(deactiveEvent.deactiveReason), result);
    return napi_ok;
}

int32_t NapiParamUtils::UniqueEffectPropertyData(AudioEffectPropertyArray &propertyArray)
{
    int32_t propSize = static_cast<int32_t>(propertyArray.property.size());
    std::set<std::string> classSet;
    for (int32_t i = 0; i < propSize; i++)    {
        if (propertyArray.property[i].category != "" && propertyArray.property[i].name != "") {
                classSet.insert(propertyArray.property[i].name);
            }
    }
    return static_cast<int32_t>(classSet.size());
}

napi_status NapiParamUtils::GetEffectPropertyArray(napi_env env,
    AudioEffectPropertyArray &propertyArray, napi_value in)
{
    uint32_t arrayLen = 0;
    napi_status status = napi_get_array_length(env, in, &arrayLen);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok && arrayLen > 0, status, "get array length invalid");

    AudioEffectPropertyArray effectArray;
    AudioEffectPropertyArray enhanceArray;
    for (uint32_t i = 0; i < arrayLen; i++) {
        napi_value element = nullptr;
        napi_get_element(env, in, i, &element);

        AudioEffectProperty prop;
        napi_value propValue = nullptr;

        status = napi_get_named_property(env, element, "name", &propValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get name failed");
        prop.name = GetStringArgument(env, propValue);

        status = napi_get_named_property(env, element, "category", &propValue);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get category failed");
        prop.category = GetStringArgument(env, propValue);

        int32_t effectFlag = {-1};
        status = GetValueInt32(env, "flag", effectFlag, element);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get flag failed");
        prop.flag = static_cast<EffectFlag>(effectFlag);

        propertyArray.property.push_back(prop);
        if (prop.flag == RENDER_EFFECT_FLAG) {
            effectArray.property.push_back(prop);
        } else if (prop.flag == CAPTURE_EFFECT_FLAG) {
            enhanceArray.property.push_back(prop);
        }
    }

    int32_t effectSize = UniqueEffectPropertyData(effectArray);
    CHECK_AND_RETURN_RET_LOG(effectSize == static_cast<int32_t>(effectArray.property.size()),
        napi_invalid_arg, "audio effect property array exist duplicate data");

    int32_t enhanceSize = UniqueEffectPropertyData(enhanceArray);
    CHECK_AND_RETURN_RET_LOG(enhanceSize == static_cast<int32_t>(enhanceArray.property.size()),
        napi_invalid_arg, "audio enhance property array exist duplicate data");

    int32_t size = static_cast<int32_t>(propertyArray.property.size());
    CHECK_AND_RETURN_RET_LOG(size > 0 && size <= AUDIO_EFFECT_COUNT_UPPER_LIMIT,
        napi_invalid_arg, "Audio enhance property array size invalid");

    return napi_ok;
}

napi_status NapiParamUtils::SetEffectProperty(const napi_env &env,
    const AudioEffectPropertyArray &propertyArray, napi_value &result)
{
    int32_t position = 0;
    napi_value jsEffectInfoObj = nullptr;
    napi_status status = napi_create_array_with_length(env, propertyArray.property.size(), &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get create array failed");
    for (const auto &property : propertyArray.property) {
        napi_create_object(env, &jsEffectInfoObj);
        status = SetValueString(env, "name", property.name, jsEffectInfoObj);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set name failed");
        status = SetValueString(env, "category", property.category, jsEffectInfoObj);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set category failed");
        status = SetValueInt32(env, "flag", property.flag, jsEffectInfoObj);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set flag failed");
        napi_set_element(env, result, position, jsEffectInfoObj);
        position++;
    }
    return napi_ok;
}

bool NapiParamUtils::CheckArgType(napi_env env, napi_value arg, napi_valuetype expectedType)
{
    napi_valuetype valueType = napi_undefined;
    napi_typeof(env, arg, &valueType);
    if (valueType != expectedType) {
        AUDIO_ERR_LOG("the type of parameter is invalid");
        return false;
    }
    return true;
}

napi_status NapiParamUtils::GetAudioCapturerChangeInfo(const napi_env &env, AudioCapturerChangeInfo &capturerInfo,
    napi_value in)
{
    napi_value result = nullptr;
    napi_status status = napi_ok;
    status = NapiParamUtils::GetValueInt32(env, "streamId", capturerInfo.sessionId, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Parse streamId failed");

    status = NapiParamUtils::GetValueInt32(env, "clientUid", capturerInfo.clientUID, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Parse clientUid failed");

    status = napi_get_named_property(env, in, "capturerInfo", &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get capturerInfo name failed");

    status = NapiParamUtils::GetCapturerInfo(env, &(capturerInfo.capturerInfo), result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Parse capturerInfo failed");

    int32_t capturerState = 0;
    status = NapiParamUtils::GetValueInt32(env, "capturerState", capturerState, in);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Parse capturerState failed");
    CHECK_AND_RETURN_RET_LOG(NapiAudioEnum::IsLegalCapturerState(capturerState),
        napi_generic_failure, "Invailed capturerState");
    capturerInfo.capturerState = static_cast<CapturerState>(capturerState);

    status = napi_get_named_property(env, in, "deviceDescriptors", &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "get deviceDescriptors name failed");

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescriptorsVector;
    bool argTransFlag = false;
    status = NapiParamUtils::GetAudioDeviceDescriptorVector(env, deviceDescriptorsVector, argTransFlag, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Parse deviceDescriptors failed");
    if (!deviceDescriptorsVector.empty() && deviceDescriptorsVector.front() != nullptr) {
        capturerInfo.inputDeviceInfo = *(deviceDescriptorsVector.front());
    }

    if (napi_get_named_property(env, in, "muted", &result) == napi_ok) {
        return NapiParamUtils::GetValueBoolean(env, capturerInfo.muted, result);
    }

    AUDIO_INFO_LOG("Parse AudioCapturerChangeInfo, without muted");
    return napi_ok;
}

napi_status NapiParamUtils::ToJsActiveStreamsVolumeInfo(const napi_env &env,
    const std::vector<ActiveStreamVolumeInfo> &activeStreamsVolumeInfo, napi_value &result)
{
    napi_value valueParam = nullptr;
    napi_status status = napi_create_array_with_length(env, activeStreamsVolumeInfo.size(), &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Create activeStreamVolumeInfo array failed");
    for (size_t i = 0; i < activeStreamsVolumeInfo.size(); i++) {
        (void)napi_create_object(env, &valueParam);
        status = SetValueInt32(env, "volumeType",
            NapiAudioEnum::GetJsAudioVolumeType(activeStreamsVolumeInfo[i].volumeType_), valueParam);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set volumeType failed");
        status = SetValueInt32(env, "appVolume", activeStreamsVolumeInfo[i].systemAppVolumePercentage_, valueParam);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set systemAppVolumePercentage failed");
        status = SetValueInt32(env, "clientUid", activeStreamsVolumeInfo[i].clientUid_, valueParam);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set clientUid failed");
        status = napi_set_element(env, result, i, valueParam);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set element failed");
    }
    return status;
}

napi_status NapiParamUtils::ConvertSoundCardInfoToJs(const napi_env &env,
    const SoundCardInfo &info, napi_value &result)
{
    napi_status status = napi_create_object(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Create napi_create_object failed");
    status = SetValueString(env, "cardId", info.cardId, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set cardId failed");
    status = SetValueString(env, "name", info.name, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set name failed");
    status = SetValueString(env, "vendor", info.vendor, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set vendor failed");
    status = SetValueString(env, "model", info.model, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set model failed");
    status = SetValueString(env, "busAddress", info.busAddress, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set busAddress failed");
    status = SetValueString(env, "driver", info.driver, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set driver failed");
    status = SetValueInt32(env, "cardType", static_cast<int32_t>(info.cardType), result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set cardType failed");
    return napi_ok;
}

napi_status NapiParamUtils::ConvertSoundCardInfoListToJs(const napi_env &env,
    const std::vector<SoundCardInfo> &infoList, napi_value &result)
{
    napi_status status = napi_create_array(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Create napi_create_array failed");

    uint32_t index = 0;
    for (const auto &info : infoList) {
        napi_value jsObj = nullptr;
        status = ConvertSoundCardInfoToJs(env, info, jsObj);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "ConvertSoundCardInfoToJs failed");
        status = napi_set_element(env, result, index, jsObj);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "Set element failed");
        index++;
    }
    return napi_ok;
}

#ifndef CROSS_PLATFORM
static int32_t FeatureNameToType(const std::string &featureName)
{
    static const std::map<std::string, NapiAudioEnum::AudioSuiteFeatureType> featureNameToTypeMap = {
        {"RecordDialogAlgoRes", NapiAudioEnum::AUDIO_DIALOG_ENHANCEMENT},
        {"RecordPicAlgoRes", NapiAudioEnum::AUDIO_CENTER_VOICE_ENHANCEMENT},
        {"RecordDefinition", NapiAudioEnum::AUDIO_VOICE_ENHANCEMENT},
        {"MusicMasterAlgoRes", NapiAudioEnum::AUDIO_MUSIC_ENHANCEMENT},
        {"AudioSourceSeparationAlgoRes", NapiAudioEnum::AUDIO_SOURCE_SEPARATION},
    };
    auto it = featureNameToTypeMap.find(featureName);
    if (it != featureNameToTypeMap.end()) {
        return static_cast<int32_t>(it->second);
    }
    return -1;
}

napi_status NapiParamUtils::SetValueAudioSuiteDownloadStatusInfo(const napi_env &env,
    const AudioSuite::AudioSuiteDownloadStatusInfo &info, napi_value &result)
{
    napi_status status = napi_create_object(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status,
        "SetValueAudioSuiteDownloadStatusInfo: create object failed");

    status = SetValueInt32(env, "featureType", FeatureNameToType(info.featureName), result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status,
        "SetValueAudioSuiteDownloadStatusInfo: set featureType failed");

    status = SetValueInt32(env, "status", static_cast<int32_t>(info.state), result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status,
        "SetValueAudioSuiteDownloadStatusInfo: set status failed");

    status = SetValueString(env, "installPath", info.romPath, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status,
        "SetValueAudioSuiteDownloadStatusInfo: set installPath failed");

    status = SetValueInt32(env, "progress", info.progress, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status,
        "SetValueAudioSuiteDownloadStatusInfo: set progress failed");

    status = SetValueInt32(env, "errorCode", info.errorCode, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status,
        "SetValueAudioSuiteDownloadStatusInfo: set errorCode failed");

    return napi_ok;
}

napi_status NapiParamUtils::SetValueAudioSuiteFeatureVersionInfo(const napi_env &env,
    const AudioSuite::AudioSuiteCloudRomVersionInfo &info, napi_value &result)
{
    napi_status status = napi_create_object(env, &result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status,
        "SetValueAudioSuiteFeatureVersionInfo: create object failed");

    status = SetValueInt32(env, "featureType", FeatureNameToType(info.featureName), result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status,
        "SetValueAudioSuiteFeatureVersionInfo: set featureType failed");

    status = SetValueInt32(env, "status", info.status, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status,
        "SetValueAudioSuiteFeatureVersionInfo: set status failed");

    status = SetValueString(env, "version", info.version, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status,
        "SetValueAudioSuiteFeatureVersionInfo: set version failed");

    status = SetValueInt64(env, "size", static_cast<int64_t>(info.size), result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status,
        "SetValueAudioSuiteFeatureVersionInfo: set size failed");

    status = SetValueInt32(env, "errorCode", info.errorCode, result);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status,
        "SetValueAudioSuiteFeatureVersionInfo: set errorCode failed");

    return napi_ok;
}

napi_status NapiParamUtils::GetInt32ArrayArgument(napi_env env, napi_value value, std::vector<int32_t> &result)
{
    bool isArray = false;
    napi_status status = napi_is_array(env, value, &isArray);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetInt32ArrayArgument: not array");
    CHECK_AND_RETURN_RET_LOG(isArray, napi_invalid_arg, "GetInt32ArrayArgument: value is not array");

    uint32_t arrayLen = 0;
    status = napi_get_array_length(env, value, &arrayLen);
    CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetInt32ArrayArgument: get array length failed");

    for (uint32_t i = 0; i < arrayLen; i++) {
        napi_value element = nullptr;
        status = napi_get_element(env, value, i, &element);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetInt32ArrayArgument: get element failed");
        int32_t intVal = 0;
        status = napi_get_value_int32(env, element, &intVal);
        CHECK_AND_RETURN_RET_LOG(status == napi_ok, status, "GetInt32ArrayArgument: get int32 value failed");
        result.push_back(intVal);
    }
    return napi_ok;
}
#endif
} // namespace AudioStandard
} // namespace OHOS
