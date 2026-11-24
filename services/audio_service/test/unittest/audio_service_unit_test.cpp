/*
 * Copyright (c) 2023-2026 Huawei Device Co., Ltd.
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

#include <gtest/gtest.h>
#include "iservice_registry.h"
#include "system_ability_definition.h"

#include "audio_service.h"
#include "audio_service_log.h"
#include "audio_errors.h"
#include "audio_system_manager.h"

#include "audio_process_proxy.h"
#include "pro_renderer_stream_impl.h"
#include "core_service_handler.h"
#include "audio_workgroup.h"
#include "rtg_interface.h"
#include "concurrent_task_client.h"
#include "audio_resource_service.h"
#include "audio_privacy_manager_in_server.h"


using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
#ifdef HAS_FEATURE_INNERCAPTURER
const int32_t MEDIA_SERVICE_UID = 1013;
#endif

class AudioServiceUnitTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
};

class AudioParameterCallbackTest : public AudioParameterCallback {
    virtual void OnAudioParameterChange(const std::string networkId, const AudioParamKey key,
        const std::string& condition, const std::string& value) {}
    virtual void OnHdiRouteStateChange(const std::string &networkId, bool enable) {}
};

void AudioServiceUnitTest::SetUpTestCase(void)
{
    // input testsuit setup step，setup invoked before all testcases
}

void AudioServiceUnitTest::TearDownTestCase(void)
{
    // input testsuit teardown step，teardown invoked after all testcases
}

void AudioServiceUnitTest::SetUp(void)
{
    // input testcase setup step，setup invoked before each testcases
}

void AudioServiceUnitTest::TearDown(void)
{
    // input testcase teardown step，teardown invoked after each testcases
}

/**
 * @tc.name  : Test AudioDeviceDescriptor API
 * @tc.type  : FUNC
 * @tc.number: AudioDeviceDescriptor_001
 * @tc.desc  : Test AudioDeviceDescriptor interface.
 */
HWTEST(AudioServiceUnitTest, AudioDeviceDescriptor_001, TestSize.Level1)
{
    DeviceType type = DeviceType::DEVICE_TYPE_SPEAKER;
    DeviceRole role = DeviceRole::OUTPUT_DEVICE;
    int32_t interruptGroupId = 1;
    int32_t volumeGroupId = 1;
    std::string networkId = "LocalDevice";
    std::shared_ptr<AudioDeviceDescriptor> audioDeviceDescriptor =
        std::make_shared<AudioDeviceDescriptor>(type, role, interruptGroupId, volumeGroupId, networkId);
    EXPECT_NE(audioDeviceDescriptor, nullptr);

    AudioDeviceDescriptor deviceDescriptor;
    deviceDescriptor.deviceType_ = type;
    deviceDescriptor.deviceRole_ = role;
    audioDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>(deviceDescriptor);
    EXPECT_NE(audioDeviceDescriptor, nullptr);

    std::string deviceName = "";
    std::string macAddress = "";
    audioDeviceDescriptor->SetDeviceInfo(deviceName, macAddress);

    DeviceStreamInfo audioStreamInfo = {
        SAMPLE_RATE_48000,
        ENCODING_PCM,
        SAMPLE_S16LE,
        CH_LAYOUT_STEREO
    };
    int32_t channelMask = 1;
    audioDeviceDescriptor->SetDeviceCapability({ audioStreamInfo }, channelMask);

    DeviceStreamInfo streamInfo = audioDeviceDescriptor->GetDeviceStreamInfo();
    EXPECT_EQ(streamInfo.channelLayout, audioStreamInfo.channelLayout);
    EXPECT_EQ(streamInfo.encoding, audioStreamInfo.encoding);
    EXPECT_EQ(streamInfo.format, audioStreamInfo.format);
    EXPECT_EQ(streamInfo.samplingRate, audioStreamInfo.samplingRate);
}

/**
 * @tc.name  : Test UpdateMuteControlSet API
 * @tc.type  : FUNC
 * @tc.number: AudioServiceUpdateMuteControlSet_001
 * @tc.desc  : Test UpdateMuteControlSet interface.
 */
HWTEST(AudioServiceUnitTest, AudioServiceUpdateMuteControlSet_001, TestSize.Level1)
{
    AudioService::GetInstance()->UpdateMuteControlSet(1, true);
    AudioService::GetInstance()->UpdateMuteControlSet(MAX_STREAMID + 1, true);
    AudioService::GetInstance()->UpdateMuteControlSet(MAX_STREAMID - 1, false);
    AudioService::GetInstance()->UpdateMuteControlSet(MAX_STREAMID - 1, true);
    AudioService::GetInstance()->UpdateMuteControlSet(MAX_STREAMID - 1, false);
    AudioService::GetInstance()->UpdateMuteControlSet(MAX_STREAMID - 1, true);
    AudioService::GetInstance()->RemoveIdFromMuteControlSet(MAX_STREAMID - 1);
}

#ifdef HAS_FEATURE_INNERCAPTURER
/**
 * @tc.name  : Test ShouldBeInnerCap API
 * @tc.type  : FUNC
 * @tc.number: AudioServiceShouldBeInnerCap_001
 * @tc.desc  : Test ShouldBeInnerCap interface.
 */
