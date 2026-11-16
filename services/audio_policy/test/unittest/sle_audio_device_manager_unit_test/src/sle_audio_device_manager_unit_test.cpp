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

#include "sle_audio_device_manager_unit_test.h"
#include "audio_stream_info.h"
#include "audio_info.h"
#include "audio_bluetooth_manager.h"
#include "audio_scene_manager.h"

#include <vector>
#include <set>

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
    void SleAudioDeviceManagerUnitTest::SetUpTestCase(void) {}
    void SleAudioDeviceManagerUnitTest::TearDownTestCase(void) {}
    void SleAudioDeviceManagerUnitTest::SetUp(void) {}
    void SleAudioDeviceManagerUnitTest::TearDown(void) {}

/**
 * @tc.name  : Test SetSleAudioOperationCallback.
 * @tc.number: SetSleAudioOperationCallback_001
 * @tc.desc  : Test SleAudioDeviceManager::SetSleAudioOperationCallback.
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetSleAudioOperationCallback_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback = nullptr;

    int32_t ret = sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    EXPECT_EQ(ret, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test SetSleAudioOperationCallback.
 * @tc.number: SetSleAudioOperationCallback_002
 * @tc.desc  : Test SleAudioDeviceManager::SetSleAudioOperationCallback.
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetSleAudioOperationCallback_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();

    int32_t ret = sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test GetSleAudioDeviceList.
 * @tc.number: GetSleAudioDeviceList_001
 * @tc.desc  : Test SleAudioDeviceManager::GetSleAudioDeviceList.
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleAudioDeviceList_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback = nullptr;

    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::vector<AudioDeviceDescriptor> devices = {};
    sleAudioDeviceManager_->GetSleAudioDeviceList(devices);

    EXPECT_EQ(devices.size(), 0);
}

/**
 * @tc.name  : Test GetSleAudioDeviceList.
 * @tc.number: GetSleAudioDeviceList_002
 * @tc.desc  : Test SleAudioDeviceManager::GetSleAudioDeviceList.
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleAudioDeviceList_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioDeviceDescriptor desc_1 = {};
    AudioDeviceDescriptor desc_2 = {};

    std::vector<AudioDeviceDescriptor> devices = {desc_1, desc_2};
    sleAudioDeviceManager_->GetSleAudioDeviceList(devices);

    EXPECT_NE(devices.size(), 0);
}

/**
 * @tc.name  : Test GetSleVirtualAudioDeviceList.
 * @tc.number: GetSleVirtualAudioDeviceList_001
 * @tc.desc  : Test SleAudioDeviceManager::GetSleVirtualAudioDeviceList.
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleVirtualAudioDeviceList_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback = nullptr;
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::vector<AudioDeviceDescriptor> devices;
    sleAudioDeviceManager_->GetSleVirtualAudioDeviceList(devices);

    EXPECT_EQ(devices.size(), 0);
}

/**
 * @tc.name  : Test GetSleVirtualAudioDeviceList.
 * @tc.number: GetSleVirtualAudioDeviceList_002
 * @tc.desc  : Test SleAudioDeviceManager::GetSleVirtualAudioDeviceList.
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleVirtualAudioDeviceList_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new (std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioDeviceDescriptor desc_1 = {};
    AudioDeviceDescriptor desc_2 = {};

    std::vector<AudioDeviceDescriptor> devices = {desc_1, desc_2};
    sleAudioDeviceManager_->GetSleVirtualAudioDeviceList(devices);

    EXPECT_NE(devices.size(), 0);
}

/**
 * @tc.name  : Test IsInBandRingOpen && GetSupportStreamType.
 * @tc.number: MixAudioDeviceTest_001
 * @tc.desc  : Test SleAudioDeviceManager::IsInBandRingOpen && GetSupportStreamType.
 */
