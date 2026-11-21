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

#include "audio_router_center_unit_test.h"
#include "audio_errors.h"
#include "audio_policy_log.h"
#include "audio_zone_service.h"
#include "audio_scene_manager.h"
#include "audio_stream_collector.h"
#include "audio_device_manager.h"
#include "audio_core_service.h"
#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <thread>
#include <memory>
#include <vector>
using namespace testing::ext;
using namespace testing;
using ::testing::_;
using ::testing::Return;
using ::testing::ByMove;

namespace OHOS {
namespace AudioStandard {

const uint32_t TEST_RETRETURN = 0;

void AudioRouterCenterUnitTest::SetUpTestCase(void) {}
void AudioRouterCenterUnitTest::TearDownTestCase(void) {}
void AudioRouterCenterUnitTest::SetUp(void) {}
void AudioRouterCenterUnitTest::TearDown(void) {}

/**
 * @tc.name  : Test StreamFilterRouter.
 * @tc.number: AudioRouterCenter_001
 * @tc.desc  : Test NeedSkipSelectAudioOutputDeviceRefined interface.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_001, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> descs;
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>();
    EXPECT_FALSE(audioRouterCenter.NeedSkipSelectAudioOutputDeviceRefined(STREAM_USAGE_INVALID, descs));

    AudioPolicyManagerFactory::GetAudioPolicyManager().SetRingerMode(RINGER_MODE_VIBRATE);
    EXPECT_FALSE(audioRouterCenter.NeedSkipSelectAudioOutputDeviceRefined(STREAM_USAGE_INVALID, descs));
    EXPECT_FALSE(audioRouterCenter.NeedSkipSelectAudioOutputDeviceRefined(STREAM_USAGE_ALARM, descs));

    descs.push_back(std::move(desc));
    descs.front()->deviceType_ = DEVICE_TYPE_SPEAKER;
    EXPECT_FALSE(audioRouterCenter.NeedSkipSelectAudioOutputDeviceRefined(STREAM_USAGE_ALARM, descs));

    descs.front()->deviceType_ = DEVICE_TYPE_BLUETOOTH_SCO;
    EXPECT_TRUE(audioRouterCenter.NeedSkipSelectAudioOutputDeviceRefined(STREAM_USAGE_ALARM, descs));
}

/**
 * @tc.name  : Test StreamFilterRouter.
 * @tc.number: AudioRouterCenter_003
 * @tc.desc  : Test FetchOutputDevices interface.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_003, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> descs;
    FetchDeviceInfo info = { STREAM_USAGE_ALARM, 0, ""};
    descs = audioRouterCenter.FetchOutputDevices(info);
    EXPECT_EQ(descs.size(), 1);
    std::shared_ptr<AudioPolicyServerHandler> handler = std::make_shared<AudioPolicyServerHandler>();
    std::shared_ptr<AudioInterruptService> interruptService = std::make_shared<AudioInterruptService>();
    AudioZoneService::GetInstance().Init(handler, interruptService);
    AudioZoneContext context;
    int32_t zoneId = AudioZoneService::GetInstance().CreateAudioZone("1", context, 0);
    AudioZoneService::GetInstance().AddUidToAudioZone(zoneId, 1);
    info = { STREAM_USAGE_ALARM, 1, ""};
    descs = audioRouterCenter.FetchOutputDevices(info);
    EXPECT_EQ(descs.size(), 1);
}

/**
 * @tc.name  : Test StreamFilterRouter.
 * @tc.number: AudioRouterCenter_004
 * @tc.desc  : Test IsConfigRouterStrategy interface.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_004, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;
    EXPECT_TRUE(audioRouterCenter.IsConfigRouterStrategy(SOURCE_TYPE_MIC));
    EXPECT_TRUE(audioRouterCenter.IsConfigRouterStrategy(SOURCE_TYPE_VOICE_COMMUNICATION));
    EXPECT_TRUE(audioRouterCenter.IsConfigRouterStrategy(SOURCE_TYPE_VOICE_MESSAGE));
    EXPECT_FALSE(audioRouterCenter.IsConfigRouterStrategy(SOURCE_TYPE_INVALID));
}

/**
 * @tc.name  : Test IsMediaFollowCallStrategy.
 * @tc.number: AudioRouterCenter_005
 * @tc.desc  : Test IsMediaFollowCallStrategy interface.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_005, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;

    EXPECT_TRUE(audioRouterCenter.IsMediaFollowCallStrategy(AUDIO_SCENE_PHONE_CALL));
    EXPECT_TRUE(audioRouterCenter.IsMediaFollowCallStrategy(AUDIO_SCENE_PHONE_CHAT));
    EXPECT_FALSE(audioRouterCenter.IsMediaFollowCallStrategy(AUDIO_SCENE_RINGING));
    EXPECT_FALSE(audioRouterCenter.IsMediaFollowCallStrategy(AUDIO_SCENE_VOICE_RINGING));
    EXPECT_FALSE(audioRouterCenter.IsMediaFollowCallStrategy(AUDIO_SCENE_DEFAULT));
}

/**
 * @tc.name  : Test IsConfigRouterStrategy.
 * @tc.number: AudioRouterCenter_006
 * @tc.desc  : Test IsConfigRouterStrategy interface.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_006, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;
    SourceType type = SOURCE_TYPE_MIC;
    EXPECT_TRUE(audioRouterCenter.IsConfigRouterStrategy(type));
    type = SOURCE_TYPE_VOICE_COMMUNICATION;
    EXPECT_TRUE(audioRouterCenter.IsConfigRouterStrategy(type));
    type = SOURCE_TYPE_VOICE_MESSAGE;
    EXPECT_TRUE(audioRouterCenter.IsConfigRouterStrategy(type));
    type = SOURCE_TYPE_INVALID;
    EXPECT_FALSE(audioRouterCenter.IsConfigRouterStrategy(type));
}

/**
 * @tc.name  : Test HasScoDevice.
 * @tc.number: AudioRouterCenter_007
 * @tc.desc  : Test HasScoDevice interface.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_007, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;

    EXPECT_FALSE(audioRouterCenter.HasScoDevice());

    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_SCO, DeviceRole::OUTPUT_DEVICE);
    AudioDeviceManager::GetAudioDeviceManager().commRenderPrivacyDevices_.push_back(desc);
    EXPECT_TRUE(audioRouterCenter.HasScoDevice());
}

/**
 * @tc.name  : Test HasScoDevice.
 * @tc.number: AudioRouterCenter_008
 * @tc.desc  : Test HasScoDevice interface.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_008, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;

    AudioDeviceManager::GetAudioDeviceManager().commRenderPrivacyDevices_.clear();
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_NEARLINK, DeviceRole::OUTPUT_DEVICE);
    AudioDeviceManager::GetAudioDeviceManager().commRenderPrivacyDevices_.push_back(desc);
    EXPECT_TRUE(audioRouterCenter.HasScoDevice());
}

/**
 * @tc.name  : Test HasScoDevice.
 * @tc.number: AudioRouterCenter_009
 * @tc.desc  : Test HasScoDevice interface.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_009, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;

    AudioDeviceManager::GetAudioDeviceManager().commRenderPrivacyDevices_.clear();
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_BLUETOOTH_SCO, DeviceRole::OUTPUT_DEVICE);
    AudioDeviceManager::GetAudioDeviceManager().commRenderPublicDevices_.push_back(desc);
    EXPECT_FALSE(audioRouterCenter.HasScoDevice());
    desc->deviceCategory_ = BT_CAR;
    EXPECT_TRUE(audioRouterCenter.HasScoDevice());
}

/**
 * @tc.name  : Test HasScoDevice.
 * @tc.number: AudioRouterCenter_010
 * @tc.desc  : Test HasScoDevice interface.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_010, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;

    AudioDeviceManager::GetAudioDeviceManager().commRenderPublicDevices_.clear();
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(
        DeviceType::DEVICE_TYPE_NEARLINK, DeviceRole::OUTPUT_DEVICE);
    AudioDeviceManager::GetAudioDeviceManager().commRenderPublicDevices_.push_back(desc);
    EXPECT_FALSE(audioRouterCenter.HasScoDevice());
    desc->deviceCategory_ = BT_CAR;
    EXPECT_TRUE(audioRouterCenter.HasScoDevice());
}

class MockStandardAudioRoutingManagerListener : public StandardAudioRoutingManagerListenerStub {
public:
    MockStandardAudioRoutingManagerListener() {};
    virtual ~MockStandardAudioRoutingManagerListener() {};

    MOCK_METHOD(int32_t, OnAudioDupDeviceRefined, (std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs,
        const FetchDeviceInfo &fetchDeviceInfo), (override));
    MOCK_METHOD(int32_t, OnAudioOutputDeviceRefined, (std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs,
        const FetchDeviceInfo &fetchDeviceInfo), (override));
    MOCK_METHOD(int32_t, OnAudioInputDeviceRefined, (std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs,
        int32_t routerType, int32_t sourceType, int32_t clientUid, int32_t audioPipeType), (override));
    MOCK_METHOD(int32_t, GetSplitInfoRefined, (std::string &splitInfo), (override));
    MOCK_METHOD(int32_t, OnDistributedOutputChange, (bool isRemote), (override));
    MOCK_METHOD(int32_t, OnDistributedRoutingRoleChange,
        (const std::shared_ptr<AudioDeviceDescriptor> &descriptor, int32_t type), (override));
    MOCK_METHOD(int32_t, OnDistributedServiceOnline, (), (override));
    MOCK_METHOD(int32_t, SetSplitModeReadyRefined, (), (override));
};

/**
 * @tc.name  : Test FetchDupDevice.
 * @tc.number: FetchDupDevices_001
 * @tc.desc  : Test FetchDupDevices interface.
 */
HWTEST(AudioRouterCenterUnitTest, FetchDupDevices_001, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    FetchDeviceInfo fetchDeviceInfo = {};
    fetchDeviceInfo.streamUsage = STREAM_USAGE_MUSIC;
    fetchDeviceInfo.clientUID = 1000;
    fetchDeviceInfo.routerType = ROUTER_TYPE_DEFAULT;
    fetchDeviceInfo.caller = "caller";
    auto result = audioRouterCenter.FetchDupDevices(fetchDeviceInfo);

    EXPECT_EQ(result.size(), 0);
}

/**
 * @tc.name  : Test FetchDupDevice.
 * @tc.number: FetchDupDevices_002
 * @tc.desc  : Test FetchDupDevices interface.
 */
HWTEST(AudioRouterCenterUnitTest, FetchDupDevices_002, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;
    MockStandardAudioRoutingManagerListener mockCallback;
    audioRouterCenter.audioDeviceRefinerCb_ = &mockCallback;

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> expectDescs;
    std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>();
    desc->deviceType_ = DEVICE_TYPE_SPEAKER;
    expectDescs.push_back(desc);

    EXPECT_CALL(mockCallback, OnAudioDupDeviceRefined(_, _))
        .Times(1)
        .WillOnce(Invoke([&](std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs,
        const FetchDeviceInfo &fetchDeviceInfo) -> int32_t {
            descs = expectDescs;

            return 0;
        }));

    FetchDeviceInfo fetchDeviceInfo = {};
    fetchDeviceInfo.streamUsage = STREAM_USAGE_MUSIC;
    fetchDeviceInfo.clientUID = 1000;
    fetchDeviceInfo.routerType = ROUTER_TYPE_DEFAULT;
    fetchDeviceInfo.caller = "caller";
    auto result = audioRouterCenter.FetchDupDevices(fetchDeviceInfo);

    EXPECT_EQ(result, expectDescs);
}


/**
 * @tc.name  : Test FetchRingRenderDevices.
 * @tc.number: FetchRingRenderDevices_001
 * @tc.desc  : Test FetchRingRenderDevices interface.
 */
HWTEST(AudioRouterCenterUnitTest, FetchRingRenderDevices_001, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;
    AudioDeviceManager::GetAudioDeviceManager().commRenderPublicDevices_.clear();
    StreamUsage streamUsage = STREAM_USAGE_RINGTONE;
    int32_t clientUID = 1000;
    RouterType routerType;
    auto result = audioRouterCenter.FetchRingRenderDevices(streamUsage, clientUID, routerType);
    EXPECT_EQ(result.front()->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchVoiceMessageCaptureDevice.
 * @tc.number: FetchVoiceMessageCaptureDevice_001
 * @tc.desc  : Test FetchVoiceMessageCaptureDevice interface.
 */
HWTEST(AudioRouterCenterUnitTest, FetchVoiceMessageCaptureDevice_001, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;
    SourceType sourceType = SOURCE_TYPE_MIC;
    int32_t clientUID = 1000;
    RouterType routerType;
    uint32_t sessionID = 123;
    auto result = audioRouterCenter.FetchVoiceMessageCaptureDevice(sourceType, clientUID, routerType, sessionID);
    EXPECT_NE(result, nullptr);
}

/**
 * @tc.name  : Test SetAudioDeviceRefinerCallback.
 * @tc.number: SetAudioDeviceRefinerCallback_001
 * @tc.desc  : Test SetAudioDeviceRefinerCallback interface.
 */
HWTEST(AudioRouterCenterUnitTest, SetAudioDeviceRefinerCallback_001, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;
    sptr<IRemoteObject> object = nullptr;
    int32_t ret = audioRouterCenter.SetAudioDeviceRefinerCallback(object);
    EXPECT_EQ(ret, ERROR);
}

/**
 * @tc.name  : Test SetAudioDeviceRefinerCallback.
 * @tc.number: SetAudioDeviceRefinerCallback_002
 * @tc.desc  : Test SetAudioDeviceRefinerCallback interface.
 */
HWTEST(AudioRouterCenterUnitTest, SetAudioDeviceRefinerCallback_002, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;
    sptr<MockStandardAudioRoutingManagerListener> cb = new(std::nothrow) MockStandardAudioRoutingManagerListener();
    ASSERT_NE(cb, nullptr);
    sptr<IRemoteObject> object = cb->AsObject();
    int32_t ret = audioRouterCenter.SetAudioDeviceRefinerCallback(object);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test SetAudioDeviceRefinerCallback.
 * @tc.number: SetAudioDeviceRefinerCallback_003
 * @tc.desc  : Test SetAudioDeviceRefinerCallback interface.
 */
HWTEST(AudioRouterCenterUnitTest, SetAudioDeviceRefinerCallback_003, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;
    auto coreService = AudioCoreService::GetCoreService();
    ASSERT_NE(coreService, nullptr);
    coreService->Init();
    auto &listener = coreService->deviceStatusListener_;
    ASSERT_NE(listener, nullptr);
    listener->OnDistributedServiceStatusChanged(true);
    sptr<MockStandardAudioRoutingManagerListener> cb = new(std::nothrow) MockStandardAudioRoutingManagerListener();
    ASSERT_NE(cb, nullptr);
    sptr<IRemoteObject> object = cb->AsObject();
    int32_t ret = audioRouterCenter.SetAudioDeviceRefinerCallback(object);
    EXPECT_EQ(ret, SUCCESS);
}

class MockRouter : public RouterBase {
public:
    RouterType routerType_ = ROUTER_TYPE_NONE;
    std::shared_ptr<AudioDeviceDescriptor> mediaRenderRet_;
    std::shared_ptr<AudioDeviceDescriptor> callRenderRet_;
    std::shared_ptr<AudioDeviceDescriptor> callCaptureRet_;
    std::shared_ptr<AudioDeviceDescriptor> recordCaptureRet_;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> ringRenderRet_;

    MockRouter(RouterType type = ROUTER_TYPE_DEFAULT,
        std::shared_ptr<AudioDeviceDescriptor> mediaRenderRet = nullptr,
        std::shared_ptr<AudioDeviceDescriptor> callRenderRet = nullptr,
        std::shared_ptr<AudioDeviceDescriptor> callCaptureRet = nullptr,
        std::shared_ptr<AudioDeviceDescriptor> recordCaptureRet = nullptr,
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> ringRenderRet = {})
        : routerType_(type),
          mediaRenderRet_(std::move(mediaRenderRet)),
          callRenderRet_(std::move(callRenderRet)),
          callCaptureRet_(std::move(callCaptureRet)),
          recordCaptureRet_(std::move(recordCaptureRet)),
          ringRenderRet_(std::move(ringRenderRet)) {}

    std::shared_ptr<AudioDeviceDescriptor> GetMediaRenderDevice(StreamUsage, int32_t, const uint32_t) override
    {
        return mediaRenderRet_;
    }

    std::shared_ptr<AudioDeviceDescriptor> GetCallRenderDevice(StreamUsage, int32_t, const uint32_t) override
    {
        return callRenderRet_;
    }

    std::shared_ptr<AudioDeviceDescriptor> GetCallCaptureDevice(SourceType, int32_t, const uint32_t) override
    {
        return callCaptureRet_;
    }

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> GetRingRenderDevices(StreamUsage, int32_t) override
    {
        if (!ringRenderRet_.empty()) {
            return ringRenderRet_;
        }
        if (mediaRenderRet_) {
            return {mediaRenderRet_};
        }
        return {};
    }

    std::shared_ptr<AudioDeviceDescriptor> GetRecordCaptureDevice(SourceType, int32_t, const uint32_t) override
    {
        return recordCaptureRet_;
    }

    std::shared_ptr<AudioDeviceDescriptor> GetToneRenderDevice(StreamUsage, int32_t) override
    {
        return std::shared_ptr<AudioDeviceDescriptor>();
    }

    RouterType GetRouterType() override
    {
        return routerType_;
    }
};

/**
 * @tc.name  : Test FetchMediaRenderDevice.
 * @tc.number: FetchMediaRenderDevice_001
 * @tc.desc  : Test FetchMediaRenderDevice interface when desc is nullptr.
 */
HWTEST(AudioRouterCenterUnitTest, FetchMediaRenderDevice_desc_nullptr, TestSize.Level1)
{
    AudioRouterCenter center;
    center.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchMediaRenderDevice(STREAM_USAGE_MEDIA, 123, rtype, {ROUTER_TYPE_STREAM_FILTER});
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
    EXPECT_EQ(rtype, ROUTER_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchMediaRenderDevice.
 * @tc.number: FetchMediaRenderDevice_002
 * @tc.desc  : Test FetchMediaRenderDevice interface when desc->deviceType_ is DEVICE_TYPE_NONE.
 */
HWTEST(AudioRouterCenterUnitTest, FetchMediaRenderDevice_deviceType_NONE, TestSize.Level1)
{
    AudioRouterCenter center;
    auto invalidDesc = std::make_shared<AudioDeviceDescriptor>();
    invalidDesc->deviceType_ = DEVICE_TYPE_NONE;
    center.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, invalidDesc));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchMediaRenderDevice(STREAM_USAGE_MEDIA, 123, rtype, {ROUTER_TYPE_STREAM_FILTER});
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
    EXPECT_EQ(rtype, ROUTER_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchMediaRenderDevice.
 * @tc.number: FetchMediaRenderDevice_003
 * @tc.desc  : Test FetchMediaRenderDevice interface when desc->deviceType_ is valid.
 */
HWTEST(AudioRouterCenterUnitTest, FetchMediaRenderDevice_deviceType_valid, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    center.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, validDesc));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchMediaRenderDevice(STREAM_USAGE_MEDIA, 123, rtype, {ROUTER_TYPE_STREAM_FILTER});
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result, validDesc);
    EXPECT_EQ(rtype, ROUTER_TYPE_DEFAULT);
}

/**
 * @tc.name  : Test FetchMediaRenderDevice.
 * @tc.number: FetchMediaRenderDevice_004
 * @tc.desc  : Test FetchMediaRenderDevice interface when routerType == bypassType.
 */
HWTEST(AudioRouterCenterUnitTest, FetchMediaRenderDevice_bypassType_skip, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    center.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_STREAM_FILTER, validDesc));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchMediaRenderDevice(STREAM_USAGE_MEDIA, 123, rtype, {ROUTER_TYPE_STREAM_FILTER});
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
    EXPECT_EQ(rtype, ROUTER_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchCallRenderDevice.
 * @tc.number: FetchCallRenderDevice_001
 * @tc.desc  : Test FetchCallRenderDevice interface when desc is nullptr.
 */
HWTEST(AudioRouterCenterUnitTest, FetchCallRenderDevice_desc_nullptr, TestSize.Level1)
{
    AudioRouterCenter center;
    center.callRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchCallRenderDevice(STREAM_USAGE_MEDIA, 123,
        rtype, ROUTER_TYPE_STREAM_FILTER, ROUTER_TYPE_PACKAGE_FILTER);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
    EXPECT_EQ(rtype, ROUTER_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchCallRenderDevice.
 * @tc.number: FetchCallRenderDevice_002
 * @tc.desc  : Test FetchCallRenderDevice interface when desc->deviceType_ is DEVICE_TYPE_NONE.
 */
HWTEST(AudioRouterCenterUnitTest, FetchCallRenderDevice_deviceType_NONE, TestSize.Level1)
{
    AudioRouterCenter center;
    auto invalidDesc = std::make_shared<AudioDeviceDescriptor>();
    invalidDesc->deviceType_ = DEVICE_TYPE_NONE;
    center.callRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, invalidDesc));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchCallRenderDevice(STREAM_USAGE_MEDIA, 123,
        rtype, ROUTER_TYPE_STREAM_FILTER, ROUTER_TYPE_PACKAGE_FILTER);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
    EXPECT_EQ(rtype, ROUTER_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchCallRenderDevice.
 * @tc.number: FetchCallRenderDevice_003
 * @tc.desc  : Test FetchCallRenderDevice interface when desc->deviceType_ is valid.
 */
HWTEST(AudioRouterCenterUnitTest, FetchCallRenderDevice_deviceType_valid, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    center.callRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, validDesc));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchCallRenderDevice(STREAM_USAGE_MEDIA, 123,
        rtype, ROUTER_TYPE_STREAM_FILTER, ROUTER_TYPE_PACKAGE_FILTER);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result, validDesc);
    EXPECT_EQ(rtype, ROUTER_TYPE_DEFAULT);
}

/**
 * @tc.name  : Test FetchCallRenderDevice.
 * @tc.number: FetchCallRenderDevice_004
 * @tc.desc  : Test FetchCallRenderDevice interface when routerType == bypassType.
 */
HWTEST(AudioRouterCenterUnitTest, FetchCallRenderDevice_bypassType_skip, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    center.callRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_STREAM_FILTER, nullptr, validDesc));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchCallRenderDevice(STREAM_USAGE_MEDIA, 123,
        rtype, ROUTER_TYPE_STREAM_FILTER, ROUTER_TYPE_PACKAGE_FILTER);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
    EXPECT_EQ(rtype, ROUTER_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchCallCaptureDevice.
 * @tc.number: FetchCallCaptureDevice_001
 * @tc.desc  : Test FetchCallCaptureDevice interface when desc is nullptr.
 */
HWTEST(AudioRouterCenterUnitTest, FetchCallCaptureDevice_desc_nullptr, TestSize.Level1)
{
    AudioRouterCenter center;
    center.callCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchCallCaptureDevice(SOURCE_TYPE_MIC, 123, rtype, 0);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
    EXPECT_EQ(rtype, ROUTER_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchCallCaptureDevice.
 * @tc.number: FetchCallCaptureDevice_002
 * @tc.desc  : Test FetchCallCaptureDevice interface when desc->deviceType_ is DEVICE_TYPE_NONE.
 */
HWTEST(AudioRouterCenterUnitTest, FetchCallCaptureDevice_deviceType_NONE, TestSize.Level1)
{
    AudioRouterCenter center;
    auto invalidDesc = std::make_shared<AudioDeviceDescriptor>();
    invalidDesc->deviceType_ = DEVICE_TYPE_NONE;
    center.callCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, invalidDesc));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchCallCaptureDevice(SOURCE_TYPE_MIC, 123, rtype, 0);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
    EXPECT_EQ(rtype, ROUTER_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchCallCaptureDevice.
 * @tc.number: FetchCallCaptureDevice_003
 * @tc.desc  : Test FetchCallCaptureDevice interface when desc->deviceType_ is valid.
 */
HWTEST(AudioRouterCenterUnitTest, FetchCallCaptureDevice_deviceType_valid, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    center.callCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, validDesc));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchCallCaptureDevice(SOURCE_TYPE_MIC, 123, rtype, 0);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result, validDesc);
    EXPECT_EQ(rtype, ROUTER_TYPE_DEFAULT);
}

/**
 * @tc.name  : Test FetchVoiceMessageCaptureDevice.
 * @tc.number: FetchVoiceMessageCaptureDevice_001
 * @tc.desc  : Test FetchVoiceMessageCaptureDevice interface when desc is nullptr.
 */
HWTEST(AudioRouterCenterUnitTest, FetchVoiceMessageCaptureDevice_desc_nullptr, TestSize.Level1)
{
    AudioRouterCenter center;
    center.voiceMessageRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, nullptr));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchVoiceMessageCaptureDevice(SOURCE_TYPE_MIC, 123, rtype, 0);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
    EXPECT_EQ(rtype, ROUTER_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchVoiceMessageCaptureDevice.
 * @tc.number: FetchVoiceMessageCaptureDevice_002
 * @tc.desc  : Test FetchVoiceMessageCaptureDevice interface when desc->deviceType_ is DEVICE_TYPE_NONE.
 */
HWTEST(AudioRouterCenterUnitTest, FetchVoiceMessageCaptureDevice_deviceType_NONE, TestSize.Level1)
{
    AudioRouterCenter center;
    auto invalidDesc = std::make_shared<AudioDeviceDescriptor>();
    invalidDesc->deviceType_ = DEVICE_TYPE_NONE;
    center.voiceMessageRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, invalidDesc));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchVoiceMessageCaptureDevice(SOURCE_TYPE_MIC, 123, rtype, 0);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
    EXPECT_EQ(rtype, ROUTER_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchVoiceMessageCaptureDevice.
 * @tc.number: FetchVoiceMessageCaptureDevice_003
 * @tc.desc  : Test FetchVoiceMessageCaptureDevice interface when desc->deviceType_ is valid.
 */
HWTEST(AudioRouterCenterUnitTest, FetchVoiceMessageCaptureDevice_deviceType_valid, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    center.voiceMessageRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, validDesc));
    RouterType rtype = ROUTER_TYPE_NONE;
    auto result = center.FetchVoiceMessageCaptureDevice(SOURCE_TYPE_MIC, 123, rtype, 0);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result, validDesc);
    EXPECT_EQ(rtype, ROUTER_TYPE_DEFAULT);
}

