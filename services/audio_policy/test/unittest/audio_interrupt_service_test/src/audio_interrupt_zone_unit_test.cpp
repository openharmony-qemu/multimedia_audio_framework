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

#include "audio_unit_test.h"
#include "audio_interrupt_unit_test.h"
using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

void AudioInterruptZoneUnitTest::SetUpTestCase(void) {}
void AudioInterruptZoneUnitTest::TearDownTestCase(void) {}
void AudioInterruptZoneUnitTest::SetUp(void) {}
void AudioInterruptZoneUnitTest::TearDown(void) {}

/**
* @tc.name  : Test AudioInterruptZoneManager
* @tc.number: AudioInterruptZoneManager_001
* @tc.desc  : Test AudioInterruptZoneManager
*/
HWTEST(AudioInterruptZoneUnitTest, AudioInterruptZoneManager_001, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);

    audioInterruptZoneManager->service_ = new AudioInterruptService();
    ASSERT_NE(audioInterruptZoneManager->service_, nullptr);
    std::shared_ptr<AudioInterruptZone> audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZoneManager->service_->zonesMap_.insert({0, audioInterruptZone});

    int32_t zoneId = 5;
    AudioFocusList focusInfoList;

    auto ret = audioInterruptZoneManager->GetAudioFocusInfoList(zoneId, focusInfoList);
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_EQ(focusInfoList.size(), 0);
}

/**
* @tc.name  : Test AudioInterruptZoneManager
* @tc.number: AudioInterruptZoneManager_002
* @tc.desc  : Test AudioInterruptZoneManager
*/
HWTEST(AudioInterruptZoneUnitTest, AudioInterruptZoneManager_002, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);

    audioInterruptZoneManager->service_ = new AudioInterruptService();
    ASSERT_NE(audioInterruptZoneManager->service_, nullptr);
    std::shared_ptr<AudioInterruptZone> audioInterruptZone = nullptr;
    audioInterruptZoneManager->service_->zonesMap_.insert({0, audioInterruptZone});

    int32_t zoneId = 0;
    AudioFocusList focusInfoList;

    auto ret = audioInterruptZoneManager->GetAudioFocusInfoList(zoneId, focusInfoList);
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_EQ(focusInfoList.size(), 0);
}

/**
* @tc.name  : Test AudioInterruptZoneManager
* @tc.number: AudioInterruptZoneManager_003
* @tc.desc  : Test AudioInterruptZoneManager
*/
HWTEST(AudioInterruptZoneUnitTest, AudioInterruptZoneManager_003, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);

    audioInterruptZoneManager->service_ = new AudioInterruptService();
    ASSERT_NE(audioInterruptZoneManager->service_, nullptr);
    std::shared_ptr<AudioInterruptZone> audioInterruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.deviceTag = "1";
    AudioFocuState audioFocuState = AudioFocuState::ACTIVE;
    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt, audioFocuState);
    audioInterruptZoneManager->service_->zonesMap_.insert({0, audioInterruptZone});

    int32_t zoneId = 0;
    std::string deviceTag = "1";
    AudioFocusList focusInfoList;

    auto ret = audioInterruptZoneManager->GetAudioFocusInfoList(zoneId, deviceTag, focusInfoList);
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_EQ(focusInfoList.size(), 1);
}

/**
* @tc.name  : Test AudioInterruptZoneManager
* @tc.number: AudioInterruptZoneManager_004
* @tc.desc  : Test AudioInterruptZoneManager
*/
HWTEST(AudioInterruptZoneUnitTest, AudioInterruptZoneManager_004, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);

    audioInterruptZoneManager->service_ = new AudioInterruptService();
    ASSERT_NE(audioInterruptZoneManager->service_, nullptr);
    std::shared_ptr<AudioInterruptZone> audioInterruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.deviceTag = "1";
    AudioFocuState audioFocuState = AudioFocuState::ACTIVE;
    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt, audioFocuState);
    audioInterruptZoneManager->service_->zonesMap_.insert({0, audioInterruptZone});

    int32_t zoneId = 0;
    std::string deviceTag = "0";
    AudioFocusList focusInfoList;

    auto ret = audioInterruptZoneManager->GetAudioFocusInfoList(zoneId, deviceTag, focusInfoList);
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_EQ(focusInfoList.size(), 0);
}

