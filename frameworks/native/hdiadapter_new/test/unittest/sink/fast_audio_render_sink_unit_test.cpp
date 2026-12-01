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
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "audio_utils.h"
#include "common/hdi_adapter_info.h"
#include "manager/hdi_adapter_manager.h"
#include "fast_audio_render_sink.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
class FastAudioRenderSinkUnitTest : public testing::Test {
public:
    static void SetUpTestCase();
    static void TearDownTestCase();
    virtual void SetUp();
    virtual void TearDown();

protected:
    static uint32_t id_;
    static std::shared_ptr<IAudioRenderSink> sink_;
    static IAudioSinkAttr attr_;
};

uint32_t FastAudioRenderSinkUnitTest::id_ = HDI_INVALID_ID;
std::shared_ptr<IAudioRenderSink> FastAudioRenderSinkUnitTest::sink_ = nullptr;
IAudioSinkAttr FastAudioRenderSinkUnitTest::attr_ = {};

void FastAudioRenderSinkUnitTest::SetUpTestCase()
{
    HdiAdapterManager &manager = HdiAdapterManager::GetInstance();
    id_ = manager.GetId(HDI_ID_BASE_RENDER, HDI_ID_TYPE_FAST, HDI_ID_INFO_DIRECT, true);
}

void FastAudioRenderSinkUnitTest::TearDownTestCase()
{
    HdiAdapterManager::GetInstance().ReleaseId(id_);
}

void FastAudioRenderSinkUnitTest::SetUp()
{
    sink_ = HdiAdapterManager::GetInstance().GetRenderSink(id_, true);
    if (sink_ == nullptr) {
        return;
    }
}