/**
 * @tc.name  : Test GetBypassWithSco.
 * @tc.number: GetBypassWithSco_001
 * @tc.desc  : Test GetBypassWithSco interface when desc->deviceType_ is valid.
 */
HWTEST(AudioRouterCenterUnitTest, GetBypassWithSco_001, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    center.voiceMessageRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, validDesc));
    RouterType rtype = ROUTER_TYPE_NONE;
    AudioScene audioScene = AUDIO_SCENE_DEFAULT;
    auto result = center.GetBypassWithSco(audioScene);
    EXPECT_EQ(result, TEST_RETRETURN);
}

/**
 * @tc.name  : Test MediaFollowRingStrategy.
 * @tc.number: AudioRouterCenter_011
 * @tc.desc  : Test MEDIA stream follows RINGTONE device, audio scene is RINGING.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_011, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> speakerDevice = std::make_shared<AudioDeviceDescriptor>();
    speakerDevice->deviceType_ = DEVICE_TYPE_SPEAKER;
    speakerDevice->deviceId_ = 100;
    
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> ringDevices;
    ringDevices.push_back(speakerDevice);

    auto mockRingRouter = std::make_unique<MockRouter>(
        ROUTER_TYPE_DEFAULT,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        ringDevices
    );
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.ringRenderRouters_.clear();
    audioRouterCenter.ringRenderRouters_.emplace_back(std::move(mockRingRouter));

    AudioSceneManager &audioSceneManager = AudioSceneManager::GetInstance();
    audioSceneManager.audioScene_ = AUDIO_SCENE_RINGING;
    audioSceneManager.lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_DEFAULT;
    info.caller = "test_caller";
    info.privacyType = PRIVACY_TYPE_PUBLIC;

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result =
        audioRouterCenter.FetchOutputDevicesInner(info);
    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_SPEAKER);
    EXPECT_EQ(result[0]->deviceId_, 100);
}

/**
 * @tc.name  : Test MediaFollowRingStrategy.
 * @tc.number: AudioRouterCenter_012
 * @tc.desc  : Test MEDIA stream falls back to dafault media device when device is invalid.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_012, TestSize.Level1)
{
    auto mediaDevice = std::make_shared<AudioDeviceDescriptor>();
    mediaDevice->deviceType_ = DEVICE_TYPE_SPEAKER;
    mediaDevice->deviceId_ = 200;
    
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> emptyRingDevices;

    auto mockRingRouter = std::make_unique<MockRouter>(
        ROUTER_TYPE_DEFAULT,
        mediaDevice,
        nullptr,
        nullptr,
        nullptr,
        emptyRingDevices
    );
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.ringRenderRouters_.clear();
    audioRouterCenter.ringRenderRouters_.emplace_back(std::move(mockRingRouter));
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager &audioSceneManager = AudioSceneManager::GetInstance();
    audioSceneManager.audioScene_ = AUDIO_SCENE_RINGING;
    audioSceneManager.lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_DEFAULT;
    info.caller = "test_caller";
    info.privacyType = PRIVACY_TYPE_PUBLIC;

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result =
        audioRouterCenter.FetchOutputDevicesInner(info);
    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_SPEAKER);
    EXPECT_EQ(result[0]->deviceId_, 200);
}

/**
 * @tc.name  : Test MediaFollowRingStrategy.
 * @tc.number: AudioRouterCenter_013
 * @tc.desc  : Test MEDIA stream follows VOICE_RINGTONE device, audio scene is VOICE_RINGING.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_013, TestSize.Level1)
{
    std::shared_ptr<AudioDeviceDescriptor> speakerDevice = std::make_shared<AudioDeviceDescriptor>();
    speakerDevice->deviceType_ = DEVICE_TYPE_SPEAKER;
    speakerDevice->deviceId_ = 101;
    
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> ringDevices;
    ringDevices.push_back(speakerDevice);

    auto mockRingRouter = std::make_unique<MockRouter>(
        ROUTER_TYPE_DEFAULT,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        ringDevices
    );
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.ringRenderRouters_.clear();
    audioRouterCenter.ringRenderRouters_.emplace_back(std::move(mockRingRouter));

    AudioSceneManager &audioSceneManager = AudioSceneManager::GetInstance();
    audioSceneManager.audioScene_ = AUDIO_SCENE_VOICE_RINGING;
    audioSceneManager.lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_DEFAULT;
    info.caller = "test_caller";
    info.privacyType = PRIVACY_TYPE_PUBLIC;

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result =
        audioRouterCenter.FetchOutputDevicesInner(info);
    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_SPEAKER);
    EXPECT_EQ(result[0]->deviceId_, 101);
}

/**
 * @tc.name  : Test MediaFollowRingStrategy.
 * @tc.number: AudioRouterCenter_014
 * @tc.desc  : Test MEDIA stream falls back to dafault media device when device is invalid.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_014, TestSize.Level1)
{
    auto mediaDevice = std::make_shared<AudioDeviceDescriptor>();
    mediaDevice->deviceType_ = DEVICE_TYPE_SPEAKER;
    mediaDevice->deviceId_ = 300;
    
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> emptyRingDevices;

    auto mockRingRouter = std::make_unique<MockRouter>(
        ROUTER_TYPE_DEFAULT,
        mediaDevice,
        nullptr,
        nullptr,
        nullptr,
        emptyRingDevices
    );
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.ringRenderRouters_.clear();
    audioRouterCenter.ringRenderRouters_.emplace_back(std::move(mockRingRouter));
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager &audioSceneManager = AudioSceneManager::GetInstance();
    audioSceneManager.audioScene_ = AUDIO_SCENE_VOICE_RINGING;
    audioSceneManager.lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_DEFAULT;
    info.caller = "test_caller";
    info.privacyType = PRIVACY_TYPE_PUBLIC;

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result =
        audioRouterCenter.FetchOutputDevicesInner(info);
    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_SPEAKER);
    EXPECT_EQ(result[0]->deviceId_, 300);
}

/**
 * @tc.name  : Test MediaFollowRingStrategy.
 * @tc.number: AudioRouterCenter_015
 * @tc.desc  : Verify that Ringing scene not tigger media follow call strategy.
 */
