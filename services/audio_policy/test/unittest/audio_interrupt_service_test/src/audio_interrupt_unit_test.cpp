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

#include "audio_interrupt_unit_test.h"
#include "audio_service_log.h"

#include "audio_interrupt_service.h"
#include "audio_policy_server.h"
#include "audio_interrupt_strategy.h"
#include "app_state_listener.h"
#include <thread>
#include <memory>
#include <vector>
#include <atomic>
#include "binder_invoker.h"
#include "invoker_factory.h"
#include "ipc_thread_skeleton.h"
#include "i_hpae_manager.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

static AudioSessionStrategy strategyTest;

static std::shared_ptr<AudioInterruptService> audioInterruptService;
static sptr<AudioPolicyServer> serverTest = nullptr;
const int32_t CALLER_PID_TEST = 0;
const int32_t PIT_TEST = 0;
const int32_t SESSION_ID_TEST = 0;

const int32_t CALLER_PID = 0;
const int32_t DEFAULT_ZONE_ID = 0;
const int32_t VALUE_ERROR = -62980098;
const int32_t VALUE_SUCCESS = 1065353216;
const int32_t SYSTEM_ABILITY_ID = 3009;
const int32_t CALLER_UID = 1041;
const int32_t INTERRUPT_HINT_ERROR = -1;
const bool RUN_ON_CREATE = false;
const bool IS_SESSION_TIMEOUT = false;

static std::shared_ptr<AudioCoreService::EventEntry> CreateEventEntry(
    const std::shared_ptr<AudioCoreService> &coreService)
{
    return std::make_shared<AudioCoreService::EventEntry>(
        coreService, coreService->readyConditionNotifier_);
}

void SetUid1041()
{
    IRemoteInvoker *remoteInvoker =
        IPCThreadSkeleton::GetRemoteInvoker(IRemoteObject::IF_PROT_BINDER);
    EXPECT_NE(nullptr, remoteInvoker);
    BinderInvoker *ipcInvoker = (BinderInvoker *)remoteInvoker;
    ipcInvoker->status_ = IRemoteInvoker::ACTIVE_INVOKER;
    auto state = remoteInvoker->GetStatus();
    EXPECT_EQ(state, IRemoteInvoker::ACTIVE_INVOKER);
    ipcInvoker->callerUid_ = CALLER_UID;
}

void AudioInterruptUnitTest::SetUpTestCase(void) {}

void AudioInterruptUnitTest::TearDownTestCase(void)
{
    audioInterruptService.reset();
    serverTest = nullptr;
}
void AudioInterruptUnitTest::SetUp(void) {}
void AudioInterruptUnitTest::TearDown(void)
{
    auto &audioSessionService = OHOS::Singleton<AudioSessionService>::GetInstance();
    audioSessionService.sessionMap_.clear();
    audioSessionService.timeOutCallback_.reset();
}

std::shared_ptr<AudioInterruptService> GetTnterruptServiceTest()
{
    return std::make_shared<AudioInterruptService>();
}

std::shared_ptr<AudioPolicyServerHandler> GetServerHandlerTest()
{
    return DelayedSingleton<AudioPolicyServerHandler>::GetInstance();
}

bool g_hasServerInit = false;
sptr<AudioPolicyServer> GetPolicyServerTest()
{
    static int32_t systemAbilityId = 3009;
    static bool runOnCreate = false;
    static sptr<AudioPolicyServer> server =
        sptr<AudioPolicyServer>::MakeSptr(systemAbilityId, runOnCreate);
    if (!g_hasServerInit) {
        HPAE::IHpaeManager::GetHpaeManager().Init();
        server->OnStart();
        server->OnAddSystemAbility(AUDIO_DISTRIBUTED_SERVICE_ID, "");
#ifdef FEATURE_MULTIMODALINPUT_INPUT
        server->OnAddSystemAbility(MULTIMODAL_INPUT_SERVICE_ID, "");
#endif
        server->OnAddSystemAbility(BLUETOOTH_HOST_SYS_ABILITY_ID, "");
        server->OnAddSystemAbility(POWER_MANAGER_SERVICE_ID, "");
        server->OnAddSystemAbility(SUBSYS_ACCOUNT_SYS_ABILITY_ID_BEGIN, "");
        server->audioPolicyService_.SetDefaultDeviceLoadFlag(true);
        g_hasServerInit = true;
    }
    return server;
}

#define PRINT_LINE printf("debug __LINE__:%d\n", __LINE__)

/**
* @tc.name  : Test UpdateFocusListForInject
* @tc.number: UpdateFocusListForInject_01
* @tc.desc  : Test UpdateFocusListForInject
*/
HWTEST_F(AudioInterruptUnitTest, UpdateFocusListForInject_01, TestSize.Level1)
{
    auto interruptZoneManager_ = std::make_shared<AudioInterruptZoneManager>();
    string deviceTag = "ABCDEFG";
    AudioFocusList newFocusList;
    AudioFocusList activeFocusList;
    AudioFocusList oldFocusList;
    AudioFocusIterator oldFocusIterator;
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamUsage = STREAM_USAGE_MUSIC;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    audioInterrupt.sessionId = 100100;
    audioInterrupt.uid = 100;
    audioInterrupt.deviceTag = "ABCDEFG";
    oldFocusList.emplace_back(std::make_pair(audioInterrupt, PLACEHOLDER));
    oldFocusIterator.emplace_back(oldFocusList.begin());
    newFocusList.emplace_back(std::make_pair(audioInterrupt, ACTIVE));

    interruptZoneManager_->UpdateFocusListForInject(deviceTag, newFocusList, activeFocusList, oldFocusIterator);
    EXPECT_EQ(activeFocusList.size(), 1);
}

/**
* @tc.name  : Test UpdateFocusListForInject
* @tc.number: UpdateFocusListForInject_02
* @tc.desc  : Test UpdateFocusListForInject
*/
HWTEST_F(AudioInterruptUnitTest, UpdateFocusListForInject_02, TestSize.Level1)
{
    auto interruptZoneManager_ = std::make_shared<AudioInterruptZoneManager>();
    string deviceTag = "ABCDEFG";
    AudioFocusList newFocusList;
    AudioFocusList activeFocusList;
    AudioFocusList oldFocusList;
    AudioFocusIterator oldFocusIterator;
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamUsage = STREAM_USAGE_MUSIC;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    audioInterrupt.sessionId = 100100;
    audioInterrupt.uid = 100;
    audioInterrupt.deviceTag = "ABCDEFG";
    oldFocusList.emplace_back(std::make_pair(audioInterrupt, ACTIVE));
    oldFocusIterator.emplace_back(oldFocusList.begin());
    newFocusList.emplace_back(std::make_pair(audioInterrupt, PLACEHOLDER));

    interruptZoneManager_->UpdateFocusListForInject(deviceTag, newFocusList, activeFocusList, oldFocusIterator);
    EXPECT_EQ(activeFocusList.size(), 1);
}

/**
* @tc.name  : Test UpdateFocusListForInject
* @tc.number: UpdateFocusListForInject_03
* @tc.desc  : Test UpdateFocusListForInject
*/
HWTEST_F(AudioInterruptUnitTest, UpdateFocusListForInject_03, TestSize.Level1)
{
    auto interruptZoneManager_ = std::make_shared<AudioInterruptZoneManager>();
    string deviceTag = "ABCDEFG";
    AudioFocusList newFocusList;
    AudioFocusList activeFocusList;
    AudioFocusIterator oldFocusIterator;
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamUsage = STREAM_USAGE_MUSIC;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    audioInterrupt.sessionId = 100100;
    audioInterrupt.uid = 100;
    audioInterrupt.deviceTag = "ABCDEFG";
    newFocusList.emplace_back(std::make_pair(audioInterrupt, ACTIVE));

    interruptZoneManager_->UpdateFocusListForInject(deviceTag, newFocusList, activeFocusList, oldFocusIterator);
    EXPECT_EQ(activeFocusList.size(), 1);
}

/**
* @tc.name  : Test UpdateFocusListForInject
* @tc.number: UpdateFocusListForInject_04
* @tc.desc  : Test UpdateFocusListForInject
*/
HWTEST_F(AudioInterruptUnitTest, UpdateFocusListForInject_04, TestSize.Level1)
{
    auto interruptZoneManager_ = std::make_shared<AudioInterruptZoneManager>();
    string deviceTag = "ABCDEFG";
    AudioFocusList newFocusList;
    AudioFocusList activeFocusList;
    AudioFocusList oldFocusList;
    AudioFocusIterator oldFocusIterator;
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamUsage = STREAM_USAGE_MUSIC;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    audioInterrupt.sessionId = 100100;
    audioInterrupt.uid = 100;
    audioInterrupt.deviceTag = "ABCDEFG";
    oldFocusList.emplace_back(std::make_pair(audioInterrupt, PAUSE));
    oldFocusIterator.emplace_back(oldFocusList.begin());
    newFocusList.emplace_back(std::make_pair(audioInterrupt, DUCK));

    interruptZoneManager_->UpdateFocusListForInject(deviceTag, newFocusList, activeFocusList, oldFocusIterator);
    EXPECT_EQ(activeFocusList.size(), 1);
}

/**
* @tc.name  : Test UpdateFocusListForInject
* @tc.number: UpdateFocusListForInject_05
* @tc.desc  : Test UpdateFocusListForInject
*/
HWTEST_F(AudioInterruptUnitTest, UpdateFocusListForInject_05, TestSize.Level1)
{
    auto interruptZoneManager_ = std::make_shared<AudioInterruptZoneManager>();
    string deviceTag = "ABCDEFG";
    AudioFocusList newFocusList;
    AudioFocusList activeFocusList;
    AudioFocusList oldFocusList;
    AudioFocusIterator oldFocusIterator;
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamUsage = STREAM_USAGE_MUSIC;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    audioInterrupt.sessionId = 100100;
    audioInterrupt.uid = 100;
    audioInterrupt.deviceTag = "ABCDEFG";
    oldFocusList.emplace_back(std::make_pair(audioInterrupt, DUCK));
    oldFocusIterator.emplace_back(oldFocusList.begin());
    newFocusList.emplace_back(std::make_pair(audioInterrupt, PAUSE));

    interruptZoneManager_->UpdateFocusListForInject(deviceTag, newFocusList, activeFocusList, oldFocusIterator);
    EXPECT_EQ(activeFocusList.size(), 1);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_004
* @tc.desc  : Test AddDumpInfo.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_004, TestSize.Level1)
{
    std::string dumpString;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    EXPECT_EQ(interruptServiceTest->zonesMap_.empty(), true);
    interruptServiceTest->AudioInterruptZoneDump(dumpString);
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[0]->interruptCbsMap[0] = nullptr;
    interruptServiceTest->AudioInterruptZoneDump(dumpString);
    EXPECT_NE(dumpString.find("1 AudioInterruptZoneDump (s) available"), std::string::npos);
    EXPECT_NE(dumpString.find("Interrupt callback size: 1"), std::string::npos);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_005
* @tc.desc  : Test AbandonAudioFocus.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_005, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    AudioInterrupt incomingInterrupt;
    int32_t clientID = interruptServiceTest->clientOnFocus_;
    auto retStatus = interruptServiceTest->AbandonAudioFocus(clientID, incomingInterrupt);
    EXPECT_EQ(retStatus, SUCCESS);
}

class RemoteObjectTestStub : public IRemoteObject {
public:
    RemoteObjectTestStub() : IRemoteObject(u"IRemoteObject") {}
    int32_t GetObjectRefCount() { return 0; };
    int SendRequest(uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option) { return 0; };
    bool AddDeathRecipient(const sptr<DeathRecipient> &recipient) { return true; };
    bool RemoveDeathRecipient(const sptr<DeathRecipient> &recipient) { return true; };
    int Dump(int fd, const std::vector<std::u16string> &args) { return 0; };

    DECLARE_INTERFACE_DESCRIPTOR(u"RemoteObjectTestStub");
};

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_006
* @tc.desc  : Test SetAudioInterruptCallback and UnsetAudioInterruptCallback.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_006, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    auto retStatus = interruptServiceTest->SetAudioInterruptCallback(0, 0, nullptr, 0);
    EXPECT_EQ(retStatus, ERR_INVALID_PARAM);

    retStatus = interruptServiceTest->UnsetAudioInterruptCallback(0, 0);
    EXPECT_EQ(retStatus, ERR_INVALID_PARAM);

    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    retStatus = interruptServiceTest->SetAudioInterruptCallback(0, 0, sptr<RemoteObjectTestStub>::MakeSptr(), 0);
    EXPECT_EQ(retStatus, SUCCESS);

    retStatus = interruptServiceTest->SetAudioInterruptCallback(0, 0, sptr<RemoteObjectTestStub>::MakeSptr(), 0);
    EXPECT_EQ(retStatus, ERR_INVALID_PARAM);

    retStatus = interruptServiceTest->UnsetAudioInterruptCallback(0, 0);
    EXPECT_EQ(retStatus, SUCCESS);

    retStatus = interruptServiceTest->SetAudioInterruptCallback(0, 0, sptr<RemoteObjectTestStub>::MakeSptr(), 0);
    EXPECT_EQ(retStatus, SUCCESS);
    interruptServiceTest->zonesMap_[0]->interruptCbsMap.clear();
    retStatus = interruptServiceTest->UnsetAudioInterruptCallback(0, 0);
    EXPECT_EQ(retStatus, SUCCESS);

    retStatus = interruptServiceTest->SetAudioInterruptCallback(0, 0, sptr<RemoteObjectTestStub>::MakeSptr(), 0);
    EXPECT_EQ(retStatus, SUCCESS);
    interruptServiceTest->zonesMap_[0] = nullptr;
    retStatus = interruptServiceTest->UnsetAudioInterruptCallback(0, 0);
    EXPECT_EQ(retStatus, SUCCESS);

    retStatus = interruptServiceTest->SetAudioInterruptCallback(0, 0, sptr<RemoteObjectTestStub>::MakeSptr(), 0);
    EXPECT_EQ(retStatus, SUCCESS);
    interruptServiceTest->zonesMap_.clear();
    retStatus = interruptServiceTest->UnsetAudioInterruptCallback(0, 0);
    EXPECT_EQ(retStatus, SUCCESS);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_007
* @tc.desc  : Test UnsetAudioInterruptCallback.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_007, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    std::shared_ptr<AudioInterruptService::AudioInterruptClient> client =
        std::make_shared<AudioInterruptService::AudioInterruptClient>(nullptr, nullptr, nullptr);
    client->SetCallingUid(1001);
    interruptServiceTest->interruptClients_[1000] = client;
    auto retStatus = interruptServiceTest->UnsetAudioInterruptCallback(0, 1000);
    EXPECT_EQ(retStatus, ERR_INVALID_PARAM);
    client->SetCallingUid(0);
    interruptServiceTest->interruptClients_[1000] = client;
    retStatus = interruptServiceTest->UnsetAudioInterruptCallback(0, 1000);
    EXPECT_EQ(retStatus, SUCCESS);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_008
* @tc.desc  : Test ResumeAudioFocusList and SimulateFocusEntry.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_008, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    EXPECT_EQ(interruptServiceTest->zonesMap_.size(), 0);
    auto newAudioFocuInfoList = interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_EQ(newAudioFocuInfoList.size(), 0);

    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt1;
    audioInterrupt1.audioFocusType.streamType = STREAM_DEFAULT;
    audioInterrupt1.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    audioInterrupt1.audioFocusType.isPlay = false;
    AudioInterrupt audioInterrupt2;
    audioInterrupt2.audioFocusType.streamType = STREAM_DEFAULT;
    audioInterrupt2.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    audioInterrupt2.audioFocusType.isPlay = false;

    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt1, AudioFocuState{PAUSE});
    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt2, AudioFocuState{});
    interruptServiceTest->zonesMap_[0] = audioInterruptZone;
    newAudioFocuInfoList = interruptServiceTest->SimulateFocusEntry(0);
    interruptServiceTest->ResumeAudioFocusList(0, true);
    interruptServiceTest->ResumeAudioFocusList(0, false);
    EXPECT_EQ(newAudioFocuInfoList.size(), 2);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_010
* @tc.desc  : Test ResumeAudioFocusList and SimulateFocusEntry.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_010, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    EXPECT_EQ(interruptServiceTest->zonesMap_.size(), 0);
    auto newAudioFocuInfoList = interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_EQ(newAudioFocuInfoList.size(), 0);

    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt1;
    audioInterrupt1.audioFocusType.streamType = STREAM_DEFAULT;
    audioInterrupt1.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    audioInterrupt1.audioFocusType.isPlay = false;
    AudioInterrupt audioInterrupt2;
    audioInterrupt2.audioFocusType.streamType = STREAM_DEFAULT;
    audioInterrupt2.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    audioInterrupt2.audioFocusType.isPlay = false;

    audioInterruptZone->audioFocusInfoList.clear();
    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt1, AudioFocuState{PAUSE});
    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt2, AudioFocuState{DUCK});
    interruptServiceTest->zonesMap_[0] = audioInterruptZone;
    newAudioFocuInfoList = interruptServiceTest->SimulateFocusEntry(0);
    interruptServiceTest->ResumeAudioFocusList(0, true);
    interruptServiceTest->ResumeAudioFocusList(0, false);
    EXPECT_EQ(newAudioFocuInfoList.size(), 2);

    audioInterruptZone->audioFocusInfoList.clear();
    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt1, AudioFocuState{PAUSE});
    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt2, AudioFocuState{STOP});
    interruptServiceTest->zonesMap_[0] = audioInterruptZone;
    newAudioFocuInfoList = interruptServiceTest->SimulateFocusEntry(0);
    interruptServiceTest->ResumeAudioFocusList(0, true);
    interruptServiceTest->ResumeAudioFocusList(0, false);
    EXPECT_EQ(newAudioFocuInfoList.size(), 2);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: PauseAudioFocusForExtAudioZone_001
* @tc.desc  : Test PauseAudioFocusForExtAudioZone rejects default zone and skips missing or empty external zone.
*/
HWTEST_F(AudioInterruptUnitTest, PauseAudioFocusForExtAudioZone_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->handler_ = GetServerHandlerTest();
    interruptServiceTest->zonesMap_.clear();

    const std::vector<int32_t> emptyZoneIds;
    const std::vector<int32_t> invalidZoneIds = { DEFAULT_ZONE_ID };
    const std::vector<int32_t> invalidMixedZoneIds = { 1, DEFAULT_ZONE_ID };
    const std::vector<int32_t> missingZoneIds = { -1 };
    const std::vector<int32_t> extZoneIds = { 1, 2 };
    EXPECT_EQ(interruptServiceTest->PauseAudioFocusForExtAudioZone(emptyZoneIds), SUCCESS);
    EXPECT_EQ(interruptServiceTest->PauseAudioFocusForExtAudioZone(missingZoneIds), SUCCESS);
    EXPECT_EQ(interruptServiceTest->PauseAudioFocusForExtAudioZone(invalidZoneIds), ERR_INVALID_PARAM);
    EXPECT_EQ(interruptServiceTest->PauseAudioFocusForExtAudioZone(invalidMixedZoneIds), ERR_INVALID_PARAM);
    EXPECT_EQ(interruptServiceTest->PauseAudioFocusForExtAudioZone(extZoneIds), SUCCESS);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.empty());

    AudioInterrupt mainInterrupt;
    mainInterrupt.streamId = 1001;
    auto mainZone = std::make_shared<AudioInterruptZone>();
    mainZone->audioFocusInfoList.emplace_back(mainInterrupt, AudioFocuState::ACTIVE);
    interruptServiceTest->zonesMap_[DEFAULT_ZONE_ID] = mainZone;
    interruptServiceTest->zonesMap_[1] = nullptr;
    interruptServiceTest->zonesMap_[2] = std::make_shared<AudioInterruptZone>();

    EXPECT_EQ(interruptServiceTest->PauseAudioFocusForExtAudioZone(extZoneIds), SUCCESS);
    EXPECT_EQ(interruptServiceTest->zonesMap_[DEFAULT_ZONE_ID]->audioFocusInfoList.front().second,
        AudioFocuState::ACTIVE);
    EXPECT_EQ(interruptServiceTest->zonesMap_[1], nullptr);
    EXPECT_EQ(interruptServiceTest->zonesMap_[2]->audioFocusInfoList.size(), 0);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: PauseAudioFocusForExtAudioZone_002
* @tc.desc  : Test PauseAudioFocusForExtAudioZone pauses active focus only in specified external zones.
*/
HWTEST_F(AudioInterruptUnitTest, PauseAudioFocusForExtAudioZone_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->handler_ = GetServerHandlerTest();
    interruptServiceTest->zonesMap_.clear();

    AudioInterrupt activeInterrupt;
    activeInterrupt.streamId = 1002;
    AudioInterrupt duckInterrupt;
    duckInterrupt.streamId = 1003;
    AudioInterrupt pauseInterrupt;
    pauseInterrupt.streamId = 1004;
    AudioInterrupt standbyInterrupt;
    standbyInterrupt.streamId = 1005;
    AudioInterrupt stopInterrupt;
    stopInterrupt.streamId = 1006;
    auto extZone = std::make_shared<AudioInterruptZone>();
    extZone->audioFocusInfoList.emplace_back(activeInterrupt, AudioFocuState::ACTIVE);
    extZone->audioFocusInfoList.emplace_back(duckInterrupt, AudioFocuState::DUCK);
    extZone->audioFocusInfoList.emplace_back(pauseInterrupt, AudioFocuState::PAUSE);
    extZone->audioFocusInfoList.emplace_back(standbyInterrupt, AudioFocuState::STANDBY);
    extZone->audioFocusInfoList.emplace_back(stopInterrupt, AudioFocuState::STOP);
    interruptServiceTest->zonesMap_[1] = extZone;

    AudioInterrupt secondExtActiveInterrupt;
    secondExtActiveInterrupt.streamId = 1007;
    auto secondExtZone = std::make_shared<AudioInterruptZone>();
    secondExtZone->audioFocusInfoList.emplace_back(secondExtActiveInterrupt, AudioFocuState::ACTIVE);
    interruptServiceTest->zonesMap_[2] = secondExtZone;

    AudioInterrupt thirdExtActiveInterrupt;
    thirdExtActiveInterrupt.streamId = 1008;
    auto thirdExtZone = std::make_shared<AudioInterruptZone>();
    thirdExtZone->audioFocusInfoList.emplace_back(thirdExtActiveInterrupt, AudioFocuState::ACTIVE);
    interruptServiceTest->zonesMap_[3] = thirdExtZone;

    const std::vector<int32_t> extZoneIds = { 1, 2 };
    EXPECT_EQ(interruptServiceTest->PauseAudioFocusForExtAudioZone(extZoneIds), SUCCESS);
    auto iter = interruptServiceTest->zonesMap_[1]->audioFocusInfoList.begin();
    EXPECT_EQ(iter->second, AudioFocuState::PAUSE);
    ++iter;
    EXPECT_EQ(iter->second, AudioFocuState::PAUSE);
    ++iter;
    EXPECT_EQ(iter->second, AudioFocuState::PAUSE);
    ++iter;
    EXPECT_EQ(iter->second, AudioFocuState::STANDBY);
    ++iter;
    EXPECT_EQ(iter->second, AudioFocuState::STOP);
    EXPECT_EQ(interruptServiceTest->zonesMap_[2]->audioFocusInfoList.front().second, AudioFocuState::PAUSE);
    EXPECT_EQ(interruptServiceTest->zonesMap_[3]->audioFocusInfoList.front().second, AudioFocuState::ACTIVE);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: ResumeAudioFocusForExtAudioZone_001
* @tc.desc  : Test ResumeAudioFocusForExtAudioZone rejects default zone and skips missing or empty external zone.
*/
HWTEST_F(AudioInterruptUnitTest, ResumeAudioFocusForExtAudioZone_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->handler_ = GetServerHandlerTest();
    interruptServiceTest->zonesMap_.clear();

    const std::vector<int32_t> emptyZoneIds;
    const std::vector<int32_t> invalidZoneIds = { DEFAULT_ZONE_ID };
    const std::vector<int32_t> invalidMixedZoneIds = { 1, DEFAULT_ZONE_ID };
    const std::vector<int32_t> missingZoneIds = { -1 };
    const std::vector<int32_t> extZoneIds = { 1, 2 };
    EXPECT_EQ(interruptServiceTest->ResumeAudioFocusForExtAudioZone(emptyZoneIds), SUCCESS);
    EXPECT_EQ(interruptServiceTest->ResumeAudioFocusForExtAudioZone(missingZoneIds), SUCCESS);
    EXPECT_EQ(interruptServiceTest->ResumeAudioFocusForExtAudioZone(invalidZoneIds), ERR_INVALID_PARAM);
    EXPECT_EQ(interruptServiceTest->ResumeAudioFocusForExtAudioZone(invalidMixedZoneIds), ERR_INVALID_PARAM);
    EXPECT_EQ(interruptServiceTest->ResumeAudioFocusForExtAudioZone(extZoneIds), SUCCESS);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.empty());

    AudioInterrupt mainInterrupt;
    mainInterrupt.streamId = 1010;
    auto mainZone = std::make_shared<AudioInterruptZone>();
    mainZone->audioFocusInfoList.emplace_back(mainInterrupt, AudioFocuState::PAUSE);
    interruptServiceTest->zonesMap_[DEFAULT_ZONE_ID] = mainZone;
    interruptServiceTest->zonesMap_[1] = nullptr;
    interruptServiceTest->zonesMap_[2] = std::make_shared<AudioInterruptZone>();

    EXPECT_EQ(interruptServiceTest->ResumeAudioFocusForExtAudioZone(extZoneIds), SUCCESS);
    EXPECT_EQ(interruptServiceTest->zonesMap_[DEFAULT_ZONE_ID]->audioFocusInfoList.front().second,
        AudioFocuState::PAUSE);
    EXPECT_EQ(interruptServiceTest->zonesMap_[1], nullptr);
    EXPECT_EQ(interruptServiceTest->zonesMap_[2]->audioFocusInfoList.size(), 0);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: ResumeAudioFocusForExtAudioZone_002
* @tc.desc  : Test ResumeAudioFocusForExtAudioZone resumes only specified external focus lists.
*/
HWTEST_F(AudioInterruptUnitTest, ResumeAudioFocusForExtAudioZone_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->handler_ = GetServerHandlerTest();
    interruptServiceTest->zonesMap_.clear();

    AudioInterrupt extInterrupt;
    extInterrupt.streamId = 1011;
    auto extZone = std::make_shared<AudioInterruptZone>();
    extZone->audioFocusInfoList.emplace_back(extInterrupt, AudioFocuState::PAUSE);
    interruptServiceTest->zonesMap_[1] = extZone;

    AudioInterrupt taggedInterrupt;
    taggedInterrupt.streamId = 1012;
    taggedInterrupt.deviceTag = "Remote Device";
    auto taggedExtZone = std::make_shared<AudioInterruptZone>();
    taggedExtZone->audioFocusInfoList.emplace_back(taggedInterrupt, AudioFocuState::PAUSE);
    interruptServiceTest->zonesMap_[2] = taggedExtZone;

    AudioInterrupt untouchedInterrupt;
    untouchedInterrupt.streamId = 1013;
    auto untouchedExtZone = std::make_shared<AudioInterruptZone>();
    untouchedExtZone->audioFocusInfoList.emplace_back(untouchedInterrupt, AudioFocuState::PAUSE);
    interruptServiceTest->zonesMap_[3] = untouchedExtZone;

    const std::vector<int32_t> extZoneIds = { 1, 2 };
    EXPECT_EQ(interruptServiceTest->ResumeAudioFocusForExtAudioZone(extZoneIds), SUCCESS);
    EXPECT_TRUE(interruptServiceTest->zonesMap_[1]->audioFocusInfoList.empty());
    ASSERT_EQ(interruptServiceTest->zonesMap_[2]->audioFocusInfoList.size(), 1);
    EXPECT_EQ(interruptServiceTest->zonesMap_[2]->audioFocusInfoList.front().second, AudioFocuState::ACTIVE);
    EXPECT_EQ(interruptServiceTest->zonesMap_[2]->audioFocusInfoList.front().first.deviceTag, "Remote Device");
    ASSERT_EQ(interruptServiceTest->zonesMap_[3]->audioFocusInfoList.size(), 1);
    EXPECT_EQ(interruptServiceTest->zonesMap_[3]->audioFocusInfoList.front().second, AudioFocuState::PAUSE);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_012
* @tc.desc  : Test ResumeAudioFocusList and SimulateFocusEntry.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_012, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    EXPECT_EQ(interruptServiceTest->zonesMap_.size(), 0);
    auto newAudioFocuInfoList = interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_EQ(newAudioFocuInfoList.size(), 0);
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->audioFocusInfoList.emplace_back(AudioInterrupt(), AudioFocuState{PAUSE});
    audioInterruptZone->audioFocusInfoList.emplace_back(AudioInterrupt(), AudioFocuState{});
    interruptServiceTest->zonesMap_[0] = audioInterruptZone;
    newAudioFocuInfoList = interruptServiceTest->SimulateFocusEntry(0);
    interruptServiceTest->ResumeAudioFocusList(0, true);
    interruptServiceTest->ResumeAudioFocusList(0, false);
    EXPECT_EQ(newAudioFocuInfoList.size(), 2);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_013
* @tc.desc  : Test ResumeAudioFocusList and SimulateFocusEntry.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_013, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    EXPECT_EQ(interruptServiceTest->zonesMap_.size(), 0);
    auto newAudioFocuInfoList = interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_EQ(newAudioFocuInfoList.size(), 0);
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->audioFocusInfoList.emplace_back(AudioInterrupt(), AudioFocuState{PAUSE});
    audioInterruptZone->audioFocusInfoList.emplace_back(AudioInterrupt(), AudioFocuState{});
    interruptServiceTest->zonesMap_[0] = audioInterruptZone;
    newAudioFocuInfoList = interruptServiceTest->SimulateFocusEntry(0);
    interruptServiceTest->ResumeAudioFocusList(0, true);
    interruptServiceTest->ResumeAudioFocusList(0, false);
    EXPECT_EQ(newAudioFocuInfoList.size(), 2);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_015
* @tc.desc  : Test SendInterruptEvent.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_015, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    std::list<std::pair<AudioInterrupt, AudioFocuState>> pairList;
    pairList.emplace_back(AudioInterrupt(), AudioFocuState::ACTIVE);
    AudioFocuState oldState{};
    AudioFocuState newState{};
    auto it = pairList.begin();
    bool removeFocusInfo = true;
    interruptServiceTest->dfxCollector_ = std::make_unique<AudioInterruptDfxCollector>();
    interruptServiceTest->SendInterruptEvent(oldState, newState, it, removeFocusInfo);
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    interruptServiceTest->SendInterruptEvent(oldState, newState, it, removeFocusInfo);

    interruptServiceTest->SendInterruptEvent(PAUSE, ACTIVE, it, removeFocusInfo);
    interruptServiceTest->SendInterruptEvent(DUCK, ACTIVE, it, removeFocusInfo);
    interruptServiceTest->SendInterruptEvent(PAUSE, DUCK, it, removeFocusInfo);
    interruptServiceTest->SendInterruptEvent(DUCK, DUCK, it, removeFocusInfo);
    interruptServiceTest->SendInterruptEvent(DUCK, PAUSE, it, removeFocusInfo);
    interruptServiceTest->SendInterruptEvent(PAUSE, PAUSE, it, removeFocusInfo);
    interruptServiceTest->SendInterruptEvent(DUCK, PLACEHOLDER, it, removeFocusInfo);
    interruptServiceTest->SendInterruptEvent(DUCK, STOP, it, removeFocusInfo);
    EXPECT_NE(interruptServiceTest->handler_, nullptr);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_017
* @tc.desc  : Test IsActiveStreamLowPriority and IsIncomingStreamLowPriority.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_017, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    AudioFocusEntry entry;
    entry.actionOn = INCOMING;
    bool ret = interruptServiceTest->IsActiveStreamLowPriority(entry);
    EXPECT_EQ(ret, false);

    entry.actionOn = CURRENT;
    entry.hintType = INTERRUPT_HINT_PAUSE;
    ret = interruptServiceTest->IsActiveStreamLowPriority(entry);
    EXPECT_EQ(ret, true);
    entry.hintType = INTERRUPT_HINT_STOP;
    ret = interruptServiceTest->IsActiveStreamLowPriority(entry);
    EXPECT_EQ(ret, true);
    entry.hintType = INTERRUPT_HINT_DUCK;
    ret = interruptServiceTest->IsActiveStreamLowPriority(entry);
    EXPECT_EQ(ret, true);

    entry.hintType = INTERRUPT_HINT_UNDUCK;
    ret = interruptServiceTest->IsActiveStreamLowPriority(entry);
    EXPECT_EQ(ret, false);
    entry.isReject = true;
    ret = interruptServiceTest->IsIncomingStreamLowPriority(entry);
    EXPECT_EQ(ret, true);
    entry.isReject = false;
    entry.actionOn = CURRENT;
    ret = interruptServiceTest->IsIncomingStreamLowPriority(entry);
    EXPECT_EQ(ret, false);

    entry.actionOn = INCOMING;
    entry.hintType = INTERRUPT_HINT_PAUSE;
    ret = interruptServiceTest->IsIncomingStreamLowPriority(entry);
    EXPECT_EQ(ret, true);
    entry.hintType = INTERRUPT_HINT_STOP;
    ret = interruptServiceTest->IsIncomingStreamLowPriority(entry);
    EXPECT_EQ(ret, true);
    entry.hintType = INTERRUPT_HINT_DUCK;
    ret = interruptServiceTest->IsIncomingStreamLowPriority(entry);
    EXPECT_EQ(ret, true);
    entry.hintType = INTERRUPT_HINT_NONE;
    ret = interruptServiceTest->IsIncomingStreamLowPriority(entry);
    EXPECT_EQ(ret, false);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_018
* @tc.desc  : Test WriteServiceStartupError.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_018, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    EXPECT_NO_THROW(
        interruptServiceTest->WriteServiceStartupError();
    );
}

/**
* @tc.name  : Test WriteCallSessionEvent.
* @tc.number: WriteCallSessionEventTest
* @tc.desc  : Test WriteCallSessionEvent.
*/
HWTEST_F(AudioInterruptUnitTest, WriteCallSessionEventTest, TestSize.Level1)
{
    int32_t value = 1;
    auto interruptServiceTest = GetTnterruptServiceTest();
    EXPECT_NO_THROW(
        interruptServiceTest->WriteCallSessionEvent(value);
    );
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_019
* @tc.desc  : Test SendFocusChangeEvent.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_019, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    AudioInterrupt audioInterrupt = {};
    EXPECT_NO_THROW(
        interruptServiceTest->SendFocusChangeEvent(0, 0, audioInterrupt);

        interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
        interruptServiceTest->zonesMap_.clear();
        interruptServiceTest->SendFocusChangeEvent(0, 0, audioInterrupt);

        interruptServiceTest->zonesMap_[0] = nullptr;
        interruptServiceTest->SendFocusChangeEvent(0, 0, audioInterrupt);

        interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();;
        interruptServiceTest->SendFocusChangeEvent(0, 0, audioInterrupt);
    );
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_021
* @tc.desc  : Test ClearAudioFocusInfoListOnAccountsChanged.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_021, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    sptr<AudioPolicyServer> server = nullptr;
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->ClearAudioFocusInfoListOnAccountsChanged(0, 1);
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->handler_ = nullptr;

    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.empty(), true);
    interruptServiceTest->ClearAudioFocusInfoListOnAccountsChanged(0, 1);
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.empty(), true);
    interruptServiceTest->ClearAudioFocusInfoListOnAccountsChanged(0, 1);
    AudioInterrupt a1, a2, a3, a4, a5, a6;
    a1.streamUsage = StreamUsage::STREAM_USAGE_VOICE_MODEM_COMMUNICATION;
    a2.streamUsage = StreamUsage::STREAM_USAGE_VOICE_RINGTONE;
    a3.streamUsage = StreamUsage::STREAM_USAGE_UNKNOWN;
    a4.streamUsage = StreamUsage::STREAM_USAGE_VIDEO_COMMUNICATION;
    a5.audioFocusType.sourceType = SourceType::SOURCE_TYPE_VOICE_COMMUNICATION;
    a6.streamUsage = StreamUsage::STREAM_USAGE_VOICE_COMMUNICATION;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({a1, AudioFocuState::ACTIVE});
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({a2, AudioFocuState::ACTIVE});
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({a3, AudioFocuState::ACTIVE});
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({a4, AudioFocuState::ACTIVE});
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({a5, AudioFocuState::ACTIVE});
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({a6, AudioFocuState::ACTIVE});
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 6);
    interruptServiceTest->ClearAudioFocusInfoListOnAccountsChanged(0, 1);
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 2);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_022
* @tc.desc  : Test ResetNonInterruptControl.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_022, TestSize.Level1)
{
    uint32_t sessionId = CLIENT_TYPE_OTHERS;
    auto interruptServiceTest = GetTnterruptServiceTest();

    interruptServiceTest->Init(GetPolicyServerTest());
    AudioInterrupt interrupt;
    EXPECT_NO_THROW(
        interruptServiceTest->ResetNonInterruptControl(interrupt);
    );

    interrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;
    EXPECT_NO_THROW(
        interruptServiceTest->ResetNonInterruptControl(interrupt);
    );

    interrupt.streamId = 2;
    EXPECT_NO_THROW(
        interruptServiceTest->ResetNonInterruptControl(interrupt);
    );
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_023
* @tc.desc  : Test CreateAudioInterruptZone.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_023, TestSize.Level1)
{
    MessageParcel data;
    auto interruptServiceTest = GetTnterruptServiceTest();

    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    EXPECT_EQ(interruptServiceTest->zonesMap_.empty(), true);
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[0]->interruptCbsMap[0] = nullptr;
    std::set<int32_t> pids;
    pids.insert(data.ReadInt32());
    int32_t zoneId = 1;
    AudioZoneContext context;

    int32_t ret = interruptServiceTest->CreateAudioInterruptZone(zoneId, context);
    EXPECT_EQ(VALUE_ERROR, ret);

    zoneId = 0;
    ret = interruptServiceTest->CreateAudioInterruptZone(zoneId, context);
    EXPECT_EQ(VALUE_ERROR, ret);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_024
* @tc.desc  : Test ReleaseAudioInterruptZone.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_024, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    int32_t zoneId = 1;

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        return 0;
    };

    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    EXPECT_EQ(interruptServiceTest->zonesMap_.empty(), true);
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[0]->interruptCbsMap[0] = nullptr;

    int32_t ret = interruptServiceTest->ReleaseAudioInterruptZone(zoneId, getZoneFunc);
    EXPECT_EQ(ret, VALUE_ERROR);

    zoneId = 0;
    ret = interruptServiceTest->ReleaseAudioInterruptZone(zoneId, getZoneFunc);
    EXPECT_EQ(ret, VALUE_ERROR);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_025
