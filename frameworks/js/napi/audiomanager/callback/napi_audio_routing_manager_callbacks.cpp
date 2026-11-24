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
#define LOG_TAG "NapiAudioRoutingMgrCallbacks"
#endif

#include "js_native_api.h"
#include "napi_audio_routing_manager_callbacks.h"
#include "napi_audio_enum.h"
#include "napi_audio_error.h"
#include "napi_param_utils.h"
#include "audio_errors.h"
#include "audio_manager_log.h"
#include "napi_audio_manager_callbacks.h"
#ifndef CROSS_PLATFORM
#include "audio_policy_manager.h"
#endif

namespace OHOS {
namespace AudioStandard {
int32_t QueryPreferredOutputDeviceExt(const sptr<AudioRendererFilter> &filter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices, bool &isInSplitCastMode, int32_t &splitCastUid)
{
#ifndef CROSS_PLATFORM
    return AudioPolicyManager::GetInstance().GetPreferredOutputDeviceExtByFilter(filter,
        devices, isInSplitCastMode, splitCastUid);
#else
    // The policy client is not part of the cross-platform build, so the split query is unavailable.
    (void)filter;
    (void)devices;
    (void)isInSplitCastMode;
    (void)splitCastUid;
    return ERR_OPERATION_FAILED;
#endif
}

napi_value CreatePreferredDeviceInfoArray(napi_env env,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices, bool isInSplitCastMode, int32_t splitCastUid)
{
    napi_value result = nullptr;
    napi_status status = napi_create_array_with_length(env, devices.size(), &result);
    CHECK_AND_RETURN_RET(status == napi_ok && result != nullptr, nullptr);
    uint32_t index = 0;
    for (const auto &desc : devices) {
        CHECK_AND_CONTINUE(desc != nullptr);
        napi_value item = nullptr;
        napi_value device = nullptr;
        napi_value split = nullptr;
        napi_value uid = nullptr;
        status = NapiParamUtils::SetDeviceDescriptor(env, *desc, device);
        CHECK_AND_CONTINUE(status == napi_ok && device != nullptr);
        status = napi_create_object(env, &item);
        CHECK_AND_CONTINUE(status == napi_ok && item != nullptr);
        status = napi_get_boolean(env, isInSplitCastMode, &split);
        CHECK_AND_CONTINUE(status == napi_ok && split != nullptr);
        status = napi_create_int32(env, splitCastUid, &uid);
        CHECK_AND_CONTINUE(status == napi_ok && uid != nullptr);
        status = napi_set_named_property(env, item, "device", device);
        CHECK_AND_CONTINUE(status == napi_ok);
        status = napi_set_named_property(env, item, "isInSplitCastMode", split);
        CHECK_AND_CONTINUE(status == napi_ok);
        status = napi_set_named_property(env, item, "splitCastUid", uid);
        CHECK_AND_CONTINUE(status == napi_ok);
        status = napi_set_element(env, result, index++, item);
        CHECK_AND_CONTINUE(status == napi_ok);
    }
    return result;
}

NapiAudioPreferredOutputDeviceChangeCallback::NapiAudioPreferredOutputDeviceChangeCallback(napi_env env)
    : env_(env)
{
    AUDIO_DEBUG_LOG("NapiAudioPreferredOutputDeviceChangeCallback: instance create");
}

NapiAudioPreferredOutputDeviceChangeCallback::~NapiAudioPreferredOutputDeviceChangeCallback()
{
    if (regAmOutputDevChgTsfn_) {
        napi_release_threadsafe_function(amOutputDevChgTsfn_, napi_tsfn_abort);
    }
    AUDIO_DEBUG_LOG("NapiAudioPreferredOutputDeviceChangeCallback: instance destroy");
}

void NapiAudioPreferredOutputDeviceChangeCallback::CreatePreferredOutTsfn(napi_env env)
{
    regAmOutputDevChgTsfn_ = true;
    napi_value cbName;
    std::string callbackName = "PreferredOutputDeviceChange";
    napi_create_string_utf8(env, callbackName.c_str(), callbackName.length(), &cbName);
    napi_create_threadsafe_function(env, nullptr, nullptr, cbName, 0, 1, nullptr,
        ActiveOutputDeviceChangeTsfnFinalize, nullptr, SafeJsCallbackActiveOutputDeviceChangeWork,
        &amOutputDevChgTsfn_);
}

bool NapiAudioPreferredOutputDeviceChangeCallback::GetPreferredOutTsfnFlag()
{
    return regAmOutputDevChgTsfn_;
}

void NapiAudioPreferredOutputDeviceChangeCallback::SaveCallbackReference(napi_value callback)
{
    napi_ref callbackRef = nullptr;
    const int32_t refCount = ARGS_ONE;
    std::string taskName = "NapiAudioPreferredOutputDeviceChangeCallback::destroy";
    napi_status status = napi_create_reference(env_, callback, refCount, &callbackRef);
    CHECK_AND_RETURN_LOG(status == napi_ok && callbackRef != nullptr,
        "SaveCallbackReference: creating reference for callback fail");
    callback_ = std::make_shared<AutoRef>(env_, callbackRef, taskName);
}

void NapiAudioPreferredOutputDeviceChangeCallback::OnPreferredOutputDeviceUpdated(
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc)
{
    std::unique_ptr<AudioActiveOutputDeviceChangeJsCallback> cb =
        std::make_unique<AudioActiveOutputDeviceChangeJsCallback>();
    CHECK_AND_RETURN_LOG(cb != nullptr, "No memory");

    cb->callback = callback_;
    cb->callbackName = PREFERRED_OUTPUT_DEVICE_CALLBACK_NAME;
    cb->desc = desc;
    if (extendedFilter_ != nullptr) {
        CHECK_AND_RETURN(extendedActive_->load());
        cb->extended = true;
        cb->active = extendedActive_;
        int32_t ret = QueryPreferredOutputDeviceExt(extendedFilter_,
            cb->desc, cb->isInSplitCastMode, cb->splitCastUid);
        if (ret != SUCCESS) {
            AUDIO_ERR_LOG("query preferred output device ext failed: %{public}d", ret);
            return;
        }
    }
    OnJsCallbackActiveOutputDeviceChange(cb);
    return;
}

void NapiAudioPreferredOutputDeviceChangeCallback::SafeJsCallbackActiveOutputDeviceChangeWork(
    napi_env env, napi_value js_cb, void *context, void *data)
{
    AudioActiveOutputDeviceChangeJsCallback *event = reinterpret_cast<AudioActiveOutputDeviceChangeJsCallback *>(data);
    CHECK_AND_RETURN_LOG((event != nullptr) && (event->callback != nullptr),
        "OnJsCallbackActiveOutputDeviceChange: no memory");
    std::shared_ptr<AudioActiveOutputDeviceChangeJsCallback> safeContext(
        static_cast<AudioActiveOutputDeviceChangeJsCallback*>(data),
        [](AudioActiveOutputDeviceChangeJsCallback *ptr) {
            delete ptr;
            ptr = nullptr;
    });
    if (event->extended) {
        CHECK_AND_RETURN(event->active != nullptr && event->active->load());
    }
    std::string request = event->callbackName;
    napi_ref callback = event->callback->cb_;
    napi_handle_scope scope = nullptr;
    napi_open_handle_scope(env, &scope);
    CHECK_AND_RETURN_LOG(scope != nullptr, "scope is nullptr");
    AUDIO_INFO_LOG("SafeJsCallbackActiveOutputDeviceChangeWork: safe js callback working.");

    do {
        napi_value jsCallback = nullptr;
        napi_status nstatus = napi_get_reference_value(env, callback, &jsCallback);
        CHECK_AND_BREAK_LOG(nstatus == napi_ok && jsCallback != nullptr, "%{public}s get reference value fail",
            request.c_str());

        // Call back function
        napi_value args[ARGS_ONE] = { nullptr };
        if (event->extended) {
            args[PARAM0] = CreatePreferredDeviceInfoArray(env, event->desc,
                event->isInSplitCastMode, event->splitCastUid);
        } else {
            NapiParamUtils::SetDeviceDescriptors(env, event->desc, args[PARAM0]);
        }
        CHECK_AND_BREAK_LOG(nstatus == napi_ok && args[PARAM0] != nullptr,
            "%{public}s fail to create ringer mode callback", request.c_str());

        const size_t argCount = ARGS_ONE;
        napi_value result = nullptr;
        nstatus = napi_call_function(env, nullptr, jsCallback, argCount, args, &result);
        CHECK_AND_BREAK_LOG(nstatus == napi_ok, "%{public}s fail to call ringer mode callback", request.c_str());
    } while (0);
    napi_close_handle_scope(env, scope);
}

void NapiAudioPreferredOutputDeviceChangeCallback::ActiveOutputDeviceChangeTsfnFinalize(
    napi_env env, void *data, void *hint)
{
    AUDIO_INFO_LOG("RingModeTsfnFinalize: safe thread resource release.");
}

void NapiAudioPreferredOutputDeviceChangeCallback::OnJsCallbackActiveOutputDeviceChange(
    std::unique_ptr<AudioActiveOutputDeviceChangeJsCallback> &jsCb)
{
    if (jsCb.get() == nullptr) {
        AUDIO_ERR_LOG("OnJsCallbackDeviceChange: jsCb.get() is null");
        return;
    }

    AudioActiveOutputDeviceChangeJsCallback *event = jsCb.release();
    CHECK_AND_RETURN_LOG((event != nullptr) && (event->callback != nullptr), "event is nullptr.");

    napi_acquire_threadsafe_function(amOutputDevChgTsfn_);
    napi_call_threadsafe_function(amOutputDevChgTsfn_, event, napi_tsfn_blocking);
}

bool NapiAudioPreferredOutputDeviceChangeCallback::ContainSameJsCallback(napi_value args)
{
    bool isEquals = false;
    napi_value copyValue = nullptr;

    napi_get_reference_value(env_, callback_->cb_, &copyValue);
    CHECK_AND_RETURN_RET_LOG(args != nullptr, false, "args is nullptr");

    CHECK_AND_RETURN_RET_LOG(napi_strict_equals(env_, copyValue, args, &isEquals) == napi_ok, false,
        "Get napi_strict_equals failed");

    return isEquals;
}

NapiAudioPreferredInputDeviceChangeCallback::NapiAudioPreferredInputDeviceChangeCallback(napi_env env)
    : env_(env)
{
    AUDIO_DEBUG_LOG("NapiAudioPreferredInputDeviceChangeCallback: instance create");
}

NapiAudioPreferredInputDeviceChangeCallback::~NapiAudioPreferredInputDeviceChangeCallback()
{
    if (regAmInputDevChgTsfn_) {
        napi_release_threadsafe_function(amInputDevChgTsfn_, napi_tsfn_abort);
    }
    AUDIO_DEBUG_LOG("NapiAudioPreferredInputDeviceChangeCallback: instance destroy");
}

void NapiAudioPreferredInputDeviceChangeCallback::SaveCallbackReference(napi_value callback)
{
    napi_ref callbackRef = nullptr;
    const int32_t refCount = ARGS_ONE;
    std::string taskName = "NapiAudioPreferredInputDeviceChangeCallback::destroy";
    napi_status status = napi_create_reference(env_, callback, refCount, &callbackRef);
    CHECK_AND_RETURN_LOG(status == napi_ok && callbackRef != nullptr,
        "SaveCallbackReference: creating reference for callback fail");

    callback_ = std::make_shared<AutoRef>(env_, callbackRef, taskName);
}

void NapiAudioPreferredInputDeviceChangeCallback::CreatePreferredInTsfn(napi_env env)
{
    regAmInputDevChgTsfn_ = true;
    napi_value cbName;
    std::string callbackName = "PreferredInputDeviceChange";
    napi_create_string_utf8(env, callbackName.c_str(), callbackName.length(), &cbName);
    napi_create_threadsafe_function(env, nullptr, nullptr, cbName, 0, 1, nullptr,
        ActiveInputDeviceChangeTsfnFinalize, nullptr, SafeJsCallbackActiveInputDeviceChangeWork,
        &amInputDevChgTsfn_);
}

bool NapiAudioPreferredInputDeviceChangeCallback::GetPreferredInTsfnFlag()
{
    return regAmInputDevChgTsfn_;
}

void NapiAudioPreferredInputDeviceChangeCallback::OnPreferredInputDeviceUpdated(
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc)
{
    std::unique_ptr<AudioActiveInputDeviceChangeJsCallback> cb =
        std::make_unique<AudioActiveInputDeviceChangeJsCallback>();
    CHECK_AND_RETURN_LOG(cb != nullptr, "No memory");

    cb->callback = callback_;
    cb->callbackName = PREFERRED_INPUT_DEVICE_CALLBACK_NAME;
    cb->desc = desc;
    OnJsCallbackActiveInputDeviceChange(cb);
    return;
}

void NapiAudioPreferredInputDeviceChangeCallback::SafeJsCallbackActiveInputDeviceChangeWork(
    napi_env env, napi_value js_cb, void *context, void *data)
{
    AudioActiveInputDeviceChangeJsCallback *event = reinterpret_cast<AudioActiveInputDeviceChangeJsCallback *>(data);
    CHECK_AND_RETURN_LOG((event != nullptr) && (event->callback != nullptr),
        "OnJsCallbackActiveInputDeviceChange: no memory");
    std::shared_ptr<AudioActiveInputDeviceChangeJsCallback> safeContext(
        static_cast<AudioActiveInputDeviceChangeJsCallback*>(data),
        [](AudioActiveInputDeviceChangeJsCallback *ptr) {
            delete ptr;
            ptr = nullptr;
    });
    std::string request = event->callbackName;
    napi_ref callback = event->callback->cb_;
    napi_handle_scope scope = nullptr;
    napi_open_handle_scope(env, &scope);
    CHECK_AND_RETURN_LOG(scope != nullptr, "scope is nullptr");
    do {
        napi_value jsCallback = nullptr;
        napi_status nstatus = napi_get_reference_value(env, callback, &jsCallback);
        CHECK_AND_BREAK_LOG(nstatus == napi_ok && jsCallback != nullptr, "%{public}s get reference value fail",
            request.c_str());

        // Call back function
        napi_value args[ARGS_ONE] = { nullptr };
        NapiParamUtils::SetDeviceDescriptors(env, event->desc, args[PARAM0]);
        CHECK_AND_BREAK_LOG(nstatus == napi_ok && args[PARAM0] != nullptr,
            "%{public}s fail to create input device change callback", request.c_str());

        const size_t argCount = ARGS_ONE;
        napi_value result = nullptr;
        nstatus = napi_call_function(env, nullptr, jsCallback, argCount, args, &result);
        CHECK_AND_BREAK_LOG(nstatus == napi_ok, "%{public}s fail to call device change callback", request.c_str());
    } while (0);
    napi_close_handle_scope(env, scope);
}

void NapiAudioPreferredInputDeviceChangeCallback::ActiveInputDeviceChangeTsfnFinalize(
    napi_env env, void *data, void *hint)
{
    AUDIO_INFO_LOG("ActiveInputDeviceChangeTsfnFinalize: safe thread resource release.");
}

void NapiAudioPreferredInputDeviceChangeCallback::OnJsCallbackActiveInputDeviceChange(
    std::unique_ptr<AudioActiveInputDeviceChangeJsCallback> &jsCb)
{
    if (jsCb.get() == nullptr) {
        AUDIO_ERR_LOG("OnJsCallbackDeviceChange: jsCb.get() is null");
        return;
    }

    AudioActiveInputDeviceChangeJsCallback *event = jsCb.release();
    CHECK_AND_RETURN_LOG((event != nullptr) && (event->callback != nullptr), "event is nullptr.");

    napi_acquire_threadsafe_function(amInputDevChgTsfn_);
    napi_call_threadsafe_function(amInputDevChgTsfn_, event, napi_tsfn_blocking);
}

bool NapiAudioPreferredInputDeviceChangeCallback::ContainSameJsCallback(napi_value args)
{
    bool isEquals = false;
    napi_value copyValue = nullptr;

    napi_get_reference_value(env_, callback_->cb_, &copyValue);
    CHECK_AND_RETURN_RET_LOG(args != nullptr, false, "args is nullptr");

    CHECK_AND_RETURN_RET_LOG(napi_strict_equals(env_, copyValue, args, &isEquals) == napi_ok, false,
        "Get napi_strict_equals failed");

    return isEquals;
}
}  // namespace AudioStandard
}  // namespace OHOS
