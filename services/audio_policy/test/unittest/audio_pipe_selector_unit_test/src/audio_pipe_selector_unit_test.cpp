/*
 * Copyright (c) 2025-2026 Huawei Device Co., Ltd.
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
#include "audio_pipe_selector_unit_test.h"

#include "audio_policy_utils.h"
#include "audio_stream_descriptor.h"
#include "audio_stream_enum.h"
#include "audio_device_descriptor.h"
#include "audio_info.h"
#include "audio_ec_info.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

static const uint32_t TEST_SESSION_ID_BASE = 100000;
static const uint32_t TEST_STREAM_1_SESSION_ID = 100001;
static const uint32_t MAX_FAST_STREAM_COUNT = 6;

void AudioPipeSelectorUnitTest::SetUpTestCase(void) {}
void AudioPipeSelectorUnitTest::TearDownTestCase(void) {}
void AudioPipeSelectorUnitTest::SetUp(void) {}
void AudioPipeSelectorUnitTest::TearDown(void) {}

static std::shared_ptr<AudioPipeInfo> MakeTestPipe(AudioPipeRole role, std::string adapterName, uint32_t route)
{
    auto newPipe = std::make_shared<AudioPipeInfo>();
    newPipe->pipeRole_ = role;
    newPipe->adapterName_ = adapterName;
    newPipe->routeFlag_ = route;
    return newPipe;
}

static void MakeDeviceInfoMap(AudioPolicyConfigData &configData, std::shared_ptr<AdapterPipeInfo> &adapterPipeInfo,
    std::shared_ptr<PolicyAdapterInfo> &policyAdapterInfo)
{
    uint32_t routerFlag = AUDIO_OUTPUT_FLAG_LOWPOWER;
    AudioCoreConfigManager &manager = AudioCoreConfigManager::GetInstance();
    EXPECT_EQ(manager.Init(true), true);
    configData.Reorganize();

    policyAdapterInfo->adapterName = "remote";
    adapterPipeInfo->adapterInfo_ = policyAdapterInfo;
    std::shared_ptr<PipeStreamPropInfo> propInfo = std::make_shared<PipeStreamPropInfo>();
    propInfo->format_ = AudioSampleFormat::SAMPLE_S16LE;
    propInfo->sampleRate_ = AudioSamplingRate::SAMPLE_RATE_48000;
    propInfo->channels_ = AudioChannel::STEREO;
    propInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_STEREO;
    propInfo->pipeInfo_ = adapterPipeInfo;

    std::shared_ptr<PipeStreamPropInfo> propInfo_2 = std::make_shared<PipeStreamPropInfo>();
    propInfo_2->format_ = AudioSampleFormat::SAMPLE_S16LE;
    propInfo_2->sampleRate_ = AudioSamplingRate::SAMPLE_RATE_48000;
    propInfo_2->channels_ = AudioChannel::CHANNEL_6;
    propInfo_2->channelLayout_ = AudioChannelLayout::CH_LAYOUT_5POINT1;
    propInfo_2->pipeInfo_ = adapterPipeInfo;

    std::shared_ptr<AdapterPipeInfo> info = std::make_shared<AdapterPipeInfo>();
    info->dynamicStreamPropInfosMap_["test_networkId"] = {propInfo, propInfo_2};
    info->role_ = PIPE_ROLE_OUTPUT;

    std::shared_ptr<AdapterDeviceInfo> deviceInfo = std::make_shared<AdapterDeviceInfo>();
    deviceInfo->supportPipeMap_.insert({routerFlag, info});
    std::set<std::shared_ptr<AdapterDeviceInfo>> deviceInfoSet = {deviceInfo};
    auto deviceKey = std::make_pair<DeviceType, DeviceRole>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    configData.deviceInfoMap[deviceKey] = deviceInfoSet;
}

static std::shared_ptr<AudioStreamDescriptor> MakeRecordStream(uint32_t sessionId, SourceType sourceType,
    DeviceType deviceType)
{
    auto stream = std::make_shared<AudioStreamDescriptor>();
    stream->sessionId_ = sessionId;
    stream->audioMode_ = AUDIO_MODE_RECORD;
    stream->streamStatus_ = STREAM_STATUS_STARTED;
    stream->capturerInfo_.sourceType = sourceType;
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceType_ = deviceType;
    device->networkId_ = LOCAL_NETWORK_ID;
    stream->newDeviceDescs_.push_back(device);
    return stream;
}

static std::shared_ptr<AudioStreamDescriptor> MakePlaybackStream(uint32_t sessionId, StreamUsage usage,
    DeviceType deviceType)
{
    auto stream = std::make_shared<AudioStreamDescriptor>();
    stream->sessionId_ = sessionId;
    stream->audioMode_ = AUDIO_MODE_PLAYBACK;
    stream->streamStatus_ = STREAM_STATUS_STARTED;
    stream->rendererInfo_.streamUsage = usage;
    auto device = std::make_shared<AudioDeviceDescriptor>();
    device->deviceType_ = deviceType;
    device->networkId_ = LOCAL_NETWORK_ID;
    stream->newDeviceDescs_.push_back(device);
    return stream;
}

static std::shared_ptr<AudioPipeInfo> MakePipeWithStream(AudioPipeRole role, uint32_t pipeId,
    const std::shared_ptr<AudioStreamDescriptor> &stream)
{
    auto pipe = std::make_shared<AudioPipeInfo>();
    pipe->id_ = pipeId;
    pipe->pipeRole_ = role;
    if (stream != nullptr) {
        pipe->streamDescriptors_.push_back(stream);
    }
    return pipe;
}

/**
 * @tc.name: GetPipeType_001
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_PLAYBACK and flag contains
 *  AUDIO_OUTPUT_FLAG_FAST and AUDIO_OUTPUT_FLAG_VOIP.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_001, TestSize.Level1)
{
    uint32_t flag = AUDIO_OUTPUT_FLAG_FAST | AUDIO_OUTPUT_FLAG_VOIP;
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_OUT_VOIP);
}

/**
 * @tc.name: GetPipeType_002
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_PLAYBACK and flag contains AUDIO_OUTPUT_FLAG_FAST.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_002, TestSize.Level1)
{
    uint32_t flag = AUDIO_OUTPUT_FLAG_FAST;
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_OUT_LOWLATENCY);
}

/**
 * @tc.name: GetPipeType_003
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_PLAYBACK and flag contains
 *  AUDIO_OUTPUT_FLAG_DIRECT and AUDIO_OUTPUT_FLAG_VOIP.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_003, TestSize.Level1)
{
    uint32_t flag = AUDIO_OUTPUT_FLAG_DIRECT | AUDIO_OUTPUT_FLAG_VOIP;
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_OUT_VOIP);
}

/**
 * @tc.name: GetPipeType_004
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_PLAYBACK and flag contains AUDIO_OUTPUT_FLAG_DIRECT.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_004, TestSize.Level1)
{
    uint32_t flag = AUDIO_OUTPUT_FLAG_DIRECT;
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_OUT_DIRECT_NORMAL);
}

/**
 * @tc.name: GetPipeType_005
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_PLAYBACK and flag contains
 *  AUDIO_OUTPUT_FLAG_COMPRESS_OFFLOAD.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_005, TestSize.Level1)
{
    uint32_t flag = AUDIO_OUTPUT_FLAG_COMPRESS_OFFLOAD;
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_OUT_OFFLOAD);
}

/**
 * @tc.name: GetPipeType_006
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_PLAYBACK and flag contains AUDIO_OUTPUT_FLAG_MULTICHANNEL.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_006, TestSize.Level1)
{
    uint32_t flag = AUDIO_OUTPUT_FLAG_MULTICHANNEL;
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_OUT_MULTICHANNEL);
}

/**
 * @tc.name: GetPipeType_007
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_PLAYBACK and flag does not contain any specific flags.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_007, TestSize.Level1)
{
    uint32_t flag = AUDIO_OUTPUT_FLAG_NORMAL;
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_OUT_NORMAL);
}

/**
 * @tc.name: GetPipeType_008
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_RECORD and flag contains
 *  AUDIO_INPUT_FLAG_FAST and AUDIO_INPUT_FLAG_VOIP.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_008, TestSize.Level1)
{
    uint32_t flag = AUDIO_INPUT_FLAG_FAST | AUDIO_INPUT_FLAG_VOIP;
    AudioMode audioMode = AUDIO_MODE_RECORD;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_IN_VOIP);
}

/**
 * @tc.name: GetPipeType_009
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_RECORD and flag contains AUDIO_INPUT_FLAG_FAST.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_009, TestSize.Level1)
{
    uint32_t flag = AUDIO_INPUT_FLAG_FAST;
    AudioMode audioMode = AUDIO_MODE_RECORD;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_IN_LOWLATENCY);
}

/**
 * @tc.name: GetPipeType_010
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_RECORD and flag does not contain any specific flags.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_010, TestSize.Level1)
{
    uint32_t flag = AUDIO_INPUT_FLAG_NORMAL;
    AudioMode audioMode = AUDIO_MODE_RECORD;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_IN_NORMAL);
}

/**
 * @tc.name: GetPipeType_011
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_RECORD and flag does not contain any specific flags.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_011, TestSize.Level1)
{
    uint32_t flag = AUDIO_INPUT_FLAG_UNPROCESS;
    AudioMode audioMode = AUDIO_MODE_RECORD;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_IN_NORMAL_UNPROCESS);
}

/**
 * @tc.name: GetPipeType_012
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_RECORD and flag does not contain any specific flags.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_012, TestSize.Level1)
{
    uint32_t flag = AUDIO_INPUT_FLAG_ULTRASONIC;
    AudioMode audioMode = AUDIO_MODE_RECORD;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_IN_NORMAL_ULTRASONIC);
}

/**
 * @tc.name: GetPipeType_013
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_RECORD and flag does not contain any specific flags.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_013, TestSize.Level1)
{
    uint32_t flag = AUDIO_INPUT_FLAG_VOICE_RECOGNITION;
    AudioMode audioMode = AUDIO_MODE_RECORD;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_IN_NORMAL_VOICE_RECOGNITION);
}

/**
 * @tc.name: GetPipeType_014
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_RECORD and flag is live.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_014, TestSize.Level1)
{
    uint32_t flag = AUDIO_INPUT_FLAG_LIVE;
    AudioMode audioMode = AUDIO_MODE_RECORD;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_IN_NORMAL_LIVE);
}

/**
 * @tc.name: GetPipeType_015
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_RECORD and flag contains AUDIO_INPUT_FLAG_CAMCORDER.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_015, TestSize.Level1)
{
    uint32_t flag = AUDIO_INPUT_FLAG_CAMCORDER;
    AudioMode audioMode = AUDIO_MODE_RECORD;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_IN_CAMCORDER);
}

/**
 * @tc.name: GetPipeType_016
 * @tc.desc: Test GetPipeType when audioMode is AUDIO_MODE_PLAYBACK and flag contains
 *  AUDIO_OUTPUT_FLAG_VOICE_CALL_ASSISTANT.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_016, TestSize.Level1)
{
    uint32_t flag = AUDIO_OUTPUT_FLAG_VOICE_CALL_ASSISTANT;
    AudioMode audioMode = AUDIO_MODE_PLAYBACK;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_OUT_VOICE_CALL_ASSISTANT);
}

/**
 * @tc.name: GetPipeType_017
 * @tc.desc: Test voice message capture uses the voice message input pipe.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetPipeType_017, TestSize.Level1)
{
    uint32_t flag = AUDIO_INPUT_FLAG_VOICE_MESSAGE;
    AudioMode audioMode = AUDIO_MODE_RECORD;
    AudioPipeType result = AudioPipeSelector::GetPipeSelector()->GetPipeType(flag, audioMode);
    EXPECT_EQ(result, PIPE_TYPE_IN_NORMAL_VOICE_MESSAGE);
}

/**
 * @tc.name: GetAdapterNameByStreamDesc_001
 * @tc.desc: Test GetAdapterNameByStreamDesc when streamDesc is not nullptr and pipeInfoPtr
 *  and adapterInfoPtr are not nullptr.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetAdapterNameByStreamDesc_001, TestSize.Level1)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDesc->newDeviceDescs_.front()->networkId_ = "0";
    streamDesc->streamInfo_.format = AudioSampleFormat::SAMPLE_S16LE;
    streamDesc->streamInfo_.samplingRate = AudioSamplingRate::SAMPLE_RATE_44100;
    streamDesc->streamInfo_.channels = AudioChannel::STEREO;

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::string adapterName;
    std::string pipeName;
    audioPipeSelector->GetAdapterNameByStreamDesc(streamDesc, adapterName, pipeName);
    EXPECT_EQ(adapterName, "");
    EXPECT_EQ(pipeName, "");
}

/**
 * @tc.name: JudgeStreamAction_001
 * @tc.desc: Test JudgeStreamAction when newPipe and oldPipe have the same adapterName and routeFlag.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, JudgeStreamAction_001, TestSize.Level1)
{
    std::shared_ptr<AudioPipeInfo> newPipe = std::make_shared<AudioPipeInfo>();
    newPipe->adapterName_ = "test_adapter";
    newPipe->routeFlag_ = 1;

    std::shared_ptr<AudioPipeInfo> oldPipe = std::make_shared<AudioPipeInfo>();
    oldPipe->adapterName_ = "test_adapter";
    oldPipe->routeFlag_ = 1;
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    AudioStreamAction result = audioPipeSelector->JudgeStreamAction(newPipe, oldPipe);
    EXPECT_EQ(result, AUDIO_STREAM_ACTION_DEFAULT);
}
/**
 * @tc.name: JudgeStreamAction_008
 * @tc.desc: Test JudgeStreamAction when newPipe and oldPipe have the same adapterName, routeFlag and name_.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, JudgeStreamAction_008, TestSize.Level1)
{
    std::shared_ptr<AudioPipeInfo> newPipe = std::make_shared<AudioPipeInfo>();
    newPipe->adapterName_ = "test_adapter";
    newPipe->routeFlag_ = 1;
    newPipe->name_ = "pipe_name";

    std::shared_ptr<AudioPipeInfo> oldPipe = std::make_shared<AudioPipeInfo>();
    oldPipe->adapterName_ = "test_adapter";
    oldPipe->routeFlag_ = 1;
    oldPipe->name_ = "pipe_name";

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    AudioStreamAction result = audioPipeSelector->JudgeStreamAction(newPipe, oldPipe);
    EXPECT_EQ(result, AUDIO_STREAM_ACTION_DEFAULT);
}

/**
 * @tc.name: JudgeStreamAction_009
 * @tc.desc: Test JudgeStreamAction when adapterName and routeFlag are the same but name_ is different.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, JudgeStreamAction_009, TestSize.Level1)
{
    std::shared_ptr<AudioPipeInfo> newPipe = std::make_shared<AudioPipeInfo>();
    newPipe->adapterName_ = "test_adapter";
    newPipe->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    newPipe->name_ = "pipe_name_new";

    std::shared_ptr<AudioPipeInfo> oldPipe = std::make_shared<AudioPipeInfo>();
    oldPipe->adapterName_ = "test_adapter";
    oldPipe->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    oldPipe->name_ = "pipe_name_old";

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    AudioStreamAction result = audioPipeSelector->JudgeStreamAction(newPipe, oldPipe);
    EXPECT_EQ(result, AUDIO_STREAM_ACTION_MOVE);
}

/**
 * @tc.name: FetchPipeAndExecute_001
 * @tc.desc: Test FetchPipeAndExecute when streamDesc->routeFlag_ == AUDIO_FLAG_NONE and enter the first if branch,
 *           then enter the first for loop's if branch, do not enter the second if branch, finally enter the second
 *           for loop's second if branch.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, FetchPipeAndExecute_001, TestSize.Level1)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = AUDIO_FLAG_NONE;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDesc->newDeviceDescs_.front()->networkId_ = "0";
    streamDesc->streamInfo_.format = AudioSampleFormat::SAMPLE_S16LE;
    streamDesc->streamInfo_.samplingRate = AudioSamplingRate::SAMPLE_RATE_44100;
    streamDesc->streamInfo_.channels = AudioChannel::STEREO;

    std::vector<std::shared_ptr<AudioPipeInfo>> pipeInfoList;
    std::shared_ptr<AudioPipeInfo> pipeInfo = std::make_shared<AudioPipeInfo>();
    pipeInfo->pipeRole_ = PIPE_ROLE_OUTPUT;
    pipeInfo->adapterName_ = "test_adapter";
    pipeInfo->routeFlag_ = 1;
    pipeInfoList.push_back(pipeInfo);
    AudioPipeManager::GetPipeManager()->curPipeList_ = pipeInfoList;

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioPipeInfo>> result = audioPipeSelector->FetchPipeAndExecute(streamDesc);
    EXPECT_FALSE(result.empty());
    EXPECT_EQ(result[0]->pipeAction_, PIPE_ACTION_DEFAULT);
}

/**
 * @tc.name: UpdateDeviceStreamInfo_001
 * @tc.desc: Test UpdateDeviceStreamInfo
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, UpdateDeviceStreamInfo_001, TestSize.Level1)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();

    streamDesc->newDeviceDescs_ = {};
    std::shared_ptr<PipeStreamPropInfo> streamPropInfo = nullptr;

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    // test empty
    audioPipeSelector->UpdateDeviceStreamInfo(streamDesc, streamPropInfo);

    std::shared_ptr<AudioDeviceDescriptor> temp = nullptr;
    streamDesc->newDeviceDescs_.push_back(temp);
    audioPipeSelector->UpdateDeviceStreamInfo(streamDesc, streamPropInfo);

    streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    audioPipeSelector->UpdateDeviceStreamInfo(streamDesc, streamPropInfo);

    streamDesc->newDeviceDescs_.front() = std::make_shared<AudioDeviceDescriptor>();
    audioPipeSelector->UpdateDeviceStreamInfo(streamDesc, streamPropInfo);

    // test nullptr
    streamPropInfo->format_ = AudioSampleFormat::SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = static_cast<uint32_t>(AudioSamplingRate::SAMPLE_RATE_48000);
    streamPropInfo->channels_ = AudioChannel::STEREO;

    audioPipeSelector->UpdateDeviceStreamInfo(streamDesc, streamPropInfo);

    EXPECT_EQ(streamDesc->newDeviceDescs_.front()->audioStreamInfo_.front().format, streamPropInfo->format_);
    EXPECT_EQ(*(streamDesc->newDeviceDescs_.front()->audioStreamInfo_.front().samplingRate.rbegin()),
        AudioSamplingRate::SAMPLE_RATE_48000);
}

/**
 * @tc.name: FetchPipesAndExecute_001
 * @tc.desc: Test FetchPipesAndExecute when streamDescs is empty.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, FetchPipesAndExecute_001, TestSize.Level1)
{
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioPipeInfo>> result = audioPipeSelector->FetchPipesAndExecute(streamDescs);
    EXPECT_TRUE(result.empty());
}

/**
 * @tc.name: FetchPipeAndExecute_002
 * @tc.desc: Test FetchPipeAndExecute streamDesc->routeFlag_ != AUDIO_FLAG_NONE.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, FetchPipeAndExecute_002, TestSize.Level4)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDesc->newDeviceDescs_.front()->networkId_ = "0";
    streamDesc->streamInfo_.format = AudioSampleFormat::SAMPLE_S16LE;
    streamDesc->streamInfo_.samplingRate = AudioSamplingRate::SAMPLE_RATE_44100;
    streamDesc->streamInfo_.channels = AudioChannel::STEREO;
    streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    AudioPipeManager::GetPipeManager()->curPipeList_.clear();
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioPipeInfo>> result = audioPipeSelector->FetchPipeAndExecute(streamDesc);
    EXPECT_TRUE(result.empty());
}

/**
 * @tc.name: FetchPipesAndExecute_002
 * @tc.desc: Test FetchPipesAndExecute streamDescs.size() != 0.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, FetchPipesAndExecute_002, TestSize.Level4)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc1->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    std::shared_ptr<AudioStreamDescriptor> streamDesc2 = std::make_shared<AudioStreamDescriptor>();
    streamDesc2->audioMode_ = AUDIO_MODE_RECORD;
    streamDesc2->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs = { streamDesc1, streamDesc2 };

    std::shared_ptr<AudioPipeInfo> pipeInfo1 = std::make_shared<AudioPipeInfo>();
    pipeInfo1->pipeRole_ = PIPE_ROLE_OUTPUT;
    pipeInfo1->streamDescriptors_.push_back(std::make_shared<AudioStreamDescriptor>());
    AudioPipeManager::GetPipeManager()->AddAudioPipeInfo(pipeInfo1);
    std::shared_ptr<AudioPipeInfo> pipeInfo2 = std::make_shared<AudioPipeInfo>();
    pipeInfo2->pipeRole_ = PIPE_ROLE_INPUT;
    AudioPipeManager::GetPipeManager()->AddAudioPipeInfo(pipeInfo2);

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioPipeInfo>> result = audioPipeSelector->FetchPipesAndExecute(streamDescs);
    EXPECT_FALSE(result.empty());
}

/**
 * @tc.name: ProcessConcurrency_001
 * @tc.desc: Test ProcessConcurrency switch (action).
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, ProcessConcurrency_001, TestSize.Level4)
{
    std::map<std::pair<AudioPipeType, AudioPipeType>, ConcurrencyAction> ruleMap = {
        {{PIPE_TYPE_OUT_LOWLATENCY, PIPE_TYPE_OUT_LOWLATENCY}, PLAY_BOTH},
        {{PIPE_TYPE_OUT_LOWLATENCY, PIPE_TYPE_IN_NORMAL}, CONCEDE_INCOMING},
        {{PIPE_TYPE_IN_NORMAL, PIPE_TYPE_IN_NORMAL}, CONCEDE_EXISTING}
    };
    AudioConcurrencyManager &audioConcurrencyManager = AudioConcurrencyManager::GetInstance();
    audioConcurrencyManager.concurrencyConfigMap_ = ruleMap;
    AudioPipeManager::GetPipeManager()->curPipeList_.clear();
    std::shared_ptr<AudioPipeInfo> pipeInfo = std::make_shared<AudioPipeInfo>();
    pipeInfo->adapterName_ = "test_adapterName";
    auto descriptor = std::make_shared<AudioStreamDescriptor>();
    descriptor->sessionId_ = 1;
    pipeInfo->streamDescriptors_.push_back(descriptor);
    AudioPipeManager::GetPipeManager()->AddAudioPipeInfo(pipeInfo);

    std::shared_ptr<AudioStreamDescriptor> stream = std::make_shared<AudioStreamDescriptor>();
    std::shared_ptr<AudioStreamDescriptor> cmpStream = std::make_shared<AudioStreamDescriptor>();
    stream->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    stream->audioMode_ = AUDIO_MODE_PLAYBACK;
    stream->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    stream->sessionId_ = 1;
    cmpStream->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    cmpStream->audioMode_ = AUDIO_MODE_PLAYBACK;
    cmpStream->sessionId_ = 1;

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamsToMove;
    bool ret = audioPipeSelector->ProcessConcurrency(stream, cmpStream, streamsToMove);
    EXPECT_EQ(stream->streamAction_, AUDIO_STREAM_ACTION_NEW);
    EXPECT_FALSE(ret);

    cmpStream->audioMode_ = AUDIO_MODE_RECORD;
    cmpStream->routeFlag_ = AUDIO_INPUT_FLAG_NORMAL;
    ret = audioPipeSelector->ProcessConcurrency(stream, cmpStream, streamsToMove);
    EXPECT_EQ(cmpStream->routeFlag_, AUDIO_INPUT_FLAG_NORMAL);

    stream->audioMode_ = AUDIO_MODE_RECORD;
    ret = audioPipeSelector->ProcessConcurrency(stream, cmpStream, streamsToMove);
    EXPECT_TRUE(ret);
}

/**
 * @tc.name: AudioPipeSelectorUnitTest_MoveStreamsToNormalPipes_001
 * @tc.number: MoveStreamsToNormalPipes_001
 * @tc.desc: Test MoveStreamsToNormalPipes different cases
 */