* @tc.desc  : Test ReleaseAudioInterruptZone.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_025, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    int32_t zoneId = 0;

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        return 0;
    };

    interruptServiceTest->Init(GetPolicyServerTest());
    MessageParcel data;
    std::set<int32_t> pids;
    pids.insert(data.ReadInt32());

    int32_t ret = interruptServiceTest->ReleaseAudioInterruptZone(zoneId, getZoneFunc);
    EXPECT_EQ(ret, VALUE_ERROR);

    zoneId = 1;
    ret = interruptServiceTest->ReleaseAudioInterruptZone(zoneId, getZoneFunc);
    EXPECT_EQ(ret, VALUE_ERROR);

    zoneId = 0;
    ret = interruptServiceTest->ReleaseAudioInterruptZone(zoneId, getZoneFunc);
    EXPECT_EQ(ret, VALUE_ERROR);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_027
* @tc.desc  : Test GetAudioFocusInfoList.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_027, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    int32_t zoneId = 0;

    interruptServiceTest->Init(GetPolicyServerTest());
    std::list<std::pair<AudioInterrupt, AudioFocuState>> focusInfoList = {};
    std::pair<AudioInterrupt, AudioFocuState> focusInfo = {};

    int32_t ret = interruptServiceTest->GetAudioFocusInfoList(zoneId, focusInfoList);
    EXPECT_EQ(ret, SUCCESS);

    interruptServiceTest->zonesMap_.clear();
    EXPECT_EQ(interruptServiceTest->zonesMap_.empty(), true);
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[0]->interruptCbsMap[0] = nullptr;

    ret = interruptServiceTest->GetAudioFocusInfoList(zoneId, focusInfoList);
    EXPECT_EQ(ret, SUCCESS);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_028
* @tc.desc  : Test GetStreamInFocus.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_028, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    int32_t zoneId = 0;

    interruptServiceTest->Init(GetPolicyServerTest());
    EXPECT_NO_THROW(
        interruptServiceTest->GetStreamInFocus(zoneId);
    );

    interruptServiceTest->zonesMap_.clear();
    EXPECT_EQ(interruptServiceTest->zonesMap_.empty(), true);
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[0]->interruptCbsMap[0] = nullptr;
    EXPECT_NO_THROW(
        interruptServiceTest->GetStreamInFocus(zoneId);
    );
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_029
* @tc.desc  : Test GetAudioServerProxy.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_029, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    const sptr<IStandardAudioService> result = interruptServiceTest->GetAudioServerProxy();
    EXPECT_NE(result, nullptr);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_030
* @tc.desc  : Test OnSessionTimeout.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_030, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    AudioInterrupt audioInterrupt = {};
    audioInterrupt.pid = 2;
    interruptServiceTest->OnSessionTimeout(audioInterrupt.pid);
    EXPECT_NE(interruptServiceTest, nullptr);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_031
* @tc.desc  : Test ActivateAudioSession.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_031, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    AudioSessionStrategy strategy;
    auto result = interruptServiceTest->ActivateAudioSession(0, CALLER_PID, strategy);
    EXPECT_EQ(SUCCESS, result.retCode);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_032
* @tc.desc  : Test AddActiveInterruptToSession.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_032, TestSize.Level1)
{
    auto interruptServiceTest = std::make_shared<AudioInterruptService>();
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    interruptServiceTest->AddActiveInterruptToSession(CALLER_PID);
    EXPECT_NE(interruptServiceTest, nullptr);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_033
* @tc.desc  : Test DeactivateAudioSession.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_033, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    int32_t result = interruptServiceTest->DeactivateAudioSession(0, CALLER_PID);
    EXPECT_EQ(ERR_ILLEGAL_STATE, result);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_034
* @tc.desc  : Test CanMixForSession.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_034, TestSize.Level1)
{
    auto interruptServiceTest = std::make_shared<AudioInterruptService>();
    AudioInterrupt incomingInterrupt;
    AudioInterrupt activeInterrupt;
    AudioFocusEntry focusEntry;
    interruptServiceTest->CanMixForSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_NE(interruptServiceTest, nullptr);

    focusEntry.isReject = true;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_VOICE_RECOGNITION;
    bool result = interruptServiceTest->CanMixForSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_EQ(result, false);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_035
* @tc.desc  : Test CanMixForIncomingSession.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_035, TestSize.Level1)
{
    auto interruptServiceTest = std::make_shared<AudioInterruptService>();
    AudioInterrupt incomingInterrupt;
    AudioInterrupt activeInterrupt;
    AudioFocusEntry focusEntry;
    bool result = interruptServiceTest->CanMixForIncomingSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_FALSE(result);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_036
* @tc.desc  : Test CanMixForActiveSession.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_036, TestSize.Level1)
{
    auto interruptServiceTest = std::make_shared<AudioInterruptService>();
    AudioInterrupt incomingInterrupt;
    AudioInterrupt activeInterrupt;
    AudioFocusEntry focusEntry;
    bool result = interruptServiceTest->CanMixForActiveSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_FALSE(result);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_037
* @tc.desc  : Test RequestAudioFocus.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_037, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    int32_t clientId = interruptServiceTest->clientOnFocus_;
    AudioInterrupt audioInterrupt = {};
    audioInterrupt.contentType = ContentType::CONTENT_TYPE_RINGTONE;
    audioInterrupt.streamUsage = StreamUsage::STREAM_USAGE_VOICE_RINGTONE;
    audioInterrupt.audioFocusType.streamType = STREAM_RING;
    int32_t result = interruptServiceTest->RequestAudioFocus(clientId, audioInterrupt);
    EXPECT_EQ(result, SUCCESS);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_038
* @tc.desc  : Test AbandonAudioFocus.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_038, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    int32_t clientId = interruptServiceTest->clientOnFocus_;
    AudioInterrupt audioInterrupt = {};
    audioInterrupt.contentType = ContentType::CONTENT_TYPE_RINGTONE;
    audioInterrupt.streamUsage = StreamUsage::STREAM_USAGE_VOICE_RINGTONE;
    audioInterrupt.audioFocusType.streamType = STREAM_RING;
    int32_t result = interruptServiceTest->AbandonAudioFocus(clientId, audioInterrupt);
    EXPECT_EQ(result, SUCCESS);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_039
* @tc.desc  : Test AudioInterruptIsActiveInFocusList.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_039, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    int32_t zoneId = 0;
    uint32_t incomingSessionId = 0;
    bool result = interruptServiceTest->AudioInterruptIsActiveInFocusList(zoneId, incomingSessionId);
    EXPECT_EQ(result, 0);
    zoneId = 1;
    incomingSessionId = 1;
    result = interruptServiceTest->AudioInterruptIsActiveInFocusList(zoneId, incomingSessionId);
    EXPECT_EQ(result, 0);
    zoneId = 0;
    incomingSessionId = 2;
    result = interruptServiceTest->AudioInterruptIsActiveInFocusList(zoneId, incomingSessionId);
    EXPECT_EQ(result, 0);
}

/**
* @tc.name  : Test AudioInterruptIsStandbyInFocusList.
* @tc.number: AudioInterruptIsStandbyInFocusList_001
* @tc.desc  : Test AudioInterruptIsStandbyInFocusList returns true when stream is STANDBY.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptIsStandbyInFocusList_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, STANDBY);
    EXPECT_TRUE(interruptServiceTest->AudioInterruptIsStandbyInFocusList(0, 100));
    EXPECT_FALSE(interruptServiceTest->AudioInterruptIsStandbyInFocusList(0, 200));
    EXPECT_FALSE(interruptServiceTest->AudioInterruptIsStandbyInFocusList(1, 100));
}

/**
* @tc.name  : Test AudioInterruptIsStandbyInFocusList.
* @tc.number: AudioInterruptIsStandbyInFocusList_002
* @tc.desc  : Test AudioInterruptIsStandbyInFocusList returns false for non-STANDBY states.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptIsStandbyInFocusList_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);
    EXPECT_FALSE(interruptServiceTest->AudioInterruptIsStandbyInFocusList(0, 100));
}

/**
* @tc.name  : Test ActivateAudioInterrupt with STANDBY stream.
* @tc.number: ActivateAudioInterrupt_Standby_001
* @tc.desc  : Test activating interrupt when stream is already in STANDBY state returns SUCCESS directly.
*/
HWTEST_F(AudioInterruptUnitTest, ActivateAudioInterrupt_Standby_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, STANDBY);
    
    AudioInterrupt newInterrupt;
    newInterrupt.streamId = 100;
    newInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    auto result = interruptServiceTest->ActivateAudioInterrupt(0, newInterrupt, false);
    EXPECT_EQ(result.retCode, SUCCESS);
}

/**
* @tc.name  : Test GetStreamInFocus with STANDBY streams.
* @tc.number: GetStreamInFocus_Standby_001
* @tc.desc  : Test GetStreamInFocus skips STANDBY state streams.
*/
HWTEST_F(AudioInterruptUnitTest, GetStreamInFocus_Standby_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    
    AudioInterrupt standbyInterrupt;
    standbyInterrupt.streamId = 100;
    standbyInterrupt.audioFocusType.streamType = STREAM_RING;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(standbyInterrupt, STANDBY);
    
    AudioInterrupt activeInterrupt;
    activeInterrupt.streamId = 200;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(activeInterrupt, ACTIVE);
    
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    AudioStreamType streamType = interruptServiceTest->GetStreamInFocus(0);
    EXPECT_EQ(streamType, STREAM_MUSIC);
}

/**
* @tc.name  : Test UpdateStreamFocusStateToStandby.
* @tc.number: UpdateStreamFocusStateToStandby_001
* @tc.desc  : Test UpdateStreamFocusStateToStandby with ACTIVE state.
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateToStandby_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    audioInterrupt.pid = 1001;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);
    EXPECT_EQ(interruptServiceTest->UpdateStreamFocusStateToStandby(1001, 100), SUCCESS);
}

/**
* @tc.name  : Test UpdateStreamFocusStateToStandby with DUCK state.
* @tc.number: UpdateStreamFocusStateToStandby_002
* @tc.desc  : Test UpdateStreamFocusStateToStandby with DUCK state.
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateToStandby_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    audioInterrupt.pid = 1001;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, DUCK);
    EXPECT_EQ(interruptServiceTest->UpdateStreamFocusStateToStandby(1001, 100), SUCCESS);
}

/**
* @tc.name  : Test UpdateStreamFocusStateToActive.
* @tc.number: UpdateStreamFocusStateToActive_001
* @tc.desc  : Test UpdateStreamFocusStateToActive with STANDBY state.
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateToActive_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    audioInterrupt.pid = 1001;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, STANDBY);
    EXPECT_EQ(interruptServiceTest->UpdateStreamFocusStateToActive(1001, 100), SUCCESS);
}

/**
* @tc.name  : Test ProcessActiveInterrupt with STANDBY streams.
* @tc.number: ProcessActiveInterrupt_Standby_001
* @tc.desc  : Test ProcessActiveInterrupt skips STANDBY state streams.
*/
HWTEST_F(AudioInterruptUnitTest, ProcessActiveInterrupt_Standby_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    
    AudioInterrupt standbyInterrupt;
    standbyInterrupt.streamId = 100;
    standbyInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    standbyInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(standbyInterrupt, STANDBY);
    
    AudioInterrupt activeInterrupt;
    activeInterrupt.streamId = 200;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    activeInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(activeInterrupt, ACTIVE);
    
    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.streamType = STREAM_RING;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    
    std::pair<AudioFocusType, AudioFocusType> focusTypePair;
    focusTypePair.first.streamType = STREAM_MUSIC;
    focusTypePair.second.streamType = STREAM_RING;
    AudioFocusEntry focusEntry;
    focusEntry.isReject = false;
    focusEntry.hintType = INTERRUPT_HINT_NONE;
    interruptServiceTest->focusCfgMap_[focusTypePair] = focusEntry;
    
    interruptServiceTest->ProcessActiveInterrupt(0, incomingInterrupt);
    
    auto &focusInfoList = interruptServiceTest->zonesMap_[0]->audioFocusInfoList;
    bool foundStandby = false;
    for (auto &pair : focusInfoList) {
        if (pair.first.streamId == 100 && pair.second == STANDBY) {
            foundStandby = true;
            break;
        }
    }
    EXPECT_TRUE(foundStandby);
}

/**
* @tc.name  : Test GetHighestPriorityAudioSceneFromAudioSession with STANDBY.
* @tc.number: GetHighestPriorityAudioSceneFromAudioSession_Standby_001
* @tc.desc  : Test GetHighestPriorityAudioSceneFromAudioSession skips STANDBY streams and returns AUDIO_SCENE_DEFAULT.
*/
HWTEST_F(AudioInterruptUnitTest, GetHighestPriorityAudioSceneFromAudioSession_Standby_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    
    int32_t pid = 1001;
    AudioSessionStrategy strategy;
    strategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    auto ret = interruptServiceTest->sessionService_.ActivateAudioSession(pid, strategy);
    EXPECT_EQ(ret, SUCCESS);
    
    AudioInterrupt standbyStream;
    standbyStream.pid = pid;
    standbyStream.streamId = 100;
    standbyStream.audioFocusType.streamType = STREAM_RING;
    standbyStream.audioFocusType.isPlay = true;
    interruptServiceTest->sessionService_.sessionMap_[pid]->AddStreamInfo({standbyStream, STANDBY});
    
    AudioInterrupt activeStream;
    activeStream.pid = pid;
    activeStream.streamId = 200;
    activeStream.audioFocusType.streamType = STREAM_MUSIC;
    activeStream.audioFocusType.isPlay = true;
    interruptServiceTest->sessionService_.sessionMap_[pid]->AddStreamInfo({activeStream, ACTIVE});
    
    AudioInterrupt audioInterrupt;
    audioInterrupt.pid = pid;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    
    AudioScene scene = interruptServiceTest->GetHighestPriorityAudioSceneFromAudioSession(audioInterrupt,
        AUDIO_SCENE_DEFAULT);
    EXPECT_EQ(scene, AUDIO_SCENE_DEFAULT);
    
    interruptServiceTest->sessionService_.DeactivateAudioSession(pid);
}

/**
* @tc.name  : Test GetHighestPriorityAudioScene with STANDBY.
* @tc.number: GetHighestPriorityAudioScene_Standby_001
* @tc.desc  : Test GetHighestPriorityAudioScene skips STANDBY streams and returns scene from ACTIVE stream.
*/
HWTEST_F(AudioInterruptUnitTest, GetHighestPriorityAudioScene_Standby_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    
    AudioInterrupt standbyInterrupt;
    standbyInterrupt.streamId = 100;
    standbyInterrupt.isAudioSessionInterrupt = true;
    standbyInterrupt.pid = 1001;
    standbyInterrupt.audioFocusType.streamType = STREAM_RING;
    standbyInterrupt.audioFocusType.isPlay = true;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(standbyInterrupt, STANDBY);
    
    AudioInterrupt activeInterrupt;
    activeInterrupt.streamId = 200;
    activeInterrupt.isAudioSessionInterrupt = true;
    activeInterrupt.pid = 1001;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    activeInterrupt.audioFocusType.isPlay = true;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(activeInterrupt, ACTIVE);
    
    AudioSessionStrategy strategy;
    strategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    interruptServiceTest->sessionService_.ActivateAudioSession(1001, strategy);
    interruptServiceTest->sessionService_.sessionMap_[1001]->AddStreamInfo({standbyInterrupt, STANDBY});
    interruptServiceTest->sessionService_.sessionMap_[1001]->AddStreamInfo({activeInterrupt, ACTIVE});
    
    AudioScene scene = interruptServiceTest->GetHighestPriorityAudioScene(0);
    EXPECT_EQ(scene, AUDIO_SCENE_DEFAULT);
    
    interruptServiceTest->sessionService_.DeactivateAudioSession(1001);
}

/**
* @tc.name  : Test SimulateFocusEntry with STANDBY streams.
* @tc.number: SimulateFocusEntry_Standby_001
* @tc.desc  : Test SimulateFocusEntry handles STANDBY streams correctly.
*/
HWTEST_F(AudioInterruptUnitTest, SimulateFocusEntry_Standby_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    
    AudioInterrupt standbyInterrupt;
    standbyInterrupt.streamId = 100;
    standbyInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    standbyInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(standbyInterrupt, STANDBY);
    
    AudioInterrupt activeInterrupt;
    activeInterrupt.streamId = 200;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    activeInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(activeInterrupt, ACTIVE);
    
    auto result = interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_EQ(result.size(), 2);
}

/**
* @tc.name  : Test ResumeAudioFocusList with STANDBY streams.
* @tc.number: ResumeAudioFocusList_Standby_001
* @tc.desc  : Test ResumeAudioFocusList skips STANDBY streams.
*/
HWTEST_F(AudioInterruptUnitTest, ResumeAudioFocusList_Standby_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    
    AudioInterrupt standbyInterrupt;
    standbyInterrupt.streamId = 100;
    standbyInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(standbyInterrupt, STANDBY);
    
    AudioInterrupt activeInterrupt;
    activeInterrupt.streamId = 200;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(activeInterrupt, ACTIVE);
    
    interruptServiceTest->ResumeAudioFocusList(0, false);
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 2);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptService_040
* @tc.desc  : Test ClearAudioFocusBySessionID.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_040, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    sptr<AudioPolicyServer> server = nullptr;
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->ClearAudioFocusBySessionID(0);
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();

    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.empty(), true);
    interruptServiceTest->ClearAudioFocusBySessionID(0);
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.empty(), true);
    interruptServiceTest->ClearAudioFocusBySessionID(0);
    AudioInterrupt a1;
    a1.streamId = 1;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({a1, AudioFocuState::ACTIVE});
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 1);
    interruptServiceTest->ClearAudioFocusBySessionID(0);
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 1);
    interruptServiceTest->ClearAudioFocusBySessionID(-1);
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 1);
    interruptServiceTest->ClearAudioFocusBySessionID(1);
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 0);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceCanMixForIncomingSession_002
* @tc.desc  : Test CanMixForIncomingSession. incomingInterrupt.pid is -1
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForIncomingSession_002, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    AudioInterrupt incomingInterrupt;
    AudioInterrupt activeInterrupt;
    AudioFocusEntry focusEntry;
    auto ret = interruptService->CanMixForIncomingSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_FALSE(ret);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceCanMixForIncomingSession_003
* @tc.desc  : Test CanMixForIncomingSession. incomingSession is nullptr.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForIncomingSession_003, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    AudioInterrupt incomingInterrupt;
    AudioInterrupt activeInterrupt;
    AudioFocusEntry focusEntry;
    auto ret = interruptService->ActivateAudioSession(0, incomingInterrupt.pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret.retCode);

    EXPECT_FALSE(interruptService->CanMixForIncomingSession(incomingInterrupt, activeInterrupt, focusEntry));
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceCanMixForIncomingSession_004
* @tc.desc  : Test CanMixForIncomingSession. IsIncomingStreamLowPriority(focusEntry) is true.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForIncomingSession_004, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    AudioInterrupt incomingInterrupt;
    AudioInterrupt activeInterrupt;
    AudioFocusEntry focusEntry;
    strategyTest.concurrencyMode = AudioConcurrencyMode::MIX_WITH_OTHERS;
    auto ret = interruptService->ActivateAudioSession(0, incomingInterrupt.pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret.retCode);

    focusEntry.isReject = true;
    EXPECT_FALSE(interruptService->CanMixForIncomingSession(incomingInterrupt, activeInterrupt, focusEntry));
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceCanMixForIncomingSession_005
* @tc.desc  : Test CanMixForIncomingSession. IsIncomingStreamLowPriority(focusEntry) is false.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForIncomingSession_005, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    AudioInterrupt incomingInterrupt;
    AudioInterrupt activeInterrupt;
    AudioFocusEntry focusEntry;
    strategyTest.concurrencyMode = AudioConcurrencyMode::MIX_WITH_OTHERS;
    auto ret = interruptService->ActivateAudioSession(0, incomingInterrupt.pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret.retCode);

    focusEntry.isReject = false;
    focusEntry.actionOn = CURRENT;
    EXPECT_TRUE(interruptService->CanMixForIncomingSession(incomingInterrupt, activeInterrupt, focusEntry));
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceCanMixForSession_001
* @tc.desc  : Test CanMixForSession.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForSession_001, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    AudioInterrupt incomingInterrupt;
    AudioInterrupt activeInterrupt;
    AudioFocusEntry focusEntry;
    focusEntry.isReject = true;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;

    auto ret = interruptService->CanMixForSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_RemoveExistingFocus_001
 * @tc.desc  : Test RemoveExistingFocus.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_RemoveExistingFocus_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    int32_t appUid = 1;
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt1;
    audioInterrupt1.streamId = 100;
    audioInterrupt1.uid = 1;
    std::unordered_set<int32_t> uidActivedSessions;
    audioInterruptZone->audioFocusInfoList.clear();
    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt1, AudioFocuState{PAUSE});
    EXPECT_EQ(interruptServiceTest->zonesMap_.find(0), interruptServiceTest->zonesMap_.end());
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = audioInterruptZone;
    interruptServiceTest->zonesMap_[2] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->RemoveExistingFocus(appUid, uidActivedSessions);
    interruptServiceTest->zonesMap_[0] = nullptr;
    interruptServiceTest->RemoveExistingFocus(appUid, uidActivedSessions);
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_ResumeFocusByStreamId_001
 * @tc.desc  : Test ResumeFocusByStreamId.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_ResumeFocusByStreamId_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    InterruptEventInternal interruptEvent;
    interruptServiceTest->ResumeFocusByStreamId(0, interruptEvent);
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    auto retStatus = interruptServiceTest->SetAudioInterruptCallback(0, 0,
        sptr<RemoteObjectTestStub>::MakeSptr(), 0);
    EXPECT_EQ(retStatus, SUCCESS);
    interruptServiceTest->ResumeFocusByStreamId(0, interruptEvent);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceCanMixForSession_002
* @tc.desc  : Test CanMixForSession.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForSession_002, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    AudioInterrupt incomingInterrupt;
    AudioInterrupt activeInterrupt;
    AudioFocusEntry focusEntry;
    focusEntry.isReject = false;
    focusEntry.actionOn = CURRENT;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    strategyTest.concurrencyMode = AudioConcurrencyMode::MIX_WITH_OTHERS;
    auto ret1 = interruptService->ActivateAudioSession(0, incomingInterrupt.pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret1.retCode);

    ret1 = interruptService->ActivateAudioSession(0, incomingInterrupt.pid, strategyTest, true);
    EXPECT_EQ(SUCCESS, ret1.retCode);
    int32_t ret = interruptService->CanMixForSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_TRUE(ret);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceCanMixForSession_003