/**
* @tc.name  : Test AudioInterruptZoneManager
* @tc.number: AudioInterruptZoneManager_005
* @tc.desc  : Test AudioInterruptZoneManager
*/
HWTEST(AudioInterruptZoneUnitTest, AudioInterruptZoneManager_005, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);

    audioInterruptZoneManager->service_ = new AudioInterruptService();
    ASSERT_NE(audioInterruptZoneManager->service_, nullptr);
    std::shared_ptr<AudioInterruptZone> audioInterruptZone = nullptr;
    audioInterruptZoneManager->service_->zonesMap_.insert({0, audioInterruptZone});

    int32_t zoneId = 0;
    std::string deviceTag = "0";
    AudioFocusList focusInfoList;

    auto ret = audioInterruptZoneManager->GetAudioFocusInfoList(zoneId, deviceTag, focusInfoList);
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_EQ(focusInfoList.size(), 0);
}

/**
* @tc.name  : Test AudioInterruptZoneManager
* @tc.number: AudioInterruptZoneManager_006
* @tc.desc  : Test AudioInterruptZoneManager
*/
HWTEST(AudioInterruptZoneUnitTest, AudioInterruptZoneManager_006, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);

    audioInterruptZoneManager->service_ = new AudioInterruptService();
    ASSERT_NE(audioInterruptZoneManager->service_, nullptr);
    std::shared_ptr<AudioInterruptZone> audioInterruptZone = nullptr;
    audioInterruptZoneManager->service_->zonesMap_.insert({0, audioInterruptZone});

    int32_t zoneId = 1;
    std::string deviceTag = "0";
    AudioFocusList focusInfoList;

    auto ret = audioInterruptZoneManager->GetAudioFocusInfoList(zoneId, deviceTag, focusInfoList);
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_EQ(focusInfoList.size(), 0);
}

/**
* @tc.name  : Test AudioInterruptZoneManager
* @tc.number: AudioInterruptZoneManager_014
* @tc.desc  : Test TryActiveAudioFocusForZone
*/
HWTEST(AudioInterruptZoneUnitTest, AudioInterruptZoneManager_014, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);

    audioInterruptZoneManager->service_ = new AudioInterruptService();
    ASSERT_NE(audioInterruptZoneManager->service_, nullptr);

    int32_t zoneId = 1;
    audioInterruptZoneManager->service_->zonesMap_.clear();
    auto interruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt a1;
    a1.streamId = 0;
    interruptZone->context.backStrategy_ = MediaBackStrategy::STOP;
    interruptZone->audioFocusInfoList.clear();
    interruptZone->audioFocusInfoList.push_back({a1, AudioFocuState::ACTIVE});
    audioInterruptZoneManager->service_->zonesMap_[zoneId] = interruptZone;
 
    audioInterruptZoneManager->TryActiveAudioFocusForZone(zoneId, interruptZone->audioFocusInfoList);
    EXPECT_TRUE(interruptZone->audioFocusInfoList.size() > 0);

    interruptZone->audioFocusInfoList.clear();
    audioInterruptZoneManager->TryActiveAudioFocusForZone(zoneId, interruptZone->audioFocusInfoList);
    EXPECT_TRUE(interruptZone->audioFocusInfoList.size() == 0);
}

/**
 * @tc.name  : Test MigrateAudioInterruptZone
 * @tc.number: MigrateAudioInterruptZone_001
 * @tc.desc  : Test MigrateAudioInterruptZone with specified streamId for selective migration
 */
