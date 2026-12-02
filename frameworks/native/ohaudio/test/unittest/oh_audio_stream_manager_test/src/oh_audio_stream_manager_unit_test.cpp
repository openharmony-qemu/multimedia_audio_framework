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

#include "oh_audio_stream_manager_unit_test.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

void OHAudioStreamManagerUnitTest::SetUpTestCase(void) { }

void OHAudioStreamManagerUnitTest::TearDownTestCase(void) { }

void OHAudioStreamManagerUnitTest::SetUp(void) { }

void OHAudioStreamManagerUnitTest::TearDown(void) { }

/**
 * @tc.name  : Test OH_AudioStreamManager_GetDirectPlaybackSupport.
 * @tc.number: OH_AudioStreamManager_GetDirectPlaybackSupport_001
 * @tc.desc  : Test OH_AudioStreamManager_GetDirectPlaybackSupport.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_GetDirectPlaybackSupport_001, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    auto result = OH_AudioManager_GetAudioStreamManager(&audioStreamManager);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(audioStreamManager, nullptr);

    OH_AudioStreamInfo streamInfo;
    streamInfo.samplingRate = 48000;
    streamInfo.channelLayout = CH_LAYOUT_STEREO;
    streamInfo.encodingType = AUDIOSTREAM_ENCODING_TYPE_RAW;
    streamInfo.sampleFormat = AUDIOSTREAM_SAMPLE_S24LE;
    OH_AudioStream_Usage usage = AUDIOSTREAM_USAGE_MUSIC;
    OH_AudioStream_DirectPlaybackMode directPlaybackMode = AUDIOSTREAM_DIRECT_PLAYBACK_PCM_SUPPORTED;
    result = OH_AudioStreamManager_GetDirectPlaybackSupport(audioStreamManager, &streamInfo, usage,
        &directPlaybackMode);
    EXPECT_EQ(directPlaybackMode, AUDIOSTREAM_DIRECT_PLAYBACK_NOT_SUPPORTED);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_SUCCESS);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_GetDirectPlaybackSupport.
 * @tc.number: OH_AudioStreamManager_GetDirectPlaybackSupport_002
 * @tc.desc  : Test OH_AudioStreamManager_GetDirectPlaybackSupport.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_GetDirectPlaybackSupport_002, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    auto result = OH_AudioManager_GetAudioStreamManager(&audioStreamManager);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(audioStreamManager, nullptr);

    OH_AudioStreamInfo streamInfo;
    streamInfo.samplingRate = 24000;
    streamInfo.channelLayout = CH_LAYOUT_STEREO;
    streamInfo.encodingType = AUDIOSTREAM_ENCODING_TYPE_E_AC3;
    streamInfo.sampleFormat = AUDIOSTREAM_SAMPLE_F32LE;
    OH_AudioStream_Usage usage = AUDIOSTREAM_USAGE_MUSIC;
    OH_AudioStream_DirectPlaybackMode directPlaybackMode = AUDIOSTREAM_DIRECT_PLAYBACK_PCM_SUPPORTED;
    result = OH_AudioStreamManager_GetDirectPlaybackSupport(audioStreamManager, &streamInfo, usage,
        &directPlaybackMode);
    EXPECT_EQ(directPlaybackMode, AUDIOSTREAM_DIRECT_PLAYBACK_NOT_SUPPORTED);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_SUCCESS);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsAcousticEchoCancelerSupported.
 * @tc.number: OH_AudioStreamManager_IsAcousticEchoCancelerSupported_001
 * @tc.desc  : Test OH_AudioStreamManager_IsAcousticEchoCancelerSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsAcousticEchoCancelerSupported_001, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    bool supported = false;
    OH_AudioStream_SourceType sourceType = AUDIOSTREAM_SOURCE_TYPE_MIC;
    auto result = OH_AudioStreamManager_IsAcousticEchoCancelerSupported(audioStreamManager, sourceType, &supported);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsAcousticEchoCancelerSupported.
 * @tc.number: OH_AudioStreamManager_IsAcousticEchoCancelerSupported_002
 * @tc.desc  : Test OH_AudioStreamManager_IsAcousticEchoCancelerSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsAcousticEchoCancelerSupported_002, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    auto result = OH_AudioManager_GetAudioStreamManager(&audioStreamManager);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(audioStreamManager, nullptr);
    OH_AudioStream_SourceType sourceType = AUDIOSTREAM_SOURCE_TYPE_MIC;
    result = OH_AudioStreamManager_IsAcousticEchoCancelerSupported(audioStreamManager, sourceType, nullptr);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsAcousticEchoCancelerSupported.
 * @tc.number: OH_AudioStreamManager_IsAcousticEchoCancelerSupported_003
 * @tc.desc  : Test OH_AudioStreamManager_IsAcousticEchoCancelerSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsAcousticEchoCancelerSupported_003, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    auto result = OH_AudioManager_GetAudioStreamManager(&audioStreamManager);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(audioStreamManager, nullptr);
    OH_AudioStream_SourceType sourceType = AUDIOSTREAM_SOURCE_TYPE_INVALID;
    result = OH_AudioStreamManager_IsAcousticEchoCancelerSupported(audioStreamManager, sourceType, nullptr);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsAcousticEchoCancelerSupported.
 * @tc.number: OH_AudioStreamManager_IsAcousticEchoCancelerSupported_004
 * @tc.desc  : Test OH_AudioStreamManager_IsAcousticEchoCancelerSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsAcousticEchoCancelerSupported_004, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    auto result = OH_AudioManager_GetAudioStreamManager(&audioStreamManager);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(audioStreamManager, nullptr);
    OH_AudioStream_SourceType sourceType = AUDIOSTREAM_SOURCE_TYPE_MIC;
    bool supported = false;
    result = OH_AudioStreamManager_IsAcousticEchoCancelerSupported(audioStreamManager, sourceType, &supported);
    EXPECT_EQ(supported, false);
    EXPECT_EQ(result, AUDIOCOMMON_RESULT_SUCCESS);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsFastPlaybackSupported.
 * @tc.number: OH_AudioStreamManager_IsFastPlaybackSupported_001
 * @tc.desc  : Test OH_AudioStreamManager_IsFastPlaybackSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsFastPlaybackSupported_001, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    OH_AudioStreamInfo *streamInfo = nullptr;
    OH_AudioStream_Usage usage = static_cast<OH_AudioStream_Usage>(100);
    auto result = OH_AudioStreamManager_IsFastPlaybackSupported(audioStreamManager, streamInfo, usage);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsFastPlaybackSupported.
 * @tc.number: OH_AudioStreamManager_IsFastPlaybackSupported_002
 * @tc.desc  : Test OH_AudioStreamManager_IsFastPlaybackSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsFastPlaybackSupported_002, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    OH_AudioStreamInfo *streamInfo = nullptr;
    streamInfo->samplingRate = 24000;
    streamInfo->channelLayout = CH_LAYOUT_STEREO;
    streamInfo->encodingType = AUDIOSTREAM_ENCODING_TYPE_E_AC3;
    streamInfo->sampleFormat = AUDIOSTREAM_SAMPLE_F32LE;
    OH_AudioStream_Usage usage = AUDIOSTREAM_USAGE_MUSIC;
    auto result = OH_AudioStreamManager_IsFastPlaybackSupported(audioStreamManager, streamInfo, usage);
    EXPECT_EQ(result, true);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsFastRecordingSupported.
 * @tc.number: OH_AudioStreamManager_IsFastRecordingSupported_001
 * @tc.desc  : Test OH_AudioStreamManager_IsFastRecordingSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsFastRecordingSupported_001, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    OH_AudioStreamInfo *streamInfo = nullptr;
    OH_AudioStream_SourceType sourceType = AUDIOSTREAM_SOURCE_TYPE_MIC;
    auto result = OH_AudioStreamManager_IsFastRecordingSupported(audioStreamManager, streamInfo, sourceType);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsFastRecordingSupported.
 * @tc.number: OH_AudioStreamManager_IsFastRecordingSupported_002
 * @tc.desc  : Test OH_AudioStreamManager_IsFastRecordingSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsFastRecordingSupported_002, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    OH_AudioStreamInfo *streamInfo = nullptr;
    streamInfo->samplingRate = 24000;
    streamInfo->channelLayout = CH_LAYOUT_STEREO;
    streamInfo->encodingType = AUDIOSTREAM_ENCODING_TYPE_E_AC3;
    streamInfo->sampleFormat = AUDIOSTREAM_SAMPLE_F32LE;
    OH_AudioStream_SourceType sourceType = AUDIOSTREAM_SOURCE_TYPE_VOICE_CALL;
    auto result = OH_AudioStreamManager_IsFastRecordingSupported(audioStreamManager, streamInfo, sourceType);
    EXPECT_EQ(result, true);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsIntelligentNoiseReductionEnabledForCurrentDevice.
 * @tc.number: OH_AudioStreamManager_IsIntelligentNoiseReductionEnabledForCurrentDevice_001
 * @tc.desc  : Test OH_AudioStreamManager_IsIntelligentNoiseReductionEnabledForCurrentDevice.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsIntelligentNoiseReductionEnabledForCurrentDevice_001,
    TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    auto ret = OH_AudioManager_GetAudioStreamManager(&audioStreamManager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);

    OH_AudioStream_SourceType sourceType = AUDIOSTREAM_SOURCE_TYPE_MIC;
    auto result = OH_AudioStreamManager_IsIntelligentNoiseReductionEnabledForCurrentDevice(audioStreamManager,
        sourceType);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsMultichannelPlaybackSupported.
 * @tc.number: OH_AudioStreamManager_IsMultichannelPlaybackSupported_001
 * @tc.desc  : Test OH_AudioStreamManager_IsMultichannelPlaybackSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsMultichannelPlaybackSupported_001, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    OH_AudioStreamInfo *streamInfo = nullptr;
    OH_AudioStream_Usage usage = static_cast<OH_AudioStream_Usage>(100);
    auto result = OH_AudioStreamManager_IsMultichannelPlaybackSupported(audioStreamManager, streamInfo, usage);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsMultichannelPlaybackSupported.
 * @tc.number: OH_AudioStreamManager_IsMultichannelPlaybackSupported_002
 * @tc.desc  : Test OH_AudioStreamManager_IsMultichannelPlaybackSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsMultichannelPlaybackSupported_002, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    OH_AudioStreamInfo *streamInfo = nullptr;
    auto ret = OH_AudioManager_GetAudioStreamManager(&audioStreamManager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(audioStreamManager, nullptr);
    streamInfo->samplingRate = 48000;
    streamInfo->channelLayout = CH_LAYOUT_2POINT1;
    streamInfo->encodingType = AUDIOSTREAM_ENCODING_TYPE_E_AC3;
    streamInfo->sampleFormat = AUDIOSTREAM_SAMPLE_F32LE;
    OH_AudioStream_Usage usage = AUDIOSTREAM_USAGE_MUSIC;
    auto result = OH_AudioStreamManager_IsMultichannelPlaybackSupported(audioStreamManager, streamInfo, usage);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsDirectPlaybackSupported.
 * @tc.number: OH_AudioStreamManager_IsDirectPlaybackSupported_001
 * @tc.desc  : Test OH_AudioStreamManager_IsDirectPlaybackSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsDirectPlaybackSupported_001, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    OH_AudioStreamInfo *streamInfo = nullptr;
    OH_AudioStream_Usage usage = static_cast<OH_AudioStream_Usage>(100);
    auto result = OH_AudioStreamManager_IsDirectPlaybackSupported(audioStreamManager, streamInfo, usage);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsDirectPlaybackSupported.
 * @tc.number: OH_AudioStreamManager_IsDirectPlaybackSupported_002
 * @tc.desc  : Test OH_AudioStreamManager_IsDirectPlaybackSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsDirectPlaybackSupported_002, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    OH_AudioStreamInfo *streamInfo = nullptr;
    auto ret = OH_AudioManager_GetAudioStreamManager(&audioStreamManager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(audioStreamManager, nullptr);
    streamInfo->samplingRate = 48000;
    streamInfo->channelLayout = CH_LAYOUT_STEREO;
    streamInfo->encodingType = AUDIOSTREAM_ENCODING_TYPE_RAW;
    streamInfo->sampleFormat = AUDIOSTREAM_SAMPLE_F32LE;
    OH_AudioStream_Usage usage = AUDIOSTREAM_USAGE_MUSIC;
    auto result = OH_AudioStreamManager_IsDirectPlaybackSupported(audioStreamManager, streamInfo, usage);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsOffloadPlaybackSupported.
 * @tc.number: OH_AudioStreamManager_IsOffloadPlaybackSupported_001
 * @tc.desc  : Test OH_AudioStreamManager_IsOffloadPlaybackSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsOffloadPlaybackSupported_001, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    OH_AudioStreamInfo *streamInfo = nullptr;
    OH_AudioStream_Usage usage = static_cast<OH_AudioStream_Usage>(100);
    auto result = OH_AudioStreamManager_IsOffloadPlaybackSupported(audioStreamManager, streamInfo, usage);
    EXPECT_EQ(result, false);
}

/**
 * @tc.name  : Test OH_AudioStreamManager_IsOffloadPlaybackSupported.
 * @tc.number: OH_AudioStreamManager_IsOffloadPlaybackSupported_002
 * @tc.desc  : Test OH_AudioStreamManager_IsOffloadPlaybackSupported.
 */