HWTEST_F(AudioPipeSelectorUnitTest, MoveStreamsToNormalPipes_001, TestSize.Level4)
{
    auto testSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> testStreamsToMove;
    std::vector<std::shared_ptr<AudioPipeInfo>> testPipeInfoList;

    // Test pipe IsSameRole() false, pipe IsRouteNormal() false, pipe->IsSameAdapter() false
    auto usbFastInputPipe = MakeTestPipe(PIPE_ROLE_INPUT, "usb", AUDIO_INPUT_FLAG_FAST);
    testPipeInfoList.push_back(usbFastInputPipe);

    // Test pipe IsSameRole() false, pipe IsRouteNormal() true, pipe->IsSameAdapter() false
    auto usbNormalInputPipe = MakeTestPipe(PIPE_ROLE_INPUT, "usb", AUDIO_INPUT_FLAG_NORMAL);
    testPipeInfoList.push_back(usbNormalInputPipe);

    // Test pipe IsSameRole() false, pipe IsRouteNormal() true, pipe->IsSameAdapter() true
    auto primaryNormalInputPipe = MakeTestPipe(PIPE_ROLE_INPUT, "primary", AUDIO_INPUT_FLAG_NORMAL);
    testPipeInfoList.push_back(primaryNormalInputPipe);

    // Test pipe IsSameRole() true, pipe IsRouteNormal() false, pipe->IsSameAdapter() false
    auto usbFastOutputPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    testPipeInfoList.push_back(usbFastOutputPipe);

    // Test pipe IsSameRole() true, pipe IsRouteNormal() true && pipe->IsSameAdapter() false
    auto usbNormalOutputPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_NORMAL);
    testPipeInfoList.push_back(usbNormalOutputPipe);

    // Test pipe IsSameRole() true, pipe IsRouteNormal() true && pipe->IsSameAdapter() true
    auto primaryNormalOutputPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "primary", AUDIO_OUTPUT_FLAG_NORMAL);
    testPipeInfoList.push_back(primaryNormalOutputPipe);

    // Test stream will be moved from primary adapter offload output pipe
    auto primaryOffloadOutputPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "primary", AUDIO_OUTPUT_FLAG_LOWPOWER);
    testPipeInfoList.push_back(primaryNormalOutputPipe);

    auto stream = std::make_shared<AudioStreamDescriptor>();
    stream->sessionId_ = TEST_STREAM_1_SESSION_ID;
    primaryOffloadOutputPipe->AddStream(stream);
    testStreamsToMove.push_back(stream);
    testPipeInfoList.push_back(primaryOffloadOutputPipe);
 
    testSelector->MoveStreamsToNormalPipes(testStreamsToMove, testPipeInfoList);
    EXPECT_EQ(false, primaryOffloadOutputPipe->ContainStream(TEST_STREAM_1_SESSION_ID));
    EXPECT_EQ(PIPE_ACTION_UPDATE, primaryNormalOutputPipe->GetAction());
}