HWTEST(SleAudioDeviceManagerUnitTest, MixAudioDeviceTest_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback = nullptr;
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    std::string device = "LocalDevice";

    bool ret = sleAudioDeviceManager_->IsInBandRingOpen(device);
    EXPECT_EQ(ret, false);

    uint32_t result = sleAudioDeviceManager_->GetSupportStreamType(device);
    EXPECT_EQ(result, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test IsInBandRingOpen && GetSupportStreamType.
 * @tc.number: MixAudioDeviceTest_002
 * @tc.desc  : Test SleAudioDeviceManager::IsInBandRingOpen && GetSupportStreamType.
 */
HWTEST(SleAudioDeviceManagerUnitTest, MixAudioDeviceTest_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    std::string device = "LocalDevice";

    bool ret = sleAudioDeviceManager_->IsInBandRingOpen(device);
    EXPECT_EQ(ret, true);

    uint32_t result = sleAudioDeviceManager_->GetSupportStreamType(device);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SetActiveSinkDevice && StartPlaying && StopPlaying.
 * @tc.number: MixAudioDeviceTest_003
 * @tc.desc  : Test SleAudioDeviceManager::SetActiveSinkDevice && StartPlaying && StopPlaying.
 */
HWTEST(SleAudioDeviceManagerUnitTest, MixAudioDeviceTest_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback = nullptr;
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "LocalDevice";
    uint32_t streamType = 1;

    int32_t ret = sleAudioDeviceManager_->SetActiveSinkDevice(device, streamType);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);

    ret = sleAudioDeviceManager_->StartPlaying(device, streamType);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);

    ret = sleAudioDeviceManager_->StopPlaying(device, streamType);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test SetActiveSinkDevice && StartPlaying && StopPlaying.
 * @tc.number: MixAudioDeviceTest_004
 * @tc.desc  : Test SleAudioDeviceManager::SetActiveSinkDevice && StartPlaying && StopPlaying.
 */
HWTEST(SleAudioDeviceManagerUnitTest, MixAudioDeviceTest_004, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "LocalDevice";
    uint32_t streamType = 1;

    int32_t ret = sleAudioDeviceManager_->SetActiveSinkDevice(device, streamType);
    EXPECT_EQ(ret, SUCCESS);

    uint32_t element = 100;
    sleAudioDeviceManager_->startedSleStreamType_[device][streamType].sessionUidMap.insert_or_assign(element, 0);
    ret = sleAudioDeviceManager_->StartPlaying(device, streamType);
    EXPECT_EQ(ret, SUCCESS);

    ret = sleAudioDeviceManager_->StopPlaying(device, streamType);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test ConnectAllowedProfiles.
 * @tc.number: ConnectAllowedProfiles_001
 * @tc.desc  : Test SleAudioDeviceManager::ConnectAllowedProfiles.
 */
HWTEST(SleAudioDeviceManagerUnitTest, ConnectAllowedProfiles_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback = nullptr;
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string remoteAddr = "1234567890";

    int32_t ret = sleAudioDeviceManager_->ConnectAllowedProfiles(remoteAddr);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test ConnectAllowedProfiles.
 * @tc.number: ConnectAllowedProfiles_002
 * @tc.desc  : Test SleAudioDeviceManager::ConnectAllowedProfiles.
 */
HWTEST(SleAudioDeviceManagerUnitTest, ConnectAllowedProfiles_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string remoteAddr = "1234567890";

    int32_t ret = sleAudioDeviceManager_->ConnectAllowedProfiles(remoteAddr);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test SetDeviceAbsVolume.
 * @tc.number: SetDeviceAbsVolume_001
 * @tc.desc  : Test SleAudioDeviceManager::SetDeviceAbsVolume.
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetDeviceAbsVolume_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback = nullptr;
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string remoteAddr = "1234567890";
    uint32_t volume = 4;
    uint32_t streamType = 1;

    int32_t ret = sleAudioDeviceManager_->SetDeviceAbsVolume(remoteAddr, volume, streamType);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test SetDeviceAbsVolume.
 * @tc.number: SetDeviceAbsVolume_002
 * @tc.desc  : Test SleAudioDeviceManager::SetDeviceAbsVolume.
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetDeviceAbsVolume_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string remoteAddr = "1234567890";
    uint32_t volume = 4;
    uint32_t streamType = 1;

    int32_t ret = sleAudioDeviceManager_->SetDeviceAbsVolume(remoteAddr, volume, streamType);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test SendUserSelection && GetRenderPosition.
 * @tc.number: Send_Get_001
 * @tc.desc  : Test SleAudioDeviceManager::SendUserSelection && GetRenderPosition.
 */
HWTEST(SleAudioDeviceManagerUnitTest, Send_Get_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback = nullptr;
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "LocalDevice";
    uint32_t streamType = 1;
    uint32_t delayValue = 0;
    
    int32_t ret = sleAudioDeviceManager_->SendUserSelection(device, streamType, USER_SELECT_SLE);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);

    int32_t result = sleAudioDeviceManager_->GetRenderPosition(device, delayValue);
    EXPECT_EQ(result, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test SendUserSelection && GetRenderPosition.
 * @tc.number: Send_Get_002
 * @tc.desc  : Test SleAudioDeviceManager::SendUserSelection && GetRenderPosition.
 */
HWTEST(SleAudioDeviceManagerUnitTest, Send_Get_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "LocalDevice";
    uint32_t streamType = 1;
    uint32_t delayValue = 0;
    
    int32_t ret = sleAudioDeviceManager_->SendUserSelection(device, streamType, USER_SELECT_SLE);
    EXPECT_EQ(ret, SUCCESS);

    int32_t result = sleAudioDeviceManager_->GetRenderPosition(device, delayValue);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test GetSleStreamTypeByStreamUsage && GetSleStreamTypeBySourceType.
 * @tc.number: GetSleStreamType_001
 * @tc.desc  : Test SleAudioDeviceManager::GetSleStreamTypeByStreamUsage && GetSleStreamTypeBySourceType.
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleStreamType_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    
    StreamUsage streamUsage = STREAM_USAGE_VOICE_MESSAGE;
    SourceType sourceType = SOURCE_TYPE_VIRTUAL_CAPTURE;

    uint32_t ret = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage);
    EXPECT_EQ(ret, SLE_AUDIO_STREAM_UNDEFINED);

    uint32_t result = sleAudioDeviceManager_->GetSleStreamTypeBySourceType(sourceType);
    EXPECT_EQ(result, SLE_AUDIO_STREAM_VOICE_CALL);
}

/**
 * @tc.name  : Test GetSleStreamTypeByStreamUsage && GetSleStreamTypeBySourceType.
 * @tc.number: GetSleStreamType_002
 * @tc.desc  : Test SleAudioDeviceManager::GetSleStreamTypeByStreamUsage && GetSleStreamTypeBySourceType.
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleStreamType_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    
    StreamUsage streamUsage = STREAM_USAGE_INVALID;
    SourceType sourceType = SOURCE_TYPE_INVALID;

    uint32_t ret = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage);
    EXPECT_EQ(ret, SLE_AUDIO_STREAM_NONE);

    uint32_t result = sleAudioDeviceManager_->GetSleStreamTypeBySourceType(sourceType);
    EXPECT_EQ(result, SLE_AUDIO_STREAM_NONE);
}

/**
 * @tc.name  : Test GetSleStreamTypeByStreamUsage.
 * @tc.number: GetSleStreamType_003
 * @tc.desc  : Test the game app classification and the voip conversion to the voice call type.
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleStreamType_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    
    StreamUsage streamUsage = STREAM_USAGE_MUSIC;
    int32_t invalidUid1 = INVALID_UID;

    uint32_t ret = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage, invalidUid1);
    EXPECT_EQ(ret, SLE_AUDIO_STREAM_MUSIC);

    int32_t invalidUid2 = 0;
    ret = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage, invalidUid2);
    EXPECT_EQ(ret, SLE_AUDIO_STREAM_MUSIC);

    int32_t gameUid = 1;
    int32_t normalUid = 2;
    sleAudioDeviceManager_->clientTypeMap_[gameUid] = true;
    ret = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage, normalUid);
    EXPECT_EQ(ret, SLE_AUDIO_STREAM_MUSIC);

    ret = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage, gameUid);
    EXPECT_EQ(ret, SLE_AUDIO_STREAM_GAME);
    sleAudioDeviceManager_->clientTypeMap_.clear();

    // The voip type is converted to the voice call type only when the stream uid or the scene owner uid is a
    // real call.
    int32_t uid = 100;
    int32_t ownerUid = 200;
    auto expectType = [&sleAudioDeviceManager_](int32_t streamUid, uint32_t expect) {
        EXPECT_EQ(sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(
            STREAM_USAGE_VOICE_COMMUNICATION, streamUid), expect);
        EXPECT_EQ(sleAudioDeviceManager_->GetSleStreamTypeBySourceType(
            SOURCE_TYPE_VOICE_COMMUNICATION, streamUid), expect);
    };
    AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(0);
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);
    expectType(uid, SLE_AUDIO_STREAM_VOIP);

    // The stream uid is registered as a real call.
    Bluetooth::AudioHfpManager::SetVirtualCall(uid, false);
    expectType(uid, SLE_AUDIO_STREAM_VOICE_CALL);

    // The owner uid equals the stream uid while both are virtual, the voip type is kept.
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);
    AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(uid);
    expectType(uid, SLE_AUDIO_STREAM_VOIP);

    // A different owner uid keeps the voip type while it is virtual, otherwise it is converted.
    AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(ownerUid);
    expectType(uid, SLE_AUDIO_STREAM_VOIP);
    Bluetooth::AudioHfpManager::SetVirtualCall(ownerUid, false);
    expectType(uid, SLE_AUDIO_STREAM_VOICE_CALL);
    AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(0);
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);
}

// Builds a started nearlink stream descriptor for the migration related cases.
static std::shared_ptr<AudioStreamDescriptor> BuildNearlinkStreamDesc(uint32_t sessionId, int32_t uid,
    const std::string &deviceAddr, bool isPlayback)
{
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->sessionId_ = sessionId;
    streamDesc->audioMode_ = isPlayback ? AUDIO_MODE_PLAYBACK : AUDIO_MODE_RECORD;
    if (isPlayback) {
        streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    } else {
        streamDesc->capturerInfo_.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;
    }
    streamDesc->callerUid_ = uid;
    std::shared_ptr<AudioDeviceDescriptor> deviceDesc = isPlayback ?
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE) :
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK_IN, INPUT_DEVICE);
    deviceDesc->macAddress_ = deviceAddr;
    streamDesc->newDeviceDescs_.push_back(deviceDesc);
    streamDesc->streamStatus_ = STREAM_STATUS_STARTED;
    return streamDesc;
}

/**
 * @tc.name  : Test SetActiveDevice
 * @tc.number: SetActiveDevice_001
 * @tc.desc  : Test SleAudioDeviceManager::SetActiveDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetActiveDevice_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    deviceDesc.macAddress_ = "LocalDevice";
    StreamUsage streamUsage = STREAM_USAGE_MEDIA;

    int32_t ret = sleAudioDeviceManager_->SetActiveDevice(deviceDesc, streamUsage);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test SetActiveDevice
 * @tc.number: SetActiveDevice_002
 * @tc.desc  : Test SleAudioDeviceManager::SetActiveDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetActiveDevice_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    
    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    deviceDesc.macAddress_ = "LocalDevice";
    SourceType sourceType = SOURCE_TYPE_VIRTUAL_CAPTURE;

    int32_t ret = sleAudioDeviceManager_->SetActiveDevice(deviceDesc, sourceType);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test StartPlaying
 * @tc.number: StartPlaying_001
 * @tc.desc  : Test SleAudioDeviceManager::StartPlaying
 */
HWTEST(SleAudioDeviceManagerUnitTest, StartPlaying_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_FILE_SOURCE;

    StreamUsage streamUsage = STREAM_USAGE_MEDIA;
    SourceType sourceType = SOURCE_TYPE_VIRTUAL_CAPTURE;

    int32_t ret = sleAudioDeviceManager_->StartPlaying(deviceDesc, streamUsage);
    EXPECT_EQ(ret, ERROR);

    int32_t result = sleAudioDeviceManager_->StartPlaying(deviceDesc, sourceType);
    EXPECT_EQ(result, ERROR);
}

/**
 * @tc.name  : Test StartPlaying
 * @tc.number: StartPlaying_002
 * @tc.desc  : Test SleAudioDeviceManager::StartPlaying
 */
HWTEST(SleAudioDeviceManagerUnitTest, StartPlaying_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    
    AudioDeviceDescriptor deviceDesc = {};

    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    StreamUsage streamUsage = STREAM_USAGE_MEDIA;
    int32_t ret = sleAudioDeviceManager_->StartPlaying(deviceDesc, streamUsage);
    EXPECT_EQ(ret, SUCCESS);

    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK_IN;
    SourceType sourceType = SOURCE_TYPE_VIRTUAL_CAPTURE;
    int32_t result = sleAudioDeviceManager_->StartPlaying(deviceDesc, sourceType);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test StopPlaying
 * @tc.number: StopPlaying_001
 * @tc.desc  : Test SleAudioDeviceManager::StopPlaying
 */
HWTEST(SleAudioDeviceManagerUnitTest, StopPlaying_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_FILE_SOURCE;

    StreamUsage streamUsage = STREAM_USAGE_MEDIA;
    SourceType sourceType = SOURCE_TYPE_VIRTUAL_CAPTURE;

    int32_t ret = sleAudioDeviceManager_->StopPlaying(deviceDesc, streamUsage);
    EXPECT_EQ(ret, ERROR);

    int32_t result = sleAudioDeviceManager_->StopPlaying(deviceDesc, sourceType);
    EXPECT_EQ(result, ERROR);
}

/**
 * @tc.name  : Test StopPlaying
 * @tc.number: StopPlaying_002
 * @tc.desc  : Test SleAudioDeviceManager::StopPlaying
 */
HWTEST(SleAudioDeviceManagerUnitTest, StopPlaying_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioDeviceDescriptor deviceDesc = {};

    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    StreamUsage streamUsage = STREAM_USAGE_MEDIA;
    int32_t ret = sleAudioDeviceManager_->StopPlaying(deviceDesc, streamUsage);
    EXPECT_EQ(ret, SUCCESS);

    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK_IN;
    SourceType sourceType = SOURCE_TYPE_VIRTUAL_CAPTURE;
    ret = sleAudioDeviceManager_->StopPlaying(deviceDesc, sourceType);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test SetDeviceAbsVolume
 * @tc.number: SetDeviceAbsVolume_003
 * @tc.desc  : Test SleAudioDeviceManager::SetDeviceAbsVolume
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetDeviceAbsVolume_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    std::string device = "LocalDevice";
    AudioStreamType streamType = STREAM_MUSIC;
    int32_t volume = 4;

    int32_t result = sleAudioDeviceManager_->SetDeviceAbsVolume(device, streamType, volume);
    EXPECT_EQ(result, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test SetDeviceAbsVolume
 * @tc.number: SetDeviceAbsVolume_004
 * @tc.desc  : Test SleAudioDeviceManager::SetDeviceAbsVolume
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetDeviceAbsVolume_004, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    std::string device = "LocalDevice";
    AudioStreamType streamType = STREAM_MUSIC;
    int32_t volume = -1;

    int32_t result = sleAudioDeviceManager_->SetDeviceAbsVolume(device, streamType, volume);
    EXPECT_EQ(result, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test SendUserSelection
 * @tc.number: SendUserSelection_001
 * @tc.desc  : Test SleAudioDeviceManager::SendUserSelection
 */
HWTEST(SleAudioDeviceManagerUnitTest, SendUserSelection_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_FILE_SOURCE;
    StreamUsage streamUsage = STREAM_USAGE_MEDIA;

    int32_t result = sleAudioDeviceManager_->SendUserSelection(deviceDesc, streamUsage, USER_SELECT_SLE);
    EXPECT_EQ(result, ERROR);
}

/**
 * @tc.name  : Test SendUserSelection
 * @tc.number: SendUserSelection_002
 * @tc.desc  : Test SleAudioDeviceManager::SendUserSelection
 */
HWTEST(SleAudioDeviceManagerUnitTest, SendUserSelection_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    StreamUsage streamUsage = STREAM_USAGE_MEDIA;

    int32_t result = sleAudioDeviceManager_->SendUserSelection(deviceDesc, streamUsage, USER_SELECT_SLE);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test SendUserSelection
 * @tc.number: SendUserSelection_003
 * @tc.desc  : Test SleAudioDeviceManager::SendUserSelection
 */
HWTEST(SleAudioDeviceManagerUnitTest, SendUserSelection_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback = nullptr;
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    SourceType sourceType = SOURCE_TYPE_VIRTUAL_CAPTURE;

    int32_t result = sleAudioDeviceManager_->SendUserSelection(deviceDesc, sourceType, USER_SELECT_SLE);
    EXPECT_EQ(result, ERROR);
}

/**
 * @tc.name  : Test SendUserSelection
 * @tc.number: SendUserSelection_004
 * @tc.desc  : Test SleAudioDeviceManager::SendUserSelection
 */
HWTEST(SleAudioDeviceManagerUnitTest, SendUserSelection_004, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    
    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK_IN;
    SourceType sourceType = SOURCE_TYPE_VIRTUAL_CAPTURE;

    int32_t result = sleAudioDeviceManager_->SendUserSelection(deviceDesc, sourceType, USER_SELECT_SLE);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test AddNearlinkDevice
 * @tc.number: AddNearlinkDevice_001
 * @tc.desc  : Test SleAudioDeviceManager::AddNearlinkDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, AddNearlinkDevice_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK_IN;

    int32_t result = sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);
    EXPECT_EQ(result, ERROR);
}

/**
 * @tc.name  : Test AddNearlinkDevice
 * @tc.number: AddNearlinkDevice_002
 * @tc.desc  : Test SleAudioDeviceManager::AddNearlinkDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, AddNearlinkDevice_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = "1234567890";
    deviceDesc.mediaVolume_ = 4;
    deviceDesc.callVolume_ = 4;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;

    int32_t result = sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test RemoveNearlinkDevice
 * @tc.number: RemoveNearlinkDevice_001
 * @tc.desc  : Test SleAudioDeviceManager::RemoveNearlinkDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, RemoveNearlinkDevice_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK_IN;

    int32_t result = sleAudioDeviceManager_->RemoveNearlinkDevice(deviceDesc);
    EXPECT_EQ(result, ERROR);
}

/**
 * @tc.name  : Test RemoveNearlinkDevice
 * @tc.number: RemoveNearlinkDevice_002
 * @tc.desc  : Test SleAudioDeviceManager::RemoveNearlinkDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, RemoveNearlinkDevice_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;

    int32_t result = sleAudioDeviceManager_->RemoveNearlinkDevice(deviceDesc);
    EXPECT_EQ(result, SUCCESS);
}

/**
 * @tc.name  : Test IsNearlinkDevice
 * @tc.number: IsNearlinkDevice_001
 * @tc.desc  : Test SleAudioDeviceManager::IsNearlinkDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsNearlinkDevice_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    
    DeviceType deviceType_1 = DEVICE_TYPE_FILE_SOURCE;
    bool ret_1 = sleAudioDeviceManager_->IsNearlinkDevice(deviceType_1);
    EXPECT_FALSE(ret_1);

    DeviceType deviceType_2 = DEVICE_TYPE_NEARLINK;
    bool ret_2 = sleAudioDeviceManager_->IsNearlinkDevice(deviceType_2);
    EXPECT_TRUE(ret_2);

    DeviceType deviceType_3 = DEVICE_TYPE_NEARLINK_IN;
    bool ret_3 = sleAudioDeviceManager_->IsNearlinkDevice(deviceType_3);
    EXPECT_TRUE(ret_3);
}

/**
 * @tc.name  : Test IsMoveToNearlinkDevice
 * @tc.number: IsMoveToNearlinkDevice_001
 * @tc.desc  : Test SleAudioDeviceManager::IsMoveToNearlinkDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsMoveToNearlinkDevice_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    std::shared_ptr<AudioStreamDescriptor> streamDesc = nullptr;

    bool ret = sleAudioDeviceManager_->IsMoveToNearlinkDevice(streamDesc);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test IsMoveToNearlinkDevice
 * @tc.number: IsMoveToNearlinkDevice_002
 * @tc.desc  : Test SleAudioDeviceManager::IsMoveToNearlinkDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsMoveToNearlinkDevice_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    std::shared_ptr<AudioStreamDescriptor> streamDesc =
        std::make_shared<AudioStreamDescriptor>();

    bool ret = sleAudioDeviceManager_->IsMoveToNearlinkDevice(streamDesc);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test IsMoveToNearlinkDevice
 * @tc.number: IsMoveToNearlinkDevice_003
 * @tc.desc  : Test SleAudioDeviceManager::IsMoveToNearlinkDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsMoveToNearlinkDevice_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    std::shared_ptr<AudioStreamDescriptor> streamDesc =
        std::make_shared<AudioStreamDescriptor>();

    std::shared_ptr<AudioDeviceDescriptor> newDeviceDesc_1 =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    std::shared_ptr<AudioDeviceDescriptor> newDeviceDesc_2 =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK_IN, INPUT_DEVICE);
    
    streamDesc->newDeviceDescs_.push_back(newDeviceDesc_1);
    streamDesc->newDeviceDescs_.push_back(newDeviceDesc_2);
    bool ret = sleAudioDeviceManager_->IsMoveToNearlinkDevice(streamDesc);
    EXPECT_TRUE(ret);
}

/**
 * @tc.name  : Test IsNearlinkMoveToOtherDevice
 * @tc.number: IsNearlinkMoveToOtherDevice_001
 * @tc.desc  : Test SleAudioDeviceManager::IsNearlinkMoveToOtherDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsNearlinkMoveToOtherDevice_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = nullptr;

    int32_t ret = sleAudioDeviceManager_->IsNearlinkMoveToOtherDevice(streamDesc);
    EXPECT_EQ(ret, false);
}

/**
 * @tc.name  : Test IsNearlinkMoveToOtherDevice
 * @tc.number: IsNearlinkMoveToOtherDevice_002
 * @tc.desc  : Test SleAudioDeviceManager::IsNearlinkMoveToOtherDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsNearlinkMoveToOtherDevice_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    std::shared_ptr<AudioStreamDescriptor> streamDesc =
        std::make_shared<AudioStreamDescriptor>();
    
    int32_t ret = sleAudioDeviceManager_->IsNearlinkMoveToOtherDevice(streamDesc);
    EXPECT_EQ(ret, false);
}

/**
 * @tc.name  : Test IsNearlinkMoveToOtherDevice
 * @tc.number: IsNearlinkMoveToOtherDevice_003
 * @tc.desc  : Test SleAudioDeviceManager::IsNearlinkMoveToOtherDevice
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsNearlinkMoveToOtherDevice_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    std::shared_ptr<AudioStreamDescriptor> streamDesc =
        std::make_shared<AudioStreamDescriptor>();

    std::shared_ptr<AudioDeviceDescriptor> newDeviceDesc_1 =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    std::shared_ptr<AudioDeviceDescriptor> newDeviceDesc_2 =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    std::shared_ptr<AudioDeviceDescriptor> oldDeviceDesc_1 =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, INPUT_DEVICE);

    streamDesc->newDeviceDescs_.push_back(newDeviceDesc_1);
    streamDesc->newDeviceDescs_.push_back(newDeviceDesc_2);
    streamDesc->oldDeviceDescs_.push_back(oldDeviceDesc_1);
    
    int32_t ret = sleAudioDeviceManager_->IsNearlinkMoveToOtherDevice(streamDesc);
    EXPECT_EQ(ret, true);
}

/**
 * @tc.name  : Test UpdateStreamTypeMap
 * @tc.number: UpdateStreamTypeMap_001
 * @tc.desc  : Test SleAudioDeviceManager::UpdateStreamTypeMap
 */
HWTEST(SleAudioDeviceManagerUnitTest, UpdateStreamTypeMap_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string deviceAddr = "1234567890";
    uint32_t streamType = 1;
    uint32_t sessionId = 1000;
    bool isAdd = true;

    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, streamType, sessionId, isAdd);
    int32_t ret = sleAudioDeviceManager_->StartPlaying(deviceAddr, streamType);
    EXPECT_EQ(ret, SUCCESS);

    isAdd = false;
    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, streamType, sessionId, isAdd);
    ret = sleAudioDeviceManager_->StopPlaying(deviceAddr, streamType);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test UpdateStreamTypeMap
 * @tc.number: UpdateStreamTypeMap_003
 * @tc.desc  : Test the stale record cleanup when the session is re-added with a new type or stopped, and the
 *             owner uid is refreshed when the session is registered again under the same type.
 */
HWTEST(SleAudioDeviceManagerUnitTest, UpdateStreamTypeMap_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    // Removing a session for a device that was never recorded must not create a record.
    sleAudioDeviceManager_->UpdateStreamTypeMap("UnknownStreamDevice", SLE_AUDIO_STREAM_VOIP, 2003, false);
    EXPECT_TRUE(sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice("UnknownStreamDevice").empty());

    std::string deviceAddr = "ConvertedStreamDevice";
    uint32_t addedType = SLE_AUDIO_STREAM_VOICE_CALL;
    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, addedType, 2001, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(deviceAddr, addedType), SUCCESS);
    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, SLE_AUDIO_STREAM_MUSIC, 2002, true);

    // The stream type derived now (voip) differs from the type recorded when the session was added.
    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, SLE_AUDIO_STREAM_VOIP, 2001, false);
    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(deviceAddr);
    EXPECT_EQ(streamTypeMap.size(), 1);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_MUSIC].count(2002), 1u);
    EXPECT_FALSE(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr][addedType].isStarted);
    ASSERT_EQ(callback->stoppedStreamTypes.size(), 1u);
    EXPECT_EQ(callback->stoppedStreamTypes[0].first, deviceAddr);
    EXPECT_EQ(callback->stoppedStreamTypes[0].second, addedType);

    // The same session re-added with a new type must drop the stale record and stop the old type when no other
    // session shares it.
    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, SLE_AUDIO_STREAM_VOICE_CALL, 2003, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(deviceAddr, SLE_AUDIO_STREAM_VOICE_CALL), SUCCESS);
    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, SLE_AUDIO_STREAM_MUSIC, 2003, true);
    EXPECT_TRUE(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_VOICE_CALL].sessionUidMap.empty());
    EXPECT_FALSE(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_VOICE_CALL].isStarted);
    ASSERT_EQ(callback->stoppedStreamTypes.size(), 2u);
    EXPECT_EQ(callback->stoppedStreamTypes[1].second, SLE_AUDIO_STREAM_VOICE_CALL);

    // The re-added session was never started, its stale record must be dropped without a stop request.
    std::string multiSessionAddr = "MultiSessionStreamDevice";
    sleAudioDeviceManager_->UpdateStreamTypeMap(multiSessionAddr, SLE_AUDIO_STREAM_MUSIC, 4003, true);
    sleAudioDeviceManager_->UpdateStreamTypeMap(multiSessionAddr, SLE_AUDIO_STREAM_VOIP, 4003, true);
    EXPECT_EQ(callback->stoppedStreamTypes.size(), 2u);

    // The session re-added with a new type must keep the old type running for the remaining session.
    sleAudioDeviceManager_->UpdateStreamTypeMap(multiSessionAddr, SLE_AUDIO_STREAM_VOIP, 4004, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(multiSessionAddr, SLE_AUDIO_STREAM_VOIP), SUCCESS);
    sleAudioDeviceManager_->UpdateStreamTypeMap(multiSessionAddr, SLE_AUDIO_STREAM_VOICE_CALL, 4003, true);
    EXPECT_EQ(callback->stoppedStreamTypes.size(), 2u);
    EXPECT_TRUE(sleAudioDeviceManager_->startedSleStreamType_[multiSessionAddr]
        [SLE_AUDIO_STREAM_VOIP].isStarted);
    auto multiSessionMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(multiSessionAddr);
    EXPECT_EQ(multiSessionMap[SLE_AUDIO_STREAM_VOIP].count(4004), 1u);
    EXPECT_EQ(multiSessionMap[SLE_AUDIO_STREAM_VOIP].count(4003), 0u);
    EXPECT_EQ(multiSessionMap[SLE_AUDIO_STREAM_VOICE_CALL].count(4003), 1u);

    // The session registered again under the same type takes the latest owner uid.
    std::string uidAddr = "UpdateUidStreamDevice";
    sleAudioDeviceManager_->UpdateStreamTypeMap(uidAddr, SLE_AUDIO_STREAM_VOICE_CALL, 4005, true, 10);
    sleAudioDeviceManager_->UpdateStreamTypeMap(uidAddr, SLE_AUDIO_STREAM_VOICE_CALL, 4005, true, 20);
    EXPECT_EQ(sleAudioDeviceManager_->startedSleStreamType_[uidAddr]
        [SLE_AUDIO_STREAM_VOICE_CALL].sessionUidMap[4005], 20);
}