HWTEST(AudioRouterCenterUnitTest, AudioRouterCenter_015, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;
    
    EXPECT_FALSE(audioRouterCenter.IsMediaFollowCallStrategy(AUDIO_SCENE_RINGING));
    EXPECT_FALSE(audioRouterCenter.IsMediaFollowCallStrategy(AUDIO_SCENE_VOICE_RINGING));
    EXPECT_TRUE(audioRouterCenter.IsMediaFollowCallStrategy(AUDIO_SCENE_PHONE_CALL));
    EXPECT_TRUE(audioRouterCenter.IsMediaFollowCallStrategy(AUDIO_SCENE_PHONE_CHAT));
}

/**
 * @tc.name  : Test IsWirelessPrivacyDevice.
 * @tc.number: IsWirelessPrivacyDevice_001
 * @tc.desc  : Verify that IsWirelessPrivacyDevice returns correct value for different device types and categories.
 */
HWTEST(AudioRouterCenterUnitTest, IsWirelessPrivacyDevice_001, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;

    auto desc1 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    desc1->deviceCategory_ = BT_HEADPHONE;
    EXPECT_TRUE(audioRouterCenter.IsWirelessPrivacyDevice(desc1));

    auto desc2 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    desc2->deviceCategory_ = BT_GLASSES;
    EXPECT_TRUE(audioRouterCenter.IsWirelessPrivacyDevice(desc2));

    auto desc3 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    desc3->deviceCategory_ = CATEGORY_DEFAULT;
    EXPECT_FALSE(audioRouterCenter.IsWirelessPrivacyDevice(desc3));

    auto desc4 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    desc4->deviceCategory_ = BT_HEADPHONE;
    EXPECT_TRUE(audioRouterCenter.IsWirelessPrivacyDevice(desc4));

    auto desc5 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    desc5->deviceCategory_ = BT_GLASSES;
    EXPECT_TRUE(audioRouterCenter.IsWirelessPrivacyDevice(desc5));

    auto desc6 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    desc6->deviceCategory_ = CATEGORY_DEFAULT;
    EXPECT_FALSE(audioRouterCenter.IsWirelessPrivacyDevice(desc6));

    auto desc7 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    desc7->deviceCategory_ = BT_HEADPHONE;
    EXPECT_FALSE(audioRouterCenter.IsWirelessPrivacyDevice(desc7));
}

