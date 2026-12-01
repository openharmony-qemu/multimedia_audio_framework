/*
 * Copyright (c) 2024-2025 Huawei Device Co., Ltd.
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
#ifndef LOG_TAG
#define LOG_TAG "AudioInterruptService"
#endif

#include "audio_interrupt_service.h"
#include "audio_policy_server.h"
#include "audio_focus_parser.h"
#include "audio_utils_c.h"
#include "standard_audio_policy_manager_listener_proxy.h"
#include "audio_policy_manager_listener_stub_impl.h"
#include "audio_policy_manager_listener.h"
#include "media_monitor_manager.h"
#include "audio_log.h"
#include "stream_dfx_manager.h"

#include "dfx_utils.h"
#include "app_mgr_client.h"
#include "dfx_msg_manager.h"
#include "audio_bundle_manager.h"
#include "istandard_audio_service.h"
#include "audio_zone_service.h"
#include "audio_server_proxy.h"
#include "standalone_mode_manager.h"
#include "audio_injector_policy.h"
#include "audio_interrupt_utils.h"

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B87
namespace OHOS {
namespace AudioStandard {
constexpr uint32_t BOOTUP_MUSIC_UID = 1003;
constexpr uint32_t MEDIA_SA_UID = 1013;
constexpr uint32_t THP_EXTRA_SA_UID = 5000;
static const int32_t INTERRUPT_SERVICE_TIMEOUT = 10; // 10s
static sptr<IStandardAudioService> g_adProxy = nullptr;
const std::string DEFAULT_VOLUME_KEY = "default_volume_key_control";
const std::string ACCESSIBILITY_DUCK_FACTOR_KEY = "accessibility_audio_duck_ratio";
constexpr int32_t RETRY_TIME_S = 5;
constexpr int64_t SLEEP_TIME_S = 1;
constexpr int32_t STREAM_DEFAULT_PRIORITY = 100;
constexpr uint32_t MAX_STREAMS_IN_DEACTIVATE_SESSION = 128;

static const map<InterruptHint, AudioFocuState> HINT_STATE_MAP = {
    {INTERRUPT_HINT_PAUSE, PAUSE},
    {INTERRUPT_HINT_DUCK, DUCK},
    {INTERRUPT_HINT_NONE, ACTIVE},
    {INTERRUPT_HINT_RESUME, ACTIVE},
    {INTERRUPT_HINT_UNDUCK, ACTIVE},
    {INTERRUPT_HINT_MUTE, MUTED}
};

static const map<InterruptHint, InterruptStage> HINT_STAGE_MAP = {
    {INTERRUPT_HINT_PAUSE, INTERRUPT_STAGE_PAUSED},
    {INTERRUPT_HINT_DUCK, INTERRUPT_STAGE_DUCK_BEGIN},
    {INTERRUPT_HINT_STOP, INTERRUPT_STAGE_STOPPED},
    {INTERRUPT_HINT_RESUME, INTERRUPT_STAGE_RESUMED},
    {INTERRUPT_HINT_UNDUCK, INTERRUPT_STAGE_DUCK_END}
};

AudioScene GetAudioSceneFromAudioInterrupt(const AudioInterrupt &audioInterrupt)
{
    if (audioInterrupt.isCallWaitingTone) {
        return AUDIO_SCENE_CALL_WAITING_TONE;
    }
    if (audioInterrupt.audioFocusType.streamType == STREAM_RING) {
        return AUDIO_SCENE_RINGING;
    } else if (AudioInterruptUtils::IsInterPhoneInterrupt(audioInterrupt)) {
        return AUDIO_SCENE_PHONE_CALL;
    } else if (audioInterrupt.audioFocusType.streamType == STREAM_VOICE_CALL ||
               audioInterrupt.audioFocusType.streamType == STREAM_VOICE_COMMUNICATION) {
        AudioScene scene = (audioInterrupt.streamUsage == STREAM_USAGE_VOICE_MODEM_COMMUNICATION ||
                audioInterrupt.streamUsage == STREAM_USAGE_VOICE_TRANSFER_COMMUNICATION) ?
            AUDIO_SCENE_PHONE_CALL : AUDIO_SCENE_PHONE_CHAT;
        return scene;
    } else if (audioInterrupt.audioFocusType.streamType == STREAM_VOICE_RING) {
        return AUDIO_SCENE_VOICE_RINGING;
    }
    return AUDIO_SCENE_DEFAULT;
}

class RefreshAudioSceneAction : public AsyncActionHandler::AsyncAction {
public:
    explicit RefreshAudioSceneAction(std::shared_ptr<AudioInterruptService> service, const int32_t zoneId)
        : service_(service), zoneId_(zoneId)
    {}

    void Exec() override
    {
        if (service_ == nullptr) {
            return;
        }
        service_->RefreshAudioSceneAfterDelay(zoneId_);
    }

private:
    std::shared_ptr<AudioInterruptService> service_;
    const int32_t zoneId_;
};

static const std::unordered_map<const AudioScene, const int32_t> SCENE_PRIORITY = {
    // from high to low
    {AUDIO_SCENE_PHONE_CALL, 6},
    {AUDIO_SCENE_VOICE_RINGING, 5},
    {AUDIO_SCENE_PHONE_CHAT, 4},
    {AUDIO_SCENE_RINGING, 3},
    {AUDIO_SCENE_CALL_WAITING_TONE, 2},
    {AUDIO_SCENE_DEFAULT, 1}
};

static const unordered_map<AudioStreamType, int32_t> DEFAULT_STREAM_PRIORITY = {
    {STREAM_VOICE_CALL, 0},
    {STREAM_VOICE_CALL_ASSISTANT, 0},
    {STREAM_VOICE_COMMUNICATION, 0},
    {STREAM_VOICE_MESSAGE, 1},
    {STREAM_VOICE_ASSISTANT_SYSTEM, 2},
    {STREAM_VOICE_ASSISTANT, 3},
    {STREAM_RING, 4},
    {STREAM_VOICE_RING, 4},
    {STREAM_ALARM, 5},
    {STREAM_ANNOUNCEMENT, 5},
    {STREAM_EMERGENCY, 5},
    {STREAM_NAVIGATION, 6},
    {STREAM_MUSIC, 7},
    {STREAM_MOVIE, 7},
    {STREAM_SPEECH, 7},
    {STREAM_GAME, 7},
    // Notification volume is not expected to be adjusted by volume keys.
    {STREAM_DTMF, STREAM_DEFAULT_PRIORITY},
    {STREAM_SYSTEM, STREAM_DEFAULT_PRIORITY},
    {STREAM_SYSTEM_ENFORCED, STREAM_DEFAULT_PRIORITY},
    {STREAM_NOTIFICATION, STREAM_DEFAULT_PRIORITY},
};

inline int32_t GetAudioScenePriority(const AudioScene audioScene)
{
    if (SCENE_PRIORITY.count(audioScene) == 0) {
        return SCENE_PRIORITY.at(AUDIO_SCENE_DEFAULT);
    }
    return SCENE_PRIORITY.at(audioScene);
}

AudioInterruptService::AudioInterruptService()
    : sessionService_(OHOS::Singleton<AudioSessionService>::GetInstance()),
    streamCollector_(AudioStreamCollector::GetAudioStreamCollector())
{
    zoneManager_.InitService(this);
}

AudioInterruptService::~AudioInterruptService()
{
    if (stopFuture_.valid()) {
        stopFuture_.wait();
    }
    AUDIO_ERR_LOG("should not happen");
}

void AudioInterruptService::Init(sptr<AudioPolicyServer> server)
{
    std::lock_guard<std::mutex> lock(mutex_);

    // load configuration
    std::unique_ptr<AudioFocusParser> parser = make_unique<AudioFocusParser>();
    int32_t ret = parser->LoadConfig(focusCfgMap_);
    server->RecordBootStateTime(AudioPolicyServerBootState::LOAD_AUDIO_INTERRUPT_POLICY_CONFIG,
        ClockTime::GetCurMilli());
    if (ret != SUCCESS) {
        WriteServiceStartupError();
    }
    CHECK_AND_RETURN_LOG(!ret, "load fail");

    AUDIO_DEBUG_LOG("configuration loaded. mapSize: %{public}zu", focusCfgMap_.size());

    policyServer_ = server;
    clientOnFocus_ = 0;
    focussedAudioInterruptInfo_ = nullptr;
    AudioZoneContext context;

    zoneManager_.CreateAudioInterruptZone(ZONEID_DEFAULT, context, false);

    dfxCollector_ = std::make_unique<AudioInterruptDfxCollector>();
    interruptCustom_ = std::make_unique<AudioInterruptCustom>();
    interruptDfx_ = std::make_shared<AudioInterruptDfx>();
    interruptStrategy_ = std::make_unique<AudioInterruptStrategy>();

    volumeTypePriorities_ = DEFAULT_STREAM_PRIORITY;
}

void AudioInterruptService::SetAsyncActionHandler(std::shared_ptr<AsyncActionHandler> &handler)
{
    asyncHandler_ = handler;
}

const sptr<IStandardAudioService> AudioInterruptService::GetAudioServerProxy()
{
    lock_guard<mutex> lock(audioServerProxyMutex_);

    if (g_adProxy == nullptr) {
        auto samgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
        CHECK_AND_RETURN_RET_LOG(samgr != nullptr, nullptr, "Get samgr failed.");

        sptr<IRemoteObject> object = samgr->GetSystemAbility(AUDIO_DISTRIBUTED_SERVICE_ID);
        CHECK_AND_RETURN_RET_LOG(object != nullptr, nullptr,
            "audio service remote object is NULL.");

        g_adProxy = iface_cast<IStandardAudioService>(object);
        CHECK_AND_RETURN_RET_LOG(g_adProxy != nullptr, nullptr,
            "init g_adProxy is NULL.");
    }
    const sptr<IStandardAudioService> gsp = g_adProxy;
    return gsp;
}

void AudioInterruptService::OnSessionTimeout(const int32_t pid)
{
    AUDIO_INFO_LOG("OnSessionTimeout pid %{public}d", pid);
    AudioXCollie audioXCollie("AudioInterruptService::OnSessionTimeout", INTERRUPT_SERVICE_TIMEOUT,
        [](void *) {
            AUDIO_ERR_LOG("OnSessionTimeout timeout");
        }, nullptr, AUDIO_XCOLLIE_FLAG_LOG | AUDIO_XCOLLIE_FLAG_RECOVERY);
    std::lock_guard<std::mutex> lock(mutex_);
    HandleSessionTimeOutEvent(pid);
}

int32_t AudioInterruptService::GetAudioSessionZoneidByPid(const int32_t pid)
{
    for (const auto &zonePair : zonesMap_) {
        CHECK_AND_CONTINUE(zonePair.second != nullptr);
        for (const auto &audioFocusPair : zonePair.second->audioFocusInfoList) {
            if ((audioFocusPair.first.pid == pid) && (audioFocusPair.first.isAudioSessionInterrupt)) {
                return zonePair.second->zoneId;
            }
        }
    }
    HILOG_COMM_ERROR("[GetAudioSessionZoneidByPid]get audio session zoneid by pid failed!");
    return ZONEID_INVALID;
}

void AudioInterruptService::HandleSessionTimeOutEvent(const int32_t pid)
{
    int32_t zoneId = GetAudioSessionZoneidByPid(pid);
    if (zoneId != ZONEID_INVALID) {
        // If there is a fake interrupt, it needs to be deactivated.
        DeactivateAudioSessionFakeInterruptInternal(zoneId, pid, true);
        if (handler_ != nullptr) {
            // duckVolume = -1.0f, means timeout stop
            InterruptEventInternal interruptEvent {INTERRUPT_TYPE_BEGIN, INTERRUPT_FORCE, INTERRUPT_HINT_STOP, -1.0f};
            AudioInterrupt audioInterrupt;
            audioInterrupt.pid = pid;
            handler_->SendInterruptEventCallbackForAudioSession(interruptEvent, audioInterrupt);
        }
    }

    WriteSessionTimeoutDfxEvent(pid);
    RemovePlaceholderInterruptForSession(pid, true);

    AudioSessionDeactiveEvent deactiveEvent;
    deactiveEvent.deactiveReason = AudioSessionDeactiveReason::TIMEOUT;
    std::pair<int32_t, AudioSessionDeactiveEvent> sessionDeactivePair = {pid, deactiveEvent};
    if (handler_ != nullptr) {
        AUDIO_INFO_LOG("AudioSessionService::handler_ is not null. Send event!");
        handler_->SendAudioSessionDeactiveCallback(sessionDeactivePair);
    }
}

void AudioInterruptService::WriteCallSessionEvent(int32_t strategyValue)
{
    auto uid = IPCSkeleton::GetCallingAppUid();
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::ModuleId::AUDIO, Media::MediaMonitor::EventId::HAP_CALL_AUDIO_SESSION,
        Media::MediaMonitor::EventType::FREQUENCY_AGGREGATION_EVENT);
    bean->Add("CLIENT_UID", static_cast<int32_t>(uid));
    bean->Add("SYSTEMHAP_SET_FOCUSSTRATEGY", strategyValue);
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

void AudioInterruptService::ActivateAudioSessionErrorEvent(const int32_t zoneId,
    const int32_t callerPid, bool isActivated)
{
    if (isActivated) {
        return;
    }
    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_CALL_FUNC_RETURN_LOG((itZone != zonesMap_.end()) && (itZone->second != nullptr),
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_QUERY_NULL_POINTER, "can not find zone", false),
        "can not find zone");
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList = itZone->second->audioFocusInfoList;

    if (interruptDfx_ != nullptr) {
        interruptDfx_->ActivateAudioSessionErrorEvent(audioFocusInfoList, callerPid);
    }
}

void AudioInterruptService::AddStreamByPid(const int32_t callerPid, const std::vector<AudioInterrupt> &streamsInSession)
{
    auto streamSize = streamsInDeactivateAudioSession_.size() + streamsInSession.size();
    CHECK_AND_RETURN_LOG(streamSize < MAX_STREAMS_IN_DEACTIVATE_SESSION, "streamSize too big");

    std::copy_if(streamsInSession.begin(), streamsInSession.end(), std::back_inserter(streamsInDeactivateAudioSession_),
        [callerPid](const AudioInterrupt &item) { return item.pid == callerPid; });
}
 
void AudioInterruptService::RemoveStreamByPid(const int32_t callerPid)
{
    streamsInDeactivateAudioSession_.erase(std::remove_if(streamsInDeactivateAudioSession_.begin(),
        streamsInDeactivateAudioSession_.end(), [callerPid](const AudioInterrupt &item) {
            return item.pid == callerPid;
        }), streamsInDeactivateAudioSession_.end());
}

void AudioInterruptService::DeactivateAudioSessionErrorEvent(const int32_t callerPid)
{
    if (interruptDfx_ != nullptr) {
        interruptDfx_->DeactivateAudioSessionErrorEvent(streamsInDeactivateAudioSession_, callerPid);
    }
    RemoveStreamByPid(callerPid);
}

void AudioInterruptService::RecordSilentWithPauseStrategyEvent(const AudioInterrupt &incomingInterrupt,
    const AudioInterrupt &activeInterrupt, const AudioFocusEntry &focusEntry)
{
    AudioConcurrencyMode concurrencyMode = sessionService_.GetSessionStrategy(incomingInterrupt.pid);
    if (concurrencyMode == AudioConcurrencyMode::PAUSE_OTHERS &&
        incomingInterrupt.sessionStrategy.concurrencyMode == AudioConcurrencyMode::SILENT &&
        interruptDfx_ != nullptr)  {
            interruptDfx_->RecordSilentWithPauseStrategyEvent(incomingInterrupt, activeInterrupt, focusEntry);
        }
}

void AudioInterruptService::RecordNavWithPauseStrategyEvent(const AudioInterrupt &audioInterrupt)
{
    if (audioInterrupt.audioFocusType.streamType != STREAM_NAVIGATION || interruptDfx_ == nullptr) {
        return;
    }
    AudioConcurrencyMode mode = audioInterrupt.sessionStrategy.concurrencyMode;
    if (IsIndependentStrategyValid(audioInterrupt)) {
        mode = audioInterrupt.independentStrategy.concurrencyMode;
    } else if (sessionService_.IsAudioSessionActivated(audioInterrupt.pid)) {
        mode = sessionService_.GetSessionStrategy(audioInterrupt.pid);
    }
    if (mode == AudioConcurrencyMode::PAUSE_OTHERS) {
        interruptDfx_->RecordNavWithPauseStrategyEvent(audioInterrupt);
    }
}

void AudioInterruptService::AddInterruptErrorEvent(const int32_t zoneId, const AudioInterrupt &audioInterrupt)
{
    bool isRecord = audioInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID;
    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_CALL_FUNC_RETURN_LOG((itZone != zonesMap_.end()) && (itZone->second != nullptr),
        StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
            isRecord ? RECORD_INTERRUPT_QUERY_NULL_POINTER : INTERRUPT_QUERY_NULL_POINTER,
            "can not find zone", false),
        "can not find zone");
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList = itZone->second->audioFocusInfoList;
    int32_t callerPid = audioInterrupt.pid;
    auto isPresent = [callerPid] (const std::pair<AudioInterrupt, AudioFocuState> &pair) {
        return pair.first.pid == callerPid && pair.first.isAudioSessionInterrupt;
    };
    auto iter = std::find_if(audioFocusInfoList.begin(), audioFocusInfoList.end(), isPresent);
    if (iter != audioFocusInfoList.end() && interruptDfx_ != nullptr) {
        interruptDfx_->AddInterruptErrorEvent(audioInterrupt, callerPid);
    }
}

AudioInterruptResult AudioInterruptService::ActivateAudioSession(const int32_t zoneId, const int32_t callerPid,
    const AudioSessionStrategy &strategy, const bool isStandalone, const bool stateChangeCallbackFlag,
    int32_t callerUid, bool isMediaPrivacyDevice)
{
    AudioXCollie audioXCollie("AudioInterruptService::ActivateAudioSession", INTERRUPT_SERVICE_TIMEOUT,
        [](void *) {
            AUDIO_ERR_LOG("ActivateAudioSession timeout");
        }, nullptr, AUDIO_XCOLLIE_FLAG_LOG | AUDIO_XCOLLIE_FLAG_RECOVERY);
    std::lock_guard<std::mutex> lock(mutex_);
    AudioInterruptResult result;
    bool isActivated = sessionService_.IsAudioSessionActivated(callerPid);
    result.retCode = sessionService_.ActivateAudioSession(callerPid, strategy, stateChangeCallbackFlag, callerUid);
    if (result.retCode != SUCCESS) {
        HILOG_COMM_ERROR("[ActivateAudioSession]Failed to activate audio session for pid %{public}d!", callerPid);
        StreamDfxManager::GetInstance().SendAudioErrorEvent(callerUid,
            SESSION_START_OPERATION_FAILED, "Failed to activate audio session", false);
        return result;
    }
    if (!isActivated) {
        AUDIO_INFO_LOG("The audio session is activated for the first time. Add active streams");
        AddActiveInterruptToSession(callerPid);
    }

    if (PermissionUtil::VerifySystemPermission()) {
        sessionService_.MarkSystemApp(callerPid);
        WriteCallSessionEvent(static_cast<int32_t>(strategy.concurrencyMode));
    }

    bool updateScene = false;
    // audio sesssion v2
    if (sessionService_.IsAudioSessionFocusMode(callerPid)) {
        AUDIO_INFO_LOG("Enter audio session v2 focus mode, pid = %{public}d, strategy = %{public}d",
            callerPid, static_cast<int32_t>(strategy.concurrencyMode));
        CHECK_AND_RETURN_RET_LOG(!isStandalone, result, "Current audio session focus mode is Standalone and return");
        ActivateAudioSessionErrorEvent(zoneId, callerPid, isActivated);
        result.retCode = ProcessFocusEntryForAudioSession(zoneId, callerPid, updateScene, isMediaPrivacyDevice);
        if (result.retCode != SUCCESS) {
            AUDIO_INFO_LOG(
                "Process focus for AudioSession, pid: %{public}d, result: %{public}d, updateScene: %{public}d",
                callerPid, result.retCode, updateScene);
            StreamDfxManager::GetInstance().SendAudioErrorEvent(callerUid,
                SESSION_FOCUS_EVENT_OPERATION_FAILED, "ProcessFocusEntryForAudioSession failed", false);
            return result;
        }
    // audio session v1
    } else {
        if (sessionService_.IsSystemApp(callerPid)) {
            AUDIO_INFO_LOG("Enter audio session v1 mode, pid = %{public}d, strategy = %{public}d",
                callerPid, static_cast<int32_t>(strategy.concurrencyMode));
            ReactivateAudioInterrupts(zoneId, callerPid, updateScene, isMediaPrivacyDevice);
        }
    }

    if (updateScene) {
        UpdateAudioSceneForResult(result);
    }

    return result;
}

int32_t AudioInterruptService::SetAudioSessionScene(int32_t callerPid, AudioSessionScene scene, int32_t callerUid)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return sessionService_.SetAudioSessionScene(callerPid, scene, callerUid);
}

void AudioInterruptService::AddActiveInterruptToSession(const int32_t callerPid)
{
    if (!sessionService_.IsAudioSessionActivated(callerPid)) {
        HILOG_COMM_ERROR("[AddActiveInterruptToSession]The audio session for pid %{public}d "
            "is not active!", callerPid);
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_QUERY_ILLEGAL_STATE, "The audio session is not active", false);
        return;
    }

    std::vector<int32_t> zoneIds = zoneManager_.FindAudioZonesByPid(callerPid);
    for (const auto zoneId : zoneIds) {
        auto itZone = zonesMap_.find(zoneId);
        if (itZone == zonesMap_.end() || itZone->second == nullptr) {
            HILOG_COMM_ERROR("[AddActiveInterruptToSession]can not find zoneid");
            continue;
        }
        std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
        audioFocusInfoList = itZone->second->audioFocusInfoList;
        for (auto iterActive = audioFocusInfoList.begin(); iterActive != audioFocusInfoList.end(); ++iterActive) {
            CHECK_AND_CONTINUE((iterActive->first).pid == callerPid);
            sessionService_.AddStreamInfo(*iterActive);
        }
    }
}

std::vector<int32_t> AudioInterruptService::FindAudioZonesByPid(int32_t pid)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return zoneManager_.FindAudioZonesByPid(pid);
}

int32_t AudioInterruptService::DeactivateAudioSession(const int32_t zoneId, const int32_t callerPid,
    std::function<void()> onFakeInterruptDeactivate, bool isMediaPrivacyDevice)
{
    AudioXCollie audioXCollie("AudioInterruptService::DeactivateAudioSession", INTERRUPT_SERVICE_TIMEOUT,
        [](void *) {
            AUDIO_ERR_LOG("DeactivateAudioSession timeout");
        }, nullptr, AUDIO_XCOLLIE_FLAG_LOG | AUDIO_XCOLLIE_FLAG_RECOVERY);
    std::unique_lock<std::mutex> lock(mutex_);

    // audio session v2
    if (HasAudioSessionFakeInterrupt(zoneId, callerPid)) {
        bool registerCallbackFlag = false;
        bool activatedRegisterCallbackFlag = false;
        sessionService_.GetStateChangeCallbackFlag(callerPid, registerCallbackFlag, activatedRegisterCallbackFlag);
        if (!registerCallbackFlag) {
            AudioSessionStateChangeCallbackEvent(zoneId, callerPid, TYPE_AUDIOSESSION_NOT_LISTENING_STATE_CHANGE);
        }
        if (registerCallbackFlag && activatedRegisterCallbackFlag) {
            AudioSessionStateChangeCallbackEvent(zoneId, callerPid, TYPE_AUDIOSESSION_ACTIVATED_LISTENING_STATE_CHANGE);
        }

        const auto &streamsInSessionPair = sessionService_.GetStreams(callerPid);
        std::vector<AudioInterrupt> streamsInSession;
        for (const auto &[stream, state] : streamsInSessionPair) {
            streamsInSession.push_back(stream);
        }
        if (streamsInSession.size() > 0) {
            // Wait for the streams managed by session to stop
            DelayToDeactivateStreamsInAudioSession(zoneId, callerPid, streamsInSession, onFakeInterruptDeactivate,
                isMediaPrivacyDevice);
        } else {
            // If there is a fake interrupt, it needs to be deactivated.
            DeactivateAudioSessionFakeInterruptInternal(zoneId, callerPid, false, isMediaPrivacyDevice);
        }
    }

    int32_t result = sessionService_.DeactivateAudioSession(callerPid);
    if (result != SUCCESS) {
        AUDIO_INFO_LOG("Failed to deactivate audio session for pid %{public}d, result %{public}d", callerPid, result);
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_STOP_OPERATION_FAILED, "Failed to deactivate audio session", false);
        return result;
    }

    RemovePlaceholderInterruptForSession(callerPid, false, isMediaPrivacyDevice);

    return SUCCESS;
}

void AudioInterruptService::AudioSessionStateChangeCallbackEvent(const int32_t zoneId, const int32_t callerPid,
    const InterruptErrorCode interruptErrorCode)
{
    AudioInterrupt audioInterrupt;
    int32_t ret = FindAudioInterruptByPid(zoneId, callerPid, audioInterrupt);
    CHECK_AND_CALL_FUNC_RETURN(ret == SUCCESS,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_CALLBACK_NULL_POINTER, "FindAudioInterruptByPid failed", false));
    StreamUsage streamUsage = sessionService_.GetAudioSessionStreamUsage(callerPid);
    if (interruptDfx_ != nullptr) {
        interruptDfx_->HandleStateChangeCallbackEvent(streamUsage, audioInterrupt.uid, interruptErrorCode);
    }
}

int32_t AudioInterruptService::FindAudioInterruptByPid(const int32_t zoneId, const int32_t callerPid,
    AudioInterrupt &audioInterrupt)
{
    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_CALL_FUNC_RETURN_RET((itZone != zonesMap_.end()) && (itZone->second != nullptr), ERROR,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_QUERY_NULL_POINTER, "can not find zone", false));
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
    audioFocusInfoList = itZone->second->audioFocusInfoList;
    for (auto iter = audioFocusInfoList.begin(); iter != audioFocusInfoList.end(); ++iter) {
        CHECK_AND_CONTINUE(iter->first.pid == callerPid);
        audioInterrupt = iter->first;
        return SUCCESS;
    }
    StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
        SESSION_QUERY_OPERATION_FAILED, "can not find interrupt by pid", false);
    return ERROR;
}

void AudioInterruptService::DelayToDeactivateStreamsInAudioSession(
    const int32_t zoneId, const int32_t callerPid, const std::vector<AudioInterrupt> &streamsInSession,
    std::function<void()> onFakeInterruptDeactivate, bool isMediaPrivacyDevice)
{
    AddStreamByPid(callerPid, streamsInSession);
    auto audioInterruptService = shared_from_this();
    auto deactivateTask = [audioInterruptService, zoneId, callerPid, streamsInSession, onFakeInterruptDeactivate,
        isMediaPrivacyDevice] {
        if (audioInterruptService == nullptr) {
            StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
                SESSION_STOP_NULL_POINTER, "audioInterruptService is nullptr", false);
            return;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
        int32_t ret = audioInterruptService->DeactivateStreamsInAudioSession(zoneId, callerPid, streamsInSession);
        if (ret != SUCCESS) {
            HILOG_COMM_ERROR("[DelayToDeactivateStreamsInAudioSession]Deactivate streams in audio session failed, "
                "pid %{public}d", callerPid);
            StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
                SESSION_STOP_OPERATION_FAILED, "Deactivate streams in audio session failed", false);
            return;
        }
        // Sleep for 50 milliseconds to allow streams in the session to stop.
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        // Before deactivating the fake interrupt, all stream interrupts within the session must be stopped.
        audioInterruptService->DeactivateAudioSessionFakeInterrupt(zoneId, callerPid, isMediaPrivacyDevice);
        if (onFakeInterruptDeactivate) {
            onFakeInterruptDeactivate();
        }
    };

    std::thread(deactivateTask).detach();
    AUDIO_INFO_LOG("Started deactivation thread for pid %{public}d with 1s delay", callerPid);
}

int32_t AudioInterruptService::DeactivateStreamsInAudioSession(
    const int32_t zoneId, const int32_t callerPid, const std::vector<AudioInterrupt> &streamsInSession)
{
    std::lock_guard<std::mutex> lock(mutex_);

    // If the audio session is reactivated, there is no need to clean up the session resources.
    if (sessionService_.IsAudioSessionActivated(callerPid)) {
        HILOG_COMM_ERROR("[DeactivateStreamsInAudioSession]Session is reactivated, no need to deactivate "
            "interrupt, pid %{public}d", callerPid);
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_STOP_ILLEGAL_STATE, "Session is reactivated, no need to deactivate interrupt", false);
        RemoveStreamByPid(callerPid);
        return ERROR;
    }

    DeactivateAudioSessionErrorEvent(callerPid);
    // If the application deactivates a session, the streams managed by session needs to be stoped.
    // and be unmuted if the session is muted.
    if (handler_ != nullptr) {
        AUDIO_INFO_LOG("Send InterruptCallbackEvent to all streams for pid %{public}d", callerPid);
        InterruptEventInternal stopInterruptEvent {INTERRUPT_TYPE_BEGIN, INTERRUPT_FORCE, INTERRUPT_HINT_STOP, 1.0f};
        InterruptEventInternal unmuteInterruptEvent {INTERRUPT_TYPE_END, INTERRUPT_FORCE, INTERRUPT_HINT_UNMUTE, 1.0f};
        bool sessionIsMuted = false;
        auto itZone = zonesMap_.find(zoneId);
        CHECK_AND_CALL_FUNC_RETURN_RET_LOG((itZone != zonesMap_.end()) && (itZone->second != nullptr), ERROR,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
                SESSION_STOP_NULL_POINTER, "can not find zone", false),
            "can not find zone");
        std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList = itZone->second->audioFocusInfoList;
        auto isPresent = [callerPid] (const std::pair<AudioInterrupt, AudioFocuState> &pair) {
            return pair.first.pid == callerPid && pair.first.isAudioSessionInterrupt;
        };
        auto iter = std::find_if(audioFocusInfoList.begin(), audioFocusInfoList.end(), isPresent);
        if (iter != audioFocusInfoList.end() && iter->second == MUTED) {
            AUDIO_INFO_LOG("Need to unmute all streams for pid %{public}d", callerPid);
            sessionIsMuted = true;
        }

        for (auto &it : streamsInSession) {
            handler_->SendInterruptEventWithStreamIdCallback(stopInterruptEvent, it.streamId);
            if (sessionIsMuted) {
                SendInterruptEventCallback(unmuteInterruptEvent, it.streamId, it);
            }
        }
    }

    return SUCCESS;
}

// Deactivate session when fake focus is stopped.
void AudioInterruptService::DeactivateAudioSessionInFakeFocusMode(const int32_t pid, InterruptHint hintType)
{
    /*
    Both stop and resume will delete the fake focus, so, need to deactivate audio session,
    but only stop needs to trigger a callback to the streams managed by audio session.
    */
    const auto &streamsInSessionPair = sessionService_.GetStreams(pid);
    if (handler_ != nullptr && hintType == INTERRUPT_HINT_STOP) {
        AUDIO_INFO_LOG("Send InterruptCallbackEvent to all streams for pid %{public}d", pid);
        InterruptEventInternal interruptEvent {INTERRUPT_TYPE_BEGIN, INTERRUPT_FORCE, INTERRUPT_HINT_STOP, 1.0f};
        for (const auto &[stream, state] : streamsInSessionPair) {
            handler_->SendInterruptEventWithStreamIdCallback(interruptEvent, stream.streamId);
        }
    }

    int32_t result = sessionService_.DeactivateAudioSession(pid);
    if (result != SUCCESS) {
        AUDIO_INFO_LOG("Failed to deactivate audio session for pid %{public}d, result %{public}d", pid, result);
        return;
    }

    RemovePlaceholderInterruptForSession(pid);

    AudioSessionDeactiveEvent deactiveEvent;
    deactiveEvent.deactiveReason = AudioSessionDeactiveReason::LOW_PRIORITY;
    std::pair<int32_t, AudioSessionDeactiveEvent> sessionDeactivePair = {pid, deactiveEvent};
    if (handler_ != nullptr && hintType == INTERRUPT_HINT_STOP) {
        AUDIO_INFO_LOG("AudioSessionService::handler_ is not null. Send event!");
        handler_->SendAudioSessionDeactiveCallback(sessionDeactivePair);
    }
}