/**
 * @tc.name  : Test AddStreamTypeSessionLocked when the session is re-added with a new stream type.
 * @tc.number: AddStreamTypeSessionLocked_001
 * @tc.desc  : Test the stale record of the session is dropped with or without stopping the old stream, the record
 *             shared by another session is kept, and the owner uid is refreshed under the same type.
 */
HWTEST(SleAudioDeviceManagerUnitTest, AddStreamTypeSessionLocked_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    const std::string deviceAddr = "AddSessionLockedDevice";
    sleAudioDeviceManager_->AddStreamTypeSessionLocked(deviceAddr, SLE_AUDIO_STREAM_VOICE_CALL, 6001, 100);
    // The session registered again under the same type keeps the latest owner uid and the record is not cleaned.
    sleAudioDeviceManager_->AddStreamTypeSessionLocked(deviceAddr, SLE_AUDIO_STREAM_VOICE_CALL, 6001, 200);
    EXPECT_EQ(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_VOICE_CALL].sessionUidMap[6001], 200);

    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(deviceAddr, SLE_AUDIO_STREAM_VOICE_CALL), SUCCESS);
    sleAudioDeviceManager_->AddStreamTypeSessionLocked(deviceAddr, SLE_AUDIO_STREAM_VOICE_CALL, 6002, 100);

    // The stale type still owns another session, so it keeps running after the session moves to a new type.
    sleAudioDeviceManager_->AddStreamTypeSessionLocked(deviceAddr, SLE_AUDIO_STREAM_MUSIC, 6001, 200);
    EXPECT_TRUE(callback->stoppedStreamTypes.empty());
    EXPECT_TRUE(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_VOICE_CALL].isStarted);
    EXPECT_EQ(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_VOICE_CALL].sessionUidMap.count(6001), 0u);
    EXPECT_EQ(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_MUSIC].sessionUidMap[6001], 200);

    // The last session of a started type moves to a new type, the old stream is stopped once.
    sleAudioDeviceManager_->AddStreamTypeSessionLocked(deviceAddr, SLE_AUDIO_STREAM_VOIP, 6002, 100);
    ASSERT_EQ(callback->stoppedStreamTypes.size(), 1u);
    EXPECT_EQ(callback->stoppedStreamTypes[0].first, deviceAddr);
    EXPECT_EQ(callback->stoppedStreamTypes[0].second, SLE_AUDIO_STREAM_VOICE_CALL);
    EXPECT_FALSE(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_VOICE_CALL].isStarted);

    // The last session of a type that was never started moves to a new type, no stop request is sent.
    sleAudioDeviceManager_->AddStreamTypeSessionLocked(deviceAddr, SLE_AUDIO_STREAM_VOICE_CALL, 6001, 200);
    EXPECT_EQ(callback->stoppedStreamTypes.size(), 1u);
    EXPECT_FALSE(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_MUSIC].isStarted);
    EXPECT_TRUE(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_MUSIC].sessionUidMap.empty());

    // A session that was never recorded is added without touching the other records.
    sleAudioDeviceManager_->AddStreamTypeSessionLocked(deviceAddr, SLE_AUDIO_STREAM_MUSIC, 6003, 300);
    EXPECT_EQ(callback->stoppedStreamTypes.size(), 1u);
    EXPECT_EQ(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_MUSIC].sessionUidMap[6003], 300);
}

/**
 * @tc.name  : Test RemoveStreamTypeSessionLocked when the session is recorded under another stream type.
 * @tc.number: RemoveStreamTypeSessionLocked_001
 * @tc.desc  : Test the recorded session is dropped from the type that owns it, the stream is stopped once when no
 *             other session shares it, and a device or session without record is ignored.
 */
HWTEST(SleAudioDeviceManagerUnitTest, RemoveStreamTypeSessionLocked_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    constexpr uint32_t removedSessionId = 5001;
    constexpr uint32_t keptSessionId = 5002;
    const std::string deviceAddr = "RemoveSessionLockedDevice";

    // The device was never recorded, the removal is ignored.
    sleAudioDeviceManager_->RemoveStreamTypeSessionLocked("UnknownRemoveDevice", removedSessionId);
    EXPECT_TRUE(sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice("UnknownRemoveDevice").empty());
    EXPECT_TRUE(callback->stoppedStreamTypes.empty());

    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, SLE_AUDIO_STREAM_VOICE_CALL, removedSessionId, true);
    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, SLE_AUDIO_STREAM_VOICE_CALL, keptSessionId, true);
    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, SLE_AUDIO_STREAM_MUSIC, 5003, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(deviceAddr, SLE_AUDIO_STREAM_VOICE_CALL), SUCCESS);

    // The recorded type differs from the other types of the device, only the entry owning the session is touched.
    sleAudioDeviceManager_->RemoveStreamTypeSessionLocked(deviceAddr, removedSessionId);
    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(deviceAddr);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOICE_CALL].count(removedSessionId), 0u);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOICE_CALL].count(keptSessionId), 1u);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_MUSIC].count(5003), 1u);
    // Another session still shares the stream, so it keeps running.
    EXPECT_TRUE(callback->stoppedStreamTypes.empty());
    EXPECT_TRUE(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_VOICE_CALL].isStarted);

    // The last session of the stream is removed, the stream is stopped once.
    sleAudioDeviceManager_->RemoveStreamTypeSessionLocked(deviceAddr, keptSessionId);
    ASSERT_EQ(callback->stoppedStreamTypes.size(), 1u);
    EXPECT_EQ(callback->stoppedStreamTypes[0].first, deviceAddr);
    EXPECT_EQ(callback->stoppedStreamTypes[0].second, SLE_AUDIO_STREAM_VOICE_CALL);
    EXPECT_FALSE(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_VOICE_CALL].isStarted);

    // A session that was never recorded is ignored and the remaining records are kept.
    sleAudioDeviceManager_->RemoveStreamTypeSessionLocked(deviceAddr, 5004);
    EXPECT_EQ(callback->stoppedStreamTypes.size(), 1u);
    streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(deviceAddr);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_MUSIC].count(5003), 1u);
}

/**
 * @tc.name  : Test UpdateSleStreamTypeCount
 * @tc.number: UpdateSleStreamTypeCount_001
 * @tc.desc  : Test SleAudioDeviceManager::UpdateSleStreamTypeCount
 */
HWTEST(SleAudioDeviceManagerUnitTest, UpdateSleStreamTypeCount_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::shared_ptr<AudioStreamDescriptor> streamDesc =
        std::make_shared<AudioStreamDescriptor>();
    bool isRemoved = false;
    streamDesc->sessionId_ = 1000;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc->rendererInfo_ = AudioRendererInfo();
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_MEDIA;

    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, isRemoved);
    uint32_t ret_1 = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamDesc->rendererInfo_.streamUsage);
    EXPECT_EQ(ret_1, SLE_AUDIO_STREAM_MUSIC);

    std::shared_ptr<AudioDeviceDescriptor> newDeviceDesc_1 =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    std::shared_ptr<AudioDeviceDescriptor> newDeviceDesc_2 =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    
    streamDesc->newDeviceDescs_.push_back(newDeviceDesc_1);
    streamDesc->newDeviceDescs_.push_back(newDeviceDesc_2);

    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, isRemoved);
    bool ret_2 = sleAudioDeviceManager_->IsMoveToNearlinkDevice(streamDesc);
    EXPECT_EQ(ret_2, true);

    streamDesc->streamStatus_ = STREAM_STATUS_STARTED;
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, isRemoved);
    EXPECT_FALSE(sleAudioDeviceManager_->startedSleStreamType_.empty());

    isRemoved = true;
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, isRemoved);
    EXPECT_FALSE(sleAudioDeviceManager_->startedSleStreamType_.empty());

    bool ret_3 =  sleAudioDeviceManager_->IsNearlinkMoveToOtherDevice(streamDesc);
    EXPECT_EQ(ret_3, false);
}

/**
 * @tc.name  : Test UpdateSleStreamTypeCount
 * @tc.number: UpdateSleStreamTypeCount_002
 * @tc.desc  : Test SleAudioDeviceManager::UpdateSleStreamTypeCount
 */