* @tc.desc  : Test CanMixForSession.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForSession_003, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    AudioInterrupt incomingInterrupt;
    AudioInterrupt activeInterrupt;
    AudioFocusEntry focusEntry;
    focusEntry.isReject = false;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    auto ret1 = interruptService->ActivateAudioSession(0, incomingInterrupt.pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret1.retCode);

    focusEntry.actionOn = CURRENT;
    strategyTest.concurrencyMode = AudioConcurrencyMode::MIX_WITH_OTHERS;
    ret1 = interruptService->ActivateAudioSession(0, activeInterrupt.pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret1.retCode);

    int32_t ret = interruptService->CanMixForSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_TRUE(ret);
}

/**
 * @tc.name  : Test AudioInterruptUnitTest.
 * @tc.number: SetAppConcurrencyMode_001
 * @tc.desc  : Test SetAppConcurrencyMode.
 */
HWTEST_F(AudioInterruptUnitTest, SetAppConcurrencyMode_001, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = GetPolicyServerTest();
    ASSERT_TRUE(server != nullptr);
    int32_t uid = 0;
    int32_t mode = 0;
    auto ret = server->SetAppConcurrencyMode(uid, mode);
    EXPECT_EQ(ret, SUCCESS);
    server->interruptService_ = nullptr;
    ret = server->SetAppConcurrencyMode(uid, mode);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    EXPECT_EQ(ret, ERR_UNKNOWN);
}
 
/**
 * @tc.name  : Test AudioInterruptUnitTest.
 * @tc.number: SetAppSilentOnDisplay_001
 * @tc.desc  : Test SetAppSilentOnDisplay.
 */
HWTEST_F(AudioInterruptUnitTest, SetAppSilentOnDisplay_001, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = GetPolicyServerTest();
    ASSERT_TRUE(server != nullptr);
    int32_t displayId = 1;
    auto ret = server->SetAppSilentOnDisplay(displayId);
    EXPECT_EQ(ret, SUCCESS);
    server->interruptService_ = nullptr;
    ret = server->SetAppSilentOnDisplay(displayId);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    EXPECT_EQ(ret, ERR_UNKNOWN);
}
 
/**
* @tc.name  : Test AudioInterruptUnitTest.
* @tc.number: AudioPolicyServer_009
* @tc.desc  : Test DeactivateAudioInterrupt.
*/
HWTEST_F(AudioInterruptUnitTest, AudioPolicyServer_001, TestSize.Level1)
{
    auto policyServerTest = GetPolicyServerTest();
    int32_t systemAbilityId = 3009;
    bool runOnCreate = false;
    sptr<AudioPolicyServer> server = sptr<AudioPolicyServer>::MakeSptr(systemAbilityId, runOnCreate);
 
    AudioInterrupt audioInterrupt;
    int32_t zoneID = 456;
    audioInterrupt.pid = getpid();
    audioInterrupt.uid = getuid();
    int32_t strategy = 0;
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    int32_t result = server->DeactivateAudioInterrupt(audioInterrupt, zoneID);
    EXPECT_EQ(result, SUCCESS);
    EXPECT_EQ(SUCCESS, policyServerTest->ActivateAudioSession(strategy));
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceCanMixForSession_004
* @tc.desc  : Test CanMixForSession.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForSession_004, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    interruptService->SetCallbackHandler(GetServerHandlerTest());
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt incomingInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, SESSION_ID_TEST);
    AudioInterrupt activeInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, SESSION_ID_TEST);
    activeInterrupt.pid = { -1 };
    AudioFocusEntry focusEntry;
    focusEntry.isReject = true;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;

    auto ret = interruptService->CanMixForSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_FALSE(ret);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceRemovePlaceholderInterruptForSession_002
* @tc.desc  : Test RemovePlaceholderInterruptForSession. About itZone.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceRemovePlaceholderInterruptForSession_002, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    int32_t pid = CALLER_PID;
    bool timeOut = IS_SESSION_TIMEOUT;
    interruptService->zonesMap_.find(DEFAULT_ZONE_ID)->second = nullptr;
    interruptService->RemovePlaceholderInterruptForSession(pid, timeOut);

    AudioInterrupt audioInterrupt = {};
    audioInterrupt.streamId = 2;
    audioInterrupt.pid = 2;
    interruptService->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptService->zonesMap_[0]->audioFocusInfoList.push_back(std::make_pair(audioInterrupt, ACTIVE));
    interruptService->RemovePlaceholderInterruptForSession(pid, timeOut);
    EXPECT_FALSE(interruptService->zonesMap_.empty());
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceRemovePlaceholderInterruptForSession_003
* @tc.desc  : Test RemovePlaceholderInterruptForSession. About itZone.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceRemovePlaceholderInterruptForSession_003, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);

    bool timeOut = IS_SESSION_TIMEOUT;
    AudioInterrupt audioInterrupt = {};
    audioInterrupt.streamId = 2;
    audioInterrupt.pid = 2;
    int32_t pid = audioInterrupt.pid;
    interruptService->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptService->zonesMap_[0]->audioFocusInfoList.push_back(std::make_pair(audioInterrupt, PLACEHOLDER));
    interruptService->RemovePlaceholderInterruptForSession(pid, timeOut);
    EXPECT_FALSE(interruptService->zonesMap_.empty());
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceDeactivateAudioSession_001
* @tc.desc  : Test DeactivateAudioSession.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceDeactivateAudioSession_001, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    int32_t pid = CALLER_PID;
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    int32_t ret = interruptService->DeactivateAudioSession(0, pid);
    EXPECT_EQ(ERR_ILLEGAL_STATE, ret);

    strategyTest.concurrencyMode = AudioConcurrencyMode::MIX_WITH_OTHERS;
    auto ret1 = interruptService->ActivateAudioSession(0, pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret1.retCode);
    ret = interruptService->DeactivateAudioSession(0, pid);
    EXPECT_EQ(SUCCESS, ret);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceAddActiveInterruptToSession_001
* @tc.desc  : Test AddActiveInterruptToSession.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceAddActiveInterruptToSession_001, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    int32_t pid = CALLER_PID;
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    interruptService->AddActiveInterruptToSession(pid);
    EXPECT_FALSE(interruptService->sessionService_.IsAudioSessionActivated(pid));
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceAddActiveInterruptToSession_002
* @tc.desc  : Test AddActiveInterruptToSession. About itZone.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceAddActiveInterruptToSession_002, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    int32_t pid = CALLER_PID;
    auto ret = interruptService->ActivateAudioSession(0, pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret.retCode);
    interruptService->zonesMap_.find(DEFAULT_ZONE_ID)->second = nullptr;
    interruptService->AddActiveInterruptToSession(pid);

    AudioInterrupt audioInterrupt = {};
    audioInterrupt.streamId = 2;
    audioInterrupt.pid = 2;
    interruptService->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptService->zonesMap_[0]->audioFocusInfoList.push_back(std::make_pair(audioInterrupt, ACTIVE));
    interruptService->AddActiveInterruptToSession(pid);
    EXPECT_FALSE(interruptService->zonesMap_.empty());
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceAddActiveInterruptToSession_003
* @tc.desc  : Test AddActiveInterruptToSession. About itZone.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceAddActiveInterruptToSession_003, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    int32_t pid = CALLER_PID;
    auto ret = interruptService->ActivateAudioSession(0, pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret.retCode);

    AudioInterrupt audioInterrupt = {};
    audioInterrupt.streamId = CALLER_PID;
    audioInterrupt.pid = CALLER_PID;
    interruptService->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptService->zonesMap_[0]->audioFocusInfoList.push_back(std::make_pair(audioInterrupt, ACTIVE));
    interruptService->AddActiveInterruptToSession(pid);
    EXPECT_FALSE(interruptService->zonesMap_.empty());
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceAddActiveInterruptToSession_006
* @tc.desc  : Test AddActiveInterruptToSession. About itZone.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceAddActiveInterruptToSession_006, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    AudioInterrupt incomingInterrupt = {};
    incomingInterrupt.pid = 1;

    AudioInterrupt activeInterrupt = {};
    activeInterrupt.pid = 2;
    AudioFocusEntry focusEntry;
    focusEntry.isReject = false;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    auto ret1 = interruptService->ActivateAudioSession(0, incomingInterrupt.pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret1.retCode);

    focusEntry.actionOn = CURRENT;
    activeInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    strategyTest.concurrencyMode = AudioConcurrencyMode::MIX_WITH_OTHERS;
    ret1 = interruptService->ActivateAudioSession(0, activeInterrupt.pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret1.retCode);
    interruptService->sessionService_.MarkSystemApp(activeInterrupt.pid);
    EXPECT_TRUE(interruptService->sessionService_.IsSystemApp(activeInterrupt.pid));

    int32_t ret = interruptService->CanMixForSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_TRUE(ret);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceAddActiveInterruptToSession_004
* @tc.desc  : Test AddActiveInterruptToSession. About itZone.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceAddActiveInterruptToSession_004, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    interruptService->zonesMap_.clear();
    int32_t pid = CALLER_PID;
    AudioInterrupt audioInterrupt = {};
    audioInterrupt.streamId = CALLER_PID;
    audioInterrupt.pid = CALLER_PID;
    interruptService->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptService->zonesMap_[0]->audioFocusInfoList.push_back(std::make_pair(audioInterrupt, ACTIVE));
    auto ret = interruptService->ActivateAudioSession(0, pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret.retCode);
    interruptService->AddActiveInterruptToSession(pid);
    EXPECT_FALSE(interruptService->zonesMap_.empty());
    interruptService->zonesMap_.clear();
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceAddActiveInterruptToSession_005
* @tc.desc  : Test AddActiveInterruptToSession. About itZone. itZone->second != nullptr.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceAddActiveInterruptToSession_005, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    interruptService->zonesMap_.clear();
    int32_t pid = CALLER_PID;
    AudioInterrupt audioInterrupt = {};
    audioInterrupt.streamId = CALLER_PID;
    audioInterrupt.pid = CALLER_PID;
    std::shared_ptr<AudioInterruptZone> audioInterruptZone = nullptr;
    interruptService->zonesMap_[0] = audioInterruptZone;
    auto ret = interruptService->ActivateAudioSession(0, pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret.retCode);
    interruptService->AddActiveInterruptToSession(pid);
    EXPECT_FALSE(interruptService->zonesMap_.empty());
    interruptService->zonesMap_.clear();
    audioInterruptZone.reset();
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceAddActiveInterruptToSession_007
* @tc.desc  : Test AddActiveInterruptToSession. About itZone.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceAddActiveInterruptToSession_007, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
    int32_t pid = CALLER_PID;
    auto ret = interruptService->ActivateAudioSession(0, pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret.retCode);

    interruptService->zoneManager_.service_ = GetTnterruptServiceTest().get();
    AudioInterrupt audioInterrupt = {};
    audioInterrupt.streamId = CALLER_PID;
    audioInterrupt.pid = CALLER_PID;
    interruptService->zoneManager_.service_->zonesMap_[1] = std::make_shared<AudioInterruptZone>();
    interruptService->zoneManager_.service_->zonesMap_[1]->audioFocusInfoList.push_back(
        std::make_pair(audioInterrupt, ACTIVE));
    interruptService->AddActiveInterruptToSession(pid);
    EXPECT_FALSE(interruptService->zonesMap_.empty());
}

/**
 * @tc.name  : Test GetAudioServerProxy API.
 * @tc.number: AudioInterruptServiceGetAudioServerProxy_001
 * @tc.desc  : Test OnSessionTimeout when g_adProxy is nullptr.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceGetAudioServerProxy_001, TestSize.Level1)
{
    audioInterruptService = GetTnterruptServiceTest();
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_NE(nullptr, audioInterruptService);

    sptr<IStandardAudioService> ret = audioInterruptService->GetAudioServerProxy();
    EXPECT_NE(nullptr, ret);
}

/**
 * @tc.name  : Test GetAudioServerProxy API.
 * @tc.number: AudioInterruptServiceGetAudioServerProxy_002
 * @tc.desc  : Test OnSessionTimeout when g_adProxy is not nullptr.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceGetAudioServerProxy_002, TestSize.Level1)
{
    audioInterruptService = GetTnterruptServiceTest();
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_NE(nullptr, audioInterruptService);

    sptr<IStandardAudioService> ret = audioInterruptService->GetAudioServerProxy();
    ret = audioInterruptService->GetAudioServerProxy();
    EXPECT_NE(nullptr, ret);
}

/**
 * @tc.name  : Test OnSessionTimeout API.
 * @tc.number: AudioInterruptServiceOnSessionTimeout_001
 * @tc.desc  : Test normal OnSessionTimeout.
 *             Test normal HandleSessionTimeOutEvent.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceOnSessionTimeout_001, TestSize.Level1)
{
    audioInterruptService = GetTnterruptServiceTest();
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_NE(nullptr, audioInterruptService);

    audioInterruptService->Init(serverTest);
    audioInterruptService->OnSessionTimeout(PIT_TEST);
    EXPECT_NE(nullptr, audioInterruptService->handler_);
}

/**
 * @tc.name  : Test OnSessionTimeout API.
 * @tc.number: AudioInterruptServiceOnSessionTimeout_002
 * @tc.desc  : Test normal OnSessionTimeout.
 *             Test normal HandleSessionTimeOutEvent.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceOnSessionTimeout_002, TestSize.Level1)
{
    audioInterruptService = GetTnterruptServiceTest();
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_NE(nullptr, audioInterruptService);

    audioInterruptService->Init(serverTest);
    audioInterruptService->handler_ = nullptr;
    audioInterruptService->OnSessionTimeout(PIT_TEST);
    EXPECT_EQ(nullptr, audioInterruptService->handler_);
}

/**
 * @tc.name  : Test ActivateAudioSession API.
 * @tc.number: AudioInterruptServiceActivateAudioSession_002
 * @tc.desc  : Test normal ActivateAudioSession.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceActivateAudioSession_002, TestSize.Level1)
{
    audioInterruptService = GetTnterruptServiceTest();
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_NE(nullptr, audioInterruptService);

    audioInterruptService->Init(serverTest);
    auto ret =  audioInterruptService->ActivateAudioSession(0, CALLER_PID_TEST, strategyTest);
    EXPECT_EQ(SUCCESS, ret.retCode);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceUnsetAudioManagerInterruptCallback_001
* @tc.desc  : Test UnsetAudioManagerInterruptCallback.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceUnsetAudioManagerInterruptCallback_001, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = nullptr;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(server);

    auto retStatus = interruptServiceTest->UnsetAudioManagerInterruptCallback();
    EXPECT_EQ(retStatus, SUCCESS);

    interruptServiceTest->handler_ = GetServerHandlerTest();
    retStatus = interruptServiceTest->UnsetAudioManagerInterruptCallback();
    EXPECT_EQ(retStatus, -62980100);
}

/**
 * @tc.name  : Test IsAudioSessionActivated API.
 * @tc.number: AudioInterruptServiceIsAudioSessionActivated_001
 * @tc.desc  : Test IsAudioSessionActivated.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceIsAudioSessionActivated_001, TestSize.Level1)
{
    audioInterruptService = GetTnterruptServiceTest();
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_NE(nullptr, audioInterruptService);

    audioInterruptService->Init(serverTest);
    int32_t PIT_TEST { -1 };
    bool ret = audioInterruptService->IsAudioSessionActivated(PIT_TEST);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test CanMixForActiveSession API.
 * @tc.number: AudioInterruptServiceCanMixForActiveSession_001
 * @tc.desc  : Test CanMixForActiveSession when return true.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForActiveSession_001, TestSize.Level1)
{
    audioInterruptService = GetTnterruptServiceTest();
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_NE(nullptr, audioInterruptService);

    audioInterruptService->Init(serverTest);
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt incomingInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, SESSION_ID_TEST);
    AudioInterrupt activeInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, SESSION_ID_TEST);
    AudioFocusEntry focusEntry;
    AudioSessionStrategy strategy;
    strategy.concurrencyMode = AudioConcurrencyMode::MIX_WITH_OTHERS;
    audioInterruptService->sessionService_.ActivateAudioSession(0, strategy);
    activeInterrupt.pid = { 0 };
    focusEntry.actionOn = INCOMING;
    bool ret = audioInterruptService->CanMixForActiveSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_TRUE(ret);
}

/**
 * @tc.name  : Test CanMixForActiveSession API.
 * @tc.number: AudioInterruptServiceCanMixForActiveSession_003
 * @tc.desc  : Test CanMixForActiveSession when IsAudioSessionActivated is true.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForActiveSession_003, TestSize.Level1)
{
    audioInterruptService = GetTnterruptServiceTest();
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_NE(nullptr, audioInterruptService);

    audioInterruptService->Init(serverTest);
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt incomingInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, SESSION_ID_TEST);
    AudioInterrupt activeInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, SESSION_ID_TEST);
    activeInterrupt.pid = { -1 };
    AudioFocusEntry focusEntry;
    bool ret = audioInterruptService->CanMixForActiveSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test CanMixForActiveSession API.
 * @tc.number: AudioInterruptServiceCanMixForActiveSession_004
 * @tc.desc  : Test CanMixForActiveSession when concurrencyMode is not MIX_WITH_OTHERS.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForActiveSession_004, TestSize.Level1)
{
    audioInterruptService = GetTnterruptServiceTest();
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_NE(nullptr, audioInterruptService);

    audioInterruptService->Init(serverTest);
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt incomingInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, SESSION_ID_TEST);
    AudioInterrupt activeInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, SESSION_ID_TEST);
    AudioFocusEntry focusEntry;
    AudioSessionStrategy strategy;
    std::shared_ptr<AudioSession> audioSession = std::make_shared<AudioSession>(0, strategy, audioSessionStateMonitor_);
    activeInterrupt.pid = { 0 };
    audioInterruptService->sessionService_.sessionMap_.insert({0, audioSession});
    std::shared_ptr<AudioSession> activeSession =
        audioInterruptService->sessionService_.sessionMap_[activeInterrupt.pid];
    activeSession->strategy_.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    bool ret = audioInterruptService->CanMixForActiveSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test CanMixForActiveSession API.
 * @tc.number: AudioInterruptServiceCanMixForActiveSession_005
 * @tc.desc  : Test CanMixForActiveSession when IsActiveStreamLowPriority is true and return false.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForActiveSession_005, TestSize.Level1)
{
    audioInterruptService = GetTnterruptServiceTest();
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_NE(nullptr, audioInterruptService);

    audioInterruptService->Init(serverTest);
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt incomingInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, SESSION_ID_TEST);
    AudioInterrupt activeInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, SESSION_ID_TEST);
    AudioFocusEntry focusEntry;
    focusEntry.actionOn = CURRENT;
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
    AudioSessionStrategy strategy;
    strategy.concurrencyMode = AudioConcurrencyMode::MIX_WITH_OTHERS;
    std::shared_ptr<AudioSession> audioSession = std::make_shared<AudioSession>(0, strategy, audioSessionStateMonitor_);
    activeInterrupt.pid = { 0 };
    audioInterruptService->sessionService_.sessionMap_.insert({0, audioSession});
    incomingInterrupt.audioFocusType.streamType = STREAM_VOICE_CALL;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    bool ret = audioInterruptService->CanMixForActiveSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_FALSE(ret);
}

/**
 * @tc.name  : Test CanMixForActiveSession API.
 * @tc.number: AudioInterruptServiceCanMixForActiveSession_006
 * @tc.desc  : Test CanMixForActiveSession when IsActiveStreamLowPriority is true and return true.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCanMixForActiveSession_006, TestSize.Level1)
{
    audioInterruptService = GetTnterruptServiceTest();
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_NE(nullptr, audioInterruptService);

    audioInterruptService->Init(serverTest);
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt incomingInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, SESSION_ID_TEST);
    AudioInterrupt activeInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, SESSION_ID_TEST);
    AudioFocusEntry focusEntry;
    focusEntry.actionOn = CURRENT;
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
    AudioSessionStrategy strategy;
    strategy.concurrencyMode = AudioConcurrencyMode::MIX_WITH_OTHERS;
    std::shared_ptr<AudioSession> audioSession =
        std::make_shared<AudioSession>(0, strategy, audioSessionStateMonitor_);
    ASSERT_NE(nullptr, audioSession);
    activeInterrupt.pid = { 0 };
    audioInterruptService->sessionService_.sessionMap_.insert({0, audioSession});
    incomingInterrupt.audioFocusType.streamType = STREAM_VOICE_CALL;
    activeInterrupt.audioFocusType.streamType = STREAM_VOICE_CALL;
    bool ret = audioInterruptService->CanMixForActiveSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_FALSE(ret);
    audioInterruptService->sessionService_.sessionMap_[0]->isSystemApp_ = true;
    audioInterruptService->sessionService_.sessionMap_[0]->state_ = AudioSessionState::SESSION_ACTIVE;
    ret = audioInterruptService->CanMixForActiveSession(incomingInterrupt, activeInterrupt, focusEntry);
    EXPECT_TRUE(ret);
}

/**
* @tc.name  : Test SendSessionTimeOutStopEvent
* @tc.number: SendSessionTimeOutStopEvent_001
* @tc.desc  : Test SendSessionTimeOutStopEvent
*/
HWTEST_F(AudioInterruptUnitTest, SendSessionTimeOutStopEvent_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();

    interruptServiceTest->zonesMap_.clear();
    std::shared_ptr<AudioPolicyServerHandler> handler = std::make_shared<AudioPolicyServerHandler>();
    interruptServiceTest->SetCallbackHandler(handler);
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt audioInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, 0);
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList;
    interruptServiceTest->SendSessionTimeOutStopEvent(0, audioInterrupt, audioFocusInfoList);
    EXPECT_NE(nullptr, interruptServiceTest->handler_);
}

/**
* @tc.name  : Test SendSessionTimeOutStopEvent
* @tc.number: SendSessionTimeOutStopEvent_002
* @tc.desc  : Test SendSessionTimeOutStopEvent
*/
HWTEST_F(AudioInterruptUnitTest, SendSessionTimeOutStopEvent_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();

    interruptServiceTest->zonesMap_.clear();
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt audioInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, 0);
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList;
    interruptServiceTest->SendSessionTimeOutStopEvent(0, audioInterrupt, audioFocusInfoList);
    EXPECT_EQ(interruptServiceTest->zonesMap_.find(0), interruptServiceTest->zonesMap_.end());
}

/**
* @tc.name  : Test SendSessionTimeOutStopEvent
* @tc.number: SendSessionTimeOutStopEvent_003
* @tc.desc  : Test SendSessionTimeOutStopEvent
*/
HWTEST_F(AudioInterruptUnitTest, SendSessionTimeOutStopEvent_003, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = nullptr;
    interruptServiceTest->zonesMap_[2] = std::make_shared<AudioInterruptZone>();
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt audioInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, 0);
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList;
    interruptServiceTest->SendSessionTimeOutStopEvent(1, audioInterrupt, audioFocusInfoList);
    auto it = interruptServiceTest->zonesMap_.find(1);
    EXPECT_EQ(nullptr, it->second);
}

/**
* @tc.name  : Test SendSessionTimeOutStopEvent
* @tc.number: SendSessionTimeOutStopEvent_004
* @tc.desc  : Test SendSessionTimeOutStopEvent
*/
HWTEST_F(AudioInterruptUnitTest, SendSessionTimeOutStopEvent_004, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    std::set<int32_t> pids = {100, 200, 300};

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[2] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_.find(0)->second->pids = pids;
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt audioInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, 0);
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList;
    interruptServiceTest->SendSessionTimeOutStopEvent(1, audioInterrupt, audioFocusInfoList);
    auto it = interruptServiceTest->zonesMap_.find(1);
    EXPECT_EQ(it->second->pids.find(100), it->second->pids.end());
}

/**
* @tc.name  : Test SendSessionTimeOutStopEvent
* @tc.number: SendSessionTimeOutStopEvent_005
* @tc.desc  : Test SendSessionTimeOutStopEvent
*/
HWTEST_F(AudioInterruptUnitTest, SendSessionTimeOutStopEvent_005, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();

    interruptServiceTest->zonesMap_.clear();
    std::shared_ptr<AudioInterruptZone> audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->pids = {1, 2, 3};
    interruptServiceTest->zonesMap_[0] = audioInterruptZone;
    interruptServiceTest->zonesMap_[1] = audioInterruptZone;
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt audioInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, 0);
    audioInterrupt.pid = 1;
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList;
    interruptServiceTest->SendSessionTimeOutStopEvent(1, audioInterrupt, audioFocusInfoList);
    auto it = interruptServiceTest->zonesMap_.find(1);
    EXPECT_NE(it->second->pids.find(1), it->second->pids.end());
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_DeactivateAudioInterruptInternal_001
 * @tc.desc  : Test DeactivateAudioInterruptInternal.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_DeactivateAudioInterruptInternal_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    AudioInterrupt audioInterrupt = {};
    AudioInterruptService audioInterruptService;
    AudioSessionStrategy strategy;

    interruptServiceTest->DeactivateAudioInterruptInternal(0, audioInterrupt, true);
    EXPECT_EQ(interruptServiceTest->zonesMap_.find(0), interruptServiceTest->zonesMap_.end());
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[2] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->DeactivateAudioInterruptInternal(0, audioInterrupt, true);
    EXPECT_NE(interruptServiceTest->zonesMap_.find(0), interruptServiceTest->zonesMap_.end());

    bool IS_SESSION_TIMEOUT = true;
    interruptServiceTest->Init(GetPolicyServerTest());
    auto ret = interruptServiceTest->ActivateAudioSession(0, 0, strategy);
    EXPECT_EQ(SUCCESS, ret.retCode);
    audioInterrupt.pid = 3;
    audioInterrupt.streamId = 3;
    interruptServiceTest->DeactivateAudioInterruptInternal(0, audioInterrupt, IS_SESSION_TIMEOUT);
    audioInterrupt.pid = 0;
    audioInterrupt.streamId = 0;
    interruptServiceTest->DeactivateAudioInterruptInternal(0, audioInterrupt, IS_SESSION_TIMEOUT);

    audioInterrupt.streamId = 0;
    std::pair<AudioInterrupt, AudioFocuState> pairTest = std::make_pair(audioInterrupt, ACTIVE);
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.push_back(pairTest);
    interruptServiceTest->DeactivateAudioInterruptInternal(0, audioInterrupt, true);
    EXPECT_EQ(VALUE_SUCCESS, interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.back().second);

    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_DeactivateAudioInterruptInternal_002
 * @tc.desc  : Test DeactivateAudioInterruptInternal.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_DeactivateAudioInterruptInternal_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    AudioInterrupt audioInterrupt = {};
    AudioSessionStrategy strategy;

    audioInterrupt.pid = 0;
    audioInterrupt.streamId = 0;
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->ActivateAudioSession(0, 0, strategy);
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    std::pair<AudioInterrupt, AudioFocuState> pairTest = std::make_pair(audioInterrupt, ACTIVE);
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.push_back(pairTest);
    interruptServiceTest->zonesMap_.find(0)->second->pids.insert(1);

    interruptServiceTest->DeactivateAudioInterruptInternal(0, audioInterrupt, true);
    EXPECT_FALSE(interruptServiceTest->zonesMap_.find(0)->second->pids.find(0) !=
        interruptServiceTest->zonesMap_.find(0)->second->pids.end());
    interruptServiceTest->zonesMap_.find(0)->second->pids.insert(0);
    interruptServiceTest->DeactivateAudioInterruptInternal(0, audioInterrupt, true);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->pids.find(0) !=
        interruptServiceTest->zonesMap_.find(0)->second->pids.end());

    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_UpdateAudioSceneFromInterrupt_002
 * @tc.desc  : Test UpdateAudioSceneFromInterrupt.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_UpdateAudioSceneFromInterrupt_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    ASSERT_TRUE(interruptServiceTest != nullptr);
    interruptServiceTest->zonesMap_.clear();

    interruptServiceTest->Init(GetPolicyServerTest());
    AudioInterruptChangeType changeType = DEACTIVATE_AUDIO_INTERRUPT;
    interruptServiceTest->UpdateAudioSceneFromInterrupt(AUDIO_SCENE_INVALID, changeType);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_UpdateAudioSceneFromInterrupt_003
 * @tc.desc  : Test UpdateAudioSceneFromInterrupt.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_UpdateAudioSceneFromInterrupt_003, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);
    int32_t ownerUid_ = 20020190;
    int32_t formerUid_ = 20020190;
    int32_t systemAbilityId = 0;
    audioInterruptService->policyServer_ = new AudioPolicyServer(systemAbilityId);
    EXPECT_NE(audioInterruptService->policyServer_, nullptr);
    auto coreService = std::make_shared<AudioCoreService>();
    audioInterruptService->policyServer_->eventEntry_ = CreateEventEntry(coreService);
    audioInterruptService->policyServer_->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();
    audioInterruptService->formerUid_.store(formerUid_);
    audioInterruptService->ownerUid_ = ownerUid_;
    AudioScene audioScene = AUDIO_SCENE_DEFAULT;
    AudioInterruptChangeType changeType = ACTIVATE_AUDIO_INTERRUPT;
    audioInterruptService->UpdateAudioSceneFromInterrupt(audioScene, changeType);
    ownerUid_ = 20020190;
    formerUid_ = -1;
    audioInterruptService->formerUid_.store(formerUid_);
    audioInterruptService->ownerUid_ = ownerUid_;
    audioInterruptService->UpdateAudioSceneFromInterrupt(audioScene, changeType);
    ownerUid_ = 20020190;
    formerUid_ = 20020191;
    audioInterruptService->formerUid_.store(formerUid_);
    audioInterruptService->ownerUid_ = ownerUid_;
    audioInterruptService->UpdateAudioSceneFromInterrupt(audioScene, changeType);
    EXPECT_NE(audioInterruptService->ownerUid_, formerUid_);
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_UpdateAudioSceneFromInterrupt_004
 * @tc.desc  : Test UpdateAudioSceneFromInterrupt.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_UpdateAudioSceneFromInterrupt_004, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);
    int32_t ownerUid_ = 20020190;
    int32_t formerUid_ = 20020190;
 
    int32_t systemAbilityId = 0;
    audioInterruptService->policyServer_ = new AudioPolicyServer(systemAbilityId);
    EXPECT_NE(audioInterruptService->policyServer_, nullptr);
    auto coreService = std::make_shared<AudioCoreService>();
    audioInterruptService->policyServer_->eventEntry_ = CreateEventEntry(coreService);
    audioInterruptService->policyServer_->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();
    AudioScene audioScene = AUDIO_SCENE_CALL_START;
    AudioInterruptChangeType changeType = ACTIVATE_AUDIO_INTERRUPT;
    audioInterruptService->UpdateAudioSceneFromInterrupt(audioScene, changeType);
    ownerUid_ = 20020190;
    formerUid_ = -1;
    audioInterruptService->formerUid_.store(formerUid_);
    audioInterruptService->ownerUid_ = ownerUid_;
    audioInterruptService->UpdateAudioSceneFromInterrupt(audioScene, changeType);
    ownerUid_ = 20020190;
    formerUid_ = 20020191;
    audioInterruptService->formerUid_.store(formerUid_);
    audioInterruptService->ownerUid_ = ownerUid_;
    audioInterruptService->UpdateAudioSceneFromInterrupt(audioScene, changeType);
    EXPECT_NE(audioInterruptService->ownerUid_, formerUid_);
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SendInterruptEvent_001
 * @tc.desc  : Test SendInterruptEvent.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SendInterruptEvent_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    std::list<std::pair<AudioInterrupt, AudioFocuState>> pairList;
    pairList.emplace_back(AudioInterrupt(), AudioFocuState::ACTIVE);
    auto it = pairList.begin();
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());

    bool removeFocusInfo;
    interruptServiceTest->SendInterruptEvent(ACTIVE, DUCK, it, removeFocusInfo);
    EXPECT_NE(interruptServiceTest->handler_, nullptr);

    interruptServiceTest->zonesMap_.clear();
}