HWTEST(OHAudioStreamManagerUnitTest, OH_AudioStreamManager_IsOffloadPlaybackSupported_002, TestSize.Level0)
{
    OH_AudioStreamManager *audioStreamManager = nullptr;
    OH_AudioStreamInfo *streamInfo = nullptr;
    auto ret = OH_AudioManager_GetAudioStreamManager(&audioStreamManager);
    EXPECT_EQ(ret, AUDIOCOMMON_RESULT_SUCCESS);
    EXPECT_NE(audioStreamManager, nullptr);
    streamInfo->samplingRate = 48000;
    streamInfo->channelLayout = CH_LAYOUT_STEREO;
    streamInfo->encodingType = AUDIOSTREAM_ENCODING_TYPE_E_AC3;
    streamInfo->sampleFormat = AUDIOSTREAM_SAMPLE_F32LE;
    OH_AudioStream_Usage usage = AUDIOSTREAM_USAGE_MUSIC;
    auto result = OH_AudioStreamManager_IsOffloadPlaybackSupported(audioStreamManager, streamInfo, usage);
    EXPECT_EQ(result, false);
}
/**
 * @tc.name  : UltraFastPlaybackInvalidQuery_001
 * @tc.desc  : Invalid ultra fast playback queries return AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM.
 */