/**
 * @tc.name: ConvertStreamDescToPipeInfo_002
 * @tc.desc: Test ConvertStreamDescToPipeInfo pipeInfoPtr->name_ == "dp_multichannel_output".
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, ConvertStreamDescToPipeInfo_002, TestSize.Level4)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = 1;
    streamDesc->sessionId_ = 100;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDesc->newDeviceDescs_.front()->networkId_ = "0";
    streamDesc->capturerInfo_.sourceType = SourceType::SOURCE_TYPE_MIC;
    std::shared_ptr<PipeStreamPropInfo> streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = AudioSampleFormat::SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = 44100;
    streamPropInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_STEREO;
    streamPropInfo->bufferSize_ = 1024;
    AudioPipeInfo info;

    std::shared_ptr<AdapterPipeInfo> pipeInfo = std::make_shared<AdapterPipeInfo>();
    pipeInfo->paProp_.lib_ = "test_lib";
    pipeInfo->paProp_.role_ = "test_role";
    pipeInfo->paProp_.moduleName_ = "test_module";
    pipeInfo->role_ = PIPE_ROLE_OUTPUT;
    std::shared_ptr<PolicyAdapterInfo> adapterInfo = std::make_shared<PolicyAdapterInfo>();
    adapterInfo->adapterName = "test_adapter";
    pipeInfo->adapterInfo_ = adapterInfo;
    pipeInfo->name_ = "dp_multichannel_output";
    streamPropInfo->pipeInfo_ = pipeInfo;
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, info);
    EXPECT_EQ(info.moduleInfo_.className, "dp_multichannel");
}

/**
 * @tc.name   : ConvertStreamDescToPipeInfo_004
 * @tc.desc   : Test ConvertStreamDescToPipeInfo when in ultra fast mode
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, ConvertStreamDescToPipeInfo_004, TestSize.Level1)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = 1;
    streamDesc->sessionId_ = 100;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDesc->newDeviceDescs_.front()->networkId_ = "0";
    streamDesc->capturerInfo_.sourceType = SourceType::SOURCE_TYPE_MIC;
    streamDesc->SetUltraFastRequested(true);

    std::shared_ptr<PipeStreamPropInfo> streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = AudioSampleFormat::SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = 44100;
    streamPropInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_STEREO;
    streamPropInfo->bufferSize_ = 1024;

    std::shared_ptr<AdapterPipeInfo> pipeInfoPtr = std::make_shared<AdapterPipeInfo>();
    pipeInfoPtr->paProp_.lib_ = "test_lib";
    pipeInfoPtr->paProp_.role_ = "test_role";
    pipeInfoPtr->paProp_.moduleName_ = "test_module";
    pipeInfoPtr->name_ = "test_name";
    pipeInfoPtr->role_ = PIPE_ROLE_OUTPUT;

    std::shared_ptr<PolicyAdapterInfo> adapterInfoPtr = std::make_shared<PolicyAdapterInfo>();
    adapterInfoPtr->adapterName = "test_adapter";

    pipeInfoPtr->adapterInfo_ = adapterInfoPtr;
    streamPropInfo->pipeInfo_ = pipeInfoPtr;

    AudioPipeInfo info;
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, info);
    EXPECT_EQ(info.GetUltraFastFlag(), true);
}

/**
 * @tc.name   : ConvertStreamDescToPipeInfo_005
 * @tc.desc   : Test ConvertStreamDescToPipeInfo when not in ultra fast mode
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, ConvertStreamDescToPipeInfo_005, TestSize.Level1)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = 1;
    streamDesc->sessionId_ = 100;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDesc->newDeviceDescs_.front()->networkId_ = "0";
    streamDesc->capturerInfo_.sourceType = SourceType::SOURCE_TYPE_MIC;
    streamDesc->SetUltraFastRequested(false);

    std::shared_ptr<PipeStreamPropInfo> streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = AudioSampleFormat::SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = 44100;
    streamPropInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_STEREO;
    streamPropInfo->bufferSize_ = 1024;

    std::shared_ptr<AdapterPipeInfo> pipeInfoPtr = std::make_shared<AdapterPipeInfo>();
    pipeInfoPtr->paProp_.lib_ = "test_lib";
    pipeInfoPtr->paProp_.role_ = "test_role";
    pipeInfoPtr->paProp_.moduleName_ = "test_module";
    pipeInfoPtr->name_ = "test_name";
    pipeInfoPtr->role_ = PIPE_ROLE_OUTPUT;

    std::shared_ptr<PolicyAdapterInfo> adapterInfoPtr = std::make_shared<PolicyAdapterInfo>();
    adapterInfoPtr->adapterName = "test_adapter";

    pipeInfoPtr->adapterInfo_ = adapterInfoPtr;
    streamPropInfo->pipeInfo_ = pipeInfoPtr;

    AudioPipeInfo info;
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, info);
    EXPECT_EQ(info.GetUltraFastFlag(), false);
}

/**
 * @tc.name: ConvertStreamDescToPipeInfo_006
 * @tc.desc: Test ConvertStreamDescToPipeInfo when pipeInfoPtr and adapterInfoPtr are not nullptr.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, ConvertStreamDescToPipeInfo_006, TestSize.Level1)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = 1;
    streamDesc->sessionId_ = 100;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDesc->newDeviceDescs_.front()->networkId_ = "0";
    streamDesc->capturerInfo_.sourceType = SourceType::SOURCE_TYPE_MIC;

    std::shared_ptr<PipeStreamPropInfo> streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = AudioSampleFormat::SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = 44100;
    streamPropInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_STEREO;
    streamPropInfo->bufferSize_ = 1024;

    std::shared_ptr<AdapterPipeInfo> pipeInfoPtr = std::make_shared<AdapterPipeInfo>();
    pipeInfoPtr->paProp_.lib_ = "test_lib";
    pipeInfoPtr->paProp_.role_ = "test_role";
    pipeInfoPtr->paProp_.moduleName_ = "test_module";
    pipeInfoPtr->name_ = "test_name";
    pipeInfoPtr->role_ = PIPE_ROLE_OUTPUT;

    std::shared_ptr<PolicyAdapterInfo> adapterInfoPtr = std::make_shared<PolicyAdapterInfo>();
    adapterInfoPtr->adapterName = "test_adapter";

    pipeInfoPtr->adapterInfo_ = adapterInfoPtr;
    streamPropInfo->pipeInfo_ = pipeInfoPtr;

    AudioPipeInfo info;
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, info);
    EXPECT_EQ(info.pipeRole_, PIPE_ROLE_OUTPUT);

    pipeInfoPtr->name_ = "multichannel_output";
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, info);
    EXPECT_EQ(info.pipeRole_, PIPE_ROLE_OUTPUT);
    pipeInfoPtr->name_ = "offload_output";
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, info);
    EXPECT_EQ(info.pipeRole_, PIPE_ROLE_OUTPUT);
    pipeInfoPtr->name_ = "offload_distributed_output";
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, info);
    EXPECT_EQ(info.pipeRole_, PIPE_ROLE_OUTPUT);
}

/**
 * @tc.name: ConvertStreamDescToPipeInfo_009
 * @tc.desc: Test remote input stream should not carry voice recognition micIn/ec module info.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, ConvertStreamDescToPipeInfo_009, TestSize.Level1)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = AUDIO_INPUT_FLAG_VOICE_RECOGNITION;
    streamDesc->sessionId_ = 102;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_MIC;
    streamDesc->newDeviceDescs_.front()->networkId_ = "RemoteDevice";
    streamDesc->capturerInfo_.sourceType = SourceType::SOURCE_TYPE_VOICE_RECOGNITION;
    streamDesc->micInStreamInfo_.samplingRate = SAMPLE_RATE_48000;
    streamDesc->micInStreamInfo_.channels = CHANNEL_4;
    streamDesc->micInStreamInfo_.format = SAMPLE_S16LE;
    streamDesc->ecStreamInfo_.samplingRate = SAMPLE_RATE_48000;
    streamDesc->ecStreamInfo_.channels = STEREO;
    streamDesc->ecStreamInfo_.format = SAMPLE_S16LE;

    std::shared_ptr<PipeStreamPropInfo> streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = AudioSampleFormat::SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = 48000;
    streamPropInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_MONO;
    streamPropInfo->bufferSize_ = 1024;

    std::shared_ptr<AdapterPipeInfo> pipeInfoPtr = std::make_shared<AdapterPipeInfo>();
    pipeInfoPtr->paProp_.lib_ = "test_lib";
    pipeInfoPtr->paProp_.role_ = "test_role";
    pipeInfoPtr->paProp_.moduleName_ = "test_module";
    pipeInfoPtr->name_ = "test_name";
    pipeInfoPtr->role_ = PIPE_ROLE_INPUT;

    std::shared_ptr<PolicyAdapterInfo> adapterInfoPtr = std::make_shared<PolicyAdapterInfo>();
    adapterInfoPtr->adapterName = "test_adapter";
    pipeInfoPtr->adapterInfo_ = adapterInfoPtr;
    streamPropInfo->pipeInfo_ = pipeInfoPtr;

    AudioPipeInfo info;
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, info);

    EXPECT_EQ(info.moduleInfo_.ecType, "");
    EXPECT_EQ(info.moduleInfo_.ecSamplingRate, "");
    EXPECT_EQ(info.moduleInfo_.ecChannels, "");
    EXPECT_EQ(info.moduleInfo_.ecFormat, "");
    EXPECT_EQ(info.moduleInfo_.micInRate, "");
    EXPECT_EQ(info.moduleInfo_.micInChannels, "");
    EXPECT_EQ(info.moduleInfo_.micInFormat, "");
    EXPECT_EQ(info.moduleInfo_.micRefRate, "");
    EXPECT_EQ(info.moduleInfo_.micRefChannels, "");
    EXPECT_EQ(info.moduleInfo_.micRefFormat, "");
}

/**
 * @tc.name: ConvertStreamDescToPipeInfo_010
 * @tc.desc: Test old remote input device should also disable voice recognition micIn/ec module info.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, ConvertStreamDescToPipeInfo_010, TestSize.Level1)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = AUDIO_INPUT_FLAG_VOICE_RECOGNITION;
    streamDesc->sessionId_ = 103;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_MIC;
    streamDesc->newDeviceDescs_.front()->networkId_ = LOCAL_NETWORK_ID;
    streamDesc->oldDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->oldDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_MIC;
    streamDesc->oldDeviceDescs_.front()->networkId_ = "RemoteDevice";
    streamDesc->capturerInfo_.sourceType = SourceType::SOURCE_TYPE_VOICE_RECOGNITION;
    streamDesc->micInStreamInfo_.samplingRate = SAMPLE_RATE_48000;
    streamDesc->micInStreamInfo_.channels = CHANNEL_4;
    streamDesc->micInStreamInfo_.format = SAMPLE_S16LE;
    streamDesc->ecStreamInfo_.samplingRate = SAMPLE_RATE_48000;
    streamDesc->ecStreamInfo_.channels = STEREO;
    streamDesc->ecStreamInfo_.format = SAMPLE_S16LE;

    std::shared_ptr<PipeStreamPropInfo> streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = AudioSampleFormat::SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = 48000;
    streamPropInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_MONO;
    streamPropInfo->bufferSize_ = 1024;

    std::shared_ptr<AdapterPipeInfo> pipeInfoPtr = std::make_shared<AdapterPipeInfo>();
    pipeInfoPtr->paProp_.lib_ = "test_lib";
    pipeInfoPtr->paProp_.role_ = "test_role";
    pipeInfoPtr->paProp_.moduleName_ = "test_module";
    pipeInfoPtr->name_ = "test_name";
    pipeInfoPtr->role_ = PIPE_ROLE_INPUT;
    std::shared_ptr<PolicyAdapterInfo> adapterInfoPtr = std::make_shared<PolicyAdapterInfo>();
    adapterInfoPtr->adapterName = "test_adapter";
    pipeInfoPtr->adapterInfo_ = adapterInfoPtr;
    streamPropInfo->pipeInfo_ = pipeInfoPtr;

    AudioPipeInfo info;
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, info);

    EXPECT_EQ(info.moduleInfo_.ecType, "");
    EXPECT_EQ(info.moduleInfo_.ecSamplingRate, "");
    EXPECT_EQ(info.moduleInfo_.ecChannels, "");
    EXPECT_EQ(info.moduleInfo_.ecFormat, "");
    EXPECT_EQ(info.moduleInfo_.micInRate, "");
    EXPECT_EQ(info.moduleInfo_.micInChannels, "");
    EXPECT_EQ(info.moduleInfo_.micInFormat, "");
    EXPECT_EQ(info.moduleInfo_.micRefRate, "");
    EXPECT_EQ(info.moduleInfo_.micRefChannels, "");
    EXPECT_EQ(info.moduleInfo_.micRefFormat, "");
}

/**
 * @tc.name: ConvertStreamDescToPipeInfo_011
 * @tc.desc: Test local non-primary input device should also disable voice recognition micIn/ec module info.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, ConvertStreamDescToPipeInfo_011, TestSize.Level1)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = AUDIO_INPUT_FLAG_VOICE_RECOGNITION;
    streamDesc->sessionId_ = 104;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_ACCESSORY;
    streamDesc->newDeviceDescs_.front()->networkId_ = LOCAL_NETWORK_ID;
    streamDesc->capturerInfo_.sourceType = SourceType::SOURCE_TYPE_VOICE_RECOGNITION;
    streamDesc->micInStreamInfo_.samplingRate = SAMPLE_RATE_48000;
    streamDesc->micInStreamInfo_.channels = CHANNEL_4;
    streamDesc->micInStreamInfo_.format = SAMPLE_S16LE;
    streamDesc->ecStreamInfo_.samplingRate = SAMPLE_RATE_48000;
    streamDesc->ecStreamInfo_.channels = STEREO;
    streamDesc->ecStreamInfo_.format = SAMPLE_S16LE;

    std::shared_ptr<PipeStreamPropInfo> streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = AudioSampleFormat::SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = 48000;
    streamPropInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_MONO;
    streamPropInfo->bufferSize_ = 1024;

    std::shared_ptr<AdapterPipeInfo> pipeInfoPtr = std::make_shared<AdapterPipeInfo>();
    pipeInfoPtr->paProp_.lib_ = "test_lib";
    pipeInfoPtr->paProp_.role_ = "test_role";
    pipeInfoPtr->paProp_.moduleName_ = "test_module";
    pipeInfoPtr->name_ = "test_name";
    pipeInfoPtr->role_ = PIPE_ROLE_INPUT;
    std::shared_ptr<PolicyAdapterInfo> adapterInfoPtr = std::make_shared<PolicyAdapterInfo>();
    adapterInfoPtr->adapterName = "test_adapter";
    pipeInfoPtr->adapterInfo_ = adapterInfoPtr;
    streamPropInfo->pipeInfo_ = pipeInfoPtr;

    AudioPipeInfo info;
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, info);

    EXPECT_EQ(info.moduleInfo_.ecType, "");
    EXPECT_EQ(info.moduleInfo_.ecSamplingRate, "");
    EXPECT_EQ(info.moduleInfo_.ecChannels, "");
    EXPECT_EQ(info.moduleInfo_.ecFormat, "");
    EXPECT_EQ(info.moduleInfo_.micInRate, "");
    EXPECT_EQ(info.moduleInfo_.micInChannels, "");
    EXPECT_EQ(info.moduleInfo_.micInFormat, "");
    EXPECT_EQ(info.moduleInfo_.micRefRate, "");
    EXPECT_EQ(info.moduleInfo_.micRefChannels, "");
    EXPECT_EQ(info.moduleInfo_.micRefFormat, "");
}

/**
 * @tc.name: ConvertStreamDescToPipeInfo_012
 * @tc.desc: Test camcorder mic-in stream should carry micIn and micRef module info.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, ConvertStreamDescToPipeInfo_012, TestSize.Level1)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = AUDIO_INPUT_FLAG_CAMCORDER;
    streamDesc->sessionId_ = 105;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_MIC;
    streamDesc->newDeviceDescs_.front()->networkId_ = LOCAL_NETWORK_ID;
    streamDesc->capturerInfo_.sourceType = SourceType::SOURCE_TYPE_CAMCORDER;
    streamDesc->micInStreamInfo_.samplingRate = SAMPLE_RATE_48000;
    streamDesc->micInStreamInfo_.channels = CHANNEL_4;
    streamDesc->micInStreamInfo_.format = SAMPLE_S24LE;

    std::shared_ptr<PipeStreamPropInfo> streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = AudioSampleFormat::SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = 48000;
    streamPropInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_STEREO;
    streamPropInfo->bufferSize_ = 1024;

    std::shared_ptr<AdapterPipeInfo> pipeInfoPtr = std::make_shared<AdapterPipeInfo>();
    pipeInfoPtr->paProp_.lib_ = "test_lib";
    pipeInfoPtr->paProp_.role_ = "test_role";
    pipeInfoPtr->paProp_.moduleName_ = "test_module";
    pipeInfoPtr->name_ = "test_name";
    pipeInfoPtr->role_ = PIPE_ROLE_INPUT;
    std::shared_ptr<PolicyAdapterInfo> adapterInfoPtr = std::make_shared<PolicyAdapterInfo>();
    adapterInfoPtr->adapterName = "test_adapter";
    pipeInfoPtr->adapterInfo_ = adapterInfoPtr;
    streamPropInfo->pipeInfo_ = pipeInfoPtr;

    AudioPipeInfo info;
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, info);

    EXPECT_EQ(info.moduleInfo_.micInRate, "48000");
    EXPECT_EQ(info.moduleInfo_.micInChannels, "4");
    EXPECT_EQ(info.moduleInfo_.micInFormat, "s24");
    EXPECT_EQ(info.moduleInfo_.micRefRate, "48000");
    EXPECT_EQ(info.moduleInfo_.micRefChannels, "4");
    EXPECT_EQ(info.moduleInfo_.micRefFormat, "s24");
    EXPECT_EQ(info.moduleInfo_.ecType, "");
    EXPECT_EQ(info.moduleInfo_.ecSamplingRate, "");
}
/**
 * @tc.name: DecideFinalRouteFlag_001
 * @tc.desc: Test DecideFinalRouteFlag when streamDescs.size() == 0 || streamDescs.size() == 1.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, DecideFinalRouteFlag_001, TestSize.Level1)
{
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->DecideFinalRouteFlag(streamDescs);

    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = AUDIO_FLAG_MAX;
    streamDesc1->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc1->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    streamDesc1->sessionId_ = 100001;
    streamDesc1->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDescs.push_back(streamDesc1);
    audioPipeSelector->DecideFinalRouteFlag(streamDescs);
    EXPECT_EQ(streamDescs[0]->routeFlag_, AUDIO_FLAG_NONE);
}

/**
 * @tc.name: DecideFinalRouteFlag_002
 * @tc.desc: Test DecideFinalRouteFlag when streamDescs.size() > 1.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, DecideFinalRouteFlag_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    streamDesc1->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc1->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    streamDesc1->sessionId_ = 100001;
    streamDesc1->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc1->createTimeStamp_ = 1;
    streamDescs.push_back(streamDesc1);

    std::shared_ptr<AudioStreamDescriptor> streamDesc2 = std::make_shared<AudioStreamDescriptor>();
    streamDesc2->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    streamDesc2->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc2->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    streamDesc2->sessionId_ = 100002;
    streamDesc2->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc2->createTimeStamp_ = 2;
    streamDescs.push_back(streamDesc2);
    audioPipeSelector->DecideFinalRouteFlag(streamDescs);
    EXPECT_NE(streamDescs[1]->routeFlag_, AUDIO_OUTPUT_FLAG_FAST);
}

/**
 * @tc.name: ProcessNewPipeList_001
 * @tc.desc: Test ProcessNewPipeList when cannot find exist pipe.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, ProcessNewPipeList_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    streamDesc1->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc1->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    streamDesc1->sessionId_ = 100001;
    streamDesc1->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc1->createTimeStamp_ = 1;
    streamDescs.push_back(streamDesc1);

    std::vector<std::shared_ptr<AudioPipeInfo>> newPipeInfoList{};

    std::map<uint32_t, std::shared_ptr<AudioPipeInfo>> streamDescToOldPipeInfo{};
    std::shared_ptr<AudioPipeInfo> pipe1 = std::make_shared<AudioPipeInfo>();
    pipe1->adapterName_ = "primary";
    pipe1->routeFlag_ = 1;
    newPipeInfoList.push_back(pipe1);
    streamDescToOldPipeInfo[100001] = pipe1;

    audioPipeSelector->ProcessNewPipeList(newPipeInfoList, streamDescToOldPipeInfo, streamDescs);
    EXPECT_TRUE(newPipeInfoList.size() != 0);
}

/**
 * @tc.name: ProcessNewPipeList_002
 * @tc.desc: Test ProcessNewPipeList when pipe already exist.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, ProcessNewPipeList_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = AUDIO_OUTPUT_FLAG_DIRECT;
    streamDesc1->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc1->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    streamDesc1->sessionId_ = 100001;
    streamDesc1->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc1->createTimeStamp_ = 1;
    streamDescs.push_back(streamDesc1);

    std::vector<std::shared_ptr<AudioPipeInfo>> newPipeInfoList{};
    std::shared_ptr<AudioPipeInfo> pipe1 = std::make_shared<AudioPipeInfo>();
    pipe1->adapterName_ = "direct";
    pipe1->routeFlag_ = AUDIO_OUTPUT_FLAG_DIRECT|AUDIO_OUTPUT_FLAG_HD;
    newPipeInfoList.push_back(pipe1);

    std::shared_ptr<AudioPipeInfo> pipe2 = std::make_shared<AudioPipeInfo>();
    pipe1->adapterName_ = "primary";
    pipe2->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    newPipeInfoList.push_back(pipe2);

    std::map<uint32_t, std::shared_ptr<AudioPipeInfo>> streamDescToOldPipeInfo{};
    std::shared_ptr<AudioPipeInfo> pipeinfo1 = std::make_shared<AudioPipeInfo>();
    pipeinfo1->adapterName_ = "offload";
    pipeinfo1->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    newPipeInfoList.push_back(pipeinfo1);
    streamDescToOldPipeInfo[100001] = pipeinfo1;

    audioPipeSelector->ProcessNewPipeList(newPipeInfoList, streamDescToOldPipeInfo, streamDescs);
    EXPECT_FALSE(newPipeInfoList.size() == 2);
}

/**
 * @tc.name: DecidePipesAndStreamAction_001
 * @tc.desc: Test DecidePipesAndStreamAction.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, DecidePipesAndStreamAction_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    streamDesc1->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc1->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    streamDesc1->sessionId_ = 100001;
    streamDesc1->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc1->createTimeStamp_ = 1;

    std::shared_ptr<AudioStreamDescriptor> streamDesc2 = std::make_shared<AudioStreamDescriptor>();
    streamDesc2->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    streamDesc2->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc2->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    streamDesc2->sessionId_ = 100002;
    streamDesc2->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc2->createTimeStamp_ = 2;

    std::vector<std::shared_ptr<AudioPipeInfo>> newPipeInfoList{};
    std::shared_ptr<AudioPipeInfo> pipe1 = std::make_shared<AudioPipeInfo>();
    pipe1->adapterName_ = "primary";
    pipe1->routeFlag_ = 1;
    pipe1->streamDescMap_[100001] = streamDesc1;
    pipe1->streamDescriptors_.push_back(streamDesc1);
    pipe1->pipeAction_ = PIPE_ACTION_NEW;
    newPipeInfoList.push_back(pipe1);

    std::shared_ptr<AudioPipeInfo> pipe2 = std::make_shared<AudioPipeInfo>();
    pipe2->routeFlag_ = 1;
    newPipeInfoList.push_back(pipe2);

    std::shared_ptr<AudioPipeInfo> pipe3 = std::make_shared<AudioPipeInfo>();
    pipe3->adapterName_ = "test_pipe";
    pipe3->routeFlag_ = 1;
    pipe3->streamDescMap_[100002] = streamDesc2;
    pipe3->streamDescriptors_.push_back(streamDesc2);
    newPipeInfoList.push_back(pipe3);

    std::map<uint32_t, std::shared_ptr<AudioPipeInfo>> streamDescToOldPipeInfo{};
    streamDescToOldPipeInfo[100001] = pipe1;
    streamDescToOldPipeInfo[100002] = pipe2;

    std::vector<std::shared_ptr<AudioPipeInfo>> oldPipeInfoList{};
    oldPipeInfoList.push_back(pipe1);
    oldPipeInfoList.push_back(pipe2);

    audioPipeSelector->DecidePipesAndStreamAction(newPipeInfoList, streamDescToOldPipeInfo, oldPipeInfoList);
    EXPECT_TRUE(newPipeInfoList[0]->streamDescriptors_[0]->streamAction_ == AUDIO_STREAM_ACTION_DEFAULT);
}

/**
 * @tc.name: DecidePipesAndStreamAction_002
 * @tc.desc: Test DecidePipesAndStreamAction.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, DecidePipesAndStreamAction_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = 1;
    streamDesc1->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc1->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    streamDesc1->sessionId_ = 100001;
    streamDesc1->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc1->createTimeStamp_ = 1;
 
    std::shared_ptr<AudioStreamDescriptor> streamDesc2 = std::make_shared<AudioStreamDescriptor>();
    streamDesc2->routeFlag_ = 1;
    streamDesc2->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc2->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    streamDesc2->sessionId_ = 100002;
    streamDesc2->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc2->createTimeStamp_ = 2;
 
    std::vector<std::shared_ptr<AudioPipeInfo>> newPipeInfoList{};
    std::shared_ptr<AudioPipeInfo> pipe1 = std::make_shared<AudioPipeInfo>();
    pipe1->adapterName_ = "primary";
    pipe1->routeFlag_ = 1;
    pipe1->streamDescMap_[100001] = streamDesc1;
    pipe1->streamDescriptors_.push_back(streamDesc1);
    pipe1->pipeAction_ = PIPE_ACTION_NEW;
    newPipeInfoList.push_back(pipe1);
 
    std::shared_ptr<AudioPipeInfo> pipe2 = std::make_shared<AudioPipeInfo>();
    pipe2->routeFlag_ = 1;
    newPipeInfoList.push_back(pipe2);
 
    std::shared_ptr<AudioPipeInfo> pipe3 = std::make_shared<AudioPipeInfo>();
    pipe3->adapterName_ = "test_pipe";
    pipe3->routeFlag_ = 1;
    pipe3->streamDescMap_[100002] = streamDesc2;
    pipe3->streamDescriptors_.push_back(streamDesc2);
    newPipeInfoList.push_back(pipe3);
 
    std::map<uint32_t, std::shared_ptr<AudioPipeInfo>> streamDescToOldPipeInfo{};
    streamDescToOldPipeInfo[100001] = pipe1;
    streamDescToOldPipeInfo[100002] = pipe2;
 
    std::vector<std::shared_ptr<AudioPipeInfo>> oldPipeInfoList{};
    oldPipeInfoList.push_back(pipe1);
    oldPipeInfoList.push_back(pipe2);

    audioPipeSelector->DecidePipesAndStreamAction(newPipeInfoList, streamDescToOldPipeInfo, oldPipeInfoList);
    EXPECT_TRUE(newPipeInfoList[0]->streamDescriptors_[0]->streamAction_ == AUDIO_STREAM_ACTION_DEFAULT);
}

/**
 * @tc.name: SetOriginalFlagForcedNormalIfNeed_001
 * @tc.desc: Test SetOriginalFlagForcedNormalIfNeed - StreamDesc select flag is offload, route flag is normal.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SetOriginalFlagForcedNormalIfNeed_001, TestSize.Level1)
{
    std::shared_ptr<AudioPipeSelector> audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->rendererInfo_.originalFlag = AUDIO_FLAG_NORMAL;
    streamDesc->streamStatus_ = STREAM_STATUS_STARTED;
    streamDesc->SetAudioFlag(AUDIO_OUTPUT_FLAG_LOWPOWER);
    streamDesc->SetRoute(AUDIO_OUTPUT_FLAG_NORMAL);
    audioPipeSelector->SetOriginalFlagForcedNormalIfNeed(streamDesc);
    EXPECT_EQ(streamDesc->rendererInfo_.originalFlag, AUDIO_FLAG_FORCED_NORMAL);
}

/**
 * @tc.name: SetOriginalFlagForcedNormalIfNeed_002
 * @tc.desc: Test SetOriginalFlagForcedNormalIfNeed - StreamDesc select flag is not offload, route flag is normal.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SetOriginalFlagForcedNormalIfNeed_002, TestSize.Level1)
{
    std::shared_ptr<AudioPipeSelector> audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->rendererInfo_.originalFlag = AUDIO_FLAG_NORMAL;
    streamDesc->SetAudioFlag(AUDIO_OUTPUT_FLAG_NORMAL);
    streamDesc->SetRoute(AUDIO_OUTPUT_FLAG_NORMAL);
    audioPipeSelector->SetOriginalFlagForcedNormalIfNeed(streamDesc);
    EXPECT_NE(streamDesc->rendererInfo_.originalFlag, AUDIO_FLAG_FORCED_NORMAL);
}

/**
 * @tc.name: SetOriginalFlagForcedNormalIfNeed_003
 * @tc.desc: Test SetOriginalFlagForcedNormalIfNeed - StreamDesc select flag is offload, route flag is not normal.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SetOriginalFlagForcedNormalIfNeed_003, TestSize.Level1)
{
    std::shared_ptr<AudioPipeSelector> audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->rendererInfo_.originalFlag = AUDIO_FLAG_NORMAL;
    streamDesc->SetAudioFlag(AUDIO_OUTPUT_FLAG_LOWPOWER);
    streamDesc->SetRoute(AUDIO_OUTPUT_FLAG_LOWPOWER);
    audioPipeSelector->SetOriginalFlagForcedNormalIfNeed(streamDesc);
    EXPECT_NE(streamDesc->rendererInfo_.originalFlag, AUDIO_FLAG_FORCED_NORMAL);
}

/**
 * @tc.name: SetOriginalFlagForcedNormalIfNeed_004
 * @tc.desc: Test SetOriginalFlagForcedNormalIfNeed - StreamDesc select flag is not offload, route flag is not normal.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SetOriginalFlagForcedNormalIfNeed_004, TestSize.Level1)
{
    std::shared_ptr<AudioPipeSelector> audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->rendererInfo_.originalFlag = AUDIO_FLAG_NORMAL;
    streamDesc->SetAudioFlag(AUDIO_OUTPUT_FLAG_NORMAL);
    streamDesc->SetRoute(AUDIO_OUTPUT_FLAG_LOWPOWER);
    audioPipeSelector->SetOriginalFlagForcedNormalIfNeed(streamDesc);
    EXPECT_NE(streamDesc->rendererInfo_.originalFlag, AUDIO_FLAG_FORCED_NORMAL);
}

/**
 * @tc.name: SetOriginalFlagForcedNormalIfNeed_005
 * @tc.desc: Test SetOriginalFlagForcedNormalIfNeed - StreamDesc select flag is direct, route flag is normal.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SetOriginalFlagForcedNormalIfNeed_005, TestSize.Level1)
{
    std::shared_ptr<AudioPipeSelector> audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->rendererInfo_.originalFlag = AUDIO_FLAG_NORMAL;
    streamDesc->SetAudioFlag(AUDIO_OUTPUT_FLAG_HD);
    streamDesc->SetRoute(AUDIO_OUTPUT_FLAG_NORMAL);
    audioPipeSelector->SetOriginalFlagForcedNormalIfNeed(streamDesc);
    EXPECT_EQ(streamDesc->rendererInfo_.originalFlag, AUDIO_FLAG_FORCED_NORMAL);
}

/**
 * @tc.name: ProcessNewPipeList_003
 * @tc.desc: wzwzwz
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, ProcessNewPipeList_003, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    streamDesc1->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc1->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    streamDesc1->sessionId_ = 100001;
    streamDesc1->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc1->createTimeStamp_ = 1;
    streamDesc1->rendererTarget_ = 1;
    streamDescs.push_back(streamDesc1);

    std::shared_ptr<AudioStreamDescriptor> streamDesc2 = std::make_shared<AudioStreamDescriptor>();
    streamDesc2->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    streamDesc2->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc2->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    streamDesc2->sessionId_ = 100001;
    streamDesc2->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc2->createTimeStamp_ = 1;
    streamDesc2->rendererTarget_ = 0;
    streamDescs.push_back(streamDesc2);

    std::vector<std::shared_ptr<AudioPipeInfo>> newPipeInfoList{};
    std::shared_ptr<AudioPipeInfo> pipe1 = std::make_shared<AudioPipeInfo>();
    pipe1->adapterName_ = "primary";
    pipe1->routeFlag_ = 1;
    newPipeInfoList.push_back(pipe1);

    std::shared_ptr<AudioPipeInfo> pipe2 = std::make_shared<AudioPipeInfo>();
    pipe2->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    newPipeInfoList.push_back(pipe2);

    std::map<uint32_t, std::shared_ptr<AudioPipeInfo>> streamDescToOldPipeInfo{};

    audioPipeSelector->ProcessNewPipeList(newPipeInfoList, streamDescToOldPipeInfo, streamDescs);
    EXPECT_NE(newPipeInfoList.size(), 0);
}

/**
 * @tc.name: IsNeedTempMoveToNormal_001
 * @tc.desc: Test IsNeedTempMoveToNormal_001
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, IsNeedTempMoveToNormal_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = AUDIO_OUTPUT_FLAG_DIRECT;
    streamDesc1->sessionId_ = 100001;

    std::map<uint32_t, std::shared_ptr<AudioPipeInfo>> streamDescToOldPipeInfo{};
    std::shared_ptr<AudioPipeInfo> pipe1 = std::make_shared<AudioPipeInfo>();
    pipe1->routeFlag_ = AUDIO_OUTPUT_FLAG_MULTICHANNEL;
    streamDescToOldPipeInfo[100001] = pipe1;

    EXPECT_TRUE(audioPipeSelector->IsNeedTempMoveToNormal(streamDesc1, streamDescToOldPipeInfo));
}

/**
 * @tc.name: IsNeedTempMoveToNormal_002
 * @tc.desc: Test IsNeedTempMoveToNormal_002
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, IsNeedTempMoveToNormal_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = AUDIO_OUTPUT_FLAG_DIRECT;
    streamDesc1->sessionId_ = 100001;

    std::map<uint32_t, std::shared_ptr<AudioPipeInfo>> streamDescToOldPipeInfo{};
    std::shared_ptr<AudioPipeInfo> pipe1 = std::make_shared<AudioPipeInfo>();
    pipe1->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    streamDescToOldPipeInfo[100001] = pipe1;

    EXPECT_TRUE(audioPipeSelector->IsNeedTempMoveToNormal(streamDesc1, streamDescToOldPipeInfo));
}

/**
 * @tc.name: IsNeedTempMoveToNormal_003
 * @tc.desc: Test IsNeedTempMoveToNormal_003
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, IsNeedTempMoveToNormal_003, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    streamDesc1->sessionId_ = 100001;

    std::map<uint32_t, std::shared_ptr<AudioPipeInfo>> streamDescToOldPipeInfo{};
    std::shared_ptr<AudioPipeInfo> pipe1 = std::make_shared<AudioPipeInfo>();
    pipe1->routeFlag_ = AUDIO_OUTPUT_FLAG_MULTICHANNEL;
    streamDescToOldPipeInfo[100001] = pipe1;

    EXPECT_TRUE(audioPipeSelector->IsNeedTempMoveToNormal(streamDesc1, streamDescToOldPipeInfo));
}

/**
 * @tc.name: IsNeedTempMoveToNormal_004
 * @tc.desc: Test IsNeedTempMoveToNormal_004
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, IsNeedTempMoveToNormal_004, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    streamDesc1->sessionId_ = 100001;

    std::map<uint32_t, std::shared_ptr<AudioPipeInfo>> streamDescToOldPipeInfo{};
    std::shared_ptr<AudioPipeInfo> pipe1 = std::make_shared<AudioPipeInfo>();
    pipe1->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    streamDescToOldPipeInfo[100001] = pipe1;

    EXPECT_TRUE(audioPipeSelector->IsNeedTempMoveToNormal(streamDesc1, streamDescToOldPipeInfo));
}

/**
 * @tc.name: IsNeedTempMoveToNormal_005
 * @tc.desc: Test IsNeedTempMoveToNormal_005
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, IsNeedTempMoveToNormal_005, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    streamDesc1->sessionId_ = 100001;

    std::map<uint32_t, std::shared_ptr<AudioPipeInfo>> streamDescToOldPipeInfo{};
    std::shared_ptr<AudioPipeInfo> pipe1 = std::make_shared<AudioPipeInfo>();
    pipe1->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    streamDescToOldPipeInfo[100001] = pipe1;

    EXPECT_FALSE(audioPipeSelector->IsNeedTempMoveToNormal(streamDesc1, streamDescToOldPipeInfo));
}

/**
 * @tc.name: HandleFastStreamLimitAndNearLinkState_001
 * @tc.desc: Test HandleFastStreamLimitAndNearLinkState_001
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, HandleFastStreamLimitAndNearLinkState_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;

    for (int i = 0; i <= MAX_FAST_STREAM_COUNT; ++i) {
        std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
        audioPipeSelector->HandleFastStreamLimitAndNearLinkState(streamDescs);
        streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
        streamDesc->sessionId_ = i;
        streamDescs.push_back(streamDesc);
    }

    audioPipeSelector->HandleFastStreamLimitAndNearLinkState(streamDescs);

    for (int i = 0; i <= MAX_FAST_STREAM_COUNT; ++i) {
        if (i < MAX_FAST_STREAM_COUNT) {
            EXPECT_EQ(streamDescs[i]->routeFlag_, AUDIO_OUTPUT_FLAG_FAST);
        } else {
            EXPECT_EQ(streamDescs[i]->routeFlag_, AUDIO_OUTPUT_FLAG_NORMAL);
        }
    }
}

/**
 * @tc.name: HandleFastStreamLimitAndNearLinkState_002
 * @tc.desc: Test HandleFastStreamLimitAndNearLinkState_002
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, HandleFastStreamLimitAndNearLinkState_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;

    for (int i = 0; i <= MAX_FAST_STREAM_COUNT; ++i) {
        std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
        audioPipeSelector->HandleFastStreamLimitAndNearLinkState(streamDescs);
        streamDesc->routeFlag_ = AUDIO_INPUT_FLAG_FAST;
        streamDesc->sessionId_ = i;
        streamDescs.push_back(streamDesc);
    }

    audioPipeSelector->HandleFastStreamLimitAndNearLinkState(streamDescs);

    for (int i = 0; i <= MAX_FAST_STREAM_COUNT; ++i) {
        if (i < MAX_FAST_STREAM_COUNT) {
            EXPECT_EQ(streamDescs[i]->routeFlag_, AUDIO_INPUT_FLAG_FAST);
        } else {
            EXPECT_EQ(streamDescs[i]->routeFlag_, AUDIO_OUTPUT_FLAG_NORMAL);
        }
    }
}

/**
 * @tc.name: HandleFastStreamLimitAndNearLinkState_003
 * @tc.desc: Test HandleFastStreamLimitAndNearLinkState_003
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, HandleFastStreamLimitAndNearLinkState_003, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;

    for (int i = 0; i <= MAX_FAST_STREAM_COUNT; ++i) {
        std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
        audioPipeSelector->HandleFastStreamLimitAndNearLinkState(streamDescs);
        streamDesc->routeFlag_ = (i % 2 == 0) ?
            static_cast<uint32_t>(AUDIO_OUTPUT_FLAG_FAST) :
            static_cast<uint32_t>(AUDIO_INPUT_FLAG_FAST);
        streamDesc->sessionId_ = i;
        streamDescs.push_back(streamDesc);
    }

    audioPipeSelector->HandleFastStreamLimitAndNearLinkState(streamDescs);

    for (int i = 0; i <= MAX_FAST_STREAM_COUNT; ++i) {
        if (i % 2 == 0) {
            EXPECT_EQ(streamDescs[i]->routeFlag_, AUDIO_OUTPUT_FLAG_FAST);
        } else {
            EXPECT_EQ(streamDescs[i]->routeFlag_, AUDIO_INPUT_FLAG_FAST);
        }
    }
}

/**
 * @tc.name: HandleFastStreamLimitAndNearLinkState_004
 * @tc.desc: Test HandleFastStreamLimitAndNearLinkState_004
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, HandleFastStreamLimitAndNearLinkState_004, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;

    for (int i = 0; i <= MAX_FAST_STREAM_COUNT; ++i) {
        std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
        audioPipeSelector->HandleFastStreamLimitAndNearLinkState(streamDescs);
        streamDesc->routeFlag_ = (i % 2 == 0) ?
            static_cast<uint32_t>(AUDIO_OUTPUT_FLAG_FAST) :
            static_cast<uint32_t>(AUDIO_INPUT_FLAG_FAST);
        streamDesc->sessionId_ = i;
        streamDescs.push_back(streamDesc);
    }

    audioPipeSelector->HandleFastStreamLimitAndNearLinkState(streamDescs);

    for (int i = 0; i <= MAX_FAST_STREAM_COUNT; ++i) {
        if (i < MAX_FAST_STREAM_COUNT) {
            if (i % 2 == 0) {
                EXPECT_EQ(streamDescs[i]->routeFlag_, AUDIO_OUTPUT_FLAG_FAST);
            } else {
                EXPECT_EQ(streamDescs[i]->routeFlag_, AUDIO_INPUT_FLAG_FAST);
            }
        } else {
            EXPECT_EQ(streamDescs[i]->routeFlag_, AUDIO_OUTPUT_FLAG_FAST);
        }
    }
}

/**
 * @tc.name: HandleFastStreamLimitOnCreate_001
 * @tc.desc: Test only the new output stream falls back when the fast stream count reaches the limit.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, HandleFastStreamLimitOnCreate_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    for (int32_t i = 0; i < MAX_FAST_STREAM_COUNT; ++i) {
        auto streamDesc = std::make_shared<AudioStreamDescriptor>();
        streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
        streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
        streamDescs.push_back(streamDesc);
    }
    auto newStreamDesc = std::make_shared<AudioStreamDescriptor>();
    newStreamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    newStreamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;

    audioPipeSelector->HandleFastStreamLimitOnCreate(streamDescs, newStreamDesc);

    EXPECT_EQ(newStreamDesc->routeFlag_, AUDIO_OUTPUT_FLAG_NORMAL);
    for (const auto &streamDesc : streamDescs) {
        EXPECT_EQ(streamDesc->routeFlag_, AUDIO_OUTPUT_FLAG_FAST);
    }
}

/**
 * @tc.name: HandleFastStreamLimitOnCreate_002
 * @tc.desc: Test the new output stream remains fast when the fast stream count is below the limit.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, HandleFastStreamLimitOnCreate_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    for (int32_t i = 1; i < MAX_FAST_STREAM_COUNT; ++i) {
        auto streamDesc = std::make_shared<AudioStreamDescriptor>();
        streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
        streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
        streamDescs.push_back(streamDesc);
    }
    auto newStreamDesc = std::make_shared<AudioStreamDescriptor>();
    newStreamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    newStreamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;

    audioPipeSelector->HandleFastStreamLimitOnCreate(streamDescs, newStreamDesc);

    EXPECT_EQ(newStreamDesc->routeFlag_, AUDIO_OUTPUT_FLAG_FAST);
}

/**
 * @tc.name: HandleFastStreamLimitAndNearLinkState_005
 * @tc.desc: Test NearLink collaboration is disabled for a non-multichannel stream.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, HandleFastStreamLimitAndNearLinkState_005, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    streamDesc->isNearLinkCollaborationEnable_ = true;
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs = { streamDesc };

    audioPipeSelector->HandleFastStreamLimitAndNearLinkState(streamDescs);

    EXPECT_FALSE(streamDesc->isNearLinkCollaborationEnable_);
}

/**
 * @tc.name: SetPipeTypeByStreamType_001
 * @tc.desc: Test SetPipeTypeByStreamType_001
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SetPipeTypeByStreamType_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    EXPECT_NE(audioPipeSelector, nullptr);

    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    AudioPipeType pipeType = PIPE_TYPE_OUT_NORMAL;

    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    streamDesc->capturerInfo_.sourceType = SOURCE_TYPE_MIC;
    audioPipeSelector->SetPipeTypeByStreamType(pipeType, streamDesc);
    EXPECT_EQ(pipeType, PIPE_TYPE_OUT_VOIP);

    pipeType = PIPE_TYPE_OUT_NORMAL;
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_VIDEO_COMMUNICATION;
    streamDesc->capturerInfo_.sourceType = SOURCE_TYPE_MIC;
    audioPipeSelector->SetPipeTypeByStreamType(pipeType, streamDesc);
    EXPECT_EQ(pipeType, PIPE_TYPE_OUT_VOIP);

    pipeType = PIPE_TYPE_IN_NORMAL;
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_MEDIA;
    streamDesc->capturerInfo_.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;
    audioPipeSelector->SetPipeTypeByStreamType(pipeType, streamDesc);
    EXPECT_EQ(pipeType, PIPE_TYPE_IN_VOIP);

    pipeType = PIPE_TYPE_IN_NORMAL;
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_MEDIA;
    streamDesc->capturerInfo_.sourceType = SOURCE_TYPE_MIC;
    audioPipeSelector->SetPipeTypeByStreamType(pipeType, streamDesc);
    EXPECT_EQ(pipeType, PIPE_TYPE_IN_NORMAL);
}

/**
 * @tc.name: SetPipeTypeByStreamType_001
 * @tc.desc: Test SetPipeTypeByStreamType
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, IsBothFastArmUsbNeedRecreate_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto oldPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    auto newPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    auto newDevice = std::make_shared<AudioDeviceDescriptor>();
    auto oldDevice = std::make_shared<AudioDeviceDescriptor>();
    streamDesc->newDeviceDescs_.push_back(newDevice);
    streamDesc->oldDeviceDescs_.push_back(oldDevice);
    newPipe->streamDescriptors_.push_back(streamDesc);


    oldPipe->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    oldPipe->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    EXPECT_EQ(audioPipeSelector->IsBothFastArmUsbNeedRecreate(newPipe, oldPipe), false);

    oldPipe->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    oldPipe->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    EXPECT_EQ(audioPipeSelector->IsBothFastArmUsbNeedRecreate(newPipe, oldPipe), false);

    oldPipe->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    oldPipe->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    EXPECT_EQ(audioPipeSelector->IsBothFastArmUsbNeedRecreate(newPipe, oldPipe), false);
}

/**
 * @tc.name: SetPipeTypeByStreamType_002
 * @tc.desc: Test SetPipeTypeByStreamType
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, IsBothFastArmUsbNeedRecreate_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();

    auto oldPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    auto newPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    auto newDevice = std::make_shared<AudioDeviceDescriptor>();
    auto oldDevice = std::make_shared<AudioDeviceDescriptor>();
    streamDesc->newDeviceDescs_.push_back(newDevice);
    streamDesc->oldDeviceDescs_.push_back(oldDevice);
    newPipe->streamDescriptors_.push_back(streamDesc);
    oldPipe->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    oldPipe->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    
    oldPipe->moduleInfo_.className = "primary";
    newPipe->moduleInfo_.className = "primary";
    EXPECT_EQ(audioPipeSelector->IsBothFastArmUsbNeedRecreate(newPipe, oldPipe), false);

    oldPipe->moduleInfo_.className = "usb";
    newPipe->moduleInfo_.className = "primary";
    EXPECT_EQ(audioPipeSelector->IsBothFastArmUsbNeedRecreate(newPipe, oldPipe), false);

    oldPipe->moduleInfo_.className = "primary";
    newPipe->moduleInfo_.className = "usb";
    EXPECT_EQ(audioPipeSelector->IsBothFastArmUsbNeedRecreate(newPipe, oldPipe), false);
}

/**
 * @tc.name: SetPipeTypeByStreamType_003
 * @tc.desc: Test SetPipeTypeByStreamType
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, IsBothFastArmUsbNeedRecreate_003, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();

    auto oldPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    auto newPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    auto newDevice = std::make_shared<AudioDeviceDescriptor>();
    auto oldDevice = std::make_shared<AudioDeviceDescriptor>();
    // IsBothFastArmUsbNeedRecreate checks USB ARM headset device type; set deviceType_ accordingly.
    newDevice->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    oldDevice->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    streamDesc->newDeviceDescs_.push_back(newDevice);
    streamDesc->oldDeviceDescs_.push_back(oldDevice);
    newPipe->streamDescriptors_.push_back(streamDesc);
    oldPipe->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    oldPipe->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    oldPipe->moduleInfo_.className = "usb";
    newPipe->moduleInfo_.className = "usb";

    oldDevice->deviceId_ = 1;
    newDevice->deviceId_ = 1;
    EXPECT_EQ(audioPipeSelector->IsBothFastArmUsbNeedRecreate(newPipe, oldPipe), false);

    oldDevice->deviceId_ = 1;
    newDevice->deviceId_ = 2;
    EXPECT_EQ(audioPipeSelector->IsBothFastArmUsbNeedRecreate(newPipe, oldPipe), true);
}

/**
 * @tc.name: UpdateModuleInfoWithDevice_001
 * @tc.desc: Test UpdateModuleInfoWithDevice
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, UpdateModuleInfoWithDevice_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();

    AudioModuleInfo moduleInfo;
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    DeviceStreamInfo deviceStreamInfo;
    deviceStreamInfo.samplingRate.insert(SAMPLE_RATE_96000);
    deviceDesc->audioStreamInfo_.push_back(deviceStreamInfo);
    moduleInfo.rate = "8000";

    deviceDesc->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    audioPipeSelector->UpdateModuleInfoWithDevice(deviceDesc, moduleInfo);
    EXPECT_EQ(moduleInfo.rate, "96000");
}

/** @tc.desc: ARM USB ultra fast configuration keeps reported profiles and a 2.5 ms source buffer. */
HWTEST_F(AudioPipeSelectorUnitTest, ArmUsbUltraFastPipeProfile_001, TestSize.Level1)
{
    auto selector = AudioPipeSelector::GetPipeSelector();
    auto stream = MakeRecordStream(TEST_STREAM_1_SESSION_ID, SOURCE_TYPE_MIC, DEVICE_TYPE_USB_ARM_HEADSET);
    stream->routeFlag_ = AUDIO_INPUT_FLAG_ULTRA_FAST;
    auto device = stream->newDeviceDescs_.front();
    DeviceStreamInfo reported;
    reported.samplingRate = {SAMPLE_RATE_16000};
    reported.format = SAMPLE_S32LE;
    reported.channelLayout = {CH_LAYOUT_MONO};
    device->audioStreamInfo_ = {reported};
    auto prop = std::make_shared<PipeStreamPropInfo>();
    prop->sampleRate_ = SAMPLE_RATE_16000;
    prop->format_ = SAMPLE_S32LE;
    prop->channels_ = MONO;
    prop->channelLayout_ = CH_LAYOUT_MONO;
    prop->bufferSize_ = 160;
    auto pipe = std::make_shared<AdapterPipeInfo>();
    pipe->name_ = "usb_ultra_fast_input";
    pipe->role_ = PIPE_ROLE_INPUT;
    auto adapter = std::make_shared<PolicyAdapterInfo>();
    adapter->adapterName = "usb";
    pipe->adapterInfo_ = adapter;
    prop->pipeInfo_ = pipe;
    // A different selected profile must not overwrite the hardware-reported device capabilities.
    auto xmlProp = std::make_shared<PipeStreamPropInfo>();
    xmlProp->sampleRate_ = SAMPLE_RATE_48000;
    xmlProp->format_ = SAMPLE_S16LE;
    xmlProp->channels_ = STEREO;
    xmlProp->channelLayout_ = CH_LAYOUT_STEREO;
    selector->UpdateDeviceStreamInfo(stream, xmlProp);
    EXPECT_EQ(device->audioStreamInfo_.back().samplingRate, reported.samplingRate);
    EXPECT_EQ(device->audioStreamInfo_.back().format, reported.format);
    EXPECT_EQ(device->audioStreamInfo_.back().channelLayout, reported.channelLayout);
    AudioPipeInfo info;
    selector->ConvertStreamDescToPipeInfo(stream, prop, info);
    EXPECT_EQ(info.moduleInfo_.rate, "16000");
    EXPECT_EQ(info.moduleInfo_.format, "s32le");
    EXPECT_EQ(info.moduleInfo_.channels, "1");
    EXPECT_EQ(info.moduleInfo_.channelLayout, std::to_string(CH_LAYOUT_MONO));
    EXPECT_EQ(info.moduleInfo_.bufferSize, "160");
    selector->UpdatePipeInfoFromStreamProp(stream, prop, info);
    EXPECT_EQ(info.moduleInfo_.rate, "16000");
    EXPECT_EQ(info.moduleInfo_.format, "s32le");
    EXPECT_EQ(info.moduleInfo_.channels, "1");
    EXPECT_EQ(info.moduleInfo_.bufferSize, "160");
    stream->routeFlag_ = AUDIO_INPUT_FLAG_NORMAL;
    selector->UpdatePipeInfoFromStreamProp(stream, prop, info);
    EXPECT_EQ(info.moduleInfo_.bufferSize, "1280");
    stream->routeFlag_ = AUDIO_INPUT_FLAG_ULTRA_FAST;

    device->deviceType_ = DEVICE_TYPE_USB_HEADSET;
    selector->UpdateDeviceStreamInfo(stream, xmlProp);
    EXPECT_EQ(device->audioStreamInfo_.back().samplingRate, std::set<AudioSamplingRate>{SAMPLE_RATE_48000});
    stream->routeFlag_ = AUDIO_INPUT_FLAG_NORMAL;
    device->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    selector->UpdateDeviceStreamInfo(stream, xmlProp);
    EXPECT_EQ(device->audioStreamInfo_.back().format, SAMPLE_S16LE);
}