/**
* @tc.name  : Test SendFocusChangeEvent
* @tc.number: SendFocusChangeEvent_001
* @tc.desc  : Test SendFocusChangeEvent
*/
HWTEST_F(AudioInterruptUnitTest, SendFocusChangeEvent_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt audioInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, 0);
    int32_t callbackCategory = 0;

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->SendFocusChangeEvent(0, callbackCategory, audioInterrupt);
    EXPECT_EQ(interruptServiceTest->zonesMap_.find(0), interruptServiceTest->zonesMap_.end());
}

/**
* @tc.name  : Test SendFocusChangeEvent
* @tc.number: SendFocusChangeEvent_002
* @tc.desc  : Test SendFocusChangeEvent
*/
HWTEST_F(AudioInterruptUnitTest, SendFocusChangeEvent_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    AudioFocusType audioFocusTypeTest;
    AudioInterrupt audioInterrupt(STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN, audioFocusTypeTest, 0);
    int32_t callbackCategory = 0;

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = nullptr;
    interruptServiceTest->zonesMap_[2] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->SendFocusChangeEvent(1, callbackCategory, audioInterrupt);
    auto it = interruptServiceTest->zonesMap_.find(1);
    EXPECT_EQ(nullptr, it->second);
    EXPECT_NE(interruptServiceTest->zonesMap_.find(1), interruptServiceTest->zonesMap_.end());
}

/**
* @tc.name  : Test SendActiveVolumeTypeChangeEvent
* @tc.number: SendActiveVolumeTypeChangeEvent_001
* @tc.desc  : Test SendActiveVolumeTypeChangeEvent
*/
HWTEST_F(AudioInterruptUnitTest, SendActiveVolumeTypeChangeEvent_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    EXPECT_NE(interruptServiceTest->handler_, nullptr);

    interruptServiceTest->zonesMap_.clear();
    int32_t zoneId = 0;
    interruptServiceTest->SendActiveVolumeTypeChangeEvent(zoneId);
    EXPECT_EQ(STREAM_MUSIC, interruptServiceTest->activeStreamType_);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptServiceReleaseAudioInterruptZone_001
* @tc.desc  : Test ReleaseAudioInterruptZone
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceReleaseAudioInterruptZone_001, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;
    auto coreService = std::make_shared<AudioCoreService>();
    server->eventEntry_ = CreateEventEntry(coreService);
    server->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        return 0;
    };

    auto retStatus = interruptServiceTest->ReleaseAudioInterruptZone(-1, getZoneFunc);
    EXPECT_EQ(retStatus, ERR_INVALID_PARAM);

    SetUid1041();
    retStatus = interruptServiceTest->ReleaseAudioInterruptZone(-1, getZoneFunc);
    EXPECT_EQ(retStatus, ERR_INVALID_PARAM);

    SetUid1041();
    retStatus = interruptServiceTest->ReleaseAudioInterruptZone(0, getZoneFunc);
    EXPECT_EQ(ERR_INVALID_PARAM, retStatus);

    SetUid1041();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();

    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();
    retStatus = interruptServiceTest->ReleaseAudioInterruptZone(1, getZoneFunc);
    EXPECT_EQ(ERR_INVALID_PARAM, retStatus);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceCreateAudioInterruptZone_001
* @tc.desc  : Test RCreateAudioInterruptZone.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceCreateAudioInterruptZone_001, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = nullptr;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(server);
    AudioZoneContext context;

    SetUid1041();
    auto retStatus = interruptServiceTest->CreateAudioInterruptZone(-1, context);
    EXPECT_EQ(retStatus, ERR_INVALID_PARAM);

    SetUid1041();
    retStatus = interruptServiceTest->CreateAudioInterruptZone(0, context);
    EXPECT_EQ(ERR_INVALID_PARAM, retStatus);

    SetUid1041();
    retStatus = interruptServiceTest->CreateAudioInterruptZone(2, context);
    EXPECT_EQ(ERR_INVALID_PARAM, retStatus);
}

/**
* @tc.name  : Test MigrateAudioInterruptZone
* @tc.number: MigrateAudioInterruptZone_001
* @tc.desc  : Test MigrateAudioInterruptZone
*/
HWTEST_F(AudioInterruptUnitTest, MigrateAudioInterruptZone_001, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        return 1;
    };

    SetUid1041();
    interruptServiceTest->zonesMap_.clear();
    int32_t signal = interruptServiceTest->MigrateAudioInterruptZone(0, getZoneFunc);
    EXPECT_EQ(ERR_INVALID_PARAM, signal);
    signal = interruptServiceTest->MigrateAudioInterruptZone(0, nullptr);
    EXPECT_EQ(ERR_INVALID_PARAM, signal);
}

/**
* @tc.name  : Test MigrateAudioInterruptZone
* @tc.number: MigrateAudioInterruptZone_002
* @tc.desc  : Test MigrateAudioInterruptZone
*/
HWTEST_F(AudioInterruptUnitTest, MigrateAudioInterruptZone_002, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;
    auto coreService = std::make_shared<AudioCoreService>();
    server->eventEntry_ = CreateEventEntry(coreService);
    server->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        return 1;
    };

    SetUid1041();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[2] = std::make_shared<AudioInterruptZone>();
    auto signal = interruptServiceTest->MigrateAudioInterruptZone(0, getZoneFunc);
    auto it = interruptServiceTest->zonesMap_.find(1);
    EXPECT_NE(nullptr, it->second);
    EXPECT_NE(interruptServiceTest->zonesMap_.find(1), interruptServiceTest->zonesMap_.end());
    EXPECT_EQ(SUCCESS, signal);
}

/**
* @tc.name  : Test MigrateAudioInterruptZone
* @tc.number: MigrateAudioInterruptZone_003
* @tc.desc  : Test MigrateAudioInterruptZone
*/
HWTEST_F(AudioInterruptUnitTest, MigrateAudioInterruptZone_003, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        return 1;
    };

    SetUid1041();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = nullptr;
    interruptServiceTest->zonesMap_[2] = std::make_shared<AudioInterruptZone>();
    auto signal = interruptServiceTest->MigrateAudioInterruptZone(1, getZoneFunc);
    EXPECT_NE(interruptServiceTest->zonesMap_.find(1), interruptServiceTest->zonesMap_.end());
    EXPECT_EQ(ERR_INVALID_PARAM, signal);
}

/**
* @tc.name  : Test MigrateAudioInterruptZone
* @tc.number: MigrateAudioInterruptZone_004
* @tc.desc  : Test MigrateAudioInterruptZone
*/
HWTEST_F(AudioInterruptUnitTest, MigrateAudioInterruptZone_004, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;
    auto coreService = std::make_shared<AudioCoreService>();
    server->eventEntry_ = CreateEventEntry(coreService);
    server->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        return 1;
    };

    SetUid1041();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[2] = std::make_shared<AudioInterruptZone>();
    int32_t signal = interruptServiceTest->MigrateAudioInterruptZone(1, getZoneFunc);
    EXPECT_EQ(SUCCESS, signal);
}

/**
* @tc.name  : Test MigrateAudioInterruptZone
* @tc.number: MigrateAudioInterruptZone_005
* @tc.desc  : Test MigrateAudioInterruptZone
*/
HWTEST_F(AudioInterruptUnitTest, MigrateAudioInterruptZone_005, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;
    auto coreService = std::make_shared<AudioCoreService>();
    server->eventEntry_ = CreateEventEntry(coreService);
    server->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        return 1;
    };

    SetUid1041();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[2] = std::make_shared<AudioInterruptZone>();
    auto ret = interruptServiceTest->MigrateAudioInterruptZone(1, getZoneFunc);
    EXPECT_NE(interruptServiceTest->zonesMap_.find(1), interruptServiceTest->zonesMap_.end());
    EXPECT_EQ(SUCCESS, ret);
}

static void AddMovieInterruptToList(AudioFocusList &list, int32_t streamId, int32_t uid,
    AudioFocuState state, const std::string &deviceTag = "")
{
    AudioInterrupt interrupt;
    interrupt.streamUsage = STREAM_USAGE_MOVIE;
    interrupt.audioFocusType.streamType = STREAM_MOVIE;
    interrupt.streamId = streamId;
    interrupt.uid = uid;
    interrupt.deviceTag = deviceTag;
    list.emplace_back(std::make_pair(interrupt, state));
}

static void AddMusicInterruptToList(AudioFocusList &list, int32_t streamId, int32_t uid,
    AudioFocuState state, const std::string &deviceTag = "")
{
    AudioInterrupt interrupt;
    interrupt.streamUsage = STREAM_USAGE_MUSIC;
    interrupt.audioFocusType.streamType = STREAM_MUSIC;
    interrupt.streamId = streamId;
    interrupt.uid = uid;
    interrupt.deviceTag = deviceTag;
    list.emplace_back(std::make_pair(interrupt, state));
}

static void AddVoipInterruptToList(AudioFocusList &list, int32_t streamId, int32_t uid,
    AudioFocuState state, const std::string &deviceTag = "")
{
    AudioInterrupt interrupt;
    interrupt.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    interrupt.audioFocusType.streamType = STREAM_VOICE_CALL;
    interrupt.streamId = streamId;
    interrupt.uid = uid;
    interrupt.deviceTag = deviceTag;
    list.emplace_back(std::make_pair(interrupt, state));
}

/**
* @tc.name  : Test MigrateAudioInterruptZone
* @tc.number: MigrateAudioInterruptZone_006
* @tc.desc  : Test MigrateAudioInterruptZone
*/
HWTEST_F(AudioInterruptUnitTest, MigrateAudioInterruptZone_006, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->coreService_ = AudioCoreService::GetCoreService();
    server->coreService_->Init();
    server->eventEntry_ = server->coreService_->GetEventEntry();
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;
    auto coreService = std::make_shared<AudioCoreService>();
    server->eventEntry_ = CreateEventEntry(coreService);
    server->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        if (uid == 2) {
            return 1;
        }
        return 0;
    };

    SetUid1041();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    auto &focusList = interruptServiceTest->zonesMap_[0]->audioFocusInfoList;
    AddMovieInterruptToList(focusList, 0, 1, AudioFocuState::PAUSE);
    AddVoipInterruptToList(focusList, 1, 2, AudioFocuState::ACTIVE);
    AddMusicInterruptToList(focusList, 2, 3, AudioFocuState::DUCK);

    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();
    EXPECT_NO_THROW(
        interruptServiceTest->MigrateAudioInterruptZone(0, getZoneFunc);
    );
    EXPECT_NE(interruptServiceTest->zonesMap_.find(1), interruptServiceTest->zonesMap_.end());
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 1);
    EXPECT_EQ(interruptServiceTest->zonesMap_[1]->audioFocusInfoList.size(), 1);
}

/**
* @tc.name  : Test MigrateAudioInterruptZone
* @tc.number: MigrateAudioInterruptZone_007
* @tc.desc  : Test MigrateAudioInterruptZone
*/
HWTEST_F(AudioInterruptUnitTest, MigrateAudioInterruptZone_007, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;
    auto coreService = std::make_shared<AudioCoreService>();
    server->eventEntry_ = CreateEventEntry(coreService);
    server->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    auto getZoneFunc = [](int32_t uid, const std::string &deviceTag,
        uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
        return 1;
    };

    SetUid1041();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    auto &focusList = interruptServiceTest->zonesMap_[0]->audioFocusInfoList;
    AddMusicInterruptToList(focusList, 0, 1, AudioFocuState::DUCK);

    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();
    EXPECT_NO_THROW(
        interruptServiceTest->MigrateAudioInterruptZone(0, getZoneFunc);
    );
    EXPECT_NE(interruptServiceTest->zonesMap_.find(1), interruptServiceTest->zonesMap_.end());
    EXPECT_EQ(interruptServiceTest->zonesMap_[1]->audioFocusInfoList.size(), 1);
}

/**
* @tc.name  : Test InjectInterruptToAudioZone
* @tc.number: InjectInterruptToAudioZone_001
* @tc.desc  : Test InjectInterruptToAudioZone
*/
HWTEST_F(AudioInterruptUnitTest, InjectInterruptToAudioZone_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    AudioFocusList interrupts;
    interruptServiceTest->zonesMap_.clear();
    auto ret = interruptServiceTest->InjectInterruptToAudioZone(0, interrupts);
    EXPECT_EQ(ERR_INVALID_PARAM, ret);
}

/**
* @tc.name  : Test InjectInterruptToAudioZone
* @tc.number: InjectInterruptToAudioZone_002
* @tc.desc  : Test InjectInterruptToAudioZone
*/
HWTEST_F(AudioInterruptUnitTest, InjectInterruptToAudioZone_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    AudioFocusList interrupts;

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = nullptr;

    SetUid1041();
    auto ret = interruptServiceTest->InjectInterruptToAudioZone(2, interrupts);
    EXPECT_EQ(ERR_INVALID_PARAM, ret);
    SetUid1041();
    ret = interruptServiceTest->InjectInterruptToAudioZone(1, interrupts);
    EXPECT_EQ(ERR_INVALID_PARAM, ret);
}

/**
* @tc.name  : Test InjectInterruptToAudioZone
* @tc.number: InjectInterruptToAudioZone_003
* @tc.desc  : Test InjectInterruptToAudioZone
*/
HWTEST_F(AudioInterruptUnitTest, InjectInterruptToAudioZone_003, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    AudioFocusList interrupts;

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();

    SetUid1041();
    EXPECT_NO_THROW(
        interruptServiceTest->InjectInterruptToAudioZone(1, interrupts);
    );
}

/**
* @tc.name  : Test InjectInterruptToAudioZone
* @tc.number: InjectInterruptToAudioZone_004
* @tc.desc  : Test InjectInterruptToAudioZone
*/
HWTEST_F(AudioInterruptUnitTest, InjectInterruptToAudioZone_004, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    AudioFocusList interrupts;
    interruptServiceTest->zonesMap_.clear();
    auto ret = interruptServiceTest->InjectInterruptToAudioZone(0, "", interrupts);
    EXPECT_EQ(ERR_INVALID_PARAM, ret);
}

/**
* @tc.name  : Test InjectInterruptToAudioZone
* @tc.number: InjectInterruptToAudioZone_005
* @tc.desc  : Test InjectInterruptToAudioZone
*/
HWTEST_F(AudioInterruptUnitTest, InjectInterruptToAudioZone_005, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    AudioFocusList interrupts;

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = nullptr;

    SetUid1041();
    auto ret = interruptServiceTest->InjectInterruptToAudioZone(2, "", interrupts);
    EXPECT_EQ(ERR_INVALID_PARAM, ret);
    SetUid1041();
    ret = interruptServiceTest->InjectInterruptToAudioZone(1, "", interrupts);
    EXPECT_EQ(ERR_INVALID_PARAM, ret);
}

/**
* @tc.name  : Test InjectInterruptToAudioZone
* @tc.number: InjectInterruptToAudioZone_006
* @tc.desc  : Test InjectInterruptToAudioZone
*/
HWTEST_F(AudioInterruptUnitTest, InjectInterruptToAudioZone_006, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    AudioFocusList interrupts;

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();

    SetUid1041();
    auto ret = interruptServiceTest->InjectInterruptToAudioZone(1, "", interrupts);
    EXPECT_EQ(ERR_INVALID_PARAM, ret);
}

/**
* @tc.name  : Test InjectInterruptToAudioZone
* @tc.number: InjectInterruptToAudioZone_007
* @tc.desc  : Test InjectInterruptToAudioZone
*/
HWTEST_F(AudioInterruptUnitTest, InjectInterruptToAudioZone_007, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->coreService_ = AudioCoreService::GetCoreService();
    server->coreService_->Init();
    server->eventEntry_ = server->coreService_->GetEventEntry();
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;
    AudioFocusList interrupts;
    auto coreService = std::make_shared<AudioCoreService>();
    server->eventEntry_ = CreateEventEntry(coreService);
    server->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();

    SetUid1041();
    EXPECT_NO_THROW(
        interruptServiceTest->InjectInterruptToAudioZone(1, "1", interrupts);
    );
}

/**
* @tc.name  : Test InjectInterruptToAudioZone
* @tc.number: InjectInterruptToAudioZone_008
* @tc.desc  : Test InjectInterruptToAudioZone
*/
HWTEST_F(AudioInterruptUnitTest, InjectInterruptToAudioZone_008, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;
    AudioFocusList interrupts;
    auto coreService = std::make_shared<AudioCoreService>();
    server->eventEntry_ = CreateEventEntry(coreService);
    server->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    SetUid1041();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    auto &focusList = interruptServiceTest->zonesMap_[0]->audioFocusInfoList;
    AddMovieInterruptToList(focusList, 0, 1, AudioFocuState::PAUSE);
    AddVoipInterruptToList(focusList, 1, 2, AudioFocuState::ACTIVE);
    AddMusicInterruptToList(focusList, 2, 3, AudioFocuState::DUCK);

    AddMovieInterruptToList(interrupts, 0, 1, AudioFocuState::PAUSE);
    AddMusicInterruptToList(interrupts, 2, 3, AudioFocuState::ACTIVE);

    EXPECT_NO_THROW(
        interruptServiceTest->InjectInterruptToAudioZone(0, interrupts);
    );
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 3);
}

/**
* @tc.name  : Test InjectInterruptToAudioZone
* @tc.number: InjectInterruptToAudioZone_009
* @tc.desc  : Test InjectInterruptToAudioZone
*/
HWTEST_F(AudioInterruptUnitTest, InjectInterruptToAudioZone_009, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;
    AudioFocusList interrupts;
    auto coreService = std::make_shared<AudioCoreService>();
    server->eventEntry_ = CreateEventEntry(coreService);
    server->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    auto &focusList = interruptServiceTest->zonesMap_[0]->audioFocusInfoList;
    AddMovieInterruptToList(focusList, 0, 1, AudioFocuState::PAUSE);
    AddVoipInterruptToList(focusList, 1, 2, AudioFocuState::ACTIVE, "test");
    AddMusicInterruptToList(focusList, 2, 3, AudioFocuState::DUCK, "test");

    AddMusicInterruptToList(interrupts, 2, 3, AudioFocuState::ACTIVE, "test");

    SetUid1041();
    EXPECT_NO_THROW(
        interruptServiceTest->InjectInterruptToAudioZone(0, "1", interrupts);
    );
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 3);
}

/**
* @tc.name  : Test InjectInterruptToAudioZone
* @tc.number: InjectInterruptToAudioZone_010
* @tc.desc  : Test InjectInterruptToAudioZone
*/
HWTEST_F(AudioInterruptUnitTest, InjectInterruptToAudioZone_010, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;
    AudioFocusList interrupts;
    auto coreService = std::make_shared<AudioCoreService>();
    server->eventEntry_ = CreateEventEntry(coreService);
    server->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    auto &focusList = interruptServiceTest->zonesMap_[0]->audioFocusInfoList;
    AddMovieInterruptToList(focusList, 0, 1, AudioFocuState::PAUSE);
    AddVoipInterruptToList(focusList, 1, 2, AudioFocuState::ACTIVE, "test");
    AddMusicInterruptToList(focusList, 2, 3, AudioFocuState::DUCK, "test");

    AddMusicInterruptToList(interrupts, 2, 3, AudioFocuState::PLACEHOLDER, "test");
    AddMovieInterruptToList(interrupts, 3, 4, AudioFocuState::ACTIVE, "test");

    SetUid1041();
    EXPECT_NO_THROW(
        interruptServiceTest->InjectInterruptToAudioZone(0, "1", interrupts);
    );
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 3);
}

/**
* @tc.name  : Test InjectInterruptToAudioZone
* @tc.number: InjectInterruptToAudioZone_011
* @tc.desc  : Test InjectInterruptToAudioZone
*/
HWTEST_F(AudioInterruptUnitTest, InjectInterruptToAudioZone_011, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;
    AudioFocusList interrupts;
    auto coreService = std::make_shared<AudioCoreService>();
    server->eventEntry_ = CreateEventEntry(coreService);
    server->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    auto &focusList = interruptServiceTest->zonesMap_[0]->audioFocusInfoList;

    AudioInterrupt interrupt;
    interrupt.streamUsage = STREAM_USAGE_MUSIC;
    interrupt.audioFocusType.streamType = STREAM_MUSIC;
    interrupt.streamId = 100100;
    interrupt.uid = 100;
    interrupt.deviceTag = "ABCDEFG";
    focusList.emplace_back(std::make_pair(interrupt, PLACEHOLDER));
    interrupts.emplace_back(std::make_pair(interrupt, ACTIVE));

    SetUid1041();
    EXPECT_NO_THROW(
        interruptServiceTest->InjectInterruptToAudioZone(0, "ABCDEFG", interrupts);
    );
    EXPECT_NE(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), -1);
}

/**
* @tc.name  : Test InjectInterruptToAudioZone
* @tc.number: InjectInterruptToAudioZone_012
* @tc.desc  : Test InjectInterruptToAudioZone
*/
HWTEST_F(AudioInterruptUnitTest, InjectInterruptToAudioZone_012, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = new (std::nothrow) AudioPolicyServer(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    server->interruptService_ = std::make_shared<AudioInterruptService>();
    server->interruptService_->Init(server);
    auto interruptServiceTest = server->interruptService_;
    AudioFocusList interrupts;
    auto coreService = std::make_shared<AudioCoreService>();
    server->eventEntry_ = CreateEventEntry(coreService);
    server->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    auto &focusList = interruptServiceTest->zonesMap_[0]->audioFocusInfoList;

    AudioInterrupt interrupt;
    interrupt.streamUsage = STREAM_USAGE_MUSIC;
    interrupt.audioFocusType.streamType = STREAM_MUSIC;
    interrupt.streamId = 100100;
    interrupt.uid = 100;
    interrupt.deviceTag = "ABCDEFG";
    focusList.emplace_back(std::make_pair(interrupt, ACTIVE));

    SetUid1041();
    EXPECT_NO_THROW(
        interruptServiceTest->InjectInterruptToAudioZone(0, "ABCDEFG", {});
    );
    EXPECT_NE(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), -1);
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_001
 * @tc.desc  : Test SimulateFocusEntry.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    AudioInterrupt audioInterrupt = {};

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0) == interruptServiceTest->zonesMap_.end());

    interruptServiceTest->zonesMap_[0] = nullptr;
    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second == nullptr);

    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    std::pair<AudioInterrupt, AudioFocuState> pairTest = std::make_pair(audioInterrupt, ACTIVE);
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.push_back(pairTest);
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->first.mode = SHARE_MODE;
    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.back().first.mode == SHARE_MODE);

    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->first.mode = INDEPENDENT_MODE;
    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_FALSE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.back().first.mode == SHARE_MODE);

    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_002
 * @tc.desc  : Test SimulateFocusEntry.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    AudioInterrupt audioInterrupt = {};
    AudioInterruptService audioInterruptService;

    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    std::pair<AudioInterrupt, AudioFocuState> pairTest = std::make_pair(audioInterrupt, PAUSE);
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.push_back(pairTest);
    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_FALSE(interruptServiceTest->zonesMap_.find(0)->second == nullptr);

    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_003
 * @tc.desc  : Test SimulateFocusEntry.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_003, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    AudioInterrupt audioInterrupt = {};
    AudioInterruptService audioInterruptService;

    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    std::pair<AudioInterrupt, AudioFocuState> pairTest = std::make_pair(audioInterrupt, PLACEHOLDER);
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.push_back(pairTest);
    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_FALSE(interruptServiceTest->zonesMap_.find(0)->second == nullptr);

    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_004
 * @tc.desc  : Test SimulateFocusEntry.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_004, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    AudioInterrupt audioInterrupt = {};

    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    std::pair<AudioInterrupt, AudioFocuState> pairTest = std::make_pair(audioInterrupt, PAUSE);
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.push_back(pairTest);

    std::pair<AudioFocusType, AudioFocusType> audioFocusTypePair = std::make_pair(
        interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->first.audioFocusType,
        interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->first.audioFocusType
    );
    interruptServiceTest->focusCfgMap_[audioFocusTypePair] = {};

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_FALSE(interruptServiceTest->zonesMap_.find(0)->second == nullptr);

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->focusCfgMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_005
 * @tc.desc  : Test SimulateFocusEntry.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_005, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();

    interruptServiceTest->zonesMap_[0] = nullptr;
    interruptServiceTest->SimulateFocusEntry(1);
    EXPECT_EQ(interruptServiceTest->zonesMap_.find(1), interruptServiceTest->zonesMap_.end());

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second == nullptr);

    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->SimulateFocusEntry(1);
    AudioInterrupt interrupt;
    interruptServiceTest->zonesMap_.find(1)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt, STOP));
    EXPECT_FALSE(interruptServiceTest->zonesMap_.find(1)->second->audioFocusInfoList.empty());

    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_006
 * @tc.desc  : Test SimulateFocusEntry.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_006, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();

    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, PLACEHOLDER));
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));
    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == PLACEHOLDER);

    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_007
 * @tc.desc  : Test SimulateFocusEntry and IsSameAppInShareMode is true.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_007, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();

    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = SHARE_MODE;
    interrupt_1.pid = 0;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, ACTIVE));

    interrupt_2.mode = SHARE_MODE;
    interrupt_2.pid = 0;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == ACTIVE);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_008
 * @tc.desc  : Test SimulateFocusEntry and IsSameAppInShareMode is true.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_008, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = SHARE_MODE;
    interrupt_1.pid = 0;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, PLACEHOLDER));

    interrupt_2.mode = SHARE_MODE;
    interrupt_2.pid = 0;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == PLACEHOLDER);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_009
 * @tc.desc  : Test SimulateFocusEntry and IsSameAppInShareMode is false.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_009, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = SHARE_MODE;
    interrupt_1.pid = 0;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, PLACEHOLDER));

    interrupt_2.mode = SHARE_MODE;
    interrupt_2.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == PLACEHOLDER);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_010
 * @tc.desc  : Test SimulateFocusEntry and IsSameAppInShareMode is false.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_010, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = SHARE_MODE;
    interrupt_1.pid = 0;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, ACTIVE));

    interrupt_2.mode = SHARE_MODE;
    interrupt_2.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == ACTIVE);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_011
 * @tc.desc  : Test SimulateFocusEntry and IsSameAppInShareMode is false.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_011, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = SHARE_MODE;
    interrupt_1.pid = -1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, PLACEHOLDER));

    interrupt_2.mode = SHARE_MODE;
    interrupt_2.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == PLACEHOLDER);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_012
 * @tc.desc  : Test SimulateFocusEntry and IsSameAppInShareMode is false.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_012, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = SHARE_MODE;
    interrupt_1.pid = -1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, ACTIVE));

    interrupt_2.mode = SHARE_MODE;
    interrupt_2.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == ACTIVE);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_013
 * @tc.desc  : Test SimulateFocusEntry and IsSameAppInShareMode is false.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_013, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = SHARE_MODE;
    interrupt_1.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, PLACEHOLDER));

    interrupt_2.mode = SHARE_MODE;
    interrupt_2.pid = -1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == PLACEHOLDER);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_014
 * @tc.desc  : Test SimulateFocusEntry and IsSameAppInShareMode is false.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_014, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = SHARE_MODE;
    interrupt_1.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, ACTIVE));

    interrupt_2.mode = SHARE_MODE;
    interrupt_2.pid = -1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == ACTIVE);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_015
 * @tc.desc  : Test SimulateFocusEntry and IsSameAppInShareMode is false.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_015, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = INDEPENDENT_MODE;
    interrupt_1.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, ACTIVE));

    interrupt_2.mode = SHARE_MODE;
    interrupt_2.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == ACTIVE);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_016
 * @tc.desc  : Test SimulateFocusEntry and IsSameAppInShareMode is false.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_016, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = INDEPENDENT_MODE;
    interrupt_1.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, PLACEHOLDER));

    interrupt_2.mode = SHARE_MODE;
    interrupt_2.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == PLACEHOLDER);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_017
 * @tc.desc  : Test SimulateFocusEntry and IsSameAppInShareMode is false.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_017, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = SHARE_MODE;
    interrupt_1.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, ACTIVE));

    interrupt_2.mode = INDEPENDENT_MODE;
    interrupt_2.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == ACTIVE);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_018
 * @tc.desc  : Test SimulateFocusEntry and IsSameAppInShareMode is false.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_018, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = SHARE_MODE;
    interrupt_1.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, PLACEHOLDER));

    interrupt_2.mode = INDEPENDENT_MODE;
    interrupt_2.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == PLACEHOLDER);
    interruptServiceTest->zonesMap_.clear();
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_SimulateFocusEntry_019
 * @tc.desc  : Test SimulateFocusEntry.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_019, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt interrupt_1;
    AudioInterrupt interrupt_2;

    interrupt_1.mode = SHARE_MODE;
    interrupt_1.pid = 0;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_1, ACTIVE));

    interrupt_2.mode = SHARE_MODE;
    interrupt_2.pid = 1;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(
        std::make_pair(interrupt_2, PLACEHOLDER));

    interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_TRUE(interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.begin()->second == ACTIVE);
    interruptServiceTest->zonesMap_.clear();
}