/**
 * @tc.name  : Test IsVehicleDevice.
 * @tc.number: IsVehicleDevice_001
 * @tc.desc  : Verify that IsVehicleDevice returns correct value for different device types and categories.
 */
HWTEST(AudioRouterCenterUnitTest, IsVehicleDevice_001, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;

    auto desc1 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    desc1->deviceCategory_ = BT_CAR;
    EXPECT_TRUE(audioRouterCenter.IsVehicleDevice(desc1));

    auto desc2 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    desc2->deviceCategory_ = BT_HEADPHONE;
    EXPECT_FALSE(audioRouterCenter.IsVehicleDevice(desc2));

    auto desc3 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    desc3->deviceCategory_ = BT_CAR;
    EXPECT_TRUE(audioRouterCenter.IsVehicleDevice(desc3));

    auto desc4 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    desc4->deviceCategory_ = BT_HEADPHONE;
    EXPECT_FALSE(audioRouterCenter.IsVehicleDevice(desc4));

    auto desc5 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    desc5->deviceCategory_ = BT_CAR;
    EXPECT_FALSE(audioRouterCenter.IsVehicleDevice(desc5));
}

/**
 * @tc.name  : Test IsBlockedDeviceForTransferCall.
 * @tc.number: IsBlockedDeviceForTransferCall_001
 * @tc.desc  : Verify that IsBlockedDeviceForTransferCall blocks BT SCO, A2DP, Nearlink, remote devices.
 */