HWTEST(SleAudioDeviceManagerUnitTest, UpdateSleStreamTypeCount_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::shared_ptr<AudioStreamDescriptor> streamDesc =
        std::make_shared<AudioStreamDescriptor>();
    bool isRemoved = false;
    streamDesc->sessionId_ = 1000;
    streamDesc->audioMode_ = AUDIO_MODE_RECORD;
    streamDesc->capturerInfo_ = AudioCapturerInfo();
    streamDesc->capturerInfo_.sourceType = SOURCE_TYPE_VIRTUAL_CAPTURE;

    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, isRemoved);
    uint32_t ret_1 = sleAudioDeviceManager_->GetSleStreamTypeBySourceType(streamDesc->capturerInfo_.sourceType);
    EXPECT_EQ(ret_1, SLE_AUDIO_STREAM_VOICE_CALL);

    std::shared_ptr<AudioDeviceDescriptor> newDeviceDesc_1 =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    std::shared_ptr<AudioDeviceDescriptor> newDeviceDesc_2 =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    
    streamDesc->newDeviceDescs_.push_back(newDeviceDesc_1);
    streamDesc->newDeviceDescs_.push_back(newDeviceDesc_2);

    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, isRemoved);
    bool ret_2 = sleAudioDeviceManager_->IsMoveToNearlinkDevice(streamDesc);
    EXPECT_EQ(ret_2, true);

    streamDesc->streamStatus_ = STREAM_STATUS_STARTED;
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, isRemoved);
    EXPECT_FALSE(sleAudioDeviceManager_->startedSleStreamType_.empty());

    isRemoved = true;
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, isRemoved);
    EXPECT_FALSE(sleAudioDeviceManager_->startedSleStreamType_.empty());

    bool ret_3 =  sleAudioDeviceManager_->IsNearlinkMoveToOtherDevice(streamDesc);
    EXPECT_EQ(ret_3, false);
}

/**
 * @tc.name  : Test UpdateSleStreamTypeCount when the stream moves out of nearlink.
 * @tc.number: UpdateSleStreamTypeCount_003
 * @tc.desc  : Test the old nearlink stream type record is removed when the stream moves to a non-nearlink
 *             device or to another nearlink device, and the isRemoved path does not stop the old stream twice.
 */
HWTEST(SleAudioDeviceManagerUnitTest, UpdateSleStreamTypeCount_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    constexpr int32_t sessionId = 1030;
    const std::string oldDeviceAddr = "MoveFromNearlinkDevice";
    std::shared_ptr<AudioDeviceDescriptor> oldDeviceDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    oldDeviceDesc->macAddress_ = oldDeviceAddr;

    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    streamDesc->sessionId_ = sessionId;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_MEDIA;
    streamDesc->streamStatus_ = STREAM_STATUS_STARTED;
    streamDesc->oldDeviceDescs_.push_back(oldDeviceDesc);

    // The stream moves to another nearlink device: the old record is removed and the new device records it.
    const std::string newDeviceAddr = "MoveToNearlinkDevice";
    std::shared_ptr<AudioDeviceDescriptor> newDeviceDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    newDeviceDesc->macAddress_ = newDeviceAddr;
    streamDesc->newDeviceDescs_.push_back(newDeviceDesc);
    sleAudioDeviceManager_->UpdateStreamTypeMap(oldDeviceAddr, SLE_AUDIO_STREAM_MUSIC, sessionId, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(oldDeviceAddr, SLE_AUDIO_STREAM_MUSIC), SUCCESS);
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, false);
    auto oldTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(oldDeviceAddr);
    EXPECT_EQ(oldTypeMap[SLE_AUDIO_STREAM_MUSIC].count(sessionId), 0u);
    EXPECT_FALSE(sleAudioDeviceManager_->startedSleStreamType_[oldDeviceAddr]
        [SLE_AUDIO_STREAM_MUSIC].isStarted);
    ASSERT_EQ(callback->stoppedStreamTypes.size(), 1u);
    EXPECT_EQ(callback->stoppedStreamTypes[0].first, oldDeviceAddr);
    EXPECT_EQ(callback->stoppedStreamTypes[0].second, SLE_AUDIO_STREAM_MUSIC);
    auto newTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(newDeviceAddr);
    EXPECT_EQ(newTypeMap[SLE_AUDIO_STREAM_MUSIC].count(sessionId), 1u);

    // The stream moves out of nearlink: the old record is removed and the non-nearlink device is not recorded.
    std::shared_ptr<AudioDeviceDescriptor> speakerDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    speakerDesc->macAddress_ = "MoveToSpeakerDevice";
    streamDesc->oldDeviceDescs_[0] = newDeviceDesc;
    streamDesc->newDeviceDescs_[0] = speakerDesc;
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, false);
    newTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(newDeviceAddr);
    EXPECT_EQ(newTypeMap[SLE_AUDIO_STREAM_MUSIC].count(sessionId), 0u);
    ASSERT_EQ(callback->stoppedStreamTypes.size(), 2u);
    EXPECT_EQ(callback->stoppedStreamTypes[1].first, newDeviceAddr);
    EXPECT_EQ(callback->stoppedStreamTypes[1].second, SLE_AUDIO_STREAM_MUSIC);
    EXPECT_EQ(sleAudioDeviceManager_->startedSleStreamType_.count(speakerDesc->macAddress_), 0u);

    // The stream is removed while moving to another nearlink device: the isRemoved path drops the record again
    // but must not stop the old stream twice.
    constexpr int32_t removedSessionId = 1040;
    streamDesc->sessionId_ = removedSessionId;
    streamDesc->oldDeviceDescs_[0] = oldDeviceDesc;
    streamDesc->newDeviceDescs_[0] = newDeviceDesc;
    sleAudioDeviceManager_->UpdateStreamTypeMap(oldDeviceAddr, SLE_AUDIO_STREAM_MUSIC, removedSessionId, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(oldDeviceAddr, SLE_AUDIO_STREAM_MUSIC), SUCCESS);
    callback->stoppedStreamTypes.clear();
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, true);
    oldTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(oldDeviceAddr);
    EXPECT_EQ(oldTypeMap[SLE_AUDIO_STREAM_MUSIC].count(removedSessionId), 0u);
    newTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(newDeviceAddr);
    EXPECT_EQ(newTypeMap[SLE_AUDIO_STREAM_MUSIC].count(removedSessionId), 1u);
    ASSERT_EQ(callback->stoppedStreamTypes.size(), 1u);
    EXPECT_EQ(callback->stoppedStreamTypes[0].first, oldDeviceAddr);
    EXPECT_EQ(callback->stoppedStreamTypes[0].second, SLE_AUDIO_STREAM_MUSIC);
}

/**
 * @tc.name  : Test UpdateSleStreamTypeCount when the moved stream is not running or removed.
 * @tc.number: UpdateSleStreamTypeCount_004
 * @tc.desc  : Test the old record is removed when the stream moves out of nearlink, the new record is removed
 *             when the stream is not running, and the isRemoved path does not stop the old stream twice.
 */
HWTEST(SleAudioDeviceManagerUnitTest, UpdateSleStreamTypeCount_004, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    constexpr uint32_t stoppedSessionId = 1050;
    constexpr uint32_t standbySessionId = 1051;
    const std::string stoppedFromAddr = "MoveStoppedFromDevice";
    const std::string stoppedToAddr = "MoveStoppedToDevice";
    const std::string standbyFromAddr = "MoveStandbyFromDevice";
    const std::string standbyToAddr = "MoveStandbyToDevice";

    // The stopped stream was recorded on both devices before it is reported as stopped on the new device.
    sleAudioDeviceManager_->UpdateStreamTypeMap(stoppedFromAddr, SLE_AUDIO_STREAM_MUSIC, stoppedSessionId, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(stoppedFromAddr, SLE_AUDIO_STREAM_MUSIC), SUCCESS);
    sleAudioDeviceManager_->UpdateStreamTypeMap(stoppedToAddr, SLE_AUDIO_STREAM_MUSIC, stoppedSessionId, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(stoppedToAddr, SLE_AUDIO_STREAM_MUSIC), SUCCESS);

    std::shared_ptr<AudioDeviceDescriptor> stoppedFromDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    stoppedFromDesc->macAddress_ = stoppedFromAddr;
    std::shared_ptr<AudioDeviceDescriptor> stoppedToDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    stoppedToDesc->macAddress_ = stoppedToAddr;
    std::shared_ptr<AudioStreamDescriptor> stoppedDesc = std::make_shared<AudioStreamDescriptor>();
    stoppedDesc->sessionId_ = stoppedSessionId;
    stoppedDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    stoppedDesc->rendererInfo_.streamUsage = STREAM_USAGE_MEDIA;
    stoppedDesc->streamStatus_ = STREAM_STATUS_STOPPED;
    stoppedDesc->oldDeviceDescs_.push_back(stoppedFromDesc);
    stoppedDesc->newDeviceDescs_.push_back(stoppedToDesc);

    // The stopped stream moves to another nearlink device: the old record is removed and the new one is not added.
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(stoppedDesc, false);
    ASSERT_EQ(callback->stoppedStreamTypes.size(), 2u);
    EXPECT_EQ(callback->stoppedStreamTypes[0].first, stoppedFromAddr);
    EXPECT_EQ(callback->stoppedStreamTypes[1].first, stoppedToAddr);
    EXPECT_TRUE(sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(stoppedFromAddr).empty());
    EXPECT_TRUE(sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(stoppedToAddr).empty());

    // The standby stream was recorded on both devices before the move is reported.
    sleAudioDeviceManager_->UpdateStreamTypeMap(standbyFromAddr, SLE_AUDIO_STREAM_MUSIC, standbySessionId, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(standbyFromAddr, SLE_AUDIO_STREAM_MUSIC), SUCCESS);
    sleAudioDeviceManager_->UpdateStreamTypeMap(standbyToAddr, SLE_AUDIO_STREAM_MUSIC, standbySessionId, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(standbyToAddr, SLE_AUDIO_STREAM_MUSIC), SUCCESS);

    std::shared_ptr<AudioDeviceDescriptor> standbyFromDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    standbyFromDesc->macAddress_ = standbyFromAddr;
    std::shared_ptr<AudioDeviceDescriptor> standbyToDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    standbyToDesc->macAddress_ = standbyToAddr;
    std::shared_ptr<AudioStreamDescriptor> standbyDesc = std::make_shared<AudioStreamDescriptor>();
    standbyDesc->sessionId_ = standbySessionId;
    standbyDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    standbyDesc->rendererInfo_.streamUsage = STREAM_USAGE_MEDIA;
    standbyDesc->streamStatus_ = STREAM_STATUS_STARTED;
    standbyDesc->isStandby_.store(true);
    standbyDesc->oldDeviceDescs_.push_back(standbyFromDesc);
    standbyDesc->newDeviceDescs_.push_back(standbyToDesc);

    // The standby stream moves with isRemoved: both records are removed and the old stream is stopped only once.
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(standbyDesc, true);
    ASSERT_EQ(callback->stoppedStreamTypes.size(), 4u);
    EXPECT_EQ(callback->stoppedStreamTypes[2].first, standbyFromAddr);
    EXPECT_EQ(callback->stoppedStreamTypes[3].first, standbyToAddr);
    EXPECT_TRUE(sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(standbyFromAddr).empty());
    EXPECT_TRUE(sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(standbyToAddr).empty());
}

/**
 * @tc.name  : Test MigrateVirtualCallStreams with playback and capture streams on the activated device.
 * @tc.number: MigrateVirtualCallStreams_001
 * @tc.desc  : Test the recorded voip streams on the activated device are stopped and restarted as voice call after
 *             the virtual call changed.
 */
HWTEST(SleAudioDeviceManagerUnitTest, MigrateVirtualCallStreams_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    int32_t streamUid = 100;
    int32_t ownerStreamUid = 101;
    int32_t sceneOwnerUid = 200;
    std::string deviceAddr = "MigrateVirtualCallDevice";
    AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(0);
    // The streams are started as voip while the uid is still a virtual call.
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);
    std::shared_ptr<AudioStreamDescriptor> playbackDesc =
        BuildNearlinkStreamDesc(7001, streamUid, deviceAddr, true);
    std::shared_ptr<AudioStreamDescriptor> recordDesc =
        BuildNearlinkStreamDesc(7011, ownerStreamUid, deviceAddr, false);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(*playbackDesc->newDeviceDescs_.front(),
        STREAM_USAGE_VOICE_COMMUNICATION, streamUid, false), SUCCESS);
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(playbackDesc, false);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(*recordDesc->newDeviceDescs_.front(),
        SOURCE_TYPE_VOICE_COMMUNICATION, ownerStreamUid, false), SUCCESS);
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(recordDesc, false);
    auto voipMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(deviceAddr);
    EXPECT_EQ(voipMap[SLE_AUDIO_STREAM_VOIP].count(7001), 1u);
    EXPECT_EQ(voipMap[SLE_AUDIO_STREAM_VOIP].count(7011), 1u);

    // The call uid becomes a real call; the owner stream keeps being a virtual call while the audio scene owner
    // becomes a real call, so both recorded voip streams must be migrated.
    Bluetooth::AudioHfpManager::SetVirtualCall(streamUid, false);
    Bluetooth::AudioHfpManager::SetVirtualCall(sceneOwnerUid, false);
    AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(sceneOwnerUid);
    sleAudioDeviceManager_->MigrateVirtualCallStreams();
    // Only one activated device is allowed, so the voip stream is stopped once and both sessions move together.
    ASSERT_EQ(callback->stoppedStreamTypes.size(), 1u);
    EXPECT_EQ(callback->stoppedStreamTypes[0].first, deviceAddr);
    EXPECT_EQ(callback->stoppedStreamTypes[0].second, SLE_AUDIO_STREAM_VOIP);
    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(deviceAddr);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOIP].count(7001), 0u);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOIP].count(7011), 0u);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOICE_CALL].count(7001), 1u);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOICE_CALL][7001], streamUid);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOICE_CALL].count(7011), 1u);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOICE_CALL][7011], ownerStreamUid);
    EXPECT_TRUE(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_VOICE_CALL].isStarted);
    EXPECT_FALSE(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr]
        [SLE_AUDIO_STREAM_VOIP].isStarted);
    AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(0);
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);
}