void AudioInterruptService::DeactivateAudioSessionFakeInterruptInternal(
    const int32_t zoneId, const int32_t callerPid, bool isSessionTimeout, bool isMediaPrivacyDevice)
{
    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_CALL_FUNC_RETURN_LOG((itZone != zonesMap_.end()) && (itZone->second != nullptr),
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_STOP_NULL_POINTER, "can not find zone", false),
        "can not find zone");
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList = itZone->second->audioFocusInfoList;

    auto isPresent = [callerPid] (const std::pair<AudioInterrupt, AudioFocuState> &pair) {
        return pair.first.pid == callerPid && pair.first.isAudioSessionInterrupt;
    };
    auto iter = std::find_if(audioFocusInfoList.begin(), audioFocusInfoList.end(), isPresent);
    if (iter == audioFocusInfoList.end()) {
        AUDIO_INFO_LOG("Can not find audio session fake interrupt for pid %{public}d", callerPid);
        return;
    }

    DeactivateAudioInterruptInternal(zoneId, iter->first, isSessionTimeout, isMediaPrivacyDevice);
}

void AudioInterruptService::DeactivateAudioSessionFakeInterrupt(const int32_t zoneId, const int32_t callerPid,
    bool isMediaPrivacyDevice)
{
    std::lock_guard<std::mutex> lock(mutex_);
    DeactivateAudioSessionFakeInterruptInternal(zoneId, callerPid, false, isMediaPrivacyDevice);
}

bool AudioInterruptService::HasAudioSessionFakeInterrupt(const int32_t zoneId, const int32_t callerPid)
{
    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG((itZone != zonesMap_.end()) && (itZone->second != nullptr), false,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_QUERY_NULL_POINTER, "can not find zone", false),
        "can not find zone");
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList = itZone->second->audioFocusInfoList;

    auto isPresent = [callerPid] (const std::pair<AudioInterrupt, AudioFocuState> &pair) {
        return pair.first.pid == callerPid && pair.first.isAudioSessionInterrupt;
    };
    auto iter = std::find_if(audioFocusInfoList.begin(), audioFocusInfoList.end(), isPresent);
    return iter != audioFocusInfoList.end();
}

void AudioInterruptService::RemovePlaceholderInterruptForSession(const int32_t callerPid, bool isSessionTimeout,
    bool isMediaPrivacyDevice)
{
    if (sessionService_.IsAudioSessionActivated(callerPid)) {
        HILOG_COMM_ERROR("[RemovePlaceholderInterruptForSession]The audio session for pid %{public}d is still active!",
            callerPid);
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_STOP_ILLEGAL_STATE, "The audio session is still active", false);
        return;
    }

    std::vector<int32_t> zoneIds = zoneManager_.FindAudioZonesByPid(callerPid);
    for (const auto zoneId : zoneIds) {
        auto itZone = zonesMap_.find(zoneId);
        if (itZone == zonesMap_.end() || itZone->second == nullptr) {
            HILOG_COMM_ERROR("[RemovePlaceholderInterruptForSession]can not find zoneid");
            continue;
        }
        std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
        audioFocusInfoList = itZone->second->audioFocusInfoList;
        for (auto iter = audioFocusInfoList.begin(); iter != audioFocusInfoList.end(); ++iter) {
            CHECK_AND_CONTINUE(iter->first.pid == callerPid && iter->second == PLACEHOLDER);
            AudioInterrupt placeholder = iter->first;
            AUDIO_INFO_LOG("Remove stream id %{public}u (placeholder for pid%{public}d)",
                placeholder.streamId, callerPid);
            DeactivateAudioInterruptInternal(zoneId, placeholder, isSessionTimeout, isMediaPrivacyDevice);
        }
    }
}

bool AudioInterruptService::IsAudioSessionActivated(const int32_t callerPid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return sessionService_.IsAudioSessionActivated(callerPid);
}

bool AudioInterruptService::IsOtherMediaPlaying()
{
    int32_t callerPid = IPCSkeleton::GetCallingPid();
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto &itZone : zonesMap_) {
        CHECK_AND_CONTINUE_LOG(itZone.second != nullptr, "audioInterruptZone is nullptr");
        const auto &audioFocusInfoList = itZone.second->audioFocusInfoList;
        for (auto iter = audioFocusInfoList.begin(); iter != audioFocusInfoList.end(); ++iter) {
            CHECK_AND_CONTINUE(iter->first.pid != callerPid);
            if (!IsAudioStreamActive(iter->second)) {
                continue;
            }
            if (iter->first.audioFocusType.streamType == AudioStreamType::STREAM_MUSIC ||
                iter->first.audioFocusType.streamType == AudioStreamType::STREAM_MOVIE ||
                iter->first.audioFocusType.streamType == AudioStreamType::STREAM_GAME ||
                iter->first.audioFocusType.streamType == AudioStreamType::STREAM_SPEECH) {
                RETURN_RET_IF(CheckPlaying(iter->first), true);
            }
        }
    }
    return false;
}

bool AudioInterruptService::CheckPlaying(const AudioInterrupt &audioInterrupt)
{
    if (audioInterrupt.isAudioSessionInterrupt) {
        const auto &sessionStreamsPair = sessionService_.GetStreams(audioInterrupt.pid);
        if (sessionStreamsPair.size() == 0) {
            AUDIO_INFO_LOG("existence sessionId:%{public}d, pid:%{public}d",
                audioInterrupt.streamId, audioInterrupt.pid);
            return true;
        }
        for (const auto &[stream, state] : sessionStreamsPair) {
            bool streamBackMute = streamCollector_.GetBackMuteBySessionId(stream.streamId);
            CHECK_AND_CONTINUE(streamBackMute == false);
            AUDIO_INFO_LOG("existence sessionId:%{public}d, pid:%{public}d", stream.streamId, stream.pid);
            return true;
        }
    } else {
        bool backMute = streamCollector_.GetBackMuteBySessionId(audioInterrupt.streamId);
        CHECK_AND_RETURN_RET(backMute == false, false);
        AUDIO_INFO_LOG("existence sessionId:%{public}d, pid:%{public}d", audioInterrupt.streamId, audioInterrupt.pid);
        return true;
    }
    return false;
}

bool AudioInterruptService::IsCanMixInterrupt(const AudioInterrupt &incomingInterrupt,
    const AudioInterrupt &activeInterrupt)
{
    if (sessionService_.IsSystemAppWithMixStrategy(incomingInterrupt) ||
        sessionService_.IsSystemAppWithMixStrategy(activeInterrupt)) {
        AUDIO_INFO_LOG("System app can mix with others anyway, incomingPid: %{public}d, activePid: %{public}d",
            incomingInterrupt.pid, activeInterrupt.pid);
        return true;
    }

    if (incomingInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID &&
        (activeInterrupt.audioFocusType.streamType == STREAM_VOICE_CALL ||
        activeInterrupt.audioFocusType.streamType == STREAM_VOICE_COMMUNICATION)) {
        AUDIO_INFO_LOG("The capturer can not mix with voice call");
        return false;
    }
    if ((incomingInterrupt.audioFocusType.streamType == STREAM_VOICE_CALL ||
        incomingInterrupt.audioFocusType.streamType == STREAM_VOICE_COMMUNICATION) &&
        activeInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID) {
        AUDIO_INFO_LOG("The voice call can not mix with capturer");
        return false;
    }
    if (incomingInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID &&
        activeInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID) {
        AUDIO_INFO_LOG("The capturer can not mix with another capturer");
        return false;
    }
    return true;
}

bool AudioInterruptService::CanMixForSession(const AudioInterrupt &incomingInterrupt,
    const AudioInterrupt &activeInterrupt, const AudioFocusEntry &focusEntry)
{
    if (sessionService_.IsSystemAppWithMixStrategy(incomingInterrupt) ||
        sessionService_.IsSystemAppWithMixStrategy(activeInterrupt)) {
        AUDIO_INFO_LOG("System app can mix with others anyway, incomingPid: %{public}d, activePid: %{public}d",
            incomingInterrupt.pid, activeInterrupt.pid);
        return true;
    }

    if (focusEntry.isReject &&
        incomingInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID) {
        // The incoming stream is a capturer and the default policy is deny incoming.
        AUDIO_INFO_LOG("The incoming audio capturer should be denied!");
        return false;
    }
    if (!IsCanMixInterrupt(incomingInterrupt, activeInterrupt)) {
        AUDIO_INFO_LOG("Two Stream Cannot Mix! incoming=%{public}d, active=%{public}d",
            incomingInterrupt.audioFocusType.streamType, activeInterrupt.audioFocusType.streamType);
        return false;
    }
    if (incomingInterrupt.audioFocusType.streamType == STREAM_INTERNAL_FORCE_STOP ||
        activeInterrupt.audioFocusType.streamType == STREAM_INTERNAL_FORCE_STOP) {
        AUDIO_INFO_LOG("STREAM_INTERNAL_FORCE_STOP! incomingInterrupt=%{public}d, activeInterrupt=%{public}d",
            incomingInterrupt.audioFocusType.streamType, activeInterrupt.audioFocusType.streamType);
        return false;
    }
    bool result = false;
    result = CanMixForIncomingSession(incomingInterrupt, activeInterrupt, focusEntry);
    if (result) {
        AUDIO_INFO_LOG("Two streams can mix because of the incoming session. incoming %{public}d, active %{public}d",
            incomingInterrupt.audioFocusType.streamType, activeInterrupt.audioFocusType.streamType);
        return result;
    }
    result = CanMixForActiveSession(incomingInterrupt, activeInterrupt, focusEntry);
    if (result) {
        AUDIO_INFO_LOG("Two streams can mix because of the active session. incoming %{public}d, active %{public}d",
            incomingInterrupt.audioFocusType.streamType, activeInterrupt.audioFocusType.streamType);
        return result;
    }
    AUDIO_INFO_LOG("Two streams can not mix. incoming %{public}d, active %{public}d",
        incomingInterrupt.audioFocusType.streamType, activeInterrupt.audioFocusType.streamType);
    return result;
}

bool AudioInterruptService::CanMixForIncomingSession(const AudioInterrupt &incomingInterrupt,
    const AudioInterrupt &activeInterrupt, const AudioFocusEntry &focusEntry)
{
    if (IsIndependentStrategyValid(incomingInterrupt)) {
        auto independentConcurrencyMode = incomingInterrupt.independentStrategy.concurrencyMode;
        if (independentConcurrencyMode != AudioConcurrencyMode::MIX_WITH_OTHERS) {
            AUDIO_INFO_LOG("The independent concurrencyMode mode incoming stream is %{public}d",
                static_cast<int32_t>(independentConcurrencyMode));
            return false;
        }
        if (IsIncomingStreamLowPriority(focusEntry)) {
            bool isSameType = AudioSessionService::IsSameTypeForAudioSession(
                incomingInterrupt.audioFocusType.streamType, activeInterrupt.audioFocusType.streamType);
            AUDIO_INFO_LOG("Incoming stream activates independent MIX strategy and is low priority."
                " isSameType: %{public}d.", isSameType);
            return isSameType;
        }
        AUDIO_INFO_LOG("The independent concurrencyMode mode of incoming stream is MIX_WITH_OTHERS."
            " Skip the interrupt operation");
        return true;
    }
    if (IsIncomingSessionSilent(incomingInterrupt)) return true;
    if (sessionService_.IsAudioSessionActivated(incomingInterrupt.pid)) {
        // The strategy of activated AudioSession is the one with the highest priority.
        AudioConcurrencyMode concurrencyMode = sessionService_.GetSessionStrategy(incomingInterrupt.pid);
        if (concurrencyMode != AudioConcurrencyMode::MIX_WITH_OTHERS) {
            RecordSilentWithPauseStrategyEvent(incomingInterrupt, activeInterrupt, focusEntry);
            AUDIO_INFO_LOG("The concurrency mode of incoming session is %{public}d",
                static_cast<int32_t>(concurrencyMode));
            return false;
        }

        // The concurrencyMode of incoming session is MIX_WITH_OTHERS. Need to check the priority.
        if (IsIncomingStreamLowPriority(focusEntry)) {
            bool isSameType = AudioSessionService::IsSameTypeForAudioSession(
                incomingInterrupt.audioFocusType.streamType, activeInterrupt.audioFocusType.streamType);
            AUDIO_INFO_LOG("The incoming stream is low priority. isSameType: %{public}d.", isSameType);
            return isSameType;
        }
        AUDIO_INFO_LOG("The concurrency mode of incoming session is MIX_WITH_OTHERS. Skip the interrupt operation");
        return true;
    } else {
        // There is no activated AudioSession for incoming stream. Check the strategy of AudioInterrupt.
        if (incomingInterrupt.sessionStrategy.concurrencyMode == AudioConcurrencyMode::MIX_WITH_OTHERS) {
            AUDIO_INFO_LOG("incoming stream is explicitly MIX_WITH_OTHERS");
            if (incomingInterrupt.uid == AUDIO_ID &&
            !(AudioSessionService::IsSameTypeForAudioSession(
                incomingInterrupt.audioFocusType.streamType, activeInterrupt.audioFocusType.streamType)))
                return false;
            return true;
        }
    }
    return false;
}

bool AudioInterruptService::IsIncomingSessionSilent(const AudioInterrupt &incomingInterrupt)
{
    if (incomingInterrupt.sessionStrategy.concurrencyMode == AudioConcurrencyMode::SILENT) {
        AUDIO_INFO_LOG("The concurrency mode is SILENT");
        return true;
    }
    return false;
}

bool AudioInterruptService::CanMixForActiveSession(const AudioInterrupt &incomingInterrupt,
    const AudioInterrupt &activeInterrupt, const AudioFocusEntry &focusEntry)
{
    if (IsIndependentStrategyValid(activeInterrupt)) {
        auto independentConcurrencyMode = activeInterrupt.independentStrategy.concurrencyMode;
        if (independentConcurrencyMode != AudioConcurrencyMode::MIX_WITH_OTHERS) {
            AUDIO_INFO_LOG("The independent concurrencyMode mode active stream is %{public}d",
                static_cast<int32_t>(independentConcurrencyMode));
            return false;
        }
        if (IsActiveStreamLowPriority(focusEntry)) {
            bool isSameType = AudioSessionService::IsSameTypeForAudioSession(
                incomingInterrupt.audioFocusType.streamType, activeInterrupt.audioFocusType.streamType);
            AUDIO_INFO_LOG("Active stream activates independent MIX strategy and is low priority."
                " isSameType: %{public}d.", isSameType);
            return isSameType;
        }
        AUDIO_INFO_LOG("The independent concurrencyMode mode of active stream is MIX_WITH_OTHERS."
            " Skip the interrupt operation");
        return true;
    }
    if (IsIncomingSessionSilent(activeInterrupt)) return true;
    if (sessionService_.IsAudioSessionActivated(activeInterrupt.pid)) {
        // The strategy of activated AudioSession is the one with the highest priority.
        AudioConcurrencyMode concurrencyMode = sessionService_.GetSessionStrategy(activeInterrupt.pid);
        if (concurrencyMode != AudioConcurrencyMode::MIX_WITH_OTHERS) {
            AUDIO_INFO_LOG("The concurrency mode of active session is %{public}d",
                static_cast<int32_t>(concurrencyMode));
            return false;
        }

        // The concurrencyMode of active session is MIX_WITH_OTHERS. Need to check the priority.
        if (IsActiveStreamLowPriority(focusEntry)) {
            bool isSameType = AudioSessionService::IsSameTypeForAudioSession(
                incomingInterrupt.audioFocusType.streamType, activeInterrupt.audioFocusType.streamType);
            AUDIO_INFO_LOG("The active stream is low priority. isSameType: %{public}d.", isSameType);
            return isSameType;
        }
        AUDIO_INFO_LOG("The concurrency mode of active session is MIX_WITH_OTHERS. Skip the interrupt operation");
        return true;
    } else {
        // There is no active AudioSession for active stream. Check the strategy of AudioInterrupt.
        if (activeInterrupt.sessionStrategy.concurrencyMode == AudioConcurrencyMode::MIX_WITH_OTHERS) {
            AUDIO_INFO_LOG("active stream is explicitly MIX_WITH_OTHERS.");
            if (activeInterrupt.uid == AUDIO_ID &&
            !(AudioSessionService::IsSameTypeForAudioSession(
                incomingInterrupt.audioFocusType.streamType, activeInterrupt.audioFocusType.streamType)))
                return false;
            return true;
        }
    }
    return false;
}

bool AudioInterruptService::IsIncomingStreamLowPriority(const AudioFocusEntry &focusEntry)
{
    if (focusEntry.isReject) {
        return true;
    }
    if (focusEntry.actionOn == INCOMING) {
        if (focusEntry.hintType == INTERRUPT_HINT_PAUSE ||
            focusEntry.hintType == INTERRUPT_HINT_STOP ||
            focusEntry.hintType == INTERRUPT_HINT_DUCK ||
            focusEntry.hintType == INTERRUPT_HINT_MUTE) {
            return true;
        }
    }
    return false;
}

bool AudioInterruptService::IsActiveStreamLowPriority(const AudioFocusEntry &focusEntry)
{
    if (focusEntry.actionOn == CURRENT) {
        if (focusEntry.hintType == INTERRUPT_HINT_PAUSE ||
            focusEntry.hintType == INTERRUPT_HINT_STOP ||
            focusEntry.hintType == INTERRUPT_HINT_DUCK ||
            focusEntry.hintType == INTERRUPT_HINT_MUTE) {
            return true;
        }
    }
    return false;
}

void AudioInterruptService::WriteServiceStartupError()
{
    AUTO_CTRACE("SYSEVENT FAULT EVENT AUDIO_SERVICE_STARTUP_ERROR, SERVICE_ID: %d, ERROR_CODE: %d",
        Media::MediaMonitor::AUDIO_POLICY_SERVICE_ID, Media::MediaMonitor::AUDIO_INTERRUPT_SERVER);
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::AUDIO, Media::MediaMonitor::AUDIO_SERVICE_STARTUP_ERROR,
        Media::MediaMonitor::FAULT_EVENT);
    bean->Add("SERVICE_ID", static_cast<int32_t>(Media::MediaMonitor::AUDIO_POLICY_SERVICE_ID));
    bean->Add("ERROR_CODE", static_cast<int32_t>(Media::MediaMonitor::AUDIO_INTERRUPT_SERVER));
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

void AudioInterruptService::AddDumpInfo(std::unordered_map<int32_t, std::shared_ptr<AudioInterruptZone>>
    &audioInterruptZonesMapDump)
{
    std::lock_guard<std::mutex> lock(mutex_);

    for (const auto&[zoneId, audioInterruptZone] : zonesMap_) {
        std::shared_ptr<AudioInterruptZone> zoneDump = make_shared<AudioInterruptZone>();
        zoneDump->zoneId = zoneId;
        for (auto interruptCbInfo : audioInterruptZone->interruptCbsMap) {
            zoneDump->interruptCbStreamIdsMap.insert(interruptCbInfo.first);
        }
        for (auto audioPolicyClientProxyCBInfo : audioInterruptZone->audioPolicyClientProxyCBMap) {
            zoneDump->audioPolicyClientProxyCBClientPidMap.insert(audioPolicyClientProxyCBInfo.first);
        }
        zoneDump->audioFocusInfoList = audioInterruptZone->audioFocusInfoList;
        audioInterruptZonesMapDump[zoneId] = zoneDump;
    }
}

void AudioInterruptService::SetCallbackHandler(std::shared_ptr<AudioPolicyServerHandler> handler)
{
    handler_ = handler;
}

int32_t AudioInterruptService::SetAudioManagerInterruptCallback(const sptr<IRemoteObject> &object)
{
    CHECK_AND_RETURN_RET_LOG(object != nullptr, ERR_INVALID_PARAM,
        "object is nullptr");

    sptr<IStandardAudioPolicyManagerListener> listener = iface_cast<IStandardAudioPolicyManagerListener>(object);
    CHECK_AND_RETURN_RET_LOG(listener != nullptr, ERR_INVALID_PARAM,
        "obj cast failed");

    std::shared_ptr<AudioInterruptCallback> callback = std::make_shared<AudioPolicyManagerListenerCallback>(listener);
    CHECK_AND_RETURN_RET_LOG(callback != nullptr, ERR_INVALID_PARAM,
        "create cb failed");

    int32_t callerPid = IPCSkeleton::GetCallingPid();

    if (handler_ != nullptr) {
        handler_->AddExternInterruptCbsMap(callerPid, callback);
    }

    AUDIO_DEBUG_LOG("for client id %{public}d done", callerPid);

    return SUCCESS;
}

int32_t AudioInterruptService::UnsetAudioManagerInterruptCallback()
{
    int32_t callerPid = IPCSkeleton::GetCallingPid();
    if (handler_ != nullptr) {
        return handler_->RemoveExternInterruptCbsMap(callerPid);
    }

    return SUCCESS;
}

int32_t AudioInterruptService::RequestAudioFocus(const int32_t clientId, const AudioInterrupt &audioInterrupt)
{
    AUDIO_INFO_LOG("in");
    std::lock_guard<std::mutex> lock(mutex_);

    if (clientOnFocus_ == clientId) {
        AUDIO_INFO_LOG("client already has focus");
        NotifyFocusGranted(clientId, audioInterrupt);
        return SUCCESS;
    }

    if (focussedAudioInterruptInfo_ != nullptr) {
        AUDIO_INFO_LOG("Existing stream: %{public}d, incoming stream: %{public}d",
            (focussedAudioInterruptInfo_->audioFocusType).streamType, audioInterrupt.audioFocusType.streamType);
        NotifyFocusAbandoned(clientOnFocus_, *focussedAudioInterruptInfo_);
        AbandonAudioFocusInternal(clientOnFocus_, *focussedAudioInterruptInfo_);
    }

    NotifyFocusGranted(clientId, audioInterrupt);

    return SUCCESS;
}

int32_t AudioInterruptService::AbandonAudioFocus(const int32_t clientId, const AudioInterrupt &audioInterrupt)
{
    AUDIO_INFO_LOG("in");
    std::lock_guard<std::mutex> lock(mutex_);

    return AbandonAudioFocusInternal(clientId, audioInterrupt);
}

int32_t AudioInterruptService::SetAudioInterruptCallback(const int32_t zoneId, const uint32_t streamId,
    const sptr<IRemoteObject> &object, uint32_t uid)
{
    std::lock_guard<std::mutex> lock(mutex_);

    // maybe add check session id validation here

    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(object != nullptr, ERR_INVALID_PARAM,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(uid,
            INTERRUPT_CALLBACK_NULL_POINTER, "object is nullptr", false),
        "object is nullptr");

    sptr<IStandardAudioPolicyManagerListener> listener = iface_cast<IStandardAudioPolicyManagerListener>(object);
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(listener != nullptr, ERR_INVALID_PARAM,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(uid,
            INTERRUPT_CALLBACK_NULL_POINTER, "obj cast failed", false),
        "obj cast failed");

    std::shared_ptr<AudioInterruptCallback> callback = std::make_shared<AudioPolicyManagerListenerCallback>(listener);
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(callback != nullptr, ERR_INVALID_PARAM,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(uid,
            INTERRUPT_CALLBACK_NULL_POINTER, "create cb failed", false),
        "create cb failed");

    if (interruptClients_.find(streamId) == interruptClients_.end()) {
        // Register client death recipient first
        sptr<AudioInterruptDeathRecipient> deathRecipient =
            new AudioInterruptDeathRecipient(shared_from_this(), streamId);
        object->AddDeathRecipient(deathRecipient);

        std::shared_ptr<AudioInterruptClient> client =
            std::make_shared<AudioInterruptClient>(callback, object, deathRecipient);
        CHECK_AND_CALL_FUNC_RETURN_RET_LOG(client != nullptr, ERR_INVALID_PARAM,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(uid,
                INTERRUPT_CALLBACK_NULL_POINTER, "create client failed", false),
            "create client failed");
        uint32_t callingUid = static_cast<uint32_t>(IPCSkeleton::GetCallingAppUid());
        if (callingUid == MEDIA_SA_UID) {
            callingUid = uid;
        }
        client->SetCallingUid(callingUid);

        interruptClients_[streamId] = client;

        // just record in zone map, not used currently
        auto it = zonesMap_.find(zoneId);
        if (it != zonesMap_.end() && it->second != nullptr) {
            it->second->interruptCbsMap[streamId] = callback;
            zonesMap_[zoneId] = it->second;
        }
    } else {
        HILOG_COMM_ERROR("[SetAudioInterruptCallback]%{public}u callback already exist", streamId);
        StreamDfxManager::GetInstance().SendAudioErrorEvent(uid,
            INTERRUPT_CALLBACK_INVALID_PARAM, "callback already exist", false);
        return ERR_INVALID_PARAM;
    }

    return SUCCESS;
}