HWTEST(AudioRouterCenterUnitTest, IsBlockedDeviceForTransferCall_001, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;

    EXPECT_FALSE(audioRouterCenter.IsBlockedDeviceForTransferCall(nullptr));

    auto scoDesc = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_SCO, OUTPUT_DEVICE);
    EXPECT_TRUE(audioRouterCenter.IsBlockedDeviceForTransferCall(scoDesc));

    auto a2dpDesc = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    EXPECT_TRUE(audioRouterCenter.IsBlockedDeviceForTransferCall(a2dpDesc));

    auto nearlinkDesc = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    EXPECT_TRUE(audioRouterCenter.IsBlockedDeviceForTransferCall(nearlinkDesc));

    auto remoteCastDesc = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_REMOTE_CAST, OUTPUT_DEVICE);
    EXPECT_TRUE(audioRouterCenter.IsBlockedDeviceForTransferCall(remoteCastDesc));

    auto remoteDesc = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    remoteDesc->networkId_ = "remote_network_id";
    EXPECT_TRUE(audioRouterCenter.IsBlockedDeviceForTransferCall(remoteDesc));

    auto localSpeakerDesc = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    localSpeakerDesc->networkId_ = LOCAL_NETWORK_ID;
    EXPECT_FALSE(audioRouterCenter.IsBlockedDeviceForTransferCall(localSpeakerDesc));

    auto wiredDesc = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_WIRED_HEADSET, OUTPUT_DEVICE);
    wiredDesc->networkId_ = LOCAL_NETWORK_ID;
    EXPECT_FALSE(audioRouterCenter.IsBlockedDeviceForTransferCall(wiredDesc));

    auto usbDesc = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_USB_ARM_HEADSET, OUTPUT_DEVICE);
    usbDesc->networkId_ = LOCAL_NETWORK_ID;
    EXPECT_FALSE(audioRouterCenter.IsBlockedDeviceForTransferCall(usbDesc));
}

/**
 * @tc.name  : Test FetchMediaOutputDevices.
 * @tc.number: FetchMediaOutputDevices_001
 * @tc.desc  : Test FetchMediaOutputDevices interface with valid device.
 */
HWTEST(AudioRouterCenterUnitTest, FetchMediaOutputDevices_001, TestSize.Level1)
{
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    validDesc->deviceId_ = 100;

    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.mediaRenderRouters_.clear();
    audioRouterCenter.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, validDesc));
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchMediaOutputDevices(info);

    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_SPEAKER);
    EXPECT_EQ(result[0]->deviceId_, 100);
    EXPECT_EQ(info.routerType, ROUTER_TYPE_DEFAULT);
}

/**
 * @tc.name  : Test FetchMediaOutputDevices.
 * @tc.number: FetchMediaOutputDevices_002
 * @tc.desc  : Test FetchMediaOutputDevices interface with empty result.
 */
HWTEST(AudioRouterCenterUnitTest, FetchMediaOutputDevices_002, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.mediaRenderRouters_.clear();
    audioRouterCenter.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr));
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchMediaOutputDevices(info);

    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_NONE);
    EXPECT_EQ(info.routerType, ROUTER_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchMediaOutputDevices.
 * @tc.number: FetchMediaOutputDevices_003
 * @tc.desc  : Test FetchMediaOutputDevices interface with ultrasonic stream usage.
 */
HWTEST(AudioRouterCenterUnitTest, FetchMediaOutputDevices_003, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.mediaRenderRouters_.clear();
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_ULTRASONIC;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchMediaOutputDevices(info);

    EXPECT_EQ(result.size(), 1);
    EXPECT_NE(result[0], nullptr);
}

/**
 * @tc.name  : Test FetchMediaOutputDevices.
 * @tc.number: FetchMediaOutputDevices_004
 * @tc.desc  : Test FetchMediaOutputDevices interface with zone service.
 */
HWTEST(AudioRouterCenterUnitTest, FetchMediaOutputDevices_004, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.mediaRenderRouters_.clear();
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    std::shared_ptr<AudioPolicyServerHandler> handler = std::make_shared<AudioPolicyServerHandler>();
    std::shared_ptr<AudioInterruptService> interruptService = std::make_shared<AudioInterruptService>();
    AudioZoneService::GetInstance().Init(handler, interruptService);

    AudioZoneContext context;
    int32_t zoneId = AudioZoneService::GetInstance().CreateAudioZone("test_zone", context, 0);
    EXPECT_NE(zoneId, 0);

    AudioZoneService::GetInstance().AddUidToAudioZone(zoneId, 2000);

    auto zoneDevice = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    zoneDevice->deviceId_ = 200;
    AudioZoneService::GetInstance().BindDeviceToAudioZone(zoneId, {zoneDevice});

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 2000;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchMediaOutputDevices(info);

    EXPECT_EQ(result.size(), 1);
    EXPECT_NE(result[0], nullptr);
}

/**
 * @tc.name  : Test FetchMediaOutputDevices.
 * @tc.number: FetchMediaOutputDevices_005
 * @tc.desc  : Test FetchMediaOutputDevices interface with bypass type.
 */
HWTEST(AudioRouterCenterUnitTest, FetchMediaOutputDevices_005, TestSize.Level1)
{
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    validDesc->deviceId_ = 100;

    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.mediaRenderRouters_.clear();
    audioRouterCenter.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_STREAM_FILTER, validDesc));
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_STREAM_FILTER;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchMediaOutputDevices(info);

    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_NONE);
    EXPECT_EQ(info.routerType, ROUTER_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchOutputDevices.
 * @tc.number: FetchOutputDevices_001
 * @tc.desc  : Test FetchOutputDevices with zone service returning devices (early result path).
 */
HWTEST(AudioRouterCenterUnitTest, FetchOutputDevices_001, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    std::shared_ptr<AudioPolicyServerHandler> handler = std::make_shared<AudioPolicyServerHandler>();
    std::shared_ptr<AudioInterruptService> interruptService = std::make_shared<AudioInterruptService>();
    AudioZoneService::GetInstance().Init(handler, interruptService);

    AudioZoneContext context;
    int32_t zoneId = AudioZoneService::GetInstance().CreateAudioZone("test_zone_fetch", context, 0);
    EXPECT_NE(zoneId, 0);

    AudioZoneService::GetInstance().AddUidToAudioZone(zoneId, 3000);

    auto zoneDevice = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    zoneDevice->deviceId_ = 300;
    AudioZoneService::GetInstance().BindDeviceToAudioZone(zoneId, {zoneDevice});

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 3000;
    info.streamId = 0;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchOutputDevices(info);

    EXPECT_EQ(result.size(), 1);
    EXPECT_NE(result[0], nullptr);
}

/**
 * @tc.name  : Test FetchOutputDevices.
 * @tc.number: FetchOutputDevices_002
 * @tc.desc  : Test FetchOutputDevices with no zone match, falls to FetchOutputDevicesInner.
 */
HWTEST(AudioRouterCenterUnitTest, FetchOutputDevices_002, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    validDesc->deviceId_ = 100;

    audioRouterCenter.mediaRenderRouters_.clear();
    audioRouterCenter.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, validDesc));

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 9999;
    info.streamId = 0;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchOutputDevices(info);

    EXPECT_GE(result.size(), 1);
}

