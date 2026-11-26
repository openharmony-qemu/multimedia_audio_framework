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

#include <fuzzer/FuzzedDataProvider.h>

#include "microphone_descriptor.h"

namespace OHOS {
namespace AudioStandard {
using namespace std;

const size_t FUZZ_INPUT_SIZE_THRESHOLD = 10;

const DeviceType DeviceTypeVec[] = {
    DEVICE_TYPE_NONE,
    DEVICE_TYPE_INVALID,
    DEVICE_TYPE_EARPIECE,
    DEVICE_TYPE_SPEAKER,
    DEVICE_TYPE_WIRED_HEADSET,
    DEVICE_TYPE_WIRED_HEADPHONES,
    DEVICE_TYPE_BLUETOOTH_SCO,
    DEVICE_TYPE_BLUETOOTH_A2DP,
    DEVICE_TYPE_BLUETOOTH_A2DP_IN,
    DEVICE_TYPE_MIC,
    DEVICE_TYPE_WAKEUP,
    DEVICE_TYPE_USB_HEADSET,
    DEVICE_TYPE_DP,
    DEVICE_TYPE_REMOTE_CAST,
    DEVICE_TYPE_USB_DEVICE,
    DEVICE_TYPE_ACCESSORY,
    DEVICE_TYPE_REMOTE_DAUDIO,
    DEVICE_TYPE_HDMI,
    DEVICE_TYPE_LINE_DIGITAL,
    DEVICE_TYPE_NEARLINK,
    DEVICE_TYPE_NEARLINK_IN,
    DEVICE_TYPE_FILE_SINK,
    DEVICE_TYPE_FILE_SOURCE,
    DEVICE_TYPE_EXTERN_CABLE,
    DEVICE_TYPE_DEFAULT,
    DEVICE_TYPE_USB_ARM_HEADSET,
    DEVICE_TYPE_MAX,
};

void MicrophoneDescriptor1FuzzTest(FuzzedDataProvider &fdp)
{
    int32_t id = fdp.ConsumeIntegral<int32_t>();
    DeviceType deviceType = fdp.PickValueInArray(DeviceTypeVec);
    int32_t groupId = fdp.ConsumeIntegral<int32_t>();
    int32_t sensitivity = fdp.ConsumeIntegral<int32_t>();
    MicrophoneDescriptor microphoneDescriptor(id, deviceType, groupId, sensitivity);
}

void MicrophoneDescriptor2FuzzTest(FuzzedDataProvider &fdp)
{
    sptr<MicrophoneDescriptor> micDesc = new (std::nothrow) MicrophoneDescriptor();
    if (micDesc == nullptr) {
        return;
    }
    micDesc->micId_ = fdp.ConsumeIntegral<int32_t>();
    MicrophoneDescriptor microphoneDescriptor(micDesc);
}

void OperatorFuzzTest(FuzzedDataProvider &fdp)
{
    int32_t id = fdp.ConsumeIntegral<int32_t>();
    DeviceType deviceType = fdp.PickValueInArray(DeviceTypeVec);
    int32_t groupId = fdp.ConsumeIntegral<int32_t>();
    int32_t sensitivity = fdp.ConsumeIntegral<int32_t>();
    MicrophoneDescriptor microphoneDescriptor(id, deviceType, groupId, sensitivity);
    MicrophoneDescriptor microphoneDescriptor2(microphoneDescriptor);
}

void MarshallingFuzzTest(FuzzedDataProvider &fdp)
{
    int32_t id = fdp.ConsumeIntegral<int32_t>();
    DeviceType deviceType = fdp.PickValueInArray(DeviceTypeVec);
    int32_t groupId = fdp.ConsumeIntegral<int32_t>();
    int32_t sensitivity = fdp.ConsumeIntegral<int32_t>();
    MicrophoneDescriptor microphoneDescriptor(id, deviceType, groupId, sensitivity);
    Parcel parcel;
    microphoneDescriptor.Marshalling(parcel);
}

void UnmarshallingFuzzTest(FuzzedDataProvider &fdp)
{
    int32_t id = fdp.ConsumeIntegral<int32_t>();
    DeviceType deviceType = fdp.PickValueInArray(DeviceTypeVec);
    int32_t groupId = fdp.ConsumeIntegral<int32_t>();
    int32_t sensitivity = fdp.ConsumeIntegral<int32_t>();
    MicrophoneDescriptor microphoneDescriptor(id, deviceType, groupId, sensitivity);
    Parcel parcel;
    microphoneDescriptor.Marshalling(parcel);
    auto micDescShared = std::shared_ptr<MicrophoneDescriptor>(MicrophoneDescriptor::Unmarshalling(parcel));
    if (micDescShared == nullptr) {
        return;
    }
}

void Test(FuzzedDataProvider &fdp)
{
    auto func = fdp.PickValueInArray({
        MicrophoneDescriptor1FuzzTest,
        MicrophoneDescriptor2FuzzTest,
        OperatorFuzzTest,
        MarshallingFuzzTest,
        UnmarshallingFuzzTest,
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
