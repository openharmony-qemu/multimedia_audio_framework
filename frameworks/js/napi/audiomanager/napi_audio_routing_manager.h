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
#ifndef NAPI_AUDIO_ROUNTING_MANAGER_H
#define NAPI_AUDIO_ROUNTING_MANAGER_H

#include <iostream>
#include <map>
#include <unordered_map>
#include <vector>
#include "napi/native_api.h"
#include "napi/native_node_api.h"
#include "napi_async_work.h"
#include "audio_system_manager.h"
#include "napi_audio_routing_manager_callbacks.h"

namespace OHOS {
namespace AudioStandard {
inline const std::string NAPI_AUDIO_ROUTING_MANAGER_CLASS_NAME = "AudioRoutingManager";
class NapiAudioRoutingManager {
public:
    NapiAudioRoutingManager();
    ~NapiAudioRoutingManager();

    static napi_value Init(napi_env env, napi_value exports);
    static napi_value CreateRoutingManagerWrapper(napi_env env);

private:
    struct AudioRoutingManagerAsyncContext : public ContextBase {
        int32_t deviceFlag;
        int32_t deviceType;
        int32_t intValue;
        int32_t audioDeviceSelectMode = 0;
        bool isActive;
        bool isTrue;
        bool bArgTransFlag = true;
        bool supported = false;
        AudioRendererInfo rendererInfo;
        AudioCapturerInfo captureInfo;
        AudioDeviceUsage audioDevUsage;
        sptr<AudioRendererFilter> audioRendererFilter;
        sptr<AudioCapturerFilter> audioCapturerFilter;
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescriptors;
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> outDeviceDescriptors;
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> inputDeviceDescriptors;
        size_t argSize;
    };

#if !defined(IOS_PLATFORM) && !defined(ANDROID_PLATFORM)
    static napi_value IsMicBlockDetectionSupported(napi_env env, napi_callback_info info);
#endif
    static napi_value GetDevices(napi_env env, napi_callback_info info);
    static napi_value GetDevicesSync(napi_env env, napi_callback_info info);
    static napi_value On(napi_env env, napi_callback_info info);
    static napi_value Off(napi_env env, napi_callback_info info);
    static napi_value OnPreferredInputDeviceChangeByFilter(napi_env env, napi_callback_info info);
    static napi_value OffPreferredInputDeviceChangeByFilter(napi_env env, napi_callback_info info);
    static napi_value SelectOutputDevice(napi_env env, napi_callback_info info);
    static napi_value SelectOutputDeviceByFilter(napi_env env, napi_callback_info info);
    static napi_value RestoreOutputDeviceByFilter(napi_env env, napi_callback_info info);
    static napi_value SelectInputDevice(napi_env env, napi_callback_info info);
    static napi_value SelectInputDeviceByFilter(napi_env env, napi_callback_info info);
    static napi_value ExcludeOutputDevices(napi_env env, napi_callback_info info);
    static napi_value UnexcludeOutputDevices(napi_env env, napi_callback_info info);
    static napi_value SetCommunicationDevice(napi_env env, napi_callback_info info);
    static napi_value IsCommunicationDeviceActive(napi_env env, napi_callback_info info);
    static napi_value IsCommunicationDeviceActiveSync(napi_env env, napi_callback_info info);
    static napi_value GetActiveOutputDeviceDescriptors(napi_env env, napi_callback_info info);
    static napi_value GetPreferredOutputDeviceForRendererInfo(napi_env env, napi_callback_info info);
    static napi_value GetPreferOutputDeviceForRendererInfo(napi_env env, napi_callback_info info);
    static napi_value GetPreferredOutputDeviceForRendererInfoSync(napi_env env, napi_callback_info info);
    static napi_value GetPreferredOutputDeviceByFilter(napi_env env, napi_callback_info info);
    static napi_value GetPreferredOutputDeviceExtByFilter(napi_env env, napi_callback_info info);
    static napi_value OnPreferredOutputDeviceChangeExtByFilter(napi_env env, napi_callback_info info);
    static napi_value OffPreferredOutputDeviceChangeExtByFilter(napi_env env, napi_callback_info info);
    static napi_value DeclareDeviceTypesCompatibility(napi_env env, napi_callback_info info);
    static napi_value GetPreferredInputDeviceForCapturerInfo(napi_env env, napi_callback_info info);
    static napi_value GetPreferredInputDeviceForCapturerInfoSync(napi_env env, napi_callback_info info);
    static napi_value GetPreferredInputDeviceByFilter(napi_env env, napi_callback_info info);
    static napi_value GetAvailableMicrophones(napi_env env, napi_callback_info info);
    static napi_value GetAvailableDevices(napi_env env, napi_callback_info info);
    static napi_value GetExcludedDevices(napi_env env, napi_callback_info info);
    static napi_value RegisterCallback(napi_env env, napi_value jsThis, size_t argc, napi_value *args,
        const std::string &cbName);
    static void RegisterDeviceChangeCallback(napi_env env, size_t argc, napi_value *args, const std::string &cbName,
        NapiAudioRoutingManager *napiRoutingMgr);
    static void RegisterPreferredOutputDeviceChangeCallback(napi_env env, size_t argc, napi_value *args,
        const std::string &cbName, NapiAudioRoutingManager *napiRoutingMgr);
    static void RegisterPreferredOutputDeviceByFilterChangeCallback(napi_env env, size_t argc, napi_value *args,
        const std::string &cbName, NapiAudioRoutingManager *napiRoutingMgr);
    static void RegisterPreferredInputDeviceChangeCallback(napi_env env, size_t argc, napi_value *args,
        const std::string &cbName, NapiAudioRoutingManager *napiRoutingMgr);
    static void RegisterAvaiableDeviceChangeCallback(napi_env env, size_t argc, napi_value *args,
        const std::string &cbName, NapiAudioRoutingManager *napiRoutingMgr);
    static void UnregisterDeviceChangeCallback(napi_env env, napi_value callback,
        NapiAudioRoutingManager *napiRoutingMgr);
    static void UnregisterPreferredOutputDeviceChangeCallback(napi_env env, napi_value callback,
        NapiAudioRoutingManager *napiRoutingMgr);
    static void UnregisterPreferredInputDeviceChangeCallback(napi_env env, napi_value callback,
        NapiAudioRoutingManager *napiRoutingMgr);
    static void UnregisterAvailableDeviceChangeCallback(napi_env env, napi_value callback,
        NapiAudioRoutingManager *napiRoutingMgr);
    static napi_value UnregisterCallback(napi_env env, napi_value jsThis, const std::string &callbackName,
        napi_value callback);
    static napi_value Construct(napi_env env, napi_callback_info info);
    static napi_value CreateRoutingManagerClass(napi_env env, napi_value exports, napi_value errorValue,
        napi_property_descriptor *properties, size_t propertyCount);
    static void Destructor(napi_env env, void *nativeObject, void *finalizeHint);