int32_t AudioInterruptService::UnsetAudioInterruptCallback(const int32_t zoneId, const uint32_t streamId)
{
    std::lock_guard<std::mutex> lock(mutex_);

    uid_t callingUid = static_cast<uid_t>(IPCSkeleton::GetCallingAppUid());
    if (!PermissionUtil::VerifySystemPermission()) {
        auto it = interruptClients_.find(streamId);
        if (it == interruptClients_.end()) {
            AUDIO_ERR_LOG("session %{public}u not present", streamId);
            StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
                INTERRUPT_CALLBACK_INVALID_PARAM, "session not present", false);
            return ERR_INVALID_PARAM;
        }
        if (callingUid != it->second->GetCallingUid()) {
            AUDIO_ERR_LOG("The callingUid is not equal to clientUid");
            StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
                INTERRUPT_CALLBACK_INVALID_PARAM, "The callingUid is not equal to clientUid", false);
            return ERR_INVALID_PARAM;
        }
    }

    if (interruptClients_.erase(streamId) == 0) {
        AUDIO_ERR_LOG("streamId %{public}u not present", streamId);
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            INTERRUPT_CALLBACK_UNREGISTER_FAILED, "streamId not present", false);
        return ERR_INVALID_PARAM;
    }

    auto it = zonesMap_.find(zoneId);
    if (it != zonesMap_.end() && it->second != nullptr &&
        it->second->interruptCbsMap.find(streamId) != it->second->interruptCbsMap.end()) {
        it->second->interruptCbsMap.erase(it->second->interruptCbsMap.find(streamId));
        zonesMap_[zoneId] = it->second;
    }

    return SUCCESS;
}

bool AudioInterruptService::AudioInterruptIsActiveInFocusList(const int32_t zoneId, const uint32_t incomingStreamId,
    const std::string &incommingDeviceTag)
{
    auto itZone = zonesMap_.find(zoneId);
    if (itZone == zonesMap_.end()) {
        AUDIO_ERR_LOG("Can not find zoneid");
        return false;
    }
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
    audioFocusInfoList = itZone->second->audioFocusInfoList;
    auto isPresent = [incomingStreamId, incommingDeviceTag] (const std::pair<AudioInterrupt, AudioFocuState> &pair) {
        // If the stream id has been active or ducked, no need to activate audio interrupt again.
        return pair.first.streamId == incomingStreamId && (pair.second == ACTIVE || pair.second == DUCK) &&
            pair.first.deviceTag == incommingDeviceTag;
    };
    auto iter = std::find_if(audioFocusInfoList.begin(), audioFocusInfoList.end(), isPresent);
    if (iter != audioFocusInfoList.end()) {
        return true;
    }
    auto isPresentPause = [incomingStreamId, incommingDeviceTag] (const std::pair<AudioInterrupt,
        AudioFocuState> &pair) {
        return pair.first.streamId == incomingStreamId && (pair.second == PAUSE) &&
            pair.first.deviceTag == incommingDeviceTag;
    };
    if (mutedGameSessionId_.find(incomingStreamId) == mutedGameSessionId_.end()) {
        return false;
    }
    auto iterPause = std::find_if(audioFocusInfoList.begin(), audioFocusInfoList.end(), isPresentPause);
    if (iterPause != audioFocusInfoList.end()) {
        return true;
    }
    return false;
}

bool AudioInterruptService::AudioInterruptIsStandbyInFocusList(const int32_t zoneId, const uint32_t incomingStreamId,
    const std::string &incommingDeviceTag)
{
    auto itZone = zonesMap_.find(zoneId);
    if (itZone == zonesMap_.end()) {
        AUDIO_ERR_LOG("Can not find zoneid");
        return false;
    }
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
    audioFocusInfoList = itZone->second->audioFocusInfoList;
    auto isPresent = [incomingStreamId, incommingDeviceTag] (const std::pair<AudioInterrupt, AudioFocuState> &pair) {
        // If the stream id has been standby, no need to activate audio interrupt again.
        return pair.first.streamId == incomingStreamId && (pair.second == STANDBY) &&
            pair.first.deviceTag == incommingDeviceTag;
    };
    auto iter = std::find_if(audioFocusInfoList.begin(), audioFocusInfoList.end(), isPresent);
    if (iter != audioFocusInfoList.end()) {
        return true;
    }
    return false;
}

void AudioInterruptService::HandleAppStreamType(const int32_t zoneId, AudioInterrupt &audioInterrupt)
{
    CHECK_AND_RETURN_LOG(audioInterrupt.deviceTag == "", "focus injected no need handle");
    // In audio session mode, the focus policy is uniformly managed by the session and not handled separately here.
    if (HasAudioSessionFakeInterrupt(zoneId, audioInterrupt.pid)) {
        return;
    }

    // Force game app use game interrupt strategy, not affected by InterruptEventCallbackType.
    // DO NOT use IsGameAvoidCallbackCase to replace it.
    if (GetClientTypeByStreamId(audioInterrupt.streamId) != CLIENT_TYPE_GAME) {
        return;
    }

    if (audioInterrupt.audioFocusType.streamType == STREAM_MUSIC) {
        AUDIO_INFO_LOG("game create STREAM_MUSIC, turn into STREAM_GAME");
        audioInterrupt.audioFocusType.streamType = STREAM_GAME;
    }
}

AudioInterruptResult AudioInterruptService::ActivateAudioInterrupt(
    const int32_t zoneId, const AudioInterrupt &audioInterrupt, const bool isUpdatedAudioStrategy,
    bool isMediaPrivacyDevice)
{
    AudioXCollie audioXCollie("AudioInterruptService::ActivateAudioInterrupt", INTERRUPT_SERVICE_TIMEOUT,
        [](void *) {
            AUDIO_ERR_LOG("ActivateAudioInterrupt timeout");
        }, nullptr, AUDIO_XCOLLIE_FLAG_LOG | AUDIO_XCOLLIE_FLAG_RECOVERY);
    std::unique_lock<std::mutex> lock(mutex_);
    activateNeedDelay_ = false;
    AudioInterruptResult result;
    AudioInjectorPolicy &audioInjectorPolicy = AudioInjectorPolicy::GetInstance();
    if (audioInterrupt.deviceTag == "" && audioInjectorPolicy.IsActivateInterruptStreamId(audioInterrupt.streamId)) {
        return result;
    }
    bool updateScene = false;
    bool isRecord = audioInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID;
    int32_t ret = ActivateAudioInterruptCoreProcedure(zoneId, audioInterrupt, isUpdatedAudioStrategy,
        updateScene, isMediaPrivacyDevice);
    if (ret != SUCCESS || !updateScene) {
        result.retCode = ret;
        CHECK_AND_CALL_FUNC_RETURN_RET(ret == SUCCESS, result,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
                isRecord ? RECORD_INTERRUPT_START_OPERATION_FAILED : INTERRUPT_START_OPERATION_FAILED,
                "ActivateAudioInterruptCoreProcedure failed", false));
        return result;
    }

    result.targetAudioScene = GetHighestPriorityAudioScene(ZONEID_DEFAULT);
    result.ownerUid = ownerUid_;
    result.ownerPid = ownerPid_;
    bool needDelay = activateNeedDelay_;
    lock.unlock();
    if (needDelay) {
        AUDIO_INFO_LOG("ActivateInterrupt needs to delay %{public}d ms to allow media callback delivery",
            ACTIVATE_DELAY_MS);
        std::this_thread::sleep_for(std::chrono::milliseconds(ACTIVATE_DELAY_MS));
    }
    result.needSetAudioScene =
        UpdateAudioSceneFromInterrupt(result.targetAudioScene, ACTIVATE_AUDIO_INTERRUPT, ZONEID_DEFAULT, false);
    return result;
}

void AudioInterruptService::SetRegisterInterruptCallbackFlag(const uint32_t streamId, const bool interruptCallbackFlag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto &itZone : zonesMap_) {
        CHECK_AND_CONTINUE_LOG(itZone.second != nullptr, "audioInterruptZone is nullptr");
        auto &audioFocusInfoList = itZone.second->audioFocusInfoList;
        for (auto iter = audioFocusInfoList.begin(); iter != audioFocusInfoList.end(); ++iter) {
            if (iter->first.streamId == streamId && !iter->first.isAudioSessionInterrupt) {
                iter->first.registerCallbackFlag = interruptCallbackFlag;
                iter->first.activatedRegisterCallbackFlag = interruptCallbackFlag;
            }
        }
    }
}

void AudioInterruptService::SetRegisterStateChangeCallbackFlag(int32_t callerPid, const bool stateChangeCallbackFlag)
{
    std::lock_guard<std::mutex> lock(mutex_);
    sessionService_.SetRegisterStateChangeCallbackFlag(callerPid, stateChangeCallbackFlag);
}

bool AudioInterruptService::VerifyStreamType(const AudioInterrupt &audioInterrupt)
{
    if (audioInterrupt.audioFocusType.streamType >= 0 &&
        audioInterrupt.audioFocusType.streamType <= STREAM_TYPE_MAX &&
        audioInterrupt.audioFocusType.sourceType < 0) {
        return true;
    }
    if (audioInterrupt.audioFocusType.streamType < 0 &&
        audioInterrupt.audioFocusType.sourceType >= 0 &&
        audioInterrupt.audioFocusType.sourceType <= SOURCE_TYPE_MAX) {
        return true;
    }
    return false;
}

int32_t AudioInterruptService::ActivateAudioInterruptCoreProcedure(
    const int32_t zoneId, const AudioInterrupt &audioInterrupt, const bool isUpdatedAudioStrategy,
    bool &updateScene, bool isMediaPrivacyDevice)
{
    CHECK_AND_RETURN_RET_LOG(VerifyStreamType(audioInterrupt), ERR_INVALID_PARAM, "VerifyStreamType fail");
    bool isRecord = audioInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID;
    PrintLogsOfFocusStrategyBaseMusic(audioInterrupt); // Print logs for automatic detection tools.

    if (audioInterrupt.audioFocusType.sourceType == SOURCE_TYPE_VOICE_TRANSCRIPTION) {
        bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
        CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(hasSystemPermission, ERR_FOCUS_DENIED,
            HILOG_COMM_ERROR("[ActivateAudioInterruptCoreProcedure]VOICE_TRANSCRIPTION failed: no system permission"),
            StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
                isRecord ? RECORD_INTERRUPT_START_FOCUS_DENIED : INTERRUPT_START_FOCUS_DENIED,
                "VOICE_TRANSCRIPTION failed: no system permission", false));
    }

    if (interruptDfx_ != nullptr) {
        interruptDfx_->GetBehaviorUsageEvent(audioInterrupt);
    }

    return ActivateAudioInterruptInternal(zoneId, audioInterrupt, isUpdatedAudioStrategy, updateScene,
        isMediaPrivacyDevice);
}

int32_t AudioInterruptService::ActivateAudioInterruptInternal(const int32_t zoneId,
    const AudioInterrupt &audioInterrupt, const bool isUpdatedAudioStrategy, bool &updateScene,
    bool isMediaPrivacyDevice)
{
    AudioInterrupt currAudioInterrupt = audioInterrupt;
    VerifyFocusPermission(currAudioInterrupt);
    HandleAppStreamType(zoneId, currAudioInterrupt);
    AudioStreamType streamType = currAudioInterrupt.audioFocusType.streamType;
    uint32_t incomingStreamId = currAudioInterrupt.streamId;
    std::string incommingDeviceTag = currAudioInterrupt.deviceTag;
    SourceType incomingSourceType = (currAudioInterrupt.audioFocusType).sourceType;
    HILOG_COMM_INFO("[ActivateAudioInterruptInternal]streamId: %{public}u pid: %{public}d streamType: %{public}d "
        " zoneId: %{public}d usage: %{public}d source: %{public}d isCheckMuteStream: %{public}d deviceTag: %{public}s",
        incomingStreamId, currAudioInterrupt.pid, streamType, zoneId, currAudioInterrupt.streamUsage,
        incomingSourceType, currAudioInterrupt.isCheckMuteStream, incommingDeviceTag.c_str());
    UpdateAudioFocusCheckMuteFlag(zoneId, currAudioInterrupt);

    if (AudioInterruptIsStandbyInFocusList(zoneId, incomingStreamId, incommingDeviceTag) ||
        (AudioInterruptIsActiveInFocusList(zoneId, incomingStreamId, incommingDeviceTag) && !isUpdatedAudioStrategy)) {
        HILOG_COMM_INFO("[ActivateAudioInterruptInternal]Stream is active or standby in focus list, no need to"
            " active audio interrupt.");
        return SUCCESS;
    }
    RecordNavWithPauseStrategyEvent(currAudioInterrupt);
    GameRecogSetParam(GetClientTypeByStreamId(incomingStreamId), incomingSourceType, true);
    ResetNonInterruptControl(currAudioInterrupt);
    bool shouldReturnSuccess = false;
    ProcessAudioScene(currAudioInterrupt, incomingStreamId, zoneId, shouldReturnSuccess);
    if (shouldReturnSuccess) {
        return SUCCESS;
    }

    if (ShouldBypassAudioSessionFocus(zoneId, audioInterrupt)) {
        CHECK_AND_CALL_FUNC_RETURN_RET(TryHandleStreamCallbackInSession(zoneId, audioInterrupt), ERROR,
            HILOG_COMM_INFO("[ActivateAudioInterruptInternal]fakeFocuState is pause or System error"));
        SendActiveVolumeTypeChangeEvent(zoneId);
        sessionService_.AddStreamInfo({audioInterrupt, ACTIVE});
        AddInterruptErrorEvent(zoneId, currAudioInterrupt);
        updateScene = true;
        HILOG_COMM_INFO("[ActivateAudioInterruptInternal]Bypass Audio session focus, pid = %{public}d",
            audioInterrupt.pid);
        return SUCCESS;
    }

    // Process ProcessFocusEntryTable for current audioFocusInfoList
    int32_t ret = ProcessFocusEntry(zoneId, currAudioInterrupt, isMediaPrivacyDevice);
    bool isRecord = incomingSourceType != SOURCE_TYPE_INVALID;
    CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(!ret, ERR_FOCUS_DENIED,
        HILOG_COMM_ERROR("[ActivateAudioInterruptInternal]request rejected"),
        StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
            isRecord ? RECORD_INTERRUPT_START_FOCUS_DENIED : INTERRUPT_START_FOCUS_DENIED,
            "request rejected", false));
    if (zoneId == ZONEID_DEFAULT) {
        updateScene = true;
    }
    return SUCCESS;
}

void AudioInterruptService::PrintLogsOfFocusStrategyBaseMusic(const AudioInterrupt &audioInterrupt)
{
    // The log printed by this function is critical, so please do not modify it.
    std::string bundleName = AudioInterruptUtils::GetAudioInterruptBundleName(audioInterrupt);

    AudioFocusType audioFocusType;
    audioFocusType.streamType = AudioStreamType::STREAM_MUSIC;
    std::pair<AudioFocusType, AudioFocusType> focusPair = std::make_pair(audioFocusType, audioInterrupt.audioFocusType);
    CHECK_AND_RETURN_LOG(focusCfgMap_.find(focusPair) != focusCfgMap_.end(), "no focus cfg");
    AudioFocusEntry focusEntry = focusCfgMap_[focusPair];
    if (focusEntry.actionOn != CURRENT) {
        AUDIO_WARNING_LOG("The audio focus strategy based on music: forceType: %{public}d, hintType: %{public}d, " \
            "actionOn: %{public}d. Caller info: pid [%{public}d], uid [%{public}d], bundleName [%{public}s].",
            focusEntry.forceType, focusEntry.hintType, focusEntry.actionOn,
            audioInterrupt.pid, audioInterrupt.uid, bundleName.c_str());
        return;
    }
    // Update focus strategy by audio session.
    AudioConcurrencyMode concurrencyMode = AudioConcurrencyMode::INVALID;
    if (sessionService_.IsAudioSessionActivated(audioInterrupt.pid)) {
        concurrencyMode = sessionService_.GetSessionStrategy(audioInterrupt.pid);
    } else {
        concurrencyMode = audioInterrupt.sessionStrategy.concurrencyMode;
    }
    switch (concurrencyMode) {
        case AudioConcurrencyMode::MIX_WITH_OTHERS:
        case AudioConcurrencyMode::SILENT:
            if (focusEntry.hintType == INTERRUPT_HINT_DUCK || focusEntry.hintType == INTERRUPT_HINT_PAUSE ||
                focusEntry.hintType == INTERRUPT_HINT_STOP) {
                focusEntry.hintType = INTERRUPT_HINT_NONE;
            }
            break;
        case AudioConcurrencyMode::DUCK_OTHERS:
            if (focusEntry.hintType == INTERRUPT_HINT_PAUSE || focusEntry.hintType == INTERRUPT_HINT_STOP) {
                focusEntry.hintType = INTERRUPT_HINT_DUCK;
            }
            break;
        case AudioConcurrencyMode::PAUSE_OTHERS:
            if (focusEntry.hintType == INTERRUPT_HINT_STOP) {
                focusEntry.hintType = INTERRUPT_HINT_PAUSE;
            }
            break;
        default:
            break;
    }
    AUDIO_WARNING_LOG("The audio focus strategy based on music: forceType: %{public}d, hintType: %{public}d, " \
        "actionOn: %{public}d. Caller info: pid [%{public}d], uid [%{public}d], bundleName [%{public}s].",
        focusEntry.forceType, focusEntry.hintType, focusEntry.actionOn,
        audioInterrupt.pid, audioInterrupt.uid, bundleName.c_str());
    return;
}

void AudioInterruptService::ResetNonInterruptControl(AudioInterrupt audioInterrupt)
{
    if (!IsGameAvoidCallbackCase(audioInterrupt) || audioInterrupt.deviceTag != "") {
        return;
    }
    mutedGameSessionId_.erase(audioInterrupt.streamId);
    AUDIO_INFO_LOG("Reset non-interrupt control for %{public}u", audioInterrupt.streamId);
    const sptr<IStandardAudioService> gsp = GetAudioServerProxy();
    std::string identity = IPCSkeleton::ResetCallingIdentity();
    CHECK_AND_RETURN_LOG(gsp != nullptr, "error for audio server proxy null");
    gsp->SetNonInterruptMute(audioInterrupt.streamId, false);
    IPCSkeleton::SetCallingIdentity(identity);
}

void AudioInterruptService::RemoveStreamBySessionId(const uint32_t streamId)
{
    streamsInDeactivateAudioSession_.erase(std::remove_if(streamsInDeactivateAudioSession_.begin(),
        streamsInDeactivateAudioSession_.end(), [streamId](const AudioInterrupt &item) {
            return item.streamId == streamId;
        }), streamsInDeactivateAudioSession_.end());
}

AudioInterruptResult AudioInterruptService::DeactivateAudioInterrupt(const int32_t zoneId,
    const AudioInterrupt &audioInterrupt, bool isRemoveFocusHis, bool isMediaPrivacyDevice)
{
    AudioXCollie audioXCollie("AudioInterruptService::DeactivateAudioInterrupt", INTERRUPT_SERVICE_TIMEOUT,
        [](void *) {
            AUDIO_ERR_LOG("DeactivateAudioInterrupt timeout");
        }, nullptr, AUDIO_XCOLLIE_FLAG_LOG | AUDIO_XCOLLIE_FLAG_RECOVERY);
    std::lock_guard<std::mutex> lock(mutex_);
    AudioInterruptResult result;
    AudioInterrupt currAudioInterrupt = audioInterrupt;
    HandleAppStreamType(zoneId, currAudioInterrupt);
    uint32_t incomingStreamId = currAudioInterrupt.streamId;
    SourceType incomingSourceType = (currAudioInterrupt.audioFocusType).sourceType;
    HILOG_COMM_INFO("[DeactivateAudioInterrupt]streamId: %{public}u pid: %{public}d streamType: %{public}d "\
        "usage: %{public}d source: %{public}d",
        incomingStreamId, currAudioInterrupt.pid, (currAudioInterrupt.audioFocusType).streamType,
        currAudioInterrupt.streamUsage, incomingSourceType);
    RemoveStreamBySessionId(audioInterrupt.streamId);

    if (interruptDfx_ != nullptr) {
        interruptDfx_->CheckInterruptEvent(currAudioInterrupt.streamId);
    }

    DeactivateAudioInterruptInternal(zoneId, currAudioInterrupt, false, isMediaPrivacyDevice);

    if (isRemoveFocusHis) {
        audioFocusHisMap_.erase(incomingStreamId);
    }

    if (HasAudioSessionFakeInterrupt(zoneId, currAudioInterrupt.pid)) {
        result.targetAudioScene = GetHighestPriorityAudioScene(zoneId);
        result.ownerUid = ownerUid_;
        result.ownerPid = ownerPid_;
        result.needSetAudioScene =
            UpdateAudioSceneFromInterrupt(result.targetAudioScene, DEACTIVATE_AUDIO_INTERRUPT, zoneId, false);
    }
    GameRecogSetParam(GetClientTypeByStreamId(incomingStreamId), incomingSourceType, false);

    return result;
}

void AudioInterruptService::ClearAudioFocusInfoListOnAccountsChanged(const int32_t &id, const int32_t &oldId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    AUDIO_INFO_LOG("start DeactivateAudioInterrupt, current id:%{public}d, old id:%{public}d", id, oldId);
    ClearAudioFocusInfoList();
}

int32_t AudioInterruptService::ClearAudioFocusInfoList()
{
    AUDIO_INFO_LOG("start clear audio focusInfo list");
    InterruptEventInternal interruptEvent {INTERRUPT_TYPE_BEGIN, INTERRUPT_FORCE, INTERRUPT_HINT_STOP, 1.0f};
    for (const auto&[zoneId, audioInterruptZone] : zonesMap_) {
        CHECK_AND_CONTINUE_LOG(audioInterruptZone != nullptr, "audioInterruptZone is nullptr");
        std::list<std::pair<AudioInterrupt, AudioFocuState>>::iterator it =
            audioInterruptZone->audioFocusInfoList.begin();
        while (it != audioInterruptZone->audioFocusInfoList.end()) {
            if ((*it).first.streamUsage == STREAM_USAGE_VIDEO_COMMUNICATION ||
                (*it).first.streamUsage == STREAM_USAGE_VOICE_COMMUNICATION ||
                (*it).first.streamUsage == STREAM_USAGE_VOICE_TRANSFER_COMMUNICATION ||
                (*it).first.streamUsage == STREAM_USAGE_INTERPHONE ||
                (*it).first.audioFocusType.sourceType == SOURCE_TYPE_VOICE_COMMUNICATION) {
                interruptEvent = {INTERRUPT_TYPE_BEGIN, INTERRUPT_FORCE, INTERRUPT_HINT_PAUSE, 1.0f};
                CacheFocusAndCallback((*it).first.streamId, interruptEvent, (*it).first);
            } else {
                interruptEvent = {INTERRUPT_TYPE_BEGIN, INTERRUPT_FORCE, INTERRUPT_HINT_STOP, 1.0f};
            }
            if (((*it).first.streamUsage == STREAM_USAGE_VOICE_MODEM_COMMUNICATION ||
                (*it).first.streamUsage == STREAM_USAGE_VOICE_RINGTONE ||
                (*it).first.streamUsage == STREAM_USAGE_VOICE_TRANSFER_COMMUNICATION ||
                (*it).first.streamUsage == STREAM_USAGE_VOICE_TRANSFER_RINGTONE)) {
                AUDIO_INFO_LOG("usage is voice modem communication or voice ring, skip");
                ++it;
            } else {
                CHECK_AND_RETURN_RET_LOG(handler_ != nullptr, ERROR, "handler is nullptr");
                SendInterruptEventCallback(interruptEvent, (*it).first.streamId, (*it).first);
                it = audioInterruptZone->audioFocusInfoList.erase(it);
            }
        }
    }
    return SUCCESS;
}

void AudioInterruptService::CacheFocusAndCallback(
    const uint32_t &sessionId,
    const InterruptEventInternal &interruptEvent,
    const AudioInterrupt &audioInterrupt)
{
    std::lock_guard<std::mutex> lock(cachedFocusMutex_);
    CachedFocusInfo info;
    info.userId = oldUserId_;
    info.sessionId = sessionId;
    info.interruptEvent = interruptEvent;
    info.interrupt = audioInterrupt;
    AUDIO_INFO_LOG("CacheFocusAndCallback : userID = %{public}d, sessionId = %{public}d,"\
        "interruptEvent = %{public}d streamUsage_ = %{public}d",
        oldUserId_, sessionId, interruptEvent.hintType, audioInterrupt.streamUsage);
    cachedFocusMap_[oldUserId_].push_back(info);
}

void AudioInterruptService::OnUserUnlocked()
{
    std::lock_guard<std::mutex> lock(cachedFocusMutex_);
    auto it = cachedFocusMap_.find(newUserId_);
    if (it != cachedFocusMap_.end()) {
        for (const auto &cachedInfo : it->second) {
            // resume
            InterruptEventInternal resumeEvent = {
                INTERRUPT_TYPE_BEGIN, INTERRUPT_FORCE, INTERRUPT_HINT_RESUME, 1.0f
            };
            AUDIO_INFO_LOG("OnUserUnlocked sessionId = %{public}d", cachedInfo.sessionId);
            SendInterruptEventCallback(resumeEvent, cachedInfo.sessionId, cachedInfo.interrupt);
        }
        cachedFocusMap_.erase(newUserId_);
    }
}

void AudioInterruptService::SetUserId(const int32_t newId, const int32_t oldId)
{
    std::lock_guard<std::mutex> lock(cachedFocusMutex_);
    oldUserId_ = oldId;
    newUserId_ = newId;
    AUDIO_INFO_LOG("set user id current id:%{public}d, old id:%{public}d", newUserId_, oldUserId_);
}

void AudioInterruptService::GameRecogSetParam(ClientType clientType, SourceType sourceType, bool switchOn)
{
    if (clientType != CLIENT_TYPE_GAME || sourceType != SOURCE_TYPE_VOICE_RECOGNITION) {
        return;
    }
    std::string key = "game_record_recognition";
    std::string value = switchOn ? "true" : "false";

    AudioServerProxy::GetInstance().SetAudioParameterProxy(key, value);
    return;
}

void AudioInterruptService::VerifyFocusPermission(AudioInterrupt &audioInterrupt)
{
    if (audioInterrupt.behaviorFlags_.voipCaptureMixWithOthers &&
        audioInterrupt.audioFocusType.sourceType == SOURCE_TYPE_VOICE_COMMUNICATION &&
        PermissionUtil::VerifyPermission(VOIP_CAPTURE_CONCURRENCY_PERMISSION, IPCSkeleton::GetCallingTokenID()) &&
        PermissionUtil::VerifySystemPermission()) {
        audioInterrupt.voipCaptureMixWithOthersFlag = true;
    }
}

int32_t AudioInterruptService::ActivatePreemptMode()
{
    AUDIO_INFO_LOG("start activate preempt mode");
    std::lock_guard<std::mutex> lock(mutex_);
    int32_t ret = ClearAudioFocusInfoList();
    return ret;
}


int32_t AudioInterruptService::CreateAudioInterruptZone(const int32_t zoneId,
    const AudioZoneContext &context)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return zoneManager_.CreateAudioInterruptZone(zoneId, context);
}

