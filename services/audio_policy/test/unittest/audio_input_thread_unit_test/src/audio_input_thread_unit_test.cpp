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

#include "audio_errors.h"
#include "audio_input_thread_unit_test.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

void AudioInputThreadUnitTest::SetUpTestCase(void) {}
void AudioInputThreadUnitTest::TearDownTestCase(void) {}
void AudioInputThreadUnitTest::SetUp(void) {}
void AudioInputThreadUnitTest::TearDown(void) {}

/**
* @tc.name  : Test AudioInputThread.
* @tc.number: AudioInputThreadUnitTest_001.
* @tc.desc  : Test AudioAnalogHeadsetDeviceCheck.
*/
HWTEST_F(AudioInputThreadUnitTest, AudioInputThreadUnitTest_001, TestSize.Level1)
{
    input_event evt;
    evt.code = SW_HEADPHONE_INSERT;
    auto result = AudioInputThread::AudioAnalogHeadsetDeviceCheck(evt);
    EXPECT_EQ(result, SUCCESS);

    evt.code = SW_MICROPHONE_INSERT;
    result = AudioInputThread::AudioAnalogHeadsetDeviceCheck(evt);
    EXPECT_EQ(result, SUCCESS);

    evt.code = SW_LINEOUT_INSERT;
    result = AudioInputThread::AudioAnalogHeadsetDeviceCheck(evt);
    EXPECT_EQ(result, SUCCESS);

    evt.code = SW_LINEIN_INSERT;
    result = AudioInputThread::AudioAnalogHeadsetDeviceCheck(evt);
    EXPECT_EQ(result, ERROR);
}

/**
* @tc.name  : Test AudioInputThread.
* @tc.number: AudioInputThreadUnitTest_002.
* @tc.desc  : Test AudioPnpInputOpen.
*/
HWTEST_F(AudioInputThreadUnitTest, AudioInputThreadUnitTest_002, TestSize.Level1)
{
    auto result = AudioInputThread::AudioPnpInputOpen();
    EXPECT_EQ(result, SUCCESS);
}

/**
* @tc.name  : Test AudioInputThread.
* @tc.number: AudioInputThreadUnitTest_003.
* @tc.desc  : Test AudioPnpInputClose without open.
*/
HWTEST_F(AudioInputThreadUnitTest, AudioInputThreadUnitTest_003, TestSize.Level1)
{
    auto result = AudioInputThread::AudioPnpInputClose();
    EXPECT_EQ(result, SUCCESS);
}

/**
* @tc.name  : Test AudioInputThread.
* @tc.number: AudioInputThreadUnitTest_004.
* @tc.desc  : Test AudioPnpInputClose after open.
*/
HWTEST_F(AudioInputThreadUnitTest, AudioInputThreadUnitTest_004, TestSize.Level1)
{
    AudioInputThread::AudioPnpInputOpen();
    auto result = AudioInputThread::AudioPnpInputClose();
    EXPECT_EQ(result, SUCCESS);
}

/**
* @tc.name  : Test AudioInputThread.
* @tc.number: AudioInputThreadUnitTest_005.
* @tc.desc  : Test AudioPnpInputClose called repeatedly.
*/
HWTEST_F(AudioInputThreadUnitTest, AudioInputThreadUnitTest_005, TestSize.Level1)
{
    AudioInputThread::AudioPnpInputOpen();
    auto result = AudioInputThread::AudioPnpInputClose();
    EXPECT_EQ(result, SUCCESS);
    result = AudioInputThread::AudioPnpInputClose();
    EXPECT_EQ(result, SUCCESS);
}

/**
* @tc.name  : Test AudioInputThread.
* @tc.number: AudioInputThreadUnitTest_006.
* @tc.desc  : Test AudioPnpInputOpen and AudioPnpInputClose cycles.
*/
HWTEST_F(AudioInputThreadUnitTest, AudioInputThreadUnitTest_006, TestSize.Level1)
{
    AudioInputThread::AudioPnpInputOpen();
    EXPECT_EQ(AudioInputThread::AudioPnpInputClose(), SUCCESS);
    AudioInputThread::AudioPnpInputOpen();
    EXPECT_EQ(AudioInputThread::AudioPnpInputClose(), SUCCESS);
}
} // namespace AudioStandard
} // namespace OHOS