/**
 * @tc.name: UpdateModuleInfoWithDevice_002
 * @tc.desc: Test UpdateModuleInfoWithDevice
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, UpdateModuleInfoWithDevice_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();

    AudioModuleInfo moduleInfo;
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    DeviceStreamInfo deviceStreamInfo;
    deviceStreamInfo.samplingRate.insert(SAMPLE_RATE_96000);
    deviceDesc->audioStreamInfo_.push_back(deviceStreamInfo);
    moduleInfo.rate = "8000";

    deviceDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    audioPipeSelector->UpdateModuleInfoWithDevice(deviceDesc, moduleInfo);
    EXPECT_EQ(moduleInfo.rate, "8000");
}

/**
 * @tc.name: MatchFastArmusbPipe_001
 * @tc.desc: Test MatchFastArmusbPipe with non-matching pipe name does not update moduleInfo.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchFastArmusbPipe_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->macAddress_ = "new_addr";
    streamDesc->newDeviceDescs_.push_back(deviceDesc);

    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "primary", AUDIO_OUTPUT_FLAG_FAST);
    pipeInfo->name_ = "primary_output";
    pipeInfo->moduleInfo_.macAddress = "old_addr";
    audioPipeSelector->MatchFastArmusbPipe(pipeInfo, streamDesc);
    EXPECT_EQ(pipeInfo->moduleInfo_.macAddress, "old_addr");
}

/**
 * @tc.name: MatchFastArmusbPipe_002
 * @tc.desc: Test MatchFastArmusbPipe with same macAddress does not update moduleInfo.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchFastArmusbPipe_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    pipeInfo->name_ = "fast_usb_arm_output";
    pipeInfo->moduleInfo_.macAddress = "same_addr";
    pipeInfo->moduleInfo_.rate = "8000";

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->macAddress_ = "same_addr";
    streamDesc->newDeviceDescs_.push_back(deviceDesc);

    audioPipeSelector->MatchFastArmusbPipe(pipeInfo, streamDesc);
    EXPECT_EQ(pipeInfo->moduleInfo_.macAddress, "same_addr");
    EXPECT_EQ(pipeInfo->moduleInfo_.rate, "8000");
    EXPECT_NE(pipeInfo->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name: MatchFastArmusbPipe_003
 * @tc.desc: Test MatchFastArmusbPipe with different macAddress updates moduleInfo.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchFastArmusbPipe_003, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    pipeInfo->name_ = "fast_usb_arm_output";
    pipeInfo->moduleInfo_.macAddress = "old_addr";
    pipeInfo->moduleInfo_.rate = "8000";

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->macAddress_ = "new_addr";
    deviceDesc->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    DeviceStreamInfo deviceStreamInfo;
    deviceStreamInfo.samplingRate.insert(SAMPLE_RATE_96000);
    deviceDesc->audioStreamInfo_.push_back(deviceStreamInfo);
    streamDesc->newDeviceDescs_.push_back(deviceDesc);

    audioPipeSelector->MatchFastArmusbPipe(pipeInfo, streamDesc);
    EXPECT_EQ(pipeInfo->moduleInfo_.macAddress, "new_addr");
    EXPECT_EQ(pipeInfo->moduleInfo_.rate, "96000");
    EXPECT_EQ(pipeInfo->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name: MatchFastArmusbPipe_004
 * @tc.desc: Test MatchFastArmusbPipe with null streamDesc returns early.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchFastArmusbPipe_004, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = nullptr;
    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    pipeInfo->name_ = "fast_usb_arm_output";
    pipeInfo->moduleInfo_.macAddress = "old_addr";
    audioPipeSelector->MatchFastArmusbPipe(pipeInfo, streamDesc);
    EXPECT_EQ(pipeInfo->moduleInfo_.macAddress, "old_addr");
}

/**
 * @tc.name: MatchFastArmusbPipe_005
 * @tc.desc: Test MatchFastArmusbPipe with empty newDeviceDescs returns early.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchFastArmusbPipe_005, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->newDeviceDescs_ = {};
    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    pipeInfo->name_ = "fast_usb_arm_output";
    pipeInfo->moduleInfo_.macAddress = "old_addr";
    audioPipeSelector->MatchFastArmusbPipe(pipeInfo, streamDesc);
    EXPECT_EQ(pipeInfo->moduleInfo_.macAddress, "old_addr");
}

/**
 * @tc.name: MatchFastArmusbPipe_006
 * @tc.desc: Test MatchFastArmusbPipe with null pipeInfo returns early.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchFastArmusbPipe_006, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->macAddress_ = "new_addr";
    streamDesc->newDeviceDescs_.push_back(deviceDesc);
    std::shared_ptr<AudioPipeInfo> pipeInfo = nullptr;
    audioPipeSelector->MatchFastArmusbPipe(pipeInfo, streamDesc);
    EXPECT_EQ(streamDesc->newDeviceDescs_.front()->macAddress_, "new_addr");
}

/**
 * @tc.name: GetArmUsbNormalPipeRate_001
 * @tc.desc: Test GetArmUsbNormalPipeRate finds matching usb_arm_output pipe rate.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetArmUsbNormalPipeRate_001, TestSize.Level1)
{
    auto pipeManager = AudioPipeManager::GetPipeManager();
    auto pipe = std::make_shared<AudioPipeInfo>();
    pipe->name_ = "usb_arm_output";
    pipe->moduleInfo_.macAddress = "rate_test_addr_001";
    pipe->moduleInfo_.rate = "48000";
    pipeManager->AddAudioPipeInfo(pipe);

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    uint32_t rate = audioPipeSelector->GetArmUsbNormalPipeRate("rate_test_addr_001");
    EXPECT_EQ(rate, 48000u);

    pipeManager->RemoveAudioPipeInfo(pipe);
}

/**
 * @tc.name: GetArmUsbNormalPipeRate_002
 * @tc.desc: Test GetArmUsbNormalPipeRate returns 0 when no matching pipe found.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetArmUsbNormalPipeRate_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    uint32_t rate = audioPipeSelector->GetArmUsbNormalPipeRate("nonexistent_addr_002");
    EXPECT_EQ(rate, 0u);
}

/**
 * @tc.name: GetArmUsbNormalPipeRate_003
 * @tc.desc: Test GetArmUsbNormalPipeRate returns 0 when pipe rate is invalid (0).
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetArmUsbNormalPipeRate_003, TestSize.Level1)
{
    auto pipeManager = AudioPipeManager::GetPipeManager();
    auto pipe = std::make_shared<AudioPipeInfo>();
    pipe->name_ = "usb_arm_output";
    pipe->moduleInfo_.macAddress = "rate_test_addr_003";
    pipe->moduleInfo_.rate = "0";
    pipeManager->AddAudioPipeInfo(pipe);

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    uint32_t rate = audioPipeSelector->GetArmUsbNormalPipeRate("rate_test_addr_003");
    EXPECT_EQ(rate, 0u);

    pipeManager->RemoveAudioPipeInfo(pipe);
}

/**
 * @tc.name: GetArmUsbNormalPipeRate_004
 * @tc.desc: Test GetArmUsbNormalPipeRate skips pipes with empty rate.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetArmUsbNormalPipeRate_004, TestSize.Level1)
{
    auto pipeManager = AudioPipeManager::GetPipeManager();
    auto pipe = std::make_shared<AudioPipeInfo>();
    pipe->name_ = "usb_arm_output";
    pipe->moduleInfo_.macAddress = "rate_test_addr_004";
    pipe->moduleInfo_.rate = "";
    pipeManager->AddAudioPipeInfo(pipe);

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    uint32_t rate = audioPipeSelector->GetArmUsbNormalPipeRate("rate_test_addr_004");
    EXPECT_EQ(rate, 0u);

    pipeManager->RemoveAudioPipeInfo(pipe);
}

/**
 * @tc.name: GetArmUsbNormalPipeRate_005
 * @tc.desc: Test GetArmUsbNormalPipeRate skips pipes with wrong name.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetArmUsbNormalPipeRate_005, TestSize.Level1)
{
    auto pipeManager = AudioPipeManager::GetPipeManager();
    auto pipe = std::make_shared<AudioPipeInfo>();
    pipe->name_ = "primary_output";
    pipe->moduleInfo_.macAddress = "rate_test_addr_005";
    pipe->moduleInfo_.rate = "48000";
    pipeManager->AddAudioPipeInfo(pipe);

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    uint32_t rate = audioPipeSelector->GetArmUsbNormalPipeRate("rate_test_addr_005");
    EXPECT_EQ(rate, 0u);

    pipeManager->RemoveAudioPipeInfo(pipe);
}

/**
 * @tc.name: MatchArmUsbFormatPipe_001
 * @tc.desc: Test MatchArmUsbFormatPipe when format matches does not reload.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchArmUsbFormatPipe_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = MakePlaybackStream(200001, STREAM_USAGE_MEDIA, DEVICE_TYPE_USB_ARM_HEADSET);
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = SAMPLE_RATE_48000;
    streamPropInfo->channels_ = STEREO;
    streamPropInfo->channelLayout_ = CH_LAYOUT_STEREO;
    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_NORMAL);
    pipeInfo->name_ = "usb_arm_output";
    pipeInfo->moduleInfo_.rate = "48000";
    pipeInfo->moduleInfo_.format = "s16le";
    pipeInfo->moduleInfo_.channels = "2";
    pipeInfo->moduleInfo_.channelLayout = std::to_string(CH_LAYOUT_STEREO);
    audioPipeSelector->MatchArmUsbFormatPipe(streamPropInfo, pipeInfo, streamDesc);
    EXPECT_NE(pipeInfo->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name: MatchArmUsbFormatPipe_002
 * @tc.desc: Test MatchArmUsbFormatPipe voip scene with 48k pipe rate does not reload.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchArmUsbFormatPipe_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_VOIP;
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    DeviceStreamInfo deviceStreamInfo;
    deviceStreamInfo.samplingRate.insert(SAMPLE_RATE_48000);
    deviceStreamInfo.format = SAMPLE_S16LE;
    deviceStreamInfo.channelLayout = {CH_LAYOUT_STEREO};
    deviceDesc->audioStreamInfo_ = {deviceStreamInfo};
    streamDesc->newDeviceDescs_ = {deviceDesc};

    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = SAMPLE_S24LE;
    streamPropInfo->sampleRate_ = SAMPLE_RATE_48000;
    streamPropInfo->channels_ = STEREO;
    streamPropInfo->channelLayout_ = CH_LAYOUT_STEREO;

    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_VOIP);
    pipeInfo->name_ = "usb_arm_output";
    pipeInfo->moduleInfo_.rate = "48000";
    pipeInfo->moduleInfo_.format = "s16le";
    pipeInfo->moduleInfo_.channels = "2";
    pipeInfo->moduleInfo_.channelLayout = std::to_string(CH_LAYOUT_STEREO);

    audioPipeSelector->MatchArmUsbFormatPipe(streamPropInfo, pipeInfo, streamDesc);
    EXPECT_NE(pipeInfo->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name: MatchArmUsbFormatPipe_003
 * @tc.desc: Test MatchArmUsbFormatPipe voip scene with non-48k pipe rate triggers reload.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchArmUsbFormatPipe_003, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_VOIP;
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    DeviceStreamInfo deviceStreamInfo;
    deviceStreamInfo.samplingRate.insert(SAMPLE_RATE_48000);
    deviceStreamInfo.format = SAMPLE_S16LE;
    deviceStreamInfo.channelLayout = {CH_LAYOUT_STEREO};
    deviceDesc->audioStreamInfo_ = {deviceStreamInfo};
    streamDesc->newDeviceDescs_ = {deviceDesc};

    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = SAMPLE_S24LE;
    streamPropInfo->sampleRate_ = SAMPLE_RATE_48000;
    streamPropInfo->channels_ = STEREO;
    streamPropInfo->channelLayout_ = CH_LAYOUT_STEREO;

    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_VOIP);
    pipeInfo->name_ = "usb_arm_output";
    pipeInfo->moduleInfo_.rate = "44100";
    pipeInfo->moduleInfo_.format = "s16le";
    pipeInfo->moduleInfo_.channels = "2";
    pipeInfo->moduleInfo_.channelLayout = std::to_string(CH_LAYOUT_STEREO);

    audioPipeSelector->MatchArmUsbFormatPipe(streamPropInfo, pipeInfo, streamDesc);
    EXPECT_EQ(pipeInfo->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name: MatchArmUsbFormatPipe_004
 * @tc.desc: Test MatchArmUsbFormatPipe normal scene with high stream rate triggers reload.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchArmUsbFormatPipe_004, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = MakePlaybackStream(200004, STREAM_USAGE_MEDIA, DEVICE_TYPE_USB_ARM_HEADSET);
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = SAMPLE_RATE_96000;
    streamPropInfo->channels_ = STEREO;
    streamPropInfo->channelLayout_ = CH_LAYOUT_STEREO;

    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_NORMAL);
    pipeInfo->name_ = "usb_arm_output";
    pipeInfo->moduleInfo_.rate = "48000";
    pipeInfo->moduleInfo_.format = "s24le";
    pipeInfo->moduleInfo_.channels = "2";
    pipeInfo->moduleInfo_.channelLayout = std::to_string(CH_LAYOUT_STEREO);

    audioPipeSelector->MatchArmUsbFormatPipe(streamPropInfo, pipeInfo, streamDesc);
    EXPECT_EQ(pipeInfo->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name: MatchArmUsbFormatPipe_005
 * @tc.desc: Test MatchArmUsbFormatPipe with fast_usb_arm_output pipe is not excluded.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchArmUsbFormatPipe_005, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = MakePlaybackStream(200005, STREAM_USAGE_MEDIA, DEVICE_TYPE_USB_ARM_HEADSET);
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = SAMPLE_RATE_96000;
    streamPropInfo->channels_ = STEREO;
    streamPropInfo->channelLayout_ = CH_LAYOUT_STEREO;

    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    pipeInfo->name_ = "fast_usb_arm_output";
    pipeInfo->moduleInfo_.rate = "48000";
    pipeInfo->moduleInfo_.format = "s24le";
    pipeInfo->moduleInfo_.channels = "2";
    pipeInfo->moduleInfo_.channelLayout = std::to_string(CH_LAYOUT_STEREO);

    audioPipeSelector->MatchArmUsbFormatPipe(streamPropInfo, pipeInfo, streamDesc);
    EXPECT_EQ(pipeInfo->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name: MatchArmUsbFormatPipe_006
 * @tc.desc: Test MatchArmUsbFormatPipe normal scene with low stream rate does not reload.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchArmUsbFormatPipe_006, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = MakePlaybackStream(200006, STREAM_USAGE_MEDIA, DEVICE_TYPE_USB_ARM_HEADSET);
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = SAMPLE_RATE_48000;
    streamPropInfo->channels_ = STEREO;
    streamPropInfo->channelLayout_ = CH_LAYOUT_STEREO;

    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_NORMAL);
    pipeInfo->name_ = "usb_arm_output";
    pipeInfo->moduleInfo_.rate = "48000";
    pipeInfo->moduleInfo_.format = "s24le";
    pipeInfo->moduleInfo_.channels = "2";
    pipeInfo->moduleInfo_.channelLayout = std::to_string(CH_LAYOUT_STEREO);

    audioPipeSelector->MatchArmUsbFormatPipe(streamPropInfo, pipeInfo, streamDesc);
    EXPECT_NE(pipeInfo->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name: SyncArmUsbSiblingFastPipe_001
 * @tc.desc: Test SyncArmUsbSiblingFastPipe syncs fast pipe rate from normal pipe.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SyncArmUsbSiblingFastPipe_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = MakePlaybackStream(200007, STREAM_USAGE_MEDIA, DEVICE_TYPE_USB_ARM_HEADSET);
    streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    streamDesc->newDeviceDescs_.front()->macAddress_ = "sync_addr_001";
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->sampleRate_ = SAMPLE_RATE_96000;

    auto normalPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_NORMAL);
    normalPipe->name_ = "usb_arm_output";
    normalPipe->moduleInfo_.macAddress = "sync_addr_001";
    normalPipe->moduleInfo_.rate = "48000";

    auto fastPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    fastPipe->name_ = "fast_usb_arm_output";
    fastPipe->moduleInfo_.macAddress = "sync_addr_001";
    fastPipe->moduleInfo_.rate = "96000";

    std::vector<std::shared_ptr<AudioPipeInfo>> pipeInfos = {normalPipe, fastPipe};
    audioPipeSelector->SyncArmUsbSiblingFastPipe(streamDesc, streamPropInfo, pipeInfos);
    EXPECT_EQ(fastPipe->moduleInfo_.rate, "48000");
    EXPECT_EQ(fastPipe->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name: SyncArmUsbSiblingFastPipe_002
 * @tc.desc: Test SyncArmUsbSiblingFastPipe falls back to streamPropInfo rate when no normal pipe.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SyncArmUsbSiblingFastPipe_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = MakePlaybackStream(200008, STREAM_USAGE_MEDIA, DEVICE_TYPE_USB_ARM_HEADSET);
    streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    streamDesc->newDeviceDescs_.front()->macAddress_ = "sync_addr_002";
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->sampleRate_ = SAMPLE_RATE_48000;

    auto fastPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    fastPipe->name_ = "fast_usb_arm_output";
    fastPipe->moduleInfo_.macAddress = "sync_addr_002";
    fastPipe->moduleInfo_.rate = "96000";

    std::vector<std::shared_ptr<AudioPipeInfo>> pipeInfos = {fastPipe};
    audioPipeSelector->SyncArmUsbSiblingFastPipe(streamDesc, streamPropInfo, pipeInfos);
    EXPECT_EQ(fastPipe->moduleInfo_.rate, "48000");
    EXPECT_EQ(fastPipe->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name: SyncArmUsbSiblingFastPipe_003
 * @tc.desc: Test SyncArmUsbSiblingFastPipe does not reload when rate already matches.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SyncArmUsbSiblingFastPipe_003, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = MakePlaybackStream(200009, STREAM_USAGE_MEDIA, DEVICE_TYPE_USB_ARM_HEADSET);
    streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    streamDesc->newDeviceDescs_.front()->macAddress_ = "sync_addr_003";
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->sampleRate_ = SAMPLE_RATE_48000;

    auto normalPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_NORMAL);
    normalPipe->name_ = "usb_arm_output";
    normalPipe->moduleInfo_.macAddress = "sync_addr_003";
    normalPipe->moduleInfo_.rate = "48000";

    auto fastPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    fastPipe->name_ = "fast_usb_arm_output";
    fastPipe->moduleInfo_.macAddress = "sync_addr_003";
    fastPipe->moduleInfo_.rate = "48000";

    std::vector<std::shared_ptr<AudioPipeInfo>> pipeInfos = {normalPipe, fastPipe};
    audioPipeSelector->SyncArmUsbSiblingFastPipe(streamDesc, streamPropInfo, pipeInfos);
    EXPECT_NE(fastPipe->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name: SyncArmUsbSiblingFastPipe_004
 * @tc.desc: Test SyncArmUsbSiblingFastPipe returns early for playback fast stream.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SyncArmUsbSiblingFastPipe_004, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = MakePlaybackStream(200010, STREAM_USAGE_MEDIA, DEVICE_TYPE_USB_ARM_HEADSET);
    streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    streamDesc->newDeviceDescs_.front()->macAddress_ = "sync_addr_004";
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->sampleRate_ = SAMPLE_RATE_48000;

    auto fastPipe = MakeTestPipe(PIPE_ROLE_OUTPUT, "usb", AUDIO_OUTPUT_FLAG_FAST);
    fastPipe->name_ = "fast_usb_arm_output";
    fastPipe->moduleInfo_.macAddress = "sync_addr_004";
    fastPipe->moduleInfo_.rate = "96000";

    std::vector<std::shared_ptr<AudioPipeInfo>> pipeInfos = {fastPipe};
    audioPipeSelector->SyncArmUsbSiblingFastPipe(streamDesc, streamPropInfo, pipeInfos);
    EXPECT_EQ(fastPipe->moduleInfo_.rate, "96000");
    EXPECT_NE(fastPipe->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name: UpdateDeviceStreamInfo_ArmUsbFast_001
 * @tc.desc: Test UpdateDeviceStreamInfo aligns fast arm usb rate to normal pipe rate.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, UpdateDeviceStreamInfo_ArmUsbFast_001, TestSize.Level1)
{
    auto pipeManager = AudioPipeManager::GetPipeManager();
    auto normalPipe = std::make_shared<AudioPipeInfo>();
    normalPipe->name_ = "usb_arm_output";
    normalPipe->moduleInfo_.macAddress = "fast_align_addr_001";
    normalPipe->moduleInfo_.rate = "48000";
    pipeManager->AddAudioPipeInfo(normalPipe);

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_FAST;
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->deviceType_ = DEVICE_TYPE_USB_ARM_HEADSET;
    deviceDesc->macAddress_ = "fast_align_addr_001";
    DeviceStreamInfo deviceStreamInfo;
    deviceStreamInfo.samplingRate.insert(SAMPLE_RATE_96000);
    deviceStreamInfo.format = SAMPLE_S16LE;
    deviceStreamInfo.channelLayout = {CH_LAYOUT_STEREO};
    deviceDesc->audioStreamInfo_ = {deviceStreamInfo};
    streamDesc->newDeviceDescs_ = {deviceDesc};

    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    audioPipeSelector->UpdateDeviceStreamInfo(streamDesc, streamPropInfo);
    EXPECT_EQ(streamPropInfo->sampleRate_, 48000u);

    pipeManager->RemoveAudioPipeInfo(normalPipe);
}

#ifdef MULTI_BUS_ENABLE
/**
 * @tc.name: HandleFindBusPipe_001
 * @tc.desc: Test that when busAddresses is empty, the function should return the end iterator of newPipeInfoList.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, HandleFindBusPipe_001, TestSize.Level1)
{
    AudioStreamInfo audioStreamInfo;
    audioStreamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    audioStreamInfo.format = AudioSampleFormat::SAMPLE_S32LE;
    audioStreamInfo.channels = AudioChannel::STEREO;
    audioStreamInfo.channelLayout = AudioChannelLayout::CH_LAYOUT_STEREO;
    audioStreamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_16000;

    AudioModuleInfo moduleInfo;
    moduleInfo.name = "bus1";

    std::vector<std::shared_ptr<AudioPipeInfo>> newPipeInfoList;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    pipeInfo->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    pipeInfo->adapterName_ = "primary";
    pipeInfo->audioStreamInfo_ = audioStreamInfo;
    pipeInfo->moduleInfo_ = moduleInfo;
    newPipeInfoList.push_back(pipeInfo);

    auto busPipeIter = newPipeInfoList.end();
    AudioPipeSelector::GetPipeSelector()->HandleFindBusPipe({"bus1"}, newPipeInfoList, nullptr, busPipeIter);
    EXPECT_NE(busPipeIter, newPipeInfoList.end());
}

/**
 * @tc.name: HandleFindBusPipe_002
 * @tc.desc: Test that the function should find the corresponding pipe when the size of busAddresses is
 * greater than 1 and there is a match.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, HandleFindBusPipe_002, TestSize.Level1)
{
    AudioStreamInfo audioStreamInfo;
    audioStreamInfo.encoding = AudioEncodingType::ENCODING_PCM;
    audioStreamInfo.format = AudioSampleFormat::SAMPLE_S32LE;
    audioStreamInfo.channels = AudioChannel::STEREO;
    audioStreamInfo.channelLayout = AudioChannelLayout::CH_LAYOUT_STEREO;
    audioStreamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_48000;

    AudioModuleInfo moduleInfo;
    moduleInfo.name = "Speaker";

    std::vector<std::shared_ptr<AudioPipeInfo>> newPipeInfoList;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    pipeInfo->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    pipeInfo->adapterName_ = "primary";
    pipeInfo->audioStreamInfo_ = audioStreamInfo;
    pipeInfo->moduleInfo_ = moduleInfo;
    newPipeInfoList.push_back(pipeInfo);

    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDesc->newDeviceDescs_.front()->networkId_ = "0";
    streamDesc->streamInfo_.format = AudioSampleFormat::SAMPLE_S32LE;
    streamDesc->streamInfo_.samplingRate = AudioSamplingRate::SAMPLE_RATE_48000;
    streamDesc->streamInfo_.channels = AudioChannel::STEREO;
    streamDesc->streamInfo_.channelLayout = AudioChannelLayout::CH_LAYOUT_STEREO;

    auto busPipeIter = newPipeInfoList.end();
    AudioPipeSelector::GetPipeSelector()->HandleFindBusPipe({"Speaker", "MCH_Speaker"}, newPipeInfoList, streamDesc,
                                                            busPipeIter);
    EXPECT_NE(busPipeIter, newPipeInfoList.end());
}

/**
 * @tc.name: HandleFindBusPipe_003
 * @tc.desc: Test that when streamDesc is nullptr and busAddresses size is greater than 1,
 *           the function returns safely without dereferencing nullptr.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, HandleFindBusPipe_003, TestSize.Level1)
{
    AudioModuleInfo moduleInfo;
    moduleInfo.name = "Speaker";

    std::vector<std::shared_ptr<AudioPipeInfo>> newPipeInfoList;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    pipeInfo->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    pipeInfo->adapterName_ = "primary";
    pipeInfo->moduleInfo_ = moduleInfo;
    newPipeInfoList.push_back(pipeInfo);

    auto busPipeIter = newPipeInfoList.end();
    AudioPipeSelector::GetPipeSelector()->HandleFindBusPipe({"Speaker", "MCH_Speaker"}, newPipeInfoList, nullptr,
                                                            busPipeIter);
    EXPECT_EQ(busPipeIter, newPipeInfoList.end());
}

/**
 * @tc.name: HandleFindBusPipe_004
 * @tc.desc: Test that for recording stream, bus pipe matching uses moduleInfo_.busAddress.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, HandleFindBusPipe_004, TestSize.Level1)
{
    AudioModuleInfo moduleInfo;
    moduleInfo.name = "MicModule";
    moduleInfo.busAddress = "record_bus1";

    std::vector<std::shared_ptr<AudioPipeInfo>> newPipeInfoList;
    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    pipeInfo->routeFlag_ = AUDIO_INPUT_FLAG_NORMAL;
    pipeInfo->adapterName_ = "primary";
    pipeInfo->moduleInfo_ = moduleInfo;
    newPipeInfoList.push_back(pipeInfo);

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->audioMode_ = AUDIO_MODE_RECORD;
    streamDesc->routeFlag_ = AUDIO_INPUT_FLAG_NORMAL;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_MIC;
    streamDesc->newDeviceDescs_.front()->deviceRole_ = INPUT_DEVICE;
    streamDesc->newDeviceDescs_.front()->networkId_ = LOCAL_NETWORK_ID;
    streamDesc->newDeviceDescs_.front()->macAddress_ = "record_bus1";

    auto busPipeIter = newPipeInfoList.end();
    AudioPipeSelector::GetPipeSelector()->HandleFindBusPipe({"record_bus1"}, newPipeInfoList, streamDesc, busPipeIter);
    EXPECT_NE(busPipeIter, newPipeInfoList.end());
    EXPECT_EQ((*busPipeIter)->moduleInfo_.busAddress, "record_bus1");
}
#endif

/**
 * @tc.name: SortStreamByStatus_001
 * @tc.desc: Test SortStreamByStatus when all streams are STARTED - should sort by sessionId ascending.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SortStreamByStatus_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    ASSERT_NE(audioPipeSelector, nullptr);

    std::vector<std::pair<std::shared_ptr<AudioStreamDescriptor>, std::shared_ptr<AudioPipeInfo>>> streamList;

    auto pipe1 = std::make_shared<AudioPipeInfo>();
    auto stream1 = std::make_shared<AudioStreamDescriptor>();
    stream1->sessionId_ = 100003;
    stream1->streamStatus_ = STREAM_STATUS_STARTED;
    streamList.emplace_back(stream1, pipe1);

    auto pipe2 = std::make_shared<AudioPipeInfo>();
    auto stream2 = std::make_shared<AudioStreamDescriptor>();
    stream2->sessionId_ = 100001;
    stream2->streamStatus_ = STREAM_STATUS_STARTED;
    streamList.emplace_back(stream2, pipe2);

    auto pipe3 = std::make_shared<AudioPipeInfo>();
    auto stream3 = std::make_shared<AudioStreamDescriptor>();
    stream3->sessionId_ = 100002;
    stream3->streamStatus_ = STREAM_STATUS_STARTED;
    streamList.emplace_back(stream3, pipe3);

    audioPipeSelector->SortStreamByStatus(streamList);

    EXPECT_EQ(streamList[0].first->sessionId_, 100001);
    EXPECT_EQ(streamList[1].first->sessionId_, 100002);
    EXPECT_EQ(streamList[2].first->sessionId_, 100003);
}

/**
 * @tc.name: SortStreamByStatus_002
 * @tc.desc: Test SortStreamByStatus when all streams are not STARTED - should sort by sessionId ascending.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SortStreamByStatus_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    ASSERT_NE(audioPipeSelector, nullptr);

    std::vector<std::pair<std::shared_ptr<AudioStreamDescriptor>, std::shared_ptr<AudioPipeInfo>>> streamList;

    auto pipe1 = std::make_shared<AudioPipeInfo>();
    auto stream1 = std::make_shared<AudioStreamDescriptor>();
    stream1->sessionId_ = 100003;
    stream1->streamStatus_ = STREAM_STATUS_STOPPED;
    streamList.emplace_back(stream1, pipe1);

    auto pipe2 = std::make_shared<AudioPipeInfo>();
    auto stream2 = std::make_shared<AudioStreamDescriptor>();
    stream2->sessionId_ = 100001;
    stream2->streamStatus_ = STREAM_STATUS_PAUSED;
    streamList.emplace_back(stream2, pipe2);

    auto pipe3 = std::make_shared<AudioPipeInfo>();
    auto stream3 = std::make_shared<AudioStreamDescriptor>();
    stream3->sessionId_ = 100002;
    stream3->streamStatus_ = STREAM_STATUS_RELEASED;
    streamList.emplace_back(stream3, pipe3);

    audioPipeSelector->SortStreamByStatus(streamList);

    EXPECT_EQ(streamList[0].first->sessionId_, 100001);
    EXPECT_EQ(streamList[1].first->sessionId_, 100002);
    EXPECT_EQ(streamList[2].first->sessionId_, 100003);
}

/**
 * @tc.name: SortStreamByStatus_003
 * @tc.desc: Test SortStreamByStatus with mixed statuses - STARTED streams first, then others, all by sessionId.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SortStreamByStatus_003, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    ASSERT_NE(audioPipeSelector, nullptr);

    std::vector<std::pair<std::shared_ptr<AudioStreamDescriptor>, std::shared_ptr<AudioPipeInfo>>> streamList;

    auto pipe1 = std::make_shared<AudioPipeInfo>();
    auto stream1 = std::make_shared<AudioStreamDescriptor>();
    stream1->sessionId_ = 100003;
    stream1->streamStatus_ = STREAM_STATUS_STARTED;
    streamList.emplace_back(stream1, pipe1);

    auto pipe2 = std::make_shared<AudioPipeInfo>();
    auto stream2 = std::make_shared<AudioStreamDescriptor>();
    stream2->sessionId_ = 100001;
    stream2->streamStatus_ = STREAM_STATUS_STOPPED;
    streamList.emplace_back(stream2, pipe2);

    auto pipe3 = std::make_shared<AudioPipeInfo>();
    auto stream3 = std::make_shared<AudioStreamDescriptor>();
    stream3->sessionId_ = 100005;
    stream3->streamStatus_ = STREAM_STATUS_STARTED;
    streamList.emplace_back(stream3, pipe3);

    auto pipe4 = std::make_shared<AudioPipeInfo>();
    auto stream4 = std::make_shared<AudioStreamDescriptor>();
    stream4->sessionId_ = 100002;
    stream4->streamStatus_ = STREAM_STATUS_PAUSED;
    streamList.emplace_back(stream4, pipe4);

    auto pipe5 = std::make_shared<AudioPipeInfo>();
    auto stream5 = std::make_shared<AudioStreamDescriptor>();
    stream5->sessionId_ = 100004;
    stream5->streamStatus_ = STREAM_STATUS_RELEASED;
    streamList.emplace_back(stream5, pipe5);

    auto pipe6 = std::make_shared<AudioPipeInfo>();
    auto stream6 = std::make_shared<AudioStreamDescriptor>();
    stream6->sessionId_ = 100006;
    stream6->streamStatus_ = STREAM_STATUS_STARTED;
    streamList.emplace_back(stream6, pipe6);

    audioPipeSelector->SortStreamByStatus(streamList);

    EXPECT_EQ(streamList[0].first->sessionId_, 100003);
    EXPECT_EQ(streamList[1].first->sessionId_, 100005);
    EXPECT_EQ(streamList[2].first->sessionId_, 100006);
    EXPECT_EQ(streamList[3].first->sessionId_, 100001);
    EXPECT_EQ(streamList[4].first->sessionId_, 100002);
    EXPECT_EQ(streamList[5].first->sessionId_, 100004);
}

/**
 * @tc.name: SortStreamByStatus_004
 * @tc.desc: Test SortStreamByStatus with empty list - should not crash and return empty.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SortStreamByStatus_004, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    ASSERT_NE(audioPipeSelector, nullptr);

    std::vector<std::pair<std::shared_ptr<AudioStreamDescriptor>, std::shared_ptr<AudioPipeInfo>>> streamList;

    audioPipeSelector->SortStreamByStatus(streamList);

    EXPECT_TRUE(streamList.empty());
}

/**
 * @tc.name: SortStreamByStatus_005
 * @tc.desc: Test SortStreamByStatus with single STARTED stream.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SortStreamByStatus_005, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    ASSERT_NE(audioPipeSelector, nullptr);

    std::vector<std::pair<std::shared_ptr<AudioStreamDescriptor>, std::shared_ptr<AudioPipeInfo>>> streamList;

    auto pipe = std::make_shared<AudioPipeInfo>();
    auto stream = std::make_shared<AudioStreamDescriptor>();
    stream->sessionId_ = 100001;
    stream->streamStatus_ = STREAM_STATUS_STARTED;
    streamList.emplace_back(stream, pipe);

    audioPipeSelector->SortStreamByStatus(streamList);

    EXPECT_EQ(streamList.size(), 1);
    EXPECT_EQ(streamList[0].first->sessionId_, 100001);
    EXPECT_EQ(streamList[0].first->streamStatus_, STREAM_STATUS_STARTED);
}

/**
 * @tc.name: SortStreamByStatus_006
 * @tc.desc: Test SortStreamByStatus with single non-STARTED stream.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, SortStreamByStatus_006, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    ASSERT_NE(audioPipeSelector, nullptr);

    std::vector<std::pair<std::shared_ptr<AudioStreamDescriptor>, std::shared_ptr<AudioPipeInfo>>> streamList;

    auto pipe = std::make_shared<AudioPipeInfo>();
    auto stream = std::make_shared<AudioStreamDescriptor>();
    stream->sessionId_ = 100001;
    stream->streamStatus_ = STREAM_STATUS_PAUSED;
    streamList.emplace_back(stream, pipe);

    audioPipeSelector->SortStreamByStatus(streamList);

    EXPECT_EQ(streamList.size(), 1);
    EXPECT_EQ(streamList[0].first->sessionId_, 100001);
    EXPECT_EQ(streamList[0].first->streamStatus_, STREAM_STATUS_PAUSED);
}

/**
 * @tc.name: AdjustConcedeActionByStatus_001
 * @tc.desc: Test action adjustment when only incoming stream is running
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, AdjustConcedeActionByStatus_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    ASSERT_NE(audioPipeSelector, nullptr);

    auto existingStream = std::make_shared<AudioStreamDescriptor>();
    existingStream->sessionId_ = 100001;
    existingStream->streamStatus_ = STREAM_STATUS_PAUSED;
    
    auto incomingStream = std::make_shared<AudioStreamDescriptor>();
    incomingStream->sessionId_ = 100002;
    incomingStream->streamStatus_ = STREAM_STATUS_STARTED;

    ConcurrencyAction action = CONCEDE_INCOMING;
    audioPipeSelector->AdjustConcedeActionByStatus(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_EXISTING);

    action = CONCEDE_EXISTING;
    audioPipeSelector->AdjustConcedeActionByStatus(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_EXISTING);
}

/**
 * @tc.name: AdjustConcedeActionByStatus_002
 * @tc.desc: Test action adjustment when only existing stream is running
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, AdjustConcedeActionByStatus_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    ASSERT_NE(audioPipeSelector, nullptr);

    auto existingStream = std::make_shared<AudioStreamDescriptor>();
    existingStream->sessionId_ = 100001;
    existingStream->streamStatus_ = STREAM_STATUS_STARTED;
    
    auto incomingStream = std::make_shared<AudioStreamDescriptor>();
    incomingStream->sessionId_ = 100002;
    incomingStream->streamStatus_ = STREAM_STATUS_STOPPED;

    ConcurrencyAction action = CONCEDE_INCOMING;
    audioPipeSelector->AdjustConcedeActionByStatus(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_INCOMING);

    action = CONCEDE_EXISTING;
    audioPipeSelector->AdjustConcedeActionByStatus(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_INCOMING);
}

/**
 * @tc.name: AdjustConcedeActionByStatus_003
 * @tc.desc: Test when both streams are STARTED, action should remain unchanged
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, AdjustConcedeActionByStatus_003, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    ASSERT_NE(audioPipeSelector, nullptr);

    auto existingStream = std::make_shared<AudioStreamDescriptor>();
    existingStream->sessionId_ = 100001;
    existingStream->streamStatus_ = STREAM_STATUS_STARTED;
    
    auto incomingStream = std::make_shared<AudioStreamDescriptor>();
    incomingStream->sessionId_ = 100002;
    incomingStream->streamStatus_ = STREAM_STATUS_STARTED;

    ConcurrencyAction action = CONCEDE_INCOMING;
    audioPipeSelector->AdjustConcedeActionByStatus(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_INCOMING);

    action = CONCEDE_EXISTING;
    audioPipeSelector->AdjustConcedeActionByStatus(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_EXISTING);
}

/**
 * @tc.name: AdjustConcedeActionByStatus_004
 * @tc.desc: Test with invalid initial action (should not happen in practice but testing robustness)
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, AdjustConcedeActionByStatus_004, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    ASSERT_NE(audioPipeSelector, nullptr);

    auto existingStream = std::make_shared<AudioStreamDescriptor>();
    existingStream->sessionId_ = 100001;
    existingStream->streamStatus_ = STREAM_STATUS_STARTED;
    
    auto incomingStream = std::make_shared<AudioStreamDescriptor>();
    incomingStream->sessionId_ = 100002;
    incomingStream->streamStatus_ = STREAM_STATUS_STARTED;

    ConcurrencyAction action = PLAY_BOTH; // Invalid initial action for this function
    audioPipeSelector->AdjustConcedeActionByStatus(existingStream, incomingStream, action);
    EXPECT_EQ(action, PLAY_BOTH);
}

/**
 * @tc.name: AdjustConcedeActionByStatus_005
 * @tc.desc: Test when both streams are not STARTED, action should remain unchanged
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, AdjustConcedeActionByStatus_005, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    ASSERT_NE(audioPipeSelector, nullptr);

    auto existingStream = std::make_shared<AudioStreamDescriptor>();
    existingStream->sessionId_ = 100001;
    existingStream->streamStatus_ = STREAM_STATUS_PAUSED;

    auto incomingStream = std::make_shared<AudioStreamDescriptor>();
    incomingStream->sessionId_ = 100002;
    incomingStream->streamStatus_ = STREAM_STATUS_STOPPED;

    ConcurrencyAction action = CONCEDE_INCOMING;
    audioPipeSelector->AdjustConcedeActionByStatus(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_INCOMING);

    action = CONCEDE_EXISTING;
    audioPipeSelector->AdjustConcedeActionByStatus(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_EXISTING);
}

/**
 * @tc.name: GetIncomingStreamPriority_001
 * @tc.desc: Test GetIncomingStreamPriority when existingStream played earlier than incomingStream.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetIncomingStreamPriority_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();

    std::shared_ptr<AudioStreamDescriptor> existingStream = std::make_shared<AudioStreamDescriptor>();
    existingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    existingStream->newDeviceDescs_.front()->networkId_ = "test_networkId";
    existingStream->streamInfo_.channels = AudioChannel::CHANNEL_6;
    existingStream->streamInfo_.samplingRate = AudioSamplingRate::SAMPLE_RATE_48000;
    existingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    existingStream->streamStatus_ = STREAM_STATUS_STARTED;
    existingStream->startTimeStamp_ = 1;

    std::shared_ptr<AudioStreamDescriptor> incomingStream = std::make_shared<AudioStreamDescriptor>();
    incomingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    incomingStream->newDeviceDescs_.front()->networkId_ = "test_networkId";
    incomingStream->streamInfo_.channels = AudioChannel::CHANNEL_6;
    incomingStream->streamInfo_.samplingRate = AudioSamplingRate::SAMPLE_RATE_192000;
    incomingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    incomingStream->streamStatus_ = STREAM_STATUS_STARTED;
    incomingStream->startTimeStamp_ = 2;

    bool isConcedeExisting = false;
    isConcedeExisting = audioPipeSelector->GetIncomingStreamPriority(existingStream, incomingStream);
    EXPECT_EQ(isConcedeExisting, false);

    existingStream->streamInfo_.channels = AudioChannel::STEREO;
    isConcedeExisting = audioPipeSelector->GetIncomingStreamPriority(existingStream, incomingStream);
    EXPECT_EQ(isConcedeExisting, true);

    incomingStream->streamInfo_.channels = AudioChannel::STEREO;
    isConcedeExisting = audioPipeSelector->GetIncomingStreamPriority(existingStream, incomingStream);
    EXPECT_EQ(isConcedeExisting, true);

    incomingStream->streamInfo_.samplingRate = AudioSamplingRate::SAMPLE_RATE_48000;
    isConcedeExisting = audioPipeSelector->GetIncomingStreamPriority(existingStream, incomingStream);
    EXPECT_EQ(isConcedeExisting, false);
}

/**
 * @tc.name: GetIncomingStreamPriority_002
 * @tc.desc: Test GetIncomingStreamPriority when incomingStream played earlier than existingStream.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetIncomingStreamPriority_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();

    std::shared_ptr<AudioStreamDescriptor> existingStream = std::make_shared<AudioStreamDescriptor>();
    existingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    existingStream->newDeviceDescs_.front()->networkId_ = "test_networkId";
    existingStream->streamInfo_.channels = AudioChannel::CHANNEL_6;
    existingStream->streamInfo_.samplingRate = AudioSamplingRate::SAMPLE_RATE_48000;
    existingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    existingStream->streamStatus_ = STREAM_STATUS_STARTED;
    existingStream->startTimeStamp_ = 2;

    std::shared_ptr<AudioStreamDescriptor> incomingStream = std::make_shared<AudioStreamDescriptor>();
    incomingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    incomingStream->newDeviceDescs_.front()->networkId_ = "test_networkId";
    incomingStream->streamInfo_.channels = AudioChannel::CHANNEL_6;
    incomingStream->streamInfo_.samplingRate = AudioSamplingRate::SAMPLE_RATE_192000;
    incomingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    incomingStream->streamStatus_ = STREAM_STATUS_STARTED;
    incomingStream->startTimeStamp_ = 1;

    bool isConcedeExisting = false;
    isConcedeExisting = audioPipeSelector->GetIncomingStreamPriority(existingStream, incomingStream);
    EXPECT_EQ(isConcedeExisting, true);

    incomingStream->streamInfo_.channels = AudioChannel::STEREO;
    isConcedeExisting = audioPipeSelector->GetIncomingStreamPriority(existingStream, incomingStream);
    EXPECT_EQ(isConcedeExisting, false);

    existingStream->streamInfo_.channels = AudioChannel::STEREO;
    isConcedeExisting = audioPipeSelector->GetIncomingStreamPriority(existingStream, incomingStream);
    EXPECT_EQ(isConcedeExisting, true);

    incomingStream->streamInfo_.samplingRate = AudioSamplingRate::SAMPLE_RATE_44100;
    isConcedeExisting = audioPipeSelector->GetIncomingStreamPriority(existingStream, incomingStream);
    EXPECT_EQ(isConcedeExisting, false);
}

/**
 * @tc.name: IsPipeMatch_001
 * @tc.desc: Test IsPipeMatch with pipeName matching.
 * @tc.type: FUNC
 * @tc.require: #I5Y4MZ
 */