/**
 * @tc.name  : Test SetNearlinkDeviceMute
 * @tc.number: SetNearlinkDeviceMute_001
 * @tc.desc  : Test SleAudioDeviceManager::SetNearlinkDeviceMute
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetNearlinkDeviceMute_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "1234567890";
    AudioStreamType streamType = STREAM_MUSIC;
    bool isMute = true;

    int32_t ret =  sleAudioDeviceManager_->SetNearlinkDeviceMute(device, streamType, isMute);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test SetNearlinkDeviceMute
 * @tc.number: SetNearlinkDeviceMute_002
 * @tc.desc  : Test SleAudioDeviceManager::SetNearlinkDeviceMute
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetNearlinkDeviceMute_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "1234567890";
    AudioStreamType streamType_1 = STREAM_MUSIC;
    bool isMute = true;

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = "1234567890";
    deviceDesc.mediaVolume_ = 4;
    deviceDesc.callVolume_ = 4;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;

    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);

    int32_t ret =  sleAudioDeviceManager_->SetNearlinkDeviceMute(device, streamType_1, isMute);
    EXPECT_EQ(ret, SUCCESS);

    AudioStreamType streamType_2 = STREAM_MEDIA;
    ret =  sleAudioDeviceManager_->SetNearlinkDeviceMute(device, streamType_2, isMute);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test SetNearlinkDeviceVolumeLevel
 * @tc.number: SetNearlinkDeviceVolumeLevel_001
 * @tc.desc  : Test SleAudioDeviceManager::SetNearlinkDeviceVolumeLevel
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetNearlinkDeviceVolumeLevel_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "1234567890";
    AudioStreamType streamType = STREAM_MUSIC;
    int32_t volumeLevel = 4;
    VolumeScale volume = volumeLevel;

    int32_t ret =  sleAudioDeviceManager_->SetNearlinkDeviceVolume(device, streamType, volume);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test SetNearlinkDeviceVolumeLevel
 * @tc.number: SetNearlinkDeviceVolumeLevel_002
 * @tc.desc  : Test SleAudioDeviceManager::SetNearlinkDeviceVolumeLevel
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetNearlinkDeviceVolumeLevel_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "1234567890";
    AudioStreamType streamType = STREAM_MUSIC;
    int32_t volumeLevel = 4;
    VolumeScale volume = volumeLevel;

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = "1234567890";
    deviceDesc.mediaVolume_ = 4;
    deviceDesc.callVolume_ = 4;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;

    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);

    int32_t ret =  sleAudioDeviceManager_->SetNearlinkDeviceVolume(device, streamType, volume);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test GetVolumeLevelByVolumeType
 * @tc.number: GetVolumeLevelByVolumeType_001
 * @tc.desc  : Test SleAudioDeviceManager::GetVolumeLevelByVolumeType
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetVolumeLevelByVolumeType_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioVolumeType volumeType = STREAM_MUSIC;

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = "1234567890";

    int32_t ret =  sleAudioDeviceManager_->GetVolumeLevelByVolumeType(volumeType, deviceDesc);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test GetVolumeLevelByVolumeType
 * @tc.number: GetVolumeLevelByVolumeType_002
 * @tc.desc  : Test SleAudioDeviceManager::GetVolumeLevelByVolumeType
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetVolumeLevelByVolumeType_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioVolumeType volumeType = STREAM_ENFORCED_AUDIBLE;

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = "1234567890";
    deviceDesc.callVolume_ = 4;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);

    int32_t ret =  sleAudioDeviceManager_->GetVolumeLevelByVolumeType(volumeType, deviceDesc);
    EXPECT_EQ(ret, 0);
}

/**
 * @tc.name  : Test GetVolumeLevelByVolumeType
 * @tc.number: GetVolumeLevelByVolumeType_003
 * @tc.desc  : Test SleAudioDeviceManager::GetVolumeLevelByVolumeType
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetVolumeLevelByVolumeType_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioVolumeType volumeType = STREAM_VOICE_CALL;

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = "LocalDevice";
    deviceDesc.mediaVolume_ = 4;
    deviceDesc.callVolume_ = 4;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);

    std::string device = "LocalDevice";
    SleVolumeConfigInfo volumeConfigInfo_1;
    SleVolumeConfigInfo volumeConfigInfo_2;

    sleAudioDeviceManager_->deviceVolumeConfigInfo_[device].first = volumeConfigInfo_1;
    sleAudioDeviceManager_->deviceVolumeConfigInfo_[device].second = volumeConfigInfo_2;

    int32_t ret =  sleAudioDeviceManager_->GetVolumeLevelByVolumeType(volumeType, deviceDesc);
    EXPECT_EQ(ret, -1);
}

/**
 * @tc.name  : Test SetDeviceAbsVolume.
 * @tc.number: SetDeviceAbsVolume_005
 * @tc.desc  : Test SleAudioDeviceManager::SetDeviceAbsVolume.
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetDeviceAbsVolume_005, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "1234567890";
    AudioStreamType streamType1 = STREAM_MUSIC;
    AudioStreamType streamType2 = STREAM_RING;
    int32_t volume = 4;

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = "1234567890";
    deviceDesc.mediaVolume_ = 4;
    deviceDesc.callVolume_ = 4;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;

    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);

    int32_t ret = sleAudioDeviceManager_->SetDeviceAbsVolume(device, streamType1, volume);
    EXPECT_EQ(ret, SUCCESS);
    ret = sleAudioDeviceManager_->SetDeviceAbsVolume(device, streamType2, volume);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test SetNearlinkDeviceVolumeLevel
 * @tc.number: SetNearlinkDeviceVolumeLevel_003
 * @tc.desc  : Test SleAudioDeviceManager::SetNearlinkDeviceVolumeLevel
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetNearlinkDeviceVolumeLevel_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "1234567890";
    AudioStreamType streamType = STREAM_RING;
    int32_t volumeLevel = 4;
    VolumeScale volume = volumeLevel;

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = "1234567890";
    deviceDesc.mediaVolume_ = 4;
    deviceDesc.callVolume_ = 4;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;

    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);

    int32_t ret =  sleAudioDeviceManager_->SetNearlinkDeviceVolume(device, streamType, volume);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test SetNearlinkDeviceVolumeLevel
 * @tc.number: SetNearlinkDeviceVolumeLevel_004
 * @tc.desc  : Test SleAudioDeviceManager::SetNearlinkDeviceVolumeLevel
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetNearlinkDeviceVolumeLevel_004, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "1234567890";
    AudioStreamType streamType = STREAM_VOICE_CALL;
    int32_t volumeLevel = 4;
    VolumeScale volume = {volumeLevel, volumeLevel};

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = "1234567890";
    deviceDesc.mediaVolume_ = 4;
    deviceDesc.callVolume_ = 4;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;

    EXPECT_EQ(sleAudioDeviceManager_->SetNearlinkDeviceVolume(device, STREAM_VOICE_CALL, volume),
        ERR_INVALID_PARAM);
    EXPECT_EQ(sleAudioDeviceManager_->GetVolumeDegreeByVolumeType(STREAM_MUSIC, deviceDesc),
        ERR_INVALID_PARAM);

    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);

    int32_t ret =  sleAudioDeviceManager_->SetNearlinkDeviceVolume(device, streamType, volume);
    EXPECT_EQ(ret, SUCCESS);

    streamType = STREAM_VOICE_CALL;
    volume = -4;
    ret =  sleAudioDeviceManager_->SetNearlinkDeviceVolume(device, streamType, volume);
    EXPECT_EQ(ret, SUCCESS);

    streamType = STREAM_RING;
    volume = 4;
    ret =  sleAudioDeviceManager_->SetNearlinkDeviceVolume(device, streamType, volume);
    EXPECT_EQ(ret, SUCCESS);

    volume = {14, 14};
    VolumeScale volume1 = -1;
    sleAudioDeviceManager_->SetNearlinkDeviceVolume(device, STREAM_MUSIC, volume);
    sleAudioDeviceManager_->SetNearlinkDeviceVolume(device, STREAM_VOICE_CALL, volume1);
    sleAudioDeviceManager_->SetNearlinkDeviceVolume(device, STREAM_VOICE_CALL, volume);
    EXPECT_EQ(sleAudioDeviceManager_->GetVolumeDegreeByVolumeType(STREAM_MUSIC, deviceDesc), volume.volumeDegree_);
    EXPECT_EQ(sleAudioDeviceManager_->GetVolumeDegreeByVolumeType(STREAM_VOICE_CALL, deviceDesc), volume.volumeDegree_);
}

/**
 * @tc.name  : Test GetNearlinkStreamTypeMapByDevice
 * @tc.number: GetNearlinkStreamTypeMapByDevice_001
 * @tc.desc  : Test SleAudioDeviceManager::GetNearlinkStreamTypeMapByDevice with empty device
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetNearlinkStreamTypeMapByDevice_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    std::string deviceAddr = "EmptyDevice";

    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(deviceAddr);

    EXPECT_TRUE(streamTypeMap.empty());
}

/**
 * @tc.name  : Test GetNearlinkStreamTypeMapByDevice
 * @tc.number: GetNearlinkStreamTypeMapByDevice_002
 * @tc.desc  : Test SleAudioDeviceManager::GetNearlinkStreamTypeMapByDevice with single session
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetNearlinkStreamTypeMapByDevice_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    std::string deviceAddr = "SingleSessionDevice";
    uint32_t streamType = SLE_AUDIO_STREAM_MUSIC;
    uint32_t sessionId = 3001;

    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, streamType, sessionId, true);

    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(deviceAddr);

    EXPECT_EQ(streamTypeMap.size(), 1);
    EXPECT_TRUE(streamTypeMap.find(streamType) != streamTypeMap.end());
    EXPECT_EQ(streamTypeMap[streamType].size(), 1);
    EXPECT_TRUE(streamTypeMap[streamType].find(sessionId) != streamTypeMap[streamType].end());
}

/**
 * @tc.name  : Test GetNearlinkStreamTypeMapByDevice
 * @tc.number: GetNearlinkStreamTypeMapByDevice_003
 * @tc.desc  : Test SleAudioDeviceManager::GetNearlinkStreamTypeMapByDevice with multiple sessions
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetNearlinkStreamTypeMapByDevice_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    std::string deviceAddr = "MultiSessionDevice";
    uint32_t streamType = SLE_AUDIO_STREAM_MUSIC;
    uint32_t sessionId1 = 4001;
    uint32_t sessionId2 = 4002;
    uint32_t sessionId3 = 4003;

    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, streamType, sessionId1, true);
    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, streamType, sessionId2, true);
    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, streamType, sessionId3, true);

    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(deviceAddr);

    EXPECT_EQ(streamTypeMap.size(), 1);
    EXPECT_TRUE(streamTypeMap.find(streamType) != streamTypeMap.end());
    EXPECT_EQ(streamTypeMap[streamType].size(), 3);
}

/**
 * @tc.name  : Test GetNearlinkStreamTypeMapByDevice
 * @tc.number: GetNearlinkStreamTypeMapByDevice_004
 * @tc.desc  : Test SleAudioDeviceManager::GetNearlinkStreamTypeMapByDevice after session removal, and the shared
 *             stream type keeps started.
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetNearlinkStreamTypeMapByDevice_004, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    std::string deviceAddr = "RemoveSessionDevice";
    uint32_t streamType = SLE_AUDIO_STREAM_MUSIC;
    uint32_t sessionId1 = 5001;
    uint32_t sessionId2 = 5002;

    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, streamType, sessionId1, true);
    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, streamType, sessionId2, true);
    sleAudioDeviceManager_->startedSleStreamType_[deviceAddr][streamType].isStarted = true;

    auto streamTypeMap1 = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(deviceAddr);
    EXPECT_EQ(streamTypeMap1[streamType].size(), 2);

    sleAudioDeviceManager_->UpdateStreamTypeMap(deviceAddr, streamType, sessionId1, false);

    auto streamTypeMap2 = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(deviceAddr);
    EXPECT_EQ(streamTypeMap2[streamType].size(), 1);
    EXPECT_TRUE(streamTypeMap2[streamType].find(sessionId2) != streamTypeMap2[streamType].end());
    // The stream type is still shared by sessionId2, the removal must not stop it.
    EXPECT_TRUE(sleAudioDeviceManager_->startedSleStreamType_[deviceAddr][streamType].isStarted);
}

/**
 * @tc.name  : Test IsGameApp
 * @tc.number: IsGameApp_001
 * @tc.desc  : Test SleAudioDeviceManager::IsGameApp with invalid UID
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsGameApp_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    int32_t invalidUid = INVALID_UID;

    bool isGame = sleAudioDeviceManager_->IsGameApp(invalidUid);

    EXPECT_FALSE(isGame);
}

/**
 * @tc.name  : Test IsGameApp
 * @tc.number: IsGameApp_002
 * @tc.desc  : Test SleAudioDeviceManager::IsGameApp with non-game UID
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsGameApp_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    int32_t normalUid = 1000;

    bool isGame = sleAudioDeviceManager_->IsGameApp(normalUid);

    EXPECT_FALSE(isGame);
}

/**
 * @tc.name  : Test IsGameApp
 * @tc.number: IsGameApp_003
 * @tc.desc  : Test SleAudioDeviceManager::IsGameApp with game app UID
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsGameApp_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    int32_t gameUid = 1001;
    sleAudioDeviceManager_->clientTypeMap_[gameUid] = true;

    bool isGame = sleAudioDeviceManager_->IsGameApp(gameUid);

    EXPECT_TRUE(isGame);

    sleAudioDeviceManager_->clientTypeMap_.clear();
}

/**
 * @tc.name  : Test IsGameApp
 * @tc.number: IsGameApp_004
 * @tc.desc  : Test SleAudioDeviceManager::IsGameApp with cached result
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsGameApp_004, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    int32_t uid = 1002;
    sleAudioDeviceManager_->clientTypeMap_[uid] = false;

    bool isGame1 = sleAudioDeviceManager_->IsGameApp(uid);
    EXPECT_FALSE(isGame1);

    sleAudioDeviceManager_->clientTypeMap_[uid] = true;
    bool isGame2 = sleAudioDeviceManager_->IsGameApp(uid);
    EXPECT_TRUE(isGame2);

    sleAudioDeviceManager_->clientTypeMap_.clear();
}

/**
 * @tc.name  : Test GetSleStreamTypeByStreamUsage
 * @tc.number: GetSleStreamTypeByStreamUsage_004
 * @tc.desc  : Test GetSleStreamTypeByStreamUsage with non-game app
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleStreamTypeByStreamUsage_004, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    int32_t normalUid = 2000;
    StreamUsage streamUsage = STREAM_USAGE_GAME;

    uint32_t sleStreamType = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage, normalUid);

    EXPECT_EQ(sleStreamType, SLE_AUDIO_STREAM_GAME);
}

/**
 * @tc.name  : Test GetSleStreamTypeByStreamUsage
 * @tc.number: GetSleStreamTypeByStreamUsage_005
 * @tc.desc  : Test GetSleStreamTypeByStreamUsage with game app and media usage
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleStreamTypeByStreamUsage_005, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    int32_t gameUid = 2001;
    sleAudioDeviceManager_->clientTypeMap_[gameUid] = true;

    StreamUsage streamUsage = STREAM_USAGE_MEDIA;

    uint32_t sleStreamType = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage, gameUid);

    EXPECT_EQ(sleStreamType, SLE_AUDIO_STREAM_GAME);

    sleAudioDeviceManager_->clientTypeMap_.clear();
}

/**
 * @tc.name  : Test GetSleStreamTypeByStreamUsage
 * @tc.number: GetSleStreamTypeByStreamUsage_006
 * @tc.desc  : Test GetSleStreamTypeByStreamUsage with game app and unsupported usage
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleStreamTypeByStreamUsage_006, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    int32_t gameUid = 2002;
    sleAudioDeviceManager_->clientTypeMap_[gameUid] = true;

    StreamUsage streamUsage = STREAM_USAGE_NOTIFICATION;

    uint32_t sleStreamType = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage, gameUid);

    EXPECT_EQ(sleStreamType, SLE_AUDIO_STREAM_UNDEFINED);

    sleAudioDeviceManager_->clientTypeMap_.clear();
}

/**
 * @tc.name  : Test GetSleStreamTypeByStreamUsage
 * @tc.number: GetSleStreamTypeByStreamUsage_007
 * @tc.desc  : Test GetSleStreamTypeByStreamUsage with game app and music usage
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleStreamTypeByStreamUsage_007, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    int32_t gameUid = 2003;
    sleAudioDeviceManager_->clientTypeMap_[gameUid] = true;

    StreamUsage streamUsage = STREAM_USAGE_MUSIC;

    uint32_t sleStreamType = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage, gameUid);

    EXPECT_EQ(sleStreamType, SLE_AUDIO_STREAM_GAME);

    sleAudioDeviceManager_->clientTypeMap_.clear();
}

/**
 * @tc.name  : Test StartPlaying edge case
 * @tc.number: StartPlaying_EdgeCase_001
 * @tc.desc  : Test StartPlaying with already started stream
 */
