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

#include "taihe_audio_error.h"
#include "audio_log.h"

namespace ANI::Audio {
const std::string TAIHE_ERROR_INVALID_PARAM_INFO = "input parameter value error";
const std::string TAIHE_ERROR_PERMISSION_DENIED_INFO = "not system app";
const std::string TAIHE_ERR_INPUT_INVALID_INFO = "input parameter type or number mismatch";
const std::string TAIHE_ERR_INVALID_PARAM_INFO = "invalid parameter";
const std::string TAIHE_ERR_NO_MEMORY_INFO = "allocate memory failed";
const std::string TAIHE_ERR_ILLEGAL_STATE_INFO = "Operation not permit at current state";
const std::string TAIHE_ERR_UNSUPPORTED_INFO = "unsupported option";
const std::string TAIHE_ERR_UNAVAILABLE_ON_DEVICE_INFO = "Capability not supported";
const std::string TAIHE_ERR_TIMEOUT_INFO = "time out";
const std::string TAIHE_ERR_STREAM_LIMIT_INFO = "stream number limited";
const std::string TAIHE_ERR_SYSTEM_INFO = "system error";
const std::string TAIHE_ERR_SERVICE_DIED_INFO = "system service process terminated";
const std::string TAIHE_ERR_NETWORK_CONDITION_NOT_MET_INFO = "required network conditions not met";
const std::string TAIHE_ERR_STORAGE_NOT_ENOUGH_INFO = "insufficient storage space";
const std::string TAIHE_ERR_NO_PERMISSION_INFO = "permission denied";

namespace {
const std::string DEVICE_CONFLICT_WITH_STREAM_SPLIT_INFO =
    "The media split ended because the selected device conflicts with it.";
const std::string DEVICE_CONFLICT_WITH_CALL_SPLIT_INFO =
    "A call is using a conflicting device. The selected device was not changed.";

std::string GetDeviceConflictMessage(int32_t code)
{
    return code == OHOS::AudioStandard::DEVICE_CONFLICT_WITH_STREAM_SPLIT ?
        DEVICE_CONFLICT_WITH_STREAM_SPLIT_INFO : DEVICE_CONFLICT_WITH_CALL_SPLIT_INFO;
}
} // namespace

void TaiheAudioError::ThrowError(int32_t code)
{
    std::string messageValue = GetMessageByCode(code);
    taihe::set_business_error(code, messageValue);
}

void TaiheAudioError::ThrowError(int32_t code, const std::string &errMessage)
{
    std::string messageValue;
    if (code == TAIHE_ERR_INVALID_PARAM || code == TAIHE_ERR_INPUT_INVALID) {
        messageValue = errMessage;
    } else {
        messageValue = GetMessageByCode(code);
    }
    taihe::set_business_error(code, messageValue);
}

void TaiheAudioError::ThrowErrorAndReturn(int32_t errCode)
{
    AUDIO_ERR_LOG("errCode: %{public}d", errCode);
    ThrowError(errCode);
}

void TaiheAudioError::ThrowErrorAndReturn(int32_t errCode, const std::string &errMessage)
{
    AUDIO_ERR_LOG("errCode: %{public}d, errMsg: %{public}s", errCode, errMessage.c_str());
    ThrowError(errCode, errMessage);
}

static std::string GetExtendedErrorMessage(int32_t &code)
{
    switch (code) {
        case TAIHE_ERR_SERVICE_DIED:
            return TAIHE_ERR_SERVICE_DIED_INFO;
        case TAIHE_ERR_NETWORK_CONDITION_NOT_MET:
            return TAIHE_ERR_NETWORK_CONDITION_NOT_MET_INFO;
        case TAIHE_ERR_STORAGE_NOT_ENOUGH:
            return TAIHE_ERR_STORAGE_NOT_ENOUGH_INFO;
        case OHOS::AudioStandard::DEVICE_CONFLICT_WITH_STREAM_SPLIT:
        case OHOS::AudioStandard::DEVICE_CONFLICT_WITH_CALL_SPLIT:
            return GetDeviceConflictMessage(code);
        default:
            code = TAIHE_ERR_SYSTEM;
            return TAIHE_ERR_SYSTEM_INFO;
    }
}

std::string TaiheAudioError::GetMessageByCode(int32_t &code)
{
    std::string errMessage;
    switch (code) {
        case TAIHE_ERR_INVALID_PARAM:
        case OHOS::AudioStandard::ERR_INVALID_PARAM:
            errMessage = TAIHE_ERR_INVALID_PARAM_INFO;
            code = TAIHE_ERR_INVALID_PARAM;
            break;
        case TAIHE_ERR_NO_MEMORY:
            errMessage = TAIHE_ERR_NO_MEMORY_INFO;
            break;
        case TAIHE_ERR_ILLEGAL_STATE:
            errMessage = TAIHE_ERR_ILLEGAL_STATE_INFO;
            break;
        case TAIHE_ERR_UNAVAILABLE_ON_DEVICE:
            errMessage = TAIHE_ERR_UNAVAILABLE_ON_DEVICE_INFO;
            break;
        case TAIHE_ERR_UNSUPPORTED:
        case OHOS::AudioStandard::ERR_NOT_SUPPORTED:
            errMessage = TAIHE_ERR_UNSUPPORTED_INFO;
            code = TAIHE_ERR_UNSUPPORTED;
            break;
        case TAIHE_ERR_TIMEOUT:
            errMessage = TAIHE_ERR_TIMEOUT_INFO;
            break;
        case TAIHE_ERR_STREAM_LIMIT:
            errMessage = TAIHE_ERR_STREAM_LIMIT_INFO;
            break;
        case TAIHE_ERR_SYSTEM:
            errMessage = TAIHE_ERR_SYSTEM_INFO;
            break;
        case TAIHE_ERR_INPUT_INVALID:
            errMessage = TAIHE_ERR_INPUT_INVALID_INFO;
            break;
        case TAIHE_ERR_PERMISSION_DENIED:
        case OHOS::AudioStandard::ERR_SYSTEM_PERMISSION_DENIED:
            errMessage = TAIHE_ERROR_PERMISSION_DENIED_INFO;
            code = TAIHE_ERR_PERMISSION_DENIED;
            break;
        case TAIHE_ERR_NO_PERMISSION:
        case OHOS::AudioStandard::ERR_PERMISSION_DENIED:
            errMessage = TAIHE_ERR_NO_PERMISSION_INFO;
            code = TAIHE_ERR_NO_PERMISSION;
            break;
        default:
            errMessage = GetExtendedErrorMessage(code);
            break;
    }
    return errMessage;
}
} // namespace ANI::Audio