HWTEST(AudioInterruptZoneUnitTest, MigrateAudioInterruptZone_001, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);
    audioInterruptZoneManager->service_ = new AudioInterruptService();
    ASSERT_NE(audioInterruptZoneManager->service_, nullptr);

    auto interruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt a1;
    a1.streamId = 100;
    interruptZone->audioFocusInfoList.push_back({a1, AudioFocuState::ACTIVE});
    AudioInterrupt a2;
    a2.streamId = 200;
    interruptZone->audioFocusInfoList.push_back({a2, AudioFocuState::PAUSE});
    AudioInterrupt a3;
    a3.streamId = 300;
    interruptZone->audioFocusInfoList.push_back({a3, AudioFocuState::ACTIVE});

    audioInterruptZoneManager->service_->zonesMap_.clear();
    audioInterruptZoneManager->service_->zonesMap_[0] = interruptZone;
    audioInterruptZoneManager->service_->zonesMap_[1] = std::make_shared<AudioInterruptZone>();

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        uint32_t targetStreamId = 100;
        CHECK_AND_RETURN_RET(streamId != targetStreamId, 1);
        return 0;
    };

    auto ret = audioInterruptZoneManager->MigrateAudioInterruptZone(0, getZoneFunc);
    EXPECT_EQ(SUCCESS, ret);
    EXPECT_EQ(audioInterruptZoneManager->service_->zonesMap_[0]->audioFocusInfoList.size(), 1);
    EXPECT_EQ(audioInterruptZoneManager->service_->zonesMap_[1]->audioFocusInfoList.size(), 1);
    EXPECT_EQ(audioInterruptZoneManager->service_->zonesMap_[1]->audioFocusInfoList.front().first.streamId,
        100);
}

/**
 * @tc.name  : Test MigrateAudioInterruptZone
 * @tc.number: MigrateAudioInterruptZone_002
 * @tc.desc  : Test MigrateAudioInterruptZone with non-existent streamId
 */
HWTEST(AudioInterruptZoneUnitTest, MigrateAudioInterruptZone_002, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);
    audioInterruptZoneManager->service_ = new AudioInterruptService();
    ASSERT_NE(audioInterruptZoneManager->service_, nullptr);

    auto interruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt a1;
    a1.streamId = 100;
    interruptZone->audioFocusInfoList.push_back({a1, AudioFocuState::ACTIVE});
    AudioInterrupt a2;
    a2.streamId = 200;
    interruptZone->audioFocusInfoList.push_back({a2, AudioFocuState::PAUSE});

    audioInterruptZoneManager->service_->zonesMap_.clear();
    audioInterruptZoneManager->service_->zonesMap_[0] = interruptZone;
    audioInterruptZoneManager->service_->zonesMap_[1] = std::make_shared<AudioInterruptZone>();

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        uint32_t nonExistentStreamId = 999;
        CHECK_AND_RETURN_RET(streamId != nonExistentStreamId, 1);
        return 0;
    };

    auto ret = audioInterruptZoneManager->MigrateAudioInterruptZone(0, getZoneFunc);
    EXPECT_EQ(SUCCESS, ret);
    EXPECT_EQ(audioInterruptZoneManager->service_->zonesMap_[0]->audioFocusInfoList.size(), 2);
    EXPECT_EQ(audioInterruptZoneManager->service_->zonesMap_[1]->audioFocusInfoList.size(), 0);
}

/**
 * @tc.name  : Test StopAudioFocusBySessionIds
 * @tc.number: StopAudioFocusBySessionIds_001
 * @tc.desc  : Test StopAudioFocusBySessionIds with Active state and matched sessionId
 */
HWTEST(AudioInterruptZoneUnitTest, StopAudioFocusBySessionIds_001, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);
    audioInterruptZoneManager->service_ = new AudioInterruptService();

    auto interruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt a1;
    a1.streamId = 100;
    interruptZone->audioFocusInfoList.push_back({a1, AudioFocuState::ACTIVE});
    audioInterruptZoneManager->service_->zonesMap_.clear();
    audioInterruptZoneManager->service_->zonesMap_[0] = interruptZone;

    std::vector<uint32_t> sessionIds = {100};
    audioInterruptZoneManager->StopAudioFocusBySessionIds(0, sessionIds);
    EXPECT_EQ(interruptZone->audioFocusInfoList.size(), 0);
}

/**
 * @tc.name  : Test StopAudioFocusBySessionIds
 * @tc.number: StopAudioFocusBySessionIds_002
 * @tc.desc  : Test StopAudioFocusBySessionIds with Duck state and matched sessionId
 */