/**
* @tc.name  : Test SimulateFocusEntry
* @tc.number: AudioInterruptService_SimulateFocusEntry_020
* @tc.desc  : Test SimulateFocusEntry
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_020, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();

    AudioInterrupt interruptTest;
    interruptTest.mode = INDEPENDENT_MODE;
    interruptTest.pid = 0;
    std::pair<AudioInterrupt, AudioFocuState> audioFocusTypePair;
    audioFocusTypePair.first = interruptTest;
    audioFocusTypePair.second = PLACEHOLDER;
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    auto ret = interruptServiceTest->SimulateFocusEntry(0);
    EXPECT_EQ(PLACEHOLDER, ret.begin()->second);
}

/**
* @tc.name  : Test SimulateFocusEntry
* @tc.number: AudioInterruptService_SimulateFocusEntry_021
* @tc.desc  : Test SimulateFocusEntry
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_021, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();

    AudioInterrupt interruptTest;
    interruptTest.mode = SHARE_MODE;
    interruptTest.pid = 0;
    std::pair<AudioInterrupt, AudioFocuState> audioFocusTypePair;
    audioFocusTypePair.first = interruptTest;
    audioFocusTypePair.second = ACTIVE;
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    auto ret = interruptServiceTest->SimulateFocusEntry(0);
    auto it = ret.begin();
    EXPECT_EQ(SHARE_MODE, it->first.mode);
    EXPECT_NE(-1, it->first.pid);
    std::advance(it, 1);
    EXPECT_EQ(SHARE_MODE, it->first.mode);
    EXPECT_NE(-1, it->first.pid);
    EXPECT_EQ(ret.begin()->first.pid, it->first.pid);
}

/**
* @tc.name  : Test SimulateFocusEntry
* @tc.number: AudioInterruptService_SimulateFocusEntry_022
* @tc.desc  : Test SimulateFocusEntry
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_022, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->focusCfgMap_.clear();


    AudioInterrupt interruptTest;
    interruptTest.mode = SHARE_MODE;
    interruptTest.pid = 0;
    std::pair<AudioInterrupt, AudioFocuState> audioFocusTypePair;
    audioFocusTypePair.first = interruptTest;
    audioFocusTypePair.second = ACTIVE;
    audioFocusTypePair.first.audioFocusType.streamType = STREAM_VOICE_CALL;
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    std::pair<AudioFocusType, AudioFocusType> focusTypePair;
    AudioFocusEntry FocusEntryTest;
    FocusEntryTest.isReject = false;
    FocusEntryTest.hintType = static_cast<InterruptHint>(INTERRUPT_HINT_ERROR);
    focusTypePair.first.streamType = STREAM_VOICE_CALL;
    focusTypePair.second.streamType = STREAM_MUSIC;
    interruptServiceTest->focusCfgMap_[focusTypePair] = FocusEntryTest;
    audioFocusTypePair.first.pid = 1;
    audioFocusTypePair.second = PAUSE;
    audioFocusTypePair.first.audioFocusType.streamType = STREAM_VOICE_CALL;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    audioFocusTypePair.first.audioFocusType.streamType = STREAM_MUSIC;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    auto ret = interruptServiceTest->SimulateFocusEntry(0);
    auto it = ret.begin();
    std::advance(it, 1);
    EXPECT_EQ(PAUSE, it->second);
}

/**
* @tc.name  : Test SimulateFocusEntry
* @tc.number: AudioInterruptService_SimulateFocusEntry_023
* @tc.desc  : Test SimulateFocusEntry
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_023, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->focusCfgMap_.clear();

    AudioInterrupt interruptTest;
    interruptTest.mode = SHARE_MODE;
    interruptTest.pid = 0;
    std::pair<AudioInterrupt, AudioFocuState> audioFocusTypePair;
    audioFocusTypePair.first = interruptTest;
    audioFocusTypePair.second = ACTIVE;
    audioFocusTypePair.first.audioFocusType.streamType = STREAM_VOICE_CALL;
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    std::pair<AudioFocusType, AudioFocusType> focusTypePair;
    AudioFocusEntry FocusEntryTest;
    FocusEntryTest.isReject = false;
    FocusEntryTest.hintType = static_cast<InterruptHint>(INTERRUPT_HINT_ERROR);
    focusTypePair.first.streamType = STREAM_VOICE_CALL;
    focusTypePair.second.streamType = STREAM_MUSIC;
    interruptServiceTest->focusCfgMap_[focusTypePair] = FocusEntryTest;
    audioFocusTypePair.first.pid = 1;
    audioFocusTypePair.second = ACTIVE;
    audioFocusTypePair.first.audioFocusType.streamType = STREAM_VOICE_CALL;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    interruptTest.mode = INDEPENDENT_MODE;
    audioFocusTypePair.first.audioFocusType.streamType = STREAM_MUSIC;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    auto ret = interruptServiceTest->SimulateFocusEntry(0);
    auto it = ret.begin();
    std::advance(it, 1);
    EXPECT_NE(PAUSE, it->second);
    EXPECT_EQ(STREAM_VOICE_CALL, it->first.audioFocusType.streamType);
}

/**
* @tc.name  : Test SimulateFocusEntry
* @tc.number: AudioInterruptService_SimulateFocusEntry_024
* @tc.desc  : Test SimulateFocusEntry
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_SimulateFocusEntry_024, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->focusCfgMap_.clear();


    AudioInterrupt interruptTest;
    interruptTest.mode = SHARE_MODE;
    interruptTest.pid = 0;
    std::pair<AudioInterrupt, AudioFocuState> audioFocusTypePair;
    audioFocusTypePair.first = interruptTest;
    audioFocusTypePair.second = ACTIVE;
    audioFocusTypePair.first.audioFocusType.streamType = STREAM_VOICE_CALL;
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    std::pair<AudioFocusType, AudioFocusType> focusTypePair;
    AudioFocusEntry FocusEntryTest;
    FocusEntryTest.isReject = false;
    FocusEntryTest.hintType = static_cast<InterruptHint>(INTERRUPT_HINT_ERROR);
    focusTypePair.first.streamType = STREAM_VOICE_CALL;
    focusTypePair.second.streamType = STREAM_MUSIC;
    interruptServiceTest->focusCfgMap_[focusTypePair] = FocusEntryTest;
    audioFocusTypePair.first.pid = 1;
    audioFocusTypePair.second = PLACEHOLDER;
    audioFocusTypePair.first.audioFocusType.streamType = STREAM_VOICE_CALL;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    interruptTest.mode = INDEPENDENT_MODE;
    audioFocusTypePair.first.audioFocusType.streamType = STREAM_MUSIC;
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    auto ret = interruptServiceTest->SimulateFocusEntry(0);
    auto it = ret.begin();
    std::advance(it, 1);
    EXPECT_EQ(PLACEHOLDER, it->second);
    std::advance(it, 2);
    EXPECT_NE(SHARE_MODE, it->first.mode);
}

/**
* @tc.name  : Test AudioInterruptService.
* @tc.number: AudioInterruptServiceRequestAudioFocus_001
* @tc.desc  : Test RequestAudioFocus.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptServiceRequestAudioFocus_001, TestSize.Level1)
{
    sptr<AudioPolicyServer> server = nullptr;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(server);
    AudioInterrupt incomingInterrupt;

    interruptServiceTest->clientOnFocus_ = 0;
    auto retStatus = interruptServiceTest->RequestAudioFocus(0, incomingInterrupt);
    EXPECT_EQ(retStatus, SUCCESS);

    interruptServiceTest->clientOnFocus_ = 0;
    retStatus = interruptServiceTest->RequestAudioFocus(1, incomingInterrupt);
    EXPECT_EQ(retStatus, SUCCESS);

    interruptServiceTest->focussedAudioInterruptInfo_ = std::make_unique<AudioInterrupt>();
    interruptServiceTest->clientOnFocus_ = 0;
    retStatus = interruptServiceTest->RequestAudioFocus(1, incomingInterrupt);
    EXPECT_EQ(retStatus, SUCCESS);
}

/**
 * @tc.name  : Test AudioInterruptService.
 * @tc.number: AudioInterruptService_DeactivateAudioInterruptInternal_004
 * @tc.desc  : Test DeactivateAudioInterruptInternal.
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_DeactivateAudioInterruptInternal_004, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    AudioInterrupt audioInterrupt = {};
    AudioInterruptService audioInterruptService;

    interruptServiceTest->DeactivateAudioInterruptInternal(0, audioInterrupt, true);
    EXPECT_EQ(interruptServiceTest->zonesMap_.find(0), interruptServiceTest->zonesMap_.end());
    audioInterrupt.pid = 0;
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->DeactivateAudioInterruptInternal(0, audioInterrupt, true);
    EXPECT_NE(interruptServiceTest->zonesMap_.find(0), interruptServiceTest->zonesMap_.end());

    interruptServiceTest->zonesMap_.clear();
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_GetAppState_001
* @tc.desc  : Test GetAppState
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_GetAppState_001, TestSize.Level1)
{
    auto server = GetPolicyServerTest();
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    int32_t appPid = -1;

    uint8_t ret = AudioInterruptUtils::GetAppState(appPid);
    EXPECT_EQ(ret, 0);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_WriteStartDfxMsg_001
* @tc.desc  : Test WriteStartDfxMsg
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_WriteStartDfxMsg_001, TestSize.Level1)
{
    auto server = GetPolicyServerTest();
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->Init(server);

    InterruptDfxBuilder dfxBuilder;
    AudioInterrupt audioInterrupt = {};
    audioInterrupt.state == State::PREPARED;
    audioInterrupt.audioFocusType.streamType = STREAM_DEFAULT;
    audioInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    audioInterrupt.audioFocusType.isPlay = false;

    interruptServiceTest->WriteStartDfxMsg(dfxBuilder, audioInterrupt);
    EXPECT_NE(interruptServiceTest->dfxCollector_, nullptr);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_WriteSessionTimeoutDfxEvent_001
* @tc.desc  : Test WriteSessionTimeoutDfxEvent
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_WriteSessionTimeoutDfxEvent_001, TestSize.Level1)
{
    auto server = GetPolicyServerTest();
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->Init(server);

    int32_t pid = 1001;
    AudioInterrupt interruptTest;
    interruptTest.mode = SHARE_MODE;
    interruptTest.pid = 0;
    std::pair<AudioInterrupt, AudioFocuState> audioFocusTypePair;
    audioFocusTypePair.first = interruptTest;
    audioFocusTypePair.second = ACTIVE;
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    interruptServiceTest->WriteSessionTimeoutDfxEvent(pid);
    EXPECT_NE(interruptServiceTest->zonesMap_.find(0), interruptServiceTest->zonesMap_.end());
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_WriteStopDfxMsg_001
* @tc.desc  : Test WriteStopDfxMsg
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_WriteStopDfxMsg_001, TestSize.Level1)
{
    auto server = GetPolicyServerTest();
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->Init(server);

    int32_t pid = 1001;
    AudioInterrupt interruptTest;
    interruptTest.mode = SHARE_MODE;
    interruptTest.pid = 0;
    interruptTest.state = State::RELEASED;
    std::pair<AudioInterrupt, AudioFocuState> audioFocusTypePair;
    audioFocusTypePair.first = interruptTest;
    audioFocusTypePair.second = ACTIVE;
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_.find(0)->second->audioFocusInfoList.emplace_back(audioFocusTypePair);

    interruptServiceTest->WriteStopDfxMsg(interruptTest);
    EXPECT_NE(interruptServiceTest->zonesMap_.find(0), interruptServiceTest->zonesMap_.end());
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_AudioSessionInfoDump_001
* @tc.desc  : Test AudioSessionInfoDump
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_AudioSessionInfoDump_001, TestSize.Level1)
{
    auto server = GetPolicyServerTest();
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->zonesMap_.clear();
    std::string dumpString = "test dump string";
    interruptServiceTest->Init(server);
    interruptServiceTest->sessionService_.AudioSessionInfoDump(dumpString);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_101
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_101, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    AudioInterrupt activeInterrupt;
    activeInterrupt.audioFocusType.streamType = STREAM_VOICE_CALL;

    auto ret = audioInterruptService->IsCanMixInterrupt(incomingInterrupt, activeInterrupt);
    EXPECT_EQ(ret, false);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_102
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_102, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    AudioInterrupt activeInterrupt;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;

    auto ret = audioInterruptService->IsCanMixInterrupt(incomingInterrupt, activeInterrupt);
    EXPECT_EQ(ret, true);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_103
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_103, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    AudioInterrupt activeInterrupt;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;

    auto ret = audioInterruptService->IsCanMixInterrupt(incomingInterrupt, activeInterrupt);
    EXPECT_EQ(ret, true);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_104
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_104, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    incomingInterrupt.audioFocusType.streamType = STREAM_VOICE_CALL;
    AudioInterrupt activeInterrupt;
    activeInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;

    auto ret = audioInterruptService->IsCanMixInterrupt(incomingInterrupt, activeInterrupt);
    EXPECT_EQ(ret, false);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_105
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_105, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    incomingInterrupt.audioFocusType.streamType = STREAM_VOICE_CALL;
    AudioInterrupt activeInterrupt;
    activeInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;

    auto ret = audioInterruptService->IsCanMixInterrupt(incomingInterrupt, activeInterrupt);
    EXPECT_EQ(ret, true);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_106
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_106, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    incomingInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    AudioInterrupt activeInterrupt;
    activeInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;

    auto ret = audioInterruptService->IsCanMixInterrupt(incomingInterrupt, activeInterrupt);
    EXPECT_EQ(ret, true);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_107
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_107, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    incomingInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    AudioInterrupt activeInterrupt;
    activeInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;

    auto ret = audioInterruptService->IsCanMixInterrupt(incomingInterrupt, activeInterrupt);
    EXPECT_EQ(ret, false);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_135
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_135, TestSize.Level1)
{
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);

    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;

    AudioInterrupt activeInterrupt;
    activeInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    activeInterrupt.pid = 2;
    strategyTest.concurrencyMode = AudioConcurrencyMode::MIX_WITH_OTHERS;
    auto ret1 = interruptService->ActivateAudioSession(0, activeInterrupt.pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret1.retCode);
    interruptService->sessionService_.MarkSystemApp(activeInterrupt.pid);
    EXPECT_TRUE(interruptService->sessionService_.IsSystemApp(activeInterrupt.pid));

    int32_t ret = interruptService->IsCanMixInterrupt(incomingInterrupt, activeInterrupt);
    EXPECT_TRUE(ret);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_108
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_108, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    int32_t systemAbilityId = 0;
    audioInterruptService->policyServer_ = new AudioPolicyServer(systemAbilityId);
    EXPECT_NE(audioInterruptService->policyServer_, nullptr);
    auto coreService = std::make_shared<AudioCoreService>();
    audioInterruptService->policyServer_->eventEntry_ = CreateEventEntry(coreService);
    audioInterruptService->policyServer_->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();
    AudioScene audioScene = AUDIO_SCENE_DEFAULT;
    AudioInterruptChangeType changeType = ACTIVATE_AUDIO_INTERRUPT;

    audioInterruptService->UpdateAudioSceneFromInterrupt(audioScene, changeType);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_109
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_109, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    int32_t systemAbilityId = 0;
    audioInterruptService->policyServer_ = new AudioPolicyServer(systemAbilityId);
    auto coreService = std::make_shared<AudioCoreService>();
    audioInterruptService->policyServer_->eventEntry_ = CreateEventEntry(coreService);
    audioInterruptService->policyServer_->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    audioInterruptService->policyServer_->SetAudioScene(AUDIO_SCENE_DEFAULT);
    EXPECT_NE(audioInterruptService->policyServer_, nullptr);

    AudioScene audioScene = AUDIO_SCENE_PHONE_CALL;
    AudioInterruptChangeType changeType = DEACTIVATE_AUDIO_INTERRUPT;

    audioInterruptService->UpdateAudioSceneFromInterrupt(audioScene, changeType);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_110
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_110, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    int32_t systemAbilityId = 0;
    audioInterruptService->policyServer_ = new AudioPolicyServer(systemAbilityId);
    auto coreService = std::make_shared<AudioCoreService>();
    audioInterruptService->policyServer_->eventEntry_ = CreateEventEntry(coreService);
    audioInterruptService->policyServer_->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    audioInterruptService->policyServer_->SetAudioScene(AUDIO_SCENE_PHONE_CALL);
    EXPECT_NE(audioInterruptService->policyServer_, nullptr);

    AudioScene audioScene = AUDIO_SCENE_DEFAULT;
    AudioInterruptChangeType changeType = DEACTIVATE_AUDIO_INTERRUPT;

    audioInterruptService->UpdateAudioSceneFromInterrupt(audioScene, changeType);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_111
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_111, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    int32_t systemAbilityId = 0;
    audioInterruptService->policyServer_ = new AudioPolicyServer(systemAbilityId);
    auto coreService = std::make_shared<AudioCoreService>();
    audioInterruptService->policyServer_->eventEntry_ = CreateEventEntry(coreService);
    audioInterruptService->policyServer_->eventEntry_->coreService_ = std::make_shared<AudioCoreService>();

    EXPECT_NE(audioInterruptService->policyServer_, nullptr);

    AudioScene audioScene = AUDIO_SCENE_DEFAULT;
    AudioInterruptChangeType changeType = static_cast<AudioInterruptChangeType>(3);

    audioInterruptService->UpdateAudioSceneFromInterrupt(audioScene, changeType);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_112
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_112, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    AudioInterrupt incoming;
    AudioInterrupt inprocessing;
    AudioFocusEntry focusEntry;
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
    bool bConcurrency = true;

    auto ret = audioInterruptService->EvaluateWhetherContinue(incoming, inprocessing, focusEntry, bConcurrency);
    EXPECT_EQ(ret, true);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_113
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_113, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    AudioInterrupt incoming;
    AudioInterrupt inprocessing;
    AudioFocusEntry focusEntry;
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
    bool bConcurrency = false;

    auto ret = audioInterruptService->EvaluateWhetherContinue(incoming, inprocessing, focusEntry, bConcurrency);
    EXPECT_EQ(ret, false);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_114
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_114, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    AudioInterrupt incoming;
    AudioInterrupt inprocessing;
    AudioFocusEntry focusEntry;
    focusEntry.hintType = INTERRUPT_HINT_NONE;
    bool bConcurrency = false;

    auto ret = audioInterruptService->EvaluateWhetherContinue(incoming, inprocessing, focusEntry, bConcurrency);
    EXPECT_EQ(ret, false);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_115
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_115, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    InterruptEventInternal interruptEvent;
    uint32_t streamId = 0;
    AudioInterrupt audioInterrupt = {};
    audioInterruptService->dfxCollector_ = std::make_unique<AudioInterruptDfxCollector>();
    EXPECT_NE(audioInterruptService->dfxCollector_, nullptr);

    audioInterruptService->handler_ = std::make_shared<AudioPolicyServerHandler>();
    EXPECT_NE(audioInterruptService->handler_, nullptr);

    audioInterruptService->SendInterruptEventCallback(interruptEvent, streamId, audioInterrupt);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_116
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_116, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    InterruptEventInternal interruptEvent;
    uint32_t streamId = 0;
    AudioInterrupt audioInterrupt = {};
    audioInterruptService->dfxCollector_ = std::make_unique<AudioInterruptDfxCollector>();
    EXPECT_NE(audioInterruptService->dfxCollector_, nullptr);

    audioInterruptService->handler_ = nullptr;

    audioInterruptService->SendInterruptEventCallback(interruptEvent, streamId, audioInterrupt);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_117
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_117, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    std::list<std::pair<AudioInterrupt, AudioFocuState>> myList;
    myList.emplace_back(AudioInterrupt(), AudioFocuState::PAUSEDBYREMOTE);
    auto iterActive = myList.begin();

    AudioFocuState oldState = PAUSEDBYREMOTE;

    std::list<std::pair<AudioInterrupt, AudioFocuState>> myList2;
    myList.emplace_back(AudioInterrupt(), AudioFocuState::PAUSEDBYREMOTE);
    auto iterNew = myList.begin();

    auto ret = audioInterruptService->IsHandleIter(iterActive, oldState, iterNew);
    EXPECT_EQ(ret, true);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_118
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_118, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    EXPECT_NE(audioInterruptService, nullptr);

    std::list<std::pair<AudioInterrupt, AudioFocuState>> myList;
    myList.emplace_back(AudioInterrupt(), AudioFocuState::PAUSEDBYREMOTE);
    auto iterActive = myList.begin();

    AudioFocuState oldState = ACTIVE;

    std::list<std::pair<AudioInterrupt, AudioFocuState>> myList2;
    myList.emplace_back(AudioInterrupt(), AudioFocuState::PAUSEDBYREMOTE);
    auto iterNew = myList.begin();

    auto ret = audioInterruptService->IsHandleIter(iterActive, oldState, iterNew);
    EXPECT_EQ(ret, false);
}

/**
 * @tc.name  : Test AudioInterruptService
 * @tc.number: AudioInterruptService_119
 * @tc.desc  : Test AudioInterruptService
 */
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_119, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    ASSERT_NE(interruptServiceTest, nullptr);

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());

    AudioInterrupt a1, a2, a3;
    a1.streamUsage = StreamUsage::STREAM_USAGE_VOICE_MODEM_COMMUNICATION;
    a2.streamUsage = StreamUsage::STREAM_USAGE_VOICE_RINGTONE;
    a3.streamUsage = StreamUsage::STREAM_USAGE_UNKNOWN;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({a1, AudioFocuState::ACTIVE});
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({a2, AudioFocuState::ACTIVE});
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({a3, AudioFocuState::ACTIVE});

    int32_t ret2 = interruptServiceTest->ActivatePreemptMode();
    EXPECT_EQ(ret2, SUCCESS);

    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 2);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_120
* @tc.desc  : Test GetAudioInterruptBundleName_01
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_120, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);

    AudioInterrupt audioInterrupt = {};
    audioInterrupt.uid = 1013;
    audioInterrupt.bundleName.clear();
    AudioInterruptUtils::GetAudioInterruptBundleName(audioInterrupt);
    EXPECT_TRUE(audioInterrupt.bundleName.empty());
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_121
* @tc.desc  : Test GetAudioInterruptBundleName_02
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_121, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);

    AudioInterrupt audioInterrupt = {};
    std::string str = "xyz";
    audioInterrupt.bundleName = str;
    AudioInterruptUtils::GetAudioInterruptBundleName(audioInterrupt);
    EXPECT_TRUE(audioInterrupt.bundleName.compare(str)==0);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_129
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_129, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());

    int32_t activePid = 101;
    uint32_t sessionId = 1001;
    AudioInterrupt activeInterrupt;
    activeInterrupt.pid = activePid;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    activeInterrupt.streamId = sessionId;
 
    auto &audioInjectorPolicy = AudioInjectorPolicy::GetInstance();
    audioInjectorPolicy.AddInjectorStreamId(sessionId);
    audioInjectorPolicy.DeleteInjectorStreamId(sessionId);
    audioInjectorPolicy.AddInjectorStreamId(sessionId);
    auto ret = audioInterruptService->ActivateAudioInterrupt(0, activeInterrupt, false);
    EXPECT_EQ(SUCCESS, ret.retCode);

    ret = audioInterruptService->DeactivateAudioInterrupt(0, activeInterrupt);
    EXPECT_EQ(SUCCESS, ret.retCode);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_130
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_130, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());

    int32_t activePid = 101;
    uint32_t sessionId = 1001;
    AudioInterrupt activeInterrupt;
    activeInterrupt.pid = activePid;
    activeInterrupt.audioFocusType.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;
    activeInterrupt.streamId = sessionId;

    uint32_t streamSessionId = 1002;
    AudioInterrupt streamActiveInterrupt;
    streamActiveInterrupt.pid = activePid;
    streamActiveInterrupt.audioFocusType.streamType = STREAM_VOICE_COMMUNICATION;
    streamActiveInterrupt.streamId = streamSessionId;

    auto &audioInjectorPolicy = AudioInjectorPolicy::GetInstance();
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    audioInjectorPolicy.rendererStreamMap_[1003] = streamDesc;
 
    auto ret = audioInterruptService->ActivateAudioInterrupt(0, activeInterrupt, false);
    EXPECT_EQ(SUCCESS, ret.retCode);

    ret = audioInterruptService->ActivateAudioInterrupt(0, streamActiveInterrupt, false);
    EXPECT_EQ(SUCCESS, ret.retCode);

    ret = audioInterruptService->DeactivateAudioInterrupt(0, activeInterrupt);
    EXPECT_EQ(SUCCESS, ret.retCode);

    ret = audioInterruptService->DeactivateAudioInterrupt(0, streamActiveInterrupt);
    EXPECT_EQ(SUCCESS, ret.retCode);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_131
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_131, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());

    int32_t activePid = 101;
    uint32_t sessionId = 1001;
    AudioInterrupt activeInterrupt;
    activeInterrupt.pid = activePid;
    activeInterrupt.audioFocusType.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;
    activeInterrupt.streamId = sessionId;

    uint32_t streamSessionId = 1002;
    AudioInterrupt streamActiveInterrupt;
    streamActiveInterrupt.pid = activePid;
    streamActiveInterrupt.audioFocusType.streamType = STREAM_VOICE_COMMUNICATION;
    streamActiveInterrupt.streamId = streamSessionId;
 
    auto ret = audioInterruptService->ActivateAudioInterrupt(0, activeInterrupt, false);
    EXPECT_EQ(SUCCESS, ret.retCode);

    ret = audioInterruptService->ActivateAudioInterrupt(0, streamActiveInterrupt, false);
    EXPECT_EQ(SUCCESS, ret.retCode);

    ret = audioInterruptService->DeactivateAudioInterrupt(0, activeInterrupt);
    EXPECT_EQ(SUCCESS, ret.retCode);

    ret = audioInterruptService->DeactivateAudioInterrupt(0, streamActiveInterrupt);
    EXPECT_EQ(SUCCESS, ret.retCode);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_132
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_132, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());

    int32_t activePid = 101;
    uint32_t sessionId = 1001;
    AudioInterrupt activeInterrupt;
    activeInterrupt.pid = activePid;
    activeInterrupt.audioFocusType.streamType == STREAM_MUSIC;
    activeInterrupt.streamId = sessionId;
 
    auto ret = audioInterruptService->ActivateAudioInterrupt(0, activeInterrupt, false);
    EXPECT_EQ(SUCCESS, ret.retCode);

    audioInterruptService->handler_ = nullptr;
    ret = audioInterruptService->DeactivateAudioInterrupt(0, activeInterrupt);
    EXPECT_EQ(SUCCESS, ret.retCode);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_133
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_133, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());

    int32_t activePid = 101;
    uint32_t sessionId = 1001;
    AudioInterrupt activeInterrupt;
    activeInterrupt.pid = activePid;
    activeInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    activeInterrupt.streamId = sessionId;

    uint32_t streamSessionId = 1002;
    AudioInterrupt streamActiveInterrupt;
    streamActiveInterrupt.pid = activePid;
    streamActiveInterrupt.audioFocusType.streamType = STREAM_VOICE_COMMUNICATION;
    streamActiveInterrupt.streamId = streamSessionId;
 
    auto ret = audioInterruptService->ActivateAudioInterrupt(0, activeInterrupt, false);
    EXPECT_EQ(SUCCESS, ret.retCode);

    ret = audioInterruptService->ActivateAudioInterrupt(0, streamActiveInterrupt, false);
    EXPECT_EQ(SUCCESS, ret.retCode);

    ret = audioInterruptService->DeactivateAudioInterrupt(0, activeInterrupt);
    EXPECT_EQ(SUCCESS, ret.retCode);

    ret = audioInterruptService->DeactivateAudioInterrupt(0, streamActiveInterrupt);
    EXPECT_EQ(SUCCESS, ret.retCode);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: AudioInterruptService_134
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_134, TestSize.Level1)
{
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());

    int32_t activePid = 101;
    uint32_t sessionId = 1001;
    AudioInterrupt activeInterrupt;
    activeInterrupt.pid = activePid;
    activeInterrupt.audioFocusType.sourceType == SOURCE_TYPE_MIC;
    activeInterrupt.streamId = sessionId;

    auto ret = audioInterruptService->ActivateAudioInterrupt(0, activeInterrupt, false);
    EXPECT_EQ(SUCCESS, ret.retCode);

    ret = audioInterruptService->DeactivateAudioInterrupt(0, activeInterrupt);
    EXPECT_EQ(SUCCESS, ret.retCode);
}

/**
* @tc.name  : Test AudioInterruptService
* @tc.number: UpdateWindowFocusStrategy01
* @tc.desc  : Test AudioInterruptService
*/
HWTEST_F(AudioInterruptUnitTest, UpdateWindowFocusStrategy01, TestSize.Level1)
{
    auto audioInterruptStrategy = std::make_shared<AudioInterruptStrategy>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptStrategy->Init(GetPolicyServerTest());
    audioInterruptStrategy->SetCallbackHandler(GetServerHandlerTest());

    int32_t currentPid = 101;
    int32_t incomingPid = 101;
    AudioStreamType incomingStreamType = STREAM_MUSIC;
    AudioStreamType existStreamType = STREAM_MUSIC;
    AudioFocusEntry focusEntry;
    focusEntry.hintType = INTERRUPT_HINT_EXIT_STANDALONE;
    audioInterruptStrategy->UpdateWindowFocusStrategy(currentPid, incomingPid,
        existStreamType, incomingStreamType, focusEntry);
    EXPECT_NE(INTERRUPT_HINT_NONE, focusEntry.hintType);
}

/**
* @tc.name  : Test AudioInterruptStrategy
* @tc.number: UpdateWindowFocusStrategy02
* @tc.desc  : Test AudioInterruptStrategy
*/
HWTEST_F(AudioInterruptUnitTest, UpdateWindowFocusStrategy02, TestSize.Level1)
{
    auto audioInterruptStrategy = std::make_shared<AudioInterruptStrategy>();
    ASSERT_NE(audioInterruptStrategy, nullptr);
    
    int32_t currentPid = 101;
    int32_t incomingPid = 102;
    AudioStreamType incomingStreamType = STREAM_MUSIC;
    AudioStreamType existStreamType = STREAM_ALARM;
    AudioFocusEntry focusEntry;
    focusEntry.hintType = INTERRUPT_HINT_EXIT_STANDALONE;
    audioInterruptStrategy->UpdateWindowFocusStrategy(currentPid, incomingPid,
        existStreamType, incomingStreamType, focusEntry);
    EXPECT_NE(INTERRUPT_HINT_NONE, focusEntry.hintType);

    incomingStreamType = STREAM_MOVIE;
    existStreamType = STREAM_ALARM;
    audioInterruptStrategy->UpdateWindowFocusStrategy(currentPid, incomingPid,
        existStreamType, incomingStreamType, focusEntry);
    EXPECT_NE(INTERRUPT_HINT_NONE, focusEntry.hintType);

    incomingStreamType = STREAM_SPEECH;
    existStreamType = STREAM_ALARM;
    audioInterruptStrategy->UpdateWindowFocusStrategy(currentPid, incomingPid,
        existStreamType, incomingStreamType, focusEntry);
    EXPECT_NE(INTERRUPT_HINT_NONE, focusEntry.hintType);

    incomingStreamType = STREAM_ALARM;
    existStreamType = STREAM_MUSIC;
    audioInterruptStrategy->UpdateWindowFocusStrategy(currentPid, incomingPid,
        existStreamType, incomingStreamType, focusEntry);
    EXPECT_NE(INTERRUPT_HINT_NONE, focusEntry.hintType);

    incomingStreamType = STREAM_ALARM;
    existStreamType = STREAM_MOVIE;
    audioInterruptStrategy->UpdateWindowFocusStrategy(currentPid, incomingPid,
        existStreamType, incomingStreamType, focusEntry);
    EXPECT_NE(INTERRUPT_HINT_NONE, focusEntry.hintType);

    incomingStreamType = STREAM_ALARM;
    existStreamType = STREAM_SPEECH;
    audioInterruptStrategy->UpdateWindowFocusStrategy(currentPid, incomingPid,
        existStreamType, incomingStreamType, focusEntry);
    EXPECT_NE(INTERRUPT_HINT_NONE, focusEntry.hintType);
}