/**
 * @tc.name  : Test FetchOutputDevices.
 * @tc.number: FetchOutputDevices_003
 * @tc.desc  : Test FetchOutputDevices with ultrasonic stream usage (PreFetch returns default device).
 */
HWTEST(AudioRouterCenterUnitTest, FetchOutputDevices_003, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_ULTRASONIC;
    info.clientUID = 4000;
    info.streamId = 0;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchOutputDevices(info);

    EXPECT_EQ(result.size(), 1);
    EXPECT_NE(result[0], nullptr);
}

/**
 * @tc.name  : Test FetchOutputDevices.
 * @tc.number: FetchOutputDevices_004
 * @tc.desc  : Test FetchOutputDevices with zone found but zone has no devices, falls to inner.
 */
HWTEST(AudioRouterCenterUnitTest, FetchOutputDevices_004, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    validDesc->deviceId_ = 100;

    audioRouterCenter.mediaRenderRouters_.clear();
    audioRouterCenter.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, validDesc));

    std::shared_ptr<AudioPolicyServerHandler> handler = std::make_shared<AudioPolicyServerHandler>();
    std::shared_ptr<AudioInterruptService> interruptService = std::make_shared<AudioInterruptService>();
    AudioZoneService::GetInstance().Init(handler, interruptService);

    AudioZoneContext context;
    int32_t zoneId = AudioZoneService::GetInstance().CreateAudioZone("test_zone_empty_dev", context, 0);
    EXPECT_NE(zoneId, 0);

    AudioZoneService::GetInstance().AddUidToAudioZone(zoneId, 5000);

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 5000;
    info.streamId = 0;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchOutputDevices(info);

    EXPECT_GE(result.size(), 1);
}

/**
 * @tc.name  : Test PreFetchOutputDevices.
 * @tc.number: PreFetchOutputDevices_001
 * @tc.desc  : Test PreFetchOutputDevices with zone service returning devices.
 */
HWTEST(AudioRouterCenterUnitTest, PreFetchOutputDevices_001, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();

    std::shared_ptr<AudioPolicyServerHandler> handler = std::make_shared<AudioPolicyServerHandler>();
    std::shared_ptr<AudioInterruptService> interruptService = std::make_shared<AudioInterruptService>();
    AudioZoneService::GetInstance().Init(handler, interruptService);

    AudioZoneContext context;
    int32_t zoneId = AudioZoneService::GetInstance().CreateAudioZone("test_zone_prefetch", context, 0);
    EXPECT_NE(zoneId, 0);

    AudioZoneService::GetInstance().AddUidToAudioZone(zoneId, 6000);

    auto zoneDevice = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    zoneDevice->deviceId_ = 600;
    AudioZoneService::GetInstance().BindDeviceToAudioZone(zoneId, {zoneDevice});

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 6000;
    info.streamId = 0;

    auto result = audioRouterCenter.PreFetchOutputDevices(info);

    EXPECT_EQ(result.size(), 0);
}

/**
 * @tc.name  : Test PreFetchOutputDevices.
 * @tc.number: PreFetchOutputDevices_002
 * @tc.desc  : Test PreFetchOutputDevices with zone found but zone returns empty devices.
 */
HWTEST(AudioRouterCenterUnitTest, PreFetchOutputDevices_002, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();

    std::shared_ptr<AudioPolicyServerHandler> handler = std::make_shared<AudioPolicyServerHandler>();
    std::shared_ptr<AudioInterruptService> interruptService = std::make_shared<AudioInterruptService>();
    AudioZoneService::GetInstance().Init(handler, interruptService);

    AudioZoneContext context;
    int32_t zoneId = AudioZoneService::GetInstance().CreateAudioZone("test_zone_no_dev", context, 0);
    EXPECT_NE(zoneId, 0);

    AudioZoneService::GetInstance().AddUidToAudioZone(zoneId, 7000);

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 7000;
    info.streamId = 0;

    auto result = audioRouterCenter.PreFetchOutputDevices(info);

    EXPECT_EQ(result.size(), 0);
}

/**
 * @tc.name  : Test PreFetchOutputDevices.
 * @tc.number: PreFetchOutputDevices_003
 * @tc.desc  : Test PreFetchOutputDevices with no zone, ultrasonic stream usage.
 */
HWTEST(AudioRouterCenterUnitTest, PreFetchOutputDevices_003, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_ULTRASONIC;
    info.clientUID = 8000;
    info.streamId = 0;

    auto result = audioRouterCenter.PreFetchOutputDevices(info);

    EXPECT_EQ(result.size(), 1);
    EXPECT_NE(result[0], nullptr);
}

/**
 * @tc.name  : Test PreFetchOutputDevices.
 * @tc.number: PreFetchOutputDevices_004
 * @tc.desc  : Test PreFetchOutputDevices with no zone and non-ultrasonic stream usage, returns empty.
 */
HWTEST(AudioRouterCenterUnitTest, PreFetchOutputDevices_004, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 9000;
    info.streamId = 0;

    auto result = audioRouterCenter.PreFetchOutputDevices(info);

    EXPECT_EQ(result.size(), 0);
}

/**
 * @tc.name  : Test PreFetchOutputDevices.
 * @tc.number: PreFetchOutputDevices_005
 * @tc.desc  : Test PreFetchOutputDevices with zone returning devices for different stream usage.
 */
HWTEST(AudioRouterCenterUnitTest, PreFetchOutputDevices_005, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();

    std::shared_ptr<AudioPolicyServerHandler> handler = std::make_shared<AudioPolicyServerHandler>();
    std::shared_ptr<AudioInterruptService> interruptService = std::make_shared<AudioInterruptService>();
    AudioZoneService::GetInstance().Init(handler, interruptService);

    AudioZoneContext context;
    int32_t zoneId = AudioZoneService::GetInstance().CreateAudioZone("test_zone_multi_usage", context, 0);
    EXPECT_NE(zoneId, 0);

    AudioZoneService::GetInstance().AddUidToAudioZone(zoneId, 10000);

    auto zoneDevice = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    zoneDevice->deviceId_ = 1000;
    AudioZoneService::GetInstance().BindDeviceToAudioZone(zoneId, {zoneDevice});

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MUSIC;
    info.clientUID = 10000;
    info.streamId = 0;

    auto result = audioRouterCenter.PreFetchOutputDevices(info);

    EXPECT_EQ(result.size(), 0);
}
/**
 * @tc.name  : Test PreFetchOutputDevices.
 * @tc.number: PreFetchOutputDevices_006
 * @tc.desc  : Test that routing annotates a per-fetch copy instead of the zone device, and that
 *             the split capability of the routed device is derived from its fields.
 */
