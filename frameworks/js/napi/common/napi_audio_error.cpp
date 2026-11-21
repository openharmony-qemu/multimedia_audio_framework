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

#include "napi_audio_error.h"
#include "napi_async_work.h"

namespace OHOS {
namespace AudioStandard {
const std::string NAPI_ERROR_INVALID_PARAM_INFO = "input parameter value error";
const std::string NAPI_ERROR_PERMISSION_DENIED_INFO = "not system app";
const std::string NAPI_ERR_INPUT_INVALID_INFO = "input parameter type or number mismatch";
const std::string NAPI_ERR_INVALID_PARAM_INFO = "invalid parameter";
const std::string NAPI_ERR_NO_MEMORY_INFO = "allocate memory failed";
const std::string NAPI_ERR_ILLEGAL_STATE_INFO = "Operation not permit at current state";
const std::string NAPI_ERR_UNSUPPORTED_INFO = "unsupported option";
const std::string NAPI_ERR_TIMEOUT_INFO = "time out";
const std::string NAPI_ERR_STREAM_LIMIT_INFO = "stream number limited";
const std::string NAPI_ERR_SYSTEM_INFO = "system error";
const std::string NAPI_ERR_NO_PERMISSION_INFO = "permission denied";
const std::string NAPI_ERR_UNAVAILABLE_ON_DEVICE_INFO = "unavailable on device";

namespace {
const std::string DEVICE_CONFLICT_WITH_STREAM_SPLIT_INFO =
    "The media split ended because the selected device conflicts with it.";
const std::string DEVICE_CONFLICT_WITH_CALL_SPLIT_INFO =
    "A call is using a conflicting device. The selected device was not changed.";

std::string GetDeviceConflictMessage(int32_t code)
{
    return code == DEVICE_CONFLICT_WITH_STREAM_SPLIT ?
        DEVICE_CONFLICT_WITH_STREAM_SPLIT_INFO : DEVICE_CONFLICT_WITH_CALL_SPLIT_INFO;
}
} // namespace

napi_status NapiAudioError::ThrowError(napi_env env, const char *napiMessage, int32_t napiCode)
{
    napi_value message = nullptr;
    napi_value code = nullptr;
    napi_value result = nullptr;
    napi_create_string_utf8(env, napiMessage, NAPI_AUTO_LENGTH, &message);
    napi_create_error(env, nullptr, message, &result);
    napi_create_int32(env, napiCode, &code);
    napi_set_named_property(env, result, "code", code);
    napi_throw(env, result);
    return napi_ok;
}

void NapiAudioError::ThrowErrorDoNotUse(napi_env env, int32_t code)
{
    std::string messageValue = GetMessageByCode(code);
    napi_throw_error(env, (std::to_string(code)).c_str(), messageValue.c_str());
}

void NapiAudioError::ThrowErrorDoNotUse(napi_env env, int32_t code, const std::string &errMessage)
{
    std::string messageValue;
    if (code == NAPI_ERR_INVALID_PARAM || code == NAPI_ERR_INPUT_INVALID) {
        messageValue = errMessage;
    } else {
        messageValue = GetMessageByCode(code);
    }
    napi_throw_error(env, (std::to_string(code)).c_str(), messageValue.c_str());
}

napi_value NapiAudioError::ThrowErrorAndReturnDoNotUse(napi_env env, int32_t errCode)
{
    ThrowErrorDoNotUse(env, errCode);
    return nullptr;
}

napi_value NapiAudioError::ThrowErrorAndReturnDoNotUse(napi_env env, int32_t errCode, const std::string &errMessage)
{
    ThrowErrorDoNotUse(env, errCode, errMessage);
    return nullptr;
}

napi_value NapiAudioError::ThrowErrorAndReturn(napi_env env, const char *napiMessage, int32_t napiCode)
{
    ThrowError(env, napiMessage, napiCode);
    return nullptr;
}

static std::string GetMessageByCodeSubOne(int32_t &code)
{
    std::string errMessage;
    switch (code) {
        case NAPI_ERR_UNAVAILABLE_ON_DEVICE:
            errMessage = NAPI_ERR_UNAVAILABLE_ON_DEVICE_INFO;
            break;
        case DEVICE_CONFLICT_WITH_STREAM_SPLIT:
        case DEVICE_CONFLICT_WITH_CALL_SPLIT:
            errMessage = GetDeviceConflictMessage(code);
            break;
        default:
            errMessage = NAPI_ERR_SYSTEM_INFO;
            code = NAPI_ERR_SYSTEM;
            break;
    }
    return errMessage;
}

std::string NapiAudioError::GetMessageByCode(int32_t &code)
{
    std::string errMessage;
    switch (code) {
        case NAPI_ERR_INVALID_PARAM:
        case ERR_INVALID_PARAM:
            errMessage = NAPI_ERR_INVALID_PARAM_INFO;
            code = NAPI_ERR_INVALID_PARAM;
            break;
        case NAPI_ERR_NO_MEMORY:
            errMessage = NAPI_ERR_NO_MEMORY_INFO;
            break;
        case NAPI_ERR_ILLEGAL_STATE:
            errMessage = NAPI_ERR_ILLEGAL_STATE_INFO;
            break;
        case NAPI_ERR_UNSUPPORTED:
        case ERR_NOT_SUPPORTED:
            errMessage = NAPI_ERR_UNSUPPORTED_INFO;
            code = NAPI_ERR_UNSUPPORTED;
            break;
        case NAPI_ERR_TIMEOUT:
            errMessage = NAPI_ERR_TIMEOUT_INFO;
            break;
        case NAPI_ERR_STREAM_LIMIT:
            errMessage = NAPI_ERR_STREAM_LIMIT_INFO;
            break;
        case NAPI_ERR_SYSTEM:
            errMessage = NAPI_ERR_SYSTEM_INFO;
            break;
        case NAPI_ERR_INPUT_INVALID:
            errMessage = NAPI_ERR_INPUT_INVALID_INFO;
            break;
        case NAPI_ERR_PERMISSION_DENIED:
        case ERR_SYSTEM_PERMISSION_DENIED:
            errMessage = NAPI_ERROR_PERMISSION_DENIED_INFO;
            code = NAPI_ERR_PERMISSION_DENIED;
            break;
        case NAPI_ERR_NO_PERMISSION:
        case ERR_PERMISSION_DENIED:
            errMessage = NAPI_ERR_NO_PERMISSION_INFO;
            code = NAPI_ERR_NO_PERMISSION;
            break;
        default:
            errMessage = GetMessageByCodeSubOne(code);
            break;
    }
    return errMessage;
}

bool NapiAudioError::HandleAudioManagerError(std::shared_ptr<ContextBase> context, int32_t audioManagerError)
{
    // Map the error code returned by the service side to the NAPI error code.
    if (audioManagerError == ERR_PERMISSION_DENIED) {
        context->SignError(NAPI_ERR_PERMISSION_DENIED, "Not system app");
        return true;
    } else if (audioManagerError == ERR_NO_PERMISSION) {
        context->SignError(NAPI_ERR_NO_PERMISSION, "Permission denied");
        return true;
    } else if (audioManagerError == ERR_DEVICE_NOT_SUPPORTED) {
        context->SignError(NAPI_ERR_UNAVAILABLE_ON_DEVICE, "Capability not supported");
        return true;
    }
    return false;
}
} // namespace AudioStandard
} // namespace OHOS