HWTEST(SleAudioDeviceManagerUnitTest, StartPlaying_EdgeCase_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "AlreadyStartedDevice";
    uint32_t streamType = SLE_AUDIO_STREAM_MUSIC;

    sleAudioDeviceManager_->UpdateStreamTypeMap(device, streamType, 6001, true);
    int32_t ret1 = sleAudioDeviceManager_->StartPlaying(device, streamType);
    EXPECT_EQ(ret1, SUCCESS);

    int32_t ret2 = sleAudioDeviceManager_->StartPlaying(device, streamType);
    EXPECT_EQ(ret2, SUCCESS);
}

/**
 * @tc.name  : Test UpdateStreamTypeMap edge case
 * @tc.number: UpdateStreamTypeMap_EdgeCase_001
 * @tc.desc  : Test UpdateStreamTypeMap with session removal
 */
HWTEST(SleAudioDeviceManagerUnitTest, UpdateStreamTypeMap_EdgeCase_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "RemovalDevice";
    uint32_t streamType = SLE_AUDIO_STREAM_MUSIC;
    uint32_t sessionId = 7001;

    sleAudioDeviceManager_->UpdateStreamTypeMap(device, streamType, sessionId, true);

    auto streamTypeMap1 = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(device);
    EXPECT_EQ(streamTypeMap1.size(), 1);

    sleAudioDeviceManager_->UpdateStreamTypeMap(device, streamType, sessionId, false);

    auto streamTypeMap2 = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(device);
    EXPECT_TRUE(streamTypeMap2.empty());
}

/**
 * @tc.name  : Test UpdateSleStreamTypeCount edge case
 * @tc.number: UpdateSleStreamTypeCount_EdgeCase_001
 * @tc.desc  : Test UpdateSleStreamTypeCount for move scenario
 */
HWTEST(SleAudioDeviceManagerUnitTest, UpdateSleStreamTypeCount_EdgeCase_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::shared_ptr<AudioStreamDescriptor> streamDesc =
        std::make_shared<AudioStreamDescriptor>();
    streamDesc->sessionId_ = 8001;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc->rendererInfo_ = AudioRendererInfo();
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_MEDIA;
    streamDesc->streamStatus_ = STREAM_STATUS_STARTED;

    std::shared_ptr<AudioDeviceDescriptor> oldDeviceDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    oldDeviceDesc->macAddress_ = "OldDevice";
    std::shared_ptr<AudioDeviceDescriptor> newDeviceDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    newDeviceDesc->macAddress_ = "NewDevice";

    streamDesc->oldDeviceDescs_.push_back(oldDeviceDesc);
    streamDesc->newDeviceDescs_.push_back(newDeviceDesc);

    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, false);

    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice("NewDevice");
    EXPECT_FALSE(streamTypeMap.empty());
}

/**
 * @tc.name  : Test UpdateSleStreamTypeCount edge case
 * @tc.number: UpdateSleStreamTypeCount_EdgeCase_002
 * @tc.desc  : Test UpdateSleStreamTypeCount with isRemoved=true for move scenario
 */
HWTEST(SleAudioDeviceManagerUnitTest, UpdateSleStreamTypeCount_EdgeCase_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::shared_ptr<AudioStreamDescriptor> streamDesc =
        std::make_shared<AudioStreamDescriptor>();
    streamDesc->sessionId_ = 9001;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc->rendererInfo_ = AudioRendererInfo();
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_MEDIA;
    streamDesc->streamStatus_ = STREAM_STATUS_STARTED;

    std::shared_ptr<AudioDeviceDescriptor> oldDeviceDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    oldDeviceDesc->macAddress_ = "OldNearlinkDevice";
    std::shared_ptr<AudioDeviceDescriptor> newDeviceDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    newDeviceDesc->macAddress_ = "NewSpeakerDevice";

    streamDesc->oldDeviceDescs_.push_back(oldDeviceDesc);
    streamDesc->newDeviceDescs_.push_back(newDeviceDesc);

    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, true);

    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice("OldNearlinkDevice");
    EXPECT_TRUE(streamTypeMap.empty());
}

/**
 * @tc.name  : Test SetNearlinkDeviceMute edge case
 * @tc.number: SetNearlinkDeviceMute_EdgeCase_001
 * @tc.desc  : Test SetNearlinkDeviceMute for STREAM_VOICE_CALL
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetNearlinkDeviceMute_EdgeCase_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "VoiceCallDevice";

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = device;
    deviceDesc.mediaVolume_ = 5;
    deviceDesc.callVolume_ = 5;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;

    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);

    AudioStreamType streamType = STREAM_VOICE_CALL;
    bool isMute = true;

    int32_t ret = sleAudioDeviceManager_->SetNearlinkDeviceMute(device, streamType, isMute);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test SetNearlinkDeviceMute edge case
 * @tc.number: SetNearlinkDeviceMute_EdgeCase_002
 * @tc.desc  : Test SetNearlinkDeviceMute toggle on/off
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetNearlinkDeviceMute_EdgeCase_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "MuteToggleDevice";

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = device;
    deviceDesc.mediaVolume_ = 6;
    deviceDesc.callVolume_ = 6;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;

    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);

    AudioStreamType streamType = STREAM_MUSIC;

    sleAudioDeviceManager_->SetNearlinkDeviceMute(device, streamType, true);

    AudioDeviceDescriptor getVolDesc = {};
    getVolDesc.macAddress_ = device;
    int32_t volLevel1 = sleAudioDeviceManager_->GetVolumeLevelByVolumeType(streamType, getVolDesc);
    EXPECT_EQ(volLevel1, 0);

    sleAudioDeviceManager_->SetNearlinkDeviceMute(device, streamType, false);

    int32_t volLevel2 = sleAudioDeviceManager_->GetVolumeLevelByVolumeType(streamType, getVolDesc);
    EXPECT_EQ(volLevel2, 6);
}

/**
 * @tc.name  : Test GetVolumeLevelByVolumeType edge case
 * @tc.number: GetVolumeLevelByVolumeType_EdgeCase_001
 * @tc.desc  : Test GetVolumeLevelByVolumeType when mute is true
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetVolumeLevelByVolumeType_EdgeCase_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "MuteVolumeDevice";

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = device;
    deviceDesc.mediaVolume_ = 7;
    deviceDesc.callVolume_ = 7;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;

    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);

    AudioStreamType streamType = STREAM_MUSIC;
    sleAudioDeviceManager_->SetNearlinkDeviceMute(device, streamType, true);

    AudioDeviceDescriptor getVolDesc = {};
    getVolDesc.macAddress_ = device;
    int32_t volLevel = sleAudioDeviceManager_->GetVolumeLevelByVolumeType(streamType, getVolDesc);

    EXPECT_EQ(volLevel, 0);
}

/**
 * @tc.name  : Test Multiple sessions for same stream type
 * @tc.number: MultipleSessions_001
 * @tc.desc  : Test handling multiple sessions for the same stream type
 */
HWTEST(SleAudioDeviceManagerUnitTest, MultipleSessions_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "MultiSessionTestDevice";
    uint32_t streamType = SLE_AUDIO_STREAM_MUSIC;
    uint32_t sessionId1 = 10001;
    uint32_t sessionId2 = 10002;
    uint32_t sessionId3 = 10003;

    sleAudioDeviceManager_->UpdateStreamTypeMap(device, streamType, sessionId1, true);
    sleAudioDeviceManager_->UpdateStreamTypeMap(device, streamType, sessionId2, true);
    sleAudioDeviceManager_->UpdateStreamTypeMap(device, streamType, sessionId3, true);

    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(device);
    EXPECT_EQ(streamTypeMap.size(), 1);
    EXPECT_EQ(streamTypeMap[streamType].size(), 3);

    sleAudioDeviceManager_->UpdateStreamTypeMap(device, streamType, sessionId2, false);

    auto streamTypeMap2 = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(device);
    EXPECT_EQ(streamTypeMap2[streamType].size(), 2);
    EXPECT_TRUE(streamTypeMap2[streamType].find(sessionId1) != streamTypeMap2[streamType].end());
    EXPECT_TRUE(streamTypeMap2[streamType].find(sessionId3) != streamTypeMap2[streamType].end());
}

/**
 * @tc.name  : Test Moving from nearlink to other devices
 * @tc.number: NearlinkMove_001
 * @tc.desc  : Test moving audio stream from nearlink to speaker
 */
HWTEST(SleAudioDeviceManagerUnitTest, NearlinkMove_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string nearlinkDevice = "NearlinkToSpeakerDevice";
    uint32_t streamType = SLE_AUDIO_STREAM_MUSIC;
    uint32_t sessionId = 11001;

    sleAudioDeviceManager_->UpdateStreamTypeMap(nearlinkDevice, streamType, sessionId, true);

    std::shared_ptr<AudioStreamDescriptor> streamDesc =
        std::make_shared<AudioStreamDescriptor>();
    streamDesc->sessionId_ = sessionId;
    streamDesc->audioMode_ = AUDIO_MODE_PLAYBACK;
    streamDesc->rendererInfo_ = AudioRendererInfo();
    streamDesc->rendererInfo_.streamUsage = STREAM_USAGE_MEDIA;
    streamDesc->streamStatus_ = STREAM_STATUS_STARTED;

    std::shared_ptr<AudioDeviceDescriptor> oldDeviceDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_NEARLINK, OUTPUT_DEVICE);
    oldDeviceDesc->macAddress_ = nearlinkDevice;
    std::shared_ptr<AudioDeviceDescriptor> newDeviceDesc =
        std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    newDeviceDesc->macAddress_ = "SpeakerDevice";

    streamDesc->oldDeviceDescs_.push_back(oldDeviceDesc);
    streamDesc->newDeviceDescs_.push_back(newDeviceDesc);

    sleAudioDeviceManager_->UpdateSleStreamTypeCount(streamDesc, false);

    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(nearlinkDevice);
    EXPECT_TRUE(streamTypeMap.empty());
}

/**
 * @tc.name  : Test Multiple stream types on same device
 * @tc.number: MultipleStreamTypes_001
 * @tc.desc  : Test handling multiple stream types on the same device
 */