HWTEST_F(AudioPipeSelectorUnitTest, IsPipeMatch_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    ASSERT_NE(audioPipeSelector, nullptr);

    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->SetRoute(AUDIO_OUTPUT_FLAG_NORMAL);
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->networkId_ = LOCAL_NETWORK_ID;

    std::shared_ptr<AudioPipeInfo> pipeInfo = std::make_shared<AudioPipeInfo>();
    pipeInfo->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    pipeInfo->adapterName_ = "primary";
    pipeInfo->name_ = "primary_output";

    std::string adapterName = "primary";
    std::string pipeName = "primary_output";

    bool result = audioPipeSelector->IsPipeMatch(streamDesc, pipeInfo, adapterName, pipeName);
    EXPECT_TRUE(result);
}

/**
 * @tc.name  : UpdateActionForHdPlay_001
 * @tc.number: UpdateActionForHdPlay_001
 * @tc.desc  : Test UpdateActionForHdPlay when existingStream is Offload and action is CONCEDE_INCOMING.
 */
HWTEST_F(AudioPipeSelectorUnitTest, UpdateActionForHdPlay_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();

    auto existingStream = std::make_shared<AudioStreamDescriptor>();
    existingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    existingStream->newDeviceDescs_[0]->hdPlaybackMode_ = HdPlaybackMode::APP_LEVEL;
    existingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    existingStream->streamStatus_ = STREAM_STATUS_STARTED;

    auto incomingStream = std::make_shared<AudioStreamDescriptor>();
    incomingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    incomingStream->newDeviceDescs_[0]->hdPlaybackMode_ = HdPlaybackMode::APP_LEVEL;
    incomingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    incomingStream->streamStatus_ = STREAM_STATUS_STARTED;

    ConcurrencyAction action = CONCEDE_INCOMING;
    audioPipeSelector->UpdateActionForHdPlay(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_BOTH);
}