int32_t AudioInterruptService::ReleaseAudioInterruptZone(const int32_t zoneId, GetZoneIdFunc func, bool isInternal)
{
    std::unique_lock<std::mutex> lock(mutex_);
    int32_t ret = zoneManager_.ReleaseAudioInterruptZone(zoneId, func);
    if (ret != SUCCESS) {
        return ret;
    }
    AudioScene targetAudioScene = GetHighestPriorityAudioScene(ZONEID_DEFAULT);
    lock.unlock();
    UpdateAudioSceneFromInterrupt(targetAudioScene, ACTIVATE_AUDIO_INTERRUPT, ZONEID_DEFAULT, true, isInternal);
    return SUCCESS;
}

void AudioInterruptService::UpdateContextForAudioZone(const int32_t zoneId,
    const AudioZoneContext &context)
{
    std::unique_lock<std::mutex> lock(mutex_);
    zoneManager_.UpdateContextForAudioZone(zoneId, context);
}

int32_t AudioInterruptService::MigrateAudioInterruptZone(const int32_t zoneId, GetZoneIdFunc func, bool isInternal)
{
    std::unique_lock<std::mutex> lock(mutex_);
    int32_t ret = zoneManager_.MigrateAudioInterruptZone(zoneId, func);
    if (ret != SUCCESS) {
        return ret;
    }
    AudioScene targetAudioScene = GetHighestPriorityAudioScene(ZONEID_DEFAULT);
    lock.unlock();
    UpdateAudioSceneFromInterrupt(targetAudioScene, ACTIVATE_AUDIO_INTERRUPT, ZONEID_DEFAULT, true, isInternal);
    return SUCCESS;
}

int32_t AudioInterruptService::InjectInterruptToAudioZone(const int32_t zoneId,
    const AudioFocusList &interrupts, const std::vector<uint32_t> &bypassSessionIds)
{
    std::unique_lock<std::mutex> lock(mutex_);
    int32_t ret = zoneManager_.InjectInterruptToAudioZone(zoneId, interrupts, bypassSessionIds);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "InjectInterruptToAudioZone failed");
    CHECK_AND_RETURN_RET_LOG(zoneId != ZONEID_DEFAULT, SUCCESS, "zone id is default");

    AudioScene targetAudioScene = GetHighestPriorityAudioScene(ZONEID_DEFAULT);
    lock.unlock();
    UpdateAudioSceneFromInterrupt(targetAudioScene, ACTIVATE_AUDIO_INTERRUPT);
    return SUCCESS;
}

int32_t AudioInterruptService::InjectInterruptToAudioZone(const int32_t zoneId,
    const std::string &deviceTag, const AudioFocusList &interrupts)
{
    std::unique_lock<std::mutex> lock(mutex_);
    int32_t ret = zoneManager_.InjectInterruptToAudioZone(zoneId, deviceTag, interrupts);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "InjectInterruptToAudioZone failed");
    CHECK_AND_RETURN_RET_LOG(zoneId != ZONEID_DEFAULT, SUCCESS, "zone id is default");

    AudioScene targetAudioScene = GetHighestPriorityAudioScene(ZONEID_DEFAULT);
    lock.unlock();
    UpdateAudioSceneFromInterrupt(targetAudioScene, ACTIVATE_AUDIO_INTERRUPT);
    return SUCCESS;
}

int32_t AudioInterruptService::PauseAudioFocusForExtAudioZone(const std::vector<int32_t> &zoneIds)
{
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto zoneId : zoneIds) {
        CHECK_AND_CONTINUE_LOG(zoneId != ZONEID_DEFAULT, "skip default audio zone");
        auto itZone = zonesMap_.find(zoneId);
        CHECK_AND_CONTINUE_LOG(itZone != zonesMap_.end(), "zone %{public}d is not found", zoneId);
        CHECK_AND_CONTINUE_LOG(itZone->second != nullptr, "audioInterruptZone is nullptr");
        for (auto iter = itZone->second->audioFocusInfoList.begin();
            iter != itZone->second->audioFocusInfoList.end(); ++iter) {
            CHECK_AND_CONTINUE(IsAudioStreamActive(iter->second));
            bool removeFocusInfo = false;
            SendInterruptEvent(iter->second, AudioFocuState::PAUSE, iter, removeFocusInfo);
            AUDIO_INFO_LOG("[ZoneFocus]pause focus, zoneId:%{public}d, sessionId:%{public}u", zoneId,
                iter->first.streamId);
        }
    }
    return SUCCESS;
}

int32_t AudioInterruptService::ResumeAudioFocusForExtAudioZone(const std::vector<int32_t> &zoneIds)
{
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto zoneId : zoneIds) {
        CHECK_AND_CONTINUE_LOG(zoneId != ZONEID_DEFAULT, "skip default audio zone");
        auto itZone = zonesMap_.find(zoneId);
        CHECK_AND_CONTINUE_LOG(itZone != zonesMap_.end(), "zone %{public}d is not found", zoneId);
        CHECK_AND_CONTINUE_LOG(itZone->second != nullptr, "audioInterruptZone is nullptr");
        AUDIO_INFO_LOG("[ZoneFocus]resume audio focus list for zone %{public}d", zoneId);
        ResumeAudioFocusList(zoneId, false);
    }
    return SUCCESS;
}

int32_t AudioInterruptService::GetAudioFocusInfoList(const int32_t zoneId, AudioFocusList &focusInfoList)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return zoneManager_.GetAudioFocusInfoList(zoneId, focusInfoList);
}

int32_t AudioInterruptService::GetAudioFocusInfoList(const int32_t zoneId, const std::string &deviceTag,
    AudioFocusList &focusInfoList)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return zoneManager_.GetAudioFocusInfoList(zoneId, deviceTag, focusInfoList);
}

int32_t AudioInterruptService::GetStreamTypePriority(AudioStreamType streamType)
{
    if (volumeTypePriorities_.find(streamType) != volumeTypePriorities_.end()) {
        return volumeTypePriorities_.at(streamType);
    }
    return STREAM_DEFAULT_PRIORITY;
}

AudioVolumeType AudioInterruptService::GetHighestPriorityVolumeTypeFromStreams(
    const std::vector<AudioRendererInfo> &rendererInfos)
{
    AudioStreamType targetStreamType = STREAM_MUSIC;
    int32_t highestPriority = STREAM_DEFAULT_PRIORITY;

    for (const auto &rendererInfo : rendererInfos) {
        AudioStreamType streamType = streamCollector_.GetStreamTypeFromUsageContent(
            rendererInfo.streamUsage, rendererInfo.contentType);
        int32_t priority = GetStreamTypePriority(streamType);
        if (priority < highestPriority) {
            highestPriority = priority;
            targetStreamType = streamType;
        }
    }

    return VolumeUtils::GetVolumeTypeFromStreamType(targetStreamType);
}

int32_t AudioInterruptService::SetVolumeControlPriority(const std::unordered_map<AudioVolumeType, int32_t> &priorities)
{
    int32_t size = static_cast<int32_t>(priorities.size());
    AUDIO_INFO_LOG("priorities.size() [%{public}d]", size);

    volumeTypePriorities_ = priorities;
    return SUCCESS;
}

int32_t AudioInterruptService::GetActiveAudioInterruptZone(int32_t &zoneId, AudioStreamType &streamType)
{
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto &item : zonesMap_) {
        AudioStreamType streamInFocus = GetStreamInFocusInternal(0, item.first, true);
        if (streamInFocus != STREAM_DEFAULT) {
            zoneId = item.first;
            streamType = streamInFocus;
            return SUCCESS;
        }
    }
    streamType = defaultVolumeType_;
    return SUCCESS;
}

AudioStreamType AudioInterruptService::GetStreamInFocus(const int32_t zoneId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return GetStreamInFocusInternal(0, zoneId);
}

AudioStreamType AudioInterruptService::GetStreamInFocusByUid(const int32_t uid, const int32_t zoneId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return GetStreamInFocusInternal(uid, zoneId);
}

void AudioInterruptService::JudgeIsNeedModifyStreamType(int32_t uid, AudioStreamType &streamType)
{
    CHECK_AND_RETURN(streamType == STREAM_VOICE_ASSISTANT && !CheckoutSystemAppUtil::CheckoutSystemApp(uid));
    streamType = STREAM_MUSIC;
}

AudioStreamType AudioInterruptService::GetStreamInFocusInternal(const int32_t uid, const int32_t zoneId,
    bool returnDefault)
{
    AudioStreamType streamInFocus = STREAM_DEFAULT;

    auto itZone = zonesMap_.find(zoneId);
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
    if (itZone != zonesMap_.end() && itZone->second != nullptr) {
        audioFocusInfoList = itZone->second->audioFocusInfoList;
    }

    int32_t focusPriority = STREAM_DEFAULT_PRIORITY;
    uint32_t focusSession = 0;
    std::string deviceTag = "";
    for (auto iter = audioFocusInfoList.begin(); iter != audioFocusInfoList.end(); ++iter) {
        if (iter->second == AudioFocuState::STANDBY) {
            AUDIO_INFO_LOG("the stream %{public}u focus state is standby, skip it.",
                iter->first.streamId);
            continue;
        }
        // if the steam is not active or the active stream is an audio capturer stream, skip it.
        CHECK_AND_CONTINUE(!((iter->second != ACTIVE && iter->second != DUCK) ||
            (iter->first).audioFocusType.sourceType != SOURCE_TYPE_INVALID));
        CHECK_AND_CONTINUE(!(uid != 0 && (iter->first).uid != uid));
        if (iter->first.isAudioSessionInterrupt) {
            const auto &sessionStreams = sessionService_.GetStreams(iter->first.pid);
            for (const auto &[stream, state] : sessionStreams) {
                if (state == AudioFocuState::STANDBY) {
                    continue;
                }
                AudioStreamType sessionStreamType = stream.audioFocusType.streamType;
                JudgeIsNeedModifyStreamType((iter->first).uid, sessionStreamType);
                int32_t curPriority = GetStreamTypePriority(sessionStreamType);
                if (curPriority < focusPriority) {
                    focusPriority = curPriority;
                    streamInFocus = sessionStreamType;
                    focusSession = (iter->first).streamId;
                    deviceTag = (iter->first).deviceTag;
                }
            }
        } else {
            JudgeIsNeedModifyStreamType((iter->first).uid, (iter->first).audioFocusType.streamType);
            int32_t curPriority = GetStreamTypePriority((iter->first).audioFocusType.streamType);
            if (curPriority < focusPriority) {
                focusPriority = curPriority;
                streamInFocus = (iter->first).audioFocusType.streamType;
                focusSession = (iter->first).streamId;
                deviceTag = (iter->first).deviceTag;
            }
        }
    }
    streamInFocus = (!deviceTag.empty() && streamInFocus == STREAM_ALARM) ? STREAM_MUSIC : streamInFocus;
    JUDGE_AND_INFO_LOG(isGetFocusForLog_ == false, "focus session is %{public}d", focusSession);
    CHECK_AND_RETURN_RET_LOG(!returnDefault, streamInFocus, "return default");
    return streamInFocus == STREAM_DEFAULT ? defaultVolumeType_ : streamInFocus;
}

int32_t AudioInterruptService::GetSessionInfoInFocus(AudioInterrupt &audioInterrupt, const int32_t zoneId)
{
    uint32_t invalidStreamId = static_cast<uint32_t>(-1);
    audioInterrupt = {STREAM_USAGE_UNKNOWN, CONTENT_TYPE_UNKNOWN,
        {AudioStreamType::STREAM_DEFAULT, SourceType::SOURCE_TYPE_INVALID, true}, invalidStreamId};

    std::unique_lock<std::mutex> lock(mutex_);
    auto itZone = zonesMap_.find(zoneId);
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
    if (itZone != zonesMap_.end() && itZone->second != nullptr) {
        audioFocusInfoList = itZone->second->audioFocusInfoList;
    }

    for (auto iter = audioFocusInfoList.begin(); iter != audioFocusInfoList.end(); ++iter) {
        if (iter->second == ACTIVE) {
            audioInterrupt = iter->first;
        }
    }

    return SUCCESS;
}

int32_t AudioInterruptService::FindAndUpdateFocusState(uint32_t streamId, AudioFocuState focuState)
{
    for (auto &zonePair : zonesMap_) {
        if (zonePair.second == nullptr) {
            continue;
        }
        for (auto &iter : zonePair.second->audioFocusInfoList) {
            if (iter.first.streamId != streamId) {
                continue;
            }
            if (focuState == AudioFocuState::STANDBY &&
                iter.second != AudioFocuState::ACTIVE &&
                iter.second != AudioFocuState::DUCK) {
                AUDIO_INFO_LOG("streamId %{public}u state %{public}d in zone, cannot set to STANDBY",
                    streamId, iter.second);
                return zonePair.first;
            }
            iter.second = focuState;
            return zonePair.first;
        }
    }
    return -1;
}

int32_t AudioInterruptService::NotifyStreamStandby(int32_t pid, uint32_t streamId)
{
    CHECK_AND_RETURN_RET_LOG(IsAllowedStandbyNotify(pid, streamId), SUCCESS,
        "pid %{public}d has no fake focus and streamId %{public}u is not standby stream type", pid, streamId);
    // For System Ability, GetAppState returns CREATE state, notify standby directly.
    bool isForeground = (static_cast<AppExecFwk::AppProcessState>(AudioInterruptUtils::GetAppState(pid)) ==
        AppExecFwk::AppProcessState::APP_STATE_FOREGROUND);
    if (isForeground) {
        CleanInvalidPendingStandby(pid);
        std::lock_guard<std::mutex> lock(pendingStandbyMutex_);
        pendingStandbyMap_[pid].insert(streamId);
        AUDIO_INFO_LOG("pending standby pid=%{public}d streamId=%{public}u setSize=%{public}zu mapSize=%{public}zu",
            pid, streamId, pendingStandbyMap_[pid].size(), pendingStandbyMap_.size());
        return SUCCESS;
    }
    int32_t ret = UpdateStreamFocusStateToStandby(pid, streamId);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    NotifyCoreServiceStandby(streamId, true);
    return ret;
}

int32_t AudioInterruptService::NotifyStreamStandbyResume(int32_t pid, uint32_t streamId)
{
    CHECK_AND_RETURN_RET_LOG(IsAllowedStandbyNotify(pid, streamId), SUCCESS,
        "pid %{public}d has no fake focus and streamId %{public}u is not standby stream type", pid, streamId);
    CHECK_AND_RETURN_RET_LOG(!ClearPendingStandby(pid, streamId), SUCCESS,
        "pid %{public}d streamId %{public}u standby was deferred, skip resume", pid, streamId);
    int32_t ret = UpdateStreamFocusStateToActive(pid, streamId);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    NotifyCoreServiceStandby(streamId, false);
    return ret;
}

bool AudioInterruptService::ClearPendingStandby(int32_t pid, uint32_t streamId)
{
    std::lock_guard<std::mutex> lock(pendingStandbyMutex_);
    auto it = pendingStandbyMap_.find(pid);
    CHECK_AND_RETURN_RET(it != pendingStandbyMap_.end(), false);
    it->second.erase(streamId);
    if (it->second.empty()) {
        pendingStandbyMap_.erase(it);
    }
    return true;
}

bool AudioInterruptService::IsAllowedStandbyNotify(int32_t pid, uint32_t streamId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    bool hasFakeInterrupt = false;
    for (auto &zonePair : zonesMap_) {
        CHECK_AND_CONTINUE(zonePair.second != nullptr);
        for (auto &item : zonePair.second->audioFocusInfoList) {
            if (item.first.streamId == streamId) {
                return IsStandbyStreamType(item.first.audioFocusType.streamType);
            }
            if (item.first.pid == pid && item.first.isAudioSessionInterrupt) {
                hasFakeInterrupt = true;
            }
        }
    }
    return hasFakeInterrupt;
}

std::unordered_set<uint32_t> AudioInterruptService::GetActiveStreamsByPid(int32_t pid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::unordered_set<uint32_t> streamIds;
    for (auto &zonePair : zonesMap_) {
        CHECK_AND_CONTINUE(zonePair.second != nullptr);
        for (auto &item : zonePair.second->audioFocusInfoList) {
            if (item.first.pid == pid) {
                streamIds.insert(item.first.streamId);
            }
        }
    }
    return streamIds;
}

bool AudioInterruptService::IsStandbyStreamType(AudioStreamType streamType)
{
    return streamType == STREAM_VOICE_COMMUNICATION ||
        streamType == STREAM_INTERPHONE ||
        streamType == STREAM_RING ||
        streamType == STREAM_VOICE_RING ||
        streamType == STREAM_NOTIFICATION;
}

void AudioInterruptService::CleanInvalidPendingStandby(int32_t pid)
{
    auto activeStreamIds = GetActiveStreamsByPid(pid);
    std::unordered_set<uint32_t> sessionStreamIds;
    for (const auto &[stream, state] : sessionService_.GetStreams(pid)) {
        sessionStreamIds.insert(stream.streamId);
    }
    std::lock_guard<std::mutex> lock(pendingStandbyMutex_);
    auto mapIt = pendingStandbyMap_.find(pid);
    CHECK_AND_RETURN(mapIt != pendingStandbyMap_.end());
    for (auto setIt = mapIt->second.begin(); setIt != mapIt->second.end();) {
        if (activeStreamIds.find(*setIt) == activeStreamIds.end() &&
            sessionStreamIds.find(*setIt) == sessionStreamIds.end()) {
            setIt = mapIt->second.erase(setIt);
        } else {
            ++setIt;
        }
    }
    if (mapIt->second.empty()) {
        pendingStandbyMap_.erase(mapIt);
    }
}

void AudioInterruptService::OnAppStateChanged(int32_t pid, int32_t appState)
{
    CHECK_AND_RETURN(appState != static_cast<int32_t>(AppExecFwk::ApplicationState::APP_STATE_FOREGROUND));
    std::unordered_set<uint32_t> deferredStreams;
    {
        std::lock_guard<std::mutex> lock(pendingStandbyMutex_);
        auto it = pendingStandbyMap_.find(pid);
        CHECK_AND_RETURN(it != pendingStandbyMap_.end() && !it->second.empty());
        deferredStreams = std::move(it->second);
        pendingStandbyMap_.erase(it);
    }
    for (uint32_t streamId : deferredStreams) {
        AUDIO_INFO_LOG("trigger deferred standby, pid %{public}d streamId %{public}u", pid, streamId);
        int32_t ret = UpdateStreamFocusStateToStandby(pid, streamId);
        CHECK_AND_CONTINUE(ret == SUCCESS);
        NotifyCoreServiceStandby(streamId, true);
    }
}

void AudioInterruptService::NotifyCoreServiceStandby(uint32_t streamId, bool isStandby)
{
    CHECK_AND_RETURN(policyServer_ != nullptr);
    CHECK_AND_RETURN(policyServer_->coreService_ != nullptr);
    policyServer_->coreService_->UpdateFocusStandby(streamId, isStandby);
}

int32_t AudioInterruptService::UpdateStreamFocusStateToStandby(int32_t pid, uint32_t streamId)
{
    std::unique_lock<std::mutex> lock(mutex_);
    int32_t zoneId = FindAndUpdateFocusState(streamId, AudioFocuState::STANDBY);
    if (zoneId != -1) {
        AUDIO_INFO_LOG("streamId %{public}u found in zone %{public}d, state updated to STANDBY", streamId, zoneId);
        ResumeAudioFocusList(zoneId, false);
        return SUCCESS;
    }

    int32_t ret = sessionService_.UpdateStreamFocusState(pid, streamId, AudioFocuState::STANDBY);
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("UpdateStreamFocusState failed for streamId %{public}u, pid %{public}d", streamId, pid);
        return ret;
    }

    for (auto &zonePair : zonesMap_) {
        if (zonePair.second == nullptr) {
            continue;
        }
        for (auto &iter : zonePair.second->audioFocusInfoList) {
            if (iter.first.pid != pid || !iter.first.isAudioSessionInterrupt) {
                continue;
            }
            if (!IsStandbyStreamType(iter.first.audioFocusType.streamType) ||
                !sessionService_.IsAllStreamsInState(pid, AudioFocuState::STANDBY)) {
                SendActiveVolumeTypeChangeEvent(zonePair.first);
                AudioScene targetAudioScene = GetHighestPriorityAudioScene(zonePair.first);
                UpdateAudioSceneFromInterrupt(targetAudioScene, ACTIVATE_AUDIO_INTERRUPT, zonePair.first);
                AUDIO_INFO_LOG("streamId %{public}u state updated to STANDBY in session", streamId);
                return SUCCESS;
            }
            iter.second = AudioFocuState::STANDBY;
            AUDIO_INFO_LOG("isAudioSessionInterrupt stream updated to STANDBY for pid %{public}d", pid);
            ResumeAudioFocusList(zonePair.first, false);
            return SUCCESS;
        }
    }

    AUDIO_INFO_LOG("streamId %{public}u state updated to STANDBY in session", streamId);
    return SUCCESS;
}

int32_t AudioInterruptService::UpdateStreamFocusStateToActive(int32_t pid, uint32_t streamId)
{
    std::unique_lock<std::mutex> lock(mutex_);
    int32_t zoneId = FindAndUpdateFocusState(streamId, AudioFocuState::ACTIVE);
    if (zoneId != -1) {
        SendActiveVolumeTypeChangeEvent(zoneId);
        AudioScene targetAudioScene = GetHighestPriorityAudioScene(zoneId);
        UpdateAudioSceneFromInterrupt(targetAudioScene, ACTIVATE_AUDIO_INTERRUPT, zoneId);
        AUDIO_INFO_LOG("streamId %{public}u found in zone %{public}d, state updated to ACTIVE", streamId, zoneId);
        return SUCCESS;
    }

    int32_t ret = sessionService_.UpdateStreamFocusState(pid, streamId, AudioFocuState::ACTIVE);
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("UpdateStreamFocusState failed for streamId %{public}u, pid %{public}d", streamId, pid);
        return ret;
    }

    for (auto &zonePair : zonesMap_) {
        if (zonePair.second == nullptr) {
            continue;
        }
        for (auto &iter : zonePair.second->audioFocusInfoList) {
            if (iter.first.pid != pid || !iter.first.isAudioSessionInterrupt) {
                continue;
            }
            if (iter.second == AudioFocuState::STANDBY) {
                iter.second = AudioFocuState::ACTIVE;
                AUDIO_INFO_LOG("isAudioSessionInterrupt stream updated to ACTIVE for pid %{public}d", pid);
            }
            SendActiveVolumeTypeChangeEvent(zonePair.first);
            AudioScene targetAudioScene = GetHighestPriorityAudioScene(zonePair.first);
            UpdateAudioSceneFromInterrupt(targetAudioScene, ACTIVATE_AUDIO_INTERRUPT, zonePair.first);
            return SUCCESS;
        }
    }

    AUDIO_INFO_LOG("streamId %{public}u state updated to ACTIVE in session", streamId);
    return SUCCESS;
}

void AudioInterruptService::NotifyFocusGranted(const int32_t clientId, const AudioInterrupt &audioInterrupt)
{
    AUDIO_INFO_LOG("Notify focus granted in: %{public}d", clientId);

    InterruptEventInternal interruptEvent = {};
    interruptEvent.eventType = INTERRUPT_TYPE_END;
    interruptEvent.forceType = INTERRUPT_SHARE;
    interruptEvent.hintType = INTERRUPT_HINT_NONE;
    interruptEvent.duckVolume = 0;

    if (handler_ != nullptr) {
        handler_->SendInterruptEventWithClientIdCallback(interruptEvent, clientId);
        unique_ptr<AudioInterrupt> tempAudioInterruptInfo = make_unique<AudioInterrupt>();
        tempAudioInterruptInfo->streamUsage = audioInterrupt.streamUsage;
        tempAudioInterruptInfo->contentType = audioInterrupt.contentType;
        (tempAudioInterruptInfo->audioFocusType).streamType = audioInterrupt.audioFocusType.streamType;
        tempAudioInterruptInfo->pauseWhenDucked = audioInterrupt.pauseWhenDucked;
        focussedAudioInterruptInfo_ = move(tempAudioInterruptInfo);
        clientOnFocus_ = clientId;
    }
}

int32_t AudioInterruptService::NotifyFocusAbandoned(const int32_t clientId, const AudioInterrupt &audioInterrupt)
{
    AUDIO_INFO_LOG("Notify focus abandoned in: %{public}d", clientId);

    InterruptEventInternal interruptEvent = {};
    interruptEvent.eventType = INTERRUPT_TYPE_BEGIN;
    interruptEvent.forceType = INTERRUPT_SHARE;
    interruptEvent.hintType = INTERRUPT_HINT_STOP;
    interruptEvent.duckVolume = 0;
    if (handler_ != nullptr) {
        handler_->SendInterruptEventWithClientIdCallback(interruptEvent, clientId);
    }

    return SUCCESS;
}

int32_t AudioInterruptService::AbandonAudioFocusInternal(const int32_t clientId, const AudioInterrupt &audioInterrupt)
{
    if (clientId == clientOnFocus_) {
        AUDIO_INFO_LOG("remove app focus");
        focussedAudioInterruptInfo_.reset();
        focussedAudioInterruptInfo_ = nullptr;
        clientOnFocus_ = 0;
    }

    return SUCCESS;
}

bool AudioInterruptService::IsSameAppInShareMode(const AudioInterrupt incomingInterrupt,
    const AudioInterrupt activeInterrupt)
{
    if (incomingInterrupt.mode != SHARE_MODE || activeInterrupt.mode != SHARE_MODE) {
        return false;
    }
    if (incomingInterrupt.pid == DEFAULT_APP_PID || activeInterrupt.pid == DEFAULT_APP_PID) {
        return false;
    }
    return incomingInterrupt.pid == activeInterrupt.pid;
}

void AudioInterruptService::UpdateHintTypeForExistingSession(const AudioInterrupt &incomingInterrupt,
    AudioFocusEntry &focusEntry)
{
    const std::unordered_map<AudioConcurrencyMode, InterruptHint> modeToHintMap = {
        {AudioConcurrencyMode::DUCK_OTHERS, INTERRUPT_HINT_DUCK},
        {AudioConcurrencyMode::PAUSE_OTHERS, INTERRUPT_HINT_PAUSE},
    };

    AudioConcurrencyMode concurrencyMode = incomingInterrupt.sessionStrategy.concurrencyMode;
    if (focusEntry.actionOn == CURRENT) {
        bool modeUpdate = false;
        if (IsIndependentStrategyValid(incomingInterrupt)) {
            concurrencyMode = incomingInterrupt.independentStrategy.concurrencyMode;
            modeUpdate = true;
        } else if (sessionService_.IsAudioSessionActivated(incomingInterrupt.pid)) {
            concurrencyMode = sessionService_.GetSessionStrategy(incomingInterrupt.pid);
            modeUpdate = true;
        }
        if (modeUpdate && sessionService_.IsSystemApp(incomingInterrupt.pid)) {
            const auto &modeToHint = modeToHintMap.find(concurrencyMode);
            if (modeToHint != modeToHintMap.end()) {
                AUDIO_INFO_LOG("Update hint type for system app anyway, pid: %{public}d, strategy: %{public}d",
                    incomingInterrupt.pid, static_cast<int32_t>(concurrencyMode));
                focusEntry.hintType = modeToHint->second;
                ApplyDuckPassthroughMode(focusEntry);
                return;
            }
        }
    }
    UpdateHintTypeByConcurrencyMode(concurrencyMode, focusEntry);
    ApplyDuckPassthroughMode(focusEntry);
}

void AudioInterruptService::UpdateHintTypeByConcurrencyMode(AudioConcurrencyMode concurrencyMode,
    AudioFocusEntry &focusEntry)
{
    switch (concurrencyMode) {
        case AudioConcurrencyMode::DUCK_OTHERS:
            if (focusEntry.hintType == INTERRUPT_HINT_DUCK ||
                focusEntry.hintType == INTERRUPT_HINT_PAUSE ||
                focusEntry.hintType == INTERRUPT_HINT_STOP) {
                AUDIO_INFO_LOG("The concurrency mode is DUCK_OTHERS. Use INTERRUPT_HINT_DUCK.");
                focusEntry.hintType = INTERRUPT_HINT_DUCK;
            }
            break;
        case AudioConcurrencyMode::PAUSE_OTHERS:
            if (focusEntry.hintType == INTERRUPT_HINT_PAUSE ||
                focusEntry.hintType == INTERRUPT_HINT_STOP) {
                AUDIO_INFO_LOG("The concurrency mode is PAUSE_OTHERS. Use INTERRUPT_HINT_PAUSE.");
                focusEntry.hintType = INTERRUPT_HINT_PAUSE;
            }
            break;
        default:
            AUDIO_INFO_LOG("The concurrency mode is %{public}d. No need to update hint type",
                static_cast<int32_t>(concurrencyMode));
            break;
    }
}