HWTEST(SleAudioDeviceManagerUnitTest, MultipleStreamTypes_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    std::string device = "MultiStreamTypeDevice";
    uint32_t musicSession = 12001;
    uint32_t ringSession = 12002;
    uint32_t gameSession = 12003;

    sleAudioDeviceManager_->UpdateStreamTypeMap(device, SLE_AUDIO_STREAM_MUSIC, musicSession, true);
    sleAudioDeviceManager_->UpdateStreamTypeMap(device, SLE_AUDIO_STREAM_RING, ringSession, true);
    sleAudioDeviceManager_->UpdateStreamTypeMap(device, SLE_AUDIO_STREAM_GAME, gameSession, true);

    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(device);
    EXPECT_EQ(streamTypeMap.size(), 3);
    EXPECT_TRUE(streamTypeMap.find(SLE_AUDIO_STREAM_MUSIC) != streamTypeMap.end());
    EXPECT_TRUE(streamTypeMap.find(SLE_AUDIO_STREAM_RING) != streamTypeMap.end());
    EXPECT_TRUE(streamTypeMap.find(SLE_AUDIO_STREAM_GAME) != streamTypeMap.end());
}

/**
 * @tc.name  : Test GetVolumeLevelByVolumeType for all stream types
 * @tc.number: GetVolumeLevelByVolumeType_004
 * @tc.desc  : Test GetVolumeLevelByVolumeType returns 0 for unsupported stream types
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetVolumeLevelByVolumeType_004, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "UnsupportedStreamDevice";

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = device;
    deviceDesc.mediaVolume_ = 8;
    deviceDesc.callVolume_ = 8;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;

    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);

    AudioVolumeType unsupportedVolumeType = STREAM_NOTIFICATION;

    int32_t volLevel = sleAudioDeviceManager_->GetVolumeLevelByVolumeType(unsupportedVolumeType, deviceDesc);
    EXPECT_EQ(volLevel, 0);
}

/**
 * @tc.name  : Test StartPlaying with extended timeout
 * @tc.number: StartPlaying_ExtendedTimeout_001
 * @tc.desc  : Test StartPlaying with extended timeout for specific stream types
 */
HWTEST(SleAudioDeviceManagerUnitTest, StartPlaying_ExtendedTimeout_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    deviceDesc.macAddress_ = "ExtendedTimeoutDevice";

    StreamUsage streamUsage = STREAM_USAGE_VOICE_MESSAGE;

    int32_t ret = sleAudioDeviceManager_->StartPlaying(deviceDesc, streamUsage);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test concurrent stream management
 * @tc.number: ConcurrentStreams_001
 * @tc.desc  : Test managing multiple concurrent streams on different devices
 */
HWTEST(SleAudioDeviceManagerUnitTest, ConcurrentStreams_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();

    std::string device1 = "ConcurrentDevice1";
    std::string device2 = "ConcurrentDevice2";
    uint32_t sessionId1 = 13001;
    uint32_t sessionId2 = 13002;

    sleAudioDeviceManager_->UpdateStreamTypeMap(device1, SLE_AUDIO_STREAM_MUSIC, sessionId1, true);
    sleAudioDeviceManager_->UpdateStreamTypeMap(device2, SLE_AUDIO_STREAM_RING, sessionId2, true);

    auto streamTypeMap1 = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(device1);
    auto streamTypeMap2 = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(device2);

    EXPECT_EQ(streamTypeMap1.size(), 1);
    EXPECT_EQ(streamTypeMap2.size(), 1);
    EXPECT_TRUE(streamTypeMap1.find(SLE_AUDIO_STREAM_MUSIC) != streamTypeMap1.end());
    EXPECT_TRUE(streamTypeMap2.find(SLE_AUDIO_STREAM_RING) != streamTypeMap2.end());
}

/**
 * @tc.name  : Test device removal with active streams
 * @tc.number: DeviceRemoval_001
 * @tc.desc  : Test removing device with active streams
 */
HWTEST(SleAudioDeviceManagerUnitTest, DeviceRemoval_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string device = "RemovalWithActiveStreams";
    uint32_t sessionId = 14001;

    sleAudioDeviceManager_->UpdateStreamTypeMap(device, SLE_AUDIO_STREAM_MUSIC, sessionId, true);

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = device;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    deviceDesc.connectState_ = CONNECTED;

    sleAudioDeviceManager_->RemoveNearlinkDevice(deviceDesc);

    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(device);
    EXPECT_TRUE(streamTypeMap.empty());
}

/**
 * @tc.name  : Test GetMuteStatusByVolumeType
 * @tc.number: GetMuteStatusByVolumeType_001
 * @tc.desc  : Test SleAudioDeviceManager::GetMuteStatusByVolumeType
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetMuteStatusByVolumeType_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioVolumeType volumeType = STREAM_MUSIC;
    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = "1234567890";
    deviceDesc.callVolume_ = 4;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);
    std::string nearLinkDevice = deviceDesc.macAddress_;

    bool ret =  sleAudioDeviceManager_->GetMuteStatusByVolumeType(volumeType, nearLinkDevice);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test GetMuteStatusByVolumeType
 * @tc.number: GetMuteStatusByVolumeType_002
 * @tc.desc  : Test SleAudioDeviceManager::GetMuteStatusByVolumeType
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetMuteStatusByVolumeType_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioVolumeType volumeType = STREAM_ENFORCED_AUDIBLE;

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = "1234567890";
    deviceDesc.callVolume_ = 4;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);
    std::string nearLinkDevice = deviceDesc.macAddress_;

    bool ret =  sleAudioDeviceManager_->GetMuteStatusByVolumeType(volumeType, nearLinkDevice);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test GetMuteStatusByVolumeType
 * @tc.number: GetMuteStatusByVolumeType_003
 * @tc.desc  : Test SleAudioDeviceManager::GetMuteStatusByVolumeType
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetMuteStatusByVolumeType_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioVolumeType volumeType = STREAM_VOICE_CALL;

    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.macAddress_ = "1234567890";
    deviceDesc.callVolume_ = 4;
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    sleAudioDeviceManager_->AddNearlinkDevice(deviceDesc);
    std::string nearLinkDevice = deviceDesc.macAddress_;

    bool ret =  sleAudioDeviceManager_->GetMuteStatusByVolumeType(volumeType, nearLinkDevice);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test GetMuteStatusByVolumeType
 * @tc.number: GetMuteStatusByVolumeType_004
 * @tc.desc  : Test SleAudioDeviceManager::GetMuteStatusByVolumeType
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetMuteStatusByVolumeType_004, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    AudioVolumeType volumeType = STREAM_MUSIC;

    AudioDeviceDescriptor deviceDesc = {};
    std::string nearLinkDevice = "1234567890";
    bool ret =  sleAudioDeviceManager_->GetMuteStatusByVolumeType(volumeType, nearLinkDevice);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test IsAudioLoopbackSupported
 * @tc.number: IsAudioLoopbackSupported_001
 * @tc.desc  : Test SleAudioDeviceManager::IsAudioLoopbackSupported
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsAudioLoopbackSupported_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    std::string remoteAddr = "1234567890";
    bool ret = sleAudioDeviceManager_->IsAudioLoopbackSupported(remoteAddr);
    EXPECT_TRUE(ret);
}

/**
 * @tc.name  : Test IsAudioLoopbackSupported
 * @tc.number: IsAudioLoopbackSupported_002
 * @tc.desc  : Test SleAudioDeviceManager::IsAudioLoopbackSupported with empty address
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsAudioLoopbackSupported_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    std::string remoteAddr = "";
    bool ret = sleAudioDeviceManager_->IsAudioLoopbackSupported(remoteAddr);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test IsAudioLoopbackSupported
 * @tc.number: IsAudioLoopbackSupported_003
 * @tc.desc  : Test SleAudioDeviceManager::IsAudioLoopbackSupported with null callback
 */
HWTEST(SleAudioDeviceManagerUnitTest, IsAudioLoopbackSupported_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback = nullptr;
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    std::string remoteAddr = "1234567890";
    bool ret = sleAudioDeviceManager_->IsAudioLoopbackSupported(remoteAddr);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test GetSleStreamTypeByStreamUsage with isLoopback parameter
 * @tc.number: GetSleStreamTypeByStreamUsage_Loopback_001
 * @tc.desc  : Test SleAudioDeviceManager::GetSleStreamTypeByStreamUsage with isLoopback=true
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleStreamTypeByStreamUsage_Loopback_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    StreamUsage streamUsage = STREAM_USAGE_MUSIC;
    int32_t uid = INVALID_UID;
    bool isLoopback = true;
    uint32_t ret = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage, uid, isLoopback);
    EXPECT_EQ(ret, SLE_AUDIO_STREAM_SING);
}

/**
 * @tc.name  : Test GetSleStreamTypeByStreamUsage with isLoopback parameter
 * @tc.number: GetSleStreamTypeByStreamUsage_Loopback_002
 * @tc.desc  : Test SleAudioDeviceManager::GetSleStreamTypeByStreamUsage with isLoopback=false
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleStreamTypeByStreamUsage_Loopback_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    StreamUsage streamUsage = STREAM_USAGE_MUSIC;
    int32_t uid = INVALID_UID;
    bool isLoopback = false;
    uint32_t ret = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage, uid, isLoopback);
    EXPECT_EQ(ret, SLE_AUDIO_STREAM_MUSIC);
}

/**
 * @tc.name  : Test GetSleStreamTypeByStreamUsage with isLoopback parameter
 * @tc.number: GetSleStreamTypeByStreamUsage_Loopback_003
 * @tc.desc  : Test SleAudioDeviceManager::GetSleStreamTypeByStreamUsage with isLoopback=true and non-music usage
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetSleStreamTypeByStreamUsage_Loopback_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    StreamUsage streamUsage = STREAM_USAGE_VOICE_MESSAGE;
    int32_t uid = INVALID_UID;
    bool isLoopback = true;
    uint32_t ret = sleAudioDeviceManager_->GetSleStreamTypeByStreamUsage(streamUsage, uid, isLoopback);
    EXPECT_EQ(ret, SLE_AUDIO_STREAM_UNDEFINED);
}

/**
 * @tc.name  : Test SetActiveDevice with isLoopback parameter
 * @tc.number: SetActiveDevice_Loopback_001
 * @tc.desc  : Test SleAudioDeviceManager::SetActiveDevice with isLoopback=true
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetActiveDevice_Loopback_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    deviceDesc.macAddress_ = "LocalDevice";
    StreamUsage streamUsage = STREAM_USAGE_MUSIC;
    int32_t uid = INVALID_UID;
    bool isLoopback = true;
    int32_t ret = sleAudioDeviceManager_->SetActiveDevice(deviceDesc, streamUsage, uid, isLoopback);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test SetActiveDevice with isLoopback parameter
 * @tc.number: SetActiveDevice_Loopback_002
 * @tc.desc  : Test SleAudioDeviceManager::SetActiveDevice with isLoopback=false
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetActiveDevice_Loopback_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    deviceDesc.macAddress_ = "LocalDevice";
    StreamUsage streamUsage = STREAM_USAGE_MUSIC;
    int32_t uid = INVALID_UID;
    bool isLoopback = false;
    int32_t ret = sleAudioDeviceManager_->SetActiveDevice(deviceDesc, streamUsage, uid, isLoopback);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test StartPlaying with isLoopback parameter
 * @tc.number: StartPlaying_Loopback_001
 * @tc.desc  : Test SleAudioDeviceManager::StartPlaying with isLoopback=true
 */