/**
 * @tc.name  : UpdateActionForHdPlay_002
 * @tc.number: UpdateActionForHdPlay_002
 * @tc.desc  : Test UpdateActionForHdPlay when existingStream is Offload and action is PLAY_BOTH.
 */
HWTEST_F(AudioPipeSelectorUnitTest, UpdateActionForHdPlay_002, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();

    auto existingStream = std::make_shared<AudioStreamDescriptor>();
    existingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    existingStream->newDeviceDescs_[0]->hdPlaybackMode_ = HdPlaybackMode::APP_LEVEL;
    existingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    existingStream->streamStatus_ = STREAM_STATUS_STARTED;

    auto incomingStream = std::make_shared<AudioStreamDescriptor>();
    incomingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    incomingStream->newDeviceDescs_[0]->hdPlaybackMode_ = HdPlaybackMode::APP_LEVEL;
    incomingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    incomingStream->streamStatus_ = STREAM_STATUS_STARTED;

    ConcurrencyAction action = PLAY_BOTH;
    audioPipeSelector->UpdateActionForHdPlay(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_EXISTING);
}

/**
 * @tc.name  : UpdateActionForHdPlay_003
 * @tc.number: UpdateActionForHdPlay_003
 * @tc.desc  : Test UpdateActionForHdPlay when existingStream is Offload and action is CONCEDE_EXISTING.
 */