HWTEST(OHAudioStreamManagerUnitTest, UltraFastPlaybackInvalidQuery_001, TestSize.Level0)
{
    OH_AudioStreamManager *manager = nullptr;
    ASSERT_EQ(OH_AudioManager_GetAudioStreamManager(&manager), AUDIOCOMMON_RESULT_SUCCESS);
    OH_AudioStreamInfo info = {};
    info.samplingRate = 48000;
    info.sampleFormat = AUDIOSTREAM_SAMPLE_S16LE;
    info.encodingType = AUDIOSTREAM_ENCODING_TYPE_RAW;
    info.channelLayout = CH_LAYOUT_STEREO;
    OH_AudioStream_Usage usage = AUDIOSTREAM_USAGE_MUSIC;
    bool supported = true;
    EXPECT_EQ(OH_AudioStreamManager_IsUltraFastPlaybackSupported(nullptr, &info, usage, &supported),
        AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
    EXPECT_EQ(OH_AudioStreamManager_IsUltraFastPlaybackSupported(manager, nullptr, usage, &supported),
        AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
    EXPECT_EQ(OH_AudioStreamManager_IsUltraFastPlaybackSupported(manager, &info, usage, nullptr),
        AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
    EXPECT_EQ(OH_AudioStreamManager_IsUltraFastPlaybackSupported(manager, &info,
        static_cast<OH_AudioStream_Usage>(-1), &supported), AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

/** @tc.desc: Invalid ultra fast recording queries fail closed. */
HWTEST(OHAudioStreamManagerUnitTest, UltraFastRecordingInvalidQuery_001, TestSize.Level0)
{
    OH_AudioStreamManager *manager = nullptr;
    ASSERT_EQ(OH_AudioManager_GetAudioStreamManager(&manager), AUDIOCOMMON_RESULT_SUCCESS);
    OH_AudioStreamInfo info = {};
    bool supported = true;
    EXPECT_EQ(OH_AudioStreamManager_IsUltraFastRecordingSupported(nullptr, &info, AUDIOSTREAM_SOURCE_TYPE_MIC,
        &supported), AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
    EXPECT_EQ(OH_AudioStreamManager_IsUltraFastRecordingSupported(manager, nullptr, AUDIOSTREAM_SOURCE_TYPE_MIC,
        &supported), AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
    EXPECT_EQ(OH_AudioStreamManager_IsUltraFastRecordingSupported(manager, &info, AUDIOSTREAM_SOURCE_TYPE_MIC,
        nullptr), AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
    EXPECT_EQ(OH_AudioStreamManager_IsUltraFastRecordingSupported(manager, &info,
        static_cast<OH_AudioStream_SourceType>(-1), &supported), AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
    info.samplingRate = 44100;
    info.sampleFormat = AUDIOSTREAM_SAMPLE_S32LE;
    info.encodingType = AUDIOSTREAM_ENCODING_TYPE_AUDIOVIVID;
    info.channelLayout = CH_LAYOUT_STEREO;
    auto ret = OH_AudioStreamManager_IsUltraFastRecordingSupported(manager, &info,
        AUDIOSTREAM_SOURCE_TYPE_MIC, &supported);
    EXPECT_NE(ret, AUDIOCOMMON_RESULT_ERROR_INVALID_PARAM);
}

} // namespace AudioStandard
} // namespace OHOS
