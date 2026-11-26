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

#include <cstdint>
#include <memory>
#include <string>

#include <fuzzer/FuzzedDataProvider.h>

#include "audio_info.h"
#include "audio_interrupt_types.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

const size_t THRESHOLD = 10;
constexpr size_t MAX_RANDOM_STRING_LENGTH = 128;
constexpr uint8_t CONNECT_TYPE_COUNT = 2; // CONNECT_TYPE_LOCAL / CONNECT_TYPE_DISTRIBUTED

void FillInterruptGroupInfo(InterruptGroupInfo &interruptGroupInfo, FuzzedDataProvider &fdp)
{
    interruptGroupInfo.interruptGroupId_ = fdp.ConsumeIntegral<int32_t>();
    interruptGroupInfo.mappingId_ = fdp.ConsumeIntegral<int32_t>();
    interruptGroupInfo.groupName_ = fdp.ConsumeRandomLengthString(MAX_RANDOM_STRING_LENGTH);
    interruptGroupInfo.networkId_ = fdp.ConsumeRandomLengthString(MAX_RANDOM_STRING_LENGTH);
    interruptGroupInfo.connectType_ = static_cast<ConnectType>(
        fdp.ConsumeIntegral<uint8_t>() % CONNECT_TYPE_COUNT);
}

void MarshallingFuzzTest(FuzzedDataProvider &fdp)
{
    InterruptGroupInfo interruptGroupInfo;
    FillInterruptGroupInfo(interruptGroupInfo, fdp);
    Parcel parcel;
    interruptGroupInfo.Marshalling(parcel);
}

void UnmarshallingFuzzTest(FuzzedDataProvider &fdp)
{
    InterruptGroupInfo interruptGroupInfo;
    FillInterruptGroupInfo(interruptGroupInfo, fdp);
    Parcel parcel;
    interruptGroupInfo.Marshalling(parcel);
    std::shared_ptr<InterruptGroupInfo> groupInfo(InterruptGroupInfo::Unmarshalling(parcel));
}

void Test(FuzzedDataProvider &fdp)
{
    auto func = fdp.PickValueInArray({
    MarshallingFuzzTest,
    UnmarshallingFuzzTest,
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