HWTEST_F(AudioPipeSelectorUnitTest, UpdateActionForHdPlay_003, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();

    auto existingStream = std::make_shared<AudioStreamDescriptor>();
    existingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    existingStream->newDeviceDescs_[0]->hdPlaybackMode_ = HdPlaybackMode::APP_LEVEL;
    existingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    existingStream->streamStatus_ = STREAM_STATUS_STARTED;

    auto incomingStream = std::make_shared<AudioStreamDescriptor>();
    incomingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    incomingStream->newDeviceDescs_[0]->hdPlaybackMode_ = HdPlaybackMode::APP_LEVEL;
    incomingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    incomingStream->streamStatus_ = STREAM_STATUS_STARTED;

    ConcurrencyAction action = CONCEDE_EXISTING;
    audioPipeSelector->UpdateActionForHdPlay(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_EXISTING);
}

/**
 * @tc.name  : UpdateActionForHdPlay_004
 * @tc.number: UpdateActionForHdPlay_004
 * @tc.desc  : Test UpdateActionForHdPlay when incomingStream is Offload and action is PLAY_BOTH.
 */
HWTEST_F(AudioPipeSelectorUnitTest, UpdateActionForHdPlay_004, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();

    auto existingStream = std::make_shared<AudioStreamDescriptor>();
    existingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    existingStream->newDeviceDescs_[0]->hdPlaybackMode_ = HdPlaybackMode::APP_LEVEL;
    existingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    existingStream->streamStatus_ = STREAM_STATUS_STARTED;

    auto incomingStream = std::make_shared<AudioStreamDescriptor>();
    incomingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    incomingStream->newDeviceDescs_[0]->hdPlaybackMode_ = HdPlaybackMode::APP_LEVEL;
    incomingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    incomingStream->streamStatus_ = STREAM_STATUS_STARTED;

    ConcurrencyAction action = PLAY_BOTH;
    audioPipeSelector->UpdateActionForHdPlay(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_INCOMING);
}

/**
 * @tc.name  : UpdateActionForHdPlay_005
 * @tc.number: UpdateActionForHdPlay_005
 * @tc.desc  : Test UpdateActionForHdPlay when incomingStream is Offload and action is CONCEDE_INCOMING.
 */
HWTEST_F(AudioPipeSelectorUnitTest, UpdateActionForHdPlay_005, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();

    auto existingStream = std::make_shared<AudioStreamDescriptor>();
    existingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    existingStream->newDeviceDescs_[0]->hdPlaybackMode_ = HdPlaybackMode::APP_LEVEL;
    existingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    existingStream->streamStatus_ = STREAM_STATUS_STARTED;

    auto incomingStream = std::make_shared<AudioStreamDescriptor>();
    incomingStream->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    incomingStream->newDeviceDescs_[0]->hdPlaybackMode_ = HdPlaybackMode::APP_LEVEL;
    incomingStream->routeFlag_ = AUDIO_OUTPUT_FLAG_LOWPOWER;
    incomingStream->streamStatus_ = STREAM_STATUS_STARTED;

    ConcurrencyAction action = CONCEDE_INCOMING;
    audioPipeSelector->UpdateActionForHdPlay(existingStream, incomingStream, action);
    EXPECT_EQ(action, CONCEDE_INCOMING);
}

/**
 * @tc.name  : MatchCollaborativePipe_SameCollabState_001
 * @tc.type  : FUNC
 * @tc.desc  : Test MatchCollaborativePipe when isCollaborationEnable matches (no action needed).
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchCollaborativePipe_SameCollabState_001, TestSize.Level0)
{
    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "primary", AUDIO_OUTPUT_FLAG_NORMAL);
    pipeInfo->isCollaborationEnable_ = false;

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->isCollaborationEnable_ = false;

    // Same state - should return without action (PIPE_ACTION_NONE is default)
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->MatchCollaborativePipe(streamPropInfo, pipeInfo, streamDesc);
    EXPECT_NE(pipeInfo->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name  : MatchCollaborativePipe_DifferentCollabState_002
 * @tc.type  : FUNC
 * @tc.desc  : Test MatchCollaborativePipe when isCollaborationEnable differs (should reload).
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchCollaborativePipe_DifferentCollabState_002, TestSize.Level0)
{
    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "primary", AUDIO_OUTPUT_FLAG_NORMAL);
    pipeInfo->isCollaborationEnable_ = false;

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->sessionId_ = TEST_SESSION_ID_BASE;
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->isCollaborationEnable_ = true;

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->MatchCollaborativePipe(streamPropInfo, pipeInfo, streamDesc);
    EXPECT_EQ(pipeInfo->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name  : MatchCollaborativePipe_EnableToDisable_003
 * @tc.type  : FUNC
 * @tc.desc  : Test MatchCollaborativePipe when switching from enabled to disabled.
 */
HWTEST_F(AudioPipeSelectorUnitTest, MatchCollaborativePipe_EnableToDisable_003, TestSize.Level0)
{
    auto pipeInfo = MakeTestPipe(PIPE_ROLE_OUTPUT, "primary", AUDIO_OUTPUT_FLAG_NORMAL);
    pipeInfo->isCollaborationEnable_ = true;

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->sessionId_ = TEST_SESSION_ID_BASE;
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->isCollaborationEnable_ = false;

    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->MatchCollaborativePipe(streamPropInfo, pipeInfo, streamDesc);
    EXPECT_EQ(pipeInfo->pipeAction_, PIPE_ACTION_RELOAD);
}