/**
* @tc.name  : Test AudioInterruptStrategy
* @tc.number: UpdateWindowFocusStrategy03
* @tc.desc  : Test AudioInterruptStrategy
*/
HWTEST_F(AudioInterruptUnitTest, UpdateWindowFocusStrategy03, TestSize.Level1)
{
    auto audioInterruptStrategy = std::make_shared<AudioInterruptStrategy>();
    ASSERT_NE(audioInterruptStrategy, nullptr);

    int32_t currentPid = 101;
    int32_t incomingPid = 102;
    AudioStreamType incomingStreamType = STREAM_MUSIC;
    AudioStreamType existStreamType = STREAM_MUSIC;
    AudioFocusEntry focusEntry;
    focusEntry.hintType = INTERRUPT_HINT_EXIT_STANDALONE;
    audioInterruptStrategy->UpdateWindowFocusStrategy(currentPid, incomingPid,
        existStreamType, incomingStreamType, focusEntry);
    EXPECT_NE(INTERRUPT_HINT_NONE, focusEntry.hintType);
}

/**
* @tc.name  : Test RegisterDefaultVolumeTypeListener
* @tc.number: RegisterDefaultVolumeTypeListenerTest
* @tc.desc  : Test RegisterDefaultVolumeTypeListener
*/
HWTEST_F(AudioInterruptUnitTest, RegisterDefaultVolumeTypeListenerTest, TestSize.Level1)
{
    AudioSettingProvider &settingProvider = AudioSettingProvider::GetInstance(AUDIO_POLICY_SERVICE_ID);
    bool isDataShareReady = settingProvider.isDataShareReady_.load();
    settingProvider.SetDataShareReady(true);
    ASSERT_TRUE(settingProvider.isDataShareReady_.load());
    auto interruptServiceTest = GetTnterruptServiceTest();
    ASSERT_TRUE(interruptServiceTest != nullptr);
    // The result can be verified only after the datashare mock framework is completed.
    interruptServiceTest->RegisterDefaultVolumeTypeListener();
    settingProvider.SetDataShareReady(isDataShareReady);
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_001
 * @tc.desc  : Test AudioSessionFocusMode
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_001, TestSize.Level1)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());

    AudioInterrupt movieInterrupt;
    movieInterrupt.pid = CALLER_PID;
    movieInterrupt.streamId = 123; // fake stream id.
    movieInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    movieInterrupt.audioFocusType.isPlay = true;
    movieInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;
    auto ret = audioInterruptService->ActivateAudioInterrupt(DEFAULT_ZONE_ID, movieInterrupt, false);
    EXPECT_EQ(SUCCESS, ret.retCode);

    int32_t ret1 = audioInterruptService->SetAudioSessionScene(CALLER_PID, AudioSessionScene::MEDIA);
    EXPECT_EQ(SUCCESS, ret1);
    AudioSessionStrategy audioSessionStrategy;
    audioSessionStrategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    ret = audioInterruptService->ActivateAudioSession(DEFAULT_ZONE_ID, CALLER_PID, audioSessionStrategy);
    EXPECT_EQ(SUCCESS, ret.retCode);

    movieInterrupt.streamId = 456; // fake stream id.
    ret = audioInterruptService->ActivateAudioInterrupt(DEFAULT_ZONE_ID, movieInterrupt, false);
    EXPECT_EQ(SUCCESS, ret.retCode);

    ret1 = audioInterruptService->DeactivateAudioSession(DEFAULT_ZONE_ID, CALLER_PID);
    EXPECT_EQ(SUCCESS, ret1);
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_002
 * @tc.desc  : Test ActivateAudioSession interrupt other focus
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_002, TestSize.Level1)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());

    AudioInterrupt movieInterrupt;
    movieInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    movieInterrupt.audioFocusType.isPlay = true;
    movieInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->audioFocusInfoList.emplace_back(movieInterrupt, AudioFocuState{ACTIVE});
    audioInterruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;

    int32_t ret = audioInterruptService->sessionService_.SetAudioSessionScene(CALLER_PID, AudioSessionScene::MEDIA);
    EXPECT_EQ(SUCCESS, ret);
    AudioSessionStrategy audioSessionStrategy;
    audioSessionStrategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    auto ret1 = audioInterruptService->ActivateAudioSession(DEFAULT_ZONE_ID, CALLER_PID, audioSessionStrategy);
    EXPECT_EQ(SUCCESS, ret1.retCode);

    auto &newAudioInterruptZone = audioInterruptService->zonesMap_[DEFAULT_ZONE_ID];
    EXPECT_EQ(1, newAudioInterruptZone->audioFocusInfoList.size());

    ret = audioInterruptService->DeactivateAudioSession(DEFAULT_ZONE_ID, CALLER_PID);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_003
 * @tc.desc  : Test AudioSessionAbnormalCase
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_003, TestSize.Level1)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());

    AudioInterrupt movieInterrupt;
    movieInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    movieInterrupt.audioFocusType.isPlay = true;
    movieInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;

    audioInterruptService->TryHandleStreamCallbackInSession(DEFAULT_ZONE_ID, movieInterrupt);

    InterruptEventInternal interruptEventInternal;
    audioInterruptService->DispatchInterruptEventForAudioSession(interruptEventInternal, movieInterrupt);

    audioInterruptService->SendAudioSessionInterruptEventCallback(interruptEventInternal, movieInterrupt);

    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    audioInterruptService->SendAudioSessionInterruptEventCallback(interruptEventInternal, movieInterrupt);

    int32_t zoneId = -1;
    bool result = audioInterruptService->ShouldBypassAudioSessionFocus(zoneId, movieInterrupt);
    EXPECT_FALSE(result);
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_004
 * @tc.desc  : Test ShouldBypassAudioSessionFocus
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_004, TestSize.Level1)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());

    int32_t ret = audioInterruptService->SetAudioSessionScene(CALLER_PID, AudioSessionScene::MEDIA);
    EXPECT_EQ(SUCCESS, ret);

    AudioInterrupt movieInterrupt;
    movieInterrupt.pid = CALLER_PID;
    movieInterrupt.streamId = SESSION_ID_TEST;
    movieInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    movieInterrupt.audioFocusType.isPlay = true;
    movieInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;

    int32_t zoneId = 0;
    bool result = audioInterruptService->ShouldBypassAudioSessionFocus(zoneId, movieInterrupt);
    EXPECT_FALSE(result);

    movieInterrupt.isAudioSessionInterrupt = true;
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->audioFocusInfoList.emplace_back(movieInterrupt, AudioFocuState{ACTIVE});
    audioInterruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;

    result = audioInterruptService->ShouldBypassAudioSessionFocus(zoneId, movieInterrupt);
    EXPECT_FALSE(result);

    movieInterrupt.isAudioSessionInterrupt = false;
    result = audioInterruptService->ShouldBypassAudioSessionFocus(zoneId, movieInterrupt);
    EXPECT_FALSE(result);

    AudioSessionStrategy audioSessionStrategy;
    audioSessionStrategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    auto ret1 = audioInterruptService->ActivateAudioSession(DEFAULT_ZONE_ID, CALLER_PID, audioSessionStrategy);
    EXPECT_EQ(SUCCESS, ret1.retCode);

    movieInterrupt.isAudioSessionInterrupt = false;
    result = audioInterruptService->ShouldBypassAudioSessionFocus(zoneId, movieInterrupt);
    EXPECT_TRUE(result);
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_005
 * @tc.desc  : Test AudioSessionTimeOut
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_005, TestSize.Level1)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());

    int32_t ret = audioInterruptService->SetAudioSessionScene(CALLER_PID, AudioSessionScene::MEDIA);
    EXPECT_EQ(SUCCESS, ret);

    AudioSessionStrategy audioSessionStrategy;
    audioSessionStrategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    auto ret1 = audioInterruptService->ActivateAudioSession(DEFAULT_ZONE_ID, CALLER_PID, audioSessionStrategy);
    EXPECT_EQ(SUCCESS, ret1.retCode);

    bool result = audioInterruptService->IsAudioSessionActivated(CALLER_PID);
    EXPECT_TRUE(result);

    ret = audioInterruptService->sessionService_.DeactivateAudioSession(CALLER_PID);
    EXPECT_EQ(SUCCESS, ret);

    audioInterruptService->HandleSessionTimeOutEvent(CALLER_PID);
    result = audioInterruptService->IsAudioSessionActivated(CALLER_PID);
    EXPECT_FALSE(result);
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_006
 * @tc.desc  : Test AudioSessionCallbackEvent
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_006, TestSize.Level1)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    AudioInterrupt movieInterrupt;
    movieInterrupt.pid = CALLER_PID;
    movieInterrupt.streamId = SESSION_ID_TEST;
    movieInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    movieInterrupt.audioFocusType.isPlay = true;
    movieInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;

    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);

    InterruptEventInternal duckInterruptEvent {INTERRUPT_TYPE_BEGIN, INTERRUPT_FORCE, INTERRUPT_HINT_DUCK, 1.0f};
    InterruptEventInternal stopInterruptEvent {INTERRUPT_TYPE_BEGIN, INTERRUPT_FORCE, INTERRUPT_HINT_STOP, 1.0f};
    audioInterruptService->SendAudioSessionInterruptEventCallback(duckInterruptEvent, movieInterrupt);
    audioInterruptService->SendAudioSessionInterruptEventCallback(stopInterruptEvent, movieInterrupt);

    audioInterruptService->Init(GetPolicyServerTest());

    audioInterruptService->TryHandleStreamCallbackInSession(DEFAULT_ZONE_ID, movieInterrupt);
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());
    audioInterruptService->TryHandleStreamCallbackInSession(DEFAULT_ZONE_ID, movieInterrupt);
    audioInterruptService->SendAudioSessionInterruptEventCallback(duckInterruptEvent, movieInterrupt);
    audioInterruptService->SendAudioSessionInterruptEventCallback(stopInterruptEvent, movieInterrupt);

    int32_t ret = audioInterruptService->SetAudioSessionScene(CALLER_PID, AudioSessionScene::MEDIA);
    EXPECT_EQ(SUCCESS, ret);

    movieInterrupt.isAudioSessionInterrupt = true;
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->audioFocusInfoList.emplace_back(movieInterrupt, AudioFocuState{PAUSE});
    audioInterruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;
    audioInterruptService->TryHandleStreamCallbackInSession(DEFAULT_ZONE_ID, movieInterrupt);
    audioInterruptService->SendAudioSessionInterruptEventCallback(duckInterruptEvent, movieInterrupt);
    audioInterruptService->SendAudioSessionInterruptEventCallback(stopInterruptEvent, movieInterrupt);

    audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->audioFocusInfoList.emplace_back(movieInterrupt, AudioFocuState{PAUSE});
    audioInterruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;
    audioInterruptService->TryHandleStreamCallbackInSession(DEFAULT_ZONE_ID, movieInterrupt);

    AudioSessionStrategy audioSessionStrategy;
    audioSessionStrategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    ret = audioInterruptService->sessionService_.ActivateAudioSession(CALLER_PID, audioSessionStrategy);
    EXPECT_EQ(SUCCESS, ret);
    ret = audioInterruptService->sessionService_.DeactivateAudioSession(CALLER_PID);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_007
 * @tc.desc  : Test ProcessFocusEntryForAudioSession
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_007, TestSize.Level1)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());

    int32_t ret = audioInterruptService->SetAudioSessionScene(CALLER_PID, AudioSessionScene::MEDIA);
    EXPECT_EQ(SUCCESS, ret);
    bool updateScene = false;
    ret = audioInterruptService->ProcessFocusEntryForAudioSession(DEFAULT_ZONE_ID, CALLER_PID, updateScene);
    EXPECT_EQ(SUCCESS, ret);

    AudioInterrupt movieInterrupt;
    movieInterrupt.pid = CALLER_PID;
    movieInterrupt.streamId = SESSION_ID_TEST;
    movieInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    movieInterrupt.audioFocusType.isPlay = true;
    movieInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->audioFocusInfoList.emplace_back(movieInterrupt, AudioFocuState{ACTIVE});
    audioInterruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;

    ret = audioInterruptService->ProcessFocusEntryForAudioSession(DEFAULT_ZONE_ID, CALLER_PID, updateScene);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_008
 * @tc.desc  : Test GetHighestPriorityAudioScene
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_008, TestSize.Level1)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);

    AudioInterrupt fakeAudioInterrupt;
    fakeAudioInterrupt.pid = CALLER_PID;
    fakeAudioInterrupt.streamId = SESSION_ID_TEST;
    fakeAudioInterrupt.audioFocusType.streamType = STREAM_VOICE_COMMUNICATION;
    fakeAudioInterrupt.audioFocusType.isPlay = true;
    fakeAudioInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;
    fakeAudioInterrupt.isAudioSessionInterrupt = true;
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->audioFocusInfoList.emplace_back(fakeAudioInterrupt, AudioFocuState{ACTIVE});
    audioInterruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;

    AudioScene audioScene = audioInterruptService->GetHighestPriorityAudioScene(DEFAULT_ZONE_ID);
    EXPECT_EQ(AUDIO_SCENE_PHONE_CHAT, audioScene);

    audioScene = audioInterruptService->RefreshAudioSceneFromAudioInterrupt(fakeAudioInterrupt, audioScene);
    EXPECT_EQ(AUDIO_SCENE_PHONE_CHAT, audioScene);

    audioScene = audioInterruptService->GetHighestPriorityAudioSceneFromAudioSession(fakeAudioInterrupt, audioScene);
    EXPECT_EQ(AUDIO_SCENE_PHONE_CHAT, audioScene);

    AudioSessionStrategy audioSessionStrategy;
    audioSessionStrategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    int32_t ret = audioInterruptService->sessionService_.ActivateAudioSession(CALLER_PID, audioSessionStrategy);
    EXPECT_EQ(SUCCESS, ret);
    ASSERT_NE(nullptr, audioInterruptService->sessionService_.sessionMap_[CALLER_PID]);
    AudioInterrupt audioInterrupt = {};
    audioInterrupt.pid = CALLER_PID;
    audioInterrupt.streamId = SESSION_ID_TEST + 1;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    audioInterrupt.audioFocusType.isPlay = true;
    audioInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;
    audioInterruptService->sessionService_.sessionMap_[CALLER_PID]->AddStreamInfo({audioInterrupt, ACTIVE});

    audioScene = audioInterruptService->GetHighestPriorityAudioSceneFromAudioSession(fakeAudioInterrupt, audioScene);
    EXPECT_EQ(AUDIO_SCENE_PHONE_CHAT, audioScene);

    audioInterrupt.streamId++;
    audioInterrupt.audioFocusType.streamType = STREAM_RING;
    audioInterruptService->sessionService_.sessionMap_[CALLER_PID]->AddStreamInfo({audioInterrupt, ACTIVE});
    audioScene = AUDIO_SCENE_DEFAULT;
    audioScene = audioInterruptService->GetHighestPriorityAudioSceneFromAudioSession(fakeAudioInterrupt, audioScene);
    EXPECT_EQ(AUDIO_SCENE_RINGING, audioScene);

    ret = audioInterruptService->sessionService_.DeactivateAudioSession(CALLER_PID);
    EXPECT_EQ(SUCCESS, ret);
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_009
 * @tc.desc  : Test DeactivatAudioSession v2
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_009, TestSize.Level2)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    audioInterruptService->Init(GetPolicyServerTest());
    audioInterruptService->SetCallbackHandler(GetServerHandlerTest());

    AudioInterrupt fakeAudioInterrupt;
    fakeAudioInterrupt.pid = CALLER_PID + 1;
    fakeAudioInterrupt.streamId = SESSION_ID_TEST;
    fakeAudioInterrupt.audioFocusType.streamType = STREAM_VOICE_COMMUNICATION;
    fakeAudioInterrupt.audioFocusType.isPlay = true;
    fakeAudioInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;
    fakeAudioInterrupt.isAudioSessionInterrupt = true;
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->audioFocusInfoList.emplace_back(fakeAudioInterrupt, AudioFocuState{ACTIVE});
    audioInterruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;

    int32_t ret = audioInterruptService->sessionService_.SetAudioSessionScene(CALLER_PID, AudioSessionScene::MEDIA);
    EXPECT_EQ(SUCCESS, ret);
    AudioSessionStrategy audioSessionStrategy;
    audioSessionStrategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    auto ret1 = audioInterruptService->ActivateAudioSession(DEFAULT_ZONE_ID, CALLER_PID, audioSessionStrategy);
    EXPECT_EQ(SUCCESS, ret1.retCode);

    ret1 = audioInterruptService->DeactivateAudioInterrupt(DEFAULT_ZONE_ID, fakeAudioInterrupt);
    EXPECT_EQ(SUCCESS, ret1.retCode);

    auto &newAudioInterruptZone = audioInterruptService->zonesMap_[DEFAULT_ZONE_ID];
    EXPECT_EQ(1, newAudioInterruptZone->audioFocusInfoList.size());

    audioInterruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;

    ret = audioInterruptService->DeactivateAudioSession(DEFAULT_ZONE_ID, CALLER_PID);
    EXPECT_EQ(SUCCESS, ret);

    AudioSessionStrategy strategy;
    strategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    audioInterruptService->sessionService_.sessionMap_[CALLER_PID] =
        std::make_shared<AudioSession>(CALLER_PID, strategy, audioSessionStateMonitor_);

    ASSERT_NE(nullptr, audioInterruptService->sessionService_.sessionMap_[CALLER_PID]);
    AudioInterrupt audioInterrupt = {};
    audioInterrupt.pid = CALLER_PID;
    audioInterrupt.streamId = SESSION_ID_TEST + 1;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    audioInterrupt.audioFocusType.isPlay = true;
    audioInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;
    audioInterruptService->sessionService_.sessionMap_[CALLER_PID]->AddStreamInfo({audioInterrupt, ACTIVE});

    ret = audioInterruptService->DeactivateAudioSession(DEFAULT_ZONE_ID, CALLER_PID);
    EXPECT_EQ(SUCCESS, ret);
    std::this_thread::sleep_for(std::chrono::seconds(2));
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_010
 * @tc.desc  : Test DelayToDeactivateStreamsInAudioSession
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_010, TestSize.Level2)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    const std::vector<AudioInterrupt> streamsInSession;
    audioInterruptService->DelayToDeactivateStreamsInAudioSession(DEFAULT_ZONE_ID, CALLER_PID, streamsInSession);

    auto audioInterruptServiceWithSession = std::make_shared<AudioInterruptService>();
    audioInterruptServiceWithSession->SetCallbackHandler(GetServerHandlerTest());
    AudioSessionStrategy strategy;
    strategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    audioInterruptServiceWithSession->sessionService_.sessionMap_[CALLER_PID] =
        std::make_shared<AudioSession>(CALLER_PID, strategy, audioSessionStateMonitor_);
    AudioInterrupt audioInterrupt;
    audioInterrupt.pid = CALLER_PID;
    audioInterrupt.streamId = SESSION_ID_TEST + 1;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    audioInterrupt.audioFocusType.isPlay = true;
    audioInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;
    audioInterruptServiceWithSession->sessionService_.sessionMap_[CALLER_PID]->AddStreamInfo({audioInterrupt, ACTIVE});

    audioInterruptServiceWithSession->sessionService_.sessionMap_[CALLER_PID]->state_ =
        AudioSessionState::SESSION_ACTIVE;
    const auto &streamsPair1 = audioInterruptServiceWithSession->sessionService_.GetStreams(CALLER_PID);
    std::vector<AudioInterrupt> streams1;
    for (const auto &[stream, state] : streamsPair1) {
        streams1.push_back(stream);
    }
    audioInterruptServiceWithSession->DelayToDeactivateStreamsInAudioSession(
        DEFAULT_ZONE_ID, CALLER_PID, streams1);

    auto audioInterruptServiceWithoutHandler = std::make_shared<AudioInterruptService>();
    audioInterruptServiceWithoutHandler->SetCallbackHandler(nullptr);
    audioInterruptServiceWithoutHandler->sessionService_.sessionMap_[CALLER_PID] =
        std::make_shared<AudioSession>(CALLER_PID, strategy, audioSessionStateMonitor_);
    audioInterruptServiceWithoutHandler->sessionService_.sessionMap_[CALLER_PID]->AddStreamInfo(
        {audioInterrupt, ACTIVE});

    bool callbackCalled = false;
    auto callback = [&callbackCalled]() {
        callbackCalled = true;
    };
    audioInterruptServiceWithoutHandler->sessionService_.sessionMap_[CALLER_PID]->state_
        = AudioSessionState::SESSION_NEW;
    const auto &streamsPair2 = audioInterruptServiceWithoutHandler->sessionService_.GetStreams(CALLER_PID);
    std::vector<AudioInterrupt> streams2;
    for (const auto &[stream, state] : streamsPair2) {
        streams2.push_back(stream);
    }
    audioInterruptServiceWithoutHandler->DelayToDeactivateStreamsInAudioSession(
        DEFAULT_ZONE_ID, CALLER_PID, streams2, callback);

    std::this_thread::sleep_for(std::chrono::seconds(2));
    EXPECT_TRUE(callbackCalled);
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_011
 * @tc.desc  : Test HasStreamForDeviceType
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_011, TestSize.Level1)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto &sessionService = OHOS::Singleton<AudioSessionService>::GetInstance();
    EXPECT_FALSE(sessionService.HasStreamForDeviceType(CALLER_PID, DEVICE_TYPE_REMOTE_CAST));

    AudioSessionStrategy audioSessionStrategy;
    audioSessionStrategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    int32_t ret = sessionService.ActivateAudioSession(CALLER_PID, audioSessionStrategy);
    EXPECT_EQ(SUCCESS, ret);
    ASSERT_NE(nullptr, sessionService.sessionMap_[CALLER_PID]);
    EXPECT_FALSE(sessionService.HasStreamForDeviceType(CALLER_PID, DEVICE_TYPE_REMOTE_CAST));
    AudioInterrupt audioInterrupt = {};
    audioInterrupt.pid = CALLER_PID;
    audioInterrupt.streamId = SESSION_ID_TEST + 1;
    audioInterrupt.streamUsage = STREAM_USAGE_MUSIC;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    audioInterrupt.audioFocusType.isPlay = true;
    audioInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;
    sessionService.sessionMap_[CALLER_PID]->AddStreamInfo({audioInterrupt, ACTIVE});

    AudioStreamCollector &audioStreamCollector = AudioStreamCollector::GetAudioStreamCollector();
    AudioDeviceDescriptor outputDeviceInfo(DEVICE_TYPE_REMOTE_CAST, OUTPUT_DEVICE, 0, 0, "RemoteDevice");
    shared_ptr<AudioRendererChangeInfo> rendererChangeInfo = make_shared<AudioRendererChangeInfo>();
    rendererChangeInfo->clientUID = CALLER_UID;
    rendererChangeInfo->createrUID = CALLER_UID + 1;
    rendererChangeInfo->sessionId = audioInterrupt.streamId;
    rendererChangeInfo->outputDeviceInfo = outputDeviceInfo;
    rendererChangeInfo->rendererInfo.streamUsage = STREAM_USAGE_MUSIC;
    audioStreamCollector.audioRendererChangeInfos_.push_back(rendererChangeInfo);
    EXPECT_TRUE(sessionService.HasStreamForDeviceType(CALLER_PID, DEVICE_TYPE_REMOTE_CAST));

    ret = sessionService.DeactivateAudioSession(CALLER_PID);
    EXPECT_EQ(SUCCESS, ret);
    audioStreamCollector.audioRendererChangeInfos_.clear();
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_012
 * @tc.desc  : Test GetStreamIdsForAudioSessionByStreamUsage
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_012, TestSize.Level1)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto audioInterruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(audioInterruptService, nullptr);
    AudioInterrupt fakeAudioInterrupt;
    fakeAudioInterrupt.pid = CALLER_PID;
    fakeAudioInterrupt.streamUsage = STREAM_USAGE_MUSIC;
    fakeAudioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    fakeAudioInterrupt.streamId = SESSION_ID_TEST + 1;
    fakeAudioInterrupt.audioFocusType.isPlay = true;
    fakeAudioInterrupt.callbackType = INTERRUPT_EVENT_CALLBACK_DEFAULT;
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->audioFocusInfoList.emplace_back(fakeAudioInterrupt, AudioFocuState{ACTIVE});
    audioInterruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;

    std::set<StreamUsage> streamUsageSet;
    auto streamIds = audioInterruptService->GetStreamIdsForAudioSessionByStreamUsage(DEFAULT_ZONE_ID, streamUsageSet);
    EXPECT_TRUE(streamIds.empty());

    fakeAudioInterrupt.isAudioSessionInterrupt = true;
    audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->audioFocusInfoList.emplace_back(fakeAudioInterrupt, AudioFocuState{ACTIVE});
    audioInterruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;

    streamUsageSet.insert(STREAM_USAGE_ALARM);
    streamIds = audioInterruptService->GetStreamIdsForAudioSessionByStreamUsage(DEFAULT_ZONE_ID, streamUsageSet);
    EXPECT_TRUE(streamIds.empty());

    streamUsageSet.insert(STREAM_USAGE_MUSIC);
    streamIds = audioInterruptService->GetStreamIdsForAudioSessionByStreamUsage(DEFAULT_ZONE_ID, streamUsageSet);
    EXPECT_EQ(1, streamIds.size());
    EXPECT_EQ(fakeAudioInterrupt.streamId, *streamIds.begin());

    int32_t systemAbilityId = 3009;
    bool runOnCreate = false;
    sptr<AudioPolicyServer> server = sptr<AudioPolicyServer>::MakeSptr(systemAbilityId, runOnCreate);
    ASSERT_NE(nullptr, server);
    streamIds = server->GetStreamIdsForAudioSessionByStreamUsage(DEFAULT_ZONE_ID, streamUsageSet);
    EXPECT_TRUE(streamIds.empty());

    const sptr<AudioPolicyServer> &policyServer = GetPolicyServerTest();
    ASSERT_NE(nullptr, policyServer);
    ASSERT_NE(nullptr, policyServer->interruptService_);
    policyServer->interruptService_->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;
    streamIds = policyServer->GetStreamIdsForAudioSessionByStreamUsage(DEFAULT_ZONE_ID, streamUsageSet);
    EXPECT_EQ(1, streamIds.size());
    EXPECT_EQ(fakeAudioInterrupt.streamId, *streamIds.begin());
}

/**
 * @tc.name  : Test AudioSessionFocusMode
 * @tc.number: AudioSessionFocusMode_013
 * @tc.desc  : Test GetStreamIdsForAudioSessionByDeviceType
 */
HWTEST_F(AudioInterruptUnitTest, AudioSessionFocusMode_013, TestSize.Level1)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto interruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(nullptr, interruptService);

    AudioInterrupt fakeAudioInterrupt;
    fakeAudioInterrupt.pid = CALLER_PID;
    fakeAudioInterrupt.streamUsage = STREAM_USAGE_MUSIC;
    fakeAudioInterrupt.streamId = SESSION_ID_TEST + 1;
    fakeAudioInterrupt.audioFocusType.isPlay = true;
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    audioInterruptZone->audioFocusInfoList.emplace_back(fakeAudioInterrupt, AudioFocuState{ACTIVE});
    interruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;

    auto streamIds =
        interruptService->GetStreamIdsForAudioSessionByDeviceType(DEFAULT_ZONE_ID, DEVICE_TYPE_REMOTE_CAST);
    EXPECT_TRUE(streamIds.empty());

    fakeAudioInterrupt.isAudioSessionInterrupt = true;
    audioInterruptZone->audioFocusInfoList.clear();
    audioInterruptZone->audioFocusInfoList.emplace_back(fakeAudioInterrupt, AudioFocuState{ACTIVE});
    interruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone;

    streamIds = interruptService->GetStreamIdsForAudioSessionByDeviceType(DEFAULT_ZONE_ID, DEVICE_TYPE_REMOTE_CAST);
    EXPECT_TRUE(streamIds.empty());

    AudioSessionStrategy audioSessionStrategy;
    audioSessionStrategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    interruptService->sessionService_.ActivateAudioSession(CALLER_PID, audioSessionStrategy);
    ASSERT_NE(nullptr, interruptService->sessionService_.sessionMap_[CALLER_PID]);
    AudioInterrupt audioInterrupt = {};
    audioInterrupt.pid = CALLER_PID;
    audioInterrupt.streamId = SESSION_ID_TEST + 1;
    audioInterrupt.streamUsage = STREAM_USAGE_MUSIC;
    audioInterrupt.audioFocusType.isPlay = true;
    interruptService->sessionService_.sessionMap_[CALLER_PID]->AddStreamInfo({audioInterrupt, ACTIVE});

    streamIds = interruptService->GetStreamIdsForAudioSessionByDeviceType(DEFAULT_ZONE_ID, DEVICE_TYPE_REMOTE_CAST);
    EXPECT_TRUE(streamIds.empty());

    AudioDeviceDescriptor outputDeviceInfo(DEVICE_TYPE_REMOTE_CAST, OUTPUT_DEVICE, 0, 0, "RemoteDevice");
    shared_ptr<AudioRendererChangeInfo> rendererChangeInfo = make_shared<AudioRendererChangeInfo>();
    rendererChangeInfo->clientUID = CALLER_UID;
    rendererChangeInfo->createrUID = CALLER_UID + 1;
    rendererChangeInfo->sessionId = SESSION_ID_TEST + 1;
    rendererChangeInfo->outputDeviceInfo = outputDeviceInfo;
    rendererChangeInfo->rendererInfo.streamUsage = STREAM_USAGE_MUSIC;
    AudioStreamCollector::GetAudioStreamCollector().audioRendererChangeInfos_.push_back(rendererChangeInfo);

    streamIds = interruptService->GetStreamIdsForAudioSessionByDeviceType(DEFAULT_ZONE_ID, DEVICE_TYPE_REMOTE_CAST);
    EXPECT_EQ(1, streamIds.size());
    EXPECT_EQ(fakeAudioInterrupt.streamId, *streamIds.begin());

    interruptService->sessionService_.DeactivateAudioSession(CALLER_PID);
    AudioStreamCollector::GetAudioStreamCollector().audioRendererChangeInfos_.clear();
}

/**
 * @tc.name  : Test GetHighestPriorityAudioSceneFromAllZones
 * @tc.number: GetHighestPriorityAudioSceneFromAllZones_001
 * @tc.desc  : Test GetHighestPriorityAudioSceneFromAllZones
 */
