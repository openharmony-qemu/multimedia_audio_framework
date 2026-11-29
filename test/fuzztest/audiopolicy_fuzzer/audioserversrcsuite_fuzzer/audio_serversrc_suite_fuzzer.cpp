/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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

/* Combined fuzz test suite for all source files under:
 * services/audio_policy/server/src/
 *
 * Covers 2 source files:
 *   audio_client_tracker_callback_service.cpp (9 test functions)
 *   audio_policy_manager_listener.cpp (9 test functions)
 */

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <fuzzer/FuzzedDataProvider.h>
#include "audio_log.h"
#include "audio_errors.h"
#include "audio_info.h"
#include "audio_interrupt_info.h"
#include "audio_policy_interface.h"
#include "audio_client_tracker_callback_service.h"
#include "audio_policy_manager_listener.h"
#include "audio_stream_types.h"
using namespace std;

namespace OHOS {
namespace AudioStandard {

const size_t THRESHOLD = 10;
typedef void (*TestPtr)(FuzzedDataProvider&);

// ==================== Mock: AudioClientTracker ====================

class AudioClientTrackerFuzzMock : public AudioClientTracker {
public:
    AudioClientTrackerFuzzMock() = default;
    ~AudioClientTrackerFuzzMock() = default;
    void MuteStreamImpl(const StreamSetStateEventInternal &e) override { (void)e; }
    void UnmuteStreamImpl(const StreamSetStateEventInternal &e) override { (void)e; }
    void PausedStreamImpl(const StreamSetStateEventInternal &e) override { (void)e; }
    void ResumeStreamImpl(const StreamSetStateEventInternal &e) override { (void)e; }
    void SetLowPowerVolumeImpl(float volume) override { (void)volume; }
    void GetLowPowerVolumeImpl(float &volume) override { (void)volume; }
    void SetOffloadModeImpl(int32_t state, bool isAppBack) override
    {
        (void)state;
        (void)isAppBack;
    }
    void UnsetOffloadModeImpl() override {}
    void GetSingleStreamVolumeImpl(float &volume) override { (void)volume; }
};

// ==================== Mock: IStandardAudioPolicyManagerListener ====================

class PolicyManagerListenerFuzzMock : public IStandardAudioPolicyManagerListener {
public:
    PolicyManagerListenerFuzzMock() = default;
    ~PolicyManagerListenerFuzzMock() = default;
    sptr<IRemoteObject> AsObject() override { return nullptr; }
    ErrCode OnInterrupt(const InterruptEventInternal &) override { return SUCCESS; }
    ErrCode OnRouteUpdate(uint32_t, const std::string &) override { return SUCCESS; }
    ErrCode OnAvailableDeviceChange(uint32_t, const DeviceChangeAction &) override { return SUCCESS; }
    ErrCode OnQueryClientType(const std::string &, uint32_t, bool &ret) override
    {
        ret = true;
        return SUCCESS;
    }

    ErrCode OnCheckClientInfo(const std::string &, int32_t &, int32_t, bool &ret) override
    {
        ret = true;
        return SUCCESS;
    }

    ErrCode OnCheckMediaControllerBundle(const std::string &, bool &ret) override
    {
        ret = false;
        return SUCCESS;
    }

    ErrCode OnQueryIsForceGetZoneDevice(const std::string &, bool &ret) override
    {
        ret = false;
        return SUCCESS;
    }

    ErrCode OnCheckVKBInfo(const std::string &, bool &isValid) override
    {
        isValid = false;
        return SUCCESS;
    }

    ErrCode OnQueryAllowedPlayback(int32_t, int32_t, bool &ret) override
    {
        ret = true;
        return SUCCESS;
    }

    ErrCode OnBackgroundMute(int32_t) override { return SUCCESS; }
    ErrCode OnQueryBundleNameIsInList(const std::string &, const std::string &, bool &ret) override
    {
        ret = true;
        return SUCCESS;
    }

    ErrCode OnQueryDeviceVolumeBehavior(VolumeBehavior &) override { return SUCCESS; }
    ErrCode OnQueryIsForceGetDevByVolumeType(const std::string &, bool &ret) override
    {
        ret = false;
        return SUCCESS;
    }

    ErrCode OnQueryUseSystemPreferredDeviceForVolume(const std::string &, bool &ret) override
    {
        ret = false;
        return SUCCESS;
    }