HWTEST(AudioInterruptZoneUnitTest, StopAudioFocusBySessionIds_002, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);
    audioInterruptZoneManager->service_ = new AudioInterruptService();

    auto interruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt a1;
    a1.streamId = 200;
    interruptZone->audioFocusInfoList.push_back({a1, AudioFocuState::DUCK});
    audioInterruptZoneManager->service_->zonesMap_.clear();
    audioInterruptZoneManager->service_->zonesMap_[0] = interruptZone;

    std::vector<uint32_t> sessionIds = {200};
    audioInterruptZoneManager->StopAudioFocusBySessionIds(0, sessionIds);
    EXPECT_EQ(interruptZone->audioFocusInfoList.size(), 0);
}

/**
 * @tc.name  : Test StopAudioFocusBySessionIds
 * @tc.number: StopAudioFocusBySessionIds_003
 * @tc.desc  : Test StopAudioFocusBySessionIds with Pause state and matched sessionId
 */
HWTEST(AudioInterruptZoneUnitTest, StopAudioFocusBySessionIds_003, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);
    audioInterruptZoneManager->service_ = new AudioInterruptService();

    auto interruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt a1;
    a1.streamId = 300;
    interruptZone->audioFocusInfoList.push_back({a1, AudioFocuState::PAUSE});
    audioInterruptZoneManager->service_->zonesMap_.clear();
    audioInterruptZoneManager->service_->zonesMap_[0] = interruptZone;

    std::vector<uint32_t> sessionIds = {300};
    audioInterruptZoneManager->StopAudioFocusBySessionIds(0, sessionIds);
    EXPECT_EQ(interruptZone->audioFocusInfoList.size(), 1);
}

/**
 * @tc.name  : Test StopAudioFocusBySessionIds
 * @tc.number: StopAudioFocusBySessionIds_004
 * @tc.desc  : Test StopAudioFocusBySessionIds with sessionId not in list
 */
HWTEST(AudioInterruptZoneUnitTest, StopAudioFocusBySessionIds_004, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);
    audioInterruptZoneManager->service_ = new AudioInterruptService();

    auto interruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt a1;
    a1.streamId = 100;
    interruptZone->audioFocusInfoList.push_back({a1, AudioFocuState::ACTIVE});
    audioInterruptZoneManager->service_->zonesMap_.clear();
    audioInterruptZoneManager->service_->zonesMap_[0] = interruptZone;

    std::vector<uint32_t> sessionIds = {999};
    audioInterruptZoneManager->StopAudioFocusBySessionIds(0, sessionIds);
    EXPECT_EQ(interruptZone->audioFocusInfoList.size(), 1);
}

/**
 * @tc.name  : Test StopAudioFocusBySessionIds
 * @tc.number: StopAudioFocusBySessionIds_005
 * @tc.desc  : Test StopAudioFocusBySessionIds with empty focusInfoList
 */
HWTEST(AudioInterruptZoneUnitTest, StopAudioFocusBySessionIds_005, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);
    audioInterruptZoneManager->service_ = new AudioInterruptService();

    auto interruptZone = std::make_shared<AudioInterruptZone>();
    interruptZone->audioFocusInfoList.clear();
    audioInterruptZoneManager->service_->zonesMap_.clear();
    audioInterruptZoneManager->service_->zonesMap_[0] = interruptZone;

    std::vector<uint32_t> sessionIds = {100};
    audioInterruptZoneManager->StopAudioFocusBySessionIds(0, sessionIds);
    EXPECT_EQ(interruptZone->audioFocusInfoList.size(), 0);
}

/**
 * @tc.name  : Test StopAudioFocusBySessionIds
 * @tc.number: StopAudioFocusBySessionIds_006
 * @tc.desc  : Test StopAudioFocusBySessionIds with mixed entries
 */
HWTEST(AudioInterruptZoneUnitTest, StopAudioFocusBySessionIds_006, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);
    audioInterruptZoneManager->service_ = new AudioInterruptService();

    auto interruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt a1;
    a1.streamId = 100;
    interruptZone->audioFocusInfoList.push_back({a1, AudioFocuState::ACTIVE});
    AudioInterrupt a2;
    a2.streamId = 200;
    interruptZone->audioFocusInfoList.push_back({a2, AudioFocuState::PAUSE});
    AudioInterrupt a3;
    a3.streamId = 300;
    interruptZone->audioFocusInfoList.push_back({a3, AudioFocuState::DUCK});
    AudioInterrupt a4;
    a4.streamId = 400;
    interruptZone->audioFocusInfoList.push_back({a4, AudioFocuState::ACTIVE});

    audioInterruptZoneManager->service_->zonesMap_.clear();
    audioInterruptZoneManager->service_->zonesMap_[0] = interruptZone;

    std::vector<uint32_t> sessionIds = {100, 300};
    audioInterruptZoneManager->StopAudioFocusBySessionIds(0, sessionIds);
    EXPECT_EQ(interruptZone->audioFocusInfoList.size(), 2);
}

