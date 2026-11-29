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

#include "audio_common_log.h"
#include "audio_offload_stream.h"
#include <fuzzer/FuzzedDataProvider.h>
using namespace std;

namespace OHOS {
namespace AudioStandard {

typedef void (*TestPtr)();

static const size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;

void FuzzTestGetOffloadSessionId(FuzzedDataProvider& fdp)
{
    AudioOffloadStream &testModule = AudioOffloadStream::GetInstance();
    testModule.GetOffloadSessionId(static_cast<OffloadAdapter>(fdp.ConsumeIntegral<int32_t>()));
}

void FuzzTestSetOffloadStatus(FuzzedDataProvider& fdp)
{
    AudioOffloadStream &testModule = AudioOffloadStream::GetInstance();
    testModule.SetOffloadStatus(
        static_cast<OffloadAdapter>(fdp.ConsumeIntegral<int32_t>()),
        fdp.ConsumeIntegral<uint32_t>(),
        fdp.ConsumeIntegral<uint32_t>());
}

void FuzzTestUnsetOffloadStatus(FuzzedDataProvider& fdp)
{
    AudioOffloadStream &testModule = AudioOffloadStream::GetInstance();
    testModule.UnsetOffloadStatus(fdp.ConsumeIntegral<uint32_t>());
}

void FuzzTestHandlePowerStateChanged(FuzzedDataProvider& fdp)
{
    AudioOffloadStream &testModule = AudioOffloadStream::GetInstance();
    testModule.HandlePowerStateChanged(static_cast<PowerMgr::PowerState>(fdp.ConsumeIntegral<int32_t>()));
}

void FuzzTestUpdateOffloadStatusFromUpdateTracker(FuzzedDataProvider& fdp)
{
    AudioOffloadStream &testModule = AudioOffloadStream::GetInstance();
    testModule.UpdateOffloadStatusFromUpdateTracker(
        fdp.ConsumeIntegral<uint32_t>(),
        static_cast<RendererState>(fdp.ConsumeIntegral<int32_t>()));
}

void FuzzTestDump(FuzzedDataProvider& fdp)
{
    AudioOffloadStream &testModule = AudioOffloadStream::GetInstance();
    std::string fuzzStr = std::to_string(fdp.ConsumeIntegral<uint32_t>());
    testModule.Dump(fuzzStr);
}

void Test(FuzzedDataProvider& fdp)
{
    auto func = fdp.PickValueInArray({
    FuzzTestGetOffloadSessionId,
    FuzzTestSetOffloadStatus,
    FuzzTestUnsetOffloadStatus,
    FuzzTestHandlePowerStateChanged,
    FuzzTestUpdateOffloadStatusFromUpdateTracker,
    FuzzTestDump,
    });
    func(fdp);
}
} // namespace AudioStandard
} // namespace OHOS

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < OHOS::AudioStandard::FUZZ_INPUT_SIZE_THRESHOLD) {
        return 0;
    }
    FuzzedDataProvider fdp(data, size);
    OHOS::AudioStandard::Test(fdp);
    return 0;
}