HWTEST(AudioRouterCenterUnitTest, PreFetchOutputDevices_006, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();

    std::shared_ptr<AudioPolicyServerHandler> handler = std::make_shared<AudioPolicyServerHandler>();
    std::shared_ptr<AudioInterruptService> interruptService = std::make_shared<AudioInterruptService>();
    AudioZoneService::GetInstance().Init(handler, interruptService);

    AudioZoneContext context;
    int32_t zoneId = AudioZoneService::GetInstance().CreateAudioZone("test_zone_prefetch_copy", context, 0);
    EXPECT_NE(zoneId, 0);
    AudioZoneService::GetInstance().AddUidToAudioZone(zoneId, 6200);
    // The per-fetch copy is only produced when routing actually takes the zone path.
    ASSERT_EQ(AudioZoneService::GetInstance().FindAudioZone(6200, STREAM_USAGE_MEDIA, OUTPUT_DEVICE, 0), zoneId);

    auto zoneDevice = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_USB_HEADSET, OUTPUT_DEVICE);
    zoneDevice->deviceId_ = 610;
    zoneDevice->networkId_ = LOCAL_NETWORK_ID;
    zoneDevice->deviceCategory_ = CATEGORY_DEFAULT;
    // A stale cached value: only the derived one may reach the stream.
    zoneDevice->isSupportSplit_ = false;
    EXPECT_EQ(AudioZoneService::GetInstance().BindDeviceToAudioZone(zoneId, {zoneDevice}, false), SUCCESS);
    EXPECT_EQ(AudioZoneService::GetInstance().SetAudioZoneDevicesAvailable(zoneId, {zoneDevice}, true), SUCCESS);

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 6200;
    info.streamId = 0;

    auto result = audioRouterCenter.PreFetchOutputDevices(info);

    ASSERT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    // The zone keeps the descriptor instance of the connected list: routing must not write to it.
    EXPECT_NE(result[0].get(), zoneDevice.get());
    EXPECT_FALSE(zoneDevice->isSplitDevice_);
    EXPECT_FALSE(result[0]->isSplitDevice_);
    EXPECT_TRUE(result[0]->isSupportSplit_);
    EXPECT_EQ(result[0]->isSupportSplit_, result[0]->IsSplitSupported());
}
/**
 * @tc.number: FetchInputDevice_001
 * @tc.desc  : Test FetchInputDevice with SOURCE_TYPE_MIC and recordCaptureRouter returning valid device.
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_001, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_MIC;
    validDesc->deviceId_ = 1;
    center.recordCaptureRouters_.clear();
    center.recordCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, validDesc));
    center.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_MIC;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_MIC);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_002
 * @tc.desc  : Test FetchInputDevice with SOURCE_TYPE_VOICE_COMMUNICATION under default audio scene.
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_002, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_MIC;
    validDesc->deviceId_ = 2;
    center.recordCaptureRouters_.clear();
    center.recordCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, validDesc));
    center.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_MIC);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_003
 * @tc.desc  : Test FetchInputDevice with SOURCE_TYPE_VOICE_MESSAGE under default audio scene.
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_003, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_MIC;
    validDesc->deviceId_ = 3;
    center.voiceMessageRouters_.clear();
    center.voiceMessageRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, validDesc));
    center.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_VOICE_MESSAGE;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_MIC);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_004
 * @tc.desc  : Test FetchInputDevice with SOURCE_TYPE_INVALID (not configured router strategy).
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_004, TestSize.Level1)
{
    AudioRouterCenter center;
    center.audioDeviceRefinerCb_ = nullptr;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_INVALID;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_005
 * @tc.desc  : Test FetchInputDevice with audioDeviceRefinerCb_ callback invoked.
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_005, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_MIC;
    validDesc->deviceId_ = 5;
    center.recordCaptureRouters_.clear();
    center.recordCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, validDesc));

    MockStandardAudioRoutingManagerListener mockCallback;
    center.audioDeviceRefinerCb_ = &mockCallback;

    EXPECT_CALL(mockCallback, OnAudioInputDeviceRefined(_, _, _, _, _))
        .Times(1);

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_MIC;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_006
 * @tc.desc  : Test FetchInputDevice when recordCaptureRouter returns nullptr.
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_006, TestSize.Level1)
{
    AudioRouterCenter center;
    center.recordCaptureRouters_.clear();
    center.recordCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, nullptr));
    center.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_MIC;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_007
 * @tc.desc  : Test FetchInputDevice when recordCaptureRouter returns DEVICE_TYPE_NONE descriptor.
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_007, TestSize.Level1)
{
    AudioRouterCenter center;
    auto noneDesc = std::make_shared<AudioDeviceDescriptor>();
    noneDesc->deviceType_ = DEVICE_TYPE_NONE;
    center.recordCaptureRouters_.clear();
    center.recordCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, noneDesc));
    center.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_MIC;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_008
 * @tc.desc  : Test FetchInputDevice with SOURCE_TYPE_VOICE_COMMUNICATION under PHONE_CALL scene (callCaptureRouter).
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_008, TestSize.Level1)
{
    AudioRouterCenter center;
    auto callDesc = std::make_shared<AudioDeviceDescriptor>();
    callDesc->deviceType_ = DEVICE_TYPE_MIC;
    callDesc->deviceId_ = 8;
    center.callCaptureRouters_.clear();
    center.callCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, callDesc, nullptr));
    center.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_PHONE_CALL;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_MIC);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_009
 * @tc.desc  : Test FetchInputDevice when callCaptureRouter returns nullptr under PHONE_CALL scene.
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_009, TestSize.Level1)
{
    AudioRouterCenter center;
    center.callCaptureRouters_.clear();
    center.callCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, nullptr));
    center.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_PHONE_CALL;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_010
 * @tc.desc  : Test FetchInputDevice with audioDeviceRefinerCb_ refining the device.
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_010, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_MIC;
    validDesc->deviceId_ = 10;
    center.recordCaptureRouters_.clear();
    center.recordCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, validDesc));

    MockStandardAudioRoutingManagerListener mockCallback;
    center.audioDeviceRefinerCb_ = &mockCallback;

    auto refinedDesc = std::make_shared<AudioDeviceDescriptor>();
    refinedDesc->deviceType_ = DEVICE_TYPE_WIRED_HEADSET;
    refinedDesc->deviceId_ = 20;

    EXPECT_CALL(mockCallback, OnAudioInputDeviceRefined(_, _, _, _, _))
        .Times(1)
        .WillOnce(Invoke([&](std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs,
            int32_t routerType, int32_t sourceType, int32_t clientUid, int32_t audioPipeType) -> int32_t {
            descs.clear();
            descs.push_back(refinedDesc);
            return 0;
        }));

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_MIC;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_WIRED_HEADSET);
    EXPECT_EQ(result->deviceId_, 20);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_011
 * @tc.desc  : Test FetchInputDevice with SOURCE_TYPE_MIC under PHONE_CALL scene (falls to callCaptureRouter).
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_011, TestSize.Level1)
{
    AudioRouterCenter center;
    auto callDesc = std::make_shared<AudioDeviceDescriptor>();
    callDesc->deviceType_ = DEVICE_TYPE_MIC;
    callDesc->deviceId_ = 11;
    center.callCaptureRouters_.clear();
    center.callCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, callDesc, nullptr));
    center.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_PHONE_CALL;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_MIC;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_MIC);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_012
 * @tc.desc  : Test FetchInputDevice routerType is set correctly.
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_012, TestSize.Level1)
{
    AudioRouterCenter center;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_MIC;
    validDesc->deviceId_ = 12;
    center.recordCaptureRouters_.clear();
    center.recordCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, validDesc));
    center.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_MIC;
    info.clientUID = 1000;
    info.streamId = 0;
    info.routerType = ROUTER_TYPE_NONE;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_MIC);
    EXPECT_EQ(info.routerType, ROUTER_TYPE_DEFAULT);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_013
 * @tc.desc  : Test FetchInputDevice with multiple routers, first returns DEVICE_TYPE_NONE, second returns valid.
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_013, TestSize.Level1)
{
    AudioRouterCenter center;
    auto noneDesc = std::make_shared<AudioDeviceDescriptor>();
    noneDesc->deviceType_ = DEVICE_TYPE_NONE;
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_MIC;
    validDesc->deviceId_ = 13;
    center.recordCaptureRouters_.clear();
    center.recordCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_STREAM_FILTER, nullptr, nullptr, nullptr, noneDesc));
    center.recordCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, validDesc));
    center.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_MIC;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_MIC);
    EXPECT_EQ(info.routerType, ROUTER_TYPE_DEFAULT);
}

/**
 * @tc.name  : Test FetchInputDevice.
 * @tc.number: FetchInputDevice_014
 * @tc.desc  : Test FetchInputDevice with SOURCE_TYPE_VOICE_MESSAGE under PHONE_CALL scene (falls to callCaptureRouter).
 */
HWTEST(AudioRouterCenterUnitTest, FetchInputDevice_014, TestSize.Level1)
{
    AudioRouterCenter center;
    auto callDesc = std::make_shared<AudioDeviceDescriptor>();
    callDesc->deviceType_ = DEVICE_TYPE_MIC;
    callDesc->deviceId_ = 14;
    center.callCaptureRouters_.clear();
    center.callCaptureRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, callDesc, nullptr));
    center.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_PHONE_CALL;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.sourceType = SOURCE_TYPE_VOICE_MESSAGE;
    info.clientUID = 1000;
    info.streamId = 0;

    auto result = center.FetchInputDevice(info);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->deviceType_, DEVICE_TYPE_MIC);
}
/**
 * @tc.name  : Test FetchMediaOrToneRenderDevice.
 * @tc.number: FetchMediaOrToneRenderDevice_001
 * @tc.desc  : Test FetchMediaOrToneRenderDevice falls to FetchMediaRenderDevice under default scene.
 */