    static bool CheckContextStatus(std::shared_ptr<AudioRoutingManagerAsyncContext> context);
    static bool CheckAudioRoutingManagerStatus(NapiAudioRoutingManager *napi,
        std::shared_ptr<AudioRoutingManagerAsyncContext> context);
    static NapiAudioRoutingManager* GetParamWithSync(const napi_env &env, napi_callback_info info,
        size_t &argc, napi_value *args);

    static void RegisterMicrophoneBlockedCallback(napi_env env, size_t argc, napi_value *args,
        const std::string &cbName, NapiAudioRoutingManager *napiRoutingMgr);
    static void UnregisterMicrophoneBlockedCallback(napi_env env, napi_value callback,
        NapiAudioRoutingManager *napiRoutingMgr);

    static int32_t NapiAudioRountingMicroPhoneBlockCallback();

    static std::shared_ptr<NapiAudioPreferredOutputDeviceChangeCallback> GetNapiPrefOutputDeviceChangeCb(
        napi_value args, NapiAudioRoutingManager *napiRoutingMgr);
    // Duplicate detection for the ext variant: the same JS function may be registered
    // for several filters, so the filter is part of the identity.
    static std::shared_ptr<NapiAudioPreferredOutputDeviceChangeCallback> GetNapiPrefOutputDeviceChangeCbByFilter(
        napi_value args, const sptr<AudioRendererFilter> &filter, NapiAudioRoutingManager *napiRoutingMgr);
    static std::shared_ptr<NapiAudioPreferredInputDeviceChangeCallback> GetNapiPrefInputDeviceChangeCb(
        napi_value args, NapiAudioRoutingManager *napiRoutingMgr);
    static std::vector<std::shared_ptr<NapiAudioPreferredOutputDeviceChangeCallback>>
        GetAllNapiPrefOutputDeviceChangeCb(napi_value args, NapiAudioRoutingManager *napiRoutingMgr);
    static std::vector<std::shared_ptr<NapiAudioPreferredInputDeviceChangeCallback>>
        GetAllNapiPrefInputDeviceChangeCb(napi_value args, NapiAudioRoutingManager *napiRoutingMgr);
    static void RemoveAllPrefOutputDeviceChangeCallback(napi_env env, NapiAudioRoutingManager *napiRoutingMgr);
    static void RemoveAllPrefInputDeviceChangeCallback(napi_env env, NapiAudioRoutingManager *napiRoutingMgr);

    std::mutex preferredOutputDeviceMutex_;
    std::mutex preferredInputDeviceMutex_;

    AudioSystemManager *audioMngr_;
    AudioRoutingManager *audioRoutingMngr_ = nullptr;
    std::shared_ptr<AudioManagerDeviceChangeCallback> deviceChangeCallbackNapi_ = nullptr;
    std::shared_ptr<AudioManagerMicStateChangeCallback> micStateChangeCallbackNapi_ = nullptr;
    std::shared_ptr<AudioManagerAvailableDeviceChangeCallback> availableDeviceChangeCallbackNapi_ = nullptr;
    std::shared_ptr<AudioManagerMicrophoneBlockedCallback> microphoneBlockedCallbackNapi_ = nullptr;

    // Save each callback registration's UID and streamUsage/sourceType
    struct PreferredOutputCallbackInfo {
        int32_t uid;
        StreamUsage streamUsage;
    };
    struct PreferredInputCallbackInfo {
        int32_t uid;
        SourceType sourceType;
    };
    std::vector<std::pair<std::shared_ptr<NapiAudioPreferredOutputDeviceChangeCallback>, PreferredOutputCallbackInfo>>
        preferredOutputDeviceCallbackList_;
    std::vector<std::pair<std::shared_ptr<NapiAudioPreferredInputDeviceChangeCallback>, PreferredInputCallbackInfo>>
        preferredInputDeviceCallbackList_;

    napi_env env_;
};
} // namespace AudioStandard
} // namespace OHOS
#endif /* NAPI_AUDIO_ROUNTING_MANAGER_H */