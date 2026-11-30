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

#include <iostream>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "audio_info.h"
#include "audio_policy_server.h"
#include "audio_policy_service.h"
#include "audio_device_info.h"
#include "audio_utils.h"
#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"
#include "access_token.h"
#include "audio_channel_blend.h"
#include "volume_ramp.h"
#include "audio_speed.h"

#include "audio_policy_utils.h"
#include "audio_stream_descriptor.h"
#include "audio_limiter_manager.h"
#include "dfx_msg_manager.h"

#include "audio_source_clock.h"
#include "capturer_clock_manager.h"
#include "hpae_policy_manager.h"
#include "audio_policy_state_monitor.h"
#include <fuzzer/FuzzedDataProvider.h>
namespace OHOS {
namespace AudioStandard {
using namespace std;

const size_t THRESHOLD = 10;
static const std::time_t AUDIO_SESSION_TIME_OUT_DURATION_TEST_S = 3;

typedef void (*TestFuncs)();

class AudioPolicyStateMonitorCallbackMocker : public AudioPolicyStateMonitorCallback {
public:
    void OnTimeOut() override {}
};

void UnRegisterCallbackFuzzTest(FuzzedDataProvider& fdp)
{
    const shared_ptr<AudioPolicyStateMonitor> g_audioPolicyStateMonitor =
        DelayedSingleton<AudioPolicyStateMonitor>::GetInstance();
    auto cb = std::make_shared<AudioPolicyStateMonitorCallbackMocker>();
    int32_t callbackTypeCount = static_cast<int32_t>(CallbackType::REPEAT) + 1;
    CallbackType callbackType = static_cast<CallbackType>(fdp.ConsumeIntegral<uint8_t>() % callbackTypeCount);
    int32_t cbId = g_audioPolicyStateMonitor->RegisterCallback(
        cb,
        AUDIO_SESSION_TIME_OUT_DURATION_TEST_S,
        callbackType);
    g_audioPolicyStateMonitor->UnRegisterCallback(cbId);
}

void FreeCbIdFuzzTest(FuzzedDataProvider& fdp)
{
    auto audioPolicyStateMonitor = std::make_shared<AudioPolicyStateMonitor>();
    int32_t cbId = fdp.ConsumeIntegral<int32_t>();
    audioPolicyStateMonitor->FreeCbId(cbId);
}

void Test(FuzzedDataProvider& fdp)
{
    auto func = fdp.PickValueInArray({
    UnRegisterCallbackFuzzTest,
    FreeCbIdFuzzTest,
    });
    func(fdp);
}
} // namespace AudioStandard
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < OHOS::AudioStandard::THRESHOLD) {
        return 0;
    }
    FuzzedDataProvider fdp(data, size);
    OHOS::AudioStandard::Test(fdp);
    return 0;
}