HWTEST(AudioRouterCenterUnitTest, FetchMediaOrToneRenderDevice_001, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.mediaRenderRouters_.clear();
    auto validDesc = std::make_shared<AudioDeviceDescriptor>();
    validDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    validDesc->deviceId_ = 100;
    audioRouterCenter.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, validDesc));
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchOutputDevicesInner(info);
    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_SPEAKER);
}

/**
 * @tc.name  : Test FetchMediaOrToneRenderDevice.
 * @tc.number: FetchMediaOrToneRenderDevice_002
 * @tc.desc  : Test FetchMediaOrToneRenderDevice follows ring strategy under RINGING scene.
 */
HWTEST(AudioRouterCenterUnitTest, FetchMediaOrToneRenderDevice_002, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.ringRenderRouters_.clear();

    std::shared_ptr<AudioDeviceDescriptor> speakerDevice = std::make_shared<AudioDeviceDescriptor>();
    speakerDevice->deviceType_ = DEVICE_TYPE_SPEAKER;
    speakerDevice->deviceId_ = 101;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> ringDevices;
    ringDevices.push_back(speakerDevice);

    audioRouterCenter.ringRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr, nullptr, nullptr, nullptr, ringDevices));
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_RINGING;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";
    info.privacyType = PRIVACY_TYPE_PUBLIC;

    auto result = audioRouterCenter.FetchOutputDevicesInner(info);
    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_SPEAKER);
    EXPECT_EQ(result[0]->deviceId_, 101);

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;
}

/**
 * @tc.name  : Test FetchOutputDevicesInner blocked device fallback.
 * @tc.number: FetchOutputDevicesInner_BlockedDeviceFallback_001
 * @tc.desc  : When blocked device is returned and transfer stream exists, fallback to default device.
 */
HWTEST(AudioRouterCenterUnitTest, FetchOutputDevicesInner_BlockedDeviceFallback_001, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.mediaRenderRouters_.clear();
    auto blockedDesc = std::make_shared<AudioDeviceDescriptor>();
    blockedDesc->deviceType_ = DEVICE_TYPE_BLUETOOTH_SCO;
    blockedDesc->deviceId_ = 50;
    blockedDesc->networkId_ = LOCAL_NETWORK_ID;
    audioRouterCenter.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, blockedDesc));
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    auto audioPipeManager = AudioPipeManager::GetPipeManager();
    audioPipeManager->modemCommunicationIdMap_.clear();
    audioPipeManager->curPipeList_.clear();
    audioPipeManager->transferCallOrRingtoneCount_.store(1);

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_VOICE_TRANSFER_COMMUNICATION;
    audioPipeManager->modemCommunicationIdMap_[100001] = streamDesc;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchOutputDevicesInner(info);
    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_NE(result[0]->deviceType_, DEVICE_TYPE_SPEAKER);

    audioPipeManager->modemCommunicationIdMap_.clear();
    audioPipeManager->transferCallOrRingtoneCount_.store(0);
}

/**
 * @tc.name  : Test FetchOutputDevicesInner blocked device no fallback.
 * @tc.number: FetchOutputDevicesInner_BlockedDeviceFallback_002
 * @tc.desc  : When blocked device is returned but no transfer stream exists, keep the blocked device.
 */
HWTEST(AudioRouterCenterUnitTest, FetchOutputDevicesInner_BlockedDeviceFallback_002, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.mediaRenderRouters_.clear();
    auto blockedDesc = std::make_shared<AudioDeviceDescriptor>();
    blockedDesc->deviceType_ = DEVICE_TYPE_BLUETOOTH_SCO;
    blockedDesc->deviceId_ = 50;
    blockedDesc->networkId_ = LOCAL_NETWORK_ID;
    audioRouterCenter.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, blockedDesc));
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    auto audioPipeManager = AudioPipeManager::GetPipeManager();
    audioPipeManager->modemCommunicationIdMap_.clear();
    audioPipeManager->curPipeList_.clear();
    audioPipeManager->transferCallOrRingtoneCount_.store(0);

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchOutputDevicesInner(info);
    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_BLUETOOTH_SCO);
}

/**
 * @tc.name  : Test FetchOutputDevicesInner non-blocked device keeps it.
 * @tc.number: FetchOutputDevicesInner_BlockedDeviceFallback_003
 * @tc.desc  : When non-blocked device is returned, keep it even if transfer stream exists.
 */
HWTEST(AudioRouterCenterUnitTest, FetchOutputDevicesInner_BlockedDeviceFallback_003, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.mediaRenderRouters_.clear();
    auto speakerDesc = std::make_shared<AudioDeviceDescriptor>();
    speakerDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    speakerDesc->deviceId_ = 60;
    speakerDesc->networkId_ = LOCAL_NETWORK_ID;
    audioRouterCenter.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, speakerDesc));
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    auto audioPipeManager = AudioPipeManager::GetPipeManager();
    audioPipeManager->modemCommunicationIdMap_.clear();
    audioPipeManager->curPipeList_.clear();
    audioPipeManager->transferCallOrRingtoneCount_.store(1);

    auto streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_VOICE_TRANSFER_COMMUNICATION;
    audioPipeManager->modemCommunicationIdMap_[100001] = streamDesc;

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchOutputDevicesInner(info);
    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_SPEAKER);

    audioPipeManager->modemCommunicationIdMap_.clear();
    audioPipeManager->transferCallOrRingtoneCount_.store(0);
}

/**
 * @tc.name  : Test FetchOutputDevicesInner empty descs no fallback.
 * @tc.number: FetchOutputDevicesInner_BlockedDeviceFallback_004
 * @tc.desc  : When descs is empty, blocked device check is skipped.
 */
HWTEST(AudioRouterCenterUnitTest, FetchOutputDevicesInner_BlockedDeviceFallback_004, TestSize.Level1)
{
    AudioRouterCenter &audioRouterCenter = AudioRouterCenter::GetAudioRouterCenter();
    audioRouterCenter.mediaRenderRouters_.clear();
    audioRouterCenter.mediaRenderRouters_.emplace_back(
        std::make_unique<MockRouter>(ROUTER_TYPE_DEFAULT, nullptr));
    audioRouterCenter.audioDeviceRefinerCb_ = nullptr;

    AudioSceneManager::GetInstance().audioScene_ = AUDIO_SCENE_DEFAULT;
    AudioSceneManager::GetInstance().lastAudioScene_ = AUDIO_SCENE_DEFAULT;

    auto audioPipeManager = AudioPipeManager::GetPipeManager();
    audioPipeManager->modemCommunicationIdMap_.clear();
    audioPipeManager->curPipeList_.clear();
    audioPipeManager->transferCallOrRingtoneCount_.store(0);

    FetchDeviceInfo info;
    info.streamUsage = STREAM_USAGE_MEDIA;
    info.clientUID = 1000;
    info.routerType = ROUTER_TYPE_NONE;
    info.bypassType = ROUTER_TYPE_NONE;
    info.caller = "test_caller";

    auto result = audioRouterCenter.FetchOutputDevicesInner(info);
    EXPECT_EQ(result.size(), 1);
    ASSERT_NE(result[0], nullptr);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_NONE);
}

/**
 * @tc.name  : Test IsMediaFollowRingStrategy.
 * @tc.number: IsMediaFollowRingStrategy_001
 * @tc.desc  : Test IsMediaFollowRingStrategy interface.
 */
HWTEST(AudioRouterCenterUnitTest, IsMediaFollowRingStrategy_001, TestSize.Level1)
{
    AudioRouterCenter audioRouterCenter;

    EXPECT_TRUE(audioRouterCenter.IsMediaFollowRingStrategy(AUDIO_SCENE_RINGING));
    EXPECT_TRUE(audioRouterCenter.IsMediaFollowRingStrategy(AUDIO_SCENE_VOICE_RINGING));
    EXPECT_FALSE(audioRouterCenter.IsMediaFollowRingStrategy(AUDIO_SCENE_PHONE_CALL));
    EXPECT_FALSE(audioRouterCenter.IsMediaFollowRingStrategy(AUDIO_SCENE_PHONE_CHAT));
    EXPECT_FALSE(audioRouterCenter.IsMediaFollowRingStrategy(AUDIO_SCENE_DEFAULT));
}

} // namespace AudioStandard
} // namespace OHOS