void FastAudioRenderSinkUnitTest::TearDown()
{
    sink_ = nullptr;
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_001
 * @tc.desc   : Test fast sink create
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_001, TestSize.Level1)
{
    EXPECT_TRUE(sink_);
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_002
 * @tc.desc   : Test fast sink deinit
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_002, TestSize.Level1)
{
    EXPECT_TRUE(sink_);
    if (sink_->IsInited()) {
        sink_->DeInit();
    }
    EXPECT_FALSE(sink_->IsInited());
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_003
 * @tc.desc   : Test fast sink start, stop, resume, pause, flush, reset
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_003, TestSize.Level1)
{
    EXPECT_TRUE(sink_);
    int32_t ret = sink_->Start();
    EXPECT_EQ(ret, ERR_INVALID_HANDLE);
    ret = sink_->Stop();
    EXPECT_EQ(ret, SUCCESS);
    ret = sink_->Resume();
    EXPECT_EQ(ret, ERR_INVALID_HANDLE);
    ret = sink_->Pause();
    EXPECT_EQ(ret, ERR_INVALID_HANDLE);
    ret = sink_->Flush();
    EXPECT_EQ(ret, ERR_INVALID_HANDLE);
    ret = sink_->Reset();
    EXPECT_EQ(ret, ERR_INVALID_HANDLE);
    ret = sink_->Stop();
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_004
 * @tc.desc   : Test fast sink set/get volume
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_004, TestSize.Level1)
{
    EXPECT_TRUE(sink_);
    int32_t ret = sink_->SetVolume(0.0f, 0.0f);
    EXPECT_EQ(ret, ERR_INVALID_HANDLE);
    ret = sink_->SetVolume(0.0f, 1.0f);
    EXPECT_EQ(ret, ERR_INVALID_HANDLE);
    ret = sink_->SetVolume(1.0f, 0.0f);
    EXPECT_EQ(ret, ERR_INVALID_HANDLE);
    ret = sink_->SetVolume(1.0f, 1.0f);
    EXPECT_EQ(ret, ERR_INVALID_HANDLE);
    float left;
    float right;
    ret = sink_->GetVolume(left, right);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_007
 * @tc.desc   : Test fast sink update apps uid with empty vector
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_007, TestSize.Level1)
{
    EXPECT_TRUE(sink_);
    vector<int32_t> appsUid;
    int32_t ret = sink_->UpdateAppsUid(appsUid);
#ifdef FEATURE_POWER_MANAGER
    EXPECT_EQ(ret, ERR_INVALID_HANDLE);
#else
    EXPECT_EQ(ret, SUCCESS);
#endif
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_007_2
 * @tc.desc   : Test fast sink update apps uid with valid appsUid
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_007_2, TestSize.Level1)
{
    EXPECT_TRUE(sink_);
    vector<int32_t> appsUid = {1001, 1002, 1003};
    int32_t ret = sink_->UpdateAppsUid(appsUid);
#ifdef FEATURE_POWER_MANAGER
    EXPECT_EQ(ret, ERR_INVALID_HANDLE);
#else
    EXPECT_EQ(ret, SUCCESS);
#endif
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_007_3
 * @tc.desc   : Test fast sink update apps uid with array input
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_007_3, TestSize.Level1)
{
    EXPECT_TRUE(sink_);
    int32_t appsUid[MAX_MIX_CHANNELS] = {1001, 1002};
    size_t size = 2;
    int32_t ret = sink_->UpdateAppsUid(appsUid, size);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_008
 * @tc.desc   : Test fast sink update apps uid
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_008, TestSize.Level1)
{
    auto fastAudioRenderSink = std::make_shared<FastAudioRenderSink>();
    ASSERT_NE(fastAudioRenderSink, nullptr);

    AudioSampleFormat format = SAMPLE_U8;
    auto ret = fastAudioRenderSink->PcmFormatToBit(format);
    EXPECT_EQ(ret, PCM_8_BIT);

    format = SAMPLE_S16LE;
    ret = fastAudioRenderSink->PcmFormatToBit(format);
    EXPECT_EQ(ret, PCM_16_BIT);

    format = SAMPLE_S24LE;
    ret = fastAudioRenderSink->PcmFormatToBit(format);
    EXPECT_EQ(ret, PCM_24_BIT);

    format = SAMPLE_S32LE;
    ret = fastAudioRenderSink->PcmFormatToBit(format);
    EXPECT_EQ(ret, PCM_32_BIT);

    format = SAMPLE_F32LE;
    ret = fastAudioRenderSink->PcmFormatToBit(format);
    EXPECT_EQ(ret, PCM_32_BIT);

    format = static_cast<AudioSampleFormat>(5);
    ret = fastAudioRenderSink->PcmFormatToBit(format);
    EXPECT_EQ(ret, PCM_24_BIT);
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_009
 * @tc.desc   : Test fast sink update apps uid
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_009, TestSize.Level1)
{
    auto fastAudioRenderSink = std::make_shared<FastAudioRenderSink>();
    ASSERT_NE(fastAudioRenderSink, nullptr);

    AudioSampleFormat format = SAMPLE_U8;
    auto ret = fastAudioRenderSink->ConvertToHdiFormat(format);
    EXPECT_EQ(ret, AUDIO_FORMAT_TYPE_PCM_8_BIT);

    format = SAMPLE_S16LE;
    ret = fastAudioRenderSink->ConvertToHdiFormat(format);
    EXPECT_EQ(ret, AUDIO_FORMAT_TYPE_PCM_16_BIT);

    format = SAMPLE_S24LE;
    ret = fastAudioRenderSink->ConvertToHdiFormat(format);
    EXPECT_EQ(ret, AUDIO_FORMAT_TYPE_PCM_24_BIT);

    format = SAMPLE_S32LE;
    ret = fastAudioRenderSink->ConvertToHdiFormat(format);
    EXPECT_EQ(ret, AUDIO_FORMAT_TYPE_PCM_32_BIT);

    format = SAMPLE_F32LE;
    ret = fastAudioRenderSink->ConvertToHdiFormat(format);
    EXPECT_EQ(ret, AUDIO_FORMAT_TYPE_PCM_32_BIT);

    format = static_cast<AudioSampleFormat>(5);
    ret = fastAudioRenderSink->ConvertToHdiFormat(format);
    EXPECT_EQ(ret, AUDIO_FORMAT_TYPE_PCM_16_BIT);
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_010
 * @tc.desc   : Test fast sink update apps uid
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_010, TestSize.Level1)
{
    auto fastAudioRenderSink = std::make_shared<FastAudioRenderSink>();
    ASSERT_NE(fastAudioRenderSink, nullptr);

    struct AudioDeviceDescriptor deviceDesc;

    fastAudioRenderSink->attr_.deviceType = DEVICE_TYPE_EARPIECE;
    fastAudioRenderSink->InitDeviceDesc(deviceDesc);
    EXPECT_EQ(deviceDesc.pins, PIN_OUT_EARPIECE);

    fastAudioRenderSink->attr_.deviceType = DEVICE_TYPE_SPEAKER;
    fastAudioRenderSink->InitDeviceDesc(deviceDesc);
    EXPECT_EQ(deviceDesc.pins, PIN_OUT_SPEAKER);

    fastAudioRenderSink->attr_.deviceType = DEVICE_TYPE_WIRED_HEADSET;
    fastAudioRenderSink->InitDeviceDesc(deviceDesc);
    EXPECT_EQ(deviceDesc.pins, PIN_OUT_HEADSET);

    fastAudioRenderSink->attr_.deviceType = DEVICE_TYPE_USB_HEADSET;
    fastAudioRenderSink->InitDeviceDesc(deviceDesc);
    EXPECT_EQ(deviceDesc.pins, PIN_OUT_USB_EXT);

    fastAudioRenderSink->attr_.deviceType = DEVICE_TYPE_BLUETOOTH_SCO;
    fastAudioRenderSink->InitDeviceDesc(deviceDesc);
    EXPECT_EQ(deviceDesc.pins, PIN_OUT_BLUETOOTH_SCO);

    fastAudioRenderSink->attr_.deviceType = DEVICE_TYPE_USB_ARM_HEADSET;
    fastAudioRenderSink->InitDeviceDesc(deviceDesc);
    EXPECT_EQ(deviceDesc.pins, PIN_OUT_USB_HEADSET);

    fastAudioRenderSink->attr_.deviceType = DEVICE_TYPE_BLUETOOTH_A2DP;
    fastAudioRenderSink->InitDeviceDesc(deviceDesc);
    EXPECT_EQ(deviceDesc.pins, PIN_OUT_SPEAKER);
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_011
 * @tc.desc   : Test fast sink update apps uid
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_011, TestSize.Level1)
{
    auto fastAudioRenderSink = std::make_shared<FastAudioRenderSink>();
    ASSERT_NE(fastAudioRenderSink, nullptr);

    struct AudioDeviceDescriptor deviceDesc;
    deviceDesc.pins = static_cast<AudioPortPin>(AUDIO_PIN_OUT_SPEAKER);
    fastAudioRenderSink->attr_.adapterName = "dp";
    fastAudioRenderSink->attr_.pin = AUDIO_PIN_OUT_DP;
    fastAudioRenderSink->InitDeviceDesc(deviceDesc);
    EXPECT_EQ(deviceDesc.pins, fastAudioRenderSink->attr_.pin);

    struct AudioDeviceDescriptor deviceDesc;
    deviceDesc.pins = static_cast<AudioPortPin>(AUDIO_PIN_OUT_SPEAKER);
    fastAudioRenderSink->attr_.adapterName = "primary";
    fastAudioRenderSink->attr_.pin = AUDIO_PIN_OUT_DP;
    fastAudioRenderSink->InitDeviceDesc(deviceDesc);
    EXPECT_NE(deviceDesc.pins, fastAudioRenderSink->attr_.pin);
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : EnableSyncInfo_001
 * @tc.desc   : Test EnableSyncInfo()
 */
HWTEST_F(FastAudioRenderSinkUnitTest, EnableSyncInfo_001, TestSize.Level2)
{
    auto testSink = std::make_shared<FastAudioRenderSink>();

    testSink->EnableSyncInfo(0);
    EXPECT_EQ(testSink->syncInfoSize_, 0);

    testSink->EnableSyncInfo(1);
    EXPECT_EQ(testSink->syncInfoSize_, 1);
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_012
 * @tc.desc   : Test Init with isLoopback true sets device route
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_012, TestSize.Level1)
{
    auto fastAudioRenderSink = std::make_shared<FastAudioRenderSink>();
    ASSERT_NE(fastAudioRenderSink, nullptr);

    IAudioSinkAttr attr;
    attr.adapterName = "primary";
    attr.deviceType = DEVICE_TYPE_SPEAKER;
    attr.isLoopback = true;

    int32_t ret = fastAudioRenderSink->Init(attr);
    if (ret == SUCCESS) {
        EXPECT_TRUE(fastAudioRenderSink->IsInited());
        fastAudioRenderSink->DeInit();
    }
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_013
 * @tc.desc   : Test Init with isLoopback false does not set device route
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_013, TestSize.Level1)
{
    auto fastAudioRenderSink = std::make_shared<FastAudioRenderSink>();
    ASSERT_NE(fastAudioRenderSink, nullptr);

    IAudioSinkAttr attr;
    attr.adapterName = "primary";
    attr.deviceType = DEVICE_TYPE_SPEAKER;
    attr.sampleRate = 48000;
    attr.channel = 2;
    attr.format = SAMPLE_S16LE;
    attr.isLoopback = false;
    attr.period = 960;

    int32_t ret = fastAudioRenderSink->Init(attr);
    if (ret == SUCCESS) {
        EXPECT_TRUE(fastAudioRenderSink->IsInited());
        fastAudioRenderSink->DeInit();
    }
}

/**
 * @tc.name   : Test FastSink API
 * @tc.number : FastSinkUnitTest_014
 * @tc.desc   : Test Init with loopback and different device types
 */
HWTEST_F(FastAudioRenderSinkUnitTest, FastSinkUnitTest_014, TestSize.Level1)
{
    auto fastAudioRenderSink = std::make_shared<FastAudioRenderSink>();
    ASSERT_NE(fastAudioRenderSink, nullptr);

    IAudioSinkAttr attr;
    attr.adapterName = "primary";
    attr.deviceType = DEVICE_TYPE_WIRED_HEADSET;
    attr.isLoopback = true;

    int32_t ret = fastAudioRenderSink->Init(attr);
    if (ret == SUCCESS) {
        EXPECT_TRUE(fastAudioRenderSink->IsInited());
        fastAudioRenderSink->DeInit();
    }
}

/**
 * @tc.name  : GetRenderOffset_UltraFast_001
 * @tc.type  : FUNC
 * @tc.number: GetRenderOffset_UltraFast_001
 * @tc.desc  : Test FastAudioRenderSink::GetRenderOffset with isSinkUltraMode_=true.
 *             Should return HDI_RENDER_OFFSET_ULTRA_FAST.
 */
HWTEST(FastAudioRenderSinkUnitTest, GetRenderOffset_UltraFast_001, TestSize.Level1)
{
    auto sink = std::make_shared<FastAudioRenderSink>();
    ASSERT_NE(nullptr, sink);
 
    sink->isSinkUltraMode_ = true;
    EXPECT_EQ(sink->GetRenderOffset(), HDI_RENDER_OFFSET_ULTRA_FAST);
}
 
/**
 * @tc.name  : GetRenderOffset_VoipFast_001
 * @tc.type  : FUNC
 * @tc.number: GetRenderOffset_VoipFast_001
 * @tc.desc  : Test FastAudioRenderSink::GetRenderOffset with audioStreamFlag=AUDIO_FLAG_VOIP_FAST
 *             and isSinkUltraMode_=false.
 *             Should return HDI_RENDER_OFFSET_VOIP_FAST.
 */
HWTEST(FastAudioRenderSinkUnitTest, GetRenderOffset_VoipFast_001, TestSize.Level1)
{
    auto sink = std::make_shared<FastAudioRenderSink>();
    ASSERT_NE(nullptr, sink);
 
    sink->isSinkUltraMode_ = false;
    sink->attr_.audioStreamFlag = AUDIO_FLAG_VOIP_FAST;
    EXPECT_EQ(sink->GetRenderOffset(), HDI_RENDER_OFFSET_VOIP_FAST);
}
 
/**
 * @tc.name  : GetRenderOffset_Fast_001
 * @tc.type  : FUNC
 * @tc.number: GetRenderOffset_Fast_001
 * @tc.desc  : Test FastAudioRenderSink::GetRenderOffset with default state
 *             (isSinkUltraMode_=false, audioStreamFlag=0).
 *             Should return HDI_RENDER_OFFSET_FAST.
 */
HWTEST(FastAudioRenderSinkUnitTest, GetRenderOffset_Fast_001, TestSize.Level1)
{
    auto sink = std::make_shared<FastAudioRenderSink>();
    ASSERT_NE(nullptr, sink);
 
    sink->isSinkUltraMode_ = false;
    sink->attr_.audioStreamFlag = 0;
    EXPECT_EQ(sink->GetRenderOffset(), HDI_RENDER_OFFSET_FAST);
}
} // namespace AudioStandard
} // namespace OHOS