void AudioInterruptService::ApplyDuckPassthroughMode(AudioFocusEntry &focusEntry)
{
    if (duckPassthroughMode_ && focusEntry.hintType == INTERRUPT_HINT_DUCK) {
        AUDIO_INFO_LOG("change duck to mix for enable duckPassthroughMode");
        focusEntry.hintType = INTERRUPT_HINT_NONE;
        focusEntry.actionOn = INCOMING;
    }
}

bool AudioInterruptService::CheckAudioConcurrencyForInterrupt(const AudioInterrupt &activateInterrupt,
    const AudioInterrupt &incomingInterrupt)
{
    SourceType existSourceType = activateInterrupt.audioFocusType.sourceType;
    SourceType incomingSourceType = incomingInterrupt.audioFocusType.sourceType;
    std::vector<SourceType> existConcurrentSources = activateInterrupt.currencySources.sourcesTypes;
    std::vector<SourceType> incomingConcurrentSources = incomingInterrupt.currencySources.sourcesTypes;

    return IsAudioSourceConcurrency(existSourceType, incomingSourceType, existConcurrentSources,
        incomingConcurrentSources);
}

void AudioInterruptService::ProcessExistInterrupt(std::list<std::pair<AudioInterrupt, AudioFocuState>>::iterator
    &iterActive, AudioFocusEntry &focusEntry, const AudioInterrupt &incomingInterrupt,
    bool &removeFocusInfo, InterruptEventInternal &interruptEvent)
{
    // if the callerPid has an active audio session, the hint type need to be updated.
    if (IsCanMixInterrupt(incomingInterrupt, iterActive->first)) {
        UpdateHintTypeForExistingSession(incomingInterrupt, focusEntry);
    }
    if (focusEntry.hintType == INTERRUPT_HINT_STOP || focusEntry.hintType == INTERRUPT_HINT_PAUSE ||
        focusEntry.hintType == INTERRUPT_HINT_MUTE) {
        CHECK_AND_RETURN(!CheckAudioConcurrencyForInterrupt(iterActive->first, incomingInterrupt));
    }
    MuteCheckFocusStrategy(focusEntry, *iterActive, incomingInterrupt);
    switch (focusEntry.hintType) {
        case INTERRUPT_HINT_STOP:
            interruptEvent.hintType = focusEntry.hintType;
            if (IsGameAvoidCallbackCase(iterActive->first)) {
                interruptEvent.hintType = INTERRUPT_HINT_PAUSE;
                iterActive->second = PAUSE;
                AUDIO_INFO_LOG("incomingInterrupt.hintType: %{public}d", interruptEvent.hintType);
                break;
            }
            removeFocusInfo = true;
            break;
        case INTERRUPT_HINT_PAUSE:
            if (iterActive->second == ACTIVE || iterActive->second == DUCK) {
                iterActive->second = PAUSE;
                interruptEvent.hintType = focusEntry.hintType;
            }
            break;
        case INTERRUPT_HINT_DUCK:
            if (iterActive->second == ACTIVE) {
                iterActive->second = DUCK;
                interruptEvent.duckVolume = GetDuckFactorForStreams(iterActive->first, incomingInterrupt);
                interruptEvent.hintType = focusEntry.hintType;
            }
            break;
        case INTERRUPT_HINT_MUTE:
            if (iterActive->second == ACTIVE) {
                iterActive->second = MUTED;
                interruptEvent.hintType = focusEntry.hintType;
            } else if (iterActive->second == DUCK) {
                // DUCK -> MUTED, need unduck after mute
                InterruptEventInternal forceMute {INTERRUPT_TYPE_BEGIN, INTERRUPT_FORCE, INTERRUPT_HINT_MUTE, 1.0f};
                SendInterruptEventCallback(forceMute, iterActive->first.streamId, iterActive->first);
                InterruptEventInternal forceUnduck {INTERRUPT_TYPE_BEGIN, INTERRUPT_FORCE, INTERRUPT_HINT_UNDUCK, 1.0f};
                SendInterruptEventCallback(forceUnduck, iterActive->first.streamId, iterActive->first);
                iterActive->second = MUTED;
            }
            break;
        default:
            break;
    }
}

bool AudioInterruptService::SwitchHintType(std::list<std::pair<AudioInterrupt, AudioFocuState>>::iterator &iterActive,
    InterruptEventInternal &interruptEvent, std::list<std::pair<AudioInterrupt, AudioFocuState>> &tmpFocusInfoList)
{
    bool needRemoveCurIter = false;
    switch (interruptEvent.hintType) {
        case INTERRUPT_HINT_STOP:
            if (IsGameAvoidCallbackCase(iterActive->first)) {
                iterActive->second = PAUSEDBYREMOTE;
                break;
            }
            needRemoveCurIter = true;
            break;
        case INTERRUPT_HINT_PAUSE:
            if (iterActive->second == ACTIVE || iterActive->second == DUCK) {
                iterActive->second = PAUSEDBYREMOTE;
            }
            break;
        case INTERRUPT_HINT_RESUME:
            if (iterActive->second == PAUSEDBYREMOTE) {
                needRemoveCurIter = true;
            }
            break;
        default:
            break;
    }
    return needRemoveCurIter;
}

std::set<int32_t> AudioInterruptService::GetStreamIdsForAudioSessionByStreamUsage(
    const int32_t zoneId, const std::set<StreamUsage> &streamUsageSet)
{
    std::set<int32_t> streamIds;

    std::unique_lock<std::mutex> lock(mutex_);
    auto targetZoneIt = zonesMap_.find(zoneId);
    CHECK_AND_RETURN_RET_LOG(targetZoneIt != zonesMap_.end(), streamIds, "can not find zone id");
    auto &tmpFocusInfoList = targetZoneIt->second->audioFocusInfoList;
    for (auto focusIter = tmpFocusInfoList.begin(); focusIter != tmpFocusInfoList.end(); ++focusIter) {
        const auto &audioInterrupt = focusIter->first;
        if (audioInterrupt.isAudioSessionInterrupt &&
            streamUsageSet.find(audioInterrupt.streamUsage) != streamUsageSet.end()) {
            streamIds.insert(static_cast<int32_t>(audioInterrupt.streamId));
        }
    }
    return streamIds;
}

std::set<int32_t> AudioInterruptService::GetStreamIdsForAudioSessionByDeviceType(
    const int32_t zoneId, DeviceType deviceType)
{
    std::set<int32_t> streamIds;

    std::unique_lock<std::mutex> lock(mutex_);
    auto targetZoneIt = zonesMap_.find(zoneId);
    CHECK_AND_RETURN_RET_LOG(targetZoneIt != zonesMap_.end(), streamIds, "can not find zone id");
    auto &tmpFocusInfoList = targetZoneIt->second->audioFocusInfoList;
    for (auto focusIter = tmpFocusInfoList.begin(); focusIter != tmpFocusInfoList.end(); ++focusIter) {
        const auto &audioInterrupt = focusIter->first;
        if (audioInterrupt.isAudioSessionInterrupt &&
            sessionService_.HasStreamForDeviceType(audioInterrupt.pid, deviceType)) {
                streamIds.insert(static_cast<int32_t>(audioInterrupt.streamId));
        }
    }

    return streamIds;
}

std::vector<int32_t> AudioInterruptService::GetAudioSessionUidList(int32_t zoneId)
{
    std::vector<int32_t> uidList;
    std::lock_guard<std::mutex> lock(mutex_);
    AUDIO_INFO_LOG("start to find audio session uid in zone %{public}d", zoneId);
    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_RETURN_RET_LOG((itZone != zonesMap_.end()) && (itZone->second != nullptr),
        uidList, "cannot find zoneid in zonesMap");

    auto audioFocusInfoList = itZone->second->audioFocusInfoList;
    for (const auto &iter : audioFocusInfoList) {
        if (iter.first.isAudioSessionInterrupt) {
            AUDIO_INFO_LOG("find uid : %{public}d", iter.first.uid);
            uidList.push_back(iter.first.uid);
        }
    }
    return uidList;
}

StreamUsage AudioInterruptService::GetAudioSessionStreamUsage(int32_t callerPid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return sessionService_.GetAudioSessionStreamUsage(callerPid);
}

void AudioInterruptService::ProcessRemoteInterrupt(std::set<int32_t> streamIds, InterruptEventInternal interruptEvent)
{
    std::unique_lock<std::mutex> lock(mutex_);
    auto targetZoneIt = zonesMap_.find(0);
    CHECK_AND_RETURN_LOG(targetZoneIt != zonesMap_.end(), "can not find zone id");

    std::list<std::pair<AudioInterrupt, AudioFocuState>> tmpFocusInfoList {};
    if (targetZoneIt != zonesMap_.end()) {
        tmpFocusInfoList = targetZoneIt->second->audioFocusInfoList;
        targetZoneIt->second->zoneId = 0;
    }
    for (auto iterActive = tmpFocusInfoList.begin(); iterActive != tmpFocusInfoList.end();) {
        bool needRemoveCurIter = false;
        for (auto streamId : streamIds) {
            if (streamId != static_cast<int32_t> (iterActive->first.streamId)) {
                continue;
            }
            AudioInterrupt currentInterrupt = iterActive->first;
            needRemoveCurIter = SwitchHintType(iterActive, interruptEvent, tmpFocusInfoList);
            SendInterruptEventCallback(interruptEvent, streamId, currentInterrupt);
            if (interruptEvent.hintType == INTERRUPT_HINT_STOP) {
                SendFocusChangeEvent(ZONEID_DEFAULT, AudioPolicyServerHandler::ABANDON_CALLBACK_CATEGORY,
                    currentInterrupt);
            }
        }
        if (needRemoveCurIter) {
            iterActive = tmpFocusInfoList.erase(iterActive);
        } else {
            ++iterActive;
        }
    }
    targetZoneIt->second->audioFocusInfoList = tmpFocusInfoList;
}

void AudioInterruptService::UpdateAudioSceneForResult(AudioInterruptResult &result)
{
    result.targetAudioScene = GetHighestPriorityAudioScene(ZONEID_DEFAULT);
    result.ownerUid = ownerUid_;
    result.ownerPid = ownerPid_;
    result.needSetAudioScene =
        UpdateAudioSceneFromInterrupt(result.targetAudioScene, ACTIVATE_AUDIO_INTERRUPT, ZONEID_DEFAULT, false);
}

void AudioInterruptService::ProcessActiveInterrupt(const int32_t zoneId, const AudioInterrupt &incomingInterrupt,
    bool isMediaPrivacyDevice)
{
    // Use local variable to record target focus info list, can be optimized
    auto targetZoneIt = zonesMap_.find(zoneId);
    CHECK_AND_RETURN_LOG(targetZoneIt != zonesMap_.end(), "can not find zone id");
    CHECK_AND_RETURN_LOG(policyServer_ != nullptr, "policyServer nullptr");
    std::list<std::pair<AudioInterrupt, AudioFocuState>> tmpFocusInfoList {};
    if (targetZoneIt != zonesMap_.end()) {
        tmpFocusInfoList = targetZoneIt->second->audioFocusInfoList;
        targetZoneIt->second->zoneId = zoneId;
    }

    std::list<int32_t> removeFocusInfoPidList = {};
    InterruptDfxBuilder dfxBuilder;
    for (auto iterActive = tmpFocusInfoList.begin(); iterActive != tmpFocusInfoList.end();) {
        if (iterActive->second == AudioFocuState::STANDBY) {
            ++iterActive;
            continue;
        }
        AudioFocusEntry focusEntry =
            focusCfgMap_[std::make_pair((iterActive->first).audioFocusType, incomingInterrupt.audioFocusType)];
        UpdateAudioFocusStrategy(iterActive->first, incomingInterrupt, focusEntry);
        if (ProcessActiveInterruptContinue(focusEntry, incomingInterrupt, iterActive->first, iterActive->second)) {
            ++iterActive;
            continue;
        }

        // other new recording should stop the existing peeling anyway
        StopExistingPeelingForIncomingRecording(focusEntry, iterActive->first, incomingInterrupt);

        InterruptEventInternal interruptEvent {INTERRUPT_TYPE_BEGIN, focusEntry.forceType, INTERRUPT_HINT_NONE, 1.0f};
        uint32_t activeStreamId = (iterActive->first).streamId;
        bool removeFocusInfo = false;
        ProcessExistInterrupt(iterActive, focusEntry, incomingInterrupt, removeFocusInfo, interruptEvent);
        StartPausedStreamMonitor(zoneId, interruptEvent, incomingInterrupt, iterActive->first);
        MarkPrivacyDeviceForPausedMedia(iterActive->first, interruptEvent, incomingInterrupt, isMediaPrivacyDevice);
        AudioInterrupt currentInterrupt = iterActive->first;
        if (removeFocusInfo) {
            RemoveFocusInfo(iterActive, tmpFocusInfoList, targetZoneIt->second, removeFocusInfoPidList);
        } else {
            ++iterActive;
        }
        uint8_t appstate = AudioInterruptUtils::GetAppState(currentInterrupt.pid);
        std::string bundleName = AudioInterruptUtils::GetAudioInterruptBundleName(currentInterrupt);
        dfxBuilder.WriteEffectMsg(appstate, bundleName, currentInterrupt, interruptEvent.hintType);
        HandleAccessibilityDuckFactor(zoneId, interruptEvent, currentInterrupt,
            incomingInterrupt.audioFocusType.streamType);
        SendActiveInterruptEvent(activeStreamId, interruptEvent, incomingInterrupt, currentInterrupt);
    }

    WriteStartDfxMsg(dfxBuilder, incomingInterrupt);
    targetZoneIt->second->audioFocusInfoList = tmpFocusInfoList;
    zonesMap_[zoneId] = targetZoneIt->second;
    SendActiveVolumeTypeChangeEvent(zoneId);
    RemoveAllPlaceholderInterrupt(removeFocusInfoPidList);
}

bool AudioInterruptService::ProcessActiveInterruptContinue(const AudioFocusEntry &focusEntry,
    const AudioInterrupt &incomingInterrupt, const AudioInterrupt &activeInterrupt,
    AudioFocuState activeState)
{
    if (focusEntry.actionOn != CURRENT || IsSameAppInShareMode(incomingInterrupt, activeInterrupt) ||
        activeState == PLACEHOLDER || CanMixForSession(incomingInterrupt, activeInterrupt, focusEntry) ||
        (IsLowestPriorityRecording(incomingInterrupt) && !IsRecordingInterruption(activeInterrupt))) {
        SuggestionProcessWhenMixWithOthers(focusEntry, activeInterrupt, incomingInterrupt);
        return true;
    }
    return false;
}

void AudioInterruptService::RemoveAllPlaceholderInterrupt(std::list<int32_t> &removeFocusInfoPidList)
{
    for (auto pid : removeFocusInfoPidList) {
        RemovePlaceholderInterruptForSession(pid);
    }
}

void AudioInterruptService::RemoveFocusInfo(std::list<std::pair<AudioInterrupt, AudioFocuState>>::iterator &iterActive,
    std::list<std::pair<AudioInterrupt, AudioFocuState>> &tmpFocusInfoList,
    std::shared_ptr<AudioInterruptZone> &zoneInfo,
    std::list<int32_t> &removeFocusInfoPidList)
{
    if (interruptDfx_ != nullptr) {
        interruptDfx_->HandleInterruptCallbackEvent(iterActive->first);
    }
    int32_t pidToRemove = (iterActive->first).pid;
    AudioInterrupt removeAudioInterrupt = iterActive->first;
    iterActive = tmpFocusInfoList.erase(iterActive);
    zoneInfo->audioFocusInfoList = tmpFocusInfoList;
    bool isAudioSessionDeactivated = false;
    if (sessionService_.IsAudioSessionActivated(pidToRemove)) {
        isAudioSessionDeactivated = HandleLowPriorityEvent(pidToRemove, removeAudioInterrupt, zoneInfo);
    }
    if (isAudioSessionDeactivated) {
        removeFocusInfoPidList.push_back(pidToRemove);
    }
}

bool AudioInterruptService::RemoveFocusStreamType(const int32_t pid, const AudioInterrupt &removeAudioInterrupt,
    std::shared_ptr<AudioInterruptZone> &zoneInfo)
{
    std::list<std::pair<AudioInterrupt, AudioFocuState>> tmpFocusInfoList = zoneInfo->audioFocusInfoList;
    auto isPresent = [pid] (const std::pair<AudioInterrupt, AudioFocuState> &pair) {
        return pair.first.pid == pid && pair.first.isAudioSessionInterrupt;
    };
    auto iter = std::find_if(tmpFocusInfoList.begin(), tmpFocusInfoList.end(), isPresent);
    bool isFakefocus = (iter != tmpFocusInfoList.end());

    AudioStreamType removeStreamType = removeAudioInterrupt.audioFocusType.streamType;
    SourceType removeSourceType = removeAudioInterrupt.audioFocusType.sourceType;
    bool isMixStream = (removeStreamType == STREAM_ALARM || removeStreamType == STREAM_NOTIFICATION ||
        removeStreamType == STREAM_ACCESSIBILITY || removeStreamType == STREAM_DTMF ||
        removeStreamType == STREAM_VOICE_CALL_ASSISTANT || removeStreamType == STREAM_ULTRASONIC);
    return isFakefocus && (isMixStream || (removeSourceType >= 0));
}

bool AudioInterruptService::HandleLowPriorityEvent(const int32_t pid, const AudioInterrupt &removeAudioInterrupt,
    std::shared_ptr<AudioInterruptZone> &zoneInfo)
{
    // If AudioSession is deactivated, return true, otherwise, return false.
    sessionService_.RemoveStreamInfo(pid, removeAudioInterrupt.streamId);
    if (sessionService_.IsStreamInfoEmpty(pid) && !RemoveFocusStreamType(pid, removeAudioInterrupt, zoneInfo)) {
        AUDIO_INFO_LOG("The audio session is empty because the last one stream is interruptted!");
        sessionService_.DeactivateAudioSession(pid);

        AudioSessionDeactiveEvent deactiveEvent;
        deactiveEvent.deactiveReason = AudioSessionDeactiveReason::LOW_PRIORITY;
        std::pair<int32_t, AudioSessionDeactiveEvent> sessionDeactivePair = {pid, deactiveEvent};
        if (handler_ != nullptr) {
            AUDIO_INFO_LOG("AudioSessionService::handler_ is not null. Send event!");
            handler_->SendAudioSessionDeactiveCallback(sessionDeactivePair);
        }
        return true;
    }
    return false;
}

void AudioInterruptService::SendActiveInterruptEvent(const uint32_t activeStreamId,
    const InterruptEventInternal &interruptEvent, const AudioInterrupt &incomingInterrupt,
    const AudioInterrupt &activeInterrupt)
{
    if (interruptEvent.hintType != INTERRUPT_HINT_NONE) {
        if (AudioInterruptUtils::IsMediaStream(activeInterrupt.audioFocusType.streamType) &&
            (incomingInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID ||
            incomingInterrupt.audioFocusType.streamType == STREAM_RING ||
            incomingInterrupt.audioFocusType.streamType == STREAM_VOICE_RING) &&
            (interruptEvent.hintType == INTERRUPT_HINT_PAUSE || interruptEvent.hintType == INTERRUPT_HINT_STOP ||
            interruptEvent.hintType == INTERRUPT_HINT_MUTE)) {
            activateNeedDelay_ = true;
        }
        if (interruptDfx_ != nullptr) {
            interruptDfx_->RecordInterruptEvent(interruptEvent, activeInterrupt, incomingInterrupt);
        }
        HILOG_COMM_INFO("[SendActiveInterruptEvent]OnInterrupt for active streamId:%{public}d, hintType:%{public}d. "
            "By streamId:%{public}d", activeStreamId, interruptEvent.hintType, incomingInterrupt.streamId);
        RecordFocusHistory(activeInterrupt, incomingInterrupt, interruptEvent);
        SendInterruptEventCallback(interruptEvent, activeStreamId, activeInterrupt);
        // focus remove. When focus stopped, notify remote to abandon focus
        if (interruptEvent.hintType == INTERRUPT_HINT_STOP) {
            SendFocusChangeEvent(ZONEID_DEFAULT, AudioPolicyServerHandler::ABANDON_CALLBACK_CATEGORY, activeInterrupt);
        }
    }
}

void AudioInterruptService::NotifyFocusStateResume(const AudioInterrupt &audioInterrupt,
    const std::pair<AudioInterrupt, AudioFocuState> &audioFocusInfo)
{
    if (audioFocusInfo.first.streamId != audioInterrupt.streamId) {
        return;
    }

    if (audioFocusInfo.second == DUCK) {
        InterruptEventInternal interruptEvent {INTERRUPT_TYPE_END, INTERRUPT_FORCE, INTERRUPT_HINT_UNDUCK, 1.0f};
        AUDIO_INFO_LOG("NotifyFocusStateResume: send unduck event for streamID %{public}d", audioInterrupt.streamId);
        SendInterruptEventCallback(interruptEvent, audioInterrupt.streamId, audioInterrupt);
    } else if (audioFocusInfo.second == MUTED) {
        InterruptEventInternal interruptEvent {INTERRUPT_TYPE_END, INTERRUPT_FORCE, INTERRUPT_HINT_UNMUTE, 1.0f};
        AUDIO_INFO_LOG("NotifyFocusStateResume: send unmute event for streamID %{public}d", audioInterrupt.streamId);
        SendInterruptEventCallback(interruptEvent, audioInterrupt.streamId, audioInterrupt);
    }
}

void AudioInterruptService::ProcessAudioScene(const AudioInterrupt &audioInterrupt, const uint32_t &incomingStreamId,
    const int32_t &zoneId, bool &shouldReturnSuccess)
{
    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_CALL_FUNC_RETURN(itZone != zonesMap_.end(), HILOG_COMM_ERROR("can not find zoneId"));

    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
    if ((itZone != zonesMap_.end()) && (itZone->second != nullptr)) {
        audioFocusInfoList = itZone->second->audioFocusInfoList;
        itZone->second->zoneId = zoneId;
    }
    int32_t pid = audioInterrupt.pid;

    if (!audioFocusInfoList.empty() && (itZone->second != nullptr)) {
        // If the session is present in audioFocusInfoList and the placeholder's stream type is not VoIP communication,
        // and the incoming stream type is not Capturer, remove and treat it as a new request
        AUDIO_DEBUG_LOG("audioFocusInfoList is not empty");
        for (auto iter = audioFocusInfoList.begin(); iter != audioFocusInfoList.end();) {
            if (AudioFocusInfoListRemovalCondition(audioInterrupt, *iter)) {
                NotifyFocusStateResume(audioInterrupt, *iter);
                AudioInterrupt interruptToRemove = iter->first;
                AUDIO_INFO_LOG("remove interrupt %{public}d when process audio scene", iter->first.streamId);
                iter = audioFocusInfoList.erase(iter);
                SendFocusChangeEvent(zoneId, AudioPolicyServerHandler::ABANDON_CALLBACK_CATEGORY, interruptToRemove);
            } else {
                ++iter;
            }
        }

        itZone->second->audioFocusInfoList = audioFocusInfoList;
        zonesMap_[zoneId] = itZone->second;
        if (sessionService_.IsAudioSessionActivated(pid)) {
            sessionService_.RemoveStreamInfo(pid, incomingStreamId);
        }
    }

    if (audioFocusInfoList.empty()) {
        InterruptDfxBuilder dfxBuilder;
        WriteStartDfxMsg(dfxBuilder, audioInterrupt);
        AUDIO_INFO_LOG("audioFocusInfoList is empty");
        if (itZone->second != nullptr) {
            itZone->second->audioFocusInfoList.emplace_back(std::make_pair(audioInterrupt, ACTIVE));
            zonesMap_[zoneId] = itZone->second;
        }
        if (sessionService_.IsAudioSessionActivated(pid)) {
            sessionService_.AddStreamInfo({audioInterrupt, ACTIVE});
        }
        SendFocusChangeEvent(zoneId, AudioPolicyServerHandler::REQUEST_CALLBACK_CATEGORY, audioInterrupt);
        SendActiveVolumeTypeChangeEvent(zoneId);
        AudioScene targetAudioScene = GetHighestPriorityAudioScene(ZONEID_DEFAULT);
        UpdateAudioSceneFromInterrupt(targetAudioScene, ACTIVATE_AUDIO_INTERRUPT, zoneId);
        shouldReturnSuccess = true;
        return;
    }
    shouldReturnSuccess = false;
}

bool AudioInterruptService::AudioFocusInfoListRemovalCondition(const AudioInterrupt &audioInterrupt,
    const std::pair<AudioInterrupt, AudioFocuState> &audioFocusInfo)
{
    return audioFocusInfo.first.streamId == audioInterrupt.streamId ||
        ((audioFocusInfo.first.pid == audioInterrupt.pid ||
          audioFocusInfo.first.audioFocusType.streamType == STREAM_VOICE_COMMUNICATION) &&
        audioFocusInfo.second == PLACEHOLDER && audioInterrupt.audioFocusType.sourceType == SOURCE_TYPE_INVALID);
}

bool AudioInterruptService::IsAudioSourceConcurrency(const SourceType &existSourceType,
    const SourceType &incomingSourceType, const std::vector<SourceType> &existConcurrentSources,
    const std::vector<SourceType> &incomingConcurrentSources)
{
    if ((incomingConcurrentSources.size() > 0 && existSourceType >= 0 && find(incomingConcurrentSources.begin(),
        incomingConcurrentSources.end(), existSourceType) != incomingConcurrentSources.end()) ||
        (existConcurrentSources.size() > 0 && incomingSourceType >= 0 && find(existConcurrentSources.begin(),
        existConcurrentSources.end(), incomingSourceType) != existConcurrentSources.end())) {
        return true;
    }
    return false;
}

int32_t AudioInterruptService::SetQueryBundleNameListCallback(const sptr<IRemoteObject> &object)
{
    if (interruptStrategy_ != nullptr) {
        return interruptStrategy_->SetQueryBundleNameListCallback(object);
    }
    return SUCCESS;
}

void AudioInterruptService::UpdateAudioFocusStrategy(const AudioInterrupt &currentInterrupt,
    const AudioInterrupt &incomingInterrupt, AudioFocusEntry &focusEntry)
{
    if (interruptStrategy_ != nullptr) {
        interruptStrategy_->UpdateAudioFocusStrategy(currentInterrupt, incomingInterrupt, focusEntry);
    }
    if (interruptCustom_ != nullptr) {
        interruptCustom_->UpdateCustomFocusStrategy(currentInterrupt, incomingInterrupt, focusEntry);
    }
    ApplyDuckPassthroughMode(focusEntry);
}

void AudioInterruptService::StopExistingPeelingForIncomingRecording(AudioFocusEntry &focusEntry,
    const AudioInterrupt &activeInterrupt, const AudioInterrupt &incomingInterrupt)
{
    if (IsLowestPriorityRecording(activeInterrupt) && IsRecordingInterruption(incomingInterrupt)) {
        focusEntry.actionOn = CURRENT;
        focusEntry.forceType = INTERRUPT_FORCE;
        focusEntry.hintType = INTERRUPT_HINT_STOP;
    }
}

bool AudioInterruptService::FocusEntryContinue(std::list<std::pair<AudioInterrupt, AudioFocuState>>::iterator
    &iterActive, AudioFocusEntry &focusEntry, const AudioInterrupt &incomingInterrupt)
{
    SourceType incomingSourceType = incomingInterrupt.audioFocusType.sourceType;
    std::vector<SourceType> incomingConcurrentSources = incomingInterrupt.currencySources.sourcesTypes;
    if (focusEntry.actionOn == CURRENT || iterActive->second == PLACEHOLDER ||
            CanMixForSession(incomingInterrupt, iterActive->first, focusEntry)) {
        return true;
    }
    if (((focusEntry.actionOn == INCOMING && (focusEntry.hintType == INTERRUPT_HINT_PAUSE ||
        focusEntry.hintType == INTERRUPT_HINT_MUTE)) || focusEntry.isReject) &&
        (IsAudioSourceConcurrency((iterActive->first).audioFocusType.sourceType, incomingSourceType,
        (iterActive->first).currencySources.sourcesTypes, incomingConcurrentSources) ||
        // if the rejection is caused by the existing peeling recording, just ignore it
        IsLowestPriorityRecording(iterActive->first))) {
        return true;
    }
    return false;
}