    ErrCode StartVoiceBroadcast(uint32_t, const std::string &) override { return SUCCESS; }
};

// ==================== Helpers ====================

std::string GetFuzzString(FuzzedDataProvider &fdp)
{
    std::string str;
    uint8_t len = fdp.ConsumeIntegral<uint8_t>() % 64;
    for (uint8_t i = 0; i < len; ++i) {
        str.push_back(static_cast<char>(fdp.ConsumeIntegral<uint8_t>()));
    }
    return str;
}

void BuildStreamSetStateEventInternal(StreamSetStateEventInternal &event, FuzzedDataProvider &fdp)
{
    event.streamSetState = static_cast<StreamSetState>(fdp.ConsumeIntegral<int32_t>());
    event.streamUsage = static_cast<StreamUsage>(fdp.ConsumeIntegral<int32_t>());
}

// ==================== audio_client_tracker_callback_service.cpp ====================

void SvcMuteStreamImplFuzzTest(FuzzedDataProvider &fdp)
{
    auto callback = new (std::nothrow) AudioClientTrackerCallbackService();
    CHECK_AND_RETURN(callback != nullptr);
    auto tracker = std::make_shared<AudioClientTrackerFuzzMock>();
    callback->SetClientTrackerCallback(tracker);
    StreamSetStateEventInternal event;
    BuildStreamSetStateEventInternal(event, fdp);
    callback->MuteStreamImpl(event);
    callback->UnsetClientTrackerCallback();
    delete callback;
}

void SvcUnmuteStreamImplFuzzTest(FuzzedDataProvider &fdp)
{
    auto callback = new (std::nothrow) AudioClientTrackerCallbackService();
    CHECK_AND_RETURN(callback != nullptr);
    auto tracker = std::make_shared<AudioClientTrackerFuzzMock>();
    callback->SetClientTrackerCallback(tracker);
    StreamSetStateEventInternal event;
    BuildStreamSetStateEventInternal(event, fdp);
    callback->UnmuteStreamImpl(event);
    callback->UnsetClientTrackerCallback();
    delete callback;
}

void SvcPausedStreamImplFuzzTest(FuzzedDataProvider &fdp)
{
    auto callback = new (std::nothrow) AudioClientTrackerCallbackService();
    CHECK_AND_RETURN(callback != nullptr);
    auto tracker = std::make_shared<AudioClientTrackerFuzzMock>();
    callback->SetClientTrackerCallback(tracker);
    StreamSetStateEventInternal event;
    BuildStreamSetStateEventInternal(event, fdp);
    callback->PausedStreamImpl(event);
    callback->UnsetClientTrackerCallback();
    delete callback;
}

void SvcSetLowPowerVolumeImplFuzzTest(FuzzedDataProvider &fdp)
{
    auto callback = new (std::nothrow) AudioClientTrackerCallbackService();
    CHECK_AND_RETURN(callback != nullptr);
    auto tracker = std::make_shared<AudioClientTrackerFuzzMock>();
    callback->SetClientTrackerCallback(tracker);
    callback->SetLowPowerVolumeImpl(fdp.ConsumeFloatingPoint<float>());
    callback->UnsetClientTrackerCallback();
    delete callback;
}

void SvcResumeStreamImplFuzzTest(FuzzedDataProvider &fdp)
{
    auto callback = new (std::nothrow) AudioClientTrackerCallbackService();
    CHECK_AND_RETURN(callback != nullptr);
    auto tracker = std::make_shared<AudioClientTrackerFuzzMock>();
    callback->SetClientTrackerCallback(tracker);
    StreamSetStateEventInternal event;
    BuildStreamSetStateEventInternal(event, fdp);
    callback->ResumeStreamImpl(event);
    callback->UnsetClientTrackerCallback();
    delete callback;
}

void SvcSetOffloadModeImplFuzzTest(FuzzedDataProvider &fdp)
{
    auto callback = new (std::nothrow) AudioClientTrackerCallbackService();
    CHECK_AND_RETURN(callback != nullptr);
    auto tracker = std::make_shared<AudioClientTrackerFuzzMock>();
    callback->SetClientTrackerCallback(tracker);
    callback->SetOffloadModeImpl(fdp.ConsumeIntegral<int32_t>(), fdp.ConsumeBool());
    callback->UnsetClientTrackerCallback();
    delete callback;
}

void SvcUnsetOffloadModeImplFuzzTest(FuzzedDataProvider &fdp)
{
    auto callback = new (std::nothrow) AudioClientTrackerCallbackService();
    CHECK_AND_RETURN(callback != nullptr);
    auto tracker = std::make_shared<AudioClientTrackerFuzzMock>();
    callback->SetClientTrackerCallback(tracker);
    callback->UnsetOffloadModeImpl();
    callback->UnsetClientTrackerCallback();
    delete callback;
}

void SvcGetLowPowerVolumeImplFuzzTest(FuzzedDataProvider &fdp)
{
    auto callback = new (std::nothrow) AudioClientTrackerCallbackService();
    CHECK_AND_RETURN(callback != nullptr);
    auto tracker = std::make_shared<AudioClientTrackerFuzzMock>();
    callback->SetClientTrackerCallback(tracker);
    float volume = fdp.ConsumeFloatingPoint<float>();
    callback->GetLowPowerVolumeImpl(volume);
    callback->UnsetClientTrackerCallback();
    delete callback;
}

void SvcGetSingleStreamVolumeImplFuzzTest(FuzzedDataProvider &fdp)
{
    auto callback = new (std::nothrow) AudioClientTrackerCallbackService();
    CHECK_AND_RETURN(callback != nullptr);
    auto tracker = std::make_shared<AudioClientTrackerFuzzMock>();
    callback->SetClientTrackerCallback(tracker);
    float volume = fdp.ConsumeFloatingPoint<float>();
    callback->GetSingleStreamVolumeImpl(volume);
    callback->UnsetClientTrackerCallback();
    delete callback;
}

// ==================== audio_policy_manager_listener.cpp ====================

void LstOnInterruptFuzzTest(FuzzedDataProvider &fdp)
{
    sptr<PolicyManagerListenerFuzzMock> listener = sptr<PolicyManagerListenerFuzzMock>::MakeSptr();
    CHECK_AND_RETURN(listener != nullptr);
    AudioPolicyManagerListenerCallback callback(listener);
    InterruptEventInternal event;
    event.eventType = static_cast<InterruptType>(fdp.ConsumeIntegral<int32_t>());
    event.forceType = static_cast<InterruptForceType>(fdp.ConsumeIntegral<int32_t>());
    event.hintType = static_cast<InterruptHint>(fdp.ConsumeIntegral<int32_t>());
    event.duckVolume = fdp.ConsumeFloatingPoint<float>();
    event.callbackToApp = fdp.ConsumeBool();
    event.eventTimestamp = fdp.ConsumeIntegral<int64_t>();
    callback.OnInterrupt(event);
}

void LstOnAvailableDeviceChangeFuzzTest(FuzzedDataProvider &fdp)
{
    sptr<PolicyManagerListenerFuzzMock> listener = sptr<PolicyManagerListenerFuzzMock>::MakeSptr();
    CHECK_AND_RETURN(listener != nullptr);
    AudioPolicyManagerListenerCallback callback(listener);
    AudioDeviceUsage usage = static_cast<AudioDeviceUsage>(fdp.ConsumeIntegral<uint32_t>());
    DeviceChangeAction deviceChangeAction;
    deviceChangeAction.type = static_cast<DeviceChangeType>(fdp.ConsumeIntegral<int32_t>());
    deviceChangeAction.flag = static_cast<DeviceFlag>(fdp.ConsumeIntegral<int32_t>());
    callback.OnAvailableDeviceChange(usage, deviceChangeAction);
}

void LstOnQueryClientTypeFuzzTest(FuzzedDataProvider &fdp)
{
    sptr<PolicyManagerListenerFuzzMock> listener = sptr<PolicyManagerListenerFuzzMock>::MakeSptr();
    CHECK_AND_RETURN(listener != nullptr);
    AudioPolicyManagerListenerCallback callback(listener);
    callback.OnQueryClientType(GetFuzzString(fdp), fdp.ConsumeIntegral<uint32_t>());
}

void LstOnCheckClientInfoFuzzTest(FuzzedDataProvider &fdp)
{
    sptr<PolicyManagerListenerFuzzMock> listener = sptr<PolicyManagerListenerFuzzMock>::MakeSptr();
    CHECK_AND_RETURN(listener != nullptr);
    AudioPolicyManagerListenerCallback callback(listener);
    int32_t uid = fdp.ConsumeIntegral<int32_t>();
    callback.OnCheckClientInfo(GetFuzzString(fdp), uid, fdp.ConsumeIntegral<int32_t>());
}

void LstOnQueryAllowedPlaybackFuzzTest(FuzzedDataProvider &fdp)
{
    sptr<PolicyManagerListenerFuzzMock> listener = sptr<PolicyManagerListenerFuzzMock>::MakeSptr();
    CHECK_AND_RETURN(listener != nullptr);
    AudioPolicyManagerListenerCallback callback(listener);
    callback.OnQueryAllowedPlayback(fdp.ConsumeIntegral<int32_t>(), fdp.ConsumeIntegral<int32_t>());
}

void LstOnBackgroundMuteFuzzTest(FuzzedDataProvider &fdp)
{
    sptr<PolicyManagerListenerFuzzMock> listener = sptr<PolicyManagerListenerFuzzMock>::MakeSptr();
    CHECK_AND_RETURN(listener != nullptr);
    AudioPolicyManagerListenerCallback callback(listener);
    callback.OnBackgroundMute(fdp.ConsumeIntegral<int32_t>());
}

void LstOnQueryBundleNameIsInListFuzzTest(FuzzedDataProvider &fdp)
{
    sptr<PolicyManagerListenerFuzzMock> listener = sptr<PolicyManagerListenerFuzzMock>::MakeSptr();
    CHECK_AND_RETURN(listener != nullptr);
    AudioPolicyManagerListenerCallback callback(listener);
    callback.OnQueryBundleNameIsInList(GetFuzzString(fdp), GetFuzzString(fdp));
}

void LstOnQueryIsForceGetDevByVolumeTypeFuzzTest(FuzzedDataProvider &fdp)
{
    sptr<PolicyManagerListenerFuzzMock> listener = sptr<PolicyManagerListenerFuzzMock>::MakeSptr();
    CHECK_AND_RETURN(listener != nullptr);
    AudioPolicyManagerListenerCallback callback(listener);
    callback.OnQueryIsForceGetDevByVolumeType(GetFuzzString(fdp));
}

void LstOnQueryUseSystemPreferredDeviceForVolumeFuzzTest(FuzzedDataProvider &fdp)
{
    sptr<PolicyManagerListenerFuzzMock> listener = sptr<PolicyManagerListenerFuzzMock>::MakeSptr();
    CHECK_AND_RETURN(listener != nullptr);
    AudioPolicyManagerListenerCallback callback(listener);
    callback.OnQueryUseSystemPreferredDeviceForVolume(GetFuzzString(fdp));
}

// ==================== Dispatch Table ====================

TestPtr g_testPtrs[] = {
    // audio_client_tracker_callback_service.cpp
    SvcMuteStreamImplFuzzTest,
    SvcUnmuteStreamImplFuzzTest,
    SvcPausedStreamImplFuzzTest,
    SvcSetLowPowerVolumeImplFuzzTest,
    SvcResumeStreamImplFuzzTest,
    SvcSetOffloadModeImplFuzzTest,
    SvcUnsetOffloadModeImplFuzzTest,
    SvcGetLowPowerVolumeImplFuzzTest,
    SvcGetSingleStreamVolumeImplFuzzTest,
    // audio_policy_manager_listener.cpp
    LstOnInterruptFuzzTest,
    LstOnAvailableDeviceChangeFuzzTest,
    LstOnQueryClientTypeFuzzTest,
    LstOnCheckClientInfoFuzzTest,
    LstOnQueryAllowedPlaybackFuzzTest,
    LstOnBackgroundMuteFuzzTest,
    LstOnQueryBundleNameIsInListFuzzTest,
    LstOnQueryIsForceGetDevByVolumeTypeFuzzTest,
    LstOnQueryUseSystemPreferredDeviceForVolumeFuzzTest,
};

void Test(FuzzedDataProvider &fdp)
{
    uint32_t len = sizeof(g_testPtrs) / sizeof(g_testPtrs[0]);
    if (len > 0) {
        g_testPtrs[fdp.ConsumeIntegralInRange<uint32_t>(0, len - 1)](fdp);
    }
}

} // namespace AudioStandard
} // namespace OHOS

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) { return 0; }
    FuzzedDataProvider fdp(data, size);
    OHOS::AudioStandard::Test(fdp);
    return 0;
}