HWTEST_F(AudioInterruptUnitTest, GetHighestPriorityAudioSceneFromAllZones_001, TestSize.Level1)
{
    int32_t CALLER_PID = IPCSkeleton::GetCallingPid();
    auto interruptService = std::make_shared<AudioInterruptService>();
    ASSERT_NE(nullptr, interruptService);

    AudioInterrupt fakeAudioInterrupt;
    fakeAudioInterrupt.pid = CALLER_PID;
    fakeAudioInterrupt.streamUsage = STREAM_USAGE_MUSIC;
    fakeAudioInterrupt.streamId = SESSION_ID_TEST + 1;
    fakeAudioInterrupt.audioFocusType.isPlay = true;
    fakeAudioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    auto audioInterruptZone0 = std::make_shared<AudioInterruptZone>();
    audioInterruptZone0->audioFocusInfoList.emplace_back(fakeAudioInterrupt, AudioFocuState{ACTIVE});
    interruptService->zonesMap_[DEFAULT_ZONE_ID] = audioInterruptZone0;

    fakeAudioInterrupt.streamUsage = STREAM_USAGE_VOICE_COMMUNICATION;
    fakeAudioInterrupt.streamId = SESSION_ID_TEST + 2;
    fakeAudioInterrupt.audioFocusType.isPlay = true;
    fakeAudioInterrupt.audioFocusType.streamType = STREAM_VOICE_COMMUNICATION;
    auto audioInterruptZone1 = std::make_shared<AudioInterruptZone>();
    audioInterruptZone1->audioFocusInfoList.emplace_back(fakeAudioInterrupt, AudioFocuState{ACTIVE});
    interruptService->zonesMap_[1] = audioInterruptZone1;

    fakeAudioInterrupt.streamUsage = STREAM_USAGE_MUSIC;
    fakeAudioInterrupt.streamId = SESSION_ID_TEST + 3;
    fakeAudioInterrupt.audioFocusType.isPlay = true;
    fakeAudioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    auto audioInterruptZone2 = std::make_shared<AudioInterruptZone>();
    audioInterruptZone2->audioFocusInfoList.emplace_back(fakeAudioInterrupt, AudioFocuState{ACTIVE});
    interruptService->zonesMap_[2] = audioInterruptZone2;

    auto audioScene = interruptService->GetHighestPriorityAudioSceneFromAllZones();
    EXPECT_NE(audioScene, AUDIO_SCENE_DEFAULT);
}

/**
 * @tc.name  : Test AudioInterruptStrategy
 * @tc.number: UpdateMapFocusStrategy
 * @tc.desc  : Test UpdateMapFocusStrategy
 */
HWTEST_F(AudioInterruptUnitTest, UpdateMapFocusStrategy, TestSize.Level1)
{
    auto audioInterruptStrategy = std::make_shared<AudioInterruptStrategy>();
    ASSERT_NE(audioInterruptStrategy, nullptr);

    SourceType incomingSourceType;
    std::string bundleName = "";
    AudioFocusEntry focusEntry;

    incomingSourceType= SOURCE_TYPE_MIC;
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
    audioInterruptStrategy->UpdateMapFocusStrategy(bundleName, focusEntry, false, incomingSourceType);
    EXPECT_EQ(focusEntry.hintType, INTERRUPT_HINT_PAUSE);

    bundleName = "";
    incomingSourceType= SOURCE_TYPE_INVALID;
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
    audioInterruptStrategy->UpdateMapFocusStrategy(bundleName, focusEntry, true, incomingSourceType);
    EXPECT_EQ(focusEntry.hintType, INTERRUPT_HINT_PAUSE);

    bundleName = "";
    incomingSourceType= SOURCE_TYPE_MIC;
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
    audioInterruptStrategy->UpdateMapFocusStrategy(bundleName, focusEntry, true, incomingSourceType);
    EXPECT_EQ(focusEntry.hintType, INTERRUPT_HINT_PAUSE);

    bundleName = "appname";
    incomingSourceType= SOURCE_TYPE_MIC;
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
    audioInterruptStrategy->UpdateMapFocusStrategy(bundleName, focusEntry, true, incomingSourceType);
    EXPECT_EQ(focusEntry.hintType, INTERRUPT_HINT_PAUSE);
}

/**
* @tc.name  : Test ActivateAudioSessionErrorEvent.
* @tc.number: ActivateAudioSessionErrorEventTest
* @tc.desc  : Test ActivateAudioSessionErrorEvent.
*/
HWTEST_F(AudioInterruptUnitTest, ActivateAudioSessionErrorEventTest, TestSize.Level1)
{
    int32_t zoneId = 0;
    int32_t callerPid = 1;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.empty(), true);
    AudioInterrupt testInterrupt1;
    testInterrupt1.pid = 0;
    bool isActivated = true;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({testInterrupt1, AudioFocuState::ACTIVE});
    EXPECT_NO_THROW(
        interruptServiceTest->ActivateAudioSessionErrorEvent(zoneId, callerPid, isActivated);
    );
    isActivated = false;
    EXPECT_NO_THROW(
        interruptServiceTest->ActivateAudioSessionErrorEvent(zoneId, callerPid, isActivated);
    );
    AudioInterrupt testInterrupt2;
    testInterrupt2.pid = 1;
    testInterrupt2.sessionId = 100000;
    testInterrupt2.audioFocusType.streamType = STREAM_MOVIE;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({testInterrupt2, AudioFocuState::ACTIVE});
    EXPECT_NO_THROW(
        interruptServiceTest->ActivateAudioSessionErrorEvent(zoneId, callerPid, isActivated);
    );
}
 
/**
* @tc.name  : Test DeactivateAudioSessionErrorEvent.
* @tc.number: DeactivateAudioSessionErrorEventTest
* @tc.desc  : Test DeactivateAudioSessionErrorEvent.
*/
HWTEST_F(AudioInterruptUnitTest, DeactivateAudioSessionErrorEventTest, TestSize.Level1)
{
    int32_t zoneId = 0;
    int32_t callerPid = 1;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
 
    AudioInterrupt testInterrupt1;
    testInterrupt1.pid = 0;
    interruptServiceTest->sessionService_.AddStreamInfo({testInterrupt1, ACTIVE});
    const auto &streamsInSessionPair1 = interruptServiceTest->sessionService_.GetStreams(callerPid);
    std::vector<AudioInterrupt> streamsInSession1;
    for (const auto &[stream, state] : streamsInSessionPair1) {
        streamsInSession1.push_back(stream);
    }
    EXPECT_NO_THROW(
        interruptServiceTest->DeactivateAudioSessionErrorEvent(callerPid);
    );
    AudioInterrupt testInterrupt2;
    testInterrupt2.pid = 1;
    testInterrupt2.sessionId = 100000;
    testInterrupt2.audioFocusType.streamType = STREAM_MOVIE;
    interruptServiceTest->sessionService_.AddStreamInfo({testInterrupt2, ACTIVE});
    const auto &streamsInSessionPair2 = interruptServiceTest->sessionService_.GetStreams(callerPid);
    std::vector<AudioInterrupt> streamsInSession2;
    for (const auto &[stream, state] : streamsInSessionPair2) {
        streamsInSession2.push_back(stream);
    }
    EXPECT_NO_THROW(
        interruptServiceTest->DeactivateAudioSessionErrorEvent(callerPid);
    );
}
 
/**
* @tc.name  : Test AddInterruptErrorEvent.
* @tc.number: AddInterruptErrorEventTest
* @tc.desc  : Test AddInterruptErrorEvent.
*/
HWTEST_F(AudioInterruptUnitTest, AddInterruptErrorEventTest, TestSize.Level1)
{
    int32_t zoneId = 0;
    int32_t callerPid = 1;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
 
    interruptServiceTest->zonesMap_[zoneId] = std::make_shared<AudioInterruptZone>();
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.empty(), true);
    AudioInterrupt testInterruptFake;
    testInterruptFake.pid = 0;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({testInterruptFake, AudioFocuState::ACTIVE});
    AudioInterrupt testInterrupt1;
    testInterrupt1.pid = callerPid;
    testInterrupt1.isAudioSessionInterrupt = true;
    testInterrupt1.audioFocusType.streamType = STREAM_MUSIC;
    EXPECT_NO_THROW(
        interruptServiceTest->AddInterruptErrorEvent(zoneId, testInterrupt1);
    );
    
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({testInterrupt1, AudioFocuState::ACTIVE});
    EXPECT_NO_THROW(
        interruptServiceTest->AddInterruptErrorEvent(zoneId, testInterrupt1);
    );
 
    AudioSessionStrategy strategy;
    strategy.concurrencyMode = AudioConcurrencyMode::MIX_WITH_OTHERS;
    std::shared_ptr<AudioSession> audioSession = std::make_shared<AudioSession>(0, strategy, audioSessionStateMonitor_);
    audioSession->fakeStreamId_ = 10001;
    audioSession->audioSessionScene_ = AudioSessionScene::MEDIA;
    auto &audioSessionService = OHOS::Singleton<AudioSessionService>::GetInstance();
    audioSessionService.sessionMap_.clear();
    audioSessionService.sessionMap_[callerPid] = audioSession;
 
    AudioInterrupt testInterrupt2;
    testInterrupt2.pid = callerPid;
    testInterrupt2.isAudioSessionInterrupt = true;
    testInterrupt2.audioFocusType.streamType = STREAM_GAME;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.push_back({testInterrupt2, AudioFocuState::ACTIVE});
    EXPECT_NO_THROW(
        interruptServiceTest->AddInterruptErrorEvent(zoneId, testInterrupt2);
    );
}

/**
* @tc.name  : Test RefreshAudioSceneAfterDelay.
* @tc.number: AudioInterruptService_RefreshAudioSceneAfterDelay_001
* @tc.desc  : Test RefreshAudioSceneAfterDelay when zone not found.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_RefreshAudioSceneAfterDelay_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    
    EXPECT_NO_THROW(
        interruptServiceTest->RefreshAudioSceneAfterDelay(0);
    );
}

/**
* @tc.name  : Test RefreshAudioSceneAfterDelay.
* @tc.number: AudioInterruptService_RefreshAudioSceneAfterDelay_002
* @tc.desc  : Test RefreshAudioSceneAfterDelay with valid zone and focus list.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_RefreshAudioSceneAfterDelay_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.audioFocusType.streamType = STREAM_VOICE_CALL;
    audioInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    audioInterrupt.audioFocusType.isPlay = false;
    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt, AudioFocuState{ACTIVE});
    interruptServiceTest->zonesMap_[0] = audioInterruptZone;
    
    EXPECT_NO_THROW(
        interruptServiceTest->RefreshAudioSceneAfterDelay(0);
    );
}

/**
* @tc.name  : Test RefreshAudioSceneAfterDelay.
* @tc.number: AudioInterruptService_RefreshAudioSceneAfterDelay_003
* @tc.desc  : Test RefreshAudioSceneAfterDelay with multiple interrupts.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_RefreshAudioSceneAfterDelay_003, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt1;
    audioInterrupt1.audioFocusType.streamType = STREAM_VOICE_CALL;
    audioInterrupt1.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    audioInterrupt1.audioFocusType.isPlay = false;
    
    AudioInterrupt audioInterrupt2;
    audioInterrupt2.audioFocusType.streamType = STREAM_RING;
    audioInterrupt2.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    audioInterrupt2.audioFocusType.isPlay = false;
    
    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt1, AudioFocuState{ACTIVE});
    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt2, AudioFocuState{PAUSE});
    interruptServiceTest->zonesMap_[0] = audioInterruptZone;
    
    EXPECT_NO_THROW(
        interruptServiceTest->RefreshAudioSceneAfterDelay(0);
    );
}

/**
* @tc.name  : Test ResumeAudioFocusList AudioScene update.
* @tc.number: AudioInterruptService_ResumeAudioFocusList_AudioScene_001
* @tc.desc  : Test ResumeAudioFocusList updates AudioScene before focus removal.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_ResumeAudioFocusList_AudioScene_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.audioFocusType.streamType = STREAM_VOICE_CALL;
    audioInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    audioInterrupt.audioFocusType.isPlay = false;
    audioInterrupt.streamId = 1000;
    
    audioInterruptZone->audioFocusInfoList.emplace_back(audioInterrupt, AudioFocuState{PAUSE});
    interruptServiceTest->zonesMap_[0] = audioInterruptZone;
    
    EXPECT_NO_THROW(
        interruptServiceTest->ResumeAudioFocusList(0, false);
    );
}

/**
* @tc.name  : Test ResumeAudioFocusList AudioScene update.
* @tc.number: AudioInterruptService_ResumeAudioFocusList_AudioScene_002
* @tc.desc  : Test ResumeAudioFocusList with notification app resume scenario.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_ResumeAudioFocusList_AudioScene_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    AudioInterrupt callInterrupt;
    callInterrupt.audioFocusType.streamType = STREAM_VOICE_CALL;
    callInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    callInterrupt.audioFocusType.isPlay = false;
    callInterrupt.streamId = 1000;
    
    AudioInterrupt notificationInterrupt;
    notificationInterrupt.audioFocusType.streamType = STREAM_NOTIFICATION;
    notificationInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    notificationInterrupt.audioFocusType.isPlay = false;
    notificationInterrupt.streamId = 2000;
    
    audioInterruptZone->audioFocusInfoList.emplace_back(callInterrupt, AudioFocuState{ACTIVE});
    audioInterruptZone->audioFocusInfoList.emplace_back(notificationInterrupt, AudioFocuState{PAUSE});
    interruptServiceTest->zonesMap_[0] = audioInterruptZone;
    
    EXPECT_NO_THROW(
        interruptServiceTest->ResumeAudioFocusList(0, false);
    );
}

/**
* @tc.name  : Test ResumeAudioFocusList AudioScene update.
* @tc.number: AudioInterruptService_ResumeAudioFocusList_AudioScene_003
* @tc.desc  : Test ResumeAudioFocusList with empty focus list.
*/
HWTEST_F(AudioInterruptUnitTest, AudioInterruptService_ResumeAudioFocusList_AudioScene_003, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    
    auto audioInterruptZone = std::make_shared<AudioInterruptZone>();
    interruptServiceTest->zonesMap_[0] = audioInterruptZone;
    
    EXPECT_NO_THROW(
        interruptServiceTest->ResumeAudioFocusList(0, false);
    );
    EXPECT_EQ(audioInterruptZone->audioFocusInfoList.size(), 0);
}

/*
* @tc.name  : Test AudioInterruptService
* @tc.number: UpdateAIBaseFocusStrategy
* @tc.desc  : Test UpdateAIBaseFocusStrategy
*/
HWTEST_F(AudioInterruptUnitTest, UpdateAIBaseFocusStrategy, TestSize.Level1)
{
    AudioInterrupt currentInterrupt;
    currentInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;

    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;

    AudioFocusEntry focusEntry;
    audioInterruptStrategy->UpdateAIBaseFocusStrategy(currentInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_MUTE);

    currentInterrupt.audioFocusType.sourceType = SOURCE_TYPE_VOICE_COMMUNICATION;
    audioInterruptStrategy->UpdateAIBaseFocusStrategy(currentInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_MUTE);

    currentInterrupt.audioFocusType.streamType = STREAM_VOICE_COMMUNICATION;
    audioInterruptStrategy->UpdateAIBaseFocusStrategy(currentInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_MUTE);

    incomingInterrupt.behaviorFlags_.aibaseMuteVoip = true;
    audioInterruptStrategy->UpdateAIBaseFocusStrategy(currentInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_MUTE);
}

/**
 * @tc.name  : Test UpdateStreamFocusState
 * @tc.number: UpdateStreamFocusStateTest_001
 * @tc.desc  : Test UpdateStreamFocusState success case
 */
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateTest_001, TestSize.Level1)
{
    int32_t zoneId = 0;
    int32_t callerPid = 1;
    uint32_t streamId = 100;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());

    interruptServiceTest->zonesMap_[zoneId] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt testInterrupt;
    testInterrupt.pid = callerPid;
    testInterrupt.streamId = streamId;
    interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList.push_back({testInterrupt, AudioFocuState::ACTIVE});

    AudioSessionStrategy strategy;
    auto audioSession = std::make_shared<AudioSession>(callerPid, strategy, audioSessionStateMonitor_);
    audioSession->interruptMap_[streamId] = {testInterrupt, AudioFocuState::ACTIVE};
    interruptServiceTest->sessionService_.sessionMap_[callerPid] = audioSession;

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToStandby(callerPid, streamId);
    EXPECT_EQ(ret, SUCCESS);

    auto &focusList = interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList;
    for (auto &iter : focusList) {
        if (iter.first.streamId == streamId) {
            EXPECT_EQ(iter.second, AudioFocuState::STANDBY);
        }
    }

    auto streams = audioSession->GetStreams();
    for (const auto &[stream, state] : streams) {
        if (stream.streamId == streamId) {
            EXPECT_EQ(state, AudioFocuState::ACTIVE);
        }
    }
}

/**
 * @tc.name  : Test UpdateStreamFocusState
 * @tc.number: UpdateStreamFocusStateTest_002
 * @tc.desc  : Test UpdateStreamFocusState stream not found
 */
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateTest_002, TestSize.Level1)
{
    uint32_t streamId = 999;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());

    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToStandby(-1, streamId);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);
}

/**
* @tc.name  : Test UpdateStreamFocusState
* @tc.number: UpdateStreamFocusStateTest_003
* @tc.desc  : Test UpdateStreamFocusStateToStandby with isAudioSessionInterrupt stream
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateTest_003, TestSize.Level1)
{
    int32_t zoneId = 0;
    int32_t callerPid = 1;
    uint32_t streamId = 100;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());

    interruptServiceTest->zonesMap_[zoneId] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt testInterrupt;
    testInterrupt.pid = callerPid;
    testInterrupt.streamId = streamId;
    testInterrupt.isAudioSessionInterrupt = true;
    interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList.push_back({testInterrupt, AudioFocuState::ACTIVE});

    AudioSessionStrategy strategy;
    auto audioSession = std::make_shared<AudioSession>(callerPid, strategy, audioSessionStateMonitor_);
    audioSession->interruptMap_[streamId] = {testInterrupt, AudioFocuState::ACTIVE};
    interruptServiceTest->sessionService_.sessionMap_[callerPid] = audioSession;

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToStandby(callerPid, streamId);
    EXPECT_EQ(ret, SUCCESS);

    auto &focusList = interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList;
    for (auto &iter : focusList) {
        if (iter.first.streamId == streamId) {
            EXPECT_EQ(iter.second, AudioFocuState::STANDBY);
        }
    }
}

/**
* @tc.name  : Test UpdateStreamFocusState
* @tc.number: UpdateStreamFocusStateTest_004
* @tc.desc  : Test UpdateStreamFocusStateToActive found in zone
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateTest_004, TestSize.Level1)
{
    int32_t zoneId = 0;
    int32_t callerPid = 1;
    uint32_t streamId = 100;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());

    interruptServiceTest->zonesMap_[zoneId] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt testInterrupt;
    testInterrupt.pid = callerPid;
    testInterrupt.streamId = streamId;
    interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList.push_back({testInterrupt, AudioFocuState::STANDBY});

    AudioSessionStrategy strategy;
    auto audioSession = std::make_shared<AudioSession>(callerPid, strategy, audioSessionStateMonitor_);
    audioSession->interruptMap_[streamId] = {testInterrupt, AudioFocuState::STANDBY};
    interruptServiceTest->sessionService_.sessionMap_[callerPid] = audioSession;

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToActive(callerPid, streamId);
    EXPECT_EQ(ret, SUCCESS);

    auto &focusList = interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList;
    for (auto &iter : focusList) {
        if (iter.first.streamId == streamId) {
            EXPECT_EQ(iter.second, AudioFocuState::ACTIVE);
        }
    }
}

/**
* @tc.name  : Test UpdateStreamFocusState
* @tc.number: UpdateStreamFocusStateTest_005
* @tc.desc  : Test UpdateStreamFocusStateToActive with isAudioSessionInterrupt stream in STANDBY
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateTest_005, TestSize.Level1)
{
    int32_t zoneId = 0;
    int32_t callerPid = 1;
    uint32_t streamId = 100;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());

    interruptServiceTest->zonesMap_[zoneId] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt testInterrupt;
    testInterrupt.pid = callerPid;
    testInterrupt.streamId = streamId;
    testInterrupt.isAudioSessionInterrupt = true;
    interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList.push_back({testInterrupt, AudioFocuState::STANDBY});

    AudioSessionStrategy strategy;
    auto audioSession = std::make_shared<AudioSession>(callerPid, strategy, audioSessionStateMonitor_);
    audioSession->interruptMap_[streamId] = {testInterrupt, AudioFocuState::STANDBY};
    interruptServiceTest->sessionService_.sessionMap_[callerPid] = audioSession;

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToActive(callerPid, streamId);
    EXPECT_EQ(ret, SUCCESS);

    auto &focusList = interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList;
    for (auto &iter : focusList) {
        if (iter.first.streamId == streamId) {
            EXPECT_EQ(iter.second, AudioFocuState::ACTIVE);
        }
    }
}

/**
* @tc.name  : Test UpdateStreamFocusState
* @tc.number: UpdateStreamFocusStateTest_006
* @tc.desc  : Test UpdateStreamFocusStateToActive with isAudioSessionInterrupt stream not in STANDBY
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateTest_006, TestSize.Level1)
{
    int32_t zoneId = 0;
    int32_t callerPid = 1;
    uint32_t streamId = 100;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());

    interruptServiceTest->zonesMap_[zoneId] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt testInterrupt;
    testInterrupt.pid = callerPid;
    testInterrupt.streamId = streamId;
    testInterrupt.isAudioSessionInterrupt = true;
    interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList.push_back({testInterrupt, AudioFocuState::ACTIVE});

    AudioSessionStrategy strategy;
    auto audioSession = std::make_shared<AudioSession>(callerPid, strategy, audioSessionStateMonitor_);
    audioSession->interruptMap_[streamId] = {testInterrupt, AudioFocuState::ACTIVE};
    interruptServiceTest->sessionService_.sessionMap_[callerPid] = audioSession;

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToActive(callerPid, streamId);
    EXPECT_EQ(ret, SUCCESS);

    auto &focusList = interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList;
    for (auto &iter : focusList) {
        if (iter.first.streamId == streamId) {
            EXPECT_EQ(iter.second, AudioFocuState::ACTIVE);
        }
    }
}

/**
* @tc.name  : Test FindAndUpdateFocusState
* @tc.number: FindAndUpdateFocusState_001
* @tc.desc  : Test FindAndUpdateFocusState with nullptr zone
*/
HWTEST_F(AudioInterruptUnitTest, FindAndUpdateFocusState_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = nullptr;
    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    interruptServiceTest->zonesMap_[1]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);

    int32_t zoneId = interruptServiceTest->FindAndUpdateFocusState(100, AudioFocuState::STANDBY);
    EXPECT_EQ(zoneId, 1);
}

/**
* @tc.name  : Test FindAndUpdateFocusState
* @tc.number: FindAndUpdateFocusState_002
* @tc.desc  : Test FindAndUpdateFocusState stream not found
*/
HWTEST_F(AudioInterruptUnitTest, FindAndUpdateFocusState_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);

    int32_t zoneId = interruptServiceTest->FindAndUpdateFocusState(999, AudioFocuState::STANDBY);
    EXPECT_EQ(zoneId, -1);
}

/**
* @tc.name  : Test FindAndUpdateFocusState
* @tc.number: FindAndUpdateFocusState_003
* @tc.desc  : Test FindAndUpdateFocusState cannot set to STANDBY when state is PAUSE
*/
HWTEST_F(AudioInterruptUnitTest, FindAndUpdateFocusState_003, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, PAUSE);

    int32_t zoneId = interruptServiceTest->FindAndUpdateFocusState(100, AudioFocuState::STANDBY);
    EXPECT_EQ(zoneId, 0);
    for (auto &iter : interruptServiceTest->zonesMap_[0]->audioFocusInfoList) {
        if (iter.first.streamId == 100) {
            EXPECT_EQ(iter.second, PAUSE);
        }
    }
}

/**
* @tc.name  : Test FindAndUpdateFocusState
* @tc.number: FindAndUpdateFocusState_004
* @tc.desc  : Test FindAndUpdateFocusState cannot set to STANDBY when state is STOP
*/
HWTEST_F(AudioInterruptUnitTest, FindAndUpdateFocusState_004, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, STOP);

    int32_t zoneId = interruptServiceTest->FindAndUpdateFocusState(100, AudioFocuState::STANDBY);
    EXPECT_EQ(zoneId, 0);
    for (auto &iter : interruptServiceTest->zonesMap_[0]->audioFocusInfoList) {
        if (iter.first.streamId == 100) {
            EXPECT_EQ(iter.second, STOP);
        }
    }
}

/**
* @tc.name  : Test FindAndUpdateFocusState
* @tc.number: FindAndUpdateFocusState_005
* @tc.desc  : Test FindAndUpdateFocusState cannot set to STANDBY when state is MUTED
*/
HWTEST_F(AudioInterruptUnitTest, FindAndUpdateFocusState_005, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, MUTED);

    int32_t zoneId = interruptServiceTest->FindAndUpdateFocusState(100, AudioFocuState::STANDBY);
    EXPECT_EQ(zoneId, 0);
    for (auto &iter : interruptServiceTest->zonesMap_[0]->audioFocusInfoList) {
        if (iter.first.streamId == 100) {
            EXPECT_EQ(iter.second, MUTED);
        }
    }
}

/**
* @tc.name  : Test FindAndUpdateFocusState
* @tc.number: FindAndUpdateFocusState_006
* @tc.desc  : Test FindAndUpdateFocusState set to ACTIVE from STANDBY
*/
HWTEST_F(AudioInterruptUnitTest, FindAndUpdateFocusState_006, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, STANDBY);

    int32_t zoneId = interruptServiceTest->FindAndUpdateFocusState(100, AudioFocuState::ACTIVE);
    EXPECT_EQ(zoneId, 0);
    for (auto &iter : interruptServiceTest->zonesMap_[0]->audioFocusInfoList) {
        if (iter.first.streamId == 100) {
            EXPECT_EQ(iter.second, ACTIVE);
        }
    }
}

/**
* @tc.name  : Test NotifyStreamStandby
* @tc.number: NotifyStreamStandby_001
* @tc.desc  : Test NotifyStreamStandby with stream found in zone
*/
HWTEST_F(AudioInterruptUnitTest, NotifyStreamStandby_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    audioInterrupt.pid = 1001;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);

    int32_t ret = interruptServiceTest->NotifyStreamStandby(1001, 100);
    EXPECT_EQ(ret, SUCCESS);
}

/**
* @tc.name  : Test NotifyStreamStandby
* @tc.number: NotifyStreamStandby_002
* @tc.desc  : Test NotifyStreamStandby when stream not in zone, whitelist check skips
*/
HWTEST_F(AudioInterruptUnitTest, NotifyStreamStandby_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();

    int32_t ret = interruptServiceTest->NotifyStreamStandby(-1, 999);
    EXPECT_EQ(ret, SUCCESS);
}

/**
* @tc.name  : Test NotifyStreamStandbyResume
* @tc.number: NotifyStreamStandbyResume_001
* @tc.desc  : Test NotifyStreamStandbyResume with stream found in zone
*/
HWTEST_F(AudioInterruptUnitTest, NotifyStreamStandbyResume_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    audioInterrupt.pid = 1001;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, STANDBY);

    int32_t ret = interruptServiceTest->NotifyStreamStandbyResume(1001, 100);
    EXPECT_EQ(ret, SUCCESS);
}

/**
* @tc.name  : Test NotifyStreamStandbyResume
* @tc.number: NotifyStreamStandbyResume_002
* @tc.desc  : Test NotifyStreamStandbyResume when stream not in zone, whitelist check skips
*/
HWTEST_F(AudioInterruptUnitTest, NotifyStreamStandbyResume_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();

    int32_t ret = interruptServiceTest->NotifyStreamStandbyResume(-1, 999);
    EXPECT_EQ(ret, SUCCESS);
}


/**
* @tc.name  : Test NotifyStreamStandby
* @tc.number: NotifyStreamStandby_003
* @tc.desc  : Test NotifyStreamStandby when app is not foreground
*/
HWTEST_F(AudioInterruptUnitTest, NotifyStreamStandby_003, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    audioInterrupt.pid = 9999;
    audioInterrupt.audioFocusType.streamType = STREAM_VOICE_COMMUNICATION;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);
    int32_t ret = interruptServiceTest->NotifyStreamStandby(9999, 100);
    EXPECT_EQ(ret, SUCCESS);
}

/**
* @tc.name  : Test NotifyStreamStandby
* @tc.number: NotifyStreamStandby_004
* @tc.desc  : Test NotifyStreamStandby when UpdateStreamFocusStateToStandby fails
*/
HWTEST_F(AudioInterruptUnitTest, NotifyStreamStandby_004, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    // Fake focus for pid 9999, passes whitelist check via hasFakeFocus
    AudioInterrupt fakeFocusEntry;
    fakeFocusEntry.streamId = 888;
    fakeFocusEntry.pid = 9999;
    fakeFocusEntry.isAudioSessionInterrupt = true;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(fakeFocusEntry, ACTIVE);

    // streamId 999 not in zone and not in session, UpdateStreamFocusStateToStandby fails
    // CHECK_AND_RETURN_RET skips NotifyCoreServiceStandby, returns error
    int32_t ret = interruptServiceTest->NotifyStreamStandby(9999, 999);
    EXPECT_NE(ret, SUCCESS);
}

/**
* @tc.name  : Test NotifyStreamStandby
* @tc.number: NotifyStreamStandby_005
* @tc.desc  : Test NotifyStreamStandby when stream in zone but not whitelist type
*/
HWTEST_F(AudioInterruptUnitTest, NotifyStreamStandby_005, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    // MUSIC stream in zone, not in whitelist
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    audioInterrupt.pid = 9999;
    audioInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);

    // MUSIC not in whitelist, IsAllowedStandbyNotify returns false, skip
    int32_t ret = interruptServiceTest->NotifyStreamStandby(9999, 100);
    EXPECT_EQ(ret, SUCCESS);
}

/**
* @tc.name  : Test ClearPendingStandby
* @tc.number: ClearPendingStandby_001
* @tc.desc  : Test ClearPendingStandby: set becomes empty / not empty / pid not in map
*/
HWTEST_F(AudioInterruptUnitTest, ClearPendingStandby_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    {
        std::lock_guard<std::mutex> lock(interruptServiceTest->pendingStandbyMutex_);
        interruptServiceTest->pendingStandbyMap_[1001] = {300, 301};
    }
    // erase one, set not empty
    interruptServiceTest->ClearPendingStandby(1001, 300);
    {
        std::lock_guard<std::mutex> lock(interruptServiceTest->pendingStandbyMutex_);
        EXPECT_EQ(interruptServiceTest->pendingStandbyMap_[1001].size(), 1u);
    }
    // erase last, set empty, pid removed
    interruptServiceTest->ClearPendingStandby(1001, 301);
    {
        std::lock_guard<std::mutex> lock(interruptServiceTest->pendingStandbyMutex_);
        EXPECT_EQ(interruptServiceTest->pendingStandbyMap_.count(1001), 0u);
    }
    // pid not in map, no crash
    interruptServiceTest->ClearPendingStandby(9999, 8888);
    EXPECT_TRUE(true);
}