int32_t AudioInterruptService::ProcessFocusEntry(const int32_t zoneId, const AudioInterrupt &incomingInterrupt,
    bool isMediaPrivacyDevice)
{
    bool isRecord = incomingInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID;
    AudioFocuState incomingState = ACTIVE;
    InterruptEventInternal interruptEvent {INTERRUPT_TYPE_BEGIN, INTERRUPT_FORCE, INTERRUPT_HINT_NONE, 1.0f};
    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(itZone != zonesMap_.end(), ERROR,
        HILOG_COMM_ERROR("[ProcessFocusEntry]can not find zoneid"),
        StreamDfxManager::GetInstance().SendAudioErrorEvent(incomingInterrupt.uid,
            isRecord ? RECORD_INTERRUPT_START_NULL_POINTER : INTERRUPT_START_NULL_POINTER,
            "can not find zoneid", false));
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
    if (itZone != zonesMap_.end()) { audioFocusInfoList = itZone->second->audioFocusInfoList; }

    std::list<std::pair<AudioInterrupt, AudioFocuState>>::iterator activeInterrupt = audioFocusInfoList.end();
    int32_t res = ProcessActiveStreamFocus(audioFocusInfoList, incomingInterrupt, incomingState, activeInterrupt);
    CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(res == SUCCESS, res,
        HILOG_COMM_ERROR("[ProcessFocusEntry]ProcessActiveStreamFocus fail"),
        StreamDfxManager::GetInstance().SendAudioErrorEvent(incomingInterrupt.uid,
            isRecord ? RECORD_INTERRUPT_START_OPERATION_FAILED : INTERRUPT_START_OPERATION_FAILED,
            "ProcessActiveStreamFocus fail", false));
    HandleIncomingState(zoneId, incomingState, interruptEvent, incomingInterrupt, isMediaPrivacyDevice);
    if (activeInterrupt != audioFocusInfoList.end() && interruptCustom_ != nullptr) {
        interruptCustom_->ProcessActiveStreamCustomFocus(incomingInterrupt, activeInterrupt->first,
            incomingState, interruptEvent);
    }
    AddToAudioFocusInfoList(itZone->second, zoneId, incomingInterrupt, incomingState);
    HandleAccessibilityDuckFactor(zoneId, interruptEvent, incomingInterrupt);
    SendInterruptEventToIncomingStream(interruptEvent, incomingInterrupt);
    if (IsGameAvoidCallbackCase(incomingInterrupt) && incomingState == PAUSE) {
        return SUCCESS;
    }
    return incomingState >= PAUSE ? ERR_FOCUS_DENIED : SUCCESS;
}

int32_t AudioInterruptService::ProcessFocusEntryForAudioSession(
    const int32_t zoneId, const int32_t callerPid, bool &updateScene, bool isMediaPrivacyDevice)
{
    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG((itZone != zonesMap_.end()) && (itZone->second != nullptr), ERROR,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_FOCUS_EVENT_NULL_POINTER, "can not find zone", false),
        "can not find zone");
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList = itZone->second->audioFocusInfoList;

    auto isAudioSessionFocusPresent = [callerPid] (const std::pair<AudioInterrupt, AudioFocuState> &pair) {
        return pair.first.pid == callerPid && pair.first.isAudioSessionInterrupt;
    };

    AudioInterrupt audioInterrupt = sessionService_.GenerateFakeAudioInterrupt(callerPid);
    auto iter = std::find_if(audioFocusInfoList.begin(), audioFocusInfoList.end(), isAudioSessionFocusPresent);
    // It is possible that the reactivation of the audio session was caused by changing the session scene or strategy.
    bool isFirstTimeActiveAudioSession = true;
    if (iter != audioFocusInfoList.end()) {
        audioFocusInfoList.erase(iter);
        isFirstTimeActiveAudioSession = false;
    }

    itZone->second->audioFocusInfoList = audioFocusInfoList;

    bool tempUpdateScene = false;
    int32_t ret = ActivateAudioInterruptCoreProcedure(zoneId, audioInterrupt, false, tempUpdateScene,
        isMediaPrivacyDevice);
    if (tempUpdateScene) {
        updateScene = true;
    }
    if (ret == SUCCESS) {
        ResumeAudioFocusList(zoneId, false, false, isMediaPrivacyDevice);
    } else {
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_FOCUS_EVENT_OPERATION_FAILED, "ActivateAudioInterruptCoreProcedure failed", false);
        return ret;
    }

    if (isFirstTimeActiveAudioSession) {
        sessionService_.ClearStreamInfo(callerPid);
        return HandleExistStreamsForSession(zoneId, callerPid, updateScene);
    }

    return SUCCESS;
}

int32_t AudioInterruptService::HandleExistStreamsForSession(
    const int32_t zoneId, const int32_t callerPid, bool &updateScene)
{
    HandleOtherZoneExistStreams(zoneId, callerPid, updateScene);

    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG((itZone != zonesMap_.end()) && (itZone->second != nullptr), ERROR,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_FOCUS_EVENT_NULL_POINTER, "can not find zone", false),
        "can not find zone");
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList = itZone->second->audioFocusInfoList;

    /* The focus of a single stream should be managed by audio session focus.
    1. This mainly handles streams that already exist before audio session activation.
    2. and to handle the state transition when the audio session resumes from a paused state.
    */
    auto isStreamFocusPresent = [&](const std::pair<AudioInterrupt, AudioFocuState> &pair) {
        return pair.first.pid == callerPid &&
            !pair.first.isAudioSessionInterrupt &&
            !sessionService_.ShouldExcludeStreamType(pair.first);
    };

    bool tempUpdateScene = false;
    for (const auto &it : audioFocusInfoList) {
        if (isStreamFocusPresent(it)) {
            updateScene = true;
            int32_t ret = ActivateAudioInterruptCoreProcedure(zoneId, it.first, true, tempUpdateScene);
            if (ret != SUCCESS) {
                HILOG_COMM_ERROR("[HandleExistStreamsForSession]ActivateAudioInterruptCoreProcedure failed for "
                    "pid = %{public}d", it.first.pid);
                StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
                    INTERRUPT_START_OPERATION_FAILED, "ActivateAudioInterruptCoreProcedure failed", false);
            }
        }
    }

    return SUCCESS;
}

void AudioInterruptService::HandleOtherZoneExistStreams(
    const int32_t targetZoneId, const int32_t callerPid, bool &updateScene)
{
    auto isStreamFocusPresent = [&](const std::pair<AudioInterrupt, AudioFocuState> &pair) {
        return pair.first.pid == callerPid &&
            !pair.first.isAudioSessionInterrupt &&
            !sessionService_.ShouldExcludeStreamType(pair.first);
    };

    for (const auto &itZone : zonesMap_) {
        CHECK_AND_CONTINUE_LOG(itZone.second != nullptr, "audioInterruptZone is nullptr");
        CHECK_AND_CONTINUE(targetZoneId != itZone.first);
        bool updateFocus = false;
        bool tempUpdateScene = false;
        bool isExistActiveStream = false;
        auto audioFocusInfoList = itZone.second->audioFocusInfoList;
        for (auto iter = audioFocusInfoList.begin(); iter != audioFocusInfoList.end();) {
            if (iter->second == ACTIVE || iter->second == DUCK) {
                isExistActiveStream = true;
            }
            if (isStreamFocusPresent(*iter)) {
                updateFocus = true;
                updateScene = true;
                ActivateAudioInterruptInternal(targetZoneId, iter->first, false, tempUpdateScene);
                iter = audioFocusInfoList.erase(iter);
            } else {
                ++iter;
            }
        }
        CHECK_AND_CONTINUE(updateFocus == true);
        zonesMap_[itZone.first]->audioFocusInfoList = audioFocusInfoList;
        if (audioFocusInfoList.size() > 0 && isExistActiveStream) {
            ResumeAudioFocusList(itZone.first, false);
        }
    }
}

void AudioInterruptService::ReactivateAudioInterrupts(
    const int32_t zoneId, const int32_t callerPid, bool &updateScene, bool isMediaPrivacyDevice)
{
    auto itZone = zonesMap_.find(zoneId);
    if (itZone == zonesMap_.end() || itZone->second == nullptr) {
        AUDIO_INFO_LOG("Can not find focus, no need to reactivate audio interrupt for pid: %{public}d", callerPid);
        return;
    }
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList = itZone->second->audioFocusInfoList;

    /* The focus of a single stream should be managed by audio session focus.
    1. This mainly handles streams that already exist before audio session activation.
    2. and to handle the state transition when the audio session resumes from a paused state.
    */
    auto isStreamFocusPresent = [&](const std::pair<AudioInterrupt, AudioFocuState> &pair) {
        return pair.first.pid == callerPid && pair.second == ACTIVE;
    };

    bool tempUpdateScene = false;
    for (const auto &it : audioFocusInfoList) {
        if (isStreamFocusPresent(it)) {
            updateScene = true;
            int32_t ret = ActivateAudioInterruptCoreProcedure(zoneId, it.first, true, tempUpdateScene,
                isMediaPrivacyDevice);
            if (ret != SUCCESS) {
                AUDIO_ERR_LOG("ActivateAudioInterruptCoreProcedure failed for pid = %{public}d", callerPid);
                StreamDfxManager::GetInstance().SendAudioErrorEvent(it.first.uid,
                    INTERRUPT_START_OPERATION_FAILED, "ActivateAudioInterruptCoreProcedure failed", false);
            }
        }
    }

    if (updateScene) {
        // resume if other session was forced paused or ducked
        ResumeAudioFocusList(zoneId, false, false, isMediaPrivacyDevice);
    }
}

bool AudioInterruptService::ShouldBypassAudioSessionFocus(const int32_t zoneId, const AudioInterrupt &incomingInterrupt)
{
    AUDIO_INFO_LOG("incomingInterrupt info: pid = %{public}d, isAudioSessionInterrupt = %{public}d,"
                   "streamId = %{public}u, streamType = %{public}d",
                   incomingInterrupt.pid,
                   incomingInterrupt.isAudioSessionInterrupt,
                   incomingInterrupt.streamId,
                   incomingInterrupt.audioFocusType.streamType);
    if (!HasAudioSessionFakeInterrupt(zoneId, incomingInterrupt.pid)) {
        return false;
    }

    if (incomingInterrupt.isAudioSessionInterrupt) {
        return false;
    }

    if (sessionService_.ShouldBypassFocusForStream(incomingInterrupt)) {
        StreamUsage sessionUsage = sessionService_.GetAudioSessionStreamUsage(incomingInterrupt.pid);
        if (sessionUsage == STREAM_USAGE_VOICE_COMMUNICATION &&
            incomingInterrupt.audioFocusType.streamType == STREAM_RING) {
            activateNeedDelay_ = true;
        }
        return true;
    }

    return false;
}

bool AudioInterruptService::TryHandleStreamCallbackInSession(
    const int32_t zoneId, const AudioInterrupt &incomingInterrupt)
{
    bool isRecord = incomingInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID;
    if (handler_ == nullptr) {
        AUDIO_ERR_LOG("AudioPolicyServerHandler is nullptr");
        StreamDfxManager::GetInstance().SendAudioErrorEvent(incomingInterrupt.uid,
            isRecord ? RECORD_INTERRUPT_CALLBACK_NULL_POINTER : INTERRUPT_CALLBACK_NULL_POINTER,
            "AudioPolicyServerHandler is nullptr", false);
        return false;
    }

    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG((itZone != zonesMap_.end()) && (itZone->second != nullptr), false,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(incomingInterrupt.uid,
            isRecord ? RECORD_INTERRUPT_QUERY_NULL_POINTER : INTERRUPT_QUERY_NULL_POINTER,
            "can not find zone", false),
        "can not find zone");
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList = itZone->second->audioFocusInfoList;

    auto isAudioSessionFocusPresent = [&incomingInterrupt](const std::pair<AudioInterrupt, AudioFocuState> &pair) {
        return pair.first.pid == incomingInterrupt.pid && pair.first.isAudioSessionInterrupt &&
               (pair.second == AudioFocuState::PAUSE || pair.second == AudioFocuState::DUCK);
    };
    auto iter = std::find_if(audioFocusInfoList.begin(), audioFocusInfoList.end(), isAudioSessionFocusPresent);
    if (iter == audioFocusInfoList.end()) {
        return true;
    }

    if (iter->second == AudioFocuState::DUCK) {
        InterruptEventInternal interruptEvent = sessionService_.GetFakeFocusInterruptEvent(iter->first.pid);
        handler_->SendInterruptEventWithStreamIdCallback(interruptEvent, incomingInterrupt.streamId);
    }

    if (iter->second == AudioFocuState::PAUSE) {
        InterruptEventInternal interruptEvent {INTERRUPT_TYPE_END, INTERRUPT_FORCE, INTERRUPT_HINT_PAUSE, 1.0f};
        handler_->SendInterruptEventWithStreamIdCallback(interruptEvent, incomingInterrupt.streamId);
        return false;
    }
    return true;
}

AudioFocuState AudioInterruptService::GetNewIncomingState(InterruptHint hintType, AudioFocuState oldState)
{
    auto pos = HINT_STATE_MAP.find(hintType);
    AudioFocuState newState = (pos == HINT_STATE_MAP.end()) ? ACTIVE : pos->second;
    return (newState > oldState) ? newState : oldState;
}

bool AudioInterruptService::IsLowestPriorityRecording(const AudioInterrupt &audioInterrupt)
{
    if (audioInterrupt.currencySources.sourcesTypes.size() == 1 &&
        audioInterrupt.currencySources.sourcesTypes[0] == SOURCE_TYPE_INVALID) {
        AUDIO_INFO_LOG("PEELING AUDIO IsLowestPriorityRecording:%{public}d", audioInterrupt.streamId);
        return true;
    }
    return false;
}

bool AudioInterruptService::IsRecordingInterruption(const AudioInterrupt &audioInterrupt)
{
    return audioInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID ? true : false;
}

void AudioInterruptService::CheckIncommingFoucsValidity(AudioFocusEntry &focusEntry,
    const AudioInterrupt &incomingInterrupt, std::vector<SourceType> incomingConcurrentSources)
{
    CHECK_AND_RETURN_LOG(interruptClients_.find(incomingInterrupt.streamId) != interruptClients_.end(),
        "interruptClients is nullptr");
    auto uid = interruptClients_[incomingInterrupt.streamId]->GetCallingUid();
    if (IsRecordingInterruption(incomingInterrupt) && incomingConcurrentSources.size() != 0 &&
        (uid == THP_EXTRA_SA_UID || uid == MEDIA_SA_UID)) {
            focusEntry.actionOn = INCOMING;
            focusEntry.isReject = true;
    }
}

void AudioInterruptService::SendInterruptEventToIncomingStream(InterruptEventInternal &interruptEvent,
    const AudioInterrupt &incomingInterrupt)
{
    if (interruptEvent.hintType != INTERRUPT_HINT_NONE) {
        HILOG_COMM_INFO("[SendInterruptEventToIncomingStream]OnInterrupt for incoming streamId: %{public}d, "
            "hintType: %{public}d", incomingInterrupt.streamId, interruptEvent.hintType);
        SendInterruptEventCallback(interruptEvent, incomingInterrupt.streamId, incomingInterrupt);
    }
}

void AudioInterruptService::AddToAudioFocusInfoList(std::shared_ptr<AudioInterruptZone> &audioInterruptZone,
    const int32_t &zoneId, const AudioInterrupt &incomingInterrupt, const AudioFocuState &incomingState)
{
    if (incomingState == STOP) {
        // Deny incoming. No need to add it.
        return;
    }

    audioInterruptZone->zoneId = zoneId;
    audioInterruptZone->audioFocusInfoList.emplace_back(std::make_pair(incomingInterrupt, incomingState));
    zonesMap_[zoneId] = audioInterruptZone;
    SendFocusChangeEvent(zoneId, AudioPolicyServerHandler::REQUEST_CALLBACK_CATEGORY, incomingInterrupt);
    SendActiveVolumeTypeChangeEvent(zoneId);
    if (sessionService_.IsAudioSessionActivated(incomingInterrupt.pid)) {
        sessionService_.AddStreamInfo({incomingInterrupt, incomingState});
    }
}

void AudioInterruptService::HandleIncomingState(const int32_t &zoneId, const AudioFocuState &incomingState,
    InterruptEventInternal &interruptEvent, const AudioInterrupt &incomingInterrupt,
    bool isMediaPrivacyDevice)
{
    if (incomingState == STOP) {
        interruptEvent.hintType = INTERRUPT_HINT_STOP;
    } else {
        if (incomingState == PAUSE) {
            interruptEvent.hintType = INTERRUPT_HINT_PAUSE;
        } else if (incomingState == DUCK) {
            interruptEvent.hintType = INTERRUPT_HINT_DUCK;
            interruptEvent.duckVolume = GetDuckFactorForStreams(incomingInterrupt, incomingInterrupt); // to do.
        } else if (incomingState == MUTED) {
            interruptEvent.hintType = INTERRUPT_HINT_MUTE;
        }
        // Handle existing focus state
        ProcessActiveInterrupt(zoneId, incomingInterrupt, isMediaPrivacyDevice);
        if (interruptDfx_ != nullptr) {
            interruptDfx_->DelayCheckMuteStreamInterrupt(incomingInterrupt.streamId);
        }
    }
}

AudioScene AudioInterruptService::MapToTargetAudioScene(const AudioScene audioScene) const
{
    if (audioScene == AUDIO_SCENE_CALL_WAITING_TONE) {
        return AUDIO_SCENE_RINGING;
    }
    return audioScene;
}

AudioScene AudioInterruptService::GetHighestPriorityAudioScene(const int32_t zoneId) const
{
    AudioScene audioScene = AUDIO_SCENE_DEFAULT;

    auto itZone = zonesMap_.find(zoneId);
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
    if (itZone != zonesMap_.end() && itZone->second != nullptr) {
        audioFocusInfoList = itZone->second->audioFocusInfoList;
    }
    for (const auto &[interrupt, focuState] : audioFocusInfoList) {
        if (focuState == AudioFocuState::STANDBY) {
            AUDIO_INFO_LOG("the stream %{public}u focus state is standby, skip it.",
                interrupt.streamId);
            continue;
        }
        if (interrupt.isAudioSessionInterrupt) {
            audioScene = GetHighestPriorityAudioSceneFromAudioSession(interrupt, audioScene);
            continue;
        }
        AudioScene itAudioScene = GetAudioSceneFromAudioInterrupt(interrupt);
        if (AudioInterruptUtils::IsInterPhoneInterrupt(interrupt) &&
            focuState != ACTIVE && focuState != DUCK) {
            itAudioScene = AUDIO_SCENE_DEFAULT;
        }
        int32_t itAudioScenePriority = GetAudioScenePriority(itAudioScene);
        int32_t audioScenePriority = GetAudioScenePriority(audioScene);
        if (itAudioScenePriority >= audioScenePriority) {
            audioScene = itAudioScene;
            audioScenePriority = itAudioScenePriority;
            formerUid_.store(ownerUid_);
            ownerPid_ = interrupt.pid;
            ownerUid_ = interrupt.uid;
        }
    }
    return MapToTargetAudioScene(audioScene);
}

AudioScene AudioInterruptService::GetHighestPriorityAudioSceneFromAudioSession(
    const AudioInterrupt &audioInterrupt, const AudioScene &audioScene) const
{
    int32_t audioScenePriority = GetAudioScenePriority(audioScene);
    AudioScene finalAudioScene = audioScene;
    bool hasRingtoneInVoip = false;

    // Handle streams in audio session
    const auto &streamsInSession = sessionService_.GetStreams(audioInterrupt.pid);
    for (const auto &[stream, state] : streamsInSession) {
        if (state == AudioFocuState::STANDBY) {
            AUDIO_INFO_LOG("the stream %{public}u focus state is standby, skip it.",
                stream.streamId);
            continue;
        }
        AudioScene innerAudioScene = GetAudioSceneFromAudioInterrupt(stream);
        int32_t innerAudioScenePriority = GetAudioScenePriority(innerAudioScene);
        if (innerAudioScenePriority >= audioScenePriority) {
            finalAudioScene = innerAudioScene;
            audioScenePriority = innerAudioScenePriority;
            formerUid_.store(ownerUid_);
            ownerPid_ = audioInterrupt.pid;
            ownerUid_ = audioInterrupt.uid;
        }

        // In the VoIP session scene, the STREAM_VOICE_RING AudioScene should be kept independent
        if (stream.audioFocusType.streamType == STREAM_RING &&
            audioInterrupt.audioFocusType.streamType == STREAM_VOICE_COMMUNICATION) {
            hasRingtoneInVoip = true;
        }
    }

    if (hasRingtoneInVoip) {
        return finalAudioScene;
    }

    // Update audio scene for audio session fake audioInterrupt
    AudioScene itAudioScene = GetAudioSceneFromAudioInterrupt(audioInterrupt);
    int32_t itAudioScenePriority = GetAudioScenePriority(itAudioScene);
    if (itAudioScenePriority >= audioScenePriority) {
        finalAudioScene = itAudioScene;
        audioScenePriority = itAudioScenePriority;
        formerUid_.store(ownerUid_);
        ownerPid_ = audioInterrupt.pid;
        ownerUid_ = audioInterrupt.uid;
    }

    return finalAudioScene;
}

bool AudioInterruptService::HadVoipStatus(const AudioInterrupt &audioInterrupt,
    const std::list<std::pair<AudioInterrupt, AudioFocuState>> &audioFocusInfoList)
{
    for (const auto &[interrupt, focusState] : audioFocusInfoList) {
        if (audioInterrupt.pid == interrupt.pid && focusState == PLACEHOLDER &&
            interrupt.audioFocusType.streamType == STREAM_VOICE_COMMUNICATION &&
            interrupt.streamId != audioInterrupt.streamId) {
            AUDIO_WARNING_LOG("The audio session pid: %{public}d had voip status", audioInterrupt.pid);
            return true;
        }
    }
    return false;
}

// LCOV_EXCL_STOP
void AudioInterruptService::DeactivateAudioInterruptInternal(const int32_t zoneId,
    const AudioInterrupt &audioInterrupt, bool isSessionTimeout, bool isMediaPrivacyDevice)
{
    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_RETURN_LOG((itZone != zonesMap_.end()) && (itZone->second != nullptr), "can not find zone");
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList = itZone->second->audioFocusInfoList;

    bool needPlaceHolder = CheckNeedPlaceHolder(audioInterrupt, audioFocusInfoList);

    WriteStopDfxMsg(audioInterrupt);
    auto isPresent = [audioInterrupt] (const std::pair<AudioInterrupt, AudioFocuState> &pair) {
        return pair.first.IsSameAudioInterrupt(audioInterrupt);
    };
    StopDeactivateInterruptMonitor(audioInterrupt.streamId);
    auto iter = std::find_if(audioFocusInfoList.begin(), audioFocusInfoList.end(), isPresent);
    if (iter != audioFocusInfoList.end()) {
        if (needPlaceHolder) {
            // Change the state to PLACEHOLDER because of the active audio session.
            // No need to release interrupt until the audio session is deactivated.
            iter->second = PLACEHOLDER;
            itZone->second->audioFocusInfoList = audioFocusInfoList;
            zonesMap_[zoneId] = itZone->second;
            SendActiveVolumeTypeChangeEvent(zoneId);
            AUDIO_INFO_LOG("Change the state of streamId %{public}u to PLACEHOLDER! (pid %{public}d)",
                audioInterrupt.streamId, audioInterrupt.pid);
            HandleInterruptDfxEvent(audioInterrupt);
            return;
        }
        if (iter->second == MUTED) {
            ResetInterruptMuteState(audioInterrupt);
        }
        ResetNonInterruptControl(audioInterrupt);
        muteAudioFocus_.erase(iter->first.streamId);
        audioFocusInfoList.erase(iter);
        itZone->second->zoneId = zoneId;
        itZone->second->audioFocusInfoList = audioFocusInfoList;
        zonesMap_[zoneId] = itZone->second;
        SendFocusChangeEvent(zoneId, AudioPolicyServerHandler::ABANDON_CALLBACK_CATEGORY, audioInterrupt);
        SendActiveVolumeTypeChangeEvent(zoneId);
        isGetFocusForLog_ = true;
        HandleInterruptDfxEvent(audioInterrupt, isSessionTimeout);
    } else {
        // If it was not in the audioFocusInfoList, no need to take any action on other sessions, just return.
        AUDIO_DEBUG_LOG("stream (streamId %{public}u) is not active now", audioInterrupt.streamId);
        return;
    }
    RemoveSuggestionRecord(audioInterrupt);
    DeactivateAudioInterruptInternalContinue(zoneId, isSessionTimeout, isMediaPrivacyDevice);
    RemoveMuteCheckRecord(audioInterrupt);
    StopPausedStreamMonitor(audioInterrupt.streamId);
}

bool AudioInterruptService::CheckNeedPlaceHolder(const AudioInterrupt &audioInterrupt,
    const std::list<std::pair<AudioInterrupt, AudioFocuState>> &audioFocusInfoList)
{
    bool needPlaceHolder = false;
    if (sessionService_.IsAudioSessionActivated(audioInterrupt.pid)) {
        // if this stream is the last renderer for audio session, change the state to PLACEHOLDER.
        sessionService_.RemoveStreamInfo(audioInterrupt.pid, audioInterrupt.streamId);

        needPlaceHolder = !audioInterrupt.isAudioSessionInterrupt &&
            audioInterrupt.audioFocusType.streamType != STREAM_DEFAULT &&
            !sessionService_.ShouldExcludeStreamType(audioInterrupt) &&
            sessionService_.IsAudioRendererEmpty(audioInterrupt.pid) &&
            !HadVoipStatus(audioInterrupt, audioFocusInfoList) &&
            !IsIndependentStrategyValid(audioInterrupt);
    }
    return needPlaceHolder;
}

void AudioInterruptService::DeactivateAudioInterruptInternalContinue(const int32_t zoneId,
    bool isSessionTimeout, bool isMediaPrivacyDevice)
{
    auto itZone = zonesMap_.find(zoneId);
    if (itZone->second->context.focusStrategy_ == AudioZoneFocusStrategy::DISTRIBUTED_FOCUS_STRATEGY) {
        HILOG_COMM_INFO("[DeactivateAudioInterruptInternal]zone: %{public}d distributed focus strategy not "
            "resume when deactivate interrupt", itZone->first);
        isGetFocusForLog_ = false;
        return;
    }
    // resume if other session was forced paused or ducked
    ResumeAudioFocusList(zoneId, isSessionTimeout, false, isMediaPrivacyDevice);
    isGetFocusForLog_ = false;

    return;
}

bool AudioInterruptService::UpdateAudioSceneFromInterrupt(const AudioScene audioScene,
    AudioInterruptChangeType changeType, int32_t zoneId, bool notFromInterrupt, bool isInternal)
{
    Trace trace("AudioInterruptService::UpdateAudioSceneFromInterrupt");
    CHECK_AND_RETURN_RET_LOG(policyServer_ != nullptr, false, "policyServer nullptr");
    CHECK_AND_RETURN_RET_LOG(zoneId == ZONEID_DEFAULT, false, "zoneId %{public}d is not default", zoneId);
    int32_t scene = AUDIO_SCENE_INVALID;
    policyServer_->GetAudioScene(scene);
    AudioScene currentAudioScene = static_cast<AudioScene>(scene);
    if (currentAudioScene != audioScene || (formerUid_.load() != -1 && formerUid_.load() != ownerUid_)) {
        HILOG_COMM_INFO("[UpdateAudioSceneFromInterrupt]currentScene: %{public}d, targetScene: %{public}d, "
            "changeType: %{public}d", currentAudioScene, audioScene, changeType);
        if (handler_ != nullptr && currentAudioScene == AUDIO_SCENE_PHONE_CHAT) {
            AudioInjectorPolicy &audioInjectorPolicy = AudioInjectorPolicy::GetInstance();
            audioInjectorPolicy.SendInterruptEventToInjectorStreams(handler_);
        }
    }

    switch (changeType) {
        case ACTIVATE_AUDIO_INTERRUPT:
            break;
        case DEACTIVATE_AUDIO_INTERRUPT:
            if (GetAudioScenePriority(audioScene) >= GetAudioScenePriority(currentAudioScene)) {
                AudioSceneManager::GetInstance().SetAudioSceneOwnerUid(audioScene == 0 ? 0 : ownerUid_);
                return false;
            }
            break;
        default:
            AUDIO_ERR_LOG("unexpected changeType: %{public}d", changeType);
            return false;
    }
    CHECK_AND_RETURN_RET(notFromInterrupt, true);
    policyServer_->SetAudioSceneInternal(audioScene, ownerUid_, ownerPid_, isInternal);
    return false;
}