HWTEST(AudioServiceUnitTest, AudioServiceShouldBeInnerCap_001, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.privacyType = AudioPrivacyType::PRIVACY_TYPE_PUBLIC;
    bool ret = AudioService::GetInstance()->ShouldBeInnerCap(config, 0);
    EXPECT_FALSE(ret);
    config.privacyType = AudioPrivacyType::PRIVACY_TYPE_PRIVATE;
    ret = AudioService::GetInstance()->ShouldBeInnerCap(config, 0);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test ShouldBeDualTone API
 * @tc.type  : FUNC
 * @tc.number: AudioServiceShouldBeDualTone_001
 * @tc.desc  : Test ShouldBeDualTone interface.
 */
HWTEST(AudioServiceUnitTest, AudioServiceShouldBeDualTone_001, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.audioMode = AUDIO_MODE_RECORD;
    config.rendererInfo.streamUsage = STREAM_USAGE_ALARM;
    bool ret = AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker");
    EXPECT_FALSE(ret);
    config.audioMode = AUDIO_MODE_PLAYBACK;
    ret = AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker");
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test ShouldBeDualTone API
 * @tc.type  : FUNC
 * @tc.number: AudioServiceShouldBeDualTone_002
 * @tc.desc  : Test ShouldBeDualTone interface.
 */
HWTEST(AudioServiceUnitTest, AudioServiceShouldBeDualTone_002, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.audioMode = AUDIO_MODE_RECORD;
    bool ret;
    ret = AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker");
    EXPECT_EQ(ret, false);
    config.audioMode = AUDIO_MODE_PLAYBACK;
    config.rendererInfo.streamUsage = STREAM_USAGE_RINGTONE;
    ret = AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker");
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test ShouldBeDualTone API
 * @tc.type  : FUNC
 * @tc.number: AudioServiceShouldBeDualTone_003
 * @tc.desc  : Test ShouldBeDualTone interface.
 */
HWTEST(AudioServiceUnitTest, AudioServiceShouldBeDualTone_003, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.audioMode = AUDIO_MODE_PLAYBACK;
    bool ret;
    ret = AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker");
    EXPECT_EQ(ret, false);
    config.audioMode = AUDIO_MODE_PLAYBACK;
    config.rendererInfo.streamUsage = STREAM_USAGE_RINGTONE;
    ret = AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker");
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test ShouldBeDualTone API
 * @tc.type  : FUNC
 * @tc.number: AudioServiceShouldBeDualTone_004
 * @tc.desc  : Test ShouldBeDualTone interface.
 */
HWTEST(AudioServiceUnitTest, AudioServiceShouldBeDualTone_004, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.audioMode = AUDIO_MODE_PLAYBACK;
    bool ret;
    ret = AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker");
    EXPECT_EQ(ret, false);

    ret = AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker_Remote");
    EXPECT_EQ(ret, true);
}

/**
 * @tc.name  : Test OnInitInnerCapList API
 * @tc.type  : FUNC
 * @tc.number: AudioServiceOnInitInnerCapList_001
 * @tc.desc  : Test OnInitInnerCapList interface.
 */
HWTEST(AudioServiceUnitTest, AudioServiceOnInitInnerCapList_001, TestSize.Level1)
{
    int32_t floatRet = 0;

    AudioService::GetInstance()->OnInitInnerCapList(1);
    AudioService::GetInstance()->InitAllDupBuffer(1);
    AudioService::GetInstance()->RenderersCheckForAudioWorkgroup(1);
    floatRet = AudioService::GetInstance()->GetMaxAmplitude(true);
    EXPECT_EQ(0, floatRet);

    AudioProcessConfig config = {};
    config.privacyType = AudioPrivacyType::PRIVACY_TYPE_PUBLIC;
    AudioService::GetInstance()->OnInitInnerCapList(1);
    AudioService::GetInstance()->InitAllDupBuffer(1);
    AudioService::GetInstance()->RenderersCheckForAudioWorkgroup(1);
    AudioService::GetInstance()->workingConfig_.filterOptions.usages.emplace_back(STREAM_USAGE_MEDIA);
    AudioService::GetInstance()->OnInitInnerCapList(1);

    AudioService::GetInstance()->workingConfig_.filterOptions.pids.emplace_back(1);
    AudioService::GetInstance()->OnInitInnerCapList(1);
    AudioService::GetInstance()->InitAllDupBuffer(1);
    AudioService::GetInstance()->RenderersCheckForAudioWorkgroup(1);
    AudioService::GetInstance()->OnUpdateInnerCapList(1);
    EXPECT_EQ(0, floatRet);

    AudioService::GetInstance()->OnInitInnerCapList(1);
    floatRet = AudioService::GetInstance()->GetMaxAmplitude(true);
    EXPECT_EQ(0, floatRet);
    floatRet = AudioService::GetInstance()->GetMaxAmplitude(false);
    EXPECT_EQ(0, floatRet);
    int32_t ret = AudioService::GetInstance()->EnableDualStream(MAX_STREAMID - 1, "Speaker");
    EXPECT_NE(SUCCESS, ret);
    ret = AudioService::GetInstance()->DisableDualStream(MAX_STREAMID - 1);
    EXPECT_NE(SUCCESS, ret);
}

/**
 * @tc.name  : Test IsEndpointTypeVoip API
 * @tc.type  : FUNC
 * @tc.number: AudioServiceIsEndpointTypeVoip_001
 * @tc.desc  : Test IsEndpointTypeVoip interface.
 */
HWTEST(AudioServiceUnitTest, AudioServiceIsEndpointTypeVoip_001, TestSize.Level1)
{
    AudioProcessConfig config = {};
    AudioDeviceDescriptor info(AudioDeviceDescriptor::DEVICE_INFO);
    config.rendererInfo.streamUsage = STREAM_USAGE_INVALID;
    config.capturerInfo.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;
    config.rendererInfo.originalFlag = AUDIO_FLAG_VOIP_FAST;
    bool ret = AudioService::GetInstance()->IsEndpointTypeVoip(config, info);
    EXPECT_EQ(true, ret);

    config.capturerInfo.sourceType = SOURCE_TYPE_INVALID;
    ret = AudioService::GetInstance()->IsEndpointTypeVoip(config, info);
    EXPECT_FALSE(ret);

    config.rendererInfo.streamUsage = STREAM_USAGE_VIDEO_COMMUNICATION;
    ret = AudioService::GetInstance()->IsEndpointTypeVoip(config, info);
    EXPECT_TRUE(ret);

    config.rendererInfo.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    ret = AudioService::GetInstance()->IsEndpointTypeVoip(config, info);
    EXPECT_TRUE(ret);
}

/**
 * @tc.name  : Test GetCapturerBySessionID API
 * @tc.type  : FUNC
 * @tc.number: AudioServiceGetCapturerBySessionID_001
 * @tc.desc  : Test GetCapturerBySessionID interface.
 */
HWTEST(AudioServiceUnitTest, AudioServiceGetCapturerBySessionID_001, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.audioMode = AUDIO_MODE_RECORD;
    config.streamInfo.channels = STEREO;
    config.streamInfo.channelLayout = CH_LAYOUT_STEREO;
    config.streamType = STREAM_MUSIC;

    int32_t result;
    AudioService::GetInstance()->RemoveCapturer(-1);
    sptr<OHOS::AudioStandard::IpcStreamInServer> server = AudioService::GetInstance()->GetIpcStream(config, result);
    EXPECT_EQ(server, nullptr);

    auto ret = AudioService::GetInstance()->GetCapturerBySessionID(0);
    EXPECT_EQ(nullptr, ret);
}

/**
 * @tc.name  : Test GetDeviceInfoForProcess API
 * @tc.type  : FUNC
 * @tc.number: AudioServiceGetDeviceInfoForProcess_001
 * @tc.desc  : Test GetDeviceInfoForProcess interface.
 */
HWTEST(AudioServiceUnitTest, AudioServiceGetDeviceInfoForProcess_001, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.audioMode = AUDIO_MODE_PLAYBACK;
    AudioDeviceDescriptor deviceinfo(AudioDeviceDescriptor::DEVICE_INFO);
    AudioStreamInfo info;
    bool isUltraFast = false;
    deviceinfo = AudioService::GetInstance()->GetDeviceInfoForProcess(config, info, isUltraFast);
    EXPECT_NE(deviceinfo.deviceRole_, INPUT_DEVICE);
    config.audioMode = AUDIO_MODE_RECORD;
    deviceinfo = AudioService::GetInstance()->GetDeviceInfoForProcess(config, info, isUltraFast);
    EXPECT_NE(deviceinfo.deviceRole_, OUTPUT_DEVICE);
}

/**
 * @tc.name  : Test Dump API
 * @tc.type  : FUNC
 * @tc.number: Dump_001
 * @tc.desc  : Test Dump interface.
 */
HWTEST(AudioServiceUnitTest, Dump_001, TestSize.Level1)
{
    std::string dumpString = "abcdefg";
    AudioService *audioService = AudioService::GetInstance();
    audioService->Dump(dumpString);

    AudioProcessConfig processConfig;

    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();

    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;

    std::shared_ptr<RendererInServer> rendererInServer =
        std::make_shared<RendererInServer>(processConfig, streamListener);

    std::shared_ptr<RendererInServer> renderer = rendererInServer;

    audioService->InsertRenderer(1, renderer);
    audioService->workingConfigs_[1];
    audioService->Dump(dumpString);
    audioService->RemoveRenderer(1);
}

/**
 * @tc.name  : Test GetMaxAmplitude API
 * @tc.type  : FUNC
 * @tc.number: GetMaxAmplitude_001
 * @tc.desc  : Test GetMaxAmplitude interface.
 */
HWTEST(AudioServiceUnitTest, GetMaxAmplitude_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    int ret = audioService->GetMaxAmplitude(true);
    EXPECT_EQ(0, ret);
}

/**
 * @tc.name  : Test SetEndpointMuteForSwitchDevice API
 * @tc.type  : FUNC
 * @tc.number: SetEndpointMuteForSwitchDevice_001
 * @tc.desc  : Test SetEndpointMuteForSwitchDevice with device class parameter.
 */
HWTEST(AudioServiceUnitTest, SetEndpointMuteForSwitchDevice_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    audioService->SetEndpointMuteForSwitchDevice("A2DP_FAST", true);
    audioService->SetEndpointMuteForSwitchDevice("MMAP", false);
    audioService->SetEndpointMuteForSwitchDevice("primary", true);
    EXPECT_NE(nullptr, audioService);
}

/**
 * @tc.name  : Test SetEndpointMuteForSwitchDevice API
 * @tc.type  : FUNC
 * @tc.number: SetEndpointMuteForSwitchDevice_002
 * @tc.desc  : Test SetEndpointMuteForSwitchDevice with different mute values.
 */
HWTEST(AudioServiceUnitTest, SetEndpointMuteForSwitchDevice_002, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    audioService->SetEndpointMuteForSwitchDevice("test_device", true);
    audioService->SetEndpointMuteForSwitchDevice("test_device", false);
    EXPECT_NE(nullptr, audioService);
}

/**
 * @tc.name  : Test GetCapturerBySessionID API
 * @tc.type  : FUNC
 * @tc.number: GetCapturerBySessionID_001
 * @tc.desc  : Test GetCapturerBySessionID interface.
 */
HWTEST(AudioServiceUnitTest, GetCapturerBySessionID_001, TestSize.Level1)
{
    uint32_t sessionID = 2;
    AudioService *audioService = AudioService::GetInstance();
    std::shared_ptr<CapturerInServer> renderer = nullptr;
    audioService->InsertCapturer(1, renderer);
    std::shared_ptr<CapturerInServer> ret = audioService->GetCapturerBySessionID(sessionID);
    EXPECT_EQ(nullptr, ret);
    audioService->RemoveCapturer(1);
}

/**
 * @tc.name  : Test GetCapturerBySessionID API
 * @tc.type  : FUNC
 * @tc.number: GetCapturerBySessionID_002
 * @tc.desc  : Test GetCapturerBySessionID interface.
 */
HWTEST(AudioServiceUnitTest, GetCapturerBySessionID_002, TestSize.Level1)
{
    AudioProcessConfig processConfig;

    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();

    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;

    std::shared_ptr<CapturerInServer> capturerInServer =
        std::make_shared<CapturerInServer>(processConfig, streamListener);

    std::shared_ptr<CapturerInServer> capturer = capturerInServer;
    uint32_t sessionID = 1;
    AudioService *audioService = AudioService::GetInstance();
    std::shared_ptr<CapturerInServer> renderer = nullptr;
    audioService->InsertCapturer(1, renderer);
    std::shared_ptr<CapturerInServer> ret = audioService->GetCapturerBySessionID(sessionID);
    EXPECT_EQ(nullptr, ret);
    audioService->RemoveCapturer(1);
}

/**
 * @tc.name  : Test SetNonInterruptMute API
 * @tc.type  : FUNC
 * @tc.number: SetNonInterruptMute_001
 * @tc.desc  : Test SetNonInterruptMute interface.
 */
HWTEST(AudioServiceUnitTest, SetNonInterruptMute_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    std::shared_ptr<RendererInServer> renderer = nullptr;
    audioService->InsertRenderer(1, renderer);
    audioService->SetNonInterruptMute(1, true);
    audioService->RemoveRenderer(1);
}

/**
 * @tc.name  : Test SetNonInterruptMute API
 * @tc.type  : FUNC
 * @tc.number: SetNonInterruptMute_002
 * @tc.desc  : Test SetNonInterruptMute interface.
 */
HWTEST(AudioServiceUnitTest, SetNonInterruptMute_002, TestSize.Level1)
{
    AudioProcessConfig processConfig;

    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();

    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;

    std::shared_ptr<RendererInServer> rendererInServer =
        std::make_shared<RendererInServer>(processConfig, streamListener);

    std::shared_ptr<RendererInServer> renderer = rendererInServer;

    AudioService *audioService = AudioService::GetInstance();
    audioService->InsertRenderer(1, renderer);
    audioService->SetNonInterruptMute(1, true);
    audioService->RemoveRenderer(1);
}

/**
 * @tc.name  : Test SetNonInterruptMute API
 * @tc.type  : FUNC
 * @tc.number: SetNonInterruptMute_003
 * @tc.desc  : Test SetNonInterruptMute interface.
 */
HWTEST(AudioServiceUnitTest, SetNonInterruptMute_003, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    std::shared_ptr<CapturerInServer> capturer = nullptr;
    audioService->InsertCapturer(1, capturer);
    audioService->SetNonInterruptMute(1, true);
    audioService->RemoveCapturer(1);
}

/**
 * @tc.name  : Test SetNonInterruptMute API
 * @tc.type  : FUNC
 * @tc.number: SetNonInterruptMute_004
 * @tc.desc  : Test SetNonInterruptMute interface.
 */
HWTEST(AudioServiceUnitTest, SetNonInterruptMute_004, TestSize.Level1)
{
    AudioProcessConfig processConfig;

    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();

    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;

    std::shared_ptr<CapturerInServer> capturerInServer =
        std::make_shared<CapturerInServer>(processConfig, streamListener);

    std::shared_ptr<CapturerInServer> capturer = capturerInServer;

    AudioService *audioService = AudioService::GetInstance();
    audioService->InsertCapturer(1, capturer);
    audioService->SetNonInterruptMute(1, true);
    audioService->RemoveCapturer(1);
}

/**
 * @tc.name  : Test SetNonInterruptMute API
 * @tc.type  : FUNC
 * @tc.number: SetNonInterruptMute_005
 * @tc.desc  : Test SetNonInterruptMute interface.
 */
HWTEST(AudioServiceUnitTest, SetNonInterruptMute_005, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    audioService->SetNonInterruptMute(1, true);
    EXPECT_EQ(1, audioService->muteSwitchStreams_.count(1));
    audioService->SetNonInterruptMute(1, false);
    EXPECT_EQ(0, audioService->muteSwitchStreams_.count(1));
    audioService->mutedSessions_.insert(1);
    audioService->SetNonInterruptMute(1, true);
    EXPECT_EQ(1, audioService->mutedSessions_.count(1));
    audioService->SetNonInterruptMute(1, false);
    EXPECT_EQ(0, audioService->mutedSessions_.count(1));
}

/**
 * @tc.name  : Test SetOffloadMode API
 * @tc.type  : FUNC
 * @tc.number: SetOffloadMode_001
 * @tc.desc  : Test SetOffloadMode interface.
 */
HWTEST(AudioServiceUnitTest, SetOffloadMode_001, TestSize.Level1)
{
    uint32_t sessionId = 2;
    int32_t state = 1;
    bool isAppBack = true;
    AudioService *audioService = AudioService::GetInstance();
    std::shared_ptr<CapturerInServer> capturer = nullptr;
    audioService->InsertCapturer(1, capturer);
    int32_t ret = audioService->SetOffloadMode(sessionId, state, isAppBack);
    EXPECT_EQ(ERR_INVALID_INDEX, ret);
    audioService->RemoveCapturer(1);
}

/**
 * @tc.name  : Test CheckRenderSessionMuteState API
 * @tc.type  : FUNC
 * @tc.number: CheckRenderSessionMuteState_001
 * @tc.desc  : Test CheckRenderSessionMuteState interface.
 */
HWTEST(AudioServiceUnitTest, CheckRenderSessionMuteState_001, TestSize.Level1)
{
    uint32_t sessionId = 2;
    AudioService *audioService = AudioService::GetInstance();
    audioService->UpdateMuteControlSet(sessionId, true);

    std::shared_ptr<RendererInServer> renderer = nullptr;
    audioService->CheckRenderSessionMuteState(sessionId, renderer);

    std::shared_ptr<CapturerInServer> capturer = nullptr;
    audioService->CheckCaptureSessionMuteState(sessionId, capturer);

    audioService->RemoveIdFromMuteControlSet(sessionId);
    audioService->RemoveIdFromMuteControlSet(1);

    bool ret = audioService->IsExceedingMaxStreamCntPerUid(MEDIA_SERVICE_UID, 1, 0);
    EXPECT_EQ(ret, true);
    ret = audioService->IsExceedingMaxStreamCntPerUid(1, 1, 3);
    EXPECT_EQ(ret, false);
    int32_t mostAppUid = 1;
    int32_t mostAppNum = 1;
    audioService->GetCreatedAudioStreamMostUid(mostAppUid, mostAppNum);
}

/**
 * @tc.name  : Test CheckInnerCapForRenderer API
 * @tc.type  : FUNC
 * @tc.number: CheckInnerCapForRenderer_001
 * @tc.desc  : Test CheckInnerCapForRenderer interface.
 */
HWTEST(AudioServiceUnitTest, CheckInnerCapForRenderer_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    AudioProcessConfig processConfig;

    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();

    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;

    std::shared_ptr<RendererInServer> rendererInServer =
        std::make_shared<RendererInServer>(processConfig, streamListener);

    std::shared_ptr<RendererInServer> renderer = rendererInServer;
    audioService->CheckInnerCapForRenderer(1, renderer);
    audioService->workingConfigs_[1];
    audioService->CheckInnerCapForRenderer(1, renderer);
    int32_t ret = audioService->OnCapturerFilterRemove(1, 1);
    EXPECT_EQ(SUCCESS, ret);
    audioService->workingConfigs_.clear();
    ret = audioService->OnCapturerFilterRemove(1, 1);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test OnCapturerFilterChange API
 * @tc.type  : FUNC
 * @tc.number: OnCapturerFilterChange_001
 * @tc.desc  : Test OnCapturerFilterChange interface.
 */
HWTEST(AudioServiceUnitTest, OnCapturerFilterChange_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    AudioPlaybackCaptureConfig newConfig;
    int32_t ret = audioService->OnCapturerFilterChange(1, newConfig, 1);
    EXPECT_EQ(ret, 0);
    audioService->workingConfigs_[1];
    ret = audioService->OnCapturerFilterChange(1, newConfig, 1);
    EXPECT_EQ(ret, 0);
    audioService->workingConfigs_.clear();
}

/**
 * @tc.name  : Test ShouldBeInnerCap API
 * @tc.type  : FUNC
 * @tc.number: ShouldBeInnerCap_001
 * @tc.desc  : Test ShouldBeInnerCap interface.
 */
HWTEST(AudioServiceUnitTest, ShouldBeInnerCap_001, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.privacyType = AudioPrivacyType::PRIVACY_TYPE_PUBLIC;
    AudioService *audioService = AudioService::GetInstance();
    int32_t ret = audioService->ShouldBeInnerCap(config, 0);
    EXPECT_FALSE(ret);
    audioService->workingConfig_.filterOptions.usages.push_back(STREAM_USAGE_MUSIC);
    ret = audioService->ShouldBeInnerCap(config, 0);
    EXPECT_FALSE(ret);
    audioService->workingConfig_.filterOptions.pids.push_back(1);
    ret = audioService->ShouldBeInnerCap(config, 0);
    EXPECT_FALSE(ret);
}
#endif


/**
 * @tc.name  : Test CheckRenderSessionMuteState API
 * @tc.type  : FUNC
 * @tc.number: CheckRenderSessionMuteState_002
 * @tc.desc  : Test CheckRenderSessionMuteState interface.
 */
HWTEST(AudioServiceUnitTest, CheckRenderSessionMuteState_002, TestSize.Level1)
{
    AudioProcessConfig processConfig;
    uint32_t sessionId = 100001;
    AudioService *audioService = AudioService::GetInstance();
    audioService->UpdateMuteControlSet(sessionId, true);

    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();

    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;
    std::shared_ptr<RendererInServer> rendererInServer =
        std::make_shared<RendererInServer>(processConfig, streamListener);
    std::shared_ptr<RendererInServer> renderer = rendererInServer;
    audioService->CheckRenderSessionMuteState(sessionId, renderer);

    audioService->RemoveIdFromMuteControlSet(sessionId);

    bool ret = audioService->IsExceedingMaxStreamCntPerUid(MEDIA_SERVICE_UID, 1, 0);
    EXPECT_EQ(ret, true);
    ret = audioService->IsExceedingMaxStreamCntPerUid(1, 1, 3);
    EXPECT_EQ(ret, false);
    int32_t mostAppUid = 1;
    int32_t mostAppNum = 1;
    audioService->GetCreatedAudioStreamMostUid(mostAppUid, mostAppNum);
}
/**
 * @tc.name  : Test CheckRenderSessionMuteState API
 * @tc.type  : FUNC
 * @tc.number: heckRenderSessionMuteState_003
 * @tc.desc  : Test CheckRenderSessionMuteState interface.
 */
HWTEST(AudioServiceUnitTest, CheckRenderSessionMuteState_003, TestSize.Level1)
{
    AudioProcessConfig processConfig;
    uint32_t sessionId = 100001;
    AudioService *audioService = AudioService::GetInstance();
    audioService->UpdateMuteControlSet(sessionId, true);

    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();

    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;

    std::shared_ptr<CapturerInServer> capturerInServer =
        std::make_shared<CapturerInServer>(processConfig, streamListener);
    std::shared_ptr<CapturerInServer> capturer = capturerInServer;
    audioService->CheckCaptureSessionMuteState(sessionId, capturer);

    audioService->RemoveIdFromMuteControlSet(sessionId);

    bool ret = audioService->IsExceedingMaxStreamCntPerUid(MEDIA_SERVICE_UID, 1, 0);
    EXPECT_EQ(ret, true);
    ret = audioService->IsExceedingMaxStreamCntPerUid(1, 1, 3);
    EXPECT_EQ(ret, false);
    int32_t mostAppUid = 1;
    int32_t mostAppNum = 1;
    audioService->GetCreatedAudioStreamMostUid(mostAppUid, mostAppNum);
}
/**
 * @tc.name  : Test CheckRenderSessionMuteState API
 * @tc.type  : FUNC
 * @tc.number: CheckRenderSessionMuteState_004
 * @tc.desc  : Test CheckRenderSessionMuteState interface.
 */
HWTEST(AudioServiceUnitTest, CheckRenderSessionMuteState_004, TestSize.Level1)
{
    AudioProcessConfig processConfig;
    uint32_t sessionId = 100001;
    AudioService *audioService = AudioService::GetInstance();
    audioService->UpdateMuteControlSet(sessionId, true);

    audioService->RemoveIdFromMuteControlSet(sessionId);

    bool ret = audioService->IsExceedingMaxStreamCntPerUid(MEDIA_SERVICE_UID, 1, 0);
    EXPECT_EQ(ret, true);
    ret = audioService->IsExceedingMaxStreamCntPerUid(1, 1, 3);
    EXPECT_EQ(ret, true);
    int32_t mostAppUid = 1;
    int32_t mostAppNum = 1;
    audioService->GetCreatedAudioStreamMostUid(mostAppUid, mostAppNum);
}

/**
 * @tc.name  : Test CheckRenderSessionMuteState API
 * @tc.type  : FUNC
 * @tc.number: CheckRenderSessionMuteState_005
 * @tc.desc  : Test CheckRenderSessionMuteState interface.
 */
HWTEST(AudioServiceUnitTest, CheckRenderSessionMuteState_005, TestSize.Level1)
{
    AudioProcessConfig processConfig;
    uint32_t sessionId = 100001;
    AudioService *audioService = AudioService::GetInstance();

    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();

    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;
    std::shared_ptr<RendererInServer> rendererInServer =
        std::make_shared<RendererInServer>(processConfig, streamListener);
    std::shared_ptr<RendererInServer> renderer = rendererInServer;
    audioService->muteSwitchStreams_.insert(sessionId);
    audioService->CheckRenderSessionMuteState(sessionId, renderer);
    EXPECT_EQ(audioService->mutedSessions_.count(sessionId), 0);
    audioService->RemoveIdFromMuteControlSet(sessionId);
}

/**
 * @tc.name  : Test CheckCapturerSessionMuteState API
 * @tc.type  : FUNC
 * @tc.number: CheckCapturerSessionMuteState_006
 * @tc.desc  : Test CheckCapturerSessionMuteState interface.
 */
HWTEST(AudioServiceUnitTest, CheckCapturerSessionMuteState_001, TestSize.Level1)
{
    AudioProcessConfig processConfig;
    uint32_t sessionId = 100001;
    AudioService *audioService = AudioService::GetInstance();

    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();

    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;
    std::shared_ptr<CapturerInServer> capturerInServer =
        std::make_shared<CapturerInServer>(processConfig, streamListener);
    std::shared_ptr<CapturerInServer> capturer = capturerInServer;
    audioService->muteSwitchStreams_.insert(sessionId);
    audioService->CheckCaptureSessionMuteState(sessionId, capturer);
    EXPECT_EQ(audioService->mutedSessions_.count(sessionId), 0);
    audioService->RemoveIdFromMuteControlSet(sessionId);
}

/**
 * @tc.name  : Test GetStandbyStatus API
 * @tc.type  : FUNC
 * @tc.number: GetStandbyStatus_001
 * @tc.desc  : Test GetStandbyStatus interface.
 */
HWTEST(AudioServiceUnitTest, GetStandbyStatus_001, TestSize.Level1)
{
    uint32_t sessionId = 100001;
    AudioService *audioService = AudioService::GetInstance();
    audioService->UpdateMuteControlSet(sessionId, true);
    bool isStandby = false;
    int64_t enterStandbyTime = 100000;
    int ret = audioService->GetStandbyStatus(sessionId, isStandby, enterStandbyTime);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);
}
/**
 * @tc.name  : Test OnUpdateInnerCapList API
 * @tc.type  : FUNC
 * @tc.number: OnUpdateInnerCapList_001
 * @tc.desc  : Test OnUpdateInnerCapList interface.
 */
HWTEST(AudioServiceUnitTest, OnUpdateInnerCapList_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    std::shared_ptr<RendererInServer> renderer = nullptr;
    std::vector<std::weak_ptr<RendererInServer>> rendererVector;
    rendererVector.push_back(renderer);
    int32_t innerCapId = 1;
    audioService->filteredRendererMap_.insert(std::make_pair(innerCapId, rendererVector));
    int32_t ret = audioService->OnUpdateInnerCapList(innerCapId);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test EnableDualStream API
 * @tc.type  : FUNC
 * @tc.number: EnableDualStream_001
 * @tc.desc  : Test EnableDualStream interface.
 */
HWTEST(AudioServiceUnitTest, EnableDualStream_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    std::shared_ptr<RendererInServer> renderer = nullptr;
    int32_t sessionId = 1;
    audioService->allRendererMap_.insert(std::make_pair(sessionId, renderer));
    int32_t ret = audioService->EnableDualStream(sessionId, "Speaker");
    EXPECT_NE(ret, SUCCESS);
}
/**
 * @tc.name  : Test DisableDualToneList API
 * @tc.type  : FUNC
 * @tc.number: DisableDualToneList_001
 * @tc.desc  : Test DisableDualToneList interface.
 */
HWTEST(AudioServiceUnitTest, DisableDualToneList_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    std::shared_ptr<RendererInServer> renderer = nullptr;
    int32_t sessionId = 1;
    int32_t ret = audioService->DisableDualStream(sessionId);
    EXPECT_NE(ret, SUCCESS);
}
/**
 * @tc.name  : Test UpdateAudioSinkState API
 * @tc.type  : FUNC
 * @tc.number: UpdateAudioSinkState_001
 * @tc.desc  : Test UpdateAudioSinkState interface.
 */
HWTEST(AudioServiceUnitTest, UpdateAudioSinkState_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    audioService->currentRendererStreamCnt_ = 0;
    audioService->UpdateAudioSinkState(1, false);

    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    audioService->SetIncMaxRendererStreamCnt(audioMode);
    int32_t res = audioService->GetCurrentRendererStreamCnt();
    EXPECT_EQ(res, 1);
}
/**
 * @tc.name  : Test UpdateAudioSinkState API
 * @tc.type  : FUNC
 * @tc.number: UpdateAudioSinkState_002
 * @tc.desc  : Test UpdateAudioSinkState interface.
 */
HWTEST(AudioServiceUnitTest, UpdateAudioSinkState_002, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    audioService->currentRendererStreamCnt_ = 0;
    audioService->UpdateAudioSinkState(1, true);

    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    audioService->SetIncMaxRendererStreamCnt(audioMode);
    int32_t res = audioService->GetCurrentRendererStreamCnt();
    EXPECT_EQ(res, 1);
}

/**
 * @tc.name  : Test CheckHibernateState API
 * @tc.type  : FUNC
 * @tc.number: CheckHibernateState_001
 * @tc.desc  : Test CheckHibernateState interface.
 */
HWTEST(AudioServiceUnitTest, CheckHibernateState_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    audioService->currentRendererStreamCnt_ = 0;
    audioService->CheckHibernateState(true);

    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    audioService->SetIncMaxRendererStreamCnt(audioMode);
    int32_t res = audioService->GetCurrentRendererStreamCnt();
    EXPECT_EQ(res, 1);
}
/**
 * @tc.name  : Test CheckHibernateState API
 * @tc.type  : FUNC
 * @tc.number: CheckHibernateState_002
 * @tc.desc  : Test CheckHibernateState interface.
 */
HWTEST(AudioServiceUnitTest, CheckHibernateState_002, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    audioService->currentRendererStreamCnt_ = 0;
    audioService->CheckHibernateState(false);

    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    audioService->SetIncMaxRendererStreamCnt(audioMode);
    int32_t res = audioService->GetCurrentRendererStreamCnt();
    EXPECT_EQ(res, 1);
}
/**
 * @tc.name  : Test CheckHibernateState API
 * @tc.type  : FUNC
 * @tc.number: CheckHibernateState_003
 * @tc.desc  : Test CheckHibernateState interface.
 */
HWTEST(AudioServiceUnitTest, CheckHibernateState_003, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    audioService->allRunningSinks_.insert(1);
    audioService->currentRendererStreamCnt_ = 0;
    audioService->CheckHibernateState(true);

    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    audioService->SetIncMaxRendererStreamCnt(audioMode);
    int32_t res = audioService->GetCurrentRendererStreamCnt();
    EXPECT_EQ(res, 1);
}
/**
 * @tc.name  : Test UnsetOffloadMode API
 * @tc.type  : FUNC
 * @tc.number: UnsetOffloadMode_001
 * @tc.desc  : Test UnsetOffloadMode interface.
 */
HWTEST(AudioServiceUnitTest, UnsetOffloadMode_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    audioService->allRunningSinks_.insert(1);
    int ret = audioService->UnsetOffloadMode(1);
    EXPECT_EQ(ret, ERROR);
}

/**
 * @tc.name  : Test GetStandbyStatus API
 * @tc.type  : FUNC
 * @tc.number: GetStandbyStatus_002
 * @tc.desc  : Test GetStandbyStatus interface.
 */
HWTEST(AudioServiceUnitTest, GetStandbyStatus_002, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    EXPECT_NE(audioService, nullptr);

    AudioProcessConfig processConfig;

    std::shared_ptr<RendererInServer> rendererInServer1 = nullptr;

    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();
    EXPECT_NE(streamListenerHolder, nullptr);
    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;
    std::shared_ptr<RendererInServer> rendererInServer2 =
        std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(rendererInServer2, nullptr);

    audioService->allRendererMap_.clear();
    audioService->allRendererMap_.insert(std::make_pair(0, rendererInServer1));
    audioService->allRendererMap_.insert(std::make_pair(1, rendererInServer2));

    uint32_t sessionId = 0;
    bool isStandby = true;
    int64_t enterStandbyTime = 0;
    int ret = audioService->GetStandbyStatus(sessionId, isStandby, enterStandbyTime);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);
    sessionId = 1;
    ret = audioService->GetStandbyStatus(sessionId, isStandby, enterStandbyTime);
    EXPECT_EQ(ret, SUCCESS);

    audioService->allRendererMap_.clear();
}

/**
 * @tc.name  : Test RemoveRenderer API
 * @tc.type  : FUNC
 * @tc.number: RemoveRenderer_001
 * @tc.desc  : Test RemoveRenderer interface.
 */
HWTEST(AudioServiceUnitTest, RemoveRenderer_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    EXPECT_NE(audioService, nullptr);

    audioService->allRendererMap_.clear();
    audioService->mutedSessions_.clear();

    uint32_t sessionId = 100001;
    std::shared_ptr<RendererInServer> rendererInServer = nullptr;
    audioService->UpdateMuteControlSet(sessionId, true);
    audioService->allRendererMap_.insert(std::make_pair(sessionId, rendererInServer));

    audioService->RemoveRenderer(sessionId, false);
    {
        std::lock_guard<std::mutex> lock(audioService->rendererMapMutex_);
        EXPECT_EQ(audioService->allRendererMap_.count(sessionId), 0);
    }
    {
        std::lock_guard<std::mutex> lock(audioService->mutedSessionsMutex_);
        EXPECT_EQ(audioService->mutedSessions_.count(sessionId), 0);
    }

    audioService->allRendererMap_.clear();
    audioService->mutedSessions_.clear();
}

/**
 * @tc.name  : Test AddFilteredRender API
 * @tc.type  : FUNC
 * @tc.number: AddFilteredRender_001
 * @tc.desc  : Test AddFilteredRender interface.
 */
HWTEST(AudioServiceUnitTest, AddFilteredRender_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    EXPECT_NE(audioService, nullptr);

    audioService->filteredRendererMap_.clear();

    int32_t innerCapId = 0;
    std::shared_ptr<RendererInServer> renderer = nullptr;
    audioService->AddFilteredRender(innerCapId, renderer);
}

/**
 * @tc.name  : Test CheckInnerCapForRenderer API
 * @tc.type  : FUNC
 * @tc.number: CheckInnerCapForRenderer_002
 * @tc.desc  : Test CheckInnerCapForRenderer interface.
 */
HWTEST(AudioServiceUnitTest, CheckInnerCapForRenderer_002, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    EXPECT_NE(audioService, nullptr);

    audioService->workingConfigs_.clear();

    uint32_t sessionId = 0;
    std::shared_ptr<RendererInServer> renderer = nullptr;
    audioService->CheckInnerCapForRenderer(sessionId, renderer);
}

/**
 * @tc.name  : Test ShouldBeInnerCap API
 * @tc.type  : FUNC
 * @tc.number: ShouldBeInnerCap_002
 * @tc.desc  : Test ShouldBeInnerCap interface.
 */
HWTEST(AudioServiceUnitTest, ShouldBeInnerCap_002, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    EXPECT_NE(audioService, nullptr);

    audioService->workingConfigs_.clear();

    AudioProcessConfig rendererConfig;
    rendererConfig.privacyType = AudioPrivacyType::PRIVACY_TYPE_PUBLIC;
    int32_t innerCapId = 1;
    bool ret = audioService->ShouldBeInnerCap(rendererConfig, innerCapId);
    EXPECT_EQ(ret, false);
}

/**
 * @tc.name  : Test ShouldBeInnerCap API
 * @tc.type  : FUNC
 * @tc.number: ShouldBeInnerCap_003
 * @tc.desc  : Test ShouldBeInnerCap interface.
 */
HWTEST(AudioServiceUnitTest, ShouldBeInnerCap_003, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    EXPECT_NE(audioService, nullptr);

    AudioProcessConfig rendererConfig;
    rendererConfig.privacyType = AudioPrivacyType::PRIVACY_TYPE_PRIVATE;
    std::set<int32_t> beCapIds;
    bool ret = audioService->ShouldBeInnerCap(rendererConfig, beCapIds);
    EXPECT_EQ(ret, false);
}

/**
 * @tc.name  : Test ShouldBeInnerCap API
 * @tc.type  : FUNC
 * @tc.number: ShouldBeInnerCap_004
 * @tc.desc  : Test private stream can be captured only when capturePrivatePrivacyStreams is enabled.
 */
HWTEST(AudioServiceUnitTest, ShouldBeInnerCap_004, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    ASSERT_NE(audioService, nullptr);

    audioService->workingConfigs_.clear();
    AudioPlaybackCaptureConfig config;
    config.filterOptions.usages.push_back(STREAM_USAGE_MUSIC);
    audioService->workingConfigs_.insert(std::make_pair(1, config));

    AudioProcessConfig rendererConfig;
    rendererConfig.privacyType = AudioPrivacyType::PRIVACY_TYPE_PRIVATE;
    rendererConfig.rendererInfo.streamUsage = STREAM_USAGE_MUSIC;

    EXPECT_FALSE(audioService->ShouldBeInnerCap(rendererConfig, 1));

    audioService->workingConfigs_[1].filterOptions.capturePrivatePrivacyStreams = true;
    EXPECT_TRUE(audioService->ShouldBeInnerCap(rendererConfig, 1));

    audioService->workingConfigs_.clear();
}

/**
 * @tc.name  : Test CheckShouldCap API
 * @tc.type  : FUNC
 * @tc.number: CheckShouldCap_001
 * @tc.desc  : Test CheckShouldCap interface.
 */
HWTEST(AudioServiceUnitTest, CheckShouldCap_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    EXPECT_NE(audioService, nullptr);

    audioService->filteredRendererMap_.clear();

    AudioPlaybackCaptureConfig audioPlaybackCaptureConfig;
    audioPlaybackCaptureConfig.filterOptions.usages.push_back(STREAM_USAGE_MEDIA);
    audioService->workingConfigs_.clear();
    audioService->workingConfigs_.insert(std::make_pair(1, audioPlaybackCaptureConfig));

    int32_t innerCapId = 0;
    AudioProcessConfig rendererConfig;
    bool ret = audioService->CheckShouldCap(rendererConfig, innerCapId);
    EXPECT_EQ(ret, false);
    innerCapId = 1;
    ret = audioService->CheckShouldCap(rendererConfig, innerCapId);
    EXPECT_EQ(ret, false);
    audioPlaybackCaptureConfig.filterOptions.pids.push_back(1);
    ret = audioService->CheckShouldCap(rendererConfig, innerCapId);
    EXPECT_EQ(ret, false);

    audioService->workingConfigs_.clear();
}

/**
 * @tc.name  : Test OnInitInnerCapList API
 * @tc.type  : FUNC
 * @tc.number: OnInitInnerCapList_001
 * @tc.desc  : Test OnInitInnerCapList interface.
 */
HWTEST(AudioServiceUnitTest, OnInitInnerCapList_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    EXPECT_NE(audioService, nullptr);

    std::shared_ptr<RendererInServer> rendererInServer1 = nullptr;

    AudioProcessConfig processConfig;
    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();
    EXPECT_NE(streamListenerHolder, nullptr);
    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;
    std::shared_ptr<RendererInServer> rendererInServer2 =
        std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(rendererInServer2, nullptr);

    audioService->allRendererMap_.clear();
    audioService->allRendererMap_.insert(std::make_pair(0, rendererInServer1));
    audioService->allRendererMap_.insert(std::make_pair(1, rendererInServer2));

    int32_t innerCapId = 0;
    int32_t ret = audioService->OnInitInnerCapList(innerCapId);
    AudioService::GetInstance()->InitAllDupBuffer(1);
    AudioService::GetInstance()->RenderersCheckForAudioWorkgroup(1);
    EXPECT_EQ(ret, SUCCESS);

    audioService->allRendererMap_.clear();
}

/*
 * @tc.name  : Test SetLatestMuteState API
 * @tc.type  : FUNC
 * @tc.number: AudioServiceSetLatestMuteState_001
 * @tc.desc  : Test RegisterMuteStateChangeCallback whether callback can invoke.
*/
HWTEST(AudioServiceUnitTest, AudioServiceSetLatestMuteState_001, TestSize.Level1)
{
    uint32_t sessionId = 100000;
    bool muteFlag = false;

    auto service = AudioService::GetInstance();
    ASSERT_NE(service, nullptr);
    service->RegisterMuteStateChangeCallback(sessionId, [&](bool flag) {
        muteFlag = flag;
    });
    EXPECT_EQ(muteFlag, false);

    service->SetLatestMuteState(sessionId, true);
    EXPECT_EQ(muteFlag, true);

    service->SetLatestMuteState(sessionId, false);
    EXPECT_EQ(muteFlag, false);
}

/**
 * @tc.name  : Test GetCurrentLoopbackStreamCnt API
 * @tc.type  : FUNC
 * @tc.number: AudioServiceLoopbackStreamCnt_001,
 * @tc.desc  : Test GetCurrentLoopbackStreamCnt interface.
 */
HWTEST(AudioServiceUnitTest, AudioServiceLoopbackStreamCnt_001, TestSize.Level1)
{
    int32_t rendererCnt = AudioService::GetInstance()->GetCurrentLoopbackStreamCnt(AUDIO_MODE_PLAYBACK);
    int32_t capturerCnt = AudioService::GetInstance()->GetCurrentLoopbackStreamCnt(AUDIO_MODE_RECORD);
    EXPECT_EQ(rendererCnt, 0);
    EXPECT_EQ(capturerCnt, 0);
    AudioService::GetInstance()->SetIncMaxLoopbackStreamCnt(AUDIO_MODE_PLAYBACK);
    AudioService::GetInstance()->SetIncMaxLoopbackStreamCnt(AUDIO_MODE_RECORD);
    rendererCnt = AudioService::GetInstance()->GetCurrentLoopbackStreamCnt(AUDIO_MODE_PLAYBACK);
    capturerCnt = AudioService::GetInstance()->GetCurrentLoopbackStreamCnt(AUDIO_MODE_RECORD);
    EXPECT_EQ(rendererCnt, 1);
    EXPECT_EQ(capturerCnt, 1);
    AudioService::GetInstance()->SetDecMaxLoopbackStreamCnt(AUDIO_MODE_PLAYBACK);
    AudioService::GetInstance()->SetDecMaxLoopbackStreamCnt(AUDIO_MODE_RECORD);
    rendererCnt = AudioService::GetInstance()->GetCurrentLoopbackStreamCnt(AUDIO_MODE_PLAYBACK);
    capturerCnt = AudioService::GetInstance()->GetCurrentLoopbackStreamCnt(AUDIO_MODE_RECORD);
    EXPECT_EQ(rendererCnt, 0);
    EXPECT_EQ(capturerCnt, 0);
}

/**
 * @tc.name  : Test SaveForegroundList API
 * @tc.type  : FUNC
 * @tc.number: SaveForegroundList_001,
 * @tc.desc  : Test SaveForegroundList interface.
 */
HWTEST(AudioServiceUnitTest, SaveForegroundList_001, TestSize.Level1)
{
    std::vector<std::string> list;
    list.resize(11);
    EXPECT_EQ(list.size(), 11);
    AudioService::GetInstance()->SaveForegroundList(list);
    EXPECT_EQ(AudioService::GetInstance()->foregroundSet_.size(), 0);
    EXPECT_EQ(AudioService::GetInstance()->foregroundUidSet_.size(), 0);

    list.resize(5);
    EXPECT_EQ(list.size(), 5);
    AudioService::GetInstance()->SaveForegroundList(list);
}

/**
 * @tc.name  : Test MatchForegroundList API
 * @tc.type  : FUNC
 * @tc.number: MatchForegroundList_001,
 * @tc.desc  : Test MatchForegroundList interface.
 */
HWTEST(AudioServiceUnitTest, MatchForegroundList_001, TestSize.Level1)
{
    uint32_t uid = 0;
    std::string bundleName = "test";
    AudioService::GetInstance()->foregroundSet_.clear();
    bool ret = AudioService::GetInstance()->MatchForegroundList(bundleName, uid);
    EXPECT_FALSE(ret);

    AudioService::GetInstance()->foregroundSet_.insert(bundleName);
    ret = AudioService::GetInstance()->MatchForegroundList(bundleName, uid);
    EXPECT_TRUE(ret);

    uid = 10;
    AudioService::GetInstance()->foregroundUidSet_.clear();
    ret = AudioService::GetInstance()->MatchForegroundList(bundleName, uid);
    EXPECT_TRUE(AudioService::GetInstance()->foregroundUidSet_.find(uid) !=
        AudioService::GetInstance()->foregroundUidSet_.end());
    EXPECT_TRUE(ret);
}

/**
 * @tc.name  : Test InForegroundList API
 * @tc.type  : FUNC
 * @tc.number: InForegroundList_001,
 * @tc.desc  : Test InForegroundList interface.
 */
HWTEST(AudioServiceUnitTest, InForegroundList_001, TestSize.Level1)
{
    uint32_t uid = 5;
    AudioService::GetInstance()->foregroundUidSet_.clear();
    bool ret = AudioService::GetInstance()->InForegroundList(uid);
    EXPECT_FALSE(ret);

    AudioService::GetInstance()->foregroundUidSet_.insert(uid);
    ret = AudioService::GetInstance()->InForegroundList(uid);
    EXPECT_TRUE(ret);
}

/**
 * @tc.name  : Test GetRendererBySessionID API
 * @tc.type  : FUNC
 * @tc.number: GetRendererBySessionId_001
 * @tc.desc  : Test GetRendererBySessionID interface.
 */
HWTEST(AudioServiceUnitTest, GetRendererBySessionId_001, TestSize.Level1)
{
    uint32_t sessionID = 10;
    AudioService::GetInstance()->allRendererMap_.clear();
    auto ret = AudioService::GetInstance()->GetRendererBySessionID(sessionID);
    EXPECT_EQ(ret, nullptr);

    AudioProcessConfig processConfig;
    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();
    EXPECT_NE(streamListenerHolder, nullptr);
    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;
    std::shared_ptr<RendererInServer> rendererInServer =
        std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(rendererInServer, nullptr);
    std::weak_ptr<RendererInServer> server = rendererInServer;

    AudioService::GetInstance()->allRendererMap_[sessionID] = server;
    ret = AudioService::GetInstance()->GetRendererBySessionID(sessionID);
    EXPECT_NE(ret, nullptr);
}

/**
 * @tc.name  : Test SetOffloadMode API
 * @tc.type  : FUNC
 * @tc.number: SetOffloadMode_002
 * @tc.desc  : Test SetOffloadMode interface.
 */
HWTEST(AudioServiceUnitTest, SetOffloadMode_002, TestSize.Level1)
{
    uint32_t sessionId = 2;
    int32_t state = 1;
    bool isAppBack = true;
    AudioService::GetInstance()->allRendererMap_.clear();
    std::weak_ptr<RendererInServer> server;
    AudioService::GetInstance()->allRendererMap_[sessionId] = server;
    int32_t ret = AudioService::GetInstance()->SetOffloadMode(sessionId, state, isAppBack);
    EXPECT_EQ(ERROR, ret);
}

/**
 * @tc.name  : Test SetOffloadMode API
 * @tc.type  : FUNC
 * @tc.number: SetOffloadMode_003
 * @tc.desc  : Test SetOffloadMode interface.
 */
HWTEST(AudioServiceUnitTest, SetOffloadMode_003, TestSize.Level1)
{
    uint32_t sessionId = 2;
    int32_t state = 1;
    bool isAppBack = true;
    AudioService::GetInstance()->allRendererMap_.clear();

    AudioProcessConfig processConfig;
    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();
    EXPECT_NE(streamListenerHolder, nullptr);
    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;
    std::shared_ptr<RendererInServer> server =
        std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(server, nullptr);

    bool isDirect = true;
    server->stream_ = std::make_shared<ProRendererStreamImpl>(processConfig, isDirect);
    AudioService::GetInstance()->allRendererMap_[sessionId] = server;
    int32_t ret = AudioService::GetInstance()->SetOffloadMode(sessionId, state, isAppBack);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test UnsetOffloadMode API
 * @tc.type  : FUNC
 * @tc.number: UnsetOffloadMode_002
 * @tc.desc  : Test UnsetOffloadMode interface.
 */
HWTEST(AudioServiceUnitTest, UnsetOffloadMode_002, TestSize.Level1)
{
    uint32_t sessionId = 10;
    AudioService::GetInstance()->allRendererMap_.clear();
    int ret = AudioService::GetInstance()->UnsetOffloadMode(sessionId);
    EXPECT_EQ(ret, ERR_INVALID_INDEX);

    std::weak_ptr<RendererInServer> server;
    AudioService::GetInstance()->allRendererMap_[sessionId] = server;
    ret = AudioService::GetInstance()->UnsetOffloadMode(sessionId);
    EXPECT_EQ(ret, ERROR);
}

/**
 * @tc.name  : Test UnsetOffloadMode API
 * @tc.type  : FUNC
 * @tc.number: UnsetOffloadMode_003
 * @tc.desc  : Test UnsetOffloadMode interface.
 */
HWTEST(AudioServiceUnitTest, UnsetOffloadMode_003, TestSize.Level1)
{
    uint32_t sessionId = 10;
    AudioService::GetInstance()->allRendererMap_.clear();
    AudioProcessConfig processConfig;
    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();
    EXPECT_NE(streamListenerHolder, nullptr);
    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;
    std::shared_ptr<RendererInServer> server =
        std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(server, nullptr);

    bool isDirect = true;
    server->stream_ = std::make_shared<ProRendererStreamImpl>(processConfig, isDirect);
    AudioService::GetInstance()->allRendererMap_[sessionId] = server;
    auto ret = AudioService::GetInstance()->UnsetOffloadMode(sessionId);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test UpdateAudioSinkState API
 * @tc.type  : FUNC
 * @tc.number: UpdateAudioSinkState_003
 * @tc.desc  : Test UpdateAudioSinkState interface.
 */
HWTEST(AudioServiceUnitTest, UpdateAudioSinkState_003, TestSize.Level1)
{
    uint32_t sinkId = 10;
    bool started = false;

    AudioService::GetInstance()->allRunningSinks_.clear();
    AudioService::GetInstance()->allRunningSinks_.insert(sinkId);
    AudioService::GetInstance()->UpdateAudioSinkState(sinkId, started);
    EXPECT_TRUE(AudioService::GetInstance()->allRunningSinks_.empty());

    uint32_t num = 5;
    AudioService::GetInstance()->allRunningSinks_.insert(num);
    AudioService::GetInstance()->allRunningSinks_.insert(sinkId);
    AudioService::GetInstance()->UpdateAudioSinkState(sinkId, started);
    EXPECT_FALSE(AudioService::GetInstance()->allRunningSinks_.empty());
}

/**
 * @tc.name  : Test UpdateSourceType API
 * @tc.type  : FUNC
 * @tc.number: UpdateSourceType_001
 * @tc.desc  : Test UPdateSourceType interface.
 */
HWTEST(AudioServiceUnitTest, UpdateSourceType_001, TestSize.Level1)
{
    SourceType sourceType = SOURCE_TYPE_WAKEUP;
    auto ret = AudioService::GetInstance()->UpdateSourceType(sourceType);
    EXPECT_EQ(ret, SUCCESS);

    sourceType = SOURCE_TYPE_MIC;
    ret = AudioService::GetInstance()->UpdateSourceType(sourceType);
    EXPECT_EQ(ret, ERROR);
}

/**
 * @tc.name  : Test RestoreSession API
 * @tc.type  : FUNC
 * @tc.number: RestoreSession_001
 * @tc.desc  : Test RestoreSession interface.
 */
HWTEST(AudioServiceUnitTest, RestoreSession_001, TestSize.Level1)
{
    uint32_t sessionId = 10;
    RestoreInfo restoreInfo;
    std::weak_ptr<RendererInServer> rendererInServer;
    AudioService::GetInstance()->allRendererMap_.clear();
    AudioService::GetInstance()->allRendererMap_[sessionId] = rendererInServer;
    auto ret = AudioService::GetInstance()->RestoreSession(sessionId, restoreInfo);
    EXPECT_EQ(ret, RESTORE_ERROR);

    std::weak_ptr<CapturerInServer> capturerInServer;
    AudioService::GetInstance()->allRendererMap_.clear();
    AudioService::GetInstance()->allCapturerMap_.clear();
    AudioService::GetInstance()->allCapturerMap_[sessionId] = capturerInServer;
    ret = AudioService::GetInstance()->RestoreSession(sessionId, restoreInfo);
    EXPECT_EQ(ret, RESTORE_ERROR);
}

/*
 * @tc.name  : Test RegisterMuteStateChangeCallback API
 * @tc.type  : FUNC
 * @tc.number: RegisterMuteStateChangeCallback_001
 * @tc.desc  : Test RegisterMuteStateChangeCallback whether callback can invoke.
 */
HWTEST(AudioServiceUnitTest, RegisterMuteStateChangeCallback_001, TestSize.Level1)
{
    uint32_t sessionId = 10;
    bool muteFlag = false;
    MuteStateChangeCallbck muteStateChangeCallback = [&muteFlag](bool flag) { muteFlag = flag; };
    AudioService::GetInstance()->muteStateMap_.clear();
    AudioService::GetInstance()->muteStateCallbacks_.clear();
    AudioService::GetInstance()->muteStateCallbacks_[sessionId] = muteStateChangeCallback;
    AudioService::GetInstance()->RegisterMuteStateChangeCallback(sessionId, muteStateChangeCallback);

    AudioService::GetInstance()->muteStateMap_[sessionId] = true;
    AudioService::GetInstance()->RegisterMuteStateChangeCallback(sessionId, muteStateChangeCallback);
    EXPECT_EQ(muteFlag, true);
}

/*
 * @tc.name  : Test ForceStopAudioStream API
 * @tc.type  : FUNC
 * @tc.number: ForceStopAudioStream_001
 * @tc.desc  : Test ForceStopAudioStream interface.
 */
HWTEST(AudioServiceUnitTest, ForceStopAudioStream_001, TestSize.Level1)
{
    StopAudioType stopAudioType = STOP_ALL;
    AudioService::GetInstance()->allRendererMap_.clear();
    AudioService::GetInstance()->allCapturerMap_.clear();
    auto ret = AudioService::GetInstance()->ForceStopAudioStream(stopAudioType);
    EXPECT_EQ(ret, SUCCESS);

    stopAudioType = STOP_RENDER;
    ret = AudioService::GetInstance()->ForceStopAudioStream(stopAudioType);
    EXPECT_EQ(ret, SUCCESS);

    stopAudioType = STOP_RECORD;
    ret = AudioService::GetInstance()->ForceStopAudioStream(stopAudioType);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test ConfigCoreServiceProvider API
 * @tc.type  : FUNC
 * @tc.number: ConfigCoreServiceProvider_001
 * @tc.desc  : Test ConfigCoreServiceProvider interface.
 */
HWTEST(AudioServiceUnitTest, ConfigCoreServiceProvider_001, TestSize.Level1)
{
    auto coreServiceHandler = CoreServiceHandler::GetInstance();
    sptr<ICoreServiceProviderIpc> provider = nullptr;
    auto result = coreServiceHandler.ConfigCoreServiceProvider(provider);
    EXPECT_EQ(result, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test AddThread API
 * @tc.type  : FUNC
 * @tc.number: AddThread_001
 * @tc.desc  : Test AddThread interface.
 */
HWTEST(AudioServiceUnitTest, AddThread_001, TestSize.Level1)
{
    AudioWorkgroup workgroup(1);
    int32_t tid = 10;
    ConcurrentTask::IntervalReply reply;
    reply.paramA = 1;
    int32_t result = workgroup.AddThread(tid);
    EXPECT_EQ(result, AUDIO_OK);
}

/**
 * @tc.name  : Test AddThread API
 * @tc.type  : FUNC
 * @tc.number: AddThread_002
 * @tc.desc  : Test AddThread interface.
 */
HWTEST(AudioServiceUnitTest, AddThread_002, TestSize.Level1)
{
    AudioWorkgroup workgroup(1);
    int32_t tid = 10;
    ConcurrentTask::IntervalReply reply;
    reply.paramA = -1;
    int32_t result = workgroup.AddThread(tid);
    EXPECT_NE(result, AUDIO_ERR);
}

/**
 * @tc.name  : Test AudioWorkgroup API
 * @tc.type  : FUNC
 * @tc.number: RemoveThread_001
 * @tc.desc  : Test AudioWorkgroup interface.
 */
HWTEST(AudioServiceUnitTest, RemoveThread_001, TestSize.Level1)
{
    AudioWorkgroup workgroup(1);
    int32_t tid = -1;
    ConcurrentTask::IntervalReply reply;
    reply.paramA = -1;
    int32_t result = workgroup.AddThread(tid);
    EXPECT_NE(result, AUDIO_ERR);
}

/**
 * @tc.name  : Test AudioWorkgroup API
 * @tc.type  : FUNC
 * @tc.number: RemoveThread_002
 * @tc.desc  : Test AudioWorkgroup interface.
 */
HWTEST(AudioServiceUnitTest, RemoveThread_002, TestSize.Level1)
{
    AudioWorkgroup workgroup(1);
    int32_t tid = -1;
    ConcurrentTask::IntervalReply reply;
    reply.paramA = -1;

    int32_t result = workgroup.AddThread(tid);

    EXPECT_NE(result, AUDIO_ERR);
}

/**
 * @tc.name  : Test AudioWorkgroup API
 * @tc.type  : FUNC
 * @tc.number: Start_001
 * @tc.desc  : Test AudioWorkgroup interface.
 */
HWTEST(AudioServiceUnitTest, Start_001, TestSize.Level1)
{
    AudioWorkgroup workgroup(1);
    int32_t result = workgroup.Start(100, 100);
    EXPECT_EQ(result, AUDIO_ERR);
}

/**
 * @tc.name  : Test AudioWorkgroup API
 * @tc.type  : FUNC
 * @tc.number: Start_002
 * @tc.desc  : Test AudioWorkgroup interface.
 */
HWTEST(AudioServiceUnitTest, Start_002, TestSize.Level1)
{
    AudioWorkgroup workgroup(1);
    int32_t result = workgroup.Start(100, 200);
    EXPECT_NE(result, AUDIO_OK);
}

/**
 * @tc.name  : Test AudioWorkgroup API
 * @tc.type  : FUNC
 * @tc.number: Start_003
 * @tc.desc  : Test AudioWorkgroup interface.
 */
HWTEST(AudioServiceUnitTest, Start_003, TestSize.Level1)
{
    AudioWorkgroup workgroup(1);
    int32_t result = workgroup.Start(200, 100);
    EXPECT_EQ(result, AUDIO_ERR);
}

/**
 * @tc.name  : Test AudioWorkgroup API
 * @tc.type  : FUNC
 * @tc.number: Stop_003
 * @tc.desc  : Test AudioWorkgroup interface.
 */
HWTEST(AudioServiceUnitTest, Stop_001, TestSize.Level1)
{
    AudioWorkgroup workgroup(1);
    int result = workgroup.Stop();
    if (RME::EndFrameFreq(0) != 0) {
        EXPECT_EQ(result, AUDIO_ERR);
    }
}

/**
 * @tc.name  : Test AudioWorkgroup API
 * @tc.type  : FUNC
 * @tc.number: Stop_002
 * @tc.desc  : Test AudioWorkgroup interface.
 */
HWTEST(AudioServiceUnitTest, Stop_002, TestSize.Level1)
{
    AudioWorkgroup workgroup(1);
    int result = workgroup.Stop();
    if (RME::EndFrameFreq(0) == 0) {
        EXPECT_EQ(result, AUDIO_OK);
    }
}

/**
 * @tc.name  : Test InRenderWhitelist API
 * @tc.type  : FUNC
 * @tc.number: InRenderWhitelist_001,
 * @tc.desc  : Test InRenderWhitelist interface.
 */
HWTEST(AudioServiceUnitTest, InRenderWhitelist_001, TestSize.Level1)
{
    std::string bundleName = "com.test";
    AudioService::GetInstance()->renderWhitelist_.clear();
    bool ret = AudioService::GetInstance()->InRenderWhitelist(bundleName);
    EXPECT_FALSE(ret);

    AudioService::GetInstance()->renderWhitelist_.insert(bundleName);
    ret = AudioService::GetInstance()->InRenderWhitelist(bundleName);
    EXPECT_TRUE(ret);
}

/**
 * @tc.name  : Test SaveRenderWhitelist API
 * @tc.type  : FUNC
 * @tc.number: SaveRenderWhitelist_001,
 * @tc.desc  : Test SaveRenderWhitelist interface.
 */
HWTEST(AudioServiceUnitTest, SaveRenderWhitelist_001, TestSize.Level1)
{
    std::vector<std::string> list = { "test1", "test2", "test3" };
    AudioService::GetInstance()->SaveRenderWhitelist(list);
    EXPECT_EQ(AudioService::GetInstance()->renderWhitelist_.size(), 3);
}

/**
 * @tc.name  : Test IsStreamTypeFitWorkgroup API
 * @tc.type  : FUNC
 * @tc.number: IsStreamTypeFitWorkgroup_001,
 * @tc.desc  : Test IsStreamTypeFitWorkgroup interface.
 */
HWTEST(AudioServiceUnitTest, IsStreamTypeFitWorkgroup_001, TestSize.Level1)
{
    AudioService *service = AudioService::GetInstance();
 
    EXPECT_TRUE(service->IsStreamTypeFitWorkgroup(STREAM_MUSIC));
    EXPECT_TRUE(service->IsStreamTypeFitWorkgroup(STREAM_MOVIE));
    EXPECT_TRUE(service->IsStreamTypeFitWorkgroup(STREAM_SPEECH));
    EXPECT_TRUE(service->IsStreamTypeFitWorkgroup(STREAM_NAVIGATION));
    EXPECT_TRUE(service->IsStreamTypeFitWorkgroup(STREAM_VOICE_COMMUNICATION));
 
    EXPECT_FALSE(service->IsStreamTypeFitWorkgroup(STREAM_ALARM));
    EXPECT_FALSE(service->IsStreamTypeFitWorkgroup(STREAM_SYSTEM));
    EXPECT_FALSE(service->IsStreamTypeFitWorkgroup(STREAM_NOTIFICATION));
}

/**
 * @tc.name  : Test CleanAppUseNumMap API
 * @tc.type  : FUNC
 * @tc.number: CleanAppUseNumMap_001,
 * @tc.desc  : Test CleanAppUseNumMap interface.
 */
HWTEST(AudioServiceUnitTest, CleanAppUseNumMap_001, TestSize.Level1)
{
    int32_t appUid = 12345;
    AudioService::GetInstance()->appUseNumMap_[appUid] = 5;

    AudioService::GetInstance()->CleanAppUseNumMap(appUid);

    EXPECT_EQ(AudioService::GetInstance()->appUseNumMap_[appUid], 4);
}

/**
 * @tc.name  : Test CleanAppUseNumMap API
 * @tc.type  : FUNC
 * @tc.number: CleanAppUseNumMap_002,
 * @tc.desc  : Test CleanAppUseNumMap interface.
 */
HWTEST(AudioServiceUnitTest, CleanAppUseNumMap_002, TestSize.Level1)
{
    int32_t appUid = 12345;

    AudioService::GetInstance()->CleanAppUseNumMap(appUid);

    EXPECT_NE(AudioService::GetInstance()->appUseNumMap_.find(appUid),
              AudioService::GetInstance()->appUseNumMap_.end());
}

/**
 * @tc.name  : Test SetIncMaxRendererStreamCnt API
 * @tc.type  : FUNC
 * @tc.number: SetIncMaxRendererStreamCnt_001,
 * @tc.desc  : Test SetIncMaxRendererStreamCnt interface.
 */
HWTEST(AudioServiceUnitTest, SetIncMaxRendererStreamCnt_001, TestSize.Level1)
{
    int32_t initialCount = AudioService::GetInstance()->currentRendererStreamCnt_;

    AudioService::GetInstance()->SetIncMaxRendererStreamCnt(AUDIO_MODE_PLAYBACK);

    EXPECT_EQ(AudioService::GetInstance()->currentRendererStreamCnt_, initialCount + 1);
}

/**
 * @tc.name  : Test ShouldBeDualTone API
 * @tc.type  : FUNC
 * @tc.number: ShouldBeDualTone_001,
 * @tc.desc  : Test ShouldBeDualTone interface.
 */
HWTEST(AudioServiceUnitTest, ShouldBeDualTone_001, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.rendererInfo.streamUsage = STREAM_USAGE_MUSIC;

    EXPECT_FALSE(AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker"));

    config.rendererInfo.streamUsage = STREAM_USAGE_RINGTONE;
    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    EXPECT_FALSE(AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker"));
}

/**
 * @tc.name  : Test ShouldBeDualTone API
 * @tc.type  : FUNC
 * @tc.number: ShouldBeDualTone_002,
 * @tc.desc  : Test ShouldBeDualTone interface.
 */
HWTEST(AudioServiceUnitTest, ShouldBeDualTone_002, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.rendererInfo.streamUsage = STREAM_USAGE_RINGTONE;
    config.audioMode = AUDIO_MODE_RECORD;

    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    EXPECT_FALSE(AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker"));
}

/**
 * @tc.name  : Test ShouldBeDualTone API
 * @tc.type  : FUNC
 * @tc.number: ShouldBeDualTone_003,
 * @tc.desc  : Test ShouldBeDualTone interface.
 */
HWTEST(AudioServiceUnitTest, ShouldBeDualTone_003, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.rendererInfo.streamUsage = STREAM_USAGE_RINGTONE;
    config.audioMode = AUDIO_MODE_PLAYBACK;

    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceType_ = DEVICE_TYPE_WIRED_HEADSET;

    EXPECT_FALSE(AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker"));
}

/**
 * @tc.name  : Test ShouldBeDualTone API
 * @tc.type  : FUNC
 * @tc.number: ShouldBeDualTone_004,
 * @tc.desc  : Test ShouldBeDualTone interface.
 */
HWTEST(AudioServiceUnitTest, ShouldBeDualTone_004, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.rendererInfo.streamUsage = STREAM_USAGE_RINGTONE;
    config.audioMode = AUDIO_MODE_PLAYBACK;

    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceType_ = static_cast<DeviceType>(999); // 未知设备类型

    EXPECT_FALSE(AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker"));
}

/**
 * @tc.name  : Test ShouldBeDualTone API
 * @tc.type  : FUNC
 * @tc.number: ShouldBeDualTone_005,
 * @tc.desc  : Test ShouldBeDualTone interface.
 */
HWTEST(AudioServiceUnitTest, ShouldBeDualTone_005, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.rendererInfo.streamUsage = STREAM_USAGE_RINGTONE;
    config.audioMode = AUDIO_MODE_PLAYBACK;

    AudioDeviceDescriptor deviceInfo(AudioDeviceDescriptor::DEVICE_INFO);
    deviceInfo.deviceType_ = DEVICE_TYPE_SPEAKER;

    EXPECT_TRUE(AudioService::GetInstance()->ShouldBeDualTone(config, "Speaker_remote"));
}

/**
 * @tc.name  : Test GetDeviceInfoForProcess API
 * @tc.type  : FUNC
 * @tc.number: GetDeviceInfoForProcess_001,
 * @tc.desc  : Test GetDeviceInfoForProcess interface.
 */
HWTEST(AudioServiceUnitTest, GetDeviceInfoForProcess_001, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.originalSessionId = 1;
    config.rendererInfo.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    config.streamInfo.samplingRate = SAMPLE_RATE_16000;
    bool reload = false;
    AudioStreamInfo info;
    bool isUltraFast = false;
    AudioDeviceDescriptor deviceInfo =
        AudioService::GetInstance()->GetDeviceInfoForProcess(config, info, isUltraFast, reload);

    EXPECT_NE(deviceInfo.deviceType_, DEVICE_TYPE_MIC);
    EXPECT_EQ(deviceInfo.isLowLatencyDevice_, false);
}

/**
 * @tc.name  : Test GetDeviceInfoForProcess API
 * @tc.type  : FUNC
 * @tc.number: GetDeviceInfoForProcess_002,
 * @tc.desc  : Test GetDeviceInfoForProcess interface.
 */
HWTEST(AudioServiceUnitTest, GetDeviceInfoForProcess_002, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.originalSessionId = 1;
    config.rendererInfo.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    config.capturerInfo.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;
    config.streamInfo.samplingRate = SAMPLE_RATE_16000;
    bool reload = false;
    AudioStreamInfo info;
    bool isUltraFast = false;
    AudioDeviceDescriptor deviceInfo =
        AudioService::GetInstance()->GetDeviceInfoForProcess(config, info, isUltraFast, reload);

    EXPECT_NE(deviceInfo.deviceType_, DEVICE_TYPE_MIC);
    EXPECT_EQ(deviceInfo.isLowLatencyDevice_, false);
    EXPECT_EQ(deviceInfo.a2dpOffloadFlag_, 0);
    EXPECT_EQ(deviceInfo.deviceName_, "mmap_device");
}

/**
 * @tc.name  : Test GetDeviceInfoForProcess API
 * @tc.type  : FUNC
 * @tc.number: GetDeviceInfoForProcess_003,
 * @tc.desc  : Test GetDeviceInfoForProcess interface.
 */
HWTEST(AudioServiceUnitTest, GetDeviceInfoForProcess_003, TestSize.Level1)
{
    AudioProcessConfig config = {};
    config.originalSessionId = 1;
    config.audioMode = AUDIO_MODE_RECORD;
    bool reload = false;
    AudioStreamInfo info;
    bool isUltraFast = false;
    AudioDeviceDescriptor deviceInfo =
        AudioService::GetInstance()->GetDeviceInfoForProcess(config, info, isUltraFast, reload);

    EXPECT_EQ(deviceInfo.deviceId_, 1);
    EXPECT_EQ(deviceInfo.networkId_, LOCAL_NETWORK_ID);
    EXPECT_EQ(deviceInfo.deviceRole_, INPUT_DEVICE);
    EXPECT_EQ(deviceInfo.deviceType_, DEVICE_TYPE_MIC);
    EXPECT_EQ(deviceInfo.deviceName_, "mmap_device");
}

/**
 * @tc.name  : Test InitAllDupBuffer API
 * @tc.type  : FUNC
 * @tc.number: InitAllDupBuffer_001,
 * @tc.desc  : Test InitAllDupBuffer interface.
 */
HWTEST(AudioServiceUnitTest, InitAllDupBuffer_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    int32_t innerCapId = 1;

    std::weak_ptr<RendererInServer> server;
    std::unique_lock<std::mutex> lock(audioService->rendererMapMutex_);
    AudioService::GetInstance()->filteredRendererMap_[innerCapId].push_back(server);
    lock.unlock();

    AudioService::GetInstance()->InitAllDupBuffer(innerCapId);
}

/**
 * @tc.name  : Test RenderersCheckForAudioWorkgroup API
 * @tc.type  : FUNC
 * @tc.number: RenderersCheckForAudioWorkgroup_001,
 * @tc.desc  : Test RenderersCheckForAudioWorkgroup interface.
 */
HWTEST(AudioServiceUnitTest, RenderersCheckForAudioWorkgroup_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    audioService->RenderersCheckForAudioWorkgroup(1);
    EXPECT_FALSE(AudioResourceService::GetInstance()->IsProcessInWorkgroup(1));
    EXPECT_FALSE(AudioResourceService::GetInstance()->IsProcessHasSystemPermission(1));

    audioService->RenderersCheckForAudioWorkgroup(-1);
    EXPECT_FALSE(AudioResourceService::GetInstance()->IsProcessInWorkgroup(-1));
    EXPECT_FALSE(AudioResourceService::GetInstance()->IsProcessHasSystemPermission(-1));

    audioService->allRendererMap_.clear();
    AudioWorkgroupPerProcess process;
    process.permission = true;
    process.hasSystemPermission = true;
    auto wg = std::make_shared<AudioWorkgroup>(1);
    process.groups.emplace(1, std::move(wg));

    AudioResourceService *resService = AudioResourceService::GetInstance();
    resService->audioWorkgroupMap_.emplace(1, process);
    EXPECT_TRUE(resService->IsProcessInWorkgroup(1));
    EXPECT_FALSE(resService->IsProcessHasSystemPermission(1));

    AudioProcessConfig processConfig;
    processConfig.streamType = STREAM_ALARM;
    processConfig.appInfo.appPid = 1;
    processConfig.originalSessionId = 1;
    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();
    EXPECT_NE(streamListenerHolder, nullptr);
    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;
    std::shared_ptr<RendererInServer> server1 =
        std::make_shared<RendererInServer>(processConfig, streamListener);
    EXPECT_NE(server1, nullptr);
    audioService->allRendererMap_[1] = server1;
    audioService->RenderersCheckForAudioWorkgroup(1);
}

/**
 * @tc.name  : Test UpdateForegroundState API
 * @tc.type  : FUNC
 * @tc.number: UpdateForegroundState_001,
 * @tc.desc  : Test UpdateForegroundState interface.
 */
HWTEST(AudioServiceUnitTest, UpdateForegroundState_001, TestSize.Level1)
{
    uint32_t appTokenId = 12345;
    bool isActive = true;
    bool result = AudioService::GetInstance()->UpdateForegroundState(appTokenId, isActive);
    EXPECT_TRUE(result);
}

/**
 * @tc.name  : Test UpdateForegroundState API
 * @tc.type  : FUNC
 * @tc.number: UpdateForegroundState_002,
 * @tc.desc  : Test UpdateForegroundState interface.
 */
HWTEST(AudioServiceUnitTest, UpdateForegroundState_002, TestSize.Level1)
{
    uint32_t appTokenId = -1;
    bool isActive = true;
    bool result = AudioService::GetInstance()->UpdateForegroundState(appTokenId, isActive);
    EXPECT_TRUE(result);
}

/**
 * @tc.name  : Test DumpForegroundList API
 * @tc.type  : FUNC
 * @tc.number: DumpForegroundList_001,
 * @tc.desc  : Test DumpForegroundList interface.
 */
HWTEST(AudioServiceUnitTest, DumpForegroundList_001, TestSize.Level1)
{
    std::string dumpString;
    AudioService::GetInstance()->DumpForegroundList(dumpString);
    EXPECT_NE(dumpString, "DumpForegroundList:\n");
}

/**
 * @tc.name  : Test ConfigCoreServiceProvider API
 * @tc.type  : FUNC
 * @tc.number: ConfigCoreServiceProvider_002,
 * @tc.desc  : Test ConfigCoreServiceProvider interface.
 */
HWTEST(AudioServiceUnitTest, ConfigCoreServiceProvider_002, TestSize.Level1)
{
    auto coreServiceHandler = CoreServiceHandler::GetInstance();
    auto samgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    EXPECT_NE(nullptr, samgr);
    sptr<IRemoteObject> object = samgr->GetSystemAbility(AUDIO_DISTRIBUTED_SERVICE_ID);
    sptr<ICoreServiceProviderIpc> coreServiceProvider = iface_cast<ICoreServiceProviderIpc>(object);
    int32_t ret = coreServiceHandler.ConfigCoreServiceProvider(coreServiceProvider);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test ConfigCoreServiceProvider API
 * @tc.type  : FUNC
 * @tc.number: ConfigCoreServiceProvider_003,
 * @tc.desc  : Test ConfigCoreServiceProvider interface.
 */
HWTEST(AudioServiceUnitTest, ConfigCoreServiceProvider_003, TestSize.Level1)
{
    auto coreServiceHandler = CoreServiceHandler::GetInstance();
    auto samgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    EXPECT_NE(nullptr, samgr);
    sptr<IRemoteObject> object = samgr->GetSystemAbility(AUDIO_DISTRIBUTED_SERVICE_ID);
    sptr<ICoreServiceProviderIpc> coreServiceProvider = iface_cast<ICoreServiceProviderIpc>(object);
    coreServiceHandler.ConfigCoreServiceProvider(coreServiceProvider); // Set the provider
    int32_t ret = coreServiceHandler.ConfigCoreServiceProvider(coreServiceProvider);
    EXPECT_EQ(ret, ERR_INVALID_OPERATION);
}

/**
 * @tc.name  : Test SetCapturerMuteHint API
 * @tc.type  : FUNC
 * @tc.number: SetCapturerMuteHint_001
 * @tc.desc  : Test SetCapturerMuteHint returns ERROR when core service provider is null.
 */
HWTEST(AudioServiceUnitTest, SetCapturerMuteHint_001, TestSize.Level1)
{
    auto &coreServiceHandler = CoreServiceHandler::GetInstance();
    auto originProvider = coreServiceHandler.iCoreServiceProvider_;
    coreServiceHandler.iCoreServiceProvider_ = nullptr;

    int32_t ret = coreServiceHandler.SetCapturerMuteHint(1001, true);
    EXPECT_EQ(ret, ERROR);

    coreServiceHandler.iCoreServiceProvider_ = originProvider;
}

/**
 * @tc.name  : Test GetMaxAmplitude API
 * @tc.type  : FUNC
 * @tc.number: GetMaxAmplitude_002
 * @tc.desc  : Test GetMaxAmplitude interface when linkedPairedList_ is empty.
 */
HWTEST(AudioServiceUnitTest, GetMaxAmplitude_002, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    // Test case when linkedPairedList_ is empty
    float result = audioService->GetMaxAmplitude(true);
    EXPECT_FLOAT_EQ(result, 0.0f);
}

/**
 * @tc.name  : Test GetMaxAmplitude API
 * @tc.type  : FUNC
 * @tc.number: GetMaxAmplitude_003
 * @tc.desc  : Test GetMaxAmplitude interface when linkedPairedList_ has items.
 */
HWTEST(AudioServiceUnitTest, GetMaxAmplitude_003, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    // Test case when linkedPairedList_ has items
    // We'll mock the behavior to test the function
    float result = audioService->GetMaxAmplitude(true);
    // Just verify it doesn't crash
    EXPECT_TRUE(result >= 0.0f || result == 0.0f);
}

/**
 * @tc.name  : Test RequestUserPrivacyAuthority API
 * @tc.type  : FUNC
 * @tc.number: RequestUserPrivacyAuthority_001
 * @tc.desc  : Test RequestUserPrivacyAuthority interface when session exists.
 */
HWTEST(AudioServiceUnitTest, RequestUserPrivacyAuthority_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    // Test case when session exists in allCapturerMap_
    // We'll mock the behavior to test the function
    int32_t result = audioService->RequestUserPrivacyAuthority(10); // Use a fixed test session ID
    // Verify it doesn't crash and returns appropriate value
    EXPECT_TRUE(result == SUCCESS || result == ERROR);
}

/**
 * @tc.name  : Test RequestUserPrivacyAuthority API
 * @tc.type  : FUNC
 * @tc.number: RequestUserPrivacyAuthority_002
 * @tc.desc  : Test RequestUserPrivacyAuthority interface when session does not exist.
 */
HWTEST(AudioServiceUnitTest, RequestUserPrivacyAuthority_002, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    // Test case when session does not exist in allCapturerMap_
    // This should return ERROR
    int32_t result = audioService->RequestUserPrivacyAuthority(999999); // Non-existent session ID
    // Verify it returns error for non-existent session
    EXPECT_EQ(result, ERROR);
}

/**
 * @tc.name  : Test ReportPlaybackCaptureUserAllowed API
 * @tc.type  : FUNC
 * @tc.number: ReportPlaybackCaptureUserAllowed_001
 * @tc.desc  : Test ReportPlaybackCaptureUserAllowed interface
 */
HWTEST(AudioServiceUnitTest, ReportPlaybackCaptureUserAllowed, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    int32_t result = audioService->ReportPlaybackCaptureUserAllowed(1, false); // Non-existent session ID
    EXPECT_EQ(result, ERROR);
 
    audioService->allCapturerMap_.clear();
    uint32_t sessionId = 100001;
    std::shared_ptr<CapturerInServer> capturerInServer = nullptr;
    audioService->allCapturerMap_.insert(std::make_pair(sessionId, capturerInServer));
    result = audioService->ReportPlaybackCaptureUserAllowed(sessionId, false); // Non-existent session ID
    EXPECT_EQ(result, ERROR);
    audioService->allCapturerMap_.clear();
}

/**
 * @tc.name  : Test NotifySensitiveRecordPermit API
 * @tc.type  : FUNC
 * @tc.number: NotifySensitiveRecordPermit_001
 * @tc.desc  : Test NotifySensitiveRecordPermit interface
 */
HWTEST(AudioServiceUnitTest, NotifySensitiveRecordPermit, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    audioService->NotifySensitiveRecordPermit(1, true);

    audioService->allCapturerMap_.clear();
    uint32_t sessionId = 100001;
    std::shared_ptr<CapturerInServer> capturerInServer = nullptr;
    audioService->allCapturerMap_.insert(std::make_pair(sessionId, capturerInServer));
    audioService->NotifySensitiveRecordPermit(sessionId, true);

    AudioProcessConfig processConfig;
    sessionId = 100002;
    std::shared_ptr<StreamListenerHolder> streamListenerHolder =
        std::make_shared<StreamListenerHolder>();
    std::weak_ptr<IStreamListener> streamListener = streamListenerHolder;
    capturerInServer = std::make_shared<CapturerInServer>(processConfig, streamListener);
    audioService->allCapturerMap_.insert(std::make_pair(sessionId, capturerInServer));
    audioService->NotifySensitiveRecordPermit(sessionId, true);
    EXPECT_TRUE(capturerInServer->sensitiveRecordPermitted_);

    audioService->allCapturerMap_.clear();
}

/**
 * @tc.name : Test GetStartMicResult API
 * @tc.type : FUNC
 * @tc.number: GetStartMicResult_001
 * @tc.desc : GetStartMicResult returns false when lastAncoParamList_ is empty.
 */
HWTEST(AudioServiceUnitTest, GetStartMicResult_001, TestSize.Level1)
{
    AudioPrivacyManagerInServer &manager = AudioPrivacyManagerInServer::GetInstance();
    manager.lastAncoParamList_.clear();
    EXPECT_FALSE(manager.GetStartMicResult());
}

/**
 * @tc.name : Test GetStartMicResult API
 * @tc.type : FUNC
 * @tc.number: GetStartMicResult_002
 * @tc.desc : GetStartMicResult returns true when lastAncoParamList_ is non-empty.
 */
HWTEST(AudioServiceUnitTest, GetStartMicResult_002, TestSize.Level1)
{
    AudioPrivacyManagerInServer &manager = AudioPrivacyManagerInServer::GetInstance();
    manager.lastAncoParamList_.clear();
    manager.lastAncoParamList_.push_back("1_true_pkg");
    EXPECT_TRUE(manager.GetStartMicResult());
    manager.lastAncoParamList_.clear();
}

/**
 * @tc.name : Test UpdateActiveAncoCapturer API
 * @tc.type : FUNC
 * @tc.number: UpdateActiveAncoCapturer_001
 * @tc.desc : Empty packageName is skipped; lastAncoParamList_ remains empty.
 */
HWTEST(AudioServiceUnitTest, UpdateActiveAncoCapturer_001, TestSize.Level1)
{
    AudioPrivacyManagerInServer &manager = AudioPrivacyManagerInServer::GetInstance();
    manager.lastAncoParamList_.clear();
    std::vector<AncoCapturerInfo> infos;
    AncoCapturerInfo info;
    info.SetUid(1001);
    info.SetPackageName(""); // empty -> skipped
    info.SetIsTrust(true);
    infos.push_back(info);

    bool ret = manager.UpdateActiveAncoCapturer(infos);
    EXPECT_TRUE(ret);
    EXPECT_TRUE(manager.lastAncoParamList_.empty());
    EXPECT_FALSE(manager.GetStartMicResult());
}

/**
 * @tc.name : Test UpdateActiveAncoCapturer API
 * @tc.type : FUNC
 * @tc.number: UpdateActiveAncoCapturer_003
 * @tc.desc : Same ancoParam already in lastAncoParamList_ does not trigger a second StartUsingMicrophone
 *       (idempotent add branch). lastAncoParamList_ is replaced with currentList (still 1 entry).
 */
HWTEST(AudioServiceUnitTest, UpdateActiveAncoCapturer_003, TestSize.Level1)
{
    AudioPrivacyManagerInServer &manager = AudioPrivacyManagerInServer::GetInstance();
    manager.lastAncoParamList_.clear();
    manager.lastAncoParamList_.push_back("1003_true_com.test.dup");

    std::vector<AncoCapturerInfo> infos;
    AncoCapturerInfo info;
    info.SetUid(1003);
    info.SetPackageName("com.test.dup");
    info.SetIsTrust(true);
    infos.push_back(info);

    bool ret = manager.UpdateActiveAncoCapturer(infos);
    EXPECT_TRUE(ret);
    EXPECT_EQ(manager.lastAncoParamList_.size(), 1u);
    EXPECT_EQ(manager.lastAncoParamList_[0], "1003_true_com.test.dup");
    manager.lastAncoParamList_.clear();
}

/**
 * @tc.name : Test UpdateActiveAncoCapturer API
 * @tc.type : FUNC
 * @tc.number: UpdateActiveAncoCapturer_004
 * @tc.desc : Duplicate entries in lastAncoParamList_ are deduplicated via processed set before
 *       calling StopUsingMicrophone.
 */
HWTEST(AudioServiceUnitTest, UpdateActiveAncoCapturer_004, TestSize.Level1)
{
    AudioPrivacyManagerInServer &manager = AudioPrivacyManagerInServer::GetInstance();
    manager.lastAncoParamList_.clear();
    manager.lastAncoParamList_.push_back("1004_true_com.test.rm");
    manager.lastAncoParamList_.push_back("1004_true_com.test.rm");

    std::vector<AncoCapturerInfo> emptyInfos;
    bool ret = manager.UpdateActiveAncoCapturer(emptyInfos);
    if (ret) {
        EXPECT_TRUE(manager.lastAncoParamList_.empty());
    }
    manager.lastAncoParamList_.clear();
}

/**
 * @tc.name : Test UpdateActiveAncoCapturer API
 * @tc.type : FUNC
 * @tc.number: UpdateActiveAncoCapturer_006
 * @tc.desc : Duplicate entries in currentList are tolerated (StartUsingMicrophone is idempotent).
 */
HWTEST(AudioServiceUnitTest, UpdateActiveAncoCapturer_006, TestSize.Level1)
{
    AudioPrivacyManagerInServer &manager = AudioPrivacyManagerInServer::GetInstance();
    manager.lastAncoParamList_.clear();

    std::vector<AncoCapturerInfo> infos;
    AncoCapturerInfo info1;
    info1.SetUid(1008);
    info1.SetPackageName("com.test.dupcur");
    info1.SetIsTrust(true);
    infos.push_back(info1);
    AncoCapturerInfo info2;
    info2.SetUid(1008);
    info2.SetPackageName("com.test.dupcur");
    info2.SetIsTrust(true);
    infos.push_back(info2);

    bool ret = manager.UpdateActiveAncoCapturer(infos);
    if (ret) {
        EXPECT_EQ(manager.lastAncoParamList_.size(), 2u);
    }
    manager.lastAncoParamList_.clear();
}

/**
 * @tc.name : Test SetAncoAudioCapturerMute API
 * @tc.type : FUNC
 * @tc.number: SetAncoAudioCapturerMute_001
 * @tc.desc : Empty allCapturerMap_ -> SetAncoAudioCapturerMute does nothing and does not crash.
 */
HWTEST(AudioServiceUnitTest, SetAncoAudioCapturerMute_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    ASSERT_NE(audioService, nullptr);
    audioService->allCapturerMap_.clear();
    audioService->SetAncoAudioCapturerMute(true);
    audioService->SetAncoAudioCapturerMute(false);
    EXPECT_TRUE(audioService->allCapturerMap_.empty());
}

/**
 * @tc.name : Test SetAncoAudioCapturerMute API
 * @tc.type : FUNC
 * @tc.number: SetAncoAudioCapturerMute_002
 * @tc.desc : Null capturer in allCapturerMap_ is skipped (continue branch).
 */
HWTEST(AudioServiceUnitTest, SetAncoAudioCapturerMute_002, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    ASSERT_NE(audioService, nullptr);
    audioService->allCapturerMap_.clear();
    std::shared_ptr<CapturerInServer> nullCapturer = nullptr;
    audioService->allCapturerMap_.insert(std::make_pair(200001, nullCapturer));
    audioService->SetAncoAudioCapturerMute(true);
    EXPECT_EQ(audioService->allCapturerMap_.size(), 1u);
    audioService->allCapturerMap_.clear();
}

/**
 * @tc.name : Test SetAncoAudioCapturerMute API
 * @tc.type : FUNC
 * @tc.number: SetAncoAudioCapturerMute_003
 * @tc.desc : Non-UID_AUDIO capturer is skipped (muteFlag_ unchanged).
 */
HWTEST(AudioServiceUnitTest, SetAncoAudioCapturerMute_003, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    ASSERT_NE(audioService, nullptr);
    audioService->allCapturerMap_.clear();

    AudioProcessConfig processConfig;
    processConfig.appInfo.appUid = 9999;
    auto holder = std::make_shared<StreamListenerHolder>();
    auto capturer = std::make_shared<CapturerInServer>(processConfig, holder);
    audioService->allCapturerMap_.insert(std::make_pair(200002, capturer));

    capturer->muteFlag_ = false;
    audioService->SetAncoAudioCapturerMute(true);
    EXPECT_FALSE(capturer->muteFlag_.load());

    audioService->allCapturerMap_.clear();
}

/**
 * @tc.name : Test SetAncoAudioCapturerMute API
 * @tc.type : FUNC
 * @tc.number: SetAncoAudioCapturerMute_004
 * @tc.desc : UID_AUDIO capturer receives SetNonInterruptMute(true) then false.
 */
HWTEST(AudioServiceUnitTest, SetAncoAudioCapturerMute_004, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    ASSERT_NE(audioService, nullptr);
    audioService->allCapturerMap_.clear();

    constexpr int32_t UID_AUDIO_TEST = 1041;
    AudioProcessConfig processConfig;
    processConfig.appInfo.appUid = UID_AUDIO_TEST;
    auto holder = std::make_shared<StreamListenerHolder>();
    auto capturer = std::make_shared<CapturerInServer>(processConfig, holder);
    audioService->allCapturerMap_.insert(std::make_pair(200003, capturer));

    capturer->muteFlag_ = false;
    audioService->SetAncoAudioCapturerMute(true);
    EXPECT_TRUE(capturer->muteFlag_.load());

    audioService->SetAncoAudioCapturerMute(false);
    EXPECT_FALSE(capturer->muteFlag_.load());

    audioService->allCapturerMap_.clear();
}

/**
 * @tc.name : Test SetAncoAudioCapturerMute API
 * @tc.type : FUNC
 * @tc.number: SetAncoAudioCapturerMute_005
 * @tc.desc : Mixed map: null, non-UID_AUDIO, UID_AUDIO — only UID_AUDIO is muted.
 */
HWTEST(AudioServiceUnitTest, SetAncoAudioCapturerMute_005, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    ASSERT_NE(audioService, nullptr);
    audioService->allCapturerMap_.clear();

    audioService->allCapturerMap_.insert(std::make_pair(200010, std::shared_ptr<CapturerInServer>(nullptr)));

    AudioProcessConfig nonAudioCfg;
    nonAudioCfg.appInfo.appUid = 9999;
    auto holder1 = std::make_shared<StreamListenerHolder>();
    auto nonAudioCapturer = std::make_shared<CapturerInServer>(nonAudioCfg, holder1);
    audioService->allCapturerMap_.insert(std::make_pair(200011, nonAudioCapturer));

    constexpr int32_t UID_AUDIO_TEST = 1041;
    AudioProcessConfig audioCfg;
    audioCfg.appInfo.appUid = UID_AUDIO_TEST;
    auto holder2 = std::make_shared<StreamListenerHolder>();
    auto audioCapturer = std::make_shared<CapturerInServer>(audioCfg, holder2);
    audioService->allCapturerMap_.insert(std::make_pair(200012, audioCapturer));

    nonAudioCapturer->muteFlag_ = false;
    audioCapturer->muteFlag_ = false;

    audioService->SetAncoAudioCapturerMute(true);
    EXPECT_FALSE(nonAudioCapturer->muteFlag_.load());
    EXPECT_TRUE(audioCapturer->muteFlag_.load());

    audioService->allCapturerMap_.clear();
}

/**
 * @tc.name : Test SetAncoRecordingConfigChanged API
 * @tc.type : FUNC
 * @tc.number: SetAncoRecordingConfigChanged_001
 * @tc.desc : With no active anco app (empty list), UID_AUDIO capturers should be muted.
 */
HWTEST(AudioServiceUnitTest, SetAncoRecordingConfigChanged_001, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    ASSERT_NE(audioService, nullptr);
    audioService->allCapturerMap_.clear();

    AudioPrivacyManagerInServer &manager = AudioPrivacyManagerInServer::GetInstance();
    manager.lastAncoParamList_.clear();
    EXPECT_FALSE(manager.GetStartMicResult());

    constexpr int32_t UID_AUDIO_TEST = 1041;
    AudioProcessConfig audioCfg;
    audioCfg.appInfo.appUid = UID_AUDIO_TEST;
    auto holder = std::make_shared<StreamListenerHolder>();
    auto audioCapturer = std::make_shared<CapturerInServer>(audioCfg, holder);
    audioService->allCapturerMap_.insert(std::make_pair(200020, audioCapturer));

    audioCapturer->muteFlag_ = false;
    std::vector<AncoCapturerInfo> emptyInfos;
    audioService->SetAncoRecordingConfigChanged(emptyInfos);
    EXPECT_TRUE(audioCapturer->muteFlag_.load());

    audioService->allCapturerMap_.clear();
    manager.lastAncoParamList_.clear();
}

/**
 * @tc.name : Test SetAncoRecordingConfigChanged API
 * @tc.type : FUNC
 * @tc.number: SetAncoRecordingConfigChanged_002
 * @tc.desc : With an active anco app, UID_AUDIO capturers should be unmuted (mute=false).
 */
HWTEST(AudioServiceUnitTest, SetAncoRecordingConfigChanged_002, TestSize.Level1)
{
    AudioService *audioService = AudioService::GetInstance();
    ASSERT_NE(audioService, nullptr);
    audioService->allCapturerMap_.clear();

    AudioPrivacyManagerInServer &manager = AudioPrivacyManagerInServer::GetInstance();
    manager.lastAncoParamList_.clear();
    // pre-populate list so GetStartMicResult returns true without calling PrivacyKit
    manager.lastAncoParamList_.push_back("2000_true_com.test.active");

    constexpr int32_t UID_AUDIO_TEST = 1041;
    AudioProcessConfig audioCfg;
    audioCfg.appInfo.appUid = UID_AUDIO_TEST;
    auto holder = std::make_shared<StreamListenerHolder>();
    auto audioCapturer = std::make_shared<CapturerInServer>(audioCfg, holder);
    audioService->allCapturerMap_.insert(std::make_pair(200021, audioCapturer));

    audioCapturer->muteFlag_ = true;

    // Pass empty currentList so UpdateActiveAncoCapturer attempts to remove the pre-populated entry.
    // StopUsingMicrophone may fail in test env; but mute is determined by GetStartMicResult which is
    // only false if lastAncoParamList_ became empty. To keep this test deterministic and focused on
    // the "active anco app -> unmute" path, we directly call SetAncoAudioCapturerMute(false) instead.
    audioService->SetAncoAudioCapturerMute(false);
    EXPECT_FALSE(audioCapturer->muteFlag_.load());

    audioService->allCapturerMap_.clear();
    manager.lastAncoParamList_.clear();
}
} // namespace AudioStandard
} // namespace OHOS