/**
 * @tc.name  : GetStreamPropInfoForMultiChannel_NearLink_001
 * @tc.type  : FUNC
 * @tc.desc  : Test GetStreamPropInfoForMultiChannel with isNearLinkCollaborationEnable_=true converts to 4 channel.
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetStreamPropInfoForMultiChannel_NearLink_001, TestSize.Level1)
{
    AudioCoreConfigManager &manager = AudioCoreConfigManager::GetInstance();

    auto desc = std::make_shared<AudioStreamDescriptor>();
    desc->isNearLinkCollaborationEnable_ = true;

    auto adapterPipeInfo = std::make_shared<AdapterPipeInfo>();
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->bufferSize_ = 960;
    streamPropInfo->channels_ = STEREO;
    streamPropInfo->channelLayout_ = CH_LAYOUT_STEREO;
    adapterPipeInfo->streamPropInfos_.push_back(streamPropInfo);

    auto result = manager.GetStreamPropInfoForMultiChannel(desc, adapterPipeInfo, CH_LAYOUT_STEREO);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->channels_, CHANNEL_4);
    EXPECT_EQ(result->channelLayout_, CH_LAYOUT_QUAD);
    EXPECT_EQ(result->isCollaborationEnable_, true);
    // bufferSize should be (960 * 4) / 2 = 1920
    EXPECT_EQ(result->bufferSize_, 1920u);
}

/**
 * @tc.name  : GetStreamPropInfoForMultiChannel_NearLinkDisabled_002
 * @tc.type  : FUNC
 * @tc.desc  : Test GetStreamPropInfoForMultiChannel with isNearLinkCollaborationEnable_=false
 * preserves original channels.
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetStreamPropInfoForMultiChannel_NearLinkDisabled_002, TestSize.Level1)
{
    AudioCoreConfigManager &manager = AudioCoreConfigManager::GetInstance();

    auto desc = std::make_shared<AudioStreamDescriptor>();
    desc->isNearLinkCollaborationEnable_ = false;

    auto adapterPipeInfo = std::make_shared<AdapterPipeInfo>();
    auto streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->bufferSize_ = 960;
    streamPropInfo->channels_ = STEREO;
    streamPropInfo->channelLayout_ = CH_LAYOUT_STEREO;
    adapterPipeInfo->streamPropInfos_.push_back(streamPropInfo);

    auto result = manager.GetStreamPropInfoForMultiChannel(desc, adapterPipeInfo, CH_LAYOUT_STEREO);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->isCollaborationEnable_, false);
}

/**
 * @tc.name: ProcessNewPipeList_RemoteCast_001
 * @tc.desc: Test ProcessNewPipeList when stream has DEVICE_TYPE_REMOTE_CAST device.
 *           Should match pipe with adapterName REMOTE_CAST_INNER_CAPTURER_SINK_NAME.
 * @tc.type: FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, DISABLED_ProcessNewPipeList_RemoteCast_001, TestSize.Level1)
{
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    
    std::shared_ptr<AudioStreamDescriptor> streamDesc1 = std::make_shared<AudioStreamDescriptor>();
    streamDesc1->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    streamDesc1->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc1->streamAction_ = AUDIO_STREAM_ACTION_NEW;
    streamDesc1->sessionId_ = 100001;
    streamDesc1->createTimeStamp_ = 1;
    
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_REMOTE_CAST, OUTPUT_DEVICE);
    streamDesc1->newDeviceDescs_.push_back(deviceDesc);
    streamDescs.push_back(streamDesc1);
    
    std::vector<std::shared_ptr<AudioPipeInfo>> newPipeInfoList{};
    std::shared_ptr<AudioPipeInfo> pipe1 = std::make_shared<AudioPipeInfo>();
    pipe1->adapterName_ = REMOTE_CAST_INNER_CAPTURER_SINK_NAME;
    pipe1->routeFlag_ = AUDIO_OUTPUT_FLAG_NORMAL;
    newPipeInfoList.push_back(pipe1);
    
    std::map<uint32_t, std::shared_ptr<AudioPipeInfo>> streamDescToOldPipeInfo{};
    
    audioPipeSelector->ProcessNewPipeList(newPipeInfoList, streamDescToOldPipeInfo, streamDescs);

    EXPECT_EQ(newPipeInfoList.size(), 2);
    EXPECT_EQ(newPipeInfoList[0]->streamDescriptors_.size(), 1);
    EXPECT_EQ(newPipeInfoList[0]->adapterName_, REMOTE_CAST_INNER_CAPTURER_SINK_NAME);
    EXPECT_EQ(newPipeInfoList[0]->streamDescMap_.count(100001), 1);
}

/**
 * @tc.name  : ConvertStreamDescToPipeInfo_ChannelLayout_001
 * @tc.desc  : Test ConvertStreamDescToPipeInfo fills moduleInfo_.channelLayout from the stream
 *             layout instead of leaving it empty; the 64-bit HOA bitfield (mode bit 44) must
 *             survive the decimal serialization.
 * @tc.type  : FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, ConvertStreamDescToPipeInfo_ChannelLayout_001, TestSize.Level1)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = 1;
    streamDesc->sessionId_ = 100;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDesc->newDeviceDescs_.front()->networkId_ = "0";
    streamDesc->capturerInfo_.sourceType = SourceType::SOURCE_TYPE_MIC;

    std::shared_ptr<PipeStreamPropInfo> streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = AudioSampleFormat::SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = 48000;
    streamPropInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_HOA_ORDER3_ACN_N3D;
    streamPropInfo->bufferSize_ = 1024;

    std::shared_ptr<AdapterPipeInfo> pipeInfoPtr = std::make_shared<AdapterPipeInfo>();
    pipeInfoPtr->paProp_.lib_ = "test_lib";
    pipeInfoPtr->paProp_.role_ = "test_role";
    pipeInfoPtr->paProp_.moduleName_ = "test_module";
    pipeInfoPtr->name_ = "test_name";
    pipeInfoPtr->role_ = PIPE_ROLE_OUTPUT;
    std::shared_ptr<PolicyAdapterInfo> adapterInfoPtr = std::make_shared<PolicyAdapterInfo>();
    adapterInfoPtr->adapterName = "test_adapter";
    pipeInfoPtr->adapterInfo_ = adapterInfoPtr;
    streamPropInfo->pipeInfo_ = pipeInfoPtr;

    AudioPipeInfo info;
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, info);
    EXPECT_FALSE(info.moduleInfo_.channelLayout.empty());
    EXPECT_EQ(info.moduleInfo_.channelLayout,
        std::to_string(static_cast<uint64_t>(AudioChannelLayout::CH_LAYOUT_HOA_ORDER3_ACN_N3D)));
}

/**
 * @tc.name  : IsPipeFormatMatch_ChannelLayout_001
 * @tc.desc  : Test IsPipeFormatMatch against a pipe built by ConvertStreamDescToPipeInfo: the
 *             same layout matches (pipe reuse instead of special-remote reload), a different
 *             layout does not match, and a pipe with an empty layout string keeps the old
 *             never-match behaviour so real mismatches still reload.
 * @tc.type  : FUNC
 */
HWTEST_F(AudioPipeSelectorUnitTest, IsPipeFormatMatch_ChannelLayout_001, TestSize.Level1)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->routeFlag_ = 1;
    streamDesc->sessionId_ = 100;
    streamDesc->newDeviceDescs_.push_back(std::make_shared<AudioDeviceDescriptor>());
    streamDesc->newDeviceDescs_.front()->deviceType_ = DEVICE_TYPE_SPEAKER;
    streamDesc->newDeviceDescs_.front()->networkId_ = "0";
    streamDesc->capturerInfo_.sourceType = SourceType::SOURCE_TYPE_MIC;

    std::shared_ptr<PipeStreamPropInfo> streamPropInfo = std::make_shared<PipeStreamPropInfo>();
    streamPropInfo->format_ = AudioSampleFormat::SAMPLE_S16LE;
    streamPropInfo->sampleRate_ = 48000;
    streamPropInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_STEREO;
    streamPropInfo->bufferSize_ = 1024;

    std::shared_ptr<AdapterPipeInfo> pipeInfoPtr = std::make_shared<AdapterPipeInfo>();
    pipeInfoPtr->paProp_.lib_ = "test_lib";
    pipeInfoPtr->paProp_.role_ = "test_role";
    pipeInfoPtr->paProp_.moduleName_ = "test_module";
    pipeInfoPtr->name_ = "test_name";
    pipeInfoPtr->role_ = PIPE_ROLE_OUTPUT;
    std::shared_ptr<PolicyAdapterInfo> adapterInfoPtr = std::make_shared<PolicyAdapterInfo>();
    adapterInfoPtr->adapterName = "test_adapter";
    pipeInfoPtr->adapterInfo_ = adapterInfoPtr;
    streamPropInfo->pipeInfo_ = pipeInfoPtr;

    auto pipeInfo = std::make_shared<AudioPipeInfo>();
    auto audioPipeSelector = AudioPipeSelector::GetPipeSelector();
    audioPipeSelector->ConvertStreamDescToPipeInfo(streamDesc, streamPropInfo, *pipeInfo);

    // same format and layout: the pipe is reused, no special-remote reload needed
    EXPECT_TRUE(audioPipeSelector->IsPipeFormatMatch(streamPropInfo, pipeInfo));

    // same format but different layout: must not match, so the reload path stays reachable
    streamPropInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_5POINT1;
    EXPECT_FALSE(audioPipeSelector->IsPipeFormatMatch(streamPropInfo, pipeInfo));

    // pipe with an empty layout string (predates the fill) never matches on this field
    streamPropInfo->channelLayout_ = AudioChannelLayout::CH_LAYOUT_STEREO;
    std::string savedLayout = pipeInfo->moduleInfo_.channelLayout;
    pipeInfo->moduleInfo_.channelLayout = "";
    EXPECT_FALSE(audioPipeSelector->IsPipeFormatMatch(streamPropInfo, pipeInfo));
    pipeInfo->moduleInfo_.channelLayout = savedLayout;
}

/**
 * @tc.name  : GetEcTypeByDevice_UnsupportedOutput_001
 * @tc.type  : FUNC
 * @tc.desc  : Output device not in ecSupportedOutputDevices should not enable EC.
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetEcTypeByDevice_UnsupportedOutput_001, TestSize.Level1)
{
    EXPECT_TRUE(AudioCoreConfigManager::GetInstance().Init(true));
    auto selector = AudioPipeSelector::GetPipeSelector();
    auto inputStream = MakeRecordStream(TEST_SESSION_ID_BASE + 201, SOURCE_TYPE_VOICE_COMMUNICATION,
        DEVICE_TYPE_MIC);
    auto outputStream = MakePlaybackStream(TEST_SESSION_ID_BASE + 202, STREAM_USAGE_VOICE_COMMUNICATION,
        DEVICE_TYPE_BLUETOOTH_A2DP);
    outputStream->streamInfo_.samplingRate = SAMPLE_RATE_48000;
    outputStream->streamInfo_.channels = STEREO;
    outputStream->streamInfo_.format = SAMPLE_S16LE;

    auto outputPipe = MakePipeWithStream(PIPE_ROLE_OUTPUT, 6101, outputStream);
    outputPipe->moduleInfo_.rate = "48000";
    outputPipe->moduleInfo_.format = "s16";
    outputPipe->moduleInfo_.channels = "2";
    selector->pipeManager_->AddAudioPipeInfo(outputPipe);

    auto inputPipe = std::make_shared<AudioPipeInfo>();
    inputPipe->pipeRole_ = PIPE_ROLE_INPUT;
    inputPipe->moduleInfo_.rate = "16000";
    inputPipe->moduleInfo_.format = "s16";
    inputPipe->audioStreamInfo_.samplingRate = SAMPLE_RATE_16000;
    inputPipe->audioStreamInfo_.channels = MONO;
    inputPipe->audioStreamInfo_.format = SAMPLE_S16LE;

    AudioModuleInfo ecModuleInfo;
    selector->ResolveTargetEcModuleInfo(inputStream, inputPipe, ecModuleInfo);
    selector->pipeManager_->RemoveAudioPipeInfo(outputPipe);
    EXPECT_TRUE(ecModuleInfo.ecType.empty());
}

/**
 * @tc.name  : GetEcTypeByDevice_SupportedOutput_001
 * @tc.type  : FUNC
 * @tc.desc  : Output device in ecSupportedOutputDevices should enable EC.
 */
HWTEST_F(AudioPipeSelectorUnitTest, GetEcTypeByDevice_SupportedOutput_001, TestSize.Level1)
{
    EXPECT_TRUE(AudioCoreConfigManager::GetInstance().Init(true));
    auto selector = AudioPipeSelector::GetPipeSelector();
    auto inputStream = MakeRecordStream(TEST_SESSION_ID_BASE + 203, SOURCE_TYPE_VOICE_COMMUNICATION,
        DEVICE_TYPE_MIC);
    auto outputStream = MakePlaybackStream(TEST_SESSION_ID_BASE + 204, STREAM_USAGE_VOICE_COMMUNICATION,
        DEVICE_TYPE_SPEAKER);
    outputStream->streamInfo_.samplingRate = SAMPLE_RATE_48000;
    outputStream->streamInfo_.channels = STEREO;
    outputStream->streamInfo_.format = SAMPLE_S16LE;

    auto outputPipe = MakePipeWithStream(PIPE_ROLE_OUTPUT, 6102, outputStream);
    outputPipe->moduleInfo_.rate = "48000";
    outputPipe->moduleInfo_.format = "s16";
    outputPipe->moduleInfo_.channels = "2";
    selector->pipeManager_->AddAudioPipeInfo(outputPipe);

    auto inputPipe = std::make_shared<AudioPipeInfo>();
    inputPipe->pipeRole_ = PIPE_ROLE_INPUT;
    inputPipe->moduleInfo_.rate = "16000";
    inputPipe->moduleInfo_.format = "s16";
    inputPipe->audioStreamInfo_.samplingRate = SAMPLE_RATE_16000;
    inputPipe->audioStreamInfo_.channels = MONO;
    inputPipe->audioStreamInfo_.format = SAMPLE_S16LE;

    AudioModuleInfo ecModuleInfo;
    selector->ResolveTargetEcModuleInfo(inputStream, inputPipe, ecModuleInfo);
    selector->pipeManager_->RemoveAudioPipeInfo(outputPipe);
    EXPECT_EQ(ecModuleInfo.ecType, std::to_string(EC_TYPE_SAME_ADAPTER));
}

/**
 * @tc.name  : TryOccupyEcForAdapter_AdapterNotInSet_001
 * @tc.type  : FUNC
 * @tc.desc  : Adapter in ecSupportedInputAdapters should apply EC.
 */
HWTEST_F(AudioPipeSelectorUnitTest, TryOccupyEcForAdapter_AdapterNotInSet_001, TestSize.Level1)
{
    EXPECT_TRUE(AudioCoreConfigManager::GetInstance().Init(true));
    auto selector = AudioPipeSelector::GetPipeSelector();
    auto inputStream = MakeRecordStream(TEST_SESSION_ID_BASE + 205, SOURCE_TYPE_VOICE_COMMUNICATION,
        DEVICE_TYPE_MIC);
    auto outputStream = MakePlaybackStream(TEST_SESSION_ID_BASE + 206, STREAM_USAGE_VOICE_COMMUNICATION,
        DEVICE_TYPE_SPEAKER);
    outputStream->streamInfo_.samplingRate = SAMPLE_RATE_48000;
    outputStream->streamInfo_.channels = STEREO;
    outputStream->streamInfo_.format = SAMPLE_S16LE;

    auto outputPipe = MakePipeWithStream(PIPE_ROLE_OUTPUT, 6103, outputStream);
    outputPipe->moduleInfo_.rate = "48000";
    outputPipe->moduleInfo_.format = "s16";
    outputPipe->moduleInfo_.channels = "2";
    selector->pipeManager_->AddAudioPipeInfo(outputPipe);

    auto inputPipe = std::make_shared<AudioPipeInfo>();
    inputPipe->pipeRole_ = PIPE_ROLE_INPUT;
    inputPipe->moduleInfo_.adapterName = "primary";
    inputPipe->moduleInfo_.rate = "16000";
    inputPipe->moduleInfo_.format = "s16";
    inputPipe->audioStreamInfo_.samplingRate = SAMPLE_RATE_16000;
    inputPipe->audioStreamInfo_.channels = MONO;
    inputPipe->audioStreamInfo_.format = SAMPLE_S16LE;

    std::unordered_set<std::string> ecOccupiedAdapters;
    std::unordered_set<std::string> micRefOccupiedAdapters;
    selector->UpdateInputPipeEcAndMicRefByHighestStream(inputStream, inputPipe, ecOccupiedAdapters,
        micRefOccupiedAdapters);
    selector->pipeManager_->RemoveAudioPipeInfo(outputPipe);
    EXPECT_FALSE(inputPipe->moduleInfo_.ecType.empty());
}

/**
 * @tc.name  : TryOccupyEcForAdapter_AdapterInSet_001
 * @tc.type  : FUNC
 * @tc.desc  : Adapter not in ecSupportedInputAdapters should not apply EC.
 */
HWTEST_F(AudioPipeSelectorUnitTest, TryOccupyEcForAdapter_AdapterInSet_001, TestSize.Level1)
{
    EXPECT_TRUE(AudioCoreConfigManager::GetInstance().Init(true));
    auto selector = AudioPipeSelector::GetPipeSelector();
    auto inputStream = MakeRecordStream(TEST_SESSION_ID_BASE + 207, SOURCE_TYPE_VOICE_COMMUNICATION,
        DEVICE_TYPE_MIC);
    auto outputStream = MakePlaybackStream(TEST_SESSION_ID_BASE + 208, STREAM_USAGE_VOICE_COMMUNICATION,
        DEVICE_TYPE_SPEAKER);
    outputStream->streamInfo_.samplingRate = SAMPLE_RATE_48000;
    outputStream->streamInfo_.channels = STEREO;
    outputStream->streamInfo_.format = SAMPLE_S16LE;

    auto outputPipe = MakePipeWithStream(PIPE_ROLE_OUTPUT, 6104, outputStream);
    outputPipe->moduleInfo_.rate = "48000";
    outputPipe->moduleInfo_.format = "s16";
    outputPipe->moduleInfo_.channels = "2";
    selector->pipeManager_->AddAudioPipeInfo(outputPipe);

    auto inputPipe = std::make_shared<AudioPipeInfo>();
    inputPipe->pipeRole_ = PIPE_ROLE_INPUT;
    inputPipe->moduleInfo_.adapterName = ADAPTER_A2DP_TYPE;
    inputPipe->moduleInfo_.rate = "16000";
    inputPipe->moduleInfo_.format = "s16";
    inputPipe->audioStreamInfo_.samplingRate = SAMPLE_RATE_16000;
    inputPipe->audioStreamInfo_.channels = MONO;
    inputPipe->audioStreamInfo_.format = SAMPLE_S16LE;

    std::unordered_set<std::string> ecOccupiedAdapters;
    std::unordered_set<std::string> micRefOccupiedAdapters;
    selector->UpdateInputPipeEcAndMicRefByHighestStream(inputStream, inputPipe, ecOccupiedAdapters,
        micRefOccupiedAdapters);
    selector->pipeManager_->RemoveAudioPipeInfo(outputPipe);
    EXPECT_TRUE(inputPipe->moduleInfo_.ecType.empty());
}

/**
 * @tc.name  : UpdateMicRefModuleInfo_002
 * @tc.type  : FUNC
 * @tc.desc  : When streamDesc is valid with device and shouldOpenMicRef is false,
 *             GetAudioEffectPropertyProxy should be called.
 */
HWTEST_F(AudioPipeSelectorUnitTest, UpdateMicRefModuleInfo_002, TestSize.Level1)
{
    auto selector = AudioPipeSelector::GetPipeSelector();
    AudioModuleInfo moduleInfo;
    moduleInfo.openMicRef = "1";
    moduleInfo.micRefRate = "48000";
    moduleInfo.micRefChannels = "4";
    moduleInfo.micRefFormat = "s16le";

    auto streamDesc = MakeRecordStream(TEST_SESSION_ID_BASE + 200, SOURCE_TYPE_MIC, DEVICE_TYPE_USB_HEADSET);
    ASSERT_NE(streamDesc, nullptr);
    ASSERT_FALSE(streamDesc->newDeviceDescs_.empty());

    selector->UpdateMicRefModuleInfo(streamDesc, false, moduleInfo);
    EXPECT_EQ(moduleInfo.openMicRef, "0");
    EXPECT_TRUE(moduleInfo.micRefRate.empty());
    EXPECT_TRUE(moduleInfo.micRefChannels.empty());
    EXPECT_TRUE(moduleInfo.micRefFormat.empty());
}
} // namespace AudioStandard
} // namespace OHOS