bool AudioInterruptService::EvaluateWhetherContinue(const AudioInterrupt &incoming, const AudioInterrupt
    &inprocessing, AudioFocusEntry &focusEntry, bool bConcurrency)
{
    if (focusEntry.hintType == INTERRUPT_HINT_MUTE) {
        CHECK_AND_RETURN_RET(!bConcurrency, true);
        AUDIO_INFO_LOG("sessionId: %{public}u can not skip", inprocessing.streamId);
        return false;
    }

    if (CanMixForSession(incoming, inprocessing, focusEntry) ||
        ((focusEntry.hintType == INTERRUPT_HINT_PAUSE || focusEntry.hintType == INTERRUPT_HINT_STOP) && bConcurrency)) {
        return true;
    }
    UpdateHintTypeForExistingSession(incoming, focusEntry);
    if (IsGameAvoidCallbackCase(incoming) &&
        focusEntry.hintType == INTERRUPT_HINT_STOP) {
        focusEntry.hintType = INTERRUPT_HINT_PAUSE;
        AUDIO_INFO_LOG("focusEntry.hintType: %{public}d", focusEntry.hintType);
    }
    StopEventInResumeFocus(incoming, inprocessing, focusEntry);
    return false;
}

std::list<std::pair<AudioInterrupt, AudioFocuState>> AudioInterruptService::SimulateFocusEntry(const int32_t zoneId)
{
    AUDIO_INFO_LOG("Simulate in");
    std::list<std::pair<AudioInterrupt, AudioFocuState>> newAudioFocuInfoList;
    auto itZone = zonesMap_.find(zoneId);
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
    if (itZone != zonesMap_.end() && itZone->second != nullptr) {
        audioFocusInfoList = itZone->second->audioFocusInfoList;
    }

    for (auto iterActive = audioFocusInfoList.begin(); iterActive != audioFocusInfoList.end(); ++iterActive) {
        AudioInterrupt incoming = iterActive->first;
        AudioFocuState incomingState = ACTIVE;
        if (iterActive->second == AudioFocuState::STANDBY) {
            newAudioFocuInfoList.emplace_back(std::make_pair(incoming, iterActive->second));
            AUDIO_INFO_LOG("the incoming stream %{public}u focus state is standby, push in directly",
                iterActive->first.streamId);
            continue;
        }
        SourceType incomingSourceType = incoming.audioFocusType.sourceType;
        std::vector<SourceType> incomingConcurrentSources = incoming.currencySources.sourcesTypes;
        std::list<std::pair<AudioInterrupt, AudioFocuState>> tmpAudioFocuInfoList = newAudioFocuInfoList;
        for (auto iter = newAudioFocuInfoList.begin(); iter != newAudioFocuInfoList.end(); ++iter) {
            AudioInterrupt inprocessing = iter->first;
            CHECK_AND_CONTINUE_LOG(iter->second != AudioFocuState::STANDBY, "the current stream %{public}u focus "
                "state is standby, ignore directly", iter->first.streamId);
            if (IsSameAppInShareMode(incoming, inprocessing) || iter->second == PLACEHOLDER) { continue; }
            auto audioFocusTypePair = std::make_pair(inprocessing.audioFocusType, incoming.audioFocusType);
            if (focusCfgMap_.find(audioFocusTypePair) == focusCfgMap_.end()) {
                AUDIO_WARNING_LOG("focus type is invalid");
                incomingState = iterActive->second;
                break;
            }
            AudioFocusEntry focusEntry = focusCfgMap_[audioFocusTypePair];
            UpdateAudioFocusStrategy(inprocessing, incoming, focusEntry);
            SourceType existSourceType = inprocessing.audioFocusType.sourceType;
            std::vector<SourceType> existConcurrentSources = inprocessing.currencySources.sourcesTypes;
            bool bConcurrency = IsAudioSourceConcurrency(existSourceType, incomingSourceType,
                existConcurrentSources, incomingConcurrentSources);
            if (EvaluateWhetherContinue(incoming, inprocessing, focusEntry, bConcurrency)) { continue; }
            if (focusEntry.hintType == INTERRUPT_HINT_STOP && IsGameAvoidCallbackCase(inprocessing)) {
                focusEntry.hintType = INTERRUPT_HINT_PAUSE;
            }
            MuteCheckFocusStrategy(focusEntry, *iter, incoming);
            CHECK_AND_CONTINUE(UpdateFocusStateByHintType(focusEntry, iter->second, incomingState));
        }

        if (incomingState == PAUSE) { newAudioFocuInfoList = tmpAudioFocuInfoList; }
        if (iterActive->second == PLACEHOLDER) { incomingState = PLACEHOLDER; }
        newAudioFocuInfoList.emplace_back(std::make_pair(incoming, incomingState));
    }

    return newAudioFocuInfoList;
}

void AudioInterruptService::StopEventInResumeFocus(const AudioInterrupt &incoming, const AudioInterrupt &inprocessing,
    AudioFocusEntry &focusEntry)
{
    CHECK_AND_RETURN(interruptDfx_ != nullptr);
    CHECK_AND_RETURN(focusEntry.hintType == INTERRUPT_HINT_STOP);
    interruptDfx_->StopEventInResumeFocus(incoming, inprocessing, focusEntry);
}

bool AudioInterruptService::UpdateFocusStateByHintType(const AudioFocusEntry &focusEntry,
    AudioFocuState &activeState, AudioFocuState &incomingState)
{
    auto pos = HINT_STATE_MAP.find(focusEntry.hintType);
    if (pos == HINT_STATE_MAP.end()) {
        return false;
    }
    if (focusEntry.actionOn == CURRENT) {
        activeState = (pos->second > activeState) ? pos->second : activeState;
    } else if (focusEntry.actionOn == INCOMING) {
        AudioFocuState newState = pos->second;
        incomingState = (newState > incomingState) ? newState : incomingState;
    }
    return true;
}

float AudioInterruptService::GetDuckFactorForStreams(const AudioInterrupt &first,
    const AudioInterrupt &second) const
{
    if (first.audioFocusType.streamType == STREAM_ACCESSIBILITY ||
        second.audioFocusType.streamType == STREAM_ACCESSIBILITY) {
        return accessibilityDuckFactor_.load();
    }
    return duckFactor_.load();
}

void AudioInterruptService::SendInterruptEvent(AudioFocuState oldState, AudioFocuState newState,
    std::list<std::pair<AudioInterrupt, AudioFocuState>>::iterator &iterActive, bool &removeFocusInfo,
    bool isMediaPrivacyDevice)
{
    AudioInterrupt audioInterrupt = iterActive->first;

    CHECK_AND_CALL_FUNC_RETURN_LOG(handler_ != nullptr,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
            INTERRUPT_CALLBACK_NULL_POINTER, "handler is nullptr", false),
        "handler is nullptr");

    SendInterruptEventByState(oldState, newState, audioInterrupt, removeFocusInfo, isMediaPrivacyDevice);
    iterActive->second = newState;
}

void AudioInterruptService::SendInterruptEventByState(AudioFocuState oldState, AudioFocuState newState,
    const AudioInterrupt &audioInterrupt, bool &removeFocusInfo, bool isMediaPrivacyDevice)
{
    uint32_t streamId = audioInterrupt.streamId;
    // RESUME event should be INTERRUPT_SHARE. But mark it as INTERRUPT_FORCE here for state checking.
    // The force type will be changed to INTERRUPT_SHARE in client.
    InterruptEventInternal forceActive {INTERRUPT_TYPE_END, INTERRUPT_FORCE, INTERRUPT_HINT_RESUME, 1.0f};
    InterruptEventInternal forceUnduck {INTERRUPT_TYPE_END, INTERRUPT_FORCE, INTERRUPT_HINT_UNDUCK, 1.0f};
    InterruptEventInternal forceDuck {INTERRUPT_TYPE_END, INTERRUPT_FORCE, INTERRUPT_HINT_DUCK,
        GetDuckFactorForStreams(audioInterrupt, audioInterrupt)}; // to do
    InterruptEventInternal forcePause {INTERRUPT_TYPE_END, INTERRUPT_FORCE, INTERRUPT_HINT_PAUSE, 1.0f};
    InterruptEventInternal forceMute {INTERRUPT_TYPE_END, INTERRUPT_FORCE, INTERRUPT_HINT_MUTE, 1.0f};
    InterruptEventInternal forceUnmute {INTERRUPT_TYPE_END, INTERRUPT_FORCE, INTERRUPT_HINT_UNMUTE, 1.0f};
    switch (newState) {
        case ACTIVE:
            if (oldState == PAUSE) {
                HandleResumeFromPause(audioInterrupt, forceActive, newState, removeFocusInfo, isMediaPrivacyDevice);
            } else if (oldState == DUCK) {
                SendInterruptEventCallback(forceUnduck, streamId, audioInterrupt);
            } else if (oldState == MUTED) {
                SendInterruptEventCallback(forceUnmute, streamId, audioInterrupt);
            }
            break;
        case DUCK:
            if (oldState == PAUSE) {
                HandleResumeFromPause(audioInterrupt, forceActive, newState, removeFocusInfo, isMediaPrivacyDevice);
            } else if (oldState == ACTIVE) {
                SendInterruptEventCallback(forceDuck, streamId, audioInterrupt);
            } else if (oldState == MUTED) {
                SendInterruptEventCallback(forceDuck, streamId, audioInterrupt);
                SendInterruptEventCallback(forceUnmute, streamId, audioInterrupt);
            }
            break;
        case PAUSE:
            if (oldState == DUCK) {
                SendInterruptEventCallback(forceUnduck, streamId, audioInterrupt);
            } else if (oldState == MUTED) {
                SendInterruptEventCallback(forceUnmute, streamId, audioInterrupt);
            }
            SendInterruptEventCallback(forcePause, streamId, audioInterrupt);
            break;
        case MUTED:
            SendInterruptEventCallback(forceMute, streamId, audioInterrupt);
            if (oldState == DUCK) {
                SendInterruptEventCallback(forceUnduck, streamId, audioInterrupt);
            } else if (oldState == PAUSE) {
                SendInterruptEventCallback(forceActive, streamId, audioInterrupt);
                removeFocusInfo = true;
            }
            break;
        default:
            break;
    }
}

void AudioInterruptService::SendInterruptEventCallback(const InterruptEventInternal &interruptEvent,
    const uint32_t &streamId, const AudioInterrupt &audioInterrupt)
{
    CollectInterruptDfx(interruptEvent, audioInterrupt);
    CHECK_AND_RETURN_LOG(audioInterrupt.deviceTag == "", "focus injected no need send callback");

    if (interruptEvent.hintType == INTERRUPT_HINT_STOP) {
        muteAudioFocus_.erase(streamId);
    }

    if (interruptEvent.hintType == INTERRUPT_HINT_STOP || interruptEvent.hintType == INTERRUPT_HINT_RESUME) {
        StopPausedStreamMonitor(streamId);
    }

    if ((interruptEvent.hintType == INTERRUPT_HINT_MUTE || interruptEvent.hintType == INTERRUPT_HINT_UNMUTE)) {
        bool isMuted = false;
        bool muteFlag = interruptEvent.hintType == INTERRUPT_HINT_MUTE;
        if (audioInterrupt.behaviorFlags_.muteWhenInterruptFlag) {
            HandleMuteInterruptEvent(audioInterrupt, muteFlag);
            isMuted = true;
        }
        if (audioInterrupt.strategy == InterruptStrategy::MUTE) {
            SetLatestMuteState(audioInterrupt, muteFlag);
            isMuted = true;
        }
        if (!isMuted) {
            HandleMuteInterruptEvent(audioInterrupt, muteFlag);
            AUDIO_INFO_LOG("Handle the mute interrupt without sending a callback.");
            return;
        }
    }

    if (handler_ == nullptr) {
        AUDIO_ERR_LOG("AudioPolicyServerHandler is nullptr");
        StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
            INTERRUPT_CALLBACK_NULL_POINTER, "AudioPolicyServerHandler is nullptr", false);
        return;
    }
    if (audioInterrupt.isAudioSessionInterrupt) {
        SendAudioSessionInterruptEventCallback(interruptEvent, audioInterrupt);
        if (interruptEvent.hintType == INTERRUPT_HINT_PAUSE || interruptEvent.hintType == INTERRUPT_HINT_STOP) {
            RemovePidSuggestionRecord(audioInterrupt.pid);
        }
    } else {
        handler_->SendInterruptEventWithStreamIdCallback(interruptEvent, streamId);
        if (interruptEvent.hintType == INTERRUPT_HINT_PAUSE || interruptEvent.hintType == INTERRUPT_HINT_STOP) {
            RemoveStreamIdSuggestionRecord(streamId);
        }
        SetStreamInterruptMute(interruptEvent, streamId, audioInterrupt);
        PostInterruptResponseCheckAction(interruptEvent, audioInterrupt);
    }
}

void AudioInterruptService::CollectInterruptDfx(const InterruptEventInternal &interruptEvent,
    const AudioInterrupt &audioInterrupt)
{
    CHECK_AND_CALL_FUNC_RETURN_LOG(dfxCollector_ != nullptr,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
            INTERRUPT_CALLBACK_NULL_POINTER, "dfxCollector is null", false),
        "dfxCollector is null");
    AUDIO_INFO_LOG("hintType= %{public}d", interruptEvent.hintType);
    InterruptDfxBuilder dfxBuilder;
    auto& [infoIdx, effectIdx] = dfxCollector_->GetDfxIndexes(audioInterrupt.streamId);

    auto pos = HINT_STAGE_MAP.find(interruptEvent.hintType);
    auto stage = (pos == HINT_STAGE_MAP.end()) ? INTERRUPT_STAGE_STOPPED : pos->second;
    dfxBuilder.WriteActionMsg(infoIdx, effectIdx, stage);
    dfxCollector_->AddDfxMsg(audioInterrupt.streamId, dfxBuilder.GetResult());
}

void AudioInterruptService::SendAudioSessionInterruptEventCallback(
    const InterruptEventInternal &interruptEvent, const AudioInterrupt &audioInterrupt)
{
    if (handler_ == nullptr) {
        AUDIO_ERR_LOG("AudioPolicyServerHandler is nullptr");
        return;
    }

    CHECK_AND_RETURN_LOG(audioInterrupt.deviceTag == "", "focus injected no need send callback");

    /*
    For audio session focus, the session's callbacks must be processed first,
    then process all stream callbacks managed under that session.
    */
    // Processes the situation where the audio session fake interrupt is preempted by other applications.
    if (sessionService_.ShouldAudioSessionProcessHintType(interruptEvent.hintType)) {
        sessionService_.SetFakeFocusInterruptEvent(audioInterrupt.pid, interruptEvent);
        handler_->SendInterruptEventCallbackForAudioSession(interruptEvent, audioInterrupt);
        // Simulate the deactivation of the audio session.
        if (interruptEvent.hintType == INTERRUPT_HINT_STOP || interruptEvent.hintType == INTERRUPT_HINT_RESUME) {
            DeactivateAudioSessionInFakeFocusMode(audioInterrupt.pid, interruptEvent.hintType);
        }
    }
    /*
    Callback for all streams when the audio session's fake interrupt state changes.
    INTERRUPT_HINT_STOP should not be processed here, because the audio session has been deactivated.
    */
    if (sessionService_.ShouldAudioStreamProcessHintType(interruptEvent.hintType)) {
        const auto &audioInterruptsPair = sessionService_.GetStreams(audioInterrupt.pid);
        for (const auto &[stream, state] : audioInterruptsPair) {
            handler_->SendInterruptEventWithStreamIdCallback(interruptEvent, stream.streamId);
        }
    }
}

bool AudioInterruptService::IsHandleIter(
    std::list<std::pair<AudioInterrupt, AudioFocuState>>::iterator &iterActive, AudioFocuState oldState,
    std::list<std::pair<AudioInterrupt, AudioFocuState>>::iterator &iterNew, bool isExistActiveInjectFocus)
{
    // When distributed focus sync, at most only one focus can be restored as active.
    if (iterNew->first.deviceTag != "" && isExistActiveInjectFocus &&
        iterNew->second == ACTIVE && oldState == PAUSE) {
        ++iterActive;
        ++iterNew;
        return true;
    }

    if (oldState == PAUSEDBYREMOTE) {
        AUDIO_INFO_LOG("old State is PAUSEDBYREMOTE");
        ++iterActive;
        ++iterNew;
        return true;
    }
    return false;
}

bool AudioInterruptService::IsActiveInjectFocusExist(
    const std::list<std::pair<AudioInterrupt, AudioFocuState>> &audioFocusInfoList)
{
    for (const auto &item : audioFocusInfoList) {
        CHECK_AND_RETURN_RET(item.first.deviceTag == "" || item.second != ACTIVE, true);
    }
    return false;
}

void AudioInterruptService::ResumeAudioFocusList(const int32_t zoneId, bool isSessionTimeout,
    bool isDeferredCheck, bool isMediaPrivacyDevice)
{
    AudioScene highestPriorityAudioScene = AUDIO_SCENE_DEFAULT;
    auto itZone = zonesMap_.find(zoneId);
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
    if (itZone != zonesMap_.end() && itZone->second != nullptr) {
        audioFocusInfoList = itZone->second->audioFocusInfoList;
    }
    
    for (const auto& focusInfo : audioFocusInfoList) {
        if (focusInfo.second == AudioFocuState::STANDBY) {
            AUDIO_INFO_LOG("the stream %{public}u focus state is standby, skip it.",
                focusInfo.first.streamId);
            continue;
        }
        highestPriorityAudioScene = RefreshAudioSceneFromAudioInterrupt(
            focusInfo.first, highestPriorityAudioScene);
    }
    UpdateAudioSceneFromInterrupt(MapToTargetAudioScene(highestPriorityAudioScene),
        DEACTIVATE_AUDIO_INTERRUPT, zoneId);
    
    bool isExistActiveInjectFocus = IsActiveInjectFocusExist(audioFocusInfoList);
    std::list<std::pair<AudioInterrupt, AudioFocuState>> newAudioFocuInfoList = SimulateFocusEntry(zoneId);
    bool hasFocusRemoved = ProcessFocusListIteration(zoneId, isSessionTimeout,
        audioFocusInfoList, newAudioFocuInfoList, isExistActiveInjectFocus, isDeferredCheck, isMediaPrivacyDevice);

    if (itZone != zonesMap_.end() && itZone->second != nullptr) {
        itZone->second->audioFocusInfoList = audioFocusInfoList;
        SendActiveVolumeTypeChangeEvent(zoneId);
    }
    
    if (hasFocusRemoved) {
        PostRefreshAudioSceneAction(zoneId);
    }
}

bool AudioInterruptService::ProcessFocusListIteration(const int32_t zoneId, bool isSessionTimeout,
    std::list<std::pair<AudioInterrupt, AudioFocuState>> &audioFocusInfoList,
    std::list<std::pair<AudioInterrupt, AudioFocuState>> &newAudioFocuInfoList,
    bool isExistActiveInjectFocus, bool isDeferredCheck, bool isMediaPrivacyDevice)
{
    bool hasFocusRemoved = false;
    for (auto iterActive = audioFocusInfoList.begin(), iterNew = newAudioFocuInfoList.begin();
        iterActive != audioFocusInfoList.end() && iterNew != newAudioFocuInfoList.end();) {
        AudioFocuState oldState = iterActive->second;
        CHECK_AND_CONTINUE(!IsHandleIter(iterActive, oldState, iterNew, isExistActiveInjectFocus));
        AudioFocuState newState = iterNew->second;
        bool removeFocusInfo = false;
        if (oldState != newState) {
            if (isSessionTimeout && oldState == PAUSE && (newState == ACTIVE || newState == DUCK)) {
                // When the audio session is timeout, just send unduck event and skip resume event.
                AudioInterrupt interruptToRemove = iterActive->first;
                iterActive = audioFocusInfoList.erase(iterActive);
                iterNew = newAudioFocuInfoList.erase(iterNew);
                AUDIO_INFO_LOG("Audio session time out. Treat resume event as stop event. streamId %{public}d",
                    interruptToRemove.streamId);
                SendSessionTimeOutStopEvent(zoneId, interruptToRemove, audioFocusInfoList);
                continue;
            }
            if (ScheduleDeferredUnmuteOrResume(oldState, newState, iterActive->first, zoneId, isDeferredCheck)) {
                ++iterActive;
                ++iterNew;
                continue;
            }
            AUDIO_INFO_LOG("State change: streamId %{public}d, oldstate %{public}d, "\
                "newState %{public}d", (iterActive->first).streamId, oldState, newState);
            SendInterruptEvent(oldState, newState, iterActive, removeFocusInfo, isMediaPrivacyDevice);
            isExistActiveInjectFocus = (iterNew->first.deviceTag != "" && iterNew->second == ACTIVE) ? true : false;
        }
        if (iterActive->first.deviceTag.empty() && removeFocusInfo && !IsGameAvoidCallbackCase(iterActive->first)) {
            AudioInterrupt interruptToRemove = iterActive->first;
            iterActive = audioFocusInfoList.erase(iterActive);
            iterNew = newAudioFocuInfoList.erase(iterNew);
            AUDIO_INFO_LOG("Remove focus info from focus list, streamId: %{public}d", interruptToRemove.streamId);
            SendFocusChangeEvent(zoneId, AudioPolicyServerHandler::ABANDON_CALLBACK_CATEGORY, interruptToRemove);
            hasFocusRemoved = true;
        } else {
            ++iterActive;
            ++iterNew;
        }
    }
    return hasFocusRemoved;
}

void AudioInterruptService::PostRefreshAudioSceneAction(const int32_t zoneId)
{
    std::shared_ptr<RefreshAudioSceneAction> action =
        std::make_shared<RefreshAudioSceneAction>(shared_from_this(), zoneId);
    CHECK_AND_RETURN_LOG(action != nullptr, "action is nullptr");
    AsyncActionHandler::AsyncActionDesc desc;
    desc.action = std::static_pointer_cast<AsyncActionHandler::AsyncAction>(action);
    desc.delayTimeMs = SET_SCENE_DELAY;
    desc.priority = AsyncActionHandler::ActionPriority::LOW;
    if (asyncHandler_ != nullptr) {
        asyncHandler_->PostAsyncAction(desc);
        AUDIO_INFO_LOG("Post refresh audio scene action for zone %{public}d with 120ms delay", zoneId);
    }
}

AudioScene AudioInterruptService::RefreshAudioSceneFromAudioInterrupt(const AudioInterrupt &audioInterrupt,
    AudioScene &highestPriorityAudioScene)
{
    if (audioInterrupt.isAudioSessionInterrupt) {
        return GetHighestPriorityAudioSceneFromAudioSession(audioInterrupt, highestPriorityAudioScene);
    }

    AudioScene targetAudioScene = GetAudioSceneFromAudioInterrupt(audioInterrupt);
    if (GetAudioScenePriority(targetAudioScene) >= GetAudioScenePriority(highestPriorityAudioScene)) {
        highestPriorityAudioScene = targetAudioScene;
        formerUid_.store(ownerUid_);
        ownerPid_ = audioInterrupt.pid;
        ownerUid_ = audioInterrupt.uid;
    }
    return highestPriorityAudioScene;
}

void AudioInterruptService::RefreshAudioSceneAfterDelay(const int32_t zoneId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto itZone = zonesMap_.find(zoneId);
    if (itZone == zonesMap_.end() || itZone->second == nullptr) {
        AUDIO_INFO_LOG("Zone %{public}d not found or null", zoneId);
        return;
    }

    AudioScene highestPriorityAudioScene = AUDIO_SCENE_DEFAULT;
    for (const auto& focusInfo : itZone->second->audioFocusInfoList) {
        highestPriorityAudioScene = RefreshAudioSceneFromAudioInterrupt(
            focusInfo.first, highestPriorityAudioScene);
    }
    UpdateAudioSceneFromInterrupt(MapToTargetAudioScene(highestPriorityAudioScene),
        DEACTIVATE_AUDIO_INTERRUPT, zoneId);
    AUDIO_INFO_LOG("Refreshed audio scene for zone %{public}d after delay, scene: %{public}d",
        zoneId, highestPriorityAudioScene);
}

bool AudioInterruptService::ScheduleDeferredUnmuteOrResume(AudioFocuState oldState, AudioFocuState newState,
    const AudioInterrupt &audioInterrupt, int32_t zoneId, bool isDeferredCheck)
{
    bool needDefer = ((oldState == MUTED && audioInterrupt.behaviorFlags_.muteWhenInterruptFlag) ||
                      (oldState == PAUSE && audioInterrupt.behaviorFlags_.pauseWhenInterruptFlag)) &&
                      IsAudioStreamActive(newState);
    CHECK_AND_RETURN_RET(needDefer, false);

    CHECK_AND_RETURN_RET(!isDeferredCheck, false);

    uint32_t streamId = audioInterrupt.streamId;
    CHECK_AND_RETURN_RET(deferredResumeStreamIds_.find(streamId) == deferredResumeStreamIds_.end(),
        true, "StreamId %{public}u already pending deferred unmute/resume, skip", streamId);

    deferredResumeStreamIds_.insert(streamId);
    auto audioInterruptService = shared_from_this();
    auto checkTask = [audioInterruptService, streamId, zoneId] {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        CHECK_AND_RETURN_LOG(audioInterruptService != nullptr, "audioInterruptService is nullptr");
        audioInterruptService->DeferredUnmuteOrResumeCheck(streamId, zoneId);
    };
    std::thread(checkTask).detach();
    AUDIO_INFO_LOG("Started deferred unmute/resume for streamId %{public}u with 1s delay", streamId);
    return true;
}

void AudioInterruptService::DeferredUnmuteOrResumeCheck(uint32_t streamId, int32_t zoneId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    deferredResumeStreamIds_.erase(streamId);
    ResumeAudioFocusList(zoneId, false, true);
}

void AudioInterruptService::SendSessionTimeOutStopEvent(const int32_t zoneId, const AudioInterrupt &audioInterrupt,
    const std::list<std::pair<AudioInterrupt, AudioFocuState>> &audioFocusInfoList)
{
    // When the audio session is timeout, change resume event to stop event and delete the interttupt.
    InterruptEventInternal stopEvent {INTERRUPT_TYPE_END, INTERRUPT_FORCE, INTERRUPT_HINT_STOP, 1.0f};
    SendInterruptEventCallback(stopEvent, audioInterrupt.streamId, audioInterrupt);

    auto itZone = zonesMap_.find(zoneId);
    if (itZone != zonesMap_.end() && itZone->second != nullptr) {
        itZone->second->zoneId = zoneId;
        itZone->second->audioFocusInfoList = audioFocusInfoList;
        zonesMap_[zoneId] = itZone->second;
    }
    SendFocusChangeEvent(zoneId, AudioPolicyServerHandler::ABANDON_CALLBACK_CATEGORY, audioInterrupt);
    SendActiveVolumeTypeChangeEvent(zoneId);
}

void AudioInterruptService::SendActiveVolumeTypeChangeEvent(const int32_t zoneId)
{
    CHECK_AND_RETURN_LOG(handler_ != nullptr, "handler is null");

    const uint32_t DEFAUFT_UID = 0;
    AudioStreamType streamInFocus = GetStreamInFocusInternal(DEFAUFT_UID, zoneId);
    streamInFocus = VolumeUtils::GetVolumeTypeFromStreamType(streamInFocus);
    if (activeStreamType_ != streamInFocus) {
        AUDIO_INFO_LOG("old: %{public}d, new: %{public}d", activeStreamType_, streamInFocus);
        activeStreamType_ = streamInFocus;
        handler_->SendActiveVolumeTypeChangeCallback(activeStreamType_);
    }
}