/**
* @tc.name  : Test GetActiveStreamsByPid
* @tc.number: GetActiveStreamsByPid_001
* @tc.desc  : Test GetActiveStreamsByPid with pid match and no match
*/
HWTEST_F(AudioInterruptUnitTest, GetActiveStreamsByPid_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 500;
    audioInterrupt.pid = 1001;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);
    // pid match
    auto streamIds = interruptServiceTest->GetActiveStreamsByPid(1001);
    EXPECT_EQ(streamIds.size(), 1u);
    EXPECT_NE(streamIds.find(500), streamIds.end());
    // pid no match
    streamIds = interruptServiceTest->GetActiveStreamsByPid(9999);
    EXPECT_EQ(streamIds.size(), 0u);
}

/**
* @tc.name  : Test CleanInvalidPendingStandby
* @tc.number: CleanInvalidPendingStandby_001
* @tc.desc  : Test CleanInvalidPendingStandby: stale removed, active kept, set empty, not in map
*/
HWTEST_F(AudioInterruptUnitTest, CleanInvalidPendingStandby_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 800;
    audioInterrupt.pid = 1001;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);

    // pending has 800 (active) and 801 (stale), clean removes 801, keeps 800
    {
        std::lock_guard<std::mutex> lock(interruptServiceTest->pendingStandbyMutex_);
        interruptServiceTest->pendingStandbyMap_[1001] = {800, 801};
    }
    interruptServiceTest->CleanInvalidPendingStandby(1001);
    {
        std::lock_guard<std::mutex> lock(interruptServiceTest->pendingStandbyMutex_);
        EXPECT_EQ(interruptServiceTest->pendingStandbyMap_[1001].size(), 1u);
        EXPECT_EQ(interruptServiceTest->pendingStandbyMap_[1001].count(800), 1u);
    }

    // pending has only stale, clean removes all, pid removed
    {
        std::lock_guard<std::mutex> lock(interruptServiceTest->pendingStandbyMutex_);
        interruptServiceTest->pendingStandbyMap_[1001] = {802};
    }
    interruptServiceTest->CleanInvalidPendingStandby(1001);
    {
        std::lock_guard<std::mutex> lock(interruptServiceTest->pendingStandbyMutex_);
        EXPECT_EQ(interruptServiceTest->pendingStandbyMap_.count(1001), 0u);
    }

    // pid not in map, no crash
    interruptServiceTest->CleanInvalidPendingStandby(9999);
    EXPECT_TRUE(true);
}

/**
* @tc.name  : Test UpdateStreamFocusStateToStandby with non whitelist fake focus
* @tc.number: UpdateStreamFocusStateToStandby_FakeFocus_001
* @tc.desc  : Test UpdateStreamFocusStateToStandby: non whitelist fake focus is not set to STANDBY
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateToStandby_FakeFocus_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();

    int32_t pid = 1001;
    AudioSessionStrategy strategy;
    strategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    interruptServiceTest->sessionService_.ActivateAudioSession(pid, strategy);

    AudioInterrupt sessionStream;
    sessionStream.pid = pid;
    sessionStream.streamId = 300;
    sessionStream.audioFocusType.streamType = STREAM_RING;
    sessionStream.audioFocusType.isPlay = true;
    interruptServiceTest->sessionService_.sessionMap_[pid]->AddStreamInfo({sessionStream, STANDBY});

    AudioInterrupt fakeInterrupt;
    fakeInterrupt.streamId = 999;
    fakeInterrupt.pid = pid;
    fakeInterrupt.isAudioSessionInterrupt = true;
    fakeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    fakeInterrupt.audioFocusType.isPlay = true;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(fakeInterrupt, ACTIVE);

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToStandby(pid, 300);
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.front().second, ACTIVE);

    interruptServiceTest->sessionService_.DeactivateAudioSession(pid);
}

/**
* @tc.name  : Test UpdateStreamFocusStateToStandby with whitelist fake focus
* @tc.number: UpdateStreamFocusStateToStandby_FakeFocus_002
* @tc.desc  : Test UpdateStreamFocusStateToStandby: whitelist fake focus is set to STANDBY
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateToStandby_FakeFocus_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();

    int32_t pid = 1001;
    AudioSessionStrategy strategy;
    strategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    interruptServiceTest->sessionService_.ActivateAudioSession(pid, strategy);

    AudioInterrupt sessionStream;
    sessionStream.pid = pid;
    sessionStream.streamId = 300;
    sessionStream.audioFocusType.streamType = STREAM_RING;
    sessionStream.audioFocusType.isPlay = true;
    interruptServiceTest->sessionService_.sessionMap_[pid]->AddStreamInfo({sessionStream, STANDBY});

    AudioInterrupt fakeInterrupt;
    fakeInterrupt.streamId = 999;
    fakeInterrupt.pid = pid;
    fakeInterrupt.isAudioSessionInterrupt = true;
    fakeInterrupt.audioFocusType.streamType = STREAM_VOICE_COMMUNICATION;
    fakeInterrupt.audioFocusType.isPlay = true;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(fakeInterrupt, ACTIVE);

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToStandby(pid, 300);
    EXPECT_EQ(ret, SUCCESS);
    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.front().second, STANDBY);

    interruptServiceTest->sessionService_.DeactivateAudioSession(pid);
}

/**
* @tc.name  : Test IsStandbyStreamType
* @tc.number: IsStandbyStreamType_001
* @tc.desc  : Test IsStandbyStreamType with whitelist and non-whitelist types
*/
HWTEST_F(AudioInterruptUnitTest, IsStandbyStreamType_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    EXPECT_TRUE(interruptServiceTest->IsStandbyStreamType(STREAM_VOICE_COMMUNICATION));
    EXPECT_TRUE(interruptServiceTest->IsStandbyStreamType(STREAM_INTERPHONE));
    EXPECT_TRUE(interruptServiceTest->IsStandbyStreamType(STREAM_RING));
    EXPECT_TRUE(interruptServiceTest->IsStandbyStreamType(STREAM_VOICE_RING));
    EXPECT_TRUE(interruptServiceTest->IsStandbyStreamType(STREAM_NOTIFICATION));
    EXPECT_FALSE(interruptServiceTest->IsStandbyStreamType(STREAM_MUSIC));
    EXPECT_FALSE(interruptServiceTest->IsStandbyStreamType(STREAM_DEFAULT));
}

/**
* @tc.name  : Test OnAppStateChanged
* @tc.number: OnAppStateChanged_001
* @tc.desc  : Test OnAppStateChanged with FOREGROUND skip and BACKGROUND trigger
*/
HWTEST_F(AudioInterruptUnitTest, OnAppStateChanged_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 900;
    audioInterrupt.pid = 1001;
    audioInterrupt.audioFocusType.streamType = STREAM_RING;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);

    // FOREGROUND: skip
    interruptServiceTest->OnAppStateChanged(1001,
        static_cast<int32_t>(AppExecFwk::ApplicationState::APP_STATE_FOREGROUND));
    {
        std::lock_guard<std::mutex> lock(interruptServiceTest->pendingStandbyMutex_);
        EXPECT_EQ(interruptServiceTest->pendingStandbyMap_.count(1001), 0u);
    }

    // Fill pending, BACKGROUND: trigger
    {
        std::lock_guard<std::mutex> lock(interruptServiceTest->pendingStandbyMutex_);
        interruptServiceTest->pendingStandbyMap_[1001] = {900};
    }
    interruptServiceTest->OnAppStateChanged(1001,
        static_cast<int32_t>(AppExecFwk::ApplicationState::APP_STATE_BACKGROUND));
    {
        std::lock_guard<std::mutex> lock(interruptServiceTest->pendingStandbyMutex_);
        EXPECT_EQ(interruptServiceTest->pendingStandbyMap_.count(1001), 0u);
    }

    // BACKGROUND with empty pending: no crash
    interruptServiceTest->OnAppStateChanged(9999,
        static_cast<int32_t>(AppExecFwk::ApplicationState::APP_STATE_BACKGROUND));
    EXPECT_TRUE(true);
}

/**
* @tc.name  : Test AppStateListener InterruptService
* @tc.number: AppStateListenerInterrupt_001
* @tc.desc  : Test AppStateListener with null and valid interruptService
*/
HWTEST_F(AudioInterruptUnitTest, AppStateListenerInterrupt_001, TestSize.Level1)
{
    // null service
    AppStateListener appStateListener;
    AppExecFwk::AppProcessData appProcessData;
    appProcessData.pid = 1001;
    appProcessData.appState = AppExecFwk::ApplicationState::APP_STATE_BACKGROUND;
    appStateListener.OnAppStateChanged(appProcessData);
    EXPECT_TRUE(true);

    // valid service
    auto interruptService = std::make_shared<AudioInterruptService>();
    interruptService->Init(GetPolicyServerTest());
    appStateListener.SetInterruptService(interruptService);
    appStateListener.OnAppStateChanged(appProcessData);
    EXPECT_TRUE(true);
}

/**
* @tc.name  : Test UpdateStreamFocusStateToStandby
* @tc.number: UpdateStreamFocusStateToStandby_003
* @tc.desc  : Test UpdateStreamFocusStateToStandby with IsAllStreamsInState true
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateToStandby_003, TestSize.Level1)
{
    int32_t zoneId = 0;
    int32_t callerPid = 1;
    uint32_t streamIdInSession = 100;
    uint32_t streamIdInZone = 200;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());

    interruptServiceTest->zonesMap_[zoneId] = std::make_shared<AudioInterruptZone>();

    AudioInterrupt zoneInterrupt;
    zoneInterrupt.pid = callerPid;
    zoneInterrupt.streamId = streamIdInZone;
    zoneInterrupt.isAudioSessionInterrupt = true;
    interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList.push_back({zoneInterrupt, AudioFocuState::ACTIVE});

    AudioSessionStrategy strategy;
    auto audioSession = std::make_shared<AudioSession>(callerPid, strategy, audioSessionStateMonitor_);

    AudioInterrupt sessionInterrupt1;
    sessionInterrupt1.pid = callerPid;
    sessionInterrupt1.streamId = streamIdInSession;
    sessionInterrupt1.isAudioSessionInterrupt = false;
    audioSession->interruptMap_[streamIdInSession] = {sessionInterrupt1, AudioFocuState::STANDBY};

    AudioInterrupt sessionInterrupt2;
    sessionInterrupt2.pid = callerPid;
    sessionInterrupt2.streamId = streamIdInZone;
    sessionInterrupt2.isAudioSessionInterrupt = true;
    audioSession->interruptMap_[streamIdInZone] = {sessionInterrupt2, AudioFocuState::STANDBY};

    interruptServiceTest->sessionService_.sessionMap_[callerPid] = audioSession;

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToStandby(callerPid, streamIdInZone);
    EXPECT_EQ(ret, SUCCESS);

    auto &focusList = interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList;
    for (auto &iter : focusList) {
        if (iter.first.streamId == streamIdInZone) {
            EXPECT_EQ(iter.second, AudioFocuState::STANDBY);
        }
    }
}

/**
* @tc.name  : Test UpdateStreamFocusStateToStandby
* @tc.number: UpdateStreamFocusStateToStandby_004
* @tc.desc  : Test UpdateStreamFocusStateToStandby with multiple streams not all in STANDBY
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateToStandby_004, TestSize.Level1)
{
    int32_t zoneId = 0;
    int32_t callerPid = 1;
    uint32_t streamIdNotInZone = 100;
    uint32_t streamIdInZone = 200;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());

    interruptServiceTest->zonesMap_[zoneId] = std::make_shared<AudioInterruptZone>();

    AudioInterrupt zoneInterrupt;
    zoneInterrupt.pid = callerPid;
    zoneInterrupt.streamId = streamIdInZone;
    zoneInterrupt.isAudioSessionInterrupt = true;
    zoneInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList.push_back({zoneInterrupt, AudioFocuState::ACTIVE});

    AudioSessionStrategy strategy;
    auto audioSession = std::make_shared<AudioSession>(callerPid, strategy, audioSessionStateMonitor_);

    AudioInterrupt sessionInterrupt1;
    sessionInterrupt1.pid = callerPid;
    sessionInterrupt1.streamId = streamIdNotInZone;
    sessionInterrupt1.isAudioSessionInterrupt = false;
    audioSession->interruptMap_[streamIdNotInZone] = {sessionInterrupt1, AudioFocuState::ACTIVE};

    AudioInterrupt sessionInterrupt2;
    sessionInterrupt2.pid = callerPid;
    sessionInterrupt2.streamId = streamIdInZone;
    sessionInterrupt2.isAudioSessionInterrupt = true;
    audioSession->interruptMap_[streamIdInZone] = {sessionInterrupt2, AudioFocuState::ACTIVE};

    interruptServiceTest->sessionService_.sessionMap_[callerPid] = audioSession;

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToStandby(callerPid, streamIdNotInZone);
    EXPECT_EQ(ret, SUCCESS);

    auto &focusList = interruptServiceTest->zonesMap_[zoneId]->audioFocusInfoList;
    for (auto &iter : focusList) {
        if (iter.first.streamId == streamIdInZone) {
            EXPECT_EQ(iter.second, AudioFocuState::STANDBY);
        }
    }
}

/**
* @tc.name  : Test UpdateStreamFocusStateToStandby
* @tc.number: UpdateStreamFocusStateToStandby_005
* @tc.desc  : Test UpdateStreamFocusStateToStandby with zonePair.second nullptr
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateToStandby_005, TestSize.Level1)
{
    int32_t callerPid = 1;
    uint32_t streamId = 100;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = nullptr;
    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();

    AudioInterrupt testInterrupt;
    testInterrupt.pid = callerPid;
    testInterrupt.streamId = streamId;
    testInterrupt.isAudioSessionInterrupt = true;
    interruptServiceTest->zonesMap_[1]->audioFocusInfoList.push_back({testInterrupt, AudioFocuState::ACTIVE});

    AudioSessionStrategy strategy;
    auto audioSession = std::make_shared<AudioSession>(callerPid, strategy, audioSessionStateMonitor_);
    audioSession->interruptMap_[streamId] = {testInterrupt, AudioFocuState::ACTIVE};
    interruptServiceTest->sessionService_.sessionMap_[callerPid] = audioSession;

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToStandby(callerPid, streamId);
    EXPECT_EQ(ret, SUCCESS);
}

/**
* @tc.name  : Test UpdateStreamFocusStateToActive
* @tc.number: UpdateStreamFocusStateToActive_002
* @tc.desc  : Test UpdateStreamFocusStateToActive with sessionService update failed
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateToActive_002, TestSize.Level1)
{
    int32_t callerPid = 1;
    uint32_t streamId = 999;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToActive(-1, streamId);
    EXPECT_EQ(ret, ERR_INVALID_PARAM);
}

/**
* @tc.name  : Test UpdateStreamFocusStateToActive
* @tc.number: UpdateStreamFocusStateToActive_003
* @tc.desc  : Test UpdateStreamFocusStateToActive with zonePair.second nullptr
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateToActive_003, TestSize.Level1)
{
    int32_t callerPid = 1;
    uint32_t streamId = 100;
    int32_t targetZoneId = 1;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = nullptr;
    interruptServiceTest->zonesMap_[targetZoneId] = std::make_shared<AudioInterruptZone>();

    AudioInterrupt testInterrupt;
    testInterrupt.pid = callerPid;
    testInterrupt.streamId = streamId;
    testInterrupt.isAudioSessionInterrupt = true;
    interruptServiceTest->zonesMap_[targetZoneId]->audioFocusInfoList.push_back({testInterrupt,
        AudioFocuState::STANDBY});

    AudioSessionStrategy strategy;
    auto audioSession = std::make_shared<AudioSession>(callerPid, strategy, audioSessionStateMonitor_);
    audioSession->interruptMap_[streamId] = {testInterrupt, AudioFocuState::STANDBY};
    interruptServiceTest->sessionService_.sessionMap_[callerPid] = audioSession;

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToActive(callerPid, streamId);
    EXPECT_EQ(ret, SUCCESS);

    auto &focusList = interruptServiceTest->zonesMap_[targetZoneId]->audioFocusInfoList;
    for (auto &iter : focusList) {
        if (iter.first.streamId == streamId) {
            EXPECT_EQ(iter.second, AudioFocuState::ACTIVE);
        }
    }
}

/**
* @tc.name  : Test UpdateStreamFocusStateToActive
* @tc.number: UpdateStreamFocusStateToActive_004
* @tc.desc  : Test UpdateStreamFocusStateToActive stream not in focus list but in session
*/
HWTEST_F(AudioInterruptUnitTest, UpdateStreamFocusStateToActive_004, TestSize.Level1)
{
    int32_t callerPid = 1;
    uint32_t streamId = 100;
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->SetCallbackHandler(GetServerHandlerTest());

    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();

    AudioSessionStrategy strategy;
    auto audioSession = std::make_shared<AudioSession>(callerPid, strategy, audioSessionStateMonitor_);
    AudioInterrupt testInterrupt;
    testInterrupt.pid = callerPid;
    testInterrupt.streamId = streamId;
    testInterrupt.isAudioSessionInterrupt = true;
    audioSession->interruptMap_[streamId] = {testInterrupt, AudioFocuState::STANDBY};
    interruptServiceTest->sessionService_.sessionMap_[callerPid] = audioSession;

    int32_t ret = interruptServiceTest->UpdateStreamFocusStateToActive(callerPid, streamId);
    EXPECT_EQ(ret, SUCCESS);
}

/**
 * @tc.name  : Test UpdateMediaWithMixStrategy_001
 * @tc.number: UpdateMediaWithMixStrategy
 * @tc.desc  : Test UpdateMediaWithMixStrategy_001
 */
HWTEST_F(AudioInterruptUnitTest, UpdateMediaWithMixStrategy_001, TestSize.Level1)
{
    auto audioInterruptStrategy = std::make_shared<AudioInterruptStrategy>();
    ASSERT_NE(audioInterruptStrategy, nullptr);
    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    AudioInterrupt activeInterrupt;
    activeInterrupt.audioFocusType.streamType = STREAM_ALARM;
    AudioFocusEntry focusEntry;
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
    audioInterruptStrategy->UpdateMediaWithMixStrategy(activeInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_NONE);
 
    incomingInterrupt.independentStrategy.concurrencyMode == AudioConcurrencyMode::MIX_WITH_OTHERS;
    activeInterrupt.audioFocusType.streamType = STREAM_MOVIE;
    audioInterruptStrategy->UpdateMediaWithMixStrategy(activeInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_NONE);
 
    incomingInterrupt.independentStrategy.concurrencyMode == AudioConcurrencyMode::MIX_WITH_OTHERS;
    activeInterrupt.audioFocusType.streamType = STREAM_ALARM;
    audioInterruptStrategy->UpdateMediaWithMixStrategy(activeInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_NONE);
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
 
    incomingInterrupt.audioFocusType.streamType = STREAM_MOVIE;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    activeInterrupt.independentStrategy.concurrencyMode == AudioConcurrencyMode::MIX_WITH_OTHERS;
    audioInterruptStrategy->UpdateMediaWithMixStrategy(activeInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_NONE);
 
    incomingInterrupt.audioFocusType.streamType = STREAM_ALARM;
    audioInterruptStrategy->UpdateMediaWithMixStrategy(activeInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_NONE);
}
 
/**
 * @tc.name  : Test UpdateMediaWithDuckStrategy_001
 * @tc.number: UpdateMediaWithDuckStrategy
 * @tc.desc  : Test UpdateMediaWithDuckStrategy_001
 */
HWTEST_F(AudioInterruptUnitTest, UpdateMediaWithDuckStrategy_001, TestSize.Level1)
{
    auto audioInterruptStrategy = std::make_shared<AudioInterruptStrategy>();
    ASSERT_NE(audioInterruptStrategy, nullptr);
    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    AudioInterrupt activeInterrupt;
    activeInterrupt.audioFocusType.streamType = STREAM_ALARM;
    AudioFocusEntry focusEntry;
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
    audioInterruptStrategy->UpdateMediaWithDuckStrategy(activeInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_DUCK);
 
    incomingInterrupt.audioFocusType.streamType = STREAM_ALARM;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    audioInterruptStrategy->UpdateMediaWithDuckStrategy(activeInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_DUCK);
 
    incomingInterrupt.audioFocusType.streamType = STREAM_ALARM;
    activeInterrupt.audioFocusType.streamType = STREAM_ALARM;
    audioInterruptStrategy->UpdateMediaWithDuckStrategy(activeInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_DUCK);
 
    incomingInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    audioInterruptStrategy->UpdateMediaWithDuckStrategy(activeInterrupt, incomingInterrupt, focusEntry);
    EXPECT_NE(focusEntry.hintType, INTERRUPT_HINT_DUCK);
}
 
/**
 * @tc.name  : Test UpdateMediaWithDuckStrategy_002
 * @tc.number: UpdateMediaWithDuckStrategy
 * @tc.desc  : Test UpdateMediaWithDuckStrategy_002
 */
HWTEST_F(AudioInterruptUnitTest, UpdateMediaWithDuckStrategy_002, TestSize.Level1)
{
    auto audioInterruptStrategy = std::make_shared<AudioInterruptStrategy>();
    ASSERT_NE(audioInterruptStrategy, nullptr);
    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    AudioInterrupt activeInterrupt;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    AudioFocusEntry focusEntry;
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
 
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
 
    incomingInterrupt.pid = 2;
    strategyTest.concurrencyMode = AudioConcurrencyMode::DUCK_OTHERS;
    auto ret1 = interruptService->ActivateAudioSession(0, incomingInterrupt.pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret1.retCode);
 
    interruptService->sessionService_.MarkSystemApp(incomingInterrupt.pid);
    EXPECT_TRUE(interruptService->sessionService_.IsSystemApp(incomingInterrupt.pid));
    audioInterruptStrategy->UpdateMediaWithDuckStrategy(activeInterrupt, incomingInterrupt, focusEntry);
    EXPECT_EQ(focusEntry.hintType, INTERRUPT_HINT_DUCK);
}
 
/**
 * @tc.name  : Test UpdateMediaWithDuckStrategy_003
 * @tc.number: UpdateMediaWithDuckStrategy
 * @tc.desc  : Test UpdateMediaWithDuckStrategy_003
 */
HWTEST_F(AudioInterruptUnitTest, UpdateMediaWithDuckStrategy_003, TestSize.Level1)
{
    auto audioInterruptStrategy = std::make_shared<AudioInterruptStrategy>();
    ASSERT_NE(audioInterruptStrategy, nullptr);
    AudioInterrupt incomingInterrupt;
    incomingInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    AudioInterrupt activeInterrupt;
    activeInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    AudioFocusEntry focusEntry;
    focusEntry.hintType = INTERRUPT_HINT_PAUSE;
 
    auto interruptService = GetTnterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);
 
    activeInterrupt.pid = 1;
    strategyTest.concurrencyMode = AudioConcurrencyMode::DUCK_OTHERS;
    auto ret1 = interruptService->ActivateAudioSession(0, activeInterrupt.pid, strategyTest);
    EXPECT_EQ(SUCCESS, ret1.retCode);
 
    interruptService->sessionService_.MarkSystemApp(activeInterrupt.pid);
    EXPECT_TRUE(interruptService->sessionService_.IsSystemApp(activeInterrupt.pid));
    audioInterruptStrategy->UpdateMediaWithDuckStrategy(activeInterrupt, incomingInterrupt, focusEntry);
    EXPECT_EQ(focusEntry.hintType, INTERRUPT_HINT_DUCK);
}

/**
 * @tc.name  : Test VerifyStreamType
 * @tc.number: VerifyStreamType_001
 * @tc.desc  : Test VerifyStreamType_001
 */
HWTEST_F(AudioInterruptUnitTest, VerifyStreamType_001, TestSize.Level1)
{
    auto interruptService = GetInterruptServiceTest();
    auto server = GetPolicyServerTest();
    interruptService->Init(server);

    AudioInterrupt testInterrupt;
    testInterrupt.audioFocusType.streamType = STREAM_DEFAULT;
    testInterrupt.audioFocusType.sourceType = SOURCE_TYPE_INVALID;
    auto ret = interruptService->VerifyStreamType(testInterrupt);
    EXPECT_EQ(ret, false);

    testInterrupt.audioFocusType.streamType = STREAM_MUSIC;
    testInterrupt.audioFocusType.sourceType = SOURCE_TYPE_MIC;
    auto ret = interruptService->VerifyStreamType(testInterrupt);
    EXPECT_EQ(ret, false);
}

/**
 * @tc.name  : Test IsStreamActive
 * @tc.number: IsStreamActive_001
 * @tc.desc  : Test IsStreamActive_001
 */
HWTEST_F(AudioInterruptUnitTest, IsStreamActive_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();

    interruptServiceTest->zonesMap_[0] = nullptr;
    EXPECT_FALSE(interruptServiceTest->IsStreamActive(10001));

    interruptServiceTest->zonesMap_[1] = std::make_shared<AudioInterruptZone>();
    AudioInterrupt activeInterruptFirst;
    activeInterruptFirst.streamId = 10001;
    interruptServiceTest->zonesMap_[1]->audioFocusInfoList.emplace_back(activeInterruptFirst, ACTIVE);
    EXPECT_FALSE(interruptServiceTest->IsStreamActive(10002));

    AudioInterrupt activeInterruptSecond;
    activeInterruptSecond.streamId = 10002;
    interruptServiceTest->zonesMap_[1]->audioFocusInfoList.emplace_back(activeInterruptSecond, ACTIVE);
    EXPECT_TRUE(interruptServiceTest->IsStreamActive(10002));
}

/**
 * @tc.name  : Test RemoveAudioZoneInterrupts with deviceTag
 * @tc.number: RemoveAudioZoneInterrupts_001
 * @tc.desc  : Test RemoveAudioZoneInterrupts_001 not call RemoveStreamInfo when deviceTag is not empty
 */
HWTEST_F(AudioInterruptUnitTest, RemoveAudioZoneInterrupts_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();

    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    audioInterrupt.deviceTag = "DEVICE_A";
    audioInterrupt.pid = 1001;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);

    AudioInterrupt audioInterrupt2;
    audioInterrupt2.streamId = 200;
    audioInterrupt2.deviceTag = "";
    audioInterrupt2.pid = 1002;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt2, ACTIVE);

    interruptServiceTest->sessionService_.sessionMap_[1002] = std::make_shared<AudioSession>(
        1002, AudioSessionStrategy(), audioSessionStateMonitor_);

    AudioFocusIterator focusIter;
    auto it1 = interruptServiceTest->zonesMap_[0]->audioFocusInfoList.begin();
    auto it2 = std::next(it1);
    focusIter.push_back(it1);
    focusIter.push_back(it2);

    interruptServiceTest->zoneManager_.service_ = interruptServiceTest.get();
    interruptServiceTest->zoneManager_.RemoveAudioZoneInterrupts(0, focusIter);

    EXPECT_EQ(interruptServiceTest->sessionService_.sessionMap_.size(), 1);
}

/**
 * @tc.name  : Test NotifyFocusStateResume_001
 * @tc.number: NotifyFocusStateResume_001
 * @tc.desc  : Test NotifyFocusStateResume
 */
HWTEST_F(AudioInterruptUnitTest, NotifyFocusStateResume_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 1001;
    audioInterrupt.pid = 1234;

    std::pair<AudioInterrupt, AudioFocuState> audioFocusInfo = {audioInterrupt, DUCK};

    EXPECT_NO_THROW(interruptServiceTest->NotifyFocusStateResume(audioInterrupt, audioFocusInfo));

    audioInterrupt.streamId = 1002;
    EXPECT_NO_THROW(interruptServiceTest->NotifyFocusStateResume(audioInterrupt, audioFocusInfo));
}

/**
 * @tc.name  : Test NotifyFocusStateResume_002
 * @tc.number: NotifyFocusStateResume_002
 * @tc.desc  : Test NotifyFocusStateResume
 */
HWTEST_F(AudioInterruptUnitTest, NotifyFocusStateResume_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    
    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 1001;
    audioInterrupt.pid = 1234;

    std::pair<AudioInterrupt, AudioFocuState> audioFocusInfo = {audioInterrupt, MUTED};

    EXPECT_NO_THROW(interruptServiceTest->NotifyFocusStateResume(audioInterrupt, audioFocusInfo));

    audioInterrupt.streamId = 1002;
    EXPECT_NO_THROW(interruptServiceTest->NotifyFocusStateResume(audioInterrupt, audioFocusInfo));
}

/**
 * @tc.name  : Test StopAudioFocusBySessionIds_001
 * @tc.number: StopAudioFocusBySessionIds_001
 * @tc.desc  : Test StopAudioFocusBySessionIds when IsActivated is false
 */
HWTEST_F(AudioInterruptUnitTest, StopAudioFocusBySessionIds_001, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();

    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 100;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);
    interruptServiceTest->zoneManager_.service_ = interruptServiceTest.get();

    std::vector<std::pair<uint32_t, int32_t>> sessions = {{100, 9999}};
    interruptServiceTest->StopAudioFocusBySessionIds(0, sessions);

    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 0);
}

/**
 * @tc.name  : Test StopAudioFocusBySessionIds_002
 * @tc.number: StopAudioFocusBySessionIds_002
 * @tc.desc  : Test StopAudioFocusBySessionIds when IsActivated is true and GetFakeStreamId returns non-zero
 */
HWTEST_F(AudioInterruptUnitTest, StopAudioFocusBySessionIds_002, TestSize.Level1)
{
    auto interruptServiceTest = GetTnterruptServiceTest();
    interruptServiceTest->Init(GetPolicyServerTest());
    interruptServiceTest->zonesMap_.clear();
    interruptServiceTest->zonesMap_[0] = std::make_shared<AudioInterruptZone>();

    AudioInterrupt audioInterrupt;
    audioInterrupt.streamId = 9999;
    interruptServiceTest->zonesMap_[0]->audioFocusInfoList.emplace_back(audioInterrupt, ACTIVE);
    interruptServiceTest->zoneManager_.service_ = interruptServiceTest.get();

    int32_t callerPid = 5001;
    AudioSessionStrategy strategy;
    strategy.concurrencyMode = AudioConcurrencyMode::DEFAULT;
    auto audioSession = std::make_shared<AudioSession>(callerPid, strategy, audioSessionStateMonitor_);
    audioSession->SetAudioSessionScene(AudioSessionScene::MEDIA);
    audioSession->state_ = AudioSessionState::SESSION_ACTIVE;
    audioSession->SaveFakeStreamId(9999);
    interruptServiceTest->sessionService_.sessionMap_[callerPid] = audioSession;

    std::vector<std::pair<uint32_t, int32_t>> sessions = {{100, callerPid}};
    interruptServiceTest->StopAudioFocusBySessionIds(0, sessions);

    EXPECT_EQ(interruptServiceTest->zonesMap_[0]->audioFocusInfoList.size(), 0);
}
} // namespace AudioStandard
} // namespace OHOS
