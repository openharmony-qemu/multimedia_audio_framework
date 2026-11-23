/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#ifndef SLE_AUDIO_DEVICE_MANAGER_UNIT_TEST_H
#define SLE_AUDIO_DEVICE_MANAGER_UNIT_TEST_H

#include "gtest/gtest.h"
#include "sle_audio_device_manager.h"
#include "audio_errors.h"

#include <functional>
#include <utility>
#include <vector>

namespace OHOS {
namespace AudioStandard {

class SleAudioDeviceManagerUnitTest : public testing::Test {
public:
    // SetUpTestCase: Called before all test cases
    static void SetUpTestCase(void);
    // TearDownTestCase: Called after all test case
    static void TearDownTestCase(void);
    // SetUp: Called before each test cases
    void SetUp(void);
    // TearDown: Called after each test cases
    void TearDown(void);
};

class IStandardSleAudioOperationCallbackTest : public IStandardSleAudioOperationCallback {
public:
    sptr<IRemoteObject> AsObject() override
    {
        return nullptr;
    }

    int32_t GetSleAudioDeviceList(std::vector<AudioDeviceDescriptor> &devices) override
    {
        return SUCCESS;
    }

    int32_t GetSleVirtualAudioDeviceList(std::vector<AudioDeviceDescriptor> &devices) override
    {
        return SUCCESS;
    }

    int32_t IsInBandRingOpen(const std::string &device, bool &ret) override
    {
        ret = true;
        return 0;
    }

    int32_t GetSupportStreamType(const std::string &device, uint32_t &retType) override
    {
        retType = SUCCESS;
        return 0;
    }

    // Test switches to simulate failures of the nearlink service.
    bool setActiveSinkDeviceFail = false;
    bool startPlayingFail = false;
    // Counts the SetActiveSinkDevice calls, so cases can verify the migration reaches the nearlink service.
    int32_t setActiveSinkDeviceCalls = 0;

    int32_t SetActiveSinkDevice(const std::string &device, uint32_t streamType, int32_t &ret) override
    {
        setActiveSinkDeviceCalls++;
        if (setActiveSinkDeviceFail) {
            ret = ERROR;
            return ERROR;
        }
        ret = SUCCESS;
        return SUCCESS;
    }

    // Invoked when the nearlink service is asked to start a stream, so cases can inject the record changes
    // that happen during the migration window.
    std::function<void(const std::string &)> startPlayingHook;

    int32_t StartPlaying(const std::string &device, uint32_t streamType, int32_t timeoutMs, int32_t &ret) override
    {
        if (startPlayingFail) {
            ret = ERROR;
            return ERROR;
        }
        if (startPlayingHook != nullptr) {
            startPlayingHook(device);
        }
        ret = SUCCESS;
        return SUCCESS;
    }

    // Records the stream type passed to the nearlink service, so cases can verify which type is notified.
    std::vector<std::pair<std::string, uint32_t>> stoppedStreamTypes;

    int32_t StopPlaying(const std::string &device, uint32_t streamType, int32_t &ret) override
    {
        stoppedStreamTypes.emplace_back(device, streamType);
        ret = SUCCESS;
        return SUCCESS;
    }

    int32_t ConnectAllowedProfiles(const std::string &remoteAddr, int32_t &ret) override
    {
        ret = SUCCESS;
        return SUCCESS;
    }

    int32_t SetDeviceAbsVolume(const std::string &remoteAddr, uint32_t volume, uint32_t streamType,
        int32_t &ret) override
    {
        ret = SUCCESS;
        return SUCCESS;
    }

    int32_t SendUserSelection(const std::string &device, uint32_t streamType, int32_t eventType, int32_t &ret) override
    {
        ret = SUCCESS;
        return SUCCESS;
    }

    int32_t GetRenderPosition(const std::string &device, uint32_t &delayValue) override
    {
        delayValue = 0;
        return SUCCESS;
    }

    int32_t GetDeviceProductId(const std::string &remoteAddr, std::string &productId) override
    {
        productId = "";
        return SUCCESS;
    }

    int32_t IsAudioLoopbackSupported(const std::string &remoteAddr, bool &ret) override
    {
        ret = !remoteAddr.empty();
        return SUCCESS;
    }
};

} // namespace AudioStandard
} // namespace OHOS
#endif // SLE_AUDIO_DEVICE_MANAGER_UNIT_TEST_H