void AudioInterruptService::SendFocusChangeEvent(const int32_t zoneId, int32_t callbackCategory,
    const AudioInterrupt &audioInterrupt)
{
    bool isRecord = audioInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID;
    CHECK_AND_CALL_FUNC_RETURN_LOG(handler_ != nullptr,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
            isRecord ? RECORD_INTERRUPT_CALLBACK_NULL_POINTER : INTERRUPT_CALLBACK_NULL_POINTER,
            "handler is null", false),
        "handler is null");

    auto itZone = zonesMap_.find(zoneId);
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList {};
    if (itZone != zonesMap_.end() && itZone->second != nullptr) {
        audioFocusInfoList = itZone->second->audioFocusInfoList;
    }

    handler_->SendAudioFocusInfoChangeCallback(callbackCategory, audioInterrupt, audioFocusInfoList);
}

void AudioInterruptService::RemoveExistingFocus(
    const int32_t appUid, std::unordered_set<int32_t> &uidActivedSessions)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (zonesMap_.empty()) {
        AUDIO_ERR_LOG("zonesMap is empty");
        return;
    }

    for (const auto& itZone : zonesMap_) {
        bool isNeedRefresh = false;
        if (itZone.second == nullptr) {
            continue;
        }
        auto audioFocusInfoList = itZone.second->audioFocusInfoList;
        for (auto iter = audioFocusInfoList.begin(); iter != audioFocusInfoList.end();) {
            if (iter->first.uid != appUid) {
                iter++;
                continue;
            }
            AUDIO_INFO_LOG("itZone = %{public}d, streamId = %{public}d",
                itZone.first, iter->first.streamId);
            uidActivedSessions.insert(iter->first.streamId);
            iter = audioFocusInfoList.erase(iter);
            isNeedRefresh = true;
        }
        if (isNeedRefresh) {
            zonesMap_[itZone.first]->audioFocusInfoList = audioFocusInfoList;
            ResumeAudioFocusList(itZone.first, false);
        }
    }
}

void AudioInterruptService::ResumeFocusByStreamId(
    const int32_t streamId, const InterruptEventInternal interruptEventResume)
{
    std::lock_guard<std::mutex> lock(mutex_);
    AUDIO_INFO_LOG("Resume Focus By StreamId = %{public}d", streamId);
    if (interruptClients_.find(streamId) != interruptClients_.end() && handler_ != nullptr) {
        handler_->SendInterruptEventWithStreamIdCallback(interruptEventResume, streamId);
    }
}

// LCOV_EXCL_START
void AudioInterruptService::DispatchInterruptEventWithStreamId(uint32_t streamId,
    InterruptEventInternal &interruptEvent)
{
    CHECK_AND_RETURN_LOG(streamId >= MIN_STREAMID && streamId <= MAX_STREAMID,
        "EntryPoint Taint Mark:arg streamId: %{public}u is tained", streamId);
    std::lock_guard<std::mutex> lock(mutex_);

    // call all clients
    if (streamId == 0) {
        for (auto &it : interruptClients_) {
            (it.second)->OnInterrupt(interruptEvent);
        }
        return;
    }

    if (interruptClients_.find(streamId) != interruptClients_.end()) {
#ifdef FEATURE_APPGALLERY
        if (ShouldCallbackToClient(interruptClients_[streamId]->GetCallingUid(), streamId, interruptEvent)) {
            interruptClients_[streamId]->OnInterrupt(interruptEvent);
        }
#else
        interruptClients_[streamId]->OnInterrupt(interruptEvent);
#endif
        PublishCtrlCmdEvent(interruptEvent.hintType, interruptClients_[streamId]->GetCallingUid(), streamId);
    }
}

void AudioInterruptService::DispatchInterruptEventForAudioSession(
    InterruptEventInternal &interruptEvent, const AudioInterrupt &audioInterrupt)
{
    std::lock_guard<std::mutex> lock(mutex_);
    const auto &sessionStreamsPair = sessionService_.GetStreams(audioInterrupt.pid);
    for (const auto &[stream, state] : sessionStreamsPair) {
        if (interruptClients_.find(stream.streamId) != interruptClients_.end() &&
            interruptClients_[stream.streamId] != nullptr) {
            interruptClients_[stream.streamId]->OnInterrupt(interruptEvent);
        }
    }
}

bool AudioInterruptService::IsGameAvoidCallbackCase(const AudioInterrupt &audioInterrupt)
{
    return GetClientTypeByStreamId(audioInterrupt.streamId) == CLIENT_TYPE_GAME &&
        audioInterrupt.callbackType != INTERRUPT_EVENT_CALLBACK_SEPERATED;
}

ClientType AudioInterruptService::GetClientTypeByStreamId(int32_t streamId)
{
#ifdef FEATURE_APPGALLERY
    uint32_t uid = 0;
    if (interruptClients_.find(streamId) != interruptClients_.end()) {
        uid = interruptClients_[streamId]->GetCallingUid();
    }
    if (uid == 0) {
        HILOG_COMM_ERROR("[GetClientTypeByStreamId]Cannot find streamId %{public}d", streamId);
        return CLIENT_TYPE_OTHERS;
    }
    return ClientTypeManager::GetInstance()->GetClientTypeByUid(uid);
#else
    return CLIENT_TYPE_OTHERS;
#endif
}

void AudioInterruptService::SetNonInterruptMute(int32_t streamId, bool muteFlag)
{
    const sptr<IStandardAudioService> gsp = GetAudioServerProxy();
    std::string identity = IPCSkeleton::ResetCallingIdentity();
    if (gsp == nullptr) {
        AUDIO_ERR_LOG("error for g_adProxy null");
        IPCSkeleton::SetCallingIdentity(identity);
        return;
    }
    AUDIO_INFO_LOG("mute flag is: %{public}d", muteFlag);
    if (muteFlag) {
        mutedGameSessionId_.insert(streamId);
    } else {
        mutedGameSessionId_.erase(streamId);
    }
    streamCollector_.CapturerMutedFlagChange(streamId, muteFlag);
    gsp->SetNonInterruptMute(streamId, muteFlag);
    policyServer_->SetSourceOutputStreamMuteByStreamId(streamId, muteFlag);
    IPCSkeleton::SetCallingIdentity(identity);
}

bool AudioInterruptService::ShouldCallbackToClient(uint32_t uid, int32_t streamId,
    InterruptEventInternal &interruptEvent)
{
    HILOG_COMM_INFO("[ShouldCallbackToClient]uid: %{public}u, streamId: %{public}d, hintType: %{public}d",
        uid, streamId, interruptEvent.hintType);
    ClientType clientType = ClientTypeManager::GetInstance()->GetClientTypeByUid(uid);
    if (clientType != CLIENT_TYPE_GAME) {
        return true;
    }
    if (interruptEvent.hintType == INTERRUPT_HINT_DUCK || interruptEvent.hintType == INTERRUPT_HINT_UNDUCK) {
        interruptEvent.callbackToApp = false;
        return true;
    }

    bool muteFlag = true;
    switch (interruptEvent.hintType) {
        case INTERRUPT_HINT_RESUME:
            muteFlag = false;
            SetNonInterruptMute(streamId, muteFlag);
            break;
        case INTERRUPT_HINT_PAUSE:
        case INTERRUPT_HINT_STOP: {
            SetNonInterruptMute(streamId, muteFlag);
            break;
        }
        default:
            return false;
    }
    return false;
}

// called when the client remote object dies
void AudioInterruptService::RemoveClient(uint32_t streamId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto isSessionPresent = [&streamId] (const std::pair<AudioInterrupt, AudioFocuState> &audioFocusInfo) {
        return audioFocusInfo.first.streamId == streamId;
    };
    for (auto &zonePair : zonesMap_) {
        CHECK_AND_CONTINUE(zonePair.second != nullptr);
        auto iterActive = std::find_if((zonePair.second->audioFocusInfoList).begin(),
            (zonePair.second->audioFocusInfoList).end(), isSessionPresent);
        if (iterActive != (zonePair.second->audioFocusInfoList).end()) {
            int32_t targetZoneId = zonePair.first;
            AudioInterrupt interruptToRemove = iterActive->first;
            DeactivateAudioInterruptInternal(targetZoneId, interruptToRemove);
            AUDIO_INFO_LOG("Remove session: %{public}u in audioFocusInfoList from zone %{public}d",
                streamId, targetZoneId);
        }

        // callback in zones map also need to be removed
        if (zonePair.second->interruptCbsMap.find(streamId) != zonePair.second->interruptCbsMap.end()) {
            zonePair.second->interruptCbsMap.erase(zonePair.second->interruptCbsMap.find(streamId));
        }
    }

    interruptClients_.erase(streamId);
}

void AudioInterruptService::WriteFocusMigrateEvent(const int32_t &toZoneId)
{
    auto uid = IPCSkeleton::GetCallingAppUid();
    std::string deviceDesc = (toZoneId == 1) ? REMOTE_NETWORK_ID : LOCAL_NETWORK_ID;
    AUTO_CTRACE("SYSEVENT BEHAVIOR EVENT AUDIO_FOCUS_MIGRATE, CLIENT_UID: %d, MIGRATE_DIRECTION: %d, DEVICE_DESC: %s",
        static_cast<int32_t>(uid), toZoneId, deviceDesc.c_str());
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::AUDIO, Media::MediaMonitor::AUDIO_FOCUS_MIGRATE,
        Media::MediaMonitor::BEHAVIOR_EVENT);
    bean->Add("CLIENT_UID", static_cast<int32_t>(uid));
    bean->Add("MIGRATE_DIRECTION", toZoneId);
    bean->Add("DEVICE_DESC", deviceDesc);
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

void AudioInterruptService::WriteStartDfxMsg(InterruptDfxBuilder &dfxBuilder, const AudioInterrupt &audioInterrupt)
{
    CHECK_AND_RETURN_LOG(audioInterrupt.uid != BOOTUP_MUSIC_UID, "The caller is BootAnimation. Don't write dfx msg.");
    CHECK_AND_RETURN_LOG(dfxCollector_ != nullptr, "dfxCollector is null");
    auto& [infoIdx, effectIdx] = dfxCollector_->GetDfxIndexes(audioInterrupt.streamId);
    if (!dfxBuilder.GetResult().interruptEffectVec.empty()) {
        ++effectIdx;
    }

    if (audioInterrupt.state == State::PREPARED) {
        auto &manager = DfxMsgManager::GetInstance();
        DfxAppState appStartState =
        static_cast<AppExecFwk::AppProcessState>(AudioInterruptUtils::GetAppState(audioInterrupt.pid)) ==
            AppExecFwk::AppProcessState::APP_STATE_BACKGROUND ?
            DFX_APP_STATE_BACKGROUND : DFX_APP_STATE_FOREGROUND;
        manager.UpdateAppState(audioInterrupt.uid, appStartState, true);
    }

    InterruptStage stage = dfxCollector_->IsExist(audioInterrupt.streamId) ?
        INTERRUPT_STAGE_RESTART : INTERRUPT_STAGE_START;

    AudioSessionStrategy strategy = audioInterrupt.sessionStrategy;
    InterruptRole interruptType = InterruptRole::INTERRUPT_ROLE_DEFAULT;
    AudioConcurrencyMode concurrencyMode = AudioConcurrencyMode::INVALID;
    concurrencyMode = sessionService_.GetSessionStrategy(audioInterrupt.pid);
    if (concurrencyMode != AudioConcurrencyMode::INVALID) {
        strategy.concurrencyMode = concurrencyMode;
        interruptType = INTERRUPT_ROLE_AUDIO_SESSION;
    }

    dfxBuilder.WriteActionMsg(++infoIdx, effectIdx, stage).WriteInfoMsg(audioInterrupt, strategy, interruptType);
    dfxCollector_->AddDfxMsg(audioInterrupt.streamId, dfxBuilder.GetResult());
}

void AudioInterruptService::WriteSessionTimeoutDfxEvent(const int32_t pid)
{
    CHECK_AND_RETURN_LOG(dfxCollector_ != nullptr, "dfxCollector is null");
    auto itZone = zonesMap_.find(ZONEID_DEFAULT);
    CHECK_AND_CALL_FUNC_RETURN(itZone != zonesMap_.end(),
        HILOG_COMM_ERROR("[WriteSessionTimeoutDfxEvent]can not find zoneid"));
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList{};
    if (itZone != zonesMap_.end() && itZone->second != nullptr) {
        audioFocusInfoList = itZone->second->audioFocusInfoList;
    }

    auto iter = std::find_if(audioFocusInfoList.begin(), audioFocusInfoList.end(), [pid](const auto &item) {
        return pid == item.first.pid;
    });
    if (iter == audioFocusInfoList.end()) {
        AUDIO_WARNING_LOG("audioFocusInfoList have no match object");
        return;
    }

    auto audioInterrupt = iter->first;
    InterruptDfxBuilder dfxBuilder;
    auto& [infoIdx, effectIdx] = dfxCollector_->GetDfxIndexes(audioInterrupt.streamId);
    dfxBuilder.WriteActionMsg(infoIdx, effectIdx, INTERRUPT_STAGE_TIMEOUT);
    dfxCollector_->AddDfxMsg(audioInterrupt.streamId, dfxBuilder.GetResult());
}

void AudioInterruptService::WriteStopDfxMsg(const AudioInterrupt &audioInterrupt)
{
    CHECK_AND_RETURN_LOG((dfxCollector_ != nullptr && policyServer_ != nullptr), "WriteStopDfxMsg nullptr");
    InterruptDfxBuilder dfxBuilder;
    auto& [infoIdx, effectIdx] = dfxCollector_->GetDfxIndexes(audioInterrupt.streamId);
    dfxBuilder.WriteActionMsg(infoIdx, effectIdx, INTERRUPT_STAGE_STOP);
    dfxCollector_->AddDfxMsg(audioInterrupt.streamId, dfxBuilder.GetResult());

    if (audioInterrupt.state == State::RELEASED) {
        dfxCollector_->FlushDfxMsg(audioInterrupt.streamId, audioInterrupt.uid);
    }
}

void AudioInterruptService::RegisterDefaultVolumeTypeListener()
{
    AudioSettingProvider &settingProvider = AudioSettingProvider::GetInstance(AUDIO_POLICY_SERVICE_ID);
    AudioSettingObserver::UpdateFunc updateFuncMono = [this, &settingProvider](const std::string &key) {
        int32_t currentValueType = STREAM_MUSIC;
        ErrCode ret = settingProvider.GetIntValue(DEFAULT_VOLUME_KEY, currentValueType, "system");
        CHECK_AND_RETURN_LOG(ret == SUCCESS, "DEFAULT_VOLUME_KEY get mono value failed");
        if (currentValueType == STREAM_RING) {
            defaultVolumeType_ = STREAM_RING;
        } else {
            defaultVolumeType_ = STREAM_MUSIC;
        }
        AUDIO_INFO_LOG("Get defaultVolumeType: %{public}d", defaultVolumeType_);
    };
    sptr observer = settingProvider.CreateObserver(DEFAULT_VOLUME_KEY, updateFuncMono);
    ErrCode ret = settingProvider.RegisterObserver(observer, "system");
    if (ret != ERR_OK) {
        AUDIO_ERR_LOG("RegisterDefaultVolumeTypeListener mono failed");
    }
    updateFuncMono(DEFAULT_VOLUME_KEY);
    AUDIO_INFO_LOG("DefaultVolumeTypeListener mono successfully, defaultVolumeType:%{public}d", defaultVolumeType_);
}

void AudioInterruptService::RegisterAccessibilityDuckFactorListener()
{
    AudioSettingProvider &settingProvider = AudioSettingProvider::GetInstance(AUDIO_POLICY_SERVICE_ID);
    AudioSettingObserver::UpdateFunc updateFuncDuckFactor = [this, &settingProvider](const std::string &key) {
        int32_t currentDuckFactor = -1;
        ErrCode ret = settingProvider.GetIntValue(ACCESSIBILITY_DUCK_FACTOR_KEY, currentDuckFactor, "system");
        CHECK_AND_RETURN_LOG(ret == SUCCESS, "ACCESSIBILITY_DUCK_FACTOR_KEY get value failed");
        const int32_t MAX_DUCK_FACTOR = 100; // percentage
        if (currentDuckFactor >= 0 && currentDuckFactor <= MAX_DUCK_FACTOR) {
            accessibilityDuckFactor_ = currentDuckFactor / 100.0f;
            AUDIO_INFO_LOG("Get accessibilityDuckFactor: %{public}f", accessibilityDuckFactor_.load());
        }
    };
    sptr observer = settingProvider.CreateObserver(ACCESSIBILITY_DUCK_FACTOR_KEY, updateFuncDuckFactor);
    ErrCode ret = settingProvider.RegisterObserver(observer, "system");
    if (ret != ERR_OK) {
        AUDIO_ERR_LOG("RegisterAccessibilityDuckFactorListener failed");
    }
    updateFuncDuckFactor(ACCESSIBILITY_DUCK_FACTOR_KEY);
    AUDIO_INFO_LOG("AccessibilityDuckFactorListener successfully, accessibilityDuckFactor:%{public}f",
        accessibilityDuckFactor_.load());
}

void AudioInterruptService::RegisterPCModeListener()
{
    CHECK_AND_RETURN_LOG(interruptStrategy_ != nullptr, "interruptStrategy_ is nullptr!");
    interruptStrategy_->RegisterPCModeListener();
}

void AudioInterruptService::PublishCtrlCmdEvent(int32_t hintType, int32_t uid, int32_t streamId)
{
    OHOS::AAFwk::Want want;
    want.SetAction("usual.event.AUDIO_FOCUS_CHANGE_EVENT");
    want.SetParam("hintType", hintType);
    want.SetParam("uid", uid);
    want.SetParam("streamId", streamId);
    EventFwk::CommonEventData data { want};
    EventFwk::CommonEventPublishInfo publishInfo;
    publishInfo.SetSubscriberUid({RSS_UID});
    int32_t ret = EventFwk::CommonEventManager::NewPublishCommonEvent(data, publishInfo);
    AUDIO_INFO_LOG("publish ret:%{public}d hintType:%{public}d uid:%{public}d streamId:%{public}d",
        ret, hintType, uid, streamId);
}

AudioScene AudioInterruptService::GetHighestPriorityAudioSceneFromAllZones()
{
    AudioScene finalAudioScene = AUDIO_SCENE_DEFAULT;
    int32_t finalAudioScenePriority = GetAudioScenePriority(finalAudioScene);
    std::unique_lock<std::mutex> lock(mutex_);
    for (auto &it : zonesMap_) {
        AudioScene itAudioScene = GetHighestPriorityAudioScene(it.first);
        int32_t itAudioScenePriority = GetAudioScenePriority(itAudioScene);
        AUDIO_INFO_LOG("zoneId : %{public}d, audioScene : %{public}d", it.first, itAudioScene);
        if (itAudioScenePriority >= finalAudioScenePriority) {
            finalAudioScene = itAudioScene;
            finalAudioScenePriority = itAudioScenePriority;
        }
    }
    lock.unlock();
    return finalAudioScene;
}

int32_t AudioInterruptService::FindAudioZoneByStreamId(const uint32_t streamId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return FindAudioZoneByStreamIdInternal(streamId);
}

int32_t AudioInterruptService::FindAudioZoneByStreamIdInternal(const uint32_t streamId)
{
    for (const auto &[zoneId, audioInterruptZone] : zonesMap_) {
        CHECK_AND_CONTINUE_LOG(audioInterruptZone != nullptr, "audioInterruptZone is nullptr");
        auto audioFocusInfoList = audioInterruptZone->audioFocusInfoList;
        for (auto iter = audioFocusInfoList.begin(); iter != audioFocusInfoList.end(); ++iter) {
            CHECK_AND_RETURN_RET(iter->first.streamId != streamId, zoneId);
            CHECK_AND_CONTINUE(iter->first.isAudioSessionInterrupt == true);
            const auto &sessionStreamsPair = sessionService_.GetStreams(iter->first.pid);
            for (const auto &[stream, state] : sessionStreamsPair) {
                CHECK_AND_RETURN_RET(stream.streamId != streamId, zoneId);
            }
        }
    }
    return ZONEID_DEFAULT;
}

bool AudioInterruptService::IsAudioStreamActive(const AudioFocuState &state)
{
    return state == ACTIVE || state == DUCK;
}

void AudioInterruptService::GetFocusDebugInfoByStreamId(uint32_t streamId, AudioDebugInfo &audioDebugInfo)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = audioFocusHisMap_.find(streamId);
    if (it != audioFocusHisMap_.end()) {
        audioDebugInfo.focusHistory = it->second;
    }

    audioDebugInfo.focusState = STOP;
    for (const auto &zonePair : zonesMap_) {
        CHECK_AND_CONTINUE(zonePair.second != nullptr);
        for (const auto &audioFocusPair : zonePair.second->audioFocusInfoList) {
            if (audioFocusPair.first.streamId == streamId) {
                audioDebugInfo.focusState = audioFocusPair.second;
                return;
            }
            CHECK_AND_CONTINUE(audioFocusPair.first.isAudioSessionInterrupt);
            const auto &sessionStreamsPair = sessionService_.GetStreams(audioFocusPair.first.pid);
            for (const auto &[stream, state] : sessionStreamsPair) {
                CHECK_AND_CONTINUE(stream.streamId == streamId);
                audioDebugInfo.focusState = audioFocusPair.second;
                return;
            }
        }
    }
}

int32_t AudioInterruptService::GetSessionDebugInfo(int32_t pid, AudioSessionDebugInfo &sessionDebugInfo)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!sessionService_.IsAudioSessionActivated(pid)) {
        return ERROR;
    }
    bool streamFlag = false;
    sessionDebugInfo.streamInfos.clear();
    sessionDebugInfo.pid = pid;
    for (const auto &zonePair : zonesMap_) {
        CHECK_AND_CONTINUE(zonePair.second != nullptr);
        for (const auto &audioFocusPair : zonePair.second->audioFocusInfoList) {
            if (audioFocusPair.first.pid != pid) {
                continue;
            }

            if (streamFlag) {
                AudioStreamDebugInfo streamDebugInfo;
                streamDebugInfo.streamId = audioFocusPair.first.streamId;
                streamDebugInfo.streamType = audioFocusPair.first.audioFocusType.streamType;
                streamDebugInfo.focusState = audioFocusPair.second;
                sessionDebugInfo.streamInfos.push_back(streamDebugInfo);
                continue;
            }
            
            sessionService_.GetSessionDebugInfo(sessionDebugInfo, audioFocusPair.first.isAudioSessionInterrupt);
            
            if (audioFocusPair.first.isAudioSessionInterrupt) {
                sessionDebugInfo.fakeFocusState = audioFocusPair.second;
                return SUCCESS;
            }
            
            AudioStreamDebugInfo streamDebugInfo;
            streamDebugInfo.streamId = audioFocusPair.first.streamId;
            streamDebugInfo.streamType = audioFocusPair.first.audioFocusType.streamType;
            streamDebugInfo.focusState = audioFocusPair.second;
            sessionDebugInfo.streamInfos.push_back(streamDebugInfo);
            streamFlag = true;
        }
    }
    if (!streamFlag) {
        sessionService_.GetSessionDebugInfo(sessionDebugInfo, false);
    }
    return SUCCESS;
}

void AudioInterruptService::RecordFocusHistory(const AudioInterrupt &currentInterrupt,
    const AudioInterrupt &incomingInterrupt, const InterruptEventInternal &interruptEvent)
{
    AudioFocusBehavior focusBehavior;
    focusBehavior.streamId = incomingInterrupt.streamId;
    focusBehavior.pid = incomingInterrupt.pid;
    focusBehavior.uid = incomingInterrupt.uid;
    focusBehavior.streamType = incomingInterrupt.audioFocusType.streamType;
    focusBehavior.sourceType = incomingInterrupt.audioFocusType.sourceType;
    focusBehavior.hintType = interruptEvent.hintType;
    focusBehavior.timestamp = ClockTime::GetCurMilli();
    if (currentInterrupt.isAudioSessionInterrupt) {
        const auto &sessionStreamsPair = sessionService_.GetStreams(currentInterrupt.pid);
        for (const auto &[stream, state] : sessionStreamsPair) {
            AddFocusHistory(stream.streamId, focusBehavior);
        }
    } else {
        AddFocusHistory(currentInterrupt.streamId, focusBehavior);
    }
}

void AudioInterruptService::AddFocusHistory(uint32_t streamId, const AudioFocusBehavior &focusBehavior)
{
    audioFocusHisMap_[streamId].push_back(focusBehavior);
    constexpr int32_t MAX_HISTORY_SIZE = 20;
    if (audioFocusHisMap_[streamId].size() > MAX_HISTORY_SIZE) {
        audioFocusHisMap_[streamId].erase(audioFocusHisMap_[streamId].begin());
    }
}

void AudioInterruptService::StopAudioFocusBySessionIds(const int32_t zoneId,
    const std::vector<std::pair<uint32_t, int32_t>> &sessions)
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<uint32_t> sessionIdsToStop = {};
    for (const auto &session : sessions) {
        uint32_t sessionId = session.first;
        int32_t callerPid = session.second;
        bool isActivated = sessionService_.IsAudioSessionFocusMode(callerPid);
        if (isActivated) {
            sessionId = sessionService_.GetFakeStreamId(callerPid);
            CHECK_AND_CONTINUE(sessionId != 0);
        }
        sessionIdsToStop.emplace_back(sessionId);
    }
    zoneManager_.StopAudioFocusBySessionIds(zoneId, sessionIdsToStop);
}

uint32_t AudioInterruptService::GetRealSessionIdByAudioInterrupt(const AudioInterrupt &audioInterrupt)
{
    std::unique_lock<std::mutex> lock(mutex_);
    int32_t callerPid = audioInterrupt.pid;
    uint32_t realSessionId = audioInterrupt.streamId;
    bool isActivated = sessionService_.IsAudioSessionFocusMode(callerPid);
    CHECK_AND_RETURN_RET(isActivated, realSessionId);
    const auto &streamsInSessionPair = sessionService_.GetStreams(callerPid);
    CHECK_AND_RETURN_RET(streamsInSessionPair.size() > 0, INVALID_STREAM_ID);
    realSessionId = streamsInSessionPair.front().first.streamId;
    return realSessionId;
}

void AudioInterruptService::HandleAccessibilityDuckFactor(const int32_t zoneId, InterruptEventInternal &interruptEvent,
    const AudioInterrupt &sendInterrupt, const AudioStreamType incomingStreamType)
{
    CHECK_AND_RETURN(interruptEvent.hintType == INTERRUPT_HINT_DUCK &&
        sendInterrupt.audioFocusType.streamType != STREAM_ACCESSIBILITY);

    if (incomingStreamType == STREAM_ACCESSIBILITY) {
        interruptEvent.duckVolume = accessibilityDuckFactor_.load();
        AUDIO_INFO_LOG("Incoming stream type is accessibility");
        return;
    }
    CHECK_AND_RETURN(incomingStreamType == STREAM_DEFAULT);

    AudioFocusType audioFocusType;
    audioFocusType.streamType = STREAM_ACCESSIBILITY;
    std::pair<AudioFocusType, AudioFocusType> focusPair = std::make_pair(audioFocusType, sendInterrupt.audioFocusType);
    CHECK_AND_RETURN_LOG(focusCfgMap_.find(focusPair) != focusCfgMap_.end(), "no focus cfg");
    AudioFocusEntry focusEntry = focusCfgMap_[focusPair];
    CHECK_AND_RETURN(focusEntry.hintType == INTERRUPT_HINT_DUCK);

    auto itZone = zonesMap_.find(zoneId);
    CHECK_AND_RETURN_LOG(itZone != zonesMap_.end() && itZone->second != nullptr, "can not find zone");
    std::list<std::pair<AudioInterrupt, AudioFocuState>> audioFocusInfoList = itZone->second->audioFocusInfoList;
    for (const auto &focusInfo : audioFocusInfoList) {
        CHECK_AND_CONTINUE(focusInfo.first.audioFocusType.streamType == STREAM_ACCESSIBILITY);
        interruptEvent.duckVolume = accessibilityDuckFactor_.load();
        AUDIO_INFO_LOG("Accessibility stream exists");
        return;
    }
}
// LCOV_EXCL_STOP
} // namespace AudioStandard
} // namespace OHOS