HWTEST(SleAudioDeviceManagerUnitTest, StartPlaying_Loopback_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    deviceDesc.macAddress_ = "LocalDevice";
    StreamUsage streamUsage = STREAM_USAGE_MUSIC;
    int32_t uid = INVALID_UID;
    bool isLoopback = true;
    int32_t ret = sleAudioDeviceManager_->StartPlaying(deviceDesc, streamUsage, uid, isLoopback);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test StartPlaying with isLoopback parameter
 * @tc.number: StartPlaying_Loopback_002
 * @tc.desc  : Test SleAudioDeviceManager::StartPlaying with isLoopback=false
 */
HWTEST(SleAudioDeviceManagerUnitTest, StartPlaying_Loopback_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK;
    deviceDesc.macAddress_ = "LocalDevice";
    StreamUsage streamUsage = STREAM_USAGE_MUSIC;
    int32_t uid = INVALID_UID;
    bool isLoopback = false;
    int32_t ret = sleAudioDeviceManager_->StartPlaying(deviceDesc, streamUsage, uid, isLoopback);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test SetActiveDevice with SourceType and isLoopback parameter
 * @tc.number: SetActiveDevice_SourceType_Loopback_001
 * @tc.desc  : Test SleAudioDeviceManager::SetActiveDevice with SourceType and isLoopback=true
 */
HWTEST(SleAudioDeviceManagerUnitTest, SetActiveDevice_SourceType_Loopback_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK_IN;
    deviceDesc.macAddress_ = "LocalDevice";
    SourceType sourceType = SOURCE_TYPE_VIRTUAL_CAPTURE;
    int32_t uid = INVALID_UID;
    bool isLoopback = true;
    int32_t ret = sleAudioDeviceManager_->SetActiveDevice(deviceDesc, sourceType, uid, isLoopback);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test StartPlaying with SourceType and isLoopback parameter
 * @tc.number: StartPlaying_SourceType_Loopback_001
 * @tc.desc  : Test SleAudioDeviceManager::StartPlaying with SourceType and isLoopback=true
 */
HWTEST(SleAudioDeviceManagerUnitTest, StartPlaying_SourceType_Loopback_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);
    AudioDeviceDescriptor deviceDesc = {};
    deviceDesc.deviceType_ = DEVICE_TYPE_NEARLINK_IN;
    deviceDesc.macAddress_ = "LocalDevice";
    SourceType sourceType = SOURCE_TYPE_VIRTUAL_CAPTURE;
    int32_t uid = INVALID_UID;
    bool isLoopback = true;
    int32_t ret = sleAudioDeviceManager_->StartPlaying(deviceDesc, sourceType, uid, isLoopback);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test GetDeviceProductId with null callback.
 * @tc.number: GetDeviceProductId_001
 * @tc.desc  : Test SleAudioDeviceManager::GetDeviceProductId returns ERR_INVALID_PARAM when callback is null.
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetDeviceProductId_001, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback = nullptr;
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string remoteAddr = "1234567890";
    std::string productId;
    int32_t ret = sleAudioDeviceManager_->GetDeviceProductId(remoteAddr, productId);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);
}

/**
 * @tc.name  : Test GetDeviceProductId with valid callback.
 * @tc.number: GetDeviceProductId_002
 * @tc.desc  : Test SleAudioDeviceManager::GetDeviceProductId delegates to callback.
 */
HWTEST(SleAudioDeviceManagerUnitTest, GetDeviceProductId_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    std::string remoteAddr = "1234567890";
    std::string productId;
    int32_t ret = sleAudioDeviceManager_->GetDeviceProductId(remoteAddr, productId);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test MigrateVirtualCallStreams with streams that need no migration.
 * @tc.number: MigrateVirtualCallStreams_002
 * @tc.desc  : Test the virtual call stream, the audio scene owner stream, the non-voip recorded stream, the stopped
 *             stream and the standby stream are not migrated.
 */
HWTEST(SleAudioDeviceManagerUnitTest, MigrateVirtualCallStreams_002, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    int32_t streamUid = 100;
    AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(0);
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);

    // The uid is still a virtual call, the recorded voip stream is not migrated.
    std::string virtualAddr = "MigrateVirtualCallDevice";
    std::shared_ptr<AudioStreamDescriptor> virtualDesc =
        BuildNearlinkStreamDesc(7003, streamUid, virtualAddr, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(*virtualDesc->newDeviceDescs_.front(),
        STREAM_USAGE_VOICE_COMMUNICATION, streamUid, false), SUCCESS);
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(virtualDesc, false);
    sleAudioDeviceManager_->MigrateVirtualCallStreams();
    EXPECT_TRUE(callback->stoppedStreamTypes.empty());
    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(virtualAddr);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOIP].count(7003), 1u);

    // The uid is still a virtual call and it owns the audio scene, the recorded voip stream keeps its type.
    AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(streamUid);
    sleAudioDeviceManager_->MigrateVirtualCallStreams();
    EXPECT_TRUE(callback->stoppedStreamTypes.empty());
    streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(virtualAddr);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOIP].count(7003), 1u);
    AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(0);

    // Drop the voip stream before the next scenario so it is not migrated by mistake.
    sleAudioDeviceManager_->startedSleStreamType_.erase(virtualAddr);
    callback->stoppedStreamTypes.clear();

    // A recorded non-voip stream is not considered by the migration.
    std::string musicAddr = "MigrateMusicDevice";
    std::shared_ptr<AudioStreamDescriptor> musicDesc =
        BuildNearlinkStreamDesc(7004, streamUid, musicAddr, true);
    musicDesc->rendererInfo_.streamUsage = STREAM_USAGE_MUSIC;
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(*musicDesc->newDeviceDescs_.front(),
        STREAM_USAGE_MUSIC, streamUid, false), SUCCESS);
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(musicDesc, false);
    sleAudioDeviceManager_->MigrateVirtualCallStreams();
    EXPECT_TRUE(callback->stoppedStreamTypes.empty());
    streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(musicAddr);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_MUSIC].count(7004), 1u);

    // A stopped stream that was never recorded has nothing to migrate.
    std::shared_ptr<AudioStreamDescriptor> stoppedDesc =
        BuildNearlinkStreamDesc(7005, streamUid, "MigrateUnrecordedDevice", true);
    stoppedDesc->streamStatus_ = STREAM_STATUS_STOPPED;
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(stoppedDesc, false);
    sleAudioDeviceManager_->MigrateVirtualCallStreams();
    EXPECT_TRUE(callback->stoppedStreamTypes.empty());
    EXPECT_TRUE(sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice("MigrateUnrecordedDevice").empty());

    // A playback stream in standby is not recorded, so it is not migrated even when its uid is a real call.
    std::shared_ptr<AudioStreamDescriptor> standbyDesc =
        BuildNearlinkStreamDesc(7006, streamUid, "MigrateStandbyDevice", true);
    standbyDesc->isStandby_.store(true);
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(standbyDesc, false);
    EXPECT_TRUE(sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice("MigrateStandbyDevice").empty());
    Bluetooth::AudioHfpManager::SetVirtualCall(streamUid, false);
    sleAudioDeviceManager_->MigrateVirtualCallStreams();
    EXPECT_TRUE(callback->stoppedStreamTypes.empty());
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);
}

/**
 * @tc.name  : Test MigrateVirtualCallStreams when the voip record is removed in the migration window.
 * @tc.number: MigrateVirtualCallStreams_003
 * @tc.desc  : Test the rebuilt voice call record is recycled when it has no session and is kept when another
 *             real call stream has already been recorded on it.
 */
HWTEST(SleAudioDeviceManagerUnitTest, MigrateVirtualCallStreams_003, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    int32_t streamUid = 100;
    AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(0);
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);

    // The playback stream is started as voip while the uid is still a virtual call.
    std::string playbackAddr = "MigrateWindowResetDevice";
    std::shared_ptr<AudioStreamDescriptor> playbackDesc =
        BuildNearlinkStreamDesc(7008, streamUid, playbackAddr, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(*playbackDesc->newDeviceDescs_.front(),
        STREAM_USAGE_VOICE_COMMUNICATION, streamUid, false), SUCCESS);
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(playbackDesc, false);

    // The uid is no longer a virtual call, so the recorded voip stream needs migration.
    Bluetooth::AudioHfpManager::SetVirtualCall(streamUid, false);

    // The device record is reset in the migration window and rebuilt by StartPlaying, so the rebuilt voice call
    // record has no session and is recycled together with the voip stream.
    callback->startPlayingHook = [&sleAudioDeviceManager_](const std::string &device) {
        sleAudioDeviceManager_->startedSleStreamType_.erase(device);
    };
    sleAudioDeviceManager_->MigrateVirtualCallStreams();
    callback->startPlayingHook = nullptr;
    ASSERT_EQ(callback->stoppedStreamTypes.size(), 2u);
    EXPECT_EQ(callback->stoppedStreamTypes[0].first, playbackAddr);
    EXPECT_EQ(callback->stoppedStreamTypes[0].second, SLE_AUDIO_STREAM_VOIP);
    EXPECT_EQ(callback->stoppedStreamTypes[1].first, playbackAddr);
    EXPECT_EQ(callback->stoppedStreamTypes[1].second, SLE_AUDIO_STREAM_VOICE_CALL);
    EXPECT_TRUE(sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(playbackAddr).empty());

    // The playback stream is started as voip again while the uid is a virtual call.
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);
    std::shared_ptr<AudioStreamDescriptor> secondDesc =
        BuildNearlinkStreamDesc(7009, streamUid, playbackAddr, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(*secondDesc->newDeviceDescs_.front(),
        STREAM_USAGE_VOICE_COMMUNICATION, streamUid, false), SUCCESS);
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(secondDesc, false);

    // The uid is no longer a virtual call, so the recorded voip stream needs migration.
    Bluetooth::AudioHfpManager::SetVirtualCall(streamUid, false);

    // The rebuilt voice call record already owns a real call session in the migration window, the migration must
    // not stop or drop it.
    callback->stoppedStreamTypes.clear();
    callback->startPlayingHook = [&sleAudioDeviceManager_](const std::string &device) {
        sleAudioDeviceManager_->startedSleStreamType_.erase(device);
        sleAudioDeviceManager_->startedSleStreamType_[device][SLE_AUDIO_STREAM_VOICE_CALL]
            .sessionUidMap[9999] = 200;
    };
    sleAudioDeviceManager_->MigrateVirtualCallStreams();
    callback->startPlayingHook = nullptr;
    ASSERT_EQ(callback->stoppedStreamTypes.size(), 1u);
    EXPECT_EQ(callback->stoppedStreamTypes[0].first, playbackAddr);
    EXPECT_EQ(callback->stoppedStreamTypes[0].second, SLE_AUDIO_STREAM_VOIP);
    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(playbackAddr);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOICE_CALL].count(9999), 1u);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOICE_CALL][9999], 200);
    EXPECT_TRUE(sleAudioDeviceManager_->startedSleStreamType_[playbackAddr]
        [SLE_AUDIO_STREAM_VOICE_CALL].isStarted);
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);
}

/**
 * @tc.name  : Test MigrateVirtualCallStreams when the nearlink service fails.
 * @tc.number: MigrateVirtualCallStreams_004
 * @tc.desc  : Test the playback and capture streams keep the old record and the migration state is rolled back when
 *             activating or restarting the nearlink device fails.
 */
HWTEST(SleAudioDeviceManagerUnitTest, MigrateVirtualCallStreams_004, TestSize.Level1)
{
    std::shared_ptr<SleAudioDeviceManager> sleAudioDeviceManager_ =
        std::make_shared<SleAudioDeviceManager>();
    sptr<IStandardSleAudioOperationCallbackTest> callback =
        new(std::nothrow) IStandardSleAudioOperationCallbackTest();
    sleAudioDeviceManager_->SetSleAudioOperationCallback(callback);

    int32_t streamUid = 100;
    AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(0);
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);

    // The playback stream is started as voip while the uid is still a virtual call.
    std::string playbackAddr = "MigrateRestartFailDevice";
    std::shared_ptr<AudioStreamDescriptor> playbackDesc =
        BuildNearlinkStreamDesc(7007, streamUid, playbackAddr, true);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(*playbackDesc->newDeviceDescs_.front(),
        STREAM_USAGE_VOICE_COMMUNICATION, streamUid, false), SUCCESS);
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(playbackDesc, false);

    // The uid is no longer a virtual call, so the recorded voip stream needs migration.
    Bluetooth::AudioHfpManager::SetVirtualCall(streamUid, false);

    // Activating the playback device fails, the voip stream keeps running and the record is kept.
    callback->setActiveSinkDeviceFail = true;
    sleAudioDeviceManager_->MigrateVirtualCallStreams();
    callback->setActiveSinkDeviceFail = false;
    EXPECT_TRUE(callback->stoppedStreamTypes.empty());
    EXPECT_EQ(callback->setActiveSinkDeviceCalls, 1);
    auto streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(playbackAddr);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOIP].count(7007), 1u);
    EXPECT_TRUE(sleAudioDeviceManager_->startedSleStreamType_[playbackAddr]
        [SLE_AUDIO_STREAM_VOIP].isStarted);

    // Restarting the playback stream fails, the voip stream and the record are still kept.
    callback->startPlayingFail = true;
    sleAudioDeviceManager_->MigrateVirtualCallStreams();
    callback->startPlayingFail = false;
    EXPECT_TRUE(callback->stoppedStreamTypes.empty());
    EXPECT_EQ(callback->setActiveSinkDeviceCalls, 2);
    streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(playbackAddr);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOIP].count(7007), 1u);
    EXPECT_TRUE(streamTypeMap[SLE_AUDIO_STREAM_VOICE_CALL].empty());
    EXPECT_TRUE(sleAudioDeviceManager_->startedSleStreamType_[playbackAddr]
        [SLE_AUDIO_STREAM_VOIP].isStarted);

    // The capture stream is started as voip after the uid is virtual again.
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);
    // Drop the playback record so that the capture device is the only migration candidate.
    sleAudioDeviceManager_->startedSleStreamType_.erase(playbackAddr);
    std::string recordAddr = "MigrateRecordFailDevice";
    std::shared_ptr<AudioStreamDescriptor> recordDesc =
        BuildNearlinkStreamDesc(7101, streamUid, recordAddr, false);
    EXPECT_EQ(sleAudioDeviceManager_->StartPlaying(*recordDesc->newDeviceDescs_.front(),
        SOURCE_TYPE_VOICE_COMMUNICATION, streamUid, false), SUCCESS);
    sleAudioDeviceManager_->UpdateSleStreamTypeCount(recordDesc, false);

    // The uid is no longer a virtual call, so the recorded voip streams need migration.
    Bluetooth::AudioHfpManager::SetVirtualCall(streamUid, false);

    // Activating the nearlink input device fails.
    callback->setActiveSinkDeviceFail = true;
    sleAudioDeviceManager_->MigrateVirtualCallStreams();
    callback->setActiveSinkDeviceFail = false;
    EXPECT_EQ(callback->setActiveSinkDeviceCalls, 3);
    EXPECT_TRUE(callback->stoppedStreamTypes.empty());
    streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(recordAddr);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOIP].count(7101), 1u);

    // Restarting the capture stream fails.
    callback->startPlayingFail = true;
    sleAudioDeviceManager_->MigrateVirtualCallStreams();
    callback->startPlayingFail = false;
    EXPECT_EQ(callback->setActiveSinkDeviceCalls, 4);
    EXPECT_TRUE(callback->stoppedStreamTypes.empty());
    streamTypeMap = sleAudioDeviceManager_->GetNearlinkStreamTypeMapByDevice(recordAddr);
    EXPECT_EQ(streamTypeMap[SLE_AUDIO_STREAM_VOIP].count(7101), 1u);
    EXPECT_TRUE(sleAudioDeviceManager_->startedSleStreamType_[recordAddr]
        [SLE_AUDIO_STREAM_VOIP].isStarted);
    Bluetooth::AudioHfpManager::SetVirtualCall(0, true);
}


} // namespace AudioStandard
} // namespace OHOS