/**
 * @tc.name  : Test MigrateAudioInterruptZone with STANDBY state
 * @tc.number: MigrateAudioInterruptZone_Standby_001
 * @tc.desc  : Test MigrateAudioInterruptZone with STANDBY state
 */
HWTEST(AudioInterruptZoneUnitTest, MigrateAudioInterruptZone_Standby_001, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);
    audioInterruptZoneManager->service_ = new AudioInterruptService();
    ASSERT_NE(audioInterruptZoneManager->service_, nullptr);

    auto sourceZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt a1;
    a1.streamId = 100;
    sourceZone->audioFocusInfoList.push_back({a1, AudioFocuState::STANDBY});

    audioInterruptZoneManager->service_->zonesMap_.clear();
    audioInterruptZoneManager->service_->zonesMap_[0] = sourceZone;
    audioInterruptZoneManager->service_->zonesMap_[1] = std::make_shared<AudioInterruptZone>();

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        return 1;
    };

    auto ret = audioInterruptZoneManager->MigrateAudioInterruptZone(0, getZoneFunc);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test MigrateAudioInterruptZone with PLACEHOLDER state
 * @tc.number: MigrateAudioInterruptZone_Placeholder_001
 * @tc.desc  : Test MigrateAudioInterruptZone with PLACEHOLDER state
 */
HWTEST(AudioInterruptZoneUnitTest, MigrateAudioInterruptZone_Placeholder_001, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);
    audioInterruptZoneManager->service_ = new AudioInterruptService();
    ASSERT_NE(audioInterruptZoneManager->service_, nullptr);

    auto sourceZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt a1;
    a1.streamId = 200;
    sourceZone->audioFocusInfoList.push_back({a1, AudioFocuState::PLACEHOLDER});

    audioInterruptZoneManager->service_->zonesMap_.clear();
    audioInterruptZoneManager->service_->zonesMap_[0] = sourceZone;
    audioInterruptZoneManager->service_->zonesMap_[1] = std::make_shared<AudioInterruptZone>();

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        return 1;
    };

    auto ret = audioInterruptZoneManager->MigrateAudioInterruptZone(0, getZoneFunc);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test MigrateAudioInterruptZone with mixed state
 * @tc.number: MigrateAudioInterruptZone_Mixed_001
 * @tc.desc  : Test MigrateAudioInterruptZone with mixed state
 */
HWTEST(AudioInterruptZoneUnitTest, MigrateAudioInterruptZone_Mixed_001, TestSize.Level1)
{
    auto audioInterruptZoneManager = std::make_shared<AudioInterruptZoneManager>();
    ASSERT_NE(audioInterruptZoneManager, nullptr);
    audioInterruptZoneManager->service_ = new AudioInterruptService();
    ASSERT_NE(audioInterruptZoneManager->service_, nullptr);

    auto sourceZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt a1, a2;
    a1.streamId = 100;
    a2.streamId = 200;
    sourceZone->audioFocusInfoList.push_back({a1, AudioFocuState::STANDBY});
    sourceZone->audioFocusInfoList.push_back({a1, AudioFocuState::PAUSE});

    audioInterruptZoneManager->service_->zonesMap_.clear();
    audioInterruptZoneManager->service_->zonesMap_[0] = sourceZone;
    audioInterruptZoneManager->service_->zonesMap_[1] = std::make_shared<AudioInterruptZone>();

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        return 1;
    };

    auto ret = audioInterruptZoneManager->MigrateAudioInterruptZone(0, getZoneFunc);
    EXPECT_EQ(SUCCESS, ret);
}
} // namespace AudioStandard
} // namespace OHOS