/*
 * Copyright (c) 2021-2025 Huawei Device Co., Ltd.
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
#define LOG_TAG "AudioPolicyServer"
#endif

#include "audio_policy_server.h"

#ifdef FEATURE_MULTIMODALINPUT_INPUT
#include "input_manager.h"

#endif

#include "privacy_kit.h"
#include "tokenid_kit.h"
#include "common_event_manager.h"
#include "system_ability_definition.h"
#include "audio_policy_log.h"
#include "parameters.h"
#include "media_monitor_manager.h"
#include "client_type_manager.h"
#include "dfx_msg_manager.h"
#include "config_policy_utils.h"
#include "audio_utils.h"
#include "record_privacy_manager.h"
#include "audio_pipe_selector.h"
#include "audio_route_select_info.h"
#ifdef USB_ENABLE
#include "audio_usb_manager.h"
#endif

#include "audio_zone_service.h"
#include "audio_remote_call_zone_service.h"
#include "audio_bluetooth_manager.h"
#include "istandard_audio_zone_client.h"
#include "audio_bundle_manager.h"
#include "audio_session_service.h"
#include "audio_server_proxy.h"
#include "audio_policy_client_holder.h"
#include "va_device_broker_stub_impl.h"
#include "va_device_manager.h"
#include "standalone_mode_manager.h"
#include "audio_injector_policy.h"
#include "audio_safe_volume_event_subscriber.h"
#include "audio_volume_utils.h"
#include "audio_select_interface_service.h"
#include "audio_router_infra.h"
#include "audio_device_info.h"
#include "audio_device_manager.h"
#include "stream_dfx_manager.h"
#include "audio_record_controller.h"
#include "ipc_skeleton.h"
#include "securec.h"
#include "audio_schedule.h"
#include "parameter.h"

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B87
using OHOS::Security::AccessToken::PrivacyKit;
using OHOS::Security::AccessToken::TokenIdKit;
using namespace std;

namespace OHOS {
namespace AudioStandard {

const std::list<AudioStreamType> CAN_MIX_MUTED_STREAM = {
    STREAM_NOTIFICATION
};

const size_t ADD_VOL_RECORD_LIMIT = 3;
constexpr int64_t ADD_VOL_DURATION_LIMIT = 800 * 1000 * 1000; // 800ms
const int64_t SILENT_FRAME_LIMIT = -50;
constexpr int32_t PARAMS_VOLUME_NUM = 5;
constexpr int32_t PARAMS_INTERRUPT_NUM = 4;
constexpr int32_t PARAMS_RENDER_STATE_NUM = 2;
constexpr int32_t EVENT_DES_SIZE = 80;
constexpr size_t MAX_UNMUTE_WHITELIST_SIZE = 100;
constexpr int32_t ADAPTER_STATE_CONTENT_DES_SIZE = 60;
constexpr int32_t API_VERSION_REMAINDER = 1000;
constexpr pid_t FIRST_SCREEN_ON_PID = 1000;
constexpr uid_t UID_CAST_ENGINE_SA = 5526;
constexpr uid_t UID_AUDIO = 1041;
constexpr uid_t UID_FOUNDATION_SA = 5523;
constexpr uid_t UID_BLUETOOTH_SA = 1002;
constexpr uid_t UID_CAR_DISTRIBUTED_ENGINE_SA = 65872;
constexpr uid_t UID_TV_PROCESS_SA = 7501;
constexpr uid_t UID_DP_PROCESS_SA = 7062;
constexpr uid_t UID_NEARLINK_SA = 7030;
constexpr uid_t UID_PENCIL_PROCESS_SA = 7555;
constexpr uid_t UID_RESOURCE_SCHEDULE_SERVICE = 1096;
constexpr uid_t UID_AVSESSION_SERVICE = 6700;
const char* MANAGE_SYSTEM_AUDIO_EFFECTS = "ohos.permission.MANAGE_SYSTEM_AUDIO_EFFECTS";
const char* MANAGE_AUDIO_CONFIG = "ohos.permission.MANAGE_AUDIO_CONFIG";
const char* MICROPHONE_CONTROL_PERMISSION = "ohos.permission.MICROPHONE_CONTROL";
const char* MUTE_VOIP_PLAYBACK_PERMISSION = "ohos.permission.MUTE_VOIP_PLAYBACK";
const char* MUTE_VOIP_CAPTURE_PERMISSION = "ohos.permission.MUTE_VOIP_CAPTURE";
const std::string CALLER_NAME = "audio_server";
static const int64_t WAIT_CLEAR_AUDIO_FOCUSINFOS_TIME_US = 300000; // 300ms
const std::string HIVIEWCARE_PERMISSION = "ohos.permission.ACCESS_HIVIEWCARE";
static const uint32_t DEVICE_CONNECTED_FLAG_DURATION_MS = 3000000; // 3s
constexpr int32_t MAX_STREAM_USAGE_COUNT = StreamUsage::STREAM_USAGE_MAX + 1;
constexpr int32_t MAX_SIZE = 1024;
constexpr int32_t DEFAULT_UID = 0;
constexpr int32_t DEFAULT_ZONE_ID = 0;
constexpr int32_t RESTORE_INFO_LOCK_TIMEOUT_MS = 1000; // 1000ms
constexpr int32_t MAX_RETRIES = 5;
constexpr int32_t RETRY_INTERVAL_SECONDS_S = 3; // 3 s
constexpr int32_t MAX_RESULT_FOR_VOLUME_KEY = 60000;

// system sound path
constexpr int32_t PHOTO_SHUTTER = 0;
constexpr int32_t VIDEO_RECORDING_START = 1;
constexpr int32_t VIDEO_RECORDING_END = 2;
const std::string SYSTEM_SOUND_PATH = "resource/media/sound/";
const std::string SYSTEM_SOUND_DEFAULT_PATH = "system/resource/media/sound/";
const std::string PHOTO_SHUTTER_FILE = "capture.ogg";
const std::string VIDEO_RECORDING_START_FILE = "video_record.ogg";
const std::string VIDEO_RECORDING_END_FILE = "video_record_end.ogg";

constexpr int32_t UID_MEDIA = 1013;
constexpr int32_t UID_MCU = 7500;
constexpr int32_t UID_CAAS = 5527;
constexpr int32_t UID_TELEPHONY = 1001;
constexpr int32_t UID_DMSDP = 7071;
constexpr int32_t UID_TV_SERVICE = 7501;
constexpr int32_t UID_AAM_CONN_SVC = 7878;
static const int32_t DATASHARE_SERVICE_TIMEOUT_SECONDS = 10; // 10s is better
const std::set<int32_t> CALLBACK_TRUST_LIST = {
    UID_MEDIA,
    UID_MCU,
    UID_CAAS,
    UID_TELEPHONY,
    UID_DMSDP,
    UID_TV_SERVICE,
    UID_AAM_CONN_SVC
};
const std::string NEARLINK_LIST = "audio_nearlink_list";
constexpr const char* SCENE_BOARD_PACKAGE_NAME = "com.ohos.sceneboard";
constexpr int32_t MIN_VOLUME_PERCENTAGE = 0;
constexpr int32_t MAX_VOLUME_PERCENTAGE = 100;
const char RINGTONE_PARAMETER_SCANNER_FIRST_KEY[] = "ringtone.scanner.first";
const char RINGTONE_PARAMETER_SCANNER_FIRST_TRUE[] = "true";
const int32_t RINGTONEPARA_SIZE = 64;
static const int64_t MAX_HRTF_LENGTH = 10 * 1024 * 1024; // 10MB

static bool IsValidAudioEffectFileType(const AudioEffectFileType &fileType)
{
    switch (fileType) {
        case PERSONALIZED_HRTF_FILE:
        case PERSONALIZED_XML_FILE:
            return true;
        default:
            return false;
    }
}

REGISTER_SYSTEM_ABILITY_BY_ID(AudioPolicyServer, AUDIO_POLICY_SERVICE_ID, true)

std::map<PolicyType, uint32_t> POLICY_TYPE_MAP = {
    {PolicyType::EDM_POLICY_TYPE, 0},
    {PolicyType::PRIVACY_POLCIY_TYPE, 1},
    {PolicyType::TEMPORARY_POLCIY_TYPE, 2}
};

const std::set<DeviceType> g_maySupportedDeviceTypeSet = {
    DEVICE_TYPE_USB_ARM_HEADSET,
    DEVICE_TYPE_USB_HEADSET,
    DEVICE_TYPE_NEARLINK,
};

const std::set<std::pair<DeviceType, DeviceType>> g_maySupportedDevicePairSet = {
    {DEVICE_TYPE_USB_ARM_HEADSET, DEVICE_TYPE_USB_ARM_HEADSET},
    {DEVICE_TYPE_USB_HEADSET, DEVICE_TYPE_USB_HEADSET},
    {DEVICE_TYPE_USB_HEADSET, DEVICE_TYPE_NEARLINK},
    {DEVICE_TYPE_MIC, DEVICE_TYPE_NEARLINK},
};

AudioPolicyServer::AudioPolicyServer(int32_t systemAbilityId, bool runOnCreate)
    : SystemAbility(systemAbilityId, runOnCreate),
      audioEffectService_(AudioEffectService::GetAudioEffectService()),
      audioStateManager_(AudioStateManager::GetAudioStateManager()),
      audioToneManager_(AudioToneManager::GetInstance()),
      audioMicrophoneDescriptor_(AudioMicrophoneDescriptor::GetInstance()),
      audioDeviceStatus_(AudioDeviceStatus::GetInstance()),
      audioConfigManager_(AudioCoreConfigManager::GetInstance()),
      audioSceneManager_(AudioSceneManager::GetInstance()),
      audioConnectedDevice_(AudioConnectedDevice::GetInstance()),
      audioDeviceLock_(AudioDeviceLock::GetInstance()),
      streamCollector_(AudioStreamCollector::GetAudioStreamCollector()),
      audioOffloadStream_(AudioOffloadStream::GetInstance()),
      audioBackgroundManager_(AudioBackgroundManager::GetInstance()),
      audioVolumeManager_(AudioVolumeManager::GetInstance()),
      audioDeviceCommon_(AudioDeviceCommon::GetInstance()),
      audioPolicyManager_(AudioPolicyManagerFactory::GetAudioPolicyManager()),
      audioPolicyService_(AudioPolicyService::GetAudioPolicyService()),
      audioPolicyUtils_(AudioPolicyUtils::GetInstance()),
      audioDeviceManager_(AudioDeviceManager::GetAudioDeviceManager()),
      audioSpatializationService_(AudioSpatializationService::GetAudioSpatializationService()),
      audioCollaborativeService_(AudioCollaborativeService::GetAudioCollaborativeService()),
      audioRouterCenter_(AudioRouterCenter::GetAudioRouterCenter()),
      audioPolicyDump_(AudioPolicyDump::GetInstance()),
#ifdef USB_ENABLE
      audioUsbManager_(AudioUsbManager::GetInstance()),
#endif
      audioActiveDevice_(AudioActiveDevice::GetInstance()),
      sessionService_(OHOS::Singleton<AudioSessionService>::GetInstance()),
      audioInjectorPolicy_(AudioInjectorPolicy::GetInstance()),
      audioIOHandleMap_(AudioIOHandleMap::GetInstance())
{
    volumeStep_ = system::GetIntParameter("const.multimedia.audio.volumestep", 1);
    AUDIO_INFO_LOG("Get volumeStep parameter success %{public}d", volumeStep_);

    loopbackManager_ = std::make_shared<AudioLoopbackManager>();

    powerStateCallbackRegister_ = false;
    volumeApplyToAll_ = system::GetBoolParameter("const.audio.volume_apply_to_all", false);
    screenOffAdjustVolumeEnable_ = system::GetBoolParameter("const.audio.screenoff_adjust_volume_enable", false);
    micRefEnableState_ = system::GetBoolParameter("const.multimedia.audio.fwk_pnr.enable", 0);
#ifdef FEATURE_MULTIMODALINPUT_INPUT
    loudVolumeSupportMode_ = system::GetIntParameter("const.audio.loudvolume", 0);
#endif
    if (volumeApplyToAll_) {
        audioConfigManager_.SetNormalVoipFlag(true);
    }
    VolumeUtils::InitEnforcedToneVolume();
}

static std::string TranslateKeyEvent(const int32_t keyType)
{
    string event = "KEYCODE_UNKNOWN";

    if (keyType == OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP) {
        event = "KEYCODE_VOLUME_UP";
    } else if (keyType == OHOS::MMI::KeyEvent::KEYCODE_VOLUME_DOWN) {
        event = "KEYCODE_VOLUME_DOWN";
    } else if (keyType == OHOS::MMI::KeyEvent::KEYCODE_MUTE) {
        event = "KEYCODE_MUTE";
    }
    return event;
}

AudioPolicyServer::~AudioPolicyServer()
{
    AUDIO_WARNING_LOG("dtor should not happen");
    StopWorkerThreads();
};

static bool HasUsbDevice(const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices)
{
    for (auto &item : devices) {
        CHECK_AND_CONTINUE(item != nullptr);
        if (IsUsb(item->deviceType_) && !item->hasPair_) {
            return true;
        }
    }
    return false;
}

uint32_t AudioPolicyServer::TranslateErrorCode(int32_t result)
{
    uint32_t resultForMonitor = 0;
    switch (result) {
        case ERR_INVALID_PARAM:
            resultForMonitor = ERR_SUBSCRIBE_INVALID_PARAM;
            break;
        case ERR_NULL_POINTER:
            resultForMonitor = ERR_SUBSCRIBE_KEY_OPTION_NULL;
            break;
        case ERR_MMI_CREATION:
            resultForMonitor = ERR_SUBSCRIBE_MMI_NULL;
            break;
        case ERR_MMI_SUBSCRIBE:
            resultForMonitor = ERR_MODE_SUBSCRIBE;
            break;
        default:
            break;
    }
    return resultForMonitor;
}

void AudioPolicyServer::OnDump()
{
    return;
}

void AudioPolicyServer::Init()
{
    interruptService_ = std::make_shared<AudioInterruptService>();
    interruptService_->Init(this);

    audioPolicyServerHandler_ = DelayedSingleton<AudioPolicyServerHandler>::GetInstance();
    audioPolicyServerHandler_->Init(interruptService_);

    interruptService_->SetCallbackHandler(audioPolicyServerHandler_);

    AudioZoneService::GetInstance().Init(audioPolicyServerHandler_, interruptService_);
    StandaloneModeManager::GetInstance().Init(interruptService_);
    if (audioPolicyManager_.SetAudioStreamRemovedCallback(this)) {
        AUDIO_ERR_LOG("SetAudioStreamRemovedCallback failed");
    }
    audioPolicyService_.Init();
    audioVolumeManager_.Init(audioPolicyServerHandler_, interruptService_);
#ifdef FEATURE_MULTIMODALINPUT_INPUT
    loudVolumeManager_ = audioVolumeManager_.GetLoudVolumeManager();
#endif
    coreService_ = AudioCoreService::GetCoreService();
    coreService_->SetCallbackHandler(audioPolicyServerHandler_);
    coreService_->SetInterruptService(interruptService_);
    coreService_->SetEcAndMicRefEnableState(GetEcEnableParam(), micRefEnableState_);
    coreService_->Init();

    eventEntry_ = coreService_->GetEventEntry();
#ifdef USB_ENABLE
    AudioUsbManager::GetInstance().SetObserver(eventEntry_);
#endif
    // Init single async handler for different managers
    auto asyncHandler = std::make_shared<AsyncActionHandler>("OS_APAsyncActionHandler");
    coreService_->SetAsyncActionHandler(asyncHandler);
    interruptService_->SetAsyncActionHandler(asyncHandler);
    audioVolumeManager_.SetAsyncActionHandler(asyncHandler);
    audioIOHandleMap_.SetAsyncActionHandler(asyncHandler);
}

void AudioPolicyServer::RegisterPermStateChangeCallback()
{
    Security::AccessToken::PermStateChangeScope scopeInfo;
    scopeInfo.permList = {"ohos.permission.MICROPHONE"};
    auto callbackPtr = std::make_shared<PerStateChangeCbCustomizeCallback>(scopeInfo, this);
    callbackPtr->ready_ = false;
    CHECK_AND_RETURN_LOG(Security::AccessToken::AccessTokenKit::RegisterPermStateChangeCallback(callbackPtr) >= 0,
        "fail to call RegisterPermStateChangeCallback.");
    RecordBootStateTime(AudioPolicyServerBootState::REGISTER_ACCESS_TOKEN_CB, ClockTime::GetCurMilli());
}

void AudioPolicyServer::GetScreenStates()
{
    isScreenOffOrLock_ = !PowerMgr::PowerMgrClient::GetInstance().IsScreenOn(true);
    RecordBootStateTime(AudioPolicyServerBootState::GET_SCREEN_STATUS, ClockTime::GetCurMilli());
}

void AudioPolicyServer::OnStart()
{
    RecordBootStateTime(AudioPolicyServerBootState::BEGIN, ClockTime::GetCurMilli());
    AUDIO_INFO_LOG("Audio policy server on start");
    DlopenUtils::Init();
    RecordBootStateTime(AudioPolicyServerBootState::LOAD_LIBXML2, ClockTime::GetCurMilli());
    Init();
    bool res = false;
    if (!isNeedPublished_) {
        res = Publish(this);
        RecordBootStateTime(AudioPolicyServerBootState::PUBLISH_AVAILABLE, ClockTime::GetCurMilli());
        isPublishCalled_ = true;
    }
    if (!res) {
        std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
            Media::MediaMonitor::ModuleId::AUDIO, Media::MediaMonitor::EventId::AUDIO_SERVICE_STARTUP_ERROR,
            Media::MediaMonitor::EventType::FAULT_EVENT);
        bean->Add("SERVICE_ID", static_cast<int32_t>(Media::MediaMonitor::AUDIO_POLICY_SERVICE_ID));
        bean->Add("ERROR_CODE", static_cast<int32_t>(Media::MediaMonitor::AUDIO_POLICY_SERVER));
        Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
        AUDIO_INFO_LOG("publish sa err");
    }
    AddSystemAbilityListeners();

    if (getpid() > FIRST_SCREEN_ON_PID) {
        coreService_->SetFirstScreenOn();
    }
    // Restart to reload the volume.
    DlopenUtils::DeInit();
    DfxMsgManager::GetInstance().Init();
    RecordBootStateTime(AudioPolicyServerBootState::END, ClockTime::GetCurMilli());
    AUDIO_INFO_LOG("Audio policy server start end");
}

void AudioPolicyServer::AddSystemAbilityListeners()
{
    /**
     * NOTICE:
     * If the listening SA has already started, it immediately runs a callback on the main thread.
     * Don't randomly change the current listening order.
     * Otherwise, OnStart() might take too long.
     */
    AddSystemAbilityListener(DISTRIBUTED_HARDWARE_DEVICEMANAGER_SA_ID);
    AddSystemAbilityListener(AUDIO_DISTRIBUTED_SERVICE_ID);
    AddSystemAbilityListener(DISTRIBUTED_KV_DATA_SERVICE_ABILITY_ID);
    AddSystemAbilityListener(APP_MGR_SERVICE_ID);
#ifdef FEATURE_MULTIMODALINPUT_INPUT
    AddSystemAbilityListener(MULTIMODAL_INPUT_SERVICE_ID);
#endif
    AddSystemAbilityListener(POWER_MANAGER_SERVICE_ID);
    AddSystemAbilityListener(BACKGROUND_TASK_MANAGER_SERVICE_ID);
#ifdef USB_ENABLE
    AddSystemAbilityListener(USB_SYSTEM_ABILITY_ID);
#endif
    AddSystemAbilityListener(COMMON_EVENT_SERVICE_ID);
#ifdef SUPPORT_USER_ACCOUNT
    AddSystemAbilityListener(SUBSYS_ACCOUNT_SYS_ABILITY_ID_BEGIN);
#endif
    AddSystemAbilityListener(ACCESS_TOKEN_MANAGER_SERVICE_ID);
    AddSystemAbilityListener(INPUT_METHOD_SYSTEM_ABILITY_ID);
}

// Adds SA listeners that should be registered only after audioserver startup.
void AudioPolicyServer::AddSystemAbilityListenerAfterAudioServerStart()
{
    AddSystemAbilityListener(BLUETOOTH_HOST_SYS_ABILITY_ID);
}

void AudioPolicyServer::OnStop()
{
    StopWorkerThreads();
    audioPolicyService_.Deinit();
    coreService_->DeInit();
#ifdef USB_ENABLE
    audioUsbManager_.Deinit();
#endif
    UnRegisterPowerStateListener();
    UnRegisterSyncHibernateListener();
    return;
}

void AudioPolicyServer::OnAddSystemAbility(int32_t systemAbilityId, const std::string &deviceId)
{
    AUDIO_INFO_LOG("SA Id is :%{public}d", systemAbilityId);
    int64_t stamp = ClockTime::GetCurNano();
    switch (systemAbilityId) {
#ifdef FEATURE_MULTIMODALINPUT_INPUT
        case MULTIMODAL_INPUT_SERVICE_ID:
            SubscribeVolumeKeyEvents();
            break;
#endif
        case DISTRIBUTED_KV_DATA_SERVICE_ABILITY_ID:
            InitKVStore();
            HandleKvDataShareEvent();
            break;
        case DISTRIBUTED_HARDWARE_DEVICEMANAGER_SA_ID:
            AddRemoteDevstatusCallback();
            break;
        case POWER_MANAGER_SERVICE_ID:
            GetScreenStates();
            SubscribePowerStateChangeEvents();
            RegisterPowerStateListener();
            RegisterSyncHibernateListener();
            break;
        case SUBSYS_ACCOUNT_SYS_ABILITY_ID_BEGIN:
            SubscribeOsAccountChangeEvents();
            SubscribeOsAccountSubProfileChangeEvents();
            break;
        case COMMON_EVENT_SERVICE_ID:
            SubscribeCommonEventExecute();
            break;
        case BACKGROUND_TASK_MANAGER_SERVICE_ID:
            SubscribeBackgroundTask();
            break;
        case APP_MGR_SERVICE_ID:
            RegisterAppStateListener();
            RegisterAppStateObserver();
            break;
#ifdef USB_ENABLE
        case USB_SYSTEM_ABILITY_ID:
            audioUsbManager_.Init(eventEntry_, FLAG_USB_SVC_UP);
            break;
#endif
        default:
            HandleAudioServerRelatedSystemAbility(systemAbilityId, deviceId);
            break;
    }
    // eg. done systemAbilityId: [3001] cost 780ms
    AUDIO_INFO_LOG("done systemAbilityId: [%{public}d] cost %{public}" PRId64 " ms", systemAbilityId,
        (ClockTime::GetCurNano() - stamp) / AUDIO_US_PER_SECOND);
}

void AudioPolicyServer::RegisterDefaultVolumeTypeListener()
{
    if (interruptService_ == nullptr) {
        AUDIO_ERR_LOG("RegisterDefaultVolumeTypeListener interruptService_ is nullptr!");
        return;
    }
    interruptService_->RegisterDefaultVolumeTypeListener();
}

void AudioPolicyServer::RegisterAccessibilityDuckFactorListener()
{
    if (interruptService_ == nullptr) {
        AUDIO_ERR_LOG("RegisterAccessibilityDuckFactorListener interruptService_ is nullptr!");
        return;
    }
    interruptService_->RegisterAccessibilityDuckFactorListener();
}

void AudioPolicyServer::RegisterPCModeListener()
{
    CHECK_AND_RETURN_LOG(interruptService_ != nullptr, "interruptService_ is nullptr");
    interruptService_->RegisterPCModeListener();
}

// Handles audioserver-related SA events, including startup trigger and post-start callbacks.
void AudioPolicyServer::HandleAudioServerRelatedSystemAbility(int32_t systemAbilityId,
    const std::string &deviceId)
{
    switch (systemAbilityId) {
        case AUDIO_DISTRIBUTED_SERVICE_ID:
            AddAudioServiceOnStart();
            break;
        case BLUETOOTH_HOST_SYS_ABILITY_ID:
            RegisterBluetoothListener();
            break;
#ifdef FEATURE_MULTIMODALINPUT_INPUT
        case INPUT_METHOD_SYSTEM_ABILITY_ID:
            SubscribeVolumeKeyEvents();
            break;
#endif
        case ACCESS_TOKEN_MANAGER_SERVICE_ID:
            RegisterPermStateChangeCallback();
            break;
        default:
            AUDIO_WARNING_LOG("unhandled sysabilityId:%{public}d",
                systemAbilityId);
            break;
    }
}

void AudioPolicyServer::HandleKvDataShareEvent()
{
    AUDIO_INFO_LOG("OnAddSystemAbility kv data service start");
    if (isInitMuteState_ == false && AudioPolicyUtils::GetInstance().IsDataShareReady()) {
        AUDIO_INFO_LOG("datashare is ready and need init mic mute state");
        InitMicrophoneMute();
    }
}

void AudioPolicyServer::OnRemoveSystemAbility(int32_t systemAbilityId, const std::string &deviceId)
{
    AUDIO_DEBUG_LOG("AudioPolicyServer::OnRemoveSystemAbility systemAbilityId:%{public}d removed", systemAbilityId);
}

#ifdef FEATURE_MULTIMODALINPUT_INPUT
bool AudioPolicyServer::MaxOrMinVolumeOption(const int32_t &volLevel, const int32_t keyType,
    const AudioStreamType &streamInFocus, int32_t zoneId)
{
    int32_t streamInFocusInt = static_cast<int32_t>(streamInFocus);
    int32_t volumeLevelMax = -1;
    int32_t volumeLevelMin = -1;
    GetMaxVolumeLevel(streamInFocusInt, volumeLevelMax);
    GetMinVolumeLevel(streamInFocusInt, volumeLevelMin);
    bool volLevelCheck = (keyType == OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP) ?
        volLevel >= volumeLevelMax : volLevel <= volumeLevelMin;
    if (volLevelCheck) {
        VolumeEvent volumeEvent;
        volumeEvent.volumeType = (streamInFocus == STREAM_ALL) ? STREAM_MUSIC : streamInFocus;
        volumeEvent.volume = volLevel;
        volumeEvent.volumeDegree = audioVolumeManager_.GetSystemVolumeDegreeInterface(streamInFocus, zoneId);
        volumeEvent.updateUi = true;
        volumeEvent.volumeGroupId = 0;
        volumeEvent.networkId = LOCAL_NETWORK_ID;
        volumeEvent.previousVolume = volLevel;
        std::shared_ptr<AudioDeviceDescriptor> deviceDesc = nullptr;
        if (zoneId == 0) {
            deviceDesc = audioActiveDevice_.GetDeviceForVolume(volumeEvent.volumeType);
        } else {
            std::vector<std::shared_ptr<AudioDeviceDescriptor>> devices =
            AudioZoneService::GetInstance().FetchOutputDevices(zoneId, STREAM_USAGE_UNKNOWN, 0, ROUTER_TYPE_DEFAULT);
            deviceDesc = !devices.empty() ? devices[0] : nullptr;
        }
        volumeEvent.networkId = deviceDesc == nullptr ? LOCAL_NETWORK_ID : deviceDesc->networkId_;
        volumeEvent.deviceType = deviceDesc == nullptr ? DEVICE_TYPE_NONE : deviceDesc->deviceType_;
        CHECK_AND_RETURN_RET_LOG(audioPolicyServerHandler_ != nullptr, false, "audioPolicyServerHandler_ is nullptr");
        audioPolicyServerHandler_->SendVolumeKeyEventCallback(volumeEvent);
        audioPolicyServerHandler_->SendVolumeDegreeEventCallback(volumeEvent);
        return true;
    }

    return false;
}
#endif

int32_t AudioPolicyServer::ReloadLoudVolumeMode(
    int32_t streamInFocus, int32_t setVolMode, bool &ret)
{
    ret = false;
#ifdef FEATURE_MULTIMODALINPUT_INPUT
    if (loudVolumeSupportMode_ == LOUD_VOLUME_NOT_SUPPORT) {
        return AUDIO_INVALID_PARAM;
    }
    if (audioVolumeManager_.ReloadLoudVolumeMode(static_cast<AudioStreamType>(streamInFocus),
        static_cast<SetLoudVolMode>(setVolMode)) == true) {
            ret = true;
            return AUDIO_OK;
        }
#endif
        return AUDIO_INVALID_PARAM;
}

void AudioPolicyServer::ChangeVolumeOnVoiceAssistant(AudioStreamType &streamInFocus)
{
    if (streamInFocus != AudioStreamType::STREAM_VOICE_ASSISTANT) {
        return;
    }
    auto currentDeviceType = audioActiveDevice_.GetCurrentOutputDeviceType();
    if (currentDeviceType == DEVICE_TYPE_BLUETOOTH_A2DP &&
        audioPolicyManager_.IsAbsVolumeScene(audioActiveDevice_.GetCurrentOutputDeviceMacAddr())) {
        streamInFocus = AudioStreamType::STREAM_MUSIC;
        return;
    }
    if (currentDeviceType == DEVICE_TYPE_NEARLINK) {
        streamInFocus = sleVoiceFlagFromNearlink_ ? AudioStreamType::STREAM_VOICE_CALL
                                                  : AudioStreamType::STREAM_MUSIC;
    }
}

#ifdef FEATURE_MULTIMODALINPUT_INPUT
int32_t AudioPolicyServer::RegisterVolumeKeyEvents(const int32_t keyType)
{
    if ((keyType != OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP) && (keyType != OHOS::MMI::KeyEvent::KEYCODE_VOLUME_DOWN)) {
        AUDIO_ERR_LOG("VolumeKeyEvents: invalid key type : %{public}d", keyType);
        return ERR_INVALID_PARAM;
    }
    AUDIO_INFO_LOG("RegisterVolumeKeyEvents: volume key: %{public}s.",
        (keyType == OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP) ? "up" : "down");

    MMI::InputManager *im = MMI::InputManager::GetInstance();
    CHECK_AND_RETURN_RET_LOG(im != nullptr, ERR_MMI_CREATION, "Failed to obtain INPUT manager");

    std::set<int32_t> preKeys;
    std::shared_ptr<OHOS::MMI::KeyOption> keyOption = std::make_shared<OHOS::MMI::KeyOption>();
    CHECK_AND_RETURN_RET_LOG(keyOption != nullptr, ERR_NULL_POINTER, "Invalid key option");
    WatchTimeout guard("keyOption->SetPreKeys:RegisterVolumeKeyEvents");
    keyOption->SetPreKeys(preKeys);
    keyOption->SetFinalKey(keyType);
    keyOption->SetFinalKeyDown(true);
    keyOption->SetFinalKeyDownDuration(VOLUME_KEY_DURATION);
    guard.CheckCurrTimeout();
    int32_t keySubId = im->SubscribeKeyEvent(keyOption, [=](std::shared_ptr<MMI::KeyEvent> keyEventCallBack) {
        AUDIO_PRERELEASE_LOGI("Receive volume key event: %{public}s.",
            (keyType == OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP) ? "up" : "down");
        int32_t ret = ProcessVolumeKeyEvents(keyType);
        if (ret != AUDIO_OK) {
            AUDIO_DEBUG_LOG("process volume key mute events need return[%{public}d]", ret);
            return;
        }
    });
    std::string RegistrationTime = GetTime();
    std::string keyName = (keyType == OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP ? "Volume Up" : "Volume Down");
    audioVolumeManager_.SaveVolumeKeyRegistrationInfo(keyName, RegistrationTime, keySubId,
        keySubId >= 0 ? true : false);
    AUDIO_INFO_LOG("RegisterVolumeKeyInfo keyType: %{public}s, RegistrationTime: %{public}s, keySubId: %{public}d,"
        " Regist Success: %{public}s",
        keyName.c_str(), RegistrationTime.c_str(), keySubId, keySubId >= 0 ? "true" : "false");

    if (keySubId < 0) {
        AUDIO_ERR_LOG("key: %{public}s failed", (keyType == OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP) ? "up" : "down");
        return ERR_MMI_SUBSCRIBE;
    }
    return keySubId;
}

bool AudioPolicyServer::IsContinueAddVol()
{
    int64_t cur = ClockTime::GetRealNano();
    // record history
    std::lock_guard<std::mutex> lock(volUpHistoryMutex_);
    volUpHistory_.push_back(cur);
    size_t total = volUpHistory_.size();
    if (total < ADD_VOL_RECORD_LIMIT) {
        return false;
    }
    // continue add vol for 3 times
    int64_t first = volUpHistory_.front();
    volUpHistory_.pop_front();
    if (cur - first >= ADD_VOL_DURATION_LIMIT) {
        return false;
    }
    AUDIO_WARNING_LOG("add vol %{public}zu times, first %{public}" PRId64" cur %{public}" PRId64 "", total, first, cur);
    return true;
}

void AudioPolicyServer::TriggerMuteCheck()
{
    Trace trace("AudioPolicyServer::TriggerMuteCheck");
    // get current running sessionId
    std::vector<std::shared_ptr<AudioRendererChangeInfo>> infos = {};
    streamCollector_.GetRunningRendererInfos(infos);
    if (infos.size() == 0) {
        AUDIO_WARNING_LOG("no running stream");
        return;
    }

    std::set<std::string> deviceClassSet;
    for (auto info : infos) {
        if (info == nullptr || info->outputDeviceInfo.IsRemote()) {
            continue;
        }
        auto deviceType = info->outputDeviceInfo.getType();
        std::string sinkPortName = audioPolicyUtils_.GetSinkPortName(deviceType, info->rendererInfo.pipeType);
        std::string deviceClass = audioPolicyUtils_.GetOutputDeviceClassBySinkPortName(sinkPortName);
        deviceClassSet.insert(deviceClass);
        AUDIO_INFO_LOG("uid-%{public}d pid-%{public}d:[%{public}d] running with pipe %{public}d on sink:%{public}s",
            info->clientUID, info->clientPid, info->sessionId, info->rendererInfo.pipeType, deviceClass.c_str());
    }

    bool mutePlay = false;
    for (auto sinkName : deviceClassSet) {
        int64_t volumeDataCount = 0;
        int32_t ret = AudioServerProxy::GetInstance().GetVolumeDataCount(sinkName, volumeDataCount);
        if (ret != SUCCESS) {
            AUDIO_WARNING_LOG("sink:%{public}s GetVolumeDataCount failed", sinkName.c_str());
            continue;
        }

        if (volumeDataCount < SILENT_FRAME_LIMIT) {
            mutePlay = true;
            AUDIO_WARNING_LOG("sink:%{public}s running with mute data", sinkName.c_str());
        }
    }

    if (mutePlay) {
        // print volume info
        AudioStreamType streamInFocus = GetCurrentStreamInFocus();
        int32_t volume =
            audioVolumeManager_.GetSystemVolumeLevelInterface(VolumeUtils::GetVolumeTypeFromStreamType(streamInFocus));
        AUDIO_WARNING_LOG("StreamInFocus is [%{public}d], volume is %{public}d", streamInFocus, volume);
    }
}

void AudioPolicyServer::GetActiveAudioInterruptZone(int32_t &zoneId, AudioStreamType &streamType)
{
    if (zoneId == 0) {
        AudioZoneService::GetInstance().GetActiveAudioInterruptZone(zoneId, streamType);
        if (!AudioZoneService::GetInstance().HasVolumeControllableDeviceInAudioZone()) { // zone has not device
            zoneId = 0;
        }
    } else {
        int32_t tmpStreamType = STREAM_DEFAULT;
        GetStreamInFocus(zoneId, tmpStreamType);
        streamType = static_cast<AudioStreamType>(tmpStreamType);
    }

    CHECK_AND_RETURN(audioVolumeManager_.IsNeedForceControlVolumeType());
    auto forceControlVolumeType = audioVolumeManager_.GetForceControlVolumeType();
    if (VolumeUtils::GetVolumeTypeFromStreamType(streamType) != forceControlVolumeType) {
        zoneId = 0;
    }
    AUDIO_INFO_LOG("force volume type, type:%{public}d", forceControlVolumeType);
    streamType = forceControlVolumeType;
}

int32_t AudioPolicyServer::ProcessVolumeKeyEvents(const int32_t keyType)
{
    if (keyType == OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP && IsContinueAddVol()) {
        std::thread([this]() { TriggerMuteCheck(); }).detach();
    }
    int32_t zoneId = AudioZoneService::GetInstance().CheckZoneExist(audioVolumeManager_.GetVolumeAdjustZoneId()) ?
        audioVolumeManager_.GetVolumeAdjustZoneId() : 0;
    AudioStreamType streamInFocus = AudioStreamType::STREAM_MUSIC; // use STREAM_MUSIC as default stream type
    if (volumeApplyToAll_) {
        streamInFocus = AudioStreamType::STREAM_ALL;
    } else if (Util::IsEnhancedRoutingSupported()) {
        AudioRendererInfo newRendererInfo;
        auto deviceDescs = eventEntry_->GetPreferredOutputDeviceDescriptors(
            newRendererInfo, SYSTEM_UID, LOCAL_NETWORK_ID);
        CHECK_AND_RETURN_RET_LOG(!deviceDescs.empty(), ERROR, "deviceDescs is empty");
        std::shared_ptr<AudioDeviceDescriptor> preferredDeviceDesc = deviceDescs.front();
        std::vector<AudioRendererInfo> rendererInfos;
        eventEntry_->GetActiveStreamRendererInfosForDevice(preferredDeviceDesc, rendererInfos);
        streamInFocus = interruptService_->GetHighestPriorityVolumeTypeFromStreams(rendererInfos);
    } else {
        GetActiveAudioInterruptZone(zoneId, streamInFocus);
        streamInFocus = VolumeUtils::GetVolumeTypeFromStreamType(streamInFocus);
    }
    AUDIO_INFO_LOG("streamInFocus is %{public}d, zoneId is %{public}d", streamInFocus, zoneId);
    bool active = false;
    IsStreamActive(streamInFocus, active);
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    if (isScreenOffOrLock_ && !active && !VolumeUtils::IsPCVolumeEnable() && !(IsScreenOnAdjustVolume())) {
        AUDIO_INFO_LOG("isScreenOffOrLock: %{public}d, active: %{public}d, screenOffAdjustVolumeEnable: %{public}d",
            isScreenOffOrLock_.load(), active, screenOffAdjustVolumeEnable_);
        return AUDIO_OK;
    }
    if (!VolumeUtils::IsPCVolumeEnable()) {
        ChangeVolumeOnVoiceAssistant(streamInFocus);
    }
    if (keyType == OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP &&
        audioVolumeManager_.GetStreamMuteInterface(streamInFocus, zoneId)) {
        AUDIO_INFO_LOG("VolumeKeyEvents: volumeKey: Up. volumeType %{public}d is mute. Unmute.", streamInFocus);
        SetStreamMuteInternal(streamInFocus, false, true, DEVICE_TYPE_NONE, zoneId);
        CHECK_AND_RETURN_RET_LOG(VolumeUtils::IsPCVolumeEnable(), ERROR_UNSUPPORTED, "phone need return");
    }
    if (keyType == OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP &&
        audioVolumeManager_.GetStreamMuteInterface(STREAM_SYSTEM) &&
        VolumeUtils::IsPCVolumeEnable()) {
        SetStreamMuteInternal(STREAM_SYSTEM, false, true);
    }
    return SetVolumeInternalByKeyEvent(streamInFocus, zoneId, keyType);
}
#endif

bool AudioPolicyServer::IsScreenOnAdjustVolume()
{
    if (screenOffAdjustVolumeEnable_ && isScreenOn_) {
        return true;
    }
    return false;
}

int32_t AudioPolicyServer::SetVolumeInternalByKeyEvent(AudioStreamType streamInFocus, int32_t zoneId,
    const int32_t keyType)
{
    int32_t volumeLevelInInt = audioVolumeManager_.GetSystemVolumeLevelInterface(streamInFocus, zoneId);
#ifdef FEATURE_MULTIMODALINPUT_INPUT
    if (loudVolumeSupportMode_ != LOUD_VOLUME_NOT_SUPPORT) {
        if (loudVolumeManager_ == nullptr) {
            AUDIO_ERR_LOG("loudVolumeManager_ is nullptr!");
        } else if (audioVolumeManager_.CheckLoudVolumeMode(volumeLevelInInt, keyType, streamInFocus)) {
            audioVolumeManager_.SendVolumeKeyEventCbWithUpdateUiOrNot(streamInFocus, true);
            AUDIO_INFO_LOG("device %{public}d, stream %{public}d, loud volume mode operation",
                audioActiveDevice_.GetCurrentOutputDeviceType(), streamInFocus);
            return AUDIO_OK;
        }
    }
#endif
    if (MaxOrMinVolumeOption(volumeLevelInInt, keyType, streamInFocus, zoneId)) {
        AUDIO_ERR_LOG("device %{public}d, stream %{public}d, volumelevel %{public}d invalid",
            audioActiveDevice_.GetCurrentOutputDeviceType(), streamInFocus, volumeLevelInInt);
        return ERROR_INVALID_PARAM;
    }

    volumeLevelInInt = (keyType == OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP) ? ++volumeLevelInInt :
         --volumeLevelInInt;

    VolumeUpdateOption info = { true, false, zoneId, -1, true };
    int32_t ret = audioVolumeManager_.SetSystemVolumeLevelWithOption(streamInFocus, volumeLevelInInt, zoneId, info);
    if (ret == ERR_SET_VOL_FAILED_BY_VOLUME_CONTROL_DISABLED) {
        audioVolumeManager_.SendVolumeKeyEventCbWithUpdateUiOrNot(streamInFocus, true);
    }
    if (volumeLevelInInt <= 0 && VolumeUtils::IsPCVolumeEnable()) {
        SetStreamMuteInternal(STREAM_SYSTEM, true, true);
    }
    return AUDIO_OK;
}

#ifdef FEATURE_MULTIMODALINPUT_INPUT
int32_t AudioPolicyServer::RegisterVolumeKeyMuteEvents()
{
    AUDIO_INFO_LOG("RegisterVolumeKeyMuteEvents: volume key: mute");
    MMI::InputManager *im = MMI::InputManager::GetInstance();
    CHECK_AND_RETURN_RET_LOG(im != nullptr, ERR_MMI_CREATION, "Failed to obtain INPUT manager");

    std::shared_ptr<OHOS::MMI::KeyOption> keyOptionMute = std::make_shared<OHOS::MMI::KeyOption>();
    CHECK_AND_RETURN_RET_LOG(keyOptionMute != nullptr, ERR_NULL_POINTER, "keyOptionMute: Invalid key option");
    std::set<int32_t> preKeys;
    WatchTimeout guard("keyOption->SetPreKeys:RegisterVolumeKeyMuteEvents");
    keyOptionMute->SetPreKeys(preKeys);
    keyOptionMute->SetFinalKey(OHOS::MMI::KeyEvent::KEYCODE_VOLUME_MUTE);
    keyOptionMute->SetFinalKeyDown(true);
    keyOptionMute->SetFinalKeyDownDuration(VOLUME_MUTE_KEY_DURATION);
    keyOptionMute->SetRepeat(false);
    guard.CheckCurrTimeout();
    int32_t muteKeySubId = im->SubscribeKeyEvent(keyOptionMute,
        [this](std::shared_ptr<MMI::KeyEvent> keyEventCallBack) {
            AUDIO_INFO_LOG("Receive volume key event: mute");
            AudioStreamType streamInFocus = AudioStreamType::STREAM_MUSIC; // use STREAM_MUSIC as default stream type
            bool isStreamMuted = false;
            if (volumeApplyToAll_) {
                streamInFocus = STREAM_ALL;
            } else {
                streamInFocus = VolumeUtils::GetVolumeTypeFromStreamType(GetCurrentStreamInFocus());
            }
            std::lock_guard<std::mutex> lock(systemVolumeMutex_);
            isStreamMuted = audioVolumeManager_.GetStreamMuteInterface(streamInFocus);
            SetStreamMuteInternal(streamInFocus, !isStreamMuted, true);
        });
    std::string keyType = "mute";
    std::string RegistrationTime = GetTime();
    audioVolumeManager_.SaveVolumeKeyRegistrationInfo(keyType, RegistrationTime, muteKeySubId,
        muteKeySubId >= 0 ? true : false);
    AUDIO_INFO_LOG("RegisterVolumeKeyInfo keyType: %{public}s, RegistrationTime: %{public}s, keySubId: %{public}d,"
        " Regist Success: %{public}s",
        keyType.c_str(), RegistrationTime.c_str(), muteKeySubId, muteKeySubId >= 0 ? "true" : "false");

    if (muteKeySubId < 0) {
        AUDIO_ERR_LOG("SubscribeKeyEvent: subscribing for mute failed ");
        return ERR_MMI_SUBSCRIBE;
    }
    return muteKeySubId;
}
#endif

#ifdef FEATURE_MULTIMODALINPUT_INPUT
void AudioPolicyServer::SubscribeVolumeKeyEvents()
{
    std::lock_guard<std::mutex> lock(subscribeVolumeKey_);
    if (hasSubscribedVolumeKeyEvents_.load()) {
        AUDIO_INFO_LOG("SubscribeVolumeKeyEvents: volume key events has been sunscirbed!");
        return;
    }

    AUDIO_INFO_LOG("SubscribeVolumeKeyEvents: first time.");
    int32_t resultOfVolumeUp = RegisterVolumeKeyEvents(OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP);
    SendMonitortEvent(OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP, resultOfVolumeUp);
    if (resultOfVolumeUp < 0 || resultOfVolumeUp >= MAX_RESULT_FOR_VOLUME_KEY) {
        AUDIO_ERR_LOG("failed to subscribe volume up key event.");
        failedVolumeKeyEvents_.insert(OHOS::MMI::KeyEvent::KEYCODE_VOLUME_UP);
    }
    int32_t resultOfVolumeDown = RegisterVolumeKeyEvents(OHOS::MMI::KeyEvent::KEYCODE_VOLUME_DOWN);
    SendMonitortEvent(OHOS::MMI::KeyEvent::KEYCODE_VOLUME_DOWN, resultOfVolumeDown);
    if (resultOfVolumeDown < 0 || resultOfVolumeDown >= MAX_RESULT_FOR_VOLUME_KEY) {
        AUDIO_ERR_LOG("failed to subscribe volume down key event.");
        failedVolumeKeyEvents_.insert(OHOS::MMI::KeyEvent::KEYCODE_VOLUME_DOWN);
    }
    int32_t resultOfMute = RegisterVolumeKeyMuteEvents();
    SendMonitortEvent(OHOS::MMI::KeyEvent::KEYCODE_MUTE, resultOfMute);
    if (resultOfMute < 0 || resultOfMute >= MAX_RESULT_FOR_VOLUME_KEY) {
        AUDIO_ERR_LOG("failed to subscribe volume mute key event.");
        failedVolumeKeyEvents_.insert(OHOS::MMI::KeyEvent::KEYCODE_MUTE);
    }

    if (failedVolumeKeyEvents_.size() == 0) {
        hasSubscribedVolumeKeyEvents_.store(true);
    } else {
        AUDIO_ERR_LOG("SubscribeVolumeKeyEvents: failed to subscribe key events.");
        hasSubscribedVolumeKeyEvents_.store(false);
        std::thread(&AudioPolicyServer::SubscribeVolumeKeyEventsRetryFunc, this).detach();
    }
    RecordBootStateTime(AudioPolicyServerBootState::REGISTER_VOLUME_KEY_EVENT, ClockTime::GetCurMilli());
}

void AudioPolicyServer::SubscribeVolumeKeyEventsRetryFunc()
{
    int32_t retryCount = 0;
    while (retryCount < MAX_RETRIES) {
        std::lock_guard<std::mutex> lock(subscribeVolumeKey_);
        if (failedVolumeKeyEvents_.size() == 0) {
            AUDIO_INFO_LOG("Three volume key events have been all sunscirbed! No need to retry.");
            hasSubscribedVolumeKeyEvents_.store(true);
            return;
        }
        for (auto it = failedVolumeKeyEvents_.begin(); it != failedVolumeKeyEvents_.end();) {
            int32_t key = *it;
            int32_t result = -1;
            if (key == OHOS::MMI::KeyEvent::KEYCODE_MUTE) {
                result = RegisterVolumeKeyMuteEvents();
                SendMonitortEvent(OHOS::MMI::KeyEvent::KEYCODE_MUTE, result);
            } else { // volume up or volume down
                result = RegisterVolumeKeyEvents(key);
                SendMonitortEvent(key, result);
            }

            if (result >= 0 && result < MAX_RESULT_FOR_VOLUME_KEY) {
                AUDIO_INFO_LOG("Subscribe volume key %{public}d event successfully.", key);
                it = failedVolumeKeyEvents_.erase(it);
            } else {
                it++;
            }
        }

        if (failedVolumeKeyEvents_.size() == 0) {
            AUDIO_INFO_LOG("Three volume key events have been all sunscirbed! Return.");
            hasSubscribedVolumeKeyEvents_.store(true);
            return;
        }
        retryCount++;
        CHECK_AND_RETURN_LOG(retryCount < MAX_RETRIES, "The function has been retried five times!");
        std::this_thread::sleep_for(std::chrono::seconds(RETRY_INTERVAL_SECONDS_S));
    }
}
#endif

void AudioPolicyServer::SendMonitortEvent(const int32_t keyType, int32_t resultOfVolumeKey)
{
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::ModuleId::AUDIO, Media::MediaMonitor::EventId::VOLUME_SUBSCRIBE,
        Media::MediaMonitor::EventType::BEHAVIOR_EVENT);
    bean->Add("SUBSCRIBE_KEY", TranslateKeyEvent(keyType));
    bean->Add("SUBSCRIBE_RESULT", static_cast<int32_t>(TranslateErrorCode(resultOfVolumeKey)));
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}

void AudioPolicyServer::SubscribeOsAccountChangeEvents()
{
    AUDIO_INFO_LOG("OnAddSystemAbility os_account service start");
    if (accountObserver_ == nullptr) {
        AccountSA::OsAccountSubscribeInfo osAccountSubscribeInfo;
        osAccountSubscribeInfo.SetOsAccountSubscribeType(AccountSA::OS_ACCOUNT_SUBSCRIBE_TYPE::SWITCHED);
        accountObserver_ = std::make_shared<AudioOsAccountInfo>(osAccountSubscribeInfo, this);
        ErrCode errCode = AccountSA::OsAccountManager::SubscribeOsAccount(accountObserver_);
        CHECK_AND_RETURN_LOG(errCode == ERR_OK, "account observer register fail");
        AUDIO_INFO_LOG("account observer register success");
    } else {
        AUDIO_ERR_LOG("account observer register already");
    }
}

void AudioPolicyServer::SubscribeOsAccountSubProfileChangeEvents()
{
    AUDIO_INFO_LOG("SubscribeOsAccountSubProfileChangeEvents start");
    if (subProfileObserver_ == nullptr) {
        std::set<AccountSA::OsAccountSubProfileEventType> types = {
            AccountSA::OsAccountSubProfileEventType::SWITCHED
        };
        subProfileObserver_ = std::make_shared<AudioSubProfileObserver>(this);
        ErrCode errCode = AccountSA::OsAccountSubProfileClient::GetInstance()
            .SubscribeOsAccountSubProfileEvents(types, subProfileObserver_);
        CHECK_AND_RETURN_LOG(errCode == ERR_OK, "sub-profile observer register fail");
        AUDIO_INFO_LOG("sub-profile observer register success");
    } else {
        AUDIO_ERR_LOG("sub-profile observer register already");
    }
}

void AudioPolicyServer::AddAudioServiceOnStart()
{
    AUDIO_INFO_LOG("OnAddSystemAbility audio service start");
    if (!isFirstAudioServiceStart_) {
        RegisterParamCallback();
        ConnectServiceAdapter();
        LoadEffectLibrary();
        isFirstAudioServiceStart_ = true;
        distributeDeviceCond_.notify_all();
        // Register SA listener(s) that should start only after audioserver is up.
        AddSystemAbilityListenerAfterAudioServerStart();
    } else {
        AUDIO_WARNING_LOG("OnAddSystemAbility audio service is not first start");
    }
}

void AudioPolicyServer::AddRemoteDevstatusCallback()
{
    AUDIO_INFO_LOG("add remote dev status callback start");
    audioPolicyService_.RegisterRemoteDevStatusCallback();
}

void AudioPolicyServer::SubscribePowerStateChangeEvents()
{
    sptr<PowerMgr::IPowerStateCallback> powerStateCallback_ =
        new (std::nothrow) AudioPolicyServerPowerStateCallback(this);

    if (powerStateCallback_ == nullptr) {
        AUDIO_ERR_LOG("subscribe create power state callback Create Error");
        return;
    }

    WatchTimeout guard("PowerMgr::PowerMgrClient::GetInstance().RegisterPowerStateCallback:AddRemoteDevstatus");
    bool RegisterSuccess = PowerMgr::PowerMgrClient::GetInstance().RegisterPowerStateCallback(powerStateCallback_,
        false);
    guard.CheckCurrTimeout();
    if (!RegisterSuccess) {
        AUDIO_ERR_LOG("register power state callback failed");
    } else {
        AUDIO_INFO_LOG("register power state callback success");
        powerStateCallbackRegister_ = true;
    }
}

void AudioCommonEventSubscriber::OnReceiveEvent(const EventFwk::CommonEventData &eventData)
{
    if (eventReceiver_ == nullptr) {
        AUDIO_ERR_LOG("eventReceiver_ is nullptr");
        return;
    }
    eventReceiver_(eventData);
}

void AudioPolicyServer::SubscribeBackgroundTask()
{
    AUDIO_INFO_LOG("In");
    audioBackgroundManager_.SubscribeBackgroundTask();
}

void AudioPolicyServer::SubscribeCommonEventExecute()
{
    if (isAlreadyRegisterCommonEventListener_) {
        AUDIO_INFO_LOG("already registed common event listener, return");
        return;
    }
    SubscribeCommonEvent("usual.event.DATA_SHARE_READY");
    SubscribeCommonEvent("usual.event.dms.rotation_changed");
    SubscribeCommonEvent("usual.event.bluetooth.remotedevice.NAME_UPDATE");
    SubscribeCommonEvent("usual.event.nearlink.remotedevice.NAME_UPDATE");
    SubscribeCommonEvent("usual.event.SCREEN_ON");
    SubscribeCommonEvent("usual.event.SCREEN_OFF");
    SubscribeCommonEvent("usual.event.SCREEN_LOCKED");
    SubscribeCommonEvent("usual.event.SCREEN_UNLOCKED");
    SubscribeCommonEvent("usual.event.LOCALE_CHANGED");
    SubscribeCommonEvent("usual.event.USER_STARTED");
    SubscribeCommonEvent("usual.event.dms.cast_plugged_changed");
#ifdef USB_ENABLE
    audioUsbManager_.SubscribeEvent(FLAG_CES_SVC_UP);
#endif
    OHOS::Singleton<SafeVolumeEventSubscriber>::GetInstance().SubscribeSafeVolumeEvent();
    isAlreadyRegisterCommonEventListener_ = true;
}

void AudioPolicyServer::SubscribeCommonEvent(const std::string event)
{
    EventFwk::MatchingSkills matchingSkills;
    matchingSkills.AddEvent(event);
    EventFwk::CommonEventSubscribeInfo subscribeInfo(matchingSkills);
    if (event == "usual.event.dms.rotation_changed") {
        subscribeInfo.SetPermission("ohos.permission.PUBLISH_DISPLAY_ROTATION_EVENT");
    }
    auto commonSubscribePtr = std::make_shared<AudioCommonEventSubscriber>(subscribeInfo,
        std::bind(&AudioPolicyServer::OnReceiveEvent, this, std::placeholders::_1));
    if (commonSubscribePtr == nullptr) {
        AUDIO_ERR_LOG("commonSubscribePtr is nullptr");
        return;
    }
    AUDIO_INFO_LOG("subscribe event: %s action", event.c_str());
    EventFwk::CommonEventManager::SubscribeCommonEvent(commonSubscribePtr);
}

void AudioPolicyServer::StartRingtoneInitThread()
{
    // The thread is joined in StopWorkerThreads() (OnStop()/dtor); on shutdown it skips
    // CallRingtoneLibrary so it never touches process-level statics after shutdown began.
    CHECK_AND_RETURN_LOG(!isWorkerThreadsShuttingDown_.load(), "worker threads shutting down, skip");
    std::lock_guard<std::mutex> threadLock(workerThreadsMutex_);
    CHECK_AND_RETURN_LOG(!ringtoneInitThread_.joinable(), "ringtone init thread already running");
    ringtoneInitThread_ = std::thread([this]() {
        if (!isWorkerThreadsShuttingDown_.load()) {
            CallRingtoneLibrary();
        }
    });
}

void AudioPolicyServer::HandleDataShareReadyEvent()
{
    if (isInitRingtoneReady_ == false) {
        StartRingtoneInitThread();
        isInitRingtoneReady_ = true;
    }
    AUDIO_INFO_LOG("DATA_SHARE_READY event received");
    audioPolicyManager_.SetDataShareReady(true);
    RegisterDataObserver();
    if (isInitMuteState_ == false) {
        AUDIO_INFO_LOG("receive DATA_SHARE_READY action and need init mic mute state");
        InitMicrophoneMute();
    }
    if (isInitSettingsData_ == false) {
        AUDIO_INFO_LOG("First receive DATA_SHARE_READY action and need init SettingsData");
        InitKVStore();
        NotifySettingsDataReady();
        isInitSettingsData_ = true;
    }
    RegisterDefaultVolumeTypeListener();
    RegisterAccessibilityDuckFactorListener();
    RegisterPCModeListener();
    SubscribeAccessibilityConfigObserver();
}

void AudioPolicyServer::OnReceiveEvent(const EventFwk::CommonEventData &eventData)
{
    const AAFwk::Want& want = eventData.GetWant();
    std::string action = want.GetAction();
    if (action == "usual.event.DATA_SHARE_READY") {
        HandleDataShareReadyEvent();
    } else if (action == "usual.event.dms.rotation_changed") {
        uint32_t rotate = static_cast<uint32_t>(want.GetIntParam("rotation", 0));
        AUDIO_INFO_LOG("Set rotation to audioeffectchainmanager is %{public}d", rotate);
        AudioServerProxy::GetInstance().SetRotationToEffectProxy(rotate);
    } else if (action == "usual.event.bluetooth.remotedevice.NAME_UPDATE" ||
        action == "usual.event.nearlink.remotedevice.NAME_UPDATE") {
        std::string deviceName  = want.GetStringParam("remoteName");
        std::string macAddress = want.GetStringParam("deviceAddr");
        eventEntry_->OnReceiveUpdateDeviceNameEvent(macAddress, deviceName);
    } else if (action == "usual.event.SCREEN_ON") {
        AUDIO_INFO_LOG("receive SCREEN_ON action, control audio focus if need");
        isScreenOn_ = true;
        CHECK_AND_RETURN_LOG(coreService_, "coreService_ is nullptr");
        coreService_->SetFirstScreenOn();
        CHECK_AND_RETURN_LOG(powerStateListener_, "powerStateListener_ is nullptr");
        powerStateListener_->ControlAudioFocus(false);
    } else if (action == "usual.event.SCREEN_OFF") {
        AUDIO_INFO_LOG("receive SCREEN_OFF action, control audio focus if need");
        isScreenOn_ = false;
    } else if (action == "usual.event.SCREEN_LOCKED") {
        AUDIO_INFO_LOG("receive SCREEN_OFF or SCREEN_LOCKED action, control audio volume change if stream is active");
        isScreenOffOrLock_ = true;
    } else if (action == "usual.event.SCREEN_UNLOCKED") {
        UnlockEvent();
    } else if (action == "usual.event.LOCALE_CHANGED" || action == "usual.event.USER_STARTED") {
        CallRingtoneLibrary();
    } else if (action == "usual.event.dms.cast_plugged_changed") {
        AUDIO_INFO_LOG("on receive cast plug event, eventType :%{public}s", eventData.GetData().c_str());
        if (eventData.GetData() == "1") {
            // cast plug in
            audioPolicyManager_.HandleCastingConnection();
            audioPolicyManager_.SetMaxVolumeForDpBoardcast();
        } else if (eventData.GetData() == "0") {
            // cast plug out
            audioPolicyManager_.HandleCastingDisconnection();
        }
    } else if (action == "usual.event.SIM_STATE_CHANGED") {
        HandleSimStateChange();
    }
}

void AudioPolicyServer::HandleSimStateChange()
{
    AUDIO_INFO_LOG("on receive usual.event.SIM_STATE_CHANGED");
    {
        std::lock_guard<std::mutex> lock(simStateChangeMutex_);
        if (isSimStateChangeProcessing_) {
            AUDIO_INFO_LOG("SIM_STATE_CHANGED processing, ignored");
            return;
        }
        isSimStateChangeProcessing_ = true;
    }
    // The thread is joined in StopWorkerThreads() (OnStop()/dtor) and its wait is interruptible,
    // so it never touches process-level statics after shutdown has begun.
    std::lock_guard<std::mutex> threadLock(workerThreadsMutex_);
    if (isWorkerThreadsShuttingDown_.load()) {
        // Reset the flag taken above: no worker thread will be started to reset it on these
        // early-exit paths, leaving it stuck at true would block all future SIM events.
        std::lock_guard<std::mutex> lock(simStateChangeMutex_);
        isSimStateChangeProcessing_ = false;
        return;
    }
    CHECK_AND_RETURN_LOG(!simStateChangeThread_.joinable(), "sim state thread already running");
    simStateChangeThread_ = std::thread(&AudioPolicyServer::ProcessSimStateChangeTimeout, this);
}

void AudioPolicyServer::ProcessSimStateChangeTimeout()
{
    {
        // Interruptible wait: on shutdown the thread wakes up early and skips the ringtone
        // refresh below, so it never touches process-level statics after shutdown began.
        std::unique_lock<std::mutex> lock(workerThreadsMutex_);
        bool interruptedByShutdown = workerThreadsCv_.wait_for(lock,
            std::chrono::seconds(DATASHARE_SERVICE_TIMEOUT_SECONDS),
            [this]() { return isWorkerThreadsShuttingDown_.load(); });
        if (interruptedByShutdown) {
            AUDIO_INFO_LOG("sim state worker interrupted by shutdown, skip CallRingtoneLibrary");
        }
    }
    if (!isWorkerThreadsShuttingDown_.load()) {
        CallRingtoneLibrary(true);
    }
    {
        std::lock_guard<std::mutex> lock(simStateChangeMutex_);
        isSimStateChangeProcessing_ = false;
    }
}

void AudioPolicyServer::StopWorkerThreads()
{
    // Idempotent: safe to call from both OnStop() and ~AudioPolicyServer().
    std::thread simStateThread;
    std::thread ringtoneThread;
    {
        std::lock_guard<std::mutex> lock(workerThreadsMutex_);
        if (isWorkerThreadsShuttingDown_.exchange(true)) {
            return; // already stopped or stopping
        }
        workerThreadsCv_.notify_all();
        simStateThread = std::move(simStateChangeThread_);
        ringtoneThread = std::move(ringtoneInitThread_);
    }
    // Join outside the lock: the workers briefly take workerThreadsMutex_ while exiting.
    if (simStateThread.joinable()) {
        simStateThread.join();
    }
    if (ringtoneThread.joinable()) {
        ringtoneThread.join();
    }
}

void AudioPolicyServer::UnlockEvent()
{
    if (isRingtoneEL2Ready_ == false) {
        isRingtoneEL2Ready_ =  CallRingtoneLibrary() == SUCCESS;
    }
    AUDIO_INFO_LOG("receive SCREEN_UNLOCKED action, can change volume");
    isScreenOffOrLock_ = false;
    if (interruptService_ != nullptr) {
        interruptService_->OnUserUnlocked();
    }
}

void AudioPolicyServer::CheckSubscribePowerStateChange()
{
    if (powerStateCallbackRegister_) {
        return;
    }

    SubscribePowerStateChangeEvents();

    if (powerStateCallbackRegister_) {
        AUDIO_DEBUG_LOG("PowerState CallBack Register Success");
    } else {
        AUDIO_ERR_LOG("PowerState CallBack Register Failed");
    }
}

AudioPolicyServer::AudioPolicyServerPowerStateCallback::AudioPolicyServerPowerStateCallback(
    AudioPolicyServer* policyServer) : PowerMgr::PowerStateCallbackStub(), policyServer_(policyServer)
{}

void AudioPolicyServer::AudioPolicyServerPowerStateCallback::OnAsyncPowerStateChanged(PowerMgr::PowerState state)
{
    policyServer_->audioOffloadStream_.HandlePowerStateChanged(state);
}

void AudioPolicyServer::InitKVStore()
{
    audioVolumeManager_.InitKVStore();
}

void AudioPolicyServer::NotifySettingsDataReady()
{
    Trace trace("AudioPolicyServer::NotifySettingsDataReady");
    AUDIO_INFO_LOG("SettingsData Ready");
    AudioServerProxy::GetInstance().NotifySettingsDataReady();
}

void AudioPolicyServer::ConnectServiceAdapter()
{
    if (!eventEntry_->ConnectServiceAdapter()) {
        AUDIO_ERR_LOG("ConnectServiceAdapter Error in connecting to audio service adapter");
        return;
    }
}

void AudioPolicyServer::LoadEffectLibrary()
{
    audioPolicyService_.LoadEffectLibrary();
}

int32_t AudioPolicyServer::GetMaxVolumeLevel(int32_t volumeType, int32_t &volumeLevel, int32_t deviceType)
{
    int32_t zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(IPCSkeleton::GetCallingAppUid(), OUTPUT_DEVICE);
    volumeLevel = audioVolumeManager_.GetMaxVolumeLevel(static_cast<AudioVolumeType>(volumeType),
                                                        static_cast<DeviceType>(deviceType), zoneId);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetMinVolumeLevel(int32_t volumeType, int32_t &volumeLevel, int32_t deviceType)
{
    int32_t zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(IPCSkeleton::GetCallingAppUid(), OUTPUT_DEVICE);
    volumeLevel = audioVolumeManager_.GetMinVolumeLevel(static_cast<AudioVolumeType>(volumeType),
                                                        static_cast<DeviceType>(deviceType), zoneId);
    return SUCCESS;
}

// deprecated since api 9.
int32_t AudioPolicyServer::SetSystemVolumeLevelLegacy(int32_t streamTypeIn, int32_t volumeLevel)
{
    AudioStreamType streamType = static_cast<AudioStreamType>(streamTypeIn);
    if (audioVolumeManager_.ShouldNotifyForLegacyVolume(volumeLevel) && !PermissionUtil::VerifySystemPermission()) {
        audioVolumeManager_.HandleLegacyHighVolumeNotification(VolumeNotifyActionType::ACTION_PUBLISH,
            streamType, volumeLevel);
        return SUCCESS;
    }
    if (!AudioVolumeUtils::GetInstance().IsVolumeTypeValid(streamType)) {
        return ERR_NOT_SUPPORTED;
    }
    if (!audioVolumeManager_.IsVolumeLevelValid(streamType, volumeLevel)) {
        return ERR_NOT_SUPPORTED;
    }
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    int32_t zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(IPCSkeleton::GetCallingAppUid(), OUTPUT_DEVICE);
    VolumeUpdateOption info = { false };
    return audioVolumeManager_.SetSystemVolumeLevelWithOption(streamType, volumeLevel, zoneId, info);
}

int32_t AudioPolicyServer::SetAdjustVolumeForZone(int32_t zoneId)
{
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("SetAppVolumeLevel: No system permission");
        return ERR_PERMISSION_DENIED;
    }
    int32_t ret = audioVolumeManager_.SetAdjustVolumeForZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "Fail to SetAdjustVolumeForZone");

    // when zone update, send a volume event to update the volume display
    auto deviceDesc = audioActiveDevice_.GetDeviceForVolume(STREAM_MUSIC);
    audioVolumeManager_.SendVolumeKeyEventCbWithUpdateUiOrNot(STREAM_MUSIC, false, zoneId, deviceDesc);
    return ret;
}

int32_t AudioPolicyServer::SetVoipRendererMute(int32_t appUid, int64_t streamId, bool muted,
    const sptr<IRemoteObject> &callerObj)
{
    CHECK_AND_RETURN_RET_LOG(VerifyPermission(MUTE_VOIP_PLAYBACK_PERMISSION),
        ERR_PERMISSION_DENIED, "No mute voip permission");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    CHECK_AND_RETURN_RET_LOG(coreService_->IsStreamBelongToUid(appUid, streamId), ERR_INVALID_PARAM,
        "The streamId %{public}d does not belong to appUid %{public}d!", static_cast<int32_t>(streamId), appUid);

    int32_t callerUid = IPCSkeleton::GetCallingAppUid();
    RegisterVoipMuteDeathRecipient(callerUid, callerObj);
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    AUDIO_INFO_LOG("callerUid: %{public}d, appUid: %{public}d, streamId: %{public}d, muted: %{public}d",
        callerUid, appUid, static_cast<int32_t>(streamId), muted);
    return audioVolumeManager_.SetVoipRendererMute(callerUid, appUid, streamId, muted);
}

int32_t AudioPolicyServer::SetVoipCapturerMute(int32_t appUid, int64_t streamId, bool muted,
    const sptr<IRemoteObject> &callerObj)
{
    CHECK_AND_RETURN_RET_LOG(VerifyPermission(MUTE_VOIP_CAPTURE_PERMISSION),
        ERR_PERMISSION_DENIED, "No mute voip permission");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    CHECK_AND_RETURN_RET_LOG(coreService_->IsStreamBelongToUid(appUid, streamId), ERR_INVALID_PARAM,
        "The streamId %{public}d does not belong to appUid %{public}d!", static_cast<int32_t>(streamId), appUid);

    int32_t callerUid = IPCSkeleton::GetCallingAppUid();
    RegisterVoipMuteDeathRecipient(callerUid, callerObj);
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    AUDIO_INFO_LOG("callerUid: %{public}d, appUid: %{public}d, streamId: %{public}d, muted: %{public}d",
        callerUid, appUid, static_cast<int32_t>(streamId), muted);
    return audioVolumeManager_.SetVoipCapturerMute(callerUid, appUid, streamId, muted);
}

void AudioPolicyServer::RegisterVoipMuteDeathRecipient(int32_t callerUid, const sptr<IRemoteObject> &callerObj)
{
    CHECK_AND_RETURN_LOG(callerObj != nullptr, "callerObj is null, skip voip mute death recipient");
    std::lock_guard<std::mutex> lock(voipMuteMutex_);
    if (voipMuteDeathRecipients_.find(callerUid) != voipMuteDeathRecipients_.end()) {
        AUDIO_DEBUG_LOG("voip mute death recipient already registered for callerUid:%{public}d", callerUid);
        return;
    }
    sptr<IRemoteObject::DeathRecipient> dr = new(std::nothrow) PolicyClientDeathRecipient(
        [this, callerUid]() { this->OnVoipMuteCallerDied(callerUid); });
    CHECK_AND_RETURN_LOG(dr != nullptr, "create PolicyClientDeathRecipient failed for voip Mute");
    if (!callerObj->AddDeathRecipient(dr)) {
        AUDIO_WARNING_LOG("AddDeathRecipient failed for callerUid:%{public}d", callerUid);
        return;
    }
    voipMuteDeathRecipients_[callerUid] = dr;
    AUDIO_INFO_LOG("register voip mute death recipient for callerUid:%{public}d", callerUid);
}

void AudioPolicyServer::OnVoipMuteCallerDied(int32_t callerUid)
{
    AUDIO_INFO_LOG("voip mute caller died, callerUid:%{public}d", callerUid);
    audioVolumeManager_.ClearVoipMuteByCallerUid(callerUid);
    sptr<IRemoteObject::DeathRecipient> dr;
    {
        std::lock_guard<std::mutex> lock(voipMuteMutex_);
        auto it = voipMuteDeathRecipients_.find(callerUid);
        if (it != voipMuteDeathRecipients_.end()) {
            dr = std::move(it->second);
            voipMuteDeathRecipients_.erase(it);
        }
    }
}

void AudioPolicyServer::RegisterAppVolumeMuteAndHideDeathRecipient(int32_t callerUid,
    const sptr<IRemoteObject> &callerObj)
{
    CHECK_AND_RETURN_LOG(callerObj != nullptr, "callerObj is null, skip app volume mute and hide death recipient");
    std::lock_guard<std::mutex> lock(appVolumeMuteAndHideMutex_);
    if (appVolumeMuteAndHideDeathRecipients_.find(callerUid) != appVolumeMuteAndHideDeathRecipients_.end()) {
        AUDIO_DEBUG_LOG("app volume mute and hide death recipient already registered for callerUid:%{public}d",
            callerUid);
        return;
    }
    sptr<IRemoteObject::DeathRecipient> dr = new(std::nothrow) PolicyClientDeathRecipient(
        [this, callerUid]() { this->OnAppVolumeMuteAndHideCallerDied(callerUid); });
    CHECK_AND_RETURN_LOG(dr != nullptr, "create PolicyClientDeathRecipient failed for app volume mute and hide");
    if (!callerObj->AddDeathRecipient(dr)) {
        AUDIO_WARNING_LOG("AddDeathRecipient failed for callerUid:%{public}d", callerUid);
        return;
    }
    appVolumeMuteAndHideDeathRecipients_[callerUid] = dr;
    AUDIO_INFO_LOG("register app volume mute and hide death recipient for callerUid:%{public}d", callerUid);
}

void AudioPolicyServer::OnAppVolumeMuteAndHideCallerDied(int32_t callerUid)
{
    AUDIO_INFO_LOG("app volume mute and hide caller died, callerUid:%{public}d", callerUid);
    audioVolumeManager_.ClearAppMuteAndHideByOwnerUid(callerUid);
    sptr<IRemoteObject::DeathRecipient> dr;
    {
        std::lock_guard<std::mutex> lock(appVolumeMuteAndHideMutex_);
        auto it = appVolumeMuteAndHideDeathRecipients_.find(callerUid);
        if (it != appVolumeMuteAndHideDeathRecipients_.end()) {
            dr = std::move(it->second);
            appVolumeMuteAndHideDeathRecipients_.erase(it);
        }
    }
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::SetAppVolumeMuted(int32_t appUid, bool muted, int32_t volumeFlag)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    std::string bundleName = AudioBundleManager::GetBundleNameFromUid(IPCSkeleton::GetCallingAppUid());
    if (bundleName == SCENE_BOARD_PACKAGE_NAME) {
        return audioVolumeManager_.SetSystemAppVolumeMutedForUid(appUid, muted);
    }
    AUDIO_INFO_LOG("appUid: %{public}d, muted: %{public}d", appUid, muted);
    return audioVolumeManager_.SetAppVolumeMuted(appUid, muted);
}

int32_t AudioPolicyServer::SetAppVolumeMuteAndHideVolumeBar(int32_t appUid, bool muted,
    const sptr<IRemoteObject> &callerObj)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    int32_t callerUid = IPCSkeleton::GetCallingAppUid();
    RegisterAppVolumeMuteAndHideDeathRecipient(callerUid, callerObj);
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    AUDIO_INFO_LOG("appUid: %{public}d, muted: %{public}d, callerUid: %{public}d", appUid, muted, callerUid);
    return audioVolumeManager_.SetAppVolumeMuteAndHideVolumeBar(appUid, muted);
}

int32_t AudioPolicyServer::SetSystemAppVolumePercentageForUid(int32_t appUid, int32_t volumePercentage)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    CHECK_AND_RETURN_RET_LOG(volumePercentage >= MIN_VOLUME_PERCENTAGE && volumePercentage <= MAX_VOLUME_PERCENTAGE,
        ERR_INVALID_PARAM, "volume percentage range error");
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    return audioVolumeManager_.SetSystemAppVolumePercentageWithCallback(appUid, volumePercentage);
}

int32_t AudioPolicyServer::SetVolumeProtectionInfo(const VolumeProtectionConfig &config)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    return audioVolumeManager_.SetVolumeProtectionInfo(config);
}

int32_t AudioPolicyServer::ClearVolumeProtection()
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    return audioVolumeManager_.ClearVolumeProtection();
}

int32_t AudioPolicyServer::ConfirmVolumeLimitExceeded(int32_t volumeType, bool confirmResult)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    return audioVolumeManager_.ConfirmVolumeLimitExceeded(static_cast<AudioVolumeType>(volumeType), confirmResult);
}

int32_t AudioPolicyServer::SetAppRingMuted(int32_t appUid, bool muted)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "no system permission");
    AUDIO_INFO_LOG("SetAppRingMutedInternal appUid: %{public}d, muted: %{public}d", appUid, muted);
    int32_t ret = audioVolumeManager_.SetAppRingMuted(appUid, muted);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "Failed to set app ring to mute");
    return SUCCESS;
}


int32_t AudioPolicyServer::SetUnmuteWhitelist(const std::vector<int32_t> &uids,
    const sptr<IRemoteObject> &callerObj)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission for SetUnmuteWhitelist");
    CHECK_AND_RETURN_RET_LOG(callerObj != nullptr, ERR_INVALID_PARAM,
        "callerObj is null for SetUnmuteWhitelist");
    CHECK_AND_RETURN_RET_LOG(uids.size() > 0 && uids.size() <= MAX_UNMUTE_WHITELIST_SIZE, ERR_INVALID_PARAM,
        "uids size %{public}zu invalid for SetUnmuteWhitelist", uids.size());
    int32_t callerUid = IPCSkeleton::GetCallingAppUid();
    int32_t ret = RegisterUnmuteWhitelistDeathRecipient(callerUid, callerObj);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    return audioVolumeManager_.SetUnmuteWhitelist(uids);
}

int32_t AudioPolicyServer::ClearUnmuteWhitelist()
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    int32_t callerUid = IPCSkeleton::GetCallingAppUid();
    int32_t ret = RemoveUnmuteWhitelistDeathRecipient(callerUid);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    return audioVolumeManager_.ClearUnmuteWhitelist();
}

int32_t AudioPolicyServer::RegisterUnmuteWhitelistDeathRecipient(int32_t callerUid,
    const sptr<IRemoteObject> &callerObj)
{
    std::lock_guard<std::mutex> lock(unmuteWhitelistMutex_);
    if (!unmuteWhitelistDeathRecipients_.empty()) {
        if (unmuteWhitelistDeathRecipients_.find(callerUid) == unmuteWhitelistDeathRecipients_.end()) {
            AUDIO_ERR_LOG("unmutelist already held by %{public}d, not available for %{public}d",
                unmuteWhitelistDeathRecipients_.begin()->first, callerUid);
            return ERR_ILLEGAL_STATE;
        }
        AUDIO_DEBUG_LOG("unmutelist death recipient already registered for uid:%{public}d",
            callerUid);
        return SUCCESS;
    }
    sptr<IRemoteObject::DeathRecipient> dr = new(std::nothrow) PolicyClientDeathRecipient(
        [this, callerUid]() { this->OnUnmuteWhitelistCallerDied(callerUid); });
    CHECK_AND_RETURN_RET_LOG(dr != nullptr, ERR_NO_MEMORY,
        "create PolicyClientDeathRecipient failed for unmute whitelist");
    if (!callerObj->AddDeathRecipient(dr)) {
        AUDIO_WARNING_LOG("AddDeathRecipient failed for uid:%{public}d", callerUid);
        return ERR_OPERATION_FAILED;
    }
    unmuteWhitelistDeathRecipients_[callerUid] = dr;
    AUDIO_INFO_LOG("register unmute list death recipient for uid:%{public}d", callerUid);
    return SUCCESS;
}

void AudioPolicyServer::OnUnmuteWhitelistCallerDied(int32_t callerUid)
{
    AUDIO_INFO_LOG("unmute list caller died, callerUid:%{public}d", callerUid);
    sptr<IRemoteObject::DeathRecipient> dr;
    {
        std::lock_guard<std::mutex> lock(unmuteWhitelistMutex_);
        auto it = unmuteWhitelistDeathRecipients_.find(callerUid);
        if (it != unmuteWhitelistDeathRecipients_.end()) {
            dr = std::move(it->second);
            unmuteWhitelistDeathRecipients_.erase(it);
        }
    }
    audioVolumeManager_.ClearUnmuteWhitelist();
}

int32_t AudioPolicyServer::RemoveUnmuteWhitelistDeathRecipient(int32_t callerUid)
{
    std::lock_guard<std::mutex> lock(unmuteWhitelistMutex_);
    if (!unmuteWhitelistDeathRecipients_.empty() &&
        unmuteWhitelistDeathRecipients_.find(callerUid) == unmuteWhitelistDeathRecipients_.end()) {
        AUDIO_ERR_LOG("clear unmute list abort for callerUid:%{public}d, heldUid:%{public}d",
            callerUid, unmuteWhitelistDeathRecipients_.begin()->first);
        return ERR_ILLEGAL_STATE;
    }
    AUDIO_INFO_LOG("remove unmute list death recipient for uid:%{public}d", callerUid);
    unmuteWhitelistDeathRecipients_.erase(callerUid);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetSystemVolumeLevel(int32_t streamTypeIn, int32_t volumeLevel, int32_t volumeFlag,
    int32_t uid, int32_t zoneId)
{
    AudioStreamType streamType = static_cast<AudioStreamType>(streamTypeIn);
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("SetSystemVolumeLevel: No system permission");
        return ERR_PERMISSION_DENIED;
    }

    if (!AudioVolumeUtils::GetInstance().IsVolumeTypeValid(streamType)) {
        return ERR_NOT_SUPPORTED;
    }
    if (!audioVolumeManager_.IsVolumeLevelValid(streamType, volumeLevel)) {
        return ERR_NOT_SUPPORTED;
    }

    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    bool flag = volumeFlag == VolumeFlag::FLAG_SHOW_SYSTEM_UI;
    VolumeUpdateOption info = { flag };
    if (zoneId == INVALID_ZONEID) {
        if (uid != 0) {
            zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(uid, OUTPUT_DEVICE);
            return audioVolumeManager_.SetSystemVolumeLevelWithOption(streamType, volumeLevel, zoneId, info);
        }
        zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(IPCSkeleton::GetCallingAppUid(), OUTPUT_DEVICE);
    }
    return audioVolumeManager_.SetSystemVolumeLevelWithOption(streamType, volumeLevel, zoneId, info);
}

int32_t AudioPolicyServer::SetSystemVolumeLevelWithDevice(int32_t streamTypeIn, int32_t volumeLevel,
    int32_t deviceTypeIn, int32_t volumeFlag, const std::string &macAddress)
{
    AudioStreamType streamType = static_cast<AudioStreamType>(streamTypeIn);
    DeviceType deviceType = static_cast<DeviceType>(deviceTypeIn);
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("SetSystemVolumeLevelWithDevice: No system permission");
        return ERR_PERMISSION_DENIED;
    }

    if (!AudioVolumeUtils::GetInstance().IsVolumeTypeValid(streamType)) {
        return ERR_NOT_SUPPORTED;
    }
    if (!audioVolumeManager_.IsVolumeLevelValid(streamType, volumeLevel)) {
        return ERR_NOT_SUPPORTED;
    }

    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    return SetSystemVolumeLevelWithDeviceInternal(streamType, volumeLevel,
        volumeFlag == VolumeFlag::FLAG_SHOW_SYSTEM_UI, deviceType, macAddress);
}

int32_t AudioPolicyServer::GetSystemActiveVolumeType(int32_t clientUid, int32_t &streamType)
{
    streamType = static_cast<int32_t>(GetSystemActiveVolumeTypeInternal(clientUid));
    return SUCCESS;
}

AudioStreamType AudioPolicyServer::GetSystemActiveVolumeTypeInternal(const int32_t clientUid)
{
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("No system permission");
        return AudioStreamType::STREAM_MUSIC;
    }
    int32_t zoneID = 0;
    AudioStreamType streamInFocus = VolumeUtils::GetVolumeTypeFromStreamType(
        GetCurrentStreamInFocus());
    if (clientUid != 0) {
        int32_t streamType = STREAM_DEFAULT;
        GetStreamInFocusByUid(clientUid, zoneID, streamType);
        streamInFocus = VolumeUtils::GetVolumeTypeFromStreamType(static_cast<AudioStreamType>(streamType));
    }

    AUDIO_INFO_LOG("Get active volume type success:= %{public}d", streamInFocus);
    return streamInFocus;
}

int32_t AudioPolicyServer::GetSystemAppVolumePercentageForUid(int32_t appUid, int32_t &volumePercentage)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    return audioVolumeManager_.GetSystemAppVolumePercentage(appUid, volumePercentage);
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::GetSelfAppVolumeLevel(int32_t &volumeLevel)
{
    AUDIO_INFO_LOG("enter");
    int32_t appUid = IPCSkeleton::GetCallingAppUid();
    return audioPolicyManager_.GetAppVolumeLevel(appUid, volumeLevel);
}

int32_t AudioPolicyServer::GetSelfAppVolumePercentage(int32_t &volumePercentage)
{
    int32_t appUid = IPCSkeleton::GetCallingUid();
    return audioVolumeManager_.GetSystemAppVolumePercentage(appUid, volumePercentage);
}

int32_t AudioPolicyServer::GetSystemVolumeLevel(int32_t streamType, int32_t uid, int32_t &volumeLevel,
    int32_t zoneId)
{
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    AudioStreamType newStreamType = static_cast<AudioStreamType>(streamType);
    if (zoneId == INVALID_ZONEID) {
        if (uid != 0) {
            zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(uid, OUTPUT_DEVICE);
            volumeLevel = audioVolumeManager_.GetSystemVolumeLevelInterface(newStreamType, zoneId);
            return SUCCESS;
        }
        zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(IPCSkeleton::GetCallingAppUid(), OUTPUT_DEVICE);
    }
    volumeLevel = audioVolumeManager_.GetSystemVolumeLevelInterface(newStreamType, zoneId);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetLowPowerVolume(int32_t streamId, float volume)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_FOUNDATION_SA && callerUid != UID_RESOURCE_SCHEDULE_SERVICE) {
        AUDIO_ERR_LOG("SetLowPowerVolume callerUid Error: not foundation or resource_schedule_service");
        return ERROR;
    }
    return streamCollector_.SetLowPowerVolume(streamId, volume);
}

int32_t AudioPolicyServer::GetLowPowerVolume(int32_t streamId, float &outVolume)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
        "No system permission");
    outVolume = streamCollector_.GetLowPowerVolume(streamId);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetSingleStreamVolume(int32_t streamId, float &outVolume)
{
    bool ret = PermissionUtil::VerifySystemPermission();
    CHECK_AND_RETURN_RET_LOG(ret, ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    outVolume = streamCollector_.GetSingleStreamVolume(streamId);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsVolumeUnadjustable(bool &unadjustable)
{
    unadjustable = audioPolicyManager_.IsVolumeUnadjustable();
    return SUCCESS;
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::AdjustVolumeByStep(int32_t adjustTypeIn)
{
    VolumeAdjustType adjustType = static_cast<VolumeAdjustType>(adjustTypeIn);
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    AUDIO_INFO_LOG("Uid %{public}d send AdjustVolumeByStep volume key: %{public}s.", callerUid,
        (adjustType == VolumeAdjustType::VOLUME_UP) ? "up" : "down");
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("AdjustVolumeByStep: No system permission");
        return ERR_PERMISSION_DENIED;
    }

    int32_t zoneId = AudioZoneService::GetInstance().CheckZoneExist(audioVolumeManager_.GetVolumeAdjustZoneId()) ?
        audioVolumeManager_.GetVolumeAdjustZoneId() : 0;
    AudioStreamType streamInFocus = VolumeUtils::GetVolumeTypeFromStreamType(
        GetCurrentStreamInFocus(zoneId));
    if (streamInFocus == AudioStreamType::STREAM_DEFAULT) {
        streamInFocus = AudioStreamType::STREAM_MUSIC;
    }

    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    int32_t volumeLevelInInt = 0;
    if (adjustType == VolumeAdjustType::VOLUME_UP &&
        audioVolumeManager_.GetStreamMuteInterface(streamInFocus, zoneId)) {
        SetStreamMuteInternal(streamInFocus, false, false, DEVICE_TYPE_NONE, zoneId);
        if (!VolumeUtils::IsPCVolumeEnable()) {
            AUDIO_DEBUG_LOG("phone need return");
            return SUCCESS;
        }
    }
    volumeLevelInInt = audioVolumeManager_.GetSystemVolumeLevelInterface(streamInFocus, zoneId);
    int32_t minRet = -1;
    GetMinVolumeLevel(streamInFocus, minRet);
    int32_t maxRet = -1;
    GetMaxVolumeLevel(streamInFocus, maxRet);
    if (adjustType == VolumeAdjustType::VOLUME_UP) {
        CHECK_AND_RETURN_RET_LOG(volumeLevelInInt < maxRet, ERR_OPERATION_FAILED, "volumeLevelInInt is biggest");
        volumeLevelInInt = volumeLevelInInt + volumeStep_;
    } else {
        if (!audioVolumeManager_.CheckCanMuteVolumeTypeByStep(streamInFocus, volumeLevelInInt)) {
            // This type can not set to mute, but don't return error
            AUDIO_INFO_LOG("SetSystemVolumeLevel this type can not set mute");
            return SUCCESS;
        }
        CHECK_AND_RETURN_RET_LOG(volumeLevelInInt > minRet, ERR_OPERATION_FAILED, "volumeLevelInInt is smallest");
        volumeLevelInInt = volumeLevelInInt - volumeStep_;
    }
    volumeLevelInInt = volumeLevelInInt > maxRet ? maxRet :
        volumeLevelInInt;
    volumeLevelInInt = volumeLevelInInt < minRet ? minRet :
        volumeLevelInInt;
    VolumeUpdateOption info = { false };
    int32_t ret = audioVolumeManager_.SetSystemVolumeLevelWithOption(streamInFocus, volumeLevelInInt, zoneId, info);
    return ret;
}

int32_t AudioPolicyServer::AdjustSystemVolumeByStep(int32_t volumeTypeIn, int32_t adjustTypeIn)
{
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(volumeTypeIn);
    VolumeAdjustType adjustType = static_cast<VolumeAdjustType>(adjustTypeIn);
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    AUDIO_INFO_LOG("Uid %{public}d send AdjustSystemVolumeByStep VolumeType: %{public}d volume key: %{public}s.",
        callerUid, volumeType, (adjustType == VolumeAdjustType::VOLUME_UP) ? "up" : "down");
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("AdjustSystemVolumeByStep: No system permission");
        return ERR_PERMISSION_DENIED;
    }

    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    if (adjustType == VolumeAdjustType::VOLUME_UP && audioVolumeManager_.GetStreamMuteInterface(volumeType)) {
        SetStreamMuteInternal(volumeType, false, false);
        if (!VolumeUtils::IsPCVolumeEnable()) {
            AUDIO_DEBUG_LOG("phone need return");
            return SUCCESS;
        }
    }
    int32_t volumeLevelInInt = audioVolumeManager_.GetSystemVolumeLevelInterface(volumeType);
    int32_t minRet = -1;
    GetMinVolumeLevel(volumeType, minRet);
    int32_t maxRet = -1;
    GetMaxVolumeLevel(volumeType, maxRet);
    if (adjustType == VolumeAdjustType::VOLUME_UP) {
        CHECK_AND_RETURN_RET_LOG(volumeLevelInInt < maxRet, ERR_OPERATION_FAILED, "volumeLevelInInt is biggest");
        volumeLevelInInt = volumeLevelInInt + volumeStep_;
    } else {
        if (!audioVolumeManager_.CheckCanMuteVolumeTypeByStep(volumeType, volumeLevelInInt)) {
            // This type can not set to mute, but don't return error
            AUDIO_INFO_LOG("SetSystemVolumeLevel this type can not set mute");
            return SUCCESS;
        }
        CHECK_AND_RETURN_RET_LOG(volumeLevelInInt > minRet, ERR_OPERATION_FAILED, "volumeLevelInInt is smallest");
        volumeLevelInInt = volumeLevelInInt - volumeStep_;
    }
    volumeLevelInInt = volumeLevelInInt > maxRet ? maxRet :
        volumeLevelInInt;
    volumeLevelInInt = volumeLevelInInt < minRet ? minRet :
        volumeLevelInInt;
    VolumeUpdateOption info = { false };
    return audioVolumeManager_.SetSystemVolumeLevelWithOption(volumeType, volumeLevelInInt, DEFAULT_ZONE_ID, info);
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::GetSystemVolumeInDb(int32_t volumeTypeIn,
    int32_t volumeLevel, int32_t deviceTypeIn, float &volume)
{
    AudioVolumeType volumeType = static_cast<AudioVolumeType>(volumeTypeIn);
    DeviceType deviceType = static_cast<DeviceType>(deviceTypeIn);
    if (!AudioVolumeUtils::GetInstance().IsVolumeTypeValid(volumeType)) {
        volume = static_cast<float>(ERR_INVALID_PARAM);
        return ERR_INVALID_PARAM;
    }
    if (!audioVolumeManager_.IsVolumeLevelValid(volumeType, volumeLevel)) {
        volume = static_cast<float>(ERR_INVALID_PARAM);
        return ERR_INVALID_PARAM;
    }

    volume = audioPolicyManager_.GetSystemVolumeInDb(volumeType, volumeLevel, deviceType);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetVolumeControlPriority(const std::vector<int32_t> &prioritiesIn, int32_t &result)
{
    int32_t size = static_cast<int32_t>(prioritiesIn.size());
    AUDIO_INFO_LOG("priorities.size() [%{public}d]", size);

    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("No system permission!");
        result = ERR_PERMISSION_DENIED;
        return SUCCESS;
    }
    std::unordered_map<AudioVolumeType, int32_t> volumeTypePriorities;
    int32_t prioritiy = 0;
    for (auto volumeTypeIn : prioritiesIn) {
        AudioVolumeType volumeType = static_cast<AudioVolumeType>(volumeTypeIn);
        if (!AudioVolumeUtils::GetInstance().IsVolumeTypeValid(volumeType)) {
            result = ERR_INVALID_PARAM;
            return SUCCESS;
        }
        if (volumeTypePriorities.count(volumeType) > 0) {
            AUDIO_ERR_LOG("The volume type [%{public}d] already exists!", volumeType);
            result = ERR_INVALID_PARAM;
            return SUCCESS;
        }
        volumeTypePriorities[volumeType] = prioritiy;
        prioritiy++;
    }
    if (interruptService_ == nullptr) {
        AUDIO_ERR_LOG("interruptService_ is nullptr!");
        result = ERR_OPERATION_FAILED;
        return SUCCESS;
    }
    result = interruptService_->SetVolumeControlPriority(volumeTypePriorities);
    return SUCCESS;
}

// deprecated since api 9.
int32_t AudioPolicyServer::SetStreamMuteLegacy(int32_t streamTypeIn, bool mute, int32_t deviceTypeIn)
{
    AudioStreamType streamType = static_cast<AudioStreamType>(streamTypeIn);
    AudioVolumeType volumeType = VolumeUtils::GetVolumeTypeFromStreamType(streamType);
    if (!AudioVolumeUtils::GetInstance().IsPublicVolumeType(volumeType)) {
        CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
            ERR_SYSTEM_PERMISSION_DENIED, "No system permission for volumeType[%{public}d]", volumeType);
    }
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    DeviceType deviceType = static_cast<DeviceType>(deviceTypeIn);
    int32_t zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(IPCSkeleton::GetCallingAppUid(), OUTPUT_DEVICE);
    return SetStreamMuteInternal(streamType, mute, false, deviceType, zoneId);
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::SetStreamMute(int32_t streamTypeIn, bool mute, int32_t deviceTypeIn, int32_t volumeFlag)
{
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("No system permission");
        return ERR_PERMISSION_DENIED;
    }

    AudioStreamType streamType = static_cast<AudioStreamType>(streamTypeIn);
    DeviceType deviceType = static_cast<DeviceType>(deviceTypeIn);
    bool isUpdateUi = volumeFlag == VolumeFlag::FLAG_SHOW_SYSTEM_UI;
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    int32_t zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(IPCSkeleton::GetCallingAppUid(), OUTPUT_DEVICE);
    return SetStreamMuteInternal(streamType, mute, isUpdateUi, deviceType, zoneId);
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::SetStreamMuteInternal(AudioStreamType streamType, bool mute, bool isUpdateUi,
    const DeviceType &deviceType, int32_t zoneId)
{
    AUDIO_INFO_LOG("SetStreamMuteInternal streamType: %{public}d, mute: %{public}d, updateUi: %{public}d",
        streamType, mute, isUpdateUi);
    if (VolumeUtils::IsNotificationFollowRingtone() &&
        VolumeUtils::GetVolumeTypeFromStreamType(streamType) == STREAM_NOTIFICATION) {
        AUDIO_INFO_LOG("notificationFollowRingtone_ is true. Use ringtone instead of notification");
        streamType = STREAM_RING;
    }

    if (VolumeUtils::GetVolumeTypeFromStreamType(streamType) == STREAM_NOTIFICATION &&
        audioPolicyManager_.GetRingerMode() != RINGER_MODE_NORMAL && !mute) {
        AUDIO_INFO_LOG("Cannot unmute the notification volume because of the SILENT or VIBRATE mode");
        return ERR_OPERATION_FAILED;
    }

    if (streamType == STREAM_ALL) {
        for (auto audioStreamType : GET_STREAM_ALL_VOLUME_TYPES) {
            AUDIO_INFO_LOG("SetMute of STREAM_ALL for StreamType = %{public}d ", audioStreamType);
            int32_t setResult = SetSingleStreamMute(audioStreamType, mute, isUpdateUi, deviceType, zoneId);
            if (setResult != SUCCESS) {
                return setResult;
            }
        }
        return SUCCESS;
    }

    if (VolumeUtils::IsNotificationFollowRingtone() &&
        VolumeUtils::GetVolumeTypeFromStreamType(streamType) == STREAM_RING) {
        // The notificationFollowRingtone is true. Keep the mute of notification and ringtone the same.
        int32_t setResult1 = SetSingleStreamMute(STREAM_RING, mute, isUpdateUi, deviceType, zoneId);
        CHECK_AND_RETURN_RET_LOG(setResult1 == SUCCESS, setResult1, "Failed for ringtone: %{public}d", setResult1);
        int32_t setResult2 = SetSingleStreamMute(STREAM_NOTIFICATION, mute, isUpdateUi, deviceType, zoneId);
        AUDIO_INFO_LOG("SetStreamMute: mute=%{public}d, notification result =%{public}d", mute, setResult2);
        return SUCCESS;
    }

    return SetSingleStreamMute(streamType, mute, isUpdateUi, deviceType, zoneId);
}

int32_t AudioPolicyServer::SetSingleStreamMute(AudioStreamType streamType, bool mute, bool isUpdateUi,
    const DeviceType &deviceType, int32_t zoneId)
{
    bool updateRingerMode = false;
    int32_t previousVolume = audioVolumeManager_.GetSystemVolumeLevelInterface(streamType, zoneId);
    AudioStreamType volumeType = VolumeUtils::GetVolumeTypeFromStreamType(streamType);

    if ((streamType == AudioStreamType::STREAM_RING || streamType == AudioStreamType::STREAM_VOICE_RING) &&
        volumeType == AudioStreamType::STREAM_RING) {
        // Check whether the currentRingerMode is suitable for the ringtone mute state.
        AudioRingerMode currentRingerMode = audioPolicyManager_.GetRingerMode();
        if ((currentRingerMode == RINGER_MODE_NORMAL && mute) || (currentRingerMode != RINGER_MODE_NORMAL && !mute)) {
            // When isUpdateUi is false, the func is called by others. Need to verify permission.
            if (!isUpdateUi && !VerifyPermission(ACCESS_NOTIFICATION_POLICY_PERMISSION)) {
                AUDIO_ERR_LOG("ACCESS_NOTIFICATION_POLICY_PERMISSION permission denied for ringtone mute state!");
                return ERR_PERMISSION_DENIED;
            }
            updateRingerMode = true;
        }
    }

    if (volumeType == AudioStreamType::STREAM_SYSTEM &&
        !mute &&
        (audioVolumeManager_.GetSystemVolumeLevelNoMuteStateInterface(STREAM_MUSIC) == 0 ||
        audioVolumeManager_.GetStreamMuteInterface(STREAM_MUSIC, zoneId))) {
        // when music type volume is not mute,system type volume can be muted separately.
        // but when trying to mute system type volume while the volume for music type is mute
        // or volume level is 0,system type volume can not be muted.
        AUDIO_WARNING_LOG("music volume is 0 or mute and no need unmute system stream!");
    } else {
        int32_t result = audioVolumeManager_.SetStreamMute(streamType, mute, STREAM_USAGE_UNKNOWN, deviceType, zoneId);
        CHECK_AND_RETURN_RET_LOG(result == SUCCESS, result, "Fail to set stream mute!");
    }

    if (!mute &&
        audioVolumeManager_.GetSystemVolumeLevelInterface(streamType, zoneId) == 0 &&
        !VolumeUtils::IsPCVolumeEnable()) {
        // If mute state is set to false but volume is 0, set volume to 1
        std::shared_ptr<AudioDeviceDescriptor> deviceDesc = nullptr;
        audioVolumeManager_.SetSystemVolumeLevel(streamType, 1, deviceDesc, zoneId);
    }
    audioVolumeManager_.ProcUpdateRingerModeForMute(updateRingerMode, mute);
    audioVolumeManager_.SendMuteKeyEventCbWithUpdateUiOrNot(streamType, isUpdateUi, zoneId, previousVolume);
    audioVolumeManager_.UpdateSystemMuteStateAccordingMusicState(streamType, mute, isUpdateUi); // for PC
    return SUCCESS;
}

int32_t AudioPolicyServer::SetSelfAppVolumeLevel(int32_t volumeLevel, int32_t volumeFlag)
{
    AUDIO_INFO_LOG("SetSelfAppVolumeLevel volumeLevel: %{public}d, volumeFlag: %{public}d",
        volumeLevel, volumeFlag);
    if (!audioVolumeManager_.IsVolumeLevelValid(STREAM_APP, volumeLevel)) {
        return ERR_INVALID_PARAM;
    }
    int32_t appUid = IPCSkeleton::GetCallingAppUid();
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    bool isUpdateUi = (volumeFlag == VolumeFlag::FLAG_SHOW_SYSTEM_UI);
    return audioVolumeManager_.SetSelfAppVolumeLevelWithCallback(appUid, volumeLevel, isUpdateUi);
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::IsAppVolumeMute(int32_t appUid, bool owned, bool &isMute)
{
    AUDIO_INFO_LOG("IsAppVolumeMute appUid: %{public}d, owned: %{public}d", appUid, owned);
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("only for system app");
        return ERR_PERMISSION_DENIED;
    }
    std::string bundleName = AudioBundleManager::GetBundleNameFromUid(IPCSkeleton::GetCallingAppUid());
    if (bundleName == SCENE_BOARD_PACKAGE_NAME) {
        return audioVolumeManager_.IsSystemAppVolumeMuted(appUid, isMute);
    }
    return audioVolumeManager_.IsAppVolumeMute(appUid, owned, isMute);
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::SetSystemVolumeLevelWithDeviceInternal(AudioStreamType streamType, int32_t volumeLevel,
    bool isUpdateUi, DeviceType deviceType, std::string macAddress)
{
    AUDIO_INFO_LOG("%{public}s streamType: %{public}d, volumeLevel: %{public}d, "
        "updateUi: %{public}d, deviceType: %{public}d", __func__, streamType, volumeLevel, isUpdateUi, deviceType);
    bool adjustable = false;
    IsVolumeUnadjustable(adjustable);
    if (adjustable) {
        AUDIO_ERR_LOG("Unadjustable device, not allow set volume");
        return ERR_OPERATION_FAILED;
    }
    return audioVolumeManager_.SetSingleStreamVolumeWithDevice(streamType, volumeLevel, isUpdateUi, deviceType,
        macAddress);
}

int32_t AudioPolicyServer::GetStreamMute(int32_t streamTypeIn, bool &mute)
{
    AudioStreamType streamType = static_cast<AudioStreamType>(streamTypeIn);
    if (streamType == AudioStreamType::STREAM_RING || streamType == AudioStreamType::STREAM_VOICE_RING) {
        bool ret = VerifyPermission(ACCESS_NOTIFICATION_POLICY_PERMISSION);
        CHECK_AND_RETURN_RET_LOG(ret, false,
            "GetStreamMute permission denied for stream type : %{public}d", streamType);
    }
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    int32_t zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(IPCSkeleton::GetCallingAppUid(), OUTPUT_DEVICE);
    mute = audioVolumeManager_.GetStreamMuteInterface(streamType, zoneId);
    return SUCCESS;
}

bool AudioPolicyServer::IsArmUsbDevice(const AudioDeviceDescriptor &desc)
{
    if (desc.deviceType_ == DEVICE_TYPE_USB_ARM_HEADSET) {
        return true;
    }
    if (desc.deviceType_ != DEVICE_TYPE_USB_HEADSET) {
        return false;
    }
    return eventEntry_->IsArmUsbDevice(desc);
}

void AudioPolicyServer::MapExternalToInternalDeviceType(AudioDeviceDescriptor &desc)
{
    if (desc.deviceType_ == DEVICE_TYPE_USB_HEADSET || desc.deviceType_ == DEVICE_TYPE_USB_DEVICE) {
        auto item = audioDeviceManager_.FindConnectedDeviceById(desc.deviceId_);
        if (item && IsUsb(item->deviceType_)) {
            desc.deviceType_ = item->deviceType_;
        }
    } else if (desc.deviceType_ == DEVICE_TYPE_NEARLINK && desc.deviceRole_ == INPUT_DEVICE) {
        desc.deviceType_ = DEVICE_TYPE_NEARLINK_IN;
    }
    if (desc.deviceType_ == DEVICE_TYPE_WIRED_HEADSET && desc.deviceRole_ == INPUT_DEVICE) {
        auto item = audioDeviceManager_.FindConnectedDeviceById(desc.deviceId_);
        if (item) {
            desc.deviceType_ = item->deviceType_;
        }
    }
    if (desc.deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO && desc.highQualityRecordingSupported_) {
        auto a2dpin = std::make_shared<AudioDeviceDescriptor>(desc);
        a2dpin->deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP_IN;
        auto descPtr = AudioDeviceManager::GetAudioDeviceManager().GetExistedDevice(a2dpin);
        desc = descPtr && descPtr->deviceType_ != DEVICE_TYPE_NONE ? (*descPtr) : desc;
    }
    if (desc.deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO && desc.isUnidirectional_) {
        auto spp = std::make_shared<AudioDeviceDescriptor>(desc);
        spp->deviceType_ = DEVICE_TYPE_BT_SPP;
        auto descPtr = AudioDeviceManager::GetAudioDeviceManager().GetExistedDevice(spp);
        desc = descPtr && descPtr->deviceType_ != DEVICE_TYPE_NONE ? (*descPtr) : desc;
    }
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::SelectOutputDevice(const sptr<AudioRendererFilter> &audioRendererFilter,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptors,
    const int32_t audioDeviceSelectMode)
{
    CHECK_AND_RETURN_RET_LOG(audioRendererFilter != nullptr, ERROR, "SelectOutputDevice: ptr exception");
    if (audioRendererFilter->isSplitCastMode) {
        CHECK_AND_RETURN_RET(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED);
        CHECK_AND_RETURN_RET(PermissionUtil::VerifyBluetoothPermission(), ERR_PERMISSION_DENIED);
        CHECK_AND_RETURN_RET(audioRendererFilter->uid > 0, ERR_INVALID_PARAM);
    }
    if (!(IsEnhancedRoutingAvailableForSelectMode(audioDeviceSelectMode) &&
        audioRendererFilter->uid == IPCSkeleton::GetCallingAppUid())) {
        CHECK_AND_CALL_FUNC_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            ERR_PLAY_DEVICE_SWITCH_PERMISSION_DENIED, "SelectOutputDevice: No system permission", false),
            "SelectOutputDevice: No system permission");
    }

    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(!audioDeviceDescriptors.empty() && audioDeviceDescriptors[0] != nullptr, ERROR,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            ERR_PLAY_DEVICE_SWITCH_NULL_POINTER, "SelectOutputDevice: null filter or selectedDesc", false),
        "SelectOutputDevice null filter or selectedDesc");

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> targetOutputDevice;
    for (auto desc : audioDeviceDescriptors) {
        std::shared_ptr<AudioDeviceDescriptor> newDeviceDescriptor =
            std::const_pointer_cast<AudioDeviceDescriptor>(desc);
        CHECK_AND_RETURN_RET_LOG(newDeviceDescriptor != nullptr, ERR_MEMORY_ALLOC_FAILED, "memory alloc failed");
        MapExternalToInternalDeviceType(*newDeviceDescriptor);
        targetOutputDevice.push_back(newDeviceDescriptor);
    }

    int32_t ret = AudioRemoteCallZoneService::GetInstance().HandleDeviceSelection(
        audioRendererFilter, targetOutputDevice[0]);
    if (ret == SUCCESS_BUT_NOT_CONTINUE) {
        AUDIO_INFO_LOG("remote call zone bind success, directly return");
        return SUCCESS;
    }
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    return eventEntry_->SelectOutputDevice(audioRendererFilter, targetOutputDevice, audioDeviceSelectMode);
}

int32_t AudioPolicyServer::RestoreOutputDevice(const sptr<AudioRendererFilter> &audioRendererFilter)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
        "No system permission");
    CHECK_AND_RETURN_RET(audioRendererFilter != nullptr, ERR_INVALID_PARAM);
    if (audioRendererFilter->isSplitCastMode) {
        // Quitting an app split only affects the local split state, but keep the same permission
        // boundary as starting a split so a non-BT caller cannot drive it.
        CHECK_AND_RETURN_RET(audioRendererFilter->uid > 0, ERR_INVALID_PARAM);
        CHECK_AND_RETURN_RET(PermissionUtil::VerifyBluetoothPermission(), ERR_PERMISSION_DENIED);
    }
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> restoreDescs;
    restoreDescs.push_back(std::make_shared<AudioDeviceDescriptor>(DeviceType::DEVICE_TYPE_NONE,
        DeviceRole::OUTPUT_DEVICE));

    return eventEntry_->SelectOutputDevice(audioRendererFilter, restoreDescs, 0);
}

int32_t AudioPolicyServer::SetMediaOutputDevice(int32_t deviceTypeIn)
{
    CHECK_AND_RETURN_RET_LOG(eventEntry_ != nullptr, ERROR, "eventEntry_ is nullptr");
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    return eventEntry_->SetMediaOutputDeviceByUid(static_cast<DeviceType>(deviceTypeIn), callerUid);
}

bool AudioPolicyServer::GetMediaDeviceState()
{
    auto mediaDeviceDesc = GetMediaOutputDeviceWithoutFollowCall();
    bool isMediaPrivacyDevice = audioDeviceManager_.IsCurrentMediaDevicePrivacy(mediaDeviceDesc);
    int32_t mediaDeviceType = mediaDeviceDesc == nullptr ? DEVICE_TYPE_NONE : mediaDeviceDesc->deviceType_;
    AUDIO_INFO_LOG("media device type %{public}d, privacy %{public}d",
        mediaDeviceType, static_cast<int32_t>(isMediaPrivacyDevice));
    return isMediaPrivacyDevice;
}

std::shared_ptr<AudioDeviceDescriptor> AudioPolicyServer::GetMediaOutputDeviceWithoutFollowCall()
{
    FetchDeviceInfo info = { STREAM_USAGE_MEDIA, "GetMediaOutputDeviceWithoutFollowCall", ROUTER_TYPE_NONE };
    info.isRunning = true;
    // FetchMediaOutputDevices directly enters the media render routers and does not go through
    // FetchMediaOrToneRenderDevice, so the media-follow-call strategy is skipped here.
    auto descs = audioRouterCenter_.FetchMediaOutputDevices(info);
    CHECK_AND_RETURN_RET_LOG(!descs.empty() && descs.front() != nullptr &&
        descs.front()->deviceType_ != DEVICE_TYPE_NONE, nullptr, "no available media output device");
    return std::make_shared<AudioDeviceDescriptor>(*descs.front());
}

bool AudioPolicyServer::IsEnhancedRoutingAvailableForSelectMode(int32_t audioDeviceSelectMode)
{
    bool isAppMode = audioDeviceSelectMode == SELECT_STRATEGY_STREAM ||
        audioDeviceSelectMode == SELECT_STRATEGY_INDEPENDENT;
    return audioPolicyService_.IsEnhancedRoutingSupported() && isAppMode;
}

int32_t AudioPolicyServer::SelectInputDevice(const sptr<AudioCapturerFilter> &audioCapturerFilter,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptors)
{
    CHECK_AND_RETURN_RET_LOG(audioCapturerFilter != nullptr, ERROR, "SelectInputDevice: ptr exception");
    if (!(IsEnhancedRoutingAvailableForSelectMode(audioCapturerFilter->audioDeviceSelectMode) &&
        audioCapturerFilter->uid == IPCSkeleton::GetCallingAppUid())) {
        CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
            "SelectInputDevice: No system permission");
    }

    CHECK_AND_RETURN_RET_LOG(!audioDeviceDescriptors.empty() &&
        audioDeviceDescriptors[0] != nullptr, ERROR, "SelectInputDevice: ptr exception");

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> targetInputDevice;
    for (auto desc : audioDeviceDescriptors) {
        std::shared_ptr<AudioDeviceDescriptor> newDeviceDescriptor =
            std::const_pointer_cast<AudioDeviceDescriptor>(desc);
        CHECK_AND_RETURN_RET_LOG(newDeviceDescriptor != nullptr, ERR_MEMORY_ALLOC_FAILED, "memory alloc failed");
        MapExternalToInternalDeviceType(*newDeviceDescriptor);
        targetInputDevice.push_back(newDeviceDescriptor);
    }

    int32_t ret = eventEntry_->SelectInputDevice(audioCapturerFilter, targetInputDevice);
    return ret;
}

void AudioPolicyServer::FillDeviceTokenId(std::shared_ptr<AudioDeviceDescriptor> device)
{
    CHECK_AND_RETURN_LOG(device != nullptr, "device is nullptr");
    auto innerDevice = audioConnectedDevice_.GetConnectedDeviceByType(device->networkId_, device->deviceType_);
    CHECK_AND_RETURN_LOG(innerDevice != nullptr, "innerDevice is nullptr");
    device->deviceTokenId_ = innerDevice->deviceTokenId_;
}

int32_t AudioPolicyServer::SelectInputDevice(const std::shared_ptr<AudioDeviceDescriptor> &audioDeviceDescriptor)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    auto callerTokenId = IPCSkeleton::GetCallingTokenID();
    FillDeviceTokenId(audioDeviceDescriptor);
    auto deviceTokenId = audioDeviceDescriptor ? audioDeviceDescriptor->deviceTokenId_ : 0;
    CHECK_AND_RETURN_RET_LOG(deviceTokenId == 0 || deviceTokenId == callerTokenId, ERR_PERMISSION_DENIED,
        "invalid tokenId");
    return eventEntry_->SelectInputDeviceByUid(audioDeviceDescriptor, callerUid);
}

int32_t AudioPolicyServer::ExcludeOutputDevices(int32_t audioDevUsageIn,
    const vector<shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptors)
{
    auto newAudioDeviceDescriptors = audioDeviceDescriptors;
    AudioDeviceUsage audioDevUsage = static_cast<AudioDeviceUsage>(audioDevUsageIn);
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED,
        "No system permission");
    CHECK_AND_RETURN_RET_LOG(!newAudioDeviceDescriptors.empty() && newAudioDeviceDescriptors[0] != nullptr,
        ERROR, "audioDeviceDescriptors is empty or audioDeviceDescriptors[0] is nullptr");
    CHECK_AND_RETURN_RET_LOG(eventEntry_ != nullptr, ERR_MEMORY_ALLOC_FAILED, "eventEntry_ is nullptr");
    return eventEntry_->ExcludeOutputDevices(audioDevUsage, newAudioDeviceDescriptors);
}

int32_t AudioPolicyServer::UnexcludeOutputDevices(int32_t audioDevUsageIn,
    const vector<shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptors)
{
    auto newAudioDeviceDescriptors = audioDeviceDescriptors;
    AudioDeviceUsage audioDevUsage = static_cast<AudioDeviceUsage>(audioDevUsageIn);
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED,
        "No system permission");
    CHECK_AND_RETURN_RET_LOG(!newAudioDeviceDescriptors.empty() && newAudioDeviceDescriptors[0] != nullptr,
        ERROR, "audioDeviceDescriptors is empty or audioDeviceDescriptors[0] is nullptr");
    CHECK_AND_RETURN_RET_LOG(eventEntry_ != nullptr, ERR_MEMORY_ALLOC_FAILED, "eventEntry_ is nullptr");
    return eventEntry_->UnexcludeOutputDevices(audioDevUsage, newAudioDeviceDescriptors);
}

int32_t AudioPolicyServer::CheckAndGetApiVersion(std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs,
    bool hasSystemPermission)
{
    if (hasSystemPermission && !HasUsbDevice(deviceDescs)) {
        return 0;
    }
    return GetApiTargetVersion();
}

int32_t AudioPolicyServer::GetExcludedDevices(int32_t audioDevUsageIn,
    vector<shared_ptr<AudioDeviceDescriptor>> &device)
{
    AudioDeviceUsage audioDevUsage = static_cast<AudioDeviceUsage>(audioDevUsageIn);
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    CHECK_AND_RETURN_RET_LOG(hasSystemPermission, ERR_PERMISSION_DENIED,
        "No system permission");

    device = eventEntry_->GetExcludedDevices(audioDevUsage);

    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    int32_t apiVersion = CheckAndGetApiVersion(device, hasSystemPermission);
    AudioDeviceDescriptor::ClientInfo clientInfo { hasBTPermission, hasSystemPermission, apiVersion };
    for (auto &desc : device) {
        CHECK_AND_RETURN_RET_LOG(desc, ERR_MEMORY_ALLOC_FAILED, "nullptr");
        clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(AudioBundleManager::GetBundleName(),
            desc->deviceType_, true);
        desc->SetClientInfo(clientInfo);
    }
    return SUCCESS;
}

static void SanitizeDescForNonSystemApp(std::shared_ptr<AudioDeviceDescriptor> &desc)
{
    CHECK_AND_RETURN(desc != nullptr);
    desc->networkId_ = "";
    desc->interruptGroupId_ = GROUP_ID_NONE;
    desc->volumeGroupId_ = GROUP_ID_NONE;
    if (desc->deviceType_ == DEVICE_TYPE_BT_SPP || desc->deviceType_ == DEVICE_TYPE_NEARLINK_PORT) {
        desc->deviceType_ = DEVICE_TYPE_BLUETOOTH_SCO;
    }
}

int32_t AudioPolicyServer::GetDevices(int32_t deviceFlagIn,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    DeviceFlag deviceFlag = static_cast<DeviceFlag>(deviceFlagIn);
    switch (deviceFlag) {
        case NONE_DEVICES_FLAG:
        case DISTRIBUTED_OUTPUT_DEVICES_FLAG:
        case DISTRIBUTED_INPUT_DEVICES_FLAG:
        case ALL_DISTRIBUTED_DEVICES_FLAG:
        case ALL_L_D_DEVICES_FLAG:
            if (!hasSystemPermission) {
                AUDIO_ERR_LOG("GetDevices: No system permission");
                deviceDescs.clear();
                return ERR_PERMISSION_DENIED;
            }
            break;
        default:
            break;
    }

    deviceDescs = eventEntry_->GetDevices(deviceFlag);
#ifdef MULTI_BUS_ENABLE
    if (!hasSystemPermission) {
        AudioPolicyUtils::GetInstance().FilterSystemDevices(deviceDescs);
    }
#endif
    AudioPolicyUtils::GetInstance().FilterDevicesByTokenId(deviceDescs);
    audioPolicyService_.SyncInputDeviceScoId(deviceDescs);
    AudioDeviceDescriptor::MapInputDeviceType(deviceDescs);

    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    int32_t apiVersion = CheckAndGetApiVersion(deviceDescs, hasSystemPermission);
    AudioDeviceDescriptor::ClientInfo clientInfo { hasBTPermission, hasSystemPermission, apiVersion };
    for (auto &desc : deviceDescs) {
        CHECK_AND_RETURN_RET_LOG(desc, ERR_MEMORY_ALLOC_FAILED, "nullptr");
        clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(AudioBundleManager::GetBundleName(),
            desc->deviceType_, hasSystemPermission);
        desc->SetClientInfo(clientInfo);
        if (desc->IsAudioDeviceDescriptor()) {
            desc->deviceType_ = desc->MapInternalToExternalDeviceType(apiVersion);
        }
        if (!hasSystemPermission) {
            SanitizeDescForNonSystemApp(desc);
        }
    }

    if (!hasBTPermission) {
        audioPolicyService_.UpdateDescWhenNoBTPermission(deviceDescs);
    }

    return SUCCESS;
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::GetDevicesInner(int32_t deviceFlagIn,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_AUDIO) {
        return ERR_INVALID_OPERATION;
    }
    DeviceFlag deviceFlag = static_cast<DeviceFlag>(deviceFlagIn);
    deviceDescs = audioConnectedDevice_.GetDevicesInner(deviceFlag);

    return SUCCESS;
}

int32_t AudioPolicyServer::IsEnhancedRoutingSupported(bool &ret)
{
    ret = audioPolicyService_.IsEnhancedRoutingSupported();
    return SUCCESS;
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::GetOutputDevice(const sptr<AudioRendererFilter> &audioRendererFilter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        AUDIO_ERR_LOG("only for system app");
        return ERR_INVALID_OPERATION;
    }
    deviceDescs = audioPolicyService_.GetOutputDevice(audioRendererFilter);
    auto coreService = AudioCoreService::GetCoreService();
    CHECK_AND_RETURN_RET_LOG(coreService != nullptr, ERR_NULL_POINTER, "AudioCoreService is null");
    coreService->UpdateSinkLatencyForOutputDevices(audioRendererFilter->rendererInfo,
        static_cast<uint32_t>(audioRendererFilter->streamId), deviceDescs);
    AudioPolicyUtils::GetInstance().FilterDevicesByTokenId(deviceDescs);

    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    int32_t apiVersion = CheckAndGetApiVersion(deviceDescs, hasSystemPermission);
    AudioDeviceDescriptor::ClientInfo clientInfo { hasBTPermission, hasSystemPermission, apiVersion };
    for (auto &desc : deviceDescs) {
        CHECK_AND_RETURN_RET_LOG(desc, ERR_MEMORY_ALLOC_FAILED, "nullptr");
        clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(AudioBundleManager::GetBundleName(),
            desc->deviceType_, true);
        desc->SetClientInfo(clientInfo);
        if (desc->IsAudioDeviceDescriptor()) {
            desc->deviceType_ = desc->MapInternalToExternalDeviceType(apiVersion);
        }
    }

    return SUCCESS;
}

int32_t AudioPolicyServer::GetInputDevice(const sptr<AudioCapturerFilter> &audioCapturerFilter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        AUDIO_ERR_LOG("only for system app");
        return ERR_INVALID_OPERATION;
    }
    deviceDescs = audioPolicyService_.GetInputDevice(audioCapturerFilter);
    AudioPolicyUtils::GetInstance().FilterDevicesByTokenId(deviceDescs);

    audioPolicyService_.SyncInputDeviceScoId(deviceDescs);
    AudioDeviceDescriptor::MapInputDeviceType(deviceDescs);

    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    int32_t apiVersion = CheckAndGetApiVersion(deviceDescs, hasSystemPermission);
    AudioDeviceDescriptor::ClientInfo clientInfo { hasBTPermission, hasSystemPermission, apiVersion };
    for (auto &desc : deviceDescs) {
        CHECK_AND_RETURN_RET_LOG(desc, ERR_MEMORY_ALLOC_FAILED, "nullptr");
        clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(AudioBundleManager::GetBundleName(),
            desc->deviceType_, true);
        desc->SetClientInfo(clientInfo);
        if (desc->IsAudioDeviceDescriptor()) {
            desc->deviceType_ = desc->MapInternalToExternalDeviceType(apiVersion);
        }
    }

    return SUCCESS;
}

int32_t AudioPolicyServer::VerifyVoiceCallPermission(
    uint64_t fullTokenId, Security::AccessToken::AccessTokenID tokenId)
{
    bool hasSystemPermission = TokenIdKit::IsSystemAppByFullTokenID(fullTokenId);
    CHECK_AND_RETURN_RET_LOG(hasSystemPermission, ERR_PERMISSION_DENIED, "No system permission");

    bool hasRecordVoiceCallPermission = VerifyPermission(RECORD_VOICE_CALL_PERMISSION, tokenId, true);
    CHECK_AND_RETURN_RET_LOG(hasRecordVoiceCallPermission, ERR_PERMISSION_DENIED, "No permission");
    return SUCCESS;
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::GetPreferredOutputDeviceDescriptors(const AudioRendererInfo &rendererInfo,
    bool forceNoBTPermission, std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs)
{
    AudioRendererInfo newRendererInfo = rendererInfo;
    deviceDescs = eventEntry_->GetPreferredOutputDeviceDescriptors(newRendererInfo, IPCSkeleton::GetCallingAppUid(),
        LOCAL_NETWORK_ID);
    auto coreService = AudioCoreService::GetCoreService();
    CHECK_AND_RETURN_RET_LOG(coreService != nullptr, ERR_NULL_POINTER, "AudioCoreService is null");
    coreService->UpdateSinkLatencyForOutputDevices(newRendererInfo, INVALID_STREAM_ID, deviceDescs);
    AudioPolicyUtils::GetInstance().FilterDevicesByTokenId(deviceDescs);

    bool hasBTPermission = false;
    if (!forceNoBTPermission) {
        hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    }

    if (!hasBTPermission) {
        audioPolicyService_.UpdateDescWhenNoBTPermission(deviceDescs);
    }

    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    int32_t apiVersion = CheckAndGetApiVersion(deviceDescs, hasSystemPermission);
    AudioDeviceDescriptor::ClientInfo clientInfo { hasBTPermission, hasSystemPermission, apiVersion };
    for (auto &desc : deviceDescs) {
        CHECK_AND_RETURN_RET_LOG(desc, ERR_MEMORY_ALLOC_FAILED, "nullptr");
        clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(AudioBundleManager::GetBundleName(),
            desc->deviceType_, hasSystemPermission);
        desc->SetClientInfo(clientInfo);
        desc->descriptorType_ = AudioDeviceDescriptor::AUDIO_DEVICE_DESCRIPTOR;
        if (desc->IsAudioDeviceDescriptor()) {
            desc->deviceType_ = desc->MapInternalToExternalDeviceType(apiVersion);
        }
        if (!hasSystemPermission && desc->deviceType_ == DEVICE_TYPE_BT_SPP) {
            desc->deviceType_ = DEVICE_TYPE_SYSTEM_PRIVATE;
        }
    }

    return SUCCESS;
}

int32_t AudioPolicyServer::SanitizeAndSetClientInfo(std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs,
    bool isInterCall)
{
    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    if (!hasBTPermission) {
        audioPolicyService_.UpdateDescWhenNoBTPermission(deviceDescs);
    }

    CHECK_AND_RETURN_RET(!isInterCall, SUCCESS);
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    int32_t apiVersion = CheckAndGetApiVersion(deviceDescs, hasSystemPermission);
    AudioDeviceDescriptor::ClientInfo clientInfo { hasBTPermission, hasSystemPermission, apiVersion };
    for (auto &desc : deviceDescs) {
        CHECK_AND_RETURN_RET_LOG(desc, ERR_MEMORY_ALLOC_FAILED, "nullptr");
        clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(AudioBundleManager::GetBundleName(),
            desc->deviceType_, hasSystemPermission);
        desc->SetClientInfo(clientInfo);
        desc->descriptorType_ = AudioDeviceDescriptor::AUDIO_DEVICE_DESCRIPTOR;
        if (desc->IsAudioDeviceDescriptor()) {
            desc->deviceType_ = desc->MapInternalToExternalDeviceType(apiVersion);
        }
        if (!hasSystemPermission && desc->deviceType_ == DEVICE_TYPE_BT_SPP) {
            desc->deviceType_ = DEVICE_TYPE_SYSTEM_PRIVATE;
        }
    }

    return SUCCESS;
}

int32_t AudioPolicyServer::GetPreferredInputDeviceDescriptors(const AudioCapturerInfo &captureInfoIn,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs)
{
    AudioCapturerInfo captureInfo = captureInfoIn;
    deviceDescs = eventEntry_->GetPreferredInputDeviceDescriptors(captureInfo, IPCSkeleton::GetCallingAppUid());
    AudioPolicyUtils::GetInstance().FilterDevicesByTokenId(deviceDescs);

    audioPolicyService_.SyncInputDeviceScoId(deviceDescs);
    AudioDeviceDescriptor::MapInputDeviceType(deviceDescs);

    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    if (!hasBTPermission) {
        audioPolicyService_.UpdateDescWhenNoBTPermission(deviceDescs);
    }
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    int32_t apiVersion = CheckAndGetApiVersion(deviceDescs, hasSystemPermission);
    AudioDeviceDescriptor::ClientInfo clientInfo { hasBTPermission, hasSystemPermission, apiVersion };
    for (auto &desc : deviceDescs) {
        CHECK_AND_RETURN_RET_LOG(desc, ERR_MEMORY_ALLOC_FAILED, "nullptr");
        clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(AudioBundleManager::GetBundleName(),
            desc->deviceType_, hasSystemPermission);
        desc->SetClientInfo(clientInfo);
    }

    return SUCCESS;
}

int32_t AudioPolicyServer::SetDeclaredDeviceTypes(const std::set<int32_t> &deviceTypes)
{
    std::vector<DeviceType> deviceTypeVector;
    for (const auto &deviceType : deviceTypes) {
        CHECK_AND_RETURN_RET_LOG(AudioPolicyUtils::needDeclaredDevices.count(static_cast<DeviceType>(deviceType)),
            ERR_INVALID_PARAM, "devicetype %{public}d is exempt from declaration", deviceType);
        deviceTypeVector.push_back(static_cast<DeviceType>(deviceType));
    }
    return audioPolicyUtils_.SetDeclaredDeviceTypes(AudioBundleManager::GetBundleName(), deviceTypeVector);
}

int32_t AudioPolicyServer::HandleRouteSelectorCallbackEnable(bool enable)
{
    int32_t clientId = IPCSkeleton::GetCallingPid();
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_COCKPIT_SA && callerUid != ROOT_UID) {
        AUDIO_ERR_LOG("HandleRouteSelectorCallbackEnable permission denied");
        return ERROR;
    }
    CHECK_AND_RETURN_RET_LOG(audioPolicyServerHandler_ != nullptr, AUDIO_ERR, "audioPolicyServerHandler_ is nullptr");
    auto clientHolder = audioPolicyServerHandler_->GetAudioPolicyClientHolder(clientId);
    CHECK_AND_RETURN_RET_LOG(clientHolder != nullptr, ERROR, "client not registered");
    CHECK_AND_RETURN_RET_LOG(eventEntry_ != nullptr, ERR_NULL_POINTER, "eventEntry_ is nullptr");

    AudioPipeSelector::AudioRouteSelectorCallback callback =
        [clientHolder](const std::shared_ptr<AudioRouteSelectInfo> &routeSelectInfo, int32_t &selectResult) -> int32_t {
            CHECK_AND_RETURN_RET_LOG(clientHolder != nullptr, ERR_OPERATION_FAILED, "clientHolder is nullptr");
            return clientHolder->OnAudioRouteSelectRefined(routeSelectInfo, selectResult);
        };

    return enable ? eventEntry_->SetAudioRouteSelectorCallback(callback) :
        eventEntry_->UnsetAudioRouteSelectorCallback();
}

int32_t AudioPolicyServer::SetClientCallbacksEnable(int32_t callbackchangeIn, bool enable)
{
    CallbackChange callbackchange = static_cast<CallbackChange>(callbackchangeIn);
    if (callbackchange == CALLBACK_ROUTE_SELECTOR) {
        return HandleRouteSelectorCallbackEnable(enable);
    }

    if (audioPolicyServerHandler_ != nullptr) {
        return audioPolicyServerHandler_->SetClientCallbacksEnable(callbackchange, enable);
    } else {
        AUDIO_ERR_LOG("audioPolicyServerHandler_ is nullptr");
        return AUDIO_ERR;
    }
}

int32_t AudioPolicyServer::SetCallbackRendererInfo(const AudioRendererInfo &rendererInfo, const int32_t uid)
{
    if (audioPolicyServerHandler_ != nullptr) {
        audioPolicyServerHandler_->SetCallbackRendererInfo(rendererInfo, uid);
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::SetCallbackCapturerInfo(const AudioCapturerInfo &capturerInfo, const int32_t uid)
{
    if (audioPolicyServerHandler_ != nullptr) {
        audioPolicyServerHandler_->SetCallbackCapturerInfo(capturerInfo, uid);
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::SetSystemVolumeChangeCallbackInfo(const SystemVolumeFilter &filter)
{
    CHECK_AND_RETURN_RET_LOG(audioPolicyServerHandler_ != nullptr, ERR_NULL_POINTER,
        "audioPolicyServerHandler_ is nullptr");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
        "No system permission");
    int32_t clientPid = IPCSkeleton::GetCallingPid();
    audioPolicyServerHandler_->SetSystemVolumeChangeCallbackInfo(clientPid, filter);
    return SUCCESS;
}

int32_t AudioPolicyServer::RemoveSystemVolumeChangeCallbackInfo(const SystemVolumeFilter &filter)
{
    CHECK_AND_RETURN_RET_LOG(audioPolicyServerHandler_ != nullptr, ERR_NULL_POINTER,
        "audioPolicyServerHandler_ is nullptr");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
        "No system permission");
    int32_t clientPid = IPCSkeleton::GetCallingPid();
    audioPolicyServerHandler_->RemoveSystemVolumeChangeCallbackInfo(clientPid, filter);
    return SUCCESS;
}

int32_t AudioPolicyServer::RemoveAllSystemVolumeChangeCallbackInfo()
{
    CHECK_AND_RETURN_RET_LOG(audioPolicyServerHandler_ != nullptr, ERR_NULL_POINTER,
        "audioPolicyServerHandler_ is nullptr");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
        "No system permission");
    int32_t clientPid = IPCSkeleton::GetCallingPid();
    audioPolicyServerHandler_->RemoveAllSystemVolumeChangeCallbackInfo(clientPid);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsStreamActive(int32_t streamType, bool &active)
{
    AudioVolumeType volumeType = VolumeUtils::GetVolumeTypeFromStreamType(static_cast<AudioStreamType>(streamType));
    active = audioSceneManager_.IsStreamActive(volumeType);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsStreamActiveByStreamUsage(int32_t streamUsageIn, bool &active)
{
    StreamUsage streamUsage = static_cast<StreamUsage>(streamUsageIn);
    if (streamUsage < STREAM_USAGE_INVALID || streamUsage > STREAM_USAGE_MAX) {
        return ERR_NOT_SUPPORTED;
    }
    active = audioSceneManager_.IsStreamActiveByStreamUsage(streamUsage);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsFastPlaybackSupported(const AudioStreamInfo &streamInfo, int32_t usage, bool &support)
{
    AudioRendererInfo rendererInfo = {};
    rendererInfo.streamUsage = static_cast<StreamUsage>(usage);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> desc{};
    GetPreferredOutputDeviceDescriptors(rendererInfo, false, desc);
    AudioStreamInfo newStreamInfo = streamInfo;
    support = audioConfigManager_.IsFastStreamSupported(newStreamInfo, desc);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsUltraFastPlaybackSupported(const AudioStreamInfo &streamInfo, int32_t usage,
    bool &support)
{
    support = false;
    AudioRendererInfo rendererInfo = {};
    rendererInfo.streamUsage = static_cast<StreamUsage>(usage);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> desc{};
    GetPreferredOutputDeviceDescriptors(rendererInfo, false, desc);
    for (const auto &deviceDesc : desc) {
        if (deviceDesc == nullptr) {
            continue;
        }
        if (audioConfigManager_.CheckDeviceSupportUltraFast(deviceDesc->deviceType_, PIPE_ROLE_OUTPUT)) {
            support = true;
            break;
        }
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::IsDeviceSupportUltraFast(bool &support)
{
    support = audioConfigManager_.GetTrueUltraFastFlag();
    return SUCCESS;
}

int32_t AudioPolicyServer::IsFastRecordingSupported(const AudioStreamInfo &streamInfo, int32_t source, bool &support)
{
    AudioCapturerInfo capturerInfo = {};
    capturerInfo.sourceType = static_cast<SourceType>(source);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> desc{};
    GetPreferredInputDeviceDescriptors(capturerInfo, desc);
    AudioStreamInfo newStreamInfo = streamInfo;
    support = audioConfigManager_.IsFastStreamSupported(newStreamInfo, desc);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsUltraFastRecordingPlatformSupported(bool &support)
{
    support = audioConfigManager_.GetUltraFastFlag("primary", PIPE_ROLE_INPUT) ||
        audioConfigManager_.GetUltraFastFlag("usb", PIPE_ROLE_INPUT);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsUltraFastRecordingSupported(const AudioStreamInfo &streamInfo, int32_t source,
    bool &support)
{
    // Device and client format checks are shared with routing; stream slots are not reserved by this query.
    support = false;
    bool platformSupported = false;
    IsUltraFastRecordingPlatformSupported(platformSupported);
    CHECK_AND_RETURN_RET(platformSupported, SUCCESS);
    CHECK_AND_RETURN_RET(source > SOURCE_TYPE_INVALID && source <= SOURCE_TYPE_MAX, SUCCESS);
    AudioCapturerInfo info(static_cast<SourceType>(source), AUDIO_FLAG_ULTRA_FAST);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> devices;
    CHECK_AND_RETURN_RET(GetPreferredInputDeviceDescriptors(info, devices) == SUCCESS, SUCCESS);
    support = audioConfigManager_.IsUltraFastRecordingDeviceSupported(streamInfo, devices);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsMultichannelPlaybackSupported(const AudioStreamInfo &streamInfo, int32_t usage,
    bool &support)
{
    AudioRendererInfo rendererInfo = {};
    rendererInfo.streamUsage = static_cast<StreamUsage>(usage);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> desc{};
    GetPreferredOutputDeviceDescriptors(rendererInfo, false, desc);
    AudioStreamInfo newStreamInfo = streamInfo;
    support = audioConfigManager_.IsMultichannelPlaybackSupported(newStreamInfo, desc);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsDirectPlaybackSupported(const AudioStreamInfo &streamInfo, int32_t usage,
    bool &support)
{
    AudioRendererInfo rendererInfo = {};
    rendererInfo.streamUsage = static_cast<StreamUsage>(usage);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> desc{};
    GetPreferredOutputDeviceDescriptors(rendererInfo, false, desc);
    AudioStreamInfo newStreamInfo = streamInfo;
    support = audioConfigManager_.IsDirectPlaybackSupported(newStreamInfo, desc, usage);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsOffloadPlaybackSupported(const AudioStreamInfo &streamInfo, int32_t usage,
    bool &support)
{
    AudioRendererInfo rendererInfo = {};
    rendererInfo.streamUsage = static_cast<StreamUsage>(usage);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> desc{};
    GetPreferredOutputDeviceDescriptors(rendererInfo, false, desc);
    AudioStreamInfo newStreamInfo = streamInfo;
    support = audioConfigManager_.IsOffloadPlaybackSupported(newStreamInfo, desc, usage);
    return SUCCESS;
}

int32_t AudioPolicyServer::CheckAudioRendererStreamInfoSupport(const AudioStreamInfo &streamInfo,
    bool &support)
{
    support = audioConfigManager_.CheckAudioRendererStreamInfoSupport(streamInfo);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetDeviceActive(int32_t deviceType, bool active, int32_t uid)
{
    if (uid != INVALID_UID) {
        CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
            ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    } else {
        uid = static_cast<int32_t>(IPCSkeleton::GetCallingAppUid());
    }
    return eventEntry_->SetDeviceActive(static_cast<InternalDeviceType>(deviceType), active, uid);
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::SetInputDevice(int32_t deviceType, uint32_t sessionID, int32_t sourceType, bool isRunning)
{
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("SetInputDevice: No system permission");
        return ERR_PERMISSION_DENIED;
    }
    AUDIO_INFO_LOG("stream %{public}u run %{public}d with usage %{public}d selects input device %{public}d",
        sessionID, isRunning, sourceType, deviceType);
    int32_t callerUid = static_cast<int32_t>(IPCSkeleton::GetCallingAppUid());
    return eventEntry_->SetInputDevice(static_cast<DeviceType>(deviceType), sessionID, callerUid);
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::IsDeviceActive(int32_t deviceType, bool &active)
{
    active = audioActiveDevice_.IsDeviceActive(static_cast<InternalDeviceType>(deviceType));
    return SUCCESS;
}

int32_t AudioPolicyServer::GetActiveOutputDevice(int32_t &deviceType)
{
    deviceType = audioActiveDevice_.GetCurrentOutputDeviceType();
    return SUCCESS;
}

int32_t AudioPolicyServer::GetDmDeviceType(uint16_t &deviceType)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_AUDIO) {
        AUDIO_ERR_LOG("No permission");
        return ERROR;
    }
    deviceType = audioDeviceStatus_.GetDmDeviceType();
    return SUCCESS;
}

int32_t AudioPolicyServer::GetActiveInputDevice(int32_t &deviceType)
{
    int32_t uid = IPCSkeleton::GetCallingAppUid();
    deviceType = static_cast<int32_t>(audioActiveDevice_.GetCurrentInputDeviceType(uid));
    return SUCCESS;
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::SetRingerMode(int32_t ringModeIn)
{
    pid_t pid = IPCSkeleton::GetCallingPid();
    AudioRingerMode ringMode = static_cast<AudioRingerMode>(ringModeIn);
    AUDIO_INFO_LOG("Set ringer mode to %{public}d, pid : %{public}d", ringMode, pid);
    if (!audioVolumeManager_.IsRingerModeValid(ringMode)) {
        AUDIO_ERR_LOG("The ringerMode is an invalid parameter.");
        return ERR_INVALID_PARAM;
    }
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("No system permission");
        return ERR_PERMISSION_DENIED;
    }

    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    int32_t result = SetRingerModeInner(ringMode);
    if (result == SUCCESS) {
        std::string currentTime = GetTime();
        std::string callerName = AudioBundleManager::GetBundleName();
        if (callerName == "") {
            callerName = CALLER_NAME;
        }
        AUDIO_INFO_LOG("SetRingerModeInfo ringerMode: %{public}d, bundleName: %{public}s, setTime: %{public}s",
            ringMode, callerName.c_str(), currentTime.c_str());
        audioPolicyManager_.SaveRingerModeInfo(ringMode, callerName, currentTime);
    }
    return result;
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::SetRingerModeInner(AudioRingerMode ringMode)
{
    bool isPermissionRequired = false;

    if (ringMode == AudioRingerMode::RINGER_MODE_SILENT) {
        isPermissionRequired = true;
    } else {
        AudioRingerMode currentRingerMode = audioPolicyManager_.GetRingerMode();
        if (currentRingerMode == AudioRingerMode::RINGER_MODE_SILENT) {
            isPermissionRequired = true;
        }
    }

    // only switch to silent need check NOTIFICATION.
    if (isPermissionRequired) {
        bool result = VerifyPermission(ACCESS_NOTIFICATION_POLICY_PERMISSION);
        CHECK_AND_RETURN_RET_LOG(result, ERR_PERMISSION_DENIED,
            "Access policy permission denied for ringerMode : %{public}d", ringMode);
    }

    return SetRingerModeInternal(ringMode);
}

int32_t AudioPolicyServer::SetRingerModeInternal(AudioRingerMode inputRingerMode, bool hasUpdatedVolume)
{
    return audioVolumeManager_.SetRingerMode(inputRingerMode, hasUpdatedVolume);
}

#ifdef FEATURE_DTMF_TONE
int32_t AudioPolicyServer::GetToneConfig(int32_t ltonetype, const std::string &countryCode,
    std::shared_ptr<ToneInfo> &config)
{
    config = audioToneManager_.GetToneConfig(ltonetype, countryCode);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetSupportedTones(const std::string &countryCode, std::vector<int32_t> &tones)
{
    tones = audioToneManager_.GetSupportedTones(countryCode);
    return SUCCESS;
}
#endif

void AudioPolicyServer::InitMicrophoneMute()
{
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    if (isInitMuteState_) {
        AUDIO_ERR_LOG("mic mutestate has already been initialized");
        return;
    }
    bool isMute = false;
    int32_t ret = audioMicrophoneDescriptor_.InitPersistentMicrophoneMuteState(isMute);
    AUDIO_INFO_LOG("Get persistent mic ismute: %{public}d  state from setting db", isMute);
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("InitMicrophoneMute InitPersistentMicrophoneMuteState result %{public}d", ret);
        return;
    }
    isInitMuteState_ = true;
    if (audioPolicyServerHandler_ != nullptr) {
        MicStateChangeEvent micStateChangeEvent;
        micStateChangeEvent.mute = isMute;
        audioPolicyServerHandler_->SendMicStateUpdatedCallback(micStateChangeEvent);
    }
}

int32_t AudioPolicyServer::SetMicrophoneMuteCommon(bool isMute, bool isLegacy)
{
    std::lock_guard<std::mutex> lock(micStateChangeMutex_);
    bool originalMicrophoneMute = false;
    IsMicrophoneMute(originalMicrophoneMute);
    int32_t ret = audioMicrophoneDescriptor_.SetMicrophoneMute(isMute);
    bool newMicrophoneMute = false;
    IsMicrophoneMute(newMicrophoneMute);
    if (ret == SUCCESS && originalMicrophoneMute != newMicrophoneMute && audioPolicyServerHandler_ != nullptr) {
        MicStateChangeEvent micStateChangeEvent;
        micStateChangeEvent.mute = newMicrophoneMute;
        AUDIO_INFO_LOG("SendMicStateUpdatedCallback when set common mic mute state:%{public}d, isLegacy:%{public}d",
            newMicrophoneMute, isLegacy);
        audioPolicyServerHandler_->SendMicStateUpdatedCallback(micStateChangeEvent);
        audioInjectorPolicy_.SetInjectorStreamsMute(newMicrophoneMute);
    }
    return ret;
}

int32_t AudioPolicyServer::SetMicrophoneMute(bool isMute)
{
    AUDIO_INFO_LOG("[%{public}d] set to %{public}s", IPCSkeleton::GetCallingPid(), (isMute ? "true" : "false"));
    bool ret = VerifyPermission(MICROPHONE_PERMISSION);
    CHECK_AND_RETURN_RET_LOG(ret, ERR_PERMISSION_DENIED,
        "MICROPHONE permission denied");
    return SetMicrophoneMuteCommon(isMute, true);
}

int32_t AudioPolicyServer::SetMicrophoneMuteAudioConfig(bool isMute)
{
    AUDIO_INFO_LOG("[%{public}d] set to %{public}s", IPCSkeleton::GetCallingPid(), (isMute ? "true" : "false"));
    const char* MANAGE_AUDIO_CONFIG = "ohos.permission.MANAGE_AUDIO_CONFIG";
    bool ret = VerifyPermission(MANAGE_AUDIO_CONFIG);
    CHECK_AND_RETURN_RET_LOG(ret, ERR_PERMISSION_DENIED,
        "MANAGE_AUDIO_CONFIG permission denied");
    lastMicMuteSettingPid_ = IPCSkeleton::GetCallingPid();
    WatchTimeout guard("PrivacyKit::SetMutePolicy:SetMicrophoneMuteAudioConfig");
    PrivacyKit::SetMutePolicy(POLICY_TYPE_MAP[TEMPORARY_POLCIY_TYPE], MICPHONE_CALLER, isMute,
        IPCSkeleton::GetCallingTokenID());
    guard.CheckCurrTimeout();
    return SetMicrophoneMuteCommon(isMute, false);
}

int32_t AudioPolicyServer::SetMicrophoneMutePersistent(bool isMute, int32_t typeIn)
{
    PolicyType type = static_cast<PolicyType>(typeIn);
    HILOG_COMM_INFO("Entered %{public}s isMute:%{public}d, type:%{public}d", __func__, isMute, type);
    bool hasPermission = VerifyPermission(MICROPHONE_CONTROL_PERMISSION);
    CHECK_AND_RETURN_RET_LOG(hasPermission, ERR_PERMISSION_DENIED,
        "MICROPHONE_CONTROL_PERMISSION permission denied");
    CHECK_AND_RETURN_RET_LOG(POLICY_TYPE_MAP.count(type), ERR_OPERATION_FAILED, "type invalid");
    WatchTimeout guard("PrivacyKit::SetMutePolicy:SetMicrophoneMutePersistent");
    bool originalMicrophoneMute = false;
    IsMicrophoneMute(originalMicrophoneMute);
    int32_t ret = PrivacyKit::SetMutePolicy(POLICY_TYPE_MAP[type], MICPHONE_CALLER, isMute,
        IPCSkeleton::GetCallingTokenID());
    guard.CheckCurrTimeout();
    if (ret != SUCCESS) {
        AUDIO_ERR_LOG("PrivacyKit SetMutePolicy failed ret is %{public}d", ret);
        return ret;
    }
    ret = audioMicrophoneDescriptor_.SetMicrophoneMutePersistent(isMute);
    bool newMicrophoneMute = false;
    IsMicrophoneMute(newMicrophoneMute);
    if (ret == SUCCESS && originalMicrophoneMute != newMicrophoneMute && audioPolicyServerHandler_ != nullptr) {
        MicStateChangeEvent micStateChangeEvent;
        micStateChangeEvent.mute = newMicrophoneMute;
        AUDIO_INFO_LOG("SendMicStateUpdatedCallback when set persistent mic mute state:%{public}d", newMicrophoneMute);
        std::vector<shared_ptr<AudioCapturerChangeInfo>> capturerInfos;
        int32_t ret = GetCurrentCapturerChangeInfos(capturerInfos);
        if (ret == SUCCESS) {
            for (auto& info : capturerInfos) {
                info->muted = newMicrophoneMute;
            }
            audioPolicyServerHandler_->SendCapturerInfoEvent(capturerInfos);
        }
        audioPolicyServerHandler_->SendMicStateUpdatedCallback(micStateChangeEvent);
        audioInjectorPolicy_.SetInjectorStreamsMute(newMicrophoneMute);
    }
    return ret;
}

int32_t AudioPolicyServer::GetPersistentMicMuteState(bool &mute)
{
    bool hasPermission = VerifyPermission(MICROPHONE_CONTROL_PERMISSION);
    CHECK_AND_RETURN_RET_LOG(hasPermission, ERR_PERMISSION_DENIED,
        "MICROPHONE_CONTROL_PERMISSION permission denied");

    mute = audioMicrophoneDescriptor_.GetPersistentMicMuteState();
    return SUCCESS;
}

// deprecated since 9.
int32_t AudioPolicyServer::IsMicrophoneMuteLegacy(bool &mute)
{
    // AudioManager.IsMicrophoneMute check micphone right.
    if (!VerifyPermission(MICROPHONE_PERMISSION)) {
        AUDIO_ERR_LOG("MICROPHONE permission denied");
        mute = false;
        return ERR_PERMISSION_DENIED;
    }
    return IsMicrophoneMute(mute);
}

int32_t AudioPolicyServer::IsMicrophoneMute(bool &mute)
{
    // AudioVolumeGroupManager.IsMicrophoneMute didn't check micphone right.
    mute = audioMicrophoneDescriptor_.IsMicrophoneMute();
    return SUCCESS;
}

int32_t AudioPolicyServer::GetRingerMode(int32_t &ringerMode)
{
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    ringerMode = static_cast<int32_t>(audioPolicyManager_.GetRingerMode());
    return SUCCESS;
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::SetAudioScene(int32_t audioSceneIn)
{
    AudioScene audioScene = static_cast<AudioScene>(audioSceneIn);
    CHECK_AND_RETURN_RET_LOG(audioScene > AUDIO_SCENE_INVALID && audioScene < AUDIO_SCENE_MAX,
        ERR_INVALID_PARAM, "param is invalid");
    bool ret = PermissionUtil::VerifySystemPermission();
    CHECK_AND_RETURN_RET_LOG(ret, ERR_PERMISSION_DENIED, "No system permission");
    switch (audioScene) {
        case AUDIO_SCENE_DEFAULT:
        case AUDIO_SCENE_RINGING:
        case AUDIO_SCENE_PHONE_CALL:
        case AUDIO_SCENE_PHONE_CHAT:
            return eventEntry_->SetAudioScene(audioScene);

        default:
            AUDIO_ERR_LOG("param is invalid: %{public}d", audioScene);
            return ERR_INVALID_PARAM;
    }
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::SetAudioSceneInternal(AudioScene audioScene, const int32_t uid, const int32_t pid,
    bool isInternal)
{
    if (isInternal) {
        CHECK_AND_RETURN_RET_LOG(coreService_ != nullptr, ERR_NULL_POINTER, "coreService_ is nullptr");
        return coreService_->SetAudioScene(audioScene, uid, pid);
    } else {
        CHECK_AND_RETURN_RET_LOG(eventEntry_ != nullptr, ERR_NULL_POINTER, "eventEntry_ is nullptr");
        return eventEntry_->SetAudioScene(audioScene, uid, pid);
    }
}

int32_t AudioPolicyServer::GetAudioScene(int32_t &scene)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    scene = static_cast<int32_t>(audioSceneManager_.GetAudioScene(hasSystemPermission));
    return SUCCESS;
}

int32_t AudioPolicyServer::SetAudioInterruptCallback(uint32_t sessionID, const sptr<IRemoteObject> &object,
    uint32_t clientUid, int32_t zoneID)
{
    if (interruptService_ == nullptr) {
        StreamDfxManager::GetInstance().SendAudioErrorEvent(clientUid,
            INTERRUPT_CALLBACK_NULL_POINTER, "SetAudioInterruptCallback interruptService_ is nullptr", false);
        HILOG_COMM_ERROR("[SetAudioInterruptCallback]The interruptService_ is nullptr!");
        return ERR_UNKNOWN;
    }
    if (coreService_ == nullptr) {
        StreamDfxManager::GetInstance().SendAudioErrorEvent(clientUid,
            INTERRUPT_CALLBACK_NULL_POINTER, "SetAudioInterruptCallback coreService_ is nullptr", false);
        AUDIO_ERR_LOG("The coreService_ is nullptr!");
        return ERR_UNKNOWN;
    }

    CHECK_AND_CALL_FUNC_RETURN_RET(VerifySessionId(sessionID, clientUid), ERR_UNKNOWN,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(clientUid,
            INTERRUPT_CALLBACK_INVALID_PARAM, "SetAudioInterruptCallback VerifySessionId failed", false));

    return interruptService_->SetAudioInterruptCallback(zoneID, sessionID, object, clientUid);
}

int32_t AudioPolicyServer::UnsetAudioInterruptCallback(uint32_t sessionID, int32_t zoneID)
{
    if (interruptService_ != nullptr) {
        return interruptService_->UnsetAudioInterruptCallback(zoneID, sessionID);
    }
    StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
        INTERRUPT_CALLBACK_UNREGISTER_FAILED, "UnsetAudioInterruptCallback interruptService_ is nullptr", false);
    return ERR_UNKNOWN;
}

bool AudioPolicyServer::VerifySessionId(uint32_t sessionId, uint32_t clientUid)
{
    uid_t callingUid = static_cast<uid_t>(IPCSkeleton::GetCallingAppUid());
    AUDIO_INFO_LOG("The sessionId %{public}u, callingUid %{public}u, clientUid %{public}u",
        sessionId, callingUid, clientUid);
    RETURN_RET_IF(PermissionUtil::VerifySystemPermission(), true);

    CHECK_AND_RETURN_RET_LOG(callingUid == clientUid, false,
        "The callingUid is not equal to clientUid and is not MEDIA_SERVICE_UID!");
    CHECK_AND_RETURN_RET_LOG(coreService_ != nullptr, false, "coreService_ is nullptr");
    CHECK_AND_RETURN_RET_LOG(coreService_->IsStreamBelongToUid(callingUid, sessionId), false,
        "The sessionId %{public}u does not belong to uid %{public}u!", sessionId, callingUid);
    return true;
}

int32_t AudioPolicyServer::SetAudioRouteCallback(uint32_t sessionId, const sptr<IRemoteObject> &object,
    uint32_t clientUid)
{
    CHECK_AND_RETURN_RET_LOG(coreService_ != nullptr, ERR_UNKNOWN, "coreService_ is nullptr");
    CHECK_AND_RETURN_RET_LOG(object != nullptr, ERR_UNKNOWN, "object is nullptr");
    CHECK_AND_RETURN_RET_LOG(VerifySessionId(sessionId, clientUid), ERR_UNKNOWN, "invalid sessionId %{public}u",
        sessionId);
    coreService_->SetAudioRouteCallback(sessionId, object);
    return SUCCESS;
}

int32_t AudioPolicyServer::UnsetAudioRouteCallback(uint32_t sessionId)
{
    CHECK_AND_RETURN_RET_LOG(coreService_ != nullptr, ERR_UNKNOWN, "coreService_ is nullptr");
    coreService_->UnsetAudioRouteCallback(sessionId);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetAudioManagerInterruptCallback(int32_t /* clientId */,
                                                            const sptr<IRemoteObject> &object)
{
    if (interruptService_ != nullptr) {
        return interruptService_->SetAudioManagerInterruptCallback(object);
    }
    return ERR_UNKNOWN;
}

int32_t AudioPolicyServer::UnsetAudioManagerInterruptCallback(int32_t /* clientId */)
{
    if (interruptService_ != nullptr) {
        return interruptService_->UnsetAudioManagerInterruptCallback();
    }
    return ERR_UNKNOWN;
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::SetQueryClientTypeCallback(const sptr<IRemoteObject> &object)
{
    if (!PermissionUtil::VerifyIsAudio()) {
        AUDIO_ERR_LOG("not audio calling!");
        return ERR_OPERATION_FAILED;
    }
    return audioPolicyService_.SetQueryClientTypeCallback(object);
}

int32_t AudioPolicyServer::SetAncoSourceOutputStreamMute(int32_t uid, bool setMute)
{
    if (!PermissionUtil::VerifyIsAudioBroker()) {
        AUDIO_ERR_LOG("not audio broker calling!");
        return ERR_OPERATION_FAILED;
    }
    audioPolicyService_.SetAncoSourceOutputStreamMute(uid, setMute);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetAncoPlaybackInfo(const std::vector<AncoPlaybackInfo> &ancoPlaybackInfos)
{
    return audioPolicyService_.SetAncoPlaybackInfo(ancoPlaybackInfos);
}

int32_t AudioPolicyServer::GetAncoPlaybackInfo(std::vector<AncoPlaybackInfo> &ancoPlaybackInfos)
{
    return audioPolicyService_.GetAncoPlaybackInfo(ancoPlaybackInfos);
}

int32_t AudioPolicyServer::SetQueryDeviceVolumeBehaviorCallback(const sptr<IRemoteObject> &object)
{
    if (object == nullptr) {
        AUDIO_ERR_LOG("callback is nullptr!");
        return ERR_INVALID_PARAM;
    }
    if (!PermissionUtil::VerifyIsAudio()) {
        AUDIO_ERR_LOG("not audio calling!");
        return ERR_OPERATION_FAILED;
    }
    AUDIO_INFO_LOG("in!");
    return audioPolicyService_.SetQueryDeviceVolumeBehaviorCallback(object);
}

int32_t AudioPolicyServer::SetAudioClientInfoMgrCallback(const sptr<IRemoteObject> &object)
{
    if (!PermissionUtil::VerifyIsAudio()) {
        AUDIO_ERR_LOG("not audio calling!");
        return ERR_OPERATION_FAILED;
    }

    sptr<IStandardAudioPolicyManagerListener> callback = iface_cast<IStandardAudioPolicyManagerListener>(object);

    if (callback != nullptr) {
        auto ret = AudioSelectInterfaceService::GetInstance().SetAudioClientInfoMgrCallback(callback);
        CHECK_AND_RETURN_RET_LOG(audioPolicyServerHandler_ != nullptr, ret, "audioPolicyServerHandler_ is nullptr");
        audioPolicyServerHandler_->SetAudioClientInfoMgrCallback(callback);
        audioPolicyUtils_.SetAudioClientInfoMgrCallback(callback);
        return ret;
    } else {
        AUDIO_ERR_LOG("Client info manager callback is null");
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::SetQueryBundleNameListCallback(const sptr<IRemoteObject> &object)
{
    if (!PermissionUtil::VerifyIsAudio()) {
        AUDIO_ERR_LOG("not audio calling!");
        return ERR_OPERATION_FAILED;
    }
    queryBundleNameListCallback_ = iface_cast<IStandardAudioPolicyManagerListener>(object);

    CHECK_AND_RETURN_RET_LOG(interruptService_ != nullptr, ERR_UNKNOWN, "interruptService_ is nullptr");
    interruptService_->SetQueryBundleNameListCallback(object);

    audioPolicyUtils_.SetQueryBundleNameListCallback(object);

    coreService_->SetQueryBundleNameListCallback(object);

    return SUCCESS;
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::SetAudioVKBInfoMgrCallback(const sptr<IRemoteObject> &object)
{
    if (!PermissionUtil::VerifyIsAudio()) {
        AUDIO_ERR_LOG("not audio calling!");
        return ERR_OPERATION_FAILED;
    }

    sptr<IStandardAudioPolicyManagerListener> callback = iface_cast<IStandardAudioPolicyManagerListener>(object);

    if (callback != nullptr) {
        return audioStateManager_.SetAudioVKBInfoMgrCallback(callback);
    } else {
        AUDIO_ERR_LOG("VKB info manager callback is null");
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::CheckVKBInfo(const std::string &bundleName, bool &isValid)
{
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("No system permission");
        return ERR_PERMISSION_DENIED;
    }
    return audioStateManager_.CheckVKBInfo(bundleName, isValid);
}

int32_t AudioPolicyServer::RequestAudioFocus(int32_t clientId, const AudioInterrupt &audioInterrupt)
{
    if (interruptService_ != nullptr) {
        return interruptService_->RequestAudioFocus(clientId, audioInterrupt);
    }
    return ERR_UNKNOWN;
}

int32_t AudioPolicyServer::AbandonAudioFocus(int32_t clientId, const AudioInterrupt &audioInterrupt)
{
    if (interruptService_ != nullptr) {
        return interruptService_->AbandonAudioFocus(clientId, audioInterrupt);
    }
    return ERR_UNKNOWN;
}

void AudioPolicyServer::ProcessRemoteInterrupt(std::set<int32_t> sessionIds, InterruptEventInternal interruptEvent)
{
    if (interruptService_ != nullptr) {
        interruptService_->ProcessRemoteInterrupt(sessionIds, interruptEvent);
    }
}

std::set<int32_t> AudioPolicyServer::GetStreamIdsForAudioSessionByStreamUsage(
    const int32_t zoneId, const std::set<StreamUsage> &streamUsageSet)
{
    std::set<int32_t> streamIds;
    if (interruptService_ != nullptr) {
        streamIds = interruptService_->GetStreamIdsForAudioSessionByStreamUsage(zoneId, streamUsageSet);
    }

    return streamIds;
}

int32_t AudioPolicyServer::VerifyUidAndPid(const int32_t uid, const int32_t pid)
{
    if (PermissionUtil::VerifySystemPermission()) {
        return SUCCESS;
    }
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    CHECK_AND_RETURN_RET_LOG(uid == callerUid,
        ERR_UNKNOWN, "The callingUid is not equal to clientUid");
    auto callerPid = IPCSkeleton::GetCallingPid();
    CHECK_AND_RETURN_RET_LOG(pid == callerPid,
        ERR_UNKNOWN, "The callingPid is not equal to callerPid");

    return SUCCESS;
}

bool AudioPolicyServer::VerifySystemStreamPermission(const AudioInterrupt &audioInterrupt)
{
    static const std::vector<AudioStreamType> SYSTEM_STREAMTYPE = {
        STREAM_VOICE_CALL,
        STREAM_INTERNAL_FORCE_STOP,
        STREAM_SYSTEM,
        STREAM_DTMF,
        STREAM_ULTRASONIC,
        STREAM_VOICE_CALL_ASSISTANT,
        STREAM_ANNOUNCEMENT,
        STREAM_EMERGENCY,
        STREAM_VOICE_ASSISTANT_SYSTEM
    };
    static const std::vector<SourceType> SYSTEM_SOURCETYPE = {
        SOURCE_TYPE_WAKEUP,
        SOURCE_TYPE_VOICE_CALL,
        SOURCE_TYPE_VOICE_TRANSCRIPTION,
        SOURCE_TYPE_UNPROCESSED_VOICE_ASSISTANT
    };
    auto streamPos = std::find(SYSTEM_STREAMTYPE.begin(), SYSTEM_STREAMTYPE.end(),
        audioInterrupt.audioFocusType.streamType);
    auto sourcePos = std::find(SYSTEM_SOURCETYPE.begin(), SYSTEM_SOURCETYPE.end(),
        audioInterrupt.audioFocusType.sourceType);
    CHECK_AND_RETURN_RET(!(streamPos == SYSTEM_STREAMTYPE.end() && sourcePos == SYSTEM_SOURCETYPE.end()), true);
    CHECK_AND_RETURN_RET(PermissionUtil::VerifySystemPermission(), false);
    return true;
}

int32_t AudioPolicyServer::ValidateAudioInterrupt(const AudioInterrupt &audioInterrupt)
{
    bool isRecord = audioInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID;
    if (interruptService_ == nullptr) {
        StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
            isRecord ? RECORD_INTERRUPT_START_NULL_POINTER : INTERRUPT_START_NULL_POINTER,
            "ActivateAudioInterrupt interruptService_ is nullptr", false);
        HILOG_COMM_ERROR("[ActivateAudioInterrupt]The interruptService_ is nullptr");
        return ERR_UNKNOWN;
    }
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(VerifyUidAndPid(audioInterrupt.uid, audioInterrupt.pid) == SUCCESS,
        ERR_UNKNOWN,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
            isRecord ? RECORD_INTERRUPT_START_INVALID_PARAM : INTERRUPT_START_INVALID_PARAM,
            "ActivateAudioInterrupt VerifyUidAndPid failed", false),
        "VerifyUidAndPid failed");
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(VerifySystemStreamPermission(audioInterrupt) == true,
        ERR_UNKNOWN,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
            isRecord ? RECORD_INTERRUPT_START_INVALID_PARAM : INTERRUPT_START_INVALID_PARAM,
            "ActivateAudioInterrupt VerifySystemStreamPermission failed", false),
        "VerifySystemStreamPermission failed");
    return SUCCESS;
}

int32_t AudioPolicyServer::ActivateAudioInterrupt(
    const AudioInterrupt &audioInterruptIn, int32_t zoneID, bool isUpdatedAudioStrategy)
{
    Trace trace("AudioPolicyServer::ActivateAudioInterrupt");
    AudioInterrupt audioInterrupt = audioInterruptIn;
    int32_t validateRet = ValidateAudioInterrupt(audioInterrupt);
    CHECK_AND_RETURN_RET(validateRet == SUCCESS, validateRet);

    auto it = std::find(CAN_MIX_MUTED_STREAM.begin(), CAN_MIX_MUTED_STREAM.end(),
        audioInterrupt.audioFocusType.streamType);
    if (it != CAN_MIX_MUTED_STREAM.end()) {
        AudioStreamType streamInFocus = VolumeUtils::GetVolumeTypeFromStreamType(
            audioInterrupt.audioFocusType.streamType);
        int32_t volumeLevel = audioVolumeManager_.GetSystemVolumeLevelInterface(streamInFocus);
        if (volumeLevel == 0) {
            audioInterrupt.sessionStrategy.concurrencyMode = AudioConcurrencyMode::SILENT;
        }
    }
    StreamUsage streamUsage = interruptService_->GetAudioSessionStreamUsage(audioInterrupt.pid);
    streamUsage = ((streamUsage != StreamUsage::STREAM_USAGE_INVALID) &&
        interruptService_->IsAudioSessionActivated(audioInterrupt.pid)) ? streamUsage : audioInterrupt.streamUsage;
    DeviceRole deviceRole = interruptService_->IsAudioSessionActivated(audioInterrupt.pid) ? OUTPUT_DEVICE :
        audioInterrupt.audioFocusType.isPlay ? OUTPUT_DEVICE : INPUT_DEVICE;
    int32_t zoneId = AudioZoneService::GetInstance().FindAudioZone(audioInterrupt.uid, streamUsage, deviceRole,
        audioInterrupt.streamId, audioInterrupt.audioFocusType.sourceType);
    int32_t ret = -1;
    if (StandaloneModeManager::GetInstance().CheckAndRecordStandaloneApp(audioInterrupt.uid,
        audioInterrupt.pid, false, audioInterrupt.streamId)) {
        return SUCCESS;
    } else {
        ret = UpdateAudioSceneAfterActivateInterrupt(zoneId, audioInterrupt, isUpdatedAudioStrategy);
    }
    if ((ret == SUCCESS) && (sessionService_.IsSessionNeedToFetchOutputDevice(IPCSkeleton::GetCallingPid()))) {
        eventEntry_->FetchOutputDeviceAndRoute("ActivateAudioInterrupt",
            AudioStreamDeviceChangeReasonExt::ExtEnum::SET_DEFAULT_OUTPUT_DEVICE);
    }
    RecordBootStateTime(BootAnimationState::ACTIVATE_AUDIO_INTERRUPT, audioInterrupt.uid, ClockTime::GetCurMilli());

    return ret;
}

int32_t AudioPolicyServer::UpdateAudioSceneAfterActivateInterrupt(int32_t zoneId, const AudioInterrupt &audioInterrupt,
    bool isUpdatedAudioStrategy)
{
    std::lock_guard<std::mutex> lock(focusUpdateMutex_);
    bool isMediaPrivacyDevice = false;
    if (AudioInterruptUtils::IsCallStream(audioInterrupt)) {
        isMediaPrivacyDevice = GetMediaDeviceState();
    }
    AudioInterruptResult result = AudioZoneService::GetInstance().ActivateAudioInterrupt(zoneId,
        audioInterrupt, isUpdatedAudioStrategy, isMediaPrivacyDevice);
    CHECK_AND_RETURN_RET(result.needSetAudioScene, result.retCode);
    SetAudioSceneInternal(result.targetAudioScene, result.ownerUid, result.ownerPid);
    return result.retCode;
}

int32_t AudioPolicyServer::ActivateAudioSessionAndAudioScene(const int32_t appUid,
    const int32_t mode)
{
    CHECK_AND_RETURN_RET_LOG(static_cast<AudioConcurrencyMode>(mode) == AudioConcurrencyMode::DEFAULT, SUCCESS,
        "mode is not DEFAULT");
    int32_t appPid = StandaloneModeManager::GetInstance().GetAppPidByUid(appUid);
    CHECK_AND_RETURN_RET_LOG(appPid != -1, SUCCESS, "appPid is invalied");
    CHECK_AND_RETURN_RET_LOG(sessionService_.IsAudioSessionActivated(appPid), SUCCESS, "audiosession not active");
 
    AudioConcurrencyMode audioSessionMode = sessionService_.GetSessionStrategy(appPid);
    AudioSessionStrategy strategy{audioSessionMode};
 
    return ProcessActivateAudioSession(appPid, appUid, strategy, false, true);
}

int32_t AudioPolicyServer::SetAppConcurrencyMode(const int32_t appUid, const int32_t mode)
{
    if (interruptService_ != nullptr) {
        bool ret = PermissionUtil::VerifySystemPermission();
        CHECK_AND_RETURN_RET_LOG(ret, ERR_PERMISSION_DENIED, "SetAppConcurrencyMode: No system permission");
        int32_t result = ActivateAudioSessionAndAudioScene(appUid, mode);
        CHECK_AND_RETURN_RET_LOG(result == SUCCESS, result, "ActivateAudioSessionAndAudioScene failed");
        return StandaloneModeManager::GetInstance().SetAppConcurrencyMode(IPCSkeleton::GetCallingPid(), appUid, mode);
    }
    return ERR_UNKNOWN;
}

int32_t AudioPolicyServer::SetOffloadAllowedForUid(uint32_t uid, bool allowed)
{
    CHECK_AND_RETURN_RET_LOG(IPCSkeleton::GetCallingAppUid() == UID_RESOURCE_SCHEDULE_SERVICE,
        ERR_PERMISSION_DENIED, "calling uid %{public}d not allowed", IPCSkeleton::GetCallingAppUid());
    CHECK_AND_RETURN_RET_LOG(eventEntry_ != nullptr, ERR_UNKNOWN, "eventEntry_ is nullptr");
    return eventEntry_->SetOffloadAllowedForUid(uid, allowed);
}

int32_t AudioPolicyServer::SetAppSilentOnDisplay(const int32_t displayId)
{
    if (interruptService_ != nullptr) {
        bool ret = PermissionUtil::VerifySystemPermission();
        CHECK_AND_RETURN_RET_LOG(ret, ERR_PERMISSION_DENIED, "SetAppSilentOnDisplay: No system permission");
        return StandaloneModeManager::GetInstance().SetAppSilentOnDisplay(IPCSkeleton::GetCallingPid(), displayId);
    }
    return ERR_UNKNOWN;
}
int32_t AudioPolicyServer::DeactivateAudioInterrupt(const AudioInterrupt &audioInterrupt, int32_t zoneID,
    bool isRemoveFocusHis)
{
    bool isRecord = audioInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID;
    if (interruptService_ != nullptr) {
        CHECK_AND_CALL_FUNC_RETURN_RET_LOG(VerifyUidAndPid(audioInterrupt.uid, audioInterrupt.pid) == SUCCESS,
            ERR_UNKNOWN,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
                isRecord ? RECORD_INTERRUPT_STOP_INVALID_PARAM : INTERRUPT_STOP_INVALID_PARAM,
                "DeactivateAudioInterrupt VerifyUidAndPid failed", false),
            "VerifyUidAndPid failed");

        int32_t zoneId = interruptService_->FindAudioZoneByStreamId(audioInterrupt.streamId);
        StandaloneModeManager::GetInstance().EraseDeactivateAudioStream(audioInterrupt.uid,
            audioInterrupt.streamId);
        return UpdateAudioSceneAfterDeactivateInterrupt(zoneId, audioInterrupt, isRemoveFocusHis);
    }
    StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
        isRecord ? RECORD_INTERRUPT_STOP_NULL_POINTER : INTERRUPT_STOP_NULL_POINTER,
        "DeactivateAudioInterrupt interruptService_ is nullptr", false);
    return ERR_UNKNOWN;
}

int32_t AudioPolicyServer::UpdateAudioSceneAfterDeactivateInterrupt(int32_t zoneId,
    const AudioInterrupt &audioInterrupt, bool isRemoveFocusHis)
{
    std::lock_guard<std::mutex> lock(focusUpdateMutex_);
    bool isMediaPrivacyDevice = GetMediaDeviceState();
    AudioInterruptResult result = AudioZoneService::GetInstance().DeactivateAudioInterrupt(zoneId,
        audioInterrupt, isRemoveFocusHis, isMediaPrivacyDevice);
    CHECK_AND_RETURN_RET(result.needSetAudioScene, result.retCode);
    SetAudioSceneInternal(result.targetAudioScene, result.ownerUid, result.ownerPid);
    return result.retCode;
}

int32_t AudioPolicyServer::ActivatePreemptMode()
{
    uid_t callingUid = static_cast<uid_t>(IPCSkeleton::GetCallingAppUid());
    if (callingUid != PREEMPT_UID) {
        AUDIO_ERR_LOG("Error callingUid uid: %{public}d", callingUid);
        return ERROR;
    }
    if (interruptService_ != nullptr) {
        return interruptService_->ActivatePreemptMode();
    }
    return ERR_UNKNOWN;
}

int32_t AudioPolicyServer::SetDuckPassthroughMode(bool enable)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED,
        "SetDuckPassthroughMode permission denied");
    if (interruptService_ != nullptr) {
        return interruptService_->SetDuckPassthroughMode(enable);
    }
    return ERR_UNKNOWN;
}

int32_t AudioPolicyServer::SetDuckFactor(int32_t duckFactor)
{
    const int32_t MAX_FACTOR = 100; // percentage
    CHECK_AND_RETURN_RET_LOG(duckFactor >= 0 && duckFactor <= MAX_FACTOR, ERR_INVALID_PARAM,
        "SetDuckFactor invalid param: %{public}d", duckFactor);
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED,
        "SetDuckFactor permission denied");
    if (interruptService_ != nullptr) {
        return interruptService_->SetDuckFactor(duckFactor);
    }
    return ERR_UNKNOWN;
}

int32_t AudioPolicyServer::StartVoipStreamByUid(const int32_t appUid)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED,
        "StartVoipStreamByUid permission denied");
    if (interruptService_ != nullptr) {
        return interruptService_->StartVoipStreamByUid(appUid);
    }
    return ERR_UNKNOWN;
}

void AudioPolicyServer::OnAudioStreamRemoved(const uint64_t sessionID)
{
    CHECK_AND_RETURN_LOG(audioPolicyServerHandler_ != nullptr, "audioPolicyServerHandler_ is nullptr");
    audioPolicyServerHandler_->SendCapturerRemovedEvent(sessionID, false);
}

AudioStreamType AudioPolicyServer::GetCurrentStreamInFocus(int32_t zoneId)
{
    int32_t streamType = STREAM_DEFAULT;
    GetStreamInFocus(zoneId, streamType);
    CHECK_AND_RETURN_RET(audioVolumeManager_.IsNeedForceControlVolumeType(), static_cast<AudioStreamType>(streamType));
    AUDIO_INFO_LOG("force volume type, type:%{public}d", audioVolumeManager_.GetForceControlVolumeType());
    return audioVolumeManager_.GetForceControlVolumeType();
}

int32_t AudioPolicyServer::GetStreamInFocus(int32_t zoneID, int32_t &streamType)
{
    if (interruptService_ != nullptr) {
        streamType = static_cast<int32_t>(interruptService_->GetStreamInFocus(zoneID));
    } else {
        streamType = static_cast<int32_t>(STREAM_MUSIC);
    }
    return SUCCESS;
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::GetStreamInFocusByUid(int32_t uid, int32_t zoneID, int32_t &streamType)
{
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("No system permission");
        streamType = static_cast<int32_t>(STREAM_MUSIC);
        return SUCCESS;
    }

    if (interruptService_ != nullptr) {
        streamType = static_cast<int32_t>(interruptService_->GetStreamInFocusByUid(uid, zoneID));
        return SUCCESS;
    }
    streamType = static_cast<int32_t>(STREAM_MUSIC);
    return SUCCESS;
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::GetSessionInfoInFocus(AudioInterrupt &audioInterrupt, int32_t zoneID)
{
    if (interruptService_ != nullptr) {
        return interruptService_->GetSessionInfoInFocus(audioInterrupt, zoneID);
    }
    return ERR_UNKNOWN;
}

int32_t AudioPolicyServer::GetAudioFocusInfoList(std::vector<std::map<AudioInterrupt, int32_t>> &focusInfoList,
    int32_t zoneID)
{
    std::list<std::pair<AudioInterrupt, AudioFocuState>> focusInfoListIn;
    if (interruptService_ != nullptr) {
        int32_t ret = interruptService_->GetAudioFocusInfoList(zoneID, focusInfoListIn);
        focusInfoList = ToIpcInterrupts(focusInfoListIn);
        return ret;
    }
    return ERR_UNKNOWN;
}

bool AudioPolicyServer::VerifyPermission(const std::string &permissionName, uint32_t tokenId, bool isRecording)
{
    return PermissionUtil::VerifyGeneralPermission(permissionName, tokenId, isRecording);
}

void AudioPolicyServer::GetStreamVolumeInfoMap(StreamVolumeInfoMap &streamVolumeInfos)
{
    audioPolicyManager_.GetStreamVolumeInfoMap(streamVolumeInfos);
}

int32_t AudioPolicyServer::Dump(int32_t fd, const std::vector<std::u16string> &args)
{
    AUDIO_DEBUG_LOG("Dump Process Invoked");
    std::queue<std::u16string> argQue;
    for (decltype(args.size()) index = 0; index < args.size(); ++index) {
        argQue.push(args[index]);
    }
    std::string dumpString;
    InitPolicyDumpMap();
    ArgInfoDump(dumpString, argQue);

    return write(fd, dumpString.c_str(), dumpString.size());
}

void AudioPolicyServer::InitPolicyDumpMap()
{
    dumpFuncMap[u"-h"] = &AudioPolicyServer::InfoDumpHelp;
    dumpFuncMap[u"-d"] = &AudioPolicyServer::AudioDevicesDump;
    dumpFuncMap[u"-m"] = &AudioPolicyServer::AudioModeDump;
    dumpFuncMap[u"-v"] = &AudioPolicyServer::AudioVolumeDump;
    dumpFuncMap[u"-az"] = &AudioPolicyServer::AudioInterruptZoneDump;
    dumpFuncMap[u"-apc"] = &AudioPolicyServer::AudioPolicyParserDump;
    dumpFuncMap[u"-s"] = &AudioPolicyServer::AudioStreamDump;
    dumpFuncMap[u"-xp"] = &AudioPolicyServer::XmlParsedDataMapDump;
    dumpFuncMap[u"-e"] = &AudioPolicyServer::EffectManagerInfoDump;
    dumpFuncMap[u"-ms"] = &AudioPolicyServer::MicrophoneMuteInfoDump;
    dumpFuncMap[u"-as"] = &AudioPolicyServer::AudioSessionInfoDump;
    dumpFuncMap[u"-ap"] = &AudioPolicyServer::AudioPipeManagerDump;
    dumpFuncMap[u"-sd"] = &AudioPolicyServer::SelectDeviceDump;
    dumpFuncMap[u"-boot"] = &AudioPolicyServer::AudioPolicyBootDump;
    dumpFuncMap[u"-ih"] = &AudioPolicyServer::IdHandlerInfoDump;
}

void AudioPolicyServer::PolicyDataDump(std::string &dumpString)
{
    AudioDevicesDump(dumpString);
    AudioModeDump(dumpString);
    AudioVolumeDump(dumpString);
    AudioInterruptZoneDump(dumpString);
    AudioSessionInfoDump(dumpString);
    AudioPolicyParserDump(dumpString);
    AudioStreamDump(dumpString);
    XmlParsedDataMapDump(dumpString);
    EffectManagerInfoDump(dumpString);
    MicrophoneMuteInfoDump(dumpString);
    AudioPipeManagerDump(dumpString);
    SelectDeviceDump(dumpString);
    IdHandlerInfoDump(dumpString);
}

void AudioPolicyServer::AudioDevicesDump(std::string &dumpString)
{
    audioPolicyDump_.DevicesInfoDump(dumpString);
}

void AudioPolicyServer::AudioModeDump(std::string &dumpString)
{
    audioPolicyDump_.AudioModeDump(dumpString);
}

void AudioPolicyServer::AudioInterruptZoneDump(std::string &dumpString)
{
    interruptService_->AudioInterruptZoneDump(dumpString);
}

void AudioPolicyServer::AudioPolicyParserDump(std::string &dumpString)
{
    audioPolicyDump_.AudioPolicyParserDump(dumpString);
}

void AudioPolicyServer::AudioVolumeDump(std::string &dumpString)
{
    audioPolicyDump_.StreamVolumesDump(dumpString);
}

void AudioPolicyServer::AudioStreamDump(std::string &dumpString)
{
    audioPolicyDump_.AudioStreamDump(dumpString);
}

void AudioPolicyServer::XmlParsedDataMapDump(std::string &dumpString)
{
    audioPolicyDump_.XmlParsedDataMapDump(dumpString);
}

void AudioPolicyServer::EffectManagerInfoDump(std::string &dumpString)
{
    audioPolicyDump_.EffectManagerInfoDump(dumpString);
}

void AudioPolicyServer::MicrophoneMuteInfoDump(std::string &dumpString)
{
    audioPolicyDump_.MicrophoneMuteInfoDump(dumpString);
}

void AudioPolicyServer::AudioPolicyBootDump(std::string &dumpString)
{
    audioPolicyDump_.AudioPolicyBootDump(dumpString);
}

void AudioPolicyServer::IdHandlerInfoDump(std::string &dumpString)
{
    audioPolicyDump_.IdHandlerInfoDump(dumpString);
}

void AudioPolicyServer::RecordBootStateTime(BootAnimationState state, int32_t uid, int64_t curTime)
{
    CHECK_AND_RETURN(uid == BOOT_ANIMATION_UID);
    audioPolicyDump_.RecordBootStateTime(state, uid, curTime);
}

void AudioPolicyServer::RecordBootStateTime(AudioPolicyServerBootState state, int64_t curTime)
{
    audioPolicyDump_.RecordBootStateTime(state, curTime);
}

void AudioPolicyServer::AudioSessionInfoDump(std::string &dumpString)
{
    sessionService_.AudioSessionInfoDump(dumpString);
}

void AudioPolicyServer::AudioPipeManagerDump(std::string &dumpString)
{
    if (coreService_ != nullptr) {
        coreService_->DumpPipeManager(dumpString);
    }
}

void AudioPolicyServer::SelectDeviceDump(std::string &dumpString)
{
    if (coreService_ != nullptr) {
        coreService_->DumpSelectHistory(dumpString);
    }
}

void AudioPolicyServer::ArgInfoDump(std::string &dumpString, std::queue<std::u16string> &argQue)
{
    dumpString += "AudioPolicyServer Data Dump:\n\n";
    if (argQue.empty()) {
        PolicyDataDump(dumpString);
        return;
    }
    while (!argQue.empty()) {
        std::u16string para = argQue.front();
        if (para == u"-h") {
            dumpString.clear();
            (this->*dumpFuncMap[para])(dumpString);
            return;
        } else if (dumpFuncMap.count(para) == 0) {
            dumpString.clear();
            AppendFormat(dumpString, "Please input correct param:\n");
            InfoDumpHelp(dumpString);
            return;
        } else {
            (this->*dumpFuncMap[para])(dumpString);
        }
        argQue.pop();
    }
}

void AudioPolicyServer::InfoDumpHelp(std::string &dumpString)
{
    AppendFormat(dumpString, "usage:\n");
    AppendFormat(dumpString, "  -h\t\t\t|help text for hidumper audio policy\n");
    AppendFormat(dumpString, "  -d\t\t\t|dump devices info\n");
    AppendFormat(dumpString, "  -m\t\t\t|dump ringer mode and call status\n");
    AppendFormat(dumpString, "  -v\t\t\t|dump stream volume info\n");
    AppendFormat(dumpString, "  -az\t\t\t|dump audio in interrupt zone info\n");
    AppendFormat(dumpString, "  -apc\t\t\t|dump audio policy config xml parser info\n");
    AppendFormat(dumpString, "  -s\t\t\t|dump stream info\n");
    AppendFormat(dumpString, "  -xp\t\t\t|dump xml data map\n");
    AppendFormat(dumpString, "  -e\t\t\t|dump audio effect manager info\n");
    AppendFormat(dumpString, "  -as\t\t\t|dump audio session info\n");
    AppendFormat(dumpString, "  -ap\t\t\t|dump audio pipe manager info\n");
    AppendFormat(dumpString, "  -boot\t\t\t|dump audio policy boot info\n");
    AppendFormat(dumpString, "  -ih\t\t\t|dump id handler info\n");
}

int32_t AudioPolicyServer::CreateRendererClient(std::shared_ptr<AudioStreamDescriptor> &streamDesc,
    StreamFlagInfo &flagInfo, uint32_t &sessionId, std::string &networkId)
{
    CHECK_AND_RETURN_RET_LOG(coreService_ != nullptr && eventEntry_ != nullptr, ERR_NULL_POINTER,
        "Core service not inited");
    bool disableFastStream = coreService_->GetDisableFastStreamParam();
    if (disableFastStream || streamDesc->rendererInfo_.streamUsage == STREAM_USAGE_VIDEO_COMMUNICATION) {
        std::string bundleName = AudioBundleManager::GetBundleName();
        streamDesc->SetBundleName(bundleName);
    }
    StreamFlagInfo flagInfoIn;
    std::string networkIdIn = LOCAL_NETWORK_ID;
    int32_t ret = eventEntry_->CreateRendererClient(streamDesc, flagInfoIn, sessionId, networkIdIn);
    flagInfo = flagInfoIn;
    networkId = networkIdIn;
    return ret;
}

int32_t AudioPolicyServer::CreateCapturerClient(const std::shared_ptr<AudioStreamDescriptor> &streamDesc,
    uint32_t &flag, uint32_t &sessionId)
{
    uint32_t flagIn = AUDIO_INPUT_FLAG_NORMAL;
    int32_t ret =  eventEntry_->CreateCapturerClient(streamDesc, flagIn, sessionId);
    flag = flagIn;
    return ret;
}

int32_t AudioPolicyServer::RegisterTracker(int32_t modeIn, const AudioStreamChangeInfo &streamChangeInfoIn,
    const sptr<IRemoteObject> &object)
{
    AudioMode mode = static_cast<AudioMode>(modeIn);
    AudioStreamChangeInfo streamChangeInfo = streamChangeInfoIn;
    // update the clientUid
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    streamChangeInfo.audioRendererChangeInfo.createrUID = callerUid;
    streamChangeInfo.audioCapturerChangeInfo.createrUID = callerUid;
    AUDIO_DEBUG_LOG("RegisterTracker: [caller uid: %{public}d]", callerUid);
    // Under enhanced routing the client-reported appUid is kept as clientUID only for trusted callers
    // (media_service, the app itself when callerUid == appUid, or a system-permission proxy); for any
    // other caller fall back to the kernel-authenticated callerUid to prevent uid spoofing. Legacy
    // (non-enhanced) configs always override, matching the previous behaviour.
    bool keepClientUid = false;
    if (callerUid == MEDIA_SERVICE_UID) {
        keepClientUid = true;
    } else if (Util::IsEnhancedRoutingSupported()) {
        int32_t appUid = (mode == AUDIO_MODE_PLAYBACK)
            ? streamChangeInfo.audioRendererChangeInfo.clientUID
            : streamChangeInfo.audioCapturerChangeInfo.clientUID;
        keepClientUid = (callerUid == appUid) || PermissionUtil::VerifySystemPermission();
    }
    if (!keepClientUid) {
        if (mode == AUDIO_MODE_PLAYBACK) {
            streamChangeInfo.audioRendererChangeInfo.clientUID = callerUid;
            AUDIO_DEBUG_LOG("Non media service caller, use the uid retrieved. ClientUID:%{public}d]",
                streamChangeInfo.audioRendererChangeInfo.clientUID);
        } else {
            streamChangeInfo.audioCapturerChangeInfo.clientUID = callerUid;
            AUDIO_DEBUG_LOG("Non media service caller, use the uid retrieved. ClientUID:%{public}d]",
                streamChangeInfo.audioCapturerChangeInfo.clientUID);
        }
    }
    if (callerUid != MEDIA_SERVICE_UID && mode == AUDIO_MODE_RECORD) {
        streamChangeInfo.audioCapturerChangeInfo.appTokenId = IPCSkeleton::GetCallingTokenID();
    }
    // Mirror UpdateTracker: key per-app volume on the (post-decision) clientUID so the volume
    // identity matches the stream identity under enhanced routing.
    int appVolume = 0;
    audioPolicyManager_.GetAppVolumeLevel(streamChangeInfo.audioRendererChangeInfo.clientUID, appVolume);
    streamChangeInfo.audioRendererChangeInfo.appVolume = appVolume;
    if (streamChangeInfoIn.audioCapturerChangeInfo.capturerInfo.sourceType == SOURCE_TYPE_VOICE_DOWNLINK &&
        queryBundleNameListCallback_ != nullptr) {
        uint32_t sessionId = streamChangeInfoIn.audioCapturerChangeInfo.sessionId;
        std::string phoneNum = streamChangeInfoIn.audioCapturerChangeInfo.capturerInfo.cellularRecordPhoneNum;
        AUDIO_INFO_LOG("About to start voice broadcast thread for sessionId: %{public}u", sessionId);
        queryBundleNameListCallback_->StartVoiceBroadcast(sessionId, phoneNum);
        AUDIO_INFO_LOG("StartVoiceBroadcast completed for sessionId: %{public}u", sessionId);
    }
    RegisterClientDeathRecipient(object, TRACKER_CLIENT);
    int32_t apiVersion = GetApiTargetVersion();
    return eventEntry_->RegisterTracker(mode, streamChangeInfo, object, apiVersion);
}

int32_t AudioPolicyServer::UpdateTracker(int32_t modeIn, const AudioStreamChangeInfo &streamChangeInfoIn)
{
    Trace trace("AudioPolicyServer::UpdateTracker");
    ScheduleReportData(getpid(), gettid(), "audio_server");
    AudioMode mode = static_cast<AudioMode>(modeIn);
    AudioStreamChangeInfo streamChangeInfo = streamChangeInfoIn;

    // update the clientUid
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    streamChangeInfo.audioRendererChangeInfo.createrUID = callerUid;
    streamChangeInfo.audioCapturerChangeInfo.createrUID = callerUid;
    AUDIO_DEBUG_LOG("UpdateTracker: [caller uid: %{public}d]", callerUid);
    // Same trust gate as RegisterTracker: under enhanced routing keep the client-reported appUid as
    // clientUID only for trusted callers; otherwise override with the kernel-authenticated callerUid.
    bool keepClientUid = false;
    if (callerUid == MEDIA_SERVICE_UID) {
        keepClientUid = true;
    } else if (Util::IsEnhancedRoutingSupported()) {
        int32_t appUid = (mode == AUDIO_MODE_PLAYBACK)
            ? streamChangeInfo.audioRendererChangeInfo.clientUID
            : streamChangeInfo.audioCapturerChangeInfo.clientUID;
        keepClientUid = (callerUid == appUid) || PermissionUtil::VerifySystemPermission();
    }
    if (!keepClientUid) {
        if (mode == AUDIO_MODE_PLAYBACK) {
            streamChangeInfo.audioRendererChangeInfo.clientUID = callerUid;
            AUDIO_DEBUG_LOG("Non media service caller, use the uid retrieved. ClientUID:%{public}d]",
                streamChangeInfo.audioRendererChangeInfo.clientUID);
        } else {
            streamChangeInfo.audioCapturerChangeInfo.clientUID = callerUid;
            AUDIO_DEBUG_LOG("Non media service caller, use the uid retrieved. ClientUID:%{public}d]",
                streamChangeInfo.audioCapturerChangeInfo.clientUID);
        }
    }
    if (callerUid != MEDIA_SERVICE_UID && mode == AUDIO_MODE_RECORD) {
        streamChangeInfo.audioCapturerChangeInfo.appTokenId = IPCSkeleton::GetCallingTokenID();
    }
    int appVolume = 0;
    audioPolicyManager_.GetAppVolumeLevel(streamChangeInfo.audioRendererChangeInfo.clientUID, appVolume);
    streamChangeInfo.audioRendererChangeInfo.appVolume = appVolume;
    int32_t ret = eventEntry_->UpdateTracker(mode, streamChangeInfo);
    if (ret == SUCCESS && mode == AUDIO_MODE_RECORD) {
        // ReEvaluate bypass whenever capturer state changes, including non-running -> running transition.
        coreService_->ReEvaluateVoipBypassByAppMuteHint();
    }
    UnscheduleReportData(getpid(), gettid(), "audio_server");
    return ret;
}

int32_t AudioPolicyServer::GetCurrentRendererChangeInfos(
    std::vector<shared_ptr<AudioRendererChangeInfo>> &audioRendererChangeInfos)
{
    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    AUDIO_DEBUG_LOG("GetCurrentRendererChangeInfos: BT use permission: %{public}d", hasBTPermission);
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    AUDIO_DEBUG_LOG("GetCurrentRendererChangeInfos: System use permission: %{public}d", hasSystemPermission);

    auto result = eventEntry_->GetCurrentRendererChangeInfos(audioRendererChangeInfos,
        hasBTPermission, hasSystemPermission);

    int32_t apiVersion = GetApiTargetVersion();
    AudioDeviceDescriptor::ClientInfo clientInfo { hasBTPermission, hasSystemPermission, apiVersion };

    for (auto &info : audioRendererChangeInfos) {
        CHECK_AND_RETURN_RET_LOG(info != nullptr, ERR_MEMORY_ALLOC_FAILED, "nullptr");
        clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(AudioBundleManager::GetBundleName(),
            info->outputDeviceInfo.deviceType_, hasSystemPermission);
        info->SetClientInfo(clientInfo);
    }
    return result;
}

int32_t AudioPolicyServer::GetCurrentRendererChangeInfosForZone(int32_t zoneId,
    std::vector<std::shared_ptr<AudioRendererChangeInfo>> &audioRendererChangeInfos)
{
    CHECK_AND_RETURN_RET_LOG(zoneId >= 0, ERR_INVALID_PARAM, "zoneId %{public}d is invalid", zoneId);
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");

    std::vector<std::shared_ptr<AudioRendererChangeInfo>> allRendererChangeInfos;
    int32_t result = GetCurrentRendererChangeInfos(allRendererChangeInfos);
    CHECK_AND_RETURN_RET_LOG(result == SUCCESS, result,
        "GetCurrentRendererChangeInfos failed, result %{public}d", result);

    for (const auto &info : allRendererChangeInfos) {
        CHECK_AND_CONTINUE(info != nullptr);
        int32_t rendererZoneId = AudioZoneService::GetInstance().FindAudioZone(
            info->clientUID, info->rendererInfo.streamUsage, OUTPUT_DEVICE, info->sessionId);
        if (rendererZoneId == zoneId) {
            audioRendererChangeInfos.push_back(info);
        }
    }

    return SUCCESS;
}

int32_t AudioPolicyServer::GetCurrentCapturerChangeInfos(
    std::vector<shared_ptr<AudioCapturerChangeInfo>> &audioCapturerChangeInfos)
{
    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    AUDIO_DEBUG_LOG("GetCurrentCapturerChangeInfos: BT use permission: %{public}d", hasBTPermission);
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    AUDIO_DEBUG_LOG("GetCurrentCapturerChangeInfos: System use permission: %{public}d", hasSystemPermission);

    auto result = eventEntry_->GetCurrentCapturerChangeInfos(audioCapturerChangeInfos,
        hasBTPermission, hasSystemPermission);

    int32_t apiVersion = GetApiTargetVersion();
    AudioDeviceDescriptor::ClientInfo clientInfo { hasBTPermission, hasSystemPermission, apiVersion };

    for (auto &info : audioCapturerChangeInfos) {
        CHECK_AND_RETURN_RET_LOG(info != nullptr, ERR_MEMORY_ALLOC_FAILED, "nullptr");
        clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(AudioBundleManager::GetBundleName(),
            info->inputDeviceInfo.deviceType_, hasSystemPermission);
        info->SetClientInfo(clientInfo);
    }
    return result;
}

void AudioPolicyServer::RegisterClientDeathRecipient(const sptr<IRemoteObject> &object, DeathRecipientId id)
{
    AUDIO_DEBUG_LOG("Register clients death recipient!! RecipientId: %{public}d", id);
    std::lock_guard<std::mutex> lock(clientDiedListenerStateMutex_);
    CHECK_AND_RETURN_LOG(object != nullptr, "Client proxy obj NULL!!");

    pid_t pid = IPCSkeleton::GetCallingPid();
    pid_t uid = IPCSkeleton::GetCallingAppUid();
    if (id == TRACKER_CLIENT && std::find(clientDiedListenerState_.begin(), clientDiedListenerState_.end(), pid)
        != clientDiedListenerState_.end()) {
        AUDIO_INFO_LOG("Tracker has been registered for uid:%{public}d pid:%{public}d!", uid, pid);
        return;
    }
    sptr<AudioServerDeathRecipient> deathRecipient_ = new(std::nothrow) AudioServerDeathRecipient(pid, uid);
    if (deathRecipient_ != nullptr) {
        if (id == TRACKER_CLIENT) {
            deathRecipient_->SetNotifyCb(
                [this] (pid_t pid, pid_t uid) { this->RegisteredTrackerClientDied(pid, uid); });
        } else {
            AUDIO_PRERELEASE_LOGI("RegisteredStreamListenerClientDied register!!");
            deathRecipient_->SetNotifyCb(
                [this] (pid_t pid, pid_t uid) { this->RegisteredStreamListenerClientDied(pid, uid); });
        }
        bool result = object->AddDeathRecipient(deathRecipient_);
        if (result && id == TRACKER_CLIENT) {
            clientDiedListenerState_.push_back(pid);
        }
        if (!result) {
            AUDIO_WARNING_LOG("failed to add deathRecipient");
        }
    }
}

void AudioPolicyServer::RegisteredTrackerClientDied(pid_t pid, pid_t uid)
{
    AUDIO_INFO_LOG("RegisteredTrackerClient died: remove entry, pid %{public}d uid %{public}d", pid, uid);
    AudioBundleManager::RemoveBundleNameByUid(uid);
    AudioBundleManager::RemoveBundleInfoByUid(uid);
    AudioRouterSelectStrategy::GetInstance().OnAppDied(uid);
    {
        std::lock_guard<std::mutex> lock(clientDiedListenerStateMutex_);
        eventEntry_->RegisteredTrackerClientDied(uid, pid);

        auto filter = [&pid](int val) {
            return pid == val;
        };
        clientDiedListenerState_.erase(std::remove_if(clientDiedListenerState_.begin(), clientDiedListenerState_.end(),
            filter), clientDiedListenerState_.end());
    }

    // Keep mute-hint state and bypass decision consistent with stream cleanup after tracker death.
    coreService_->ReEvaluateVoipBypassByAppMuteHint();
}

void AudioPolicyServer::RegisteredStreamListenerClientDied(pid_t pid, pid_t uid)
{
    AUDIO_INFO_LOG("RegisteredStreamListenerClient died: remove entry, pid %{public}d uid %{public}d", pid, uid);
    AudioBundleManager::RemoveBundleNameByUid(uid);
    AudioBundleManager::RemoveBundleInfoByUid(uid);
    StandaloneModeManager::GetInstance().ResumeAllStandaloneApp(pid);
    AudioRouterSelectStrategy::GetInstance().OnAppDied(uid);
    if (pid == lastMicMuteSettingPid_) {
        // The last app with the non-persistent microphone setting died, restore the default non-persistent value
        AUDIO_INFO_LOG("Cliet died and reset non-persist mute state");
        audioMicrophoneDescriptor_.SetMicrophoneMute(false);
    }
    if (interruptService_ != nullptr) {
        StreamUsage streamUsage = interruptService_->GetAudioSessionStreamUsage(pid);
        int32_t zoneId = AudioZoneService::GetInstance().FindAudioZone(uid, streamUsage, OUTPUT_DEVICE);
        AUDIO_INFO_LOG("deactivate audio session for pid %{public}d, zoneId %{public}d", pid, zoneId);
        AudioZoneService::GetInstance().DeactivateAudioSession(zoneId, pid);
    }

    if (audioPolicyServerHandler_ != nullptr) {
        audioPolicyServerHandler_->RemoveAudioPolicyClientProxyMap(pid);
    }

    AudioZoneService::GetInstance().UnRegisterAudioZoneClient(pid);
    AudioZoneService::GetInstance().ReleaseAudioZoneByClientPid(pid);
}

int32_t AudioPolicyServer::ResumeStreamState()
{
    AUDIO_INFO_LOG("AVSession is not alive.");
    return streamCollector_.ResumeStreamState();
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::UpdateStreamState(int32_t clientUid,
    int32_t streamSetStateIn, int32_t streamUsageIn)
{
    StreamSetState streamSetState = static_cast<StreamSetState>(streamSetStateIn);
    StreamUsage streamUsage = static_cast<StreamUsage>(streamUsageIn);

    auto callerUid = IPCSkeleton::GetCallingAppUid();
    // This function can only be used by av_session
    CHECK_AND_RETURN_RET_LOG(callerUid == UID_AVSESSION_SERVICE, ERROR,
        "UpdateStreamState callerUid is error: not av_session");

    AUDIO_INFO_LOG("UpdateStreamState::uid:%{public}d streamSetState:%{public}d audioStreamUsage:%{public}d",
        clientUid, streamSetState, streamUsage);
    StreamSetState setState = StreamSetState::STREAM_PAUSE;
    switch (streamSetState) {
        case StreamSetState::STREAM_PAUSE:
            setState = StreamSetState::STREAM_PAUSE;
            break;
        case StreamSetState::STREAM_RESUME:
            setState = StreamSetState::STREAM_RESUME;
            break;
        case StreamSetState::STREAM_MUTE:
            setState = StreamSetState::STREAM_MUTE;
            break;
        case StreamSetState::STREAM_UNMUTE:
            setState = StreamSetState::STREAM_UNMUTE;
            break;
        default:
            AUDIO_INFO_LOG("UpdateStreamState::streamSetState value is error");
            break;
    }
    StreamSetStateEventInternal setStateEvent = {};
    setStateEvent.streamSetState = setState;
    setStateEvent.streamUsage = streamUsage;

    return streamCollector_.UpdateStreamState(clientUid, setStateEvent);
}

int32_t AudioPolicyServer::GetVolumeGroupInfos(const std::string &networkId, std::vector<sptr<VolumeGroupInfo>> &infos)
{
    bool ret = PermissionUtil::VerifySystemPermission();
    CHECK_AND_RETURN_RET_LOG(ret, ERR_PERMISSION_DENIED,
        "No system permission");

    infos = eventEntry_->GetVolumeGroupInfos();
    auto filter = [&networkId](const sptr<VolumeGroupInfo>& info) {
        return networkId != info->networkId_;
    };
    infos.erase(std::remove_if(infos.begin(), infos.end(), filter), infos.end());

    return SUCCESS;
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::GetNetworkIdByGroupId(int32_t groupId, std::string &networkId)
{
    auto volumeGroupInfos = eventEntry_->GetVolumeGroupInfos();

    auto filter = [&groupId](const sptr<VolumeGroupInfo> &info) {
        return groupId != info->volumeGroupId_;
    };
    volumeGroupInfos.erase(std::remove_if(volumeGroupInfos.begin(), volumeGroupInfos.end(), filter),
        volumeGroupInfos.end());
    if (volumeGroupInfos.size() > 0) {
        networkId = volumeGroupInfos[0]->networkId_;
        AUDIO_INFO_LOG("GetNetworkIdByGroupId: get networkId %{public}s.", networkId.c_str());
    } else {
        AUDIO_ERR_LOG("GetNetworkIdByGroupId: has no valid group");
        return ERROR;
    }

    return SUCCESS;
}

AudioPolicyServer::RemoteParameterCallback::RemoteParameterCallback(sptr<AudioPolicyServer> server)
{
    server_ = server;
}

void AudioPolicyServer::RemoteParameterCallback::OnAudioParameterChange(const std::string networkId,
    const AudioParamKey key, const std::string &condition, const std::string &value)
{
    AUDIO_INFO_LOG("key:%{public}d, condition:%{public}s, value:%{public}s",
        key, condition.c_str(), value.c_str());
    CHECK_AND_RETURN_LOG(server_ != nullptr, "AudioPolicyServer is nullptr");
    switch (key) {
        case VOLUME:
            VolumeOnChange(networkId, condition);
            break;
        case INTERRUPT:
            InterruptOnChange(networkId, condition);
            break;
        case PARAM_KEY_STATE:
            StateOnChange(networkId, condition, value);
            break;
        default:
            AUDIO_DEBUG_LOG("[AudioPolicyServer]: No processing");
            break;
    }
}

void AudioPolicyServer::RemoteParameterCallback::OnHdiRouteStateChange(const std::string &networkId, bool enable)
{
    server_->eventEntry_->NotifyRemoteRouteStateChange(networkId, DEVICE_TYPE_SPEAKER, enable);
}

void AudioPolicyServer::RemoteParameterCallback::VolumeOnChange(const std::string networkId,
    const std::string &condition)
{
    VolumeEvent volumeEvent;
    volumeEvent.networkId = networkId;
    char eventDes[EVENT_DES_SIZE];
    if (sscanf_s(condition.c_str(), "%[^;];AUDIO_STREAM_TYPE=%d;VOLUME_LEVEL=%d;IS_UPDATEUI=%d;VOLUME_GROUP_ID=%d;",
        eventDes, EVENT_DES_SIZE, &(volumeEvent.volumeType), &(volumeEvent.volume), &(volumeEvent.updateUi),
        &(volumeEvent.volumeGroupId)) < PARAMS_VOLUME_NUM) {
        AUDIO_ERR_LOG("[VolumeOnChange]: Failed parse condition");
        return;
    }

    volumeEvent.updateUi = false;
    CHECK_AND_RETURN_LOG(server_->audioPolicyServerHandler_ != nullptr, "audioPolicyServerHandler_ is nullptr");
    server_->audioPolicyServerHandler_->SendVolumeKeyEventCallback(volumeEvent);
}

void AudioPolicyServer::RemoteParameterCallback::InterruptOnChange(const std::string networkId,
    const std::string &condition)
{
    AUDIO_INFO_LOG("InterruptOnChange : networkId: %{public}s, condition: %{public}s.", networkId.c_str(),
        condition.c_str());
    char eventDes[EVENT_DES_SIZE];
    InterruptType type = INTERRUPT_TYPE_BEGIN;
    InterruptForceType forceType = INTERRUPT_SHARE;
    InterruptHint hint = INTERRUPT_HINT_NONE;
    int32_t audioCategory = 0;

    int ret = sscanf_s(condition.c_str(), "%[^;];EVENT_TYPE=%d;FORCE_TYPE=%d;HINT_TYPE=%d;AUDIOCATEGORY=%d;",
        eventDes, EVENT_DES_SIZE, &type, &forceType, &hint, &audioCategory);
    CHECK_AND_RETURN_LOG(ret >= PARAMS_INTERRUPT_NUM, "[InterruptOnChange]: Failed parse condition");

    std::set<int32_t> sessionIdMedia = AudioStreamCollector::GetAudioStreamCollector().
        GetSessionIdsOnRemoteDeviceByStreamUsage(StreamUsage::STREAM_USAGE_MUSIC);
    std::set<int32_t> sessionIdMovie = AudioStreamCollector::GetAudioStreamCollector().
        GetSessionIdsOnRemoteDeviceByStreamUsage(StreamUsage::STREAM_USAGE_MOVIE);
    std::set<int32_t> sessionIdGame = AudioStreamCollector::GetAudioStreamCollector().
        GetSessionIdsOnRemoteDeviceByStreamUsage(StreamUsage::STREAM_USAGE_GAME);
    std::set<int32_t> sessionIdAudioBook = AudioStreamCollector::GetAudioStreamCollector().
        GetSessionIdsOnRemoteDeviceByStreamUsage(StreamUsage::STREAM_USAGE_AUDIOBOOK);
    std::set<int32_t> sessionIds = {};
    sessionIds.insert(sessionIdMedia.begin(), sessionIdMedia.end());
    sessionIds.insert(sessionIdMovie.begin(), sessionIdMovie.end());
    sessionIds.insert(sessionIdGame.begin(), sessionIdGame.end());
    sessionIds.insert(sessionIdAudioBook.begin(), sessionIdAudioBook.end());

    const std::set<StreamUsage> streamUsageSet = {
        StreamUsage::STREAM_USAGE_MUSIC,
        StreamUsage::STREAM_USAGE_MOVIE,
        StreamUsage::STREAM_USAGE_GAME,
        StreamUsage::STREAM_USAGE_AUDIOBOOK};

    InterruptEventInternal interruptEvent {type, forceType, hint, 0.2f};
    if (server_ != nullptr) {
        std::set<int32_t> fakeSessionIds = server_->GetStreamIdsForAudioSessionByStreamUsage(0, streamUsageSet);
        sessionIds.insert(fakeSessionIds.begin(), fakeSessionIds.end());
        server_->ProcessRemoteInterrupt(sessionIds, interruptEvent);
    }
}

void AudioPolicyServer::RemoteParameterCallback::StateOnChange(const std::string networkId,
    const std::string &condition, const std::string &value)
{
    char eventDes[EVENT_DES_SIZE];
    char contentDes[ADAPTER_STATE_CONTENT_DES_SIZE];
    int ret = sscanf_s(condition.c_str(), "%[^;];%s", eventDes, EVENT_DES_SIZE, contentDes,
        ADAPTER_STATE_CONTENT_DES_SIZE);
    CHECK_AND_RETURN_LOG(ret >= PARAMS_RENDER_STATE_NUM, "StateOnChange: Failed parse condition");
    CHECK_AND_RETURN_LOG(strcmp(eventDes, "ERR_EVENT") == 0,
        "StateOnChange: Event %{public}s is not supported.", eventDes);

    std::string devTypeKey = "DEVICE_TYPE=";
    std::string contentDesStr = std::string(contentDes);
    auto devTypeKeyPos =  contentDesStr.find(devTypeKey);
    CHECK_AND_RETURN_LOG(devTypeKeyPos != std::string::npos,
        "StateOnChange: Not find daudio device type info, contentDes %{public}s.", contentDesStr.c_str());
    size_t devTypeValPos = devTypeKeyPos + devTypeKey.length();
    CHECK_AND_RETURN_LOG(devTypeValPos < contentDesStr.length(),
        "StateOnChange: Not find daudio device type value, contentDes %{public}s.", contentDesStr.c_str());

    if (contentDesStr[devTypeValPos] == DAUDIO_DEV_TYPE_SPK) {
        server_->coreService_->NotifyRemoteRenderState(networkId, contentDesStr, value);
    } else if (contentDesStr[devTypeValPos] == DAUDIO_DEV_TYPE_MIC) {
        AUDIO_INFO_LOG("StateOnChange: ERR_EVENT of DAUDIO_DEV_TYPE_MIC.");
    } else {
        AUDIO_ERR_LOG("StateOnChange: Device type is not supported, contentDes %{public}s.", contentDesStr.c_str());
    }
}

void AudioPolicyServer::PerStateChangeCbCustomizeCallback::PermStateChangeCallback(
    Security::AccessToken::PermStateChangeInfo &result)
{
    ready_ = true;
    Security::AccessToken::HapTokenInfo hapTokenInfo;
    int32_t res = Security::AccessToken::AccessTokenKit::GetHapTokenInfo(result.tokenID, hapTokenInfo);
    if (res < 0) {
        AUDIO_ERR_LOG("Call GetHapTokenInfo fail.");
    }

    bool targetMuteState = (result.permStateChangeType > 0) ? false : true;
    int32_t appUid = AudioBundleManager::GetUidByBundleName(hapTokenInfo.bundleName, hapTokenInfo.userID);
    if (appUid < 0) {
        AUDIO_ERR_LOG("fail to get uid.");
    } else {
        int32_t streamSet = server_->audioPolicyService_.SetSourceOutputStreamMute(appUid, targetMuteState);
        if (streamSet > 0) {
            UpdateMicPrivacyByCapturerState(targetMuteState, result.tokenID, appUid);
        }
        std::vector<uint32_t> sessionIDSet = server_->streamCollector_.GetAllCapturerSessionIDForUID(appUid);
        for (const auto &sessionID : sessionIDSet) {
            AudioServerProxy::GetInstance().SetLatestMuteState(sessionID, targetMuteState);
        }
    }
}

void AudioPolicyServer::PerStateChangeCbCustomizeCallback::UpdateMicPrivacyByCapturerState(
    bool targetMuteState, uint32_t targetTokenId, int32_t appUid)
{
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerChangeInfos;
    server_->audioPolicyService_.GetCurrentCapturerChangeInfos(capturerChangeInfos, true, true);
    for (auto &info : capturerChangeInfos) {
        if (info->appTokenId == targetTokenId && info->capturerState == CAPTURER_RUNNING) {
            AUDIO_INFO_LOG("update using mic %{public}d for uid: %{public}d because permission changed",
                targetMuteState, appUid);
            bool res = true;
            if (targetMuteState) {
                res = RecordPrivacyManager::GetInstance().StopUsingMicrophone(targetTokenId);
            } else {
                res = RecordPrivacyManager::GetInstance().StartUsingMicrophone(targetTokenId);
            }
            if (!res) {
                AUDIO_ERR_LOG("update using permission failed for tokenId %{public}u", targetTokenId);
            }
        }
    }
}

void AudioPolicyServer::RegisterParamCallback()
{
    AUDIO_INFO_LOG("RegisterParamCallback");
    remoteParameterCallback_ = std::make_shared<RemoteParameterCallback>(this);
    audioPolicyService_.SetParameterCallback(remoteParameterCallback_);
    // regiest policy provider in audio server
    audioPolicyService_.RegiestPolicy();
    eventEntry_->RegistCoreService();
}

void AudioPolicyServer::RegisterBluetoothListener()
{
    AUDIO_INFO_LOG("OnAddSystemAbility bluetooth service start");
    coreService_->RegisterBluetoothListener();
}

void AudioPolicyServer::SubscribeAccessibilityConfigObserver()
{
    AUDIO_INFO_LOG("SubscribeAccessibilityConfigObserver");
    audioPolicyService_.SubscribeAccessibilityConfigObserver();
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::SetSystemSoundUri(const std::string &key, const std::string &uri)
{
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("GetVolumeGroupInfos: No system permission");
        return ERR_PERMISSION_DENIED;
    }
    AUDIO_INFO_LOG("key: %{public}s, uri: %{public}s", key.c_str(), uri.c_str());
    return audioPolicyManager_.SetSystemSoundUri(key, uri);
}

int32_t AudioPolicyServer::GetSystemSoundUri(const std::string &key, std::string &uri)
{
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("GetVolumeGroupInfos: No system permission");
        uri = "";
        return ERR_PERMISSION_DENIED;
    }
    AUDIO_INFO_LOG("key: %{public}s", key.c_str());
    uri = audioPolicyManager_.GetSystemSoundUri(key);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetSystemSoundPath(const int32_t systemSoundType, std::string &path)
{
    AUDIO_INFO_LOG("systemSoundType: %{public}d", systemSoundType);
    std::string fileName = "";
    switch (systemSoundType) {
        case PHOTO_SHUTTER:
            fileName = PHOTO_SHUTTER_FILE;
            break;
        case VIDEO_RECORDING_START:
            fileName = VIDEO_RECORDING_START_FILE;
            break;
        case VIDEO_RECORDING_END:
            fileName = VIDEO_RECORDING_END_FILE;
            break;
        default:
            AUDIO_ERR_LOG("Invalid systemSoundType: %{public}d", systemSoundType);
            path = "";
            return SUCCESS;
    }

#ifdef USE_CONFIG_POLICY
    char buf[MAX_PATH_LEN];
    char *filePath = GetOneCfgFile(SYSTEM_SOUND_PATH.c_str(), buf, MAX_PATH_LEN);
#else
    const char *filePath = SYSTEM_SOUND_DEFAULT_PATH.c_str();
#endif
    CHECK_AND_RETURN_RET_LOG(filePath != nullptr && *filePath != '\0', ERROR, "invalid path!");

    path = filePath + fileName;
    AUDIO_INFO_LOG("The system sound path is [%{public}s]", path.c_str());
    return SUCCESS;
}

// LCOV_EXCL_STOP

int32_t AudioPolicyServer::GetMinStreamVolume(float &volume)
{
    volume = audioPolicyManager_.GetMinStreamVolume();
    return SUCCESS;
}

int32_t AudioPolicyServer::GetMaxStreamVolume(float &volume)
{
    volume = audioPolicyManager_.GetMaxStreamVolume();
    return SUCCESS;
}

int32_t AudioPolicyServer::GetMaxRendererInstances(int32_t &ret)
{
    AUDIO_INFO_LOG("GetMaxRendererInstances");
    int32_t retryCount = 20; // 20 * 200000us = 4s, wait up to 4s
    while (!isFirstAudioServiceStart_) {
        retryCount--;
        if (retryCount > 0) {
            AUDIO_WARNING_LOG("Audio server is not start");
            usleep(200000); // Wait 200000us when audio server is not started
        } else {
            break;
        }
    }
    ret = audioPolicyService_.GetMaxRendererInstances();
    return SUCCESS;
}

int32_t AudioPolicyServer::IsSupportInnerCaptureOffload(bool &ret)
{
    ret = audioPolicyService_.IsSupportInnerCaptureOffload();
    return SUCCESS;
}

void AudioPolicyServer::RegisterDataObserver()
{
    audioPolicyService_.RegisterDataObserver();
}

int32_t AudioPolicyServer::QueryEffectSceneMode(SupportedEffectConfig &supportedEffectConfig)
{
    audioPolicyService_.QueryEffectManagerSceneMode(supportedEffectConfig);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetHardwareOutputSamplingRate(const std::shared_ptr<AudioDeviceDescriptor> &desc,
    int32_t &ret)
{
    MapExternalToInternalDeviceType(*desc);
    ret = audioPolicyService_.GetHardwareOutputSamplingRate(desc);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetRealStreamInfoByDevice(const std::shared_ptr<AudioDeviceDescriptor> &device,
    int32_t uid, AudioStreamInfo &streamInfo, bool &hasStream)
{
    hasStream = false;
    streamInfo = {};
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
        "No system permission");
    CHECK_AND_RETURN_RET_LOG(device != nullptr && uid >= -1, ERR_INVALID_PARAM, "Invalid query parameters");
    CHECK_AND_RETURN_RET_LOG(device->deviceRole_ == OUTPUT_DEVICE, ERR_INVALID_PARAM, "Not an output device");
    CHECK_AND_RETURN_RET_LOG(eventEntry_ != nullptr, ERR_OPERATION_FAILED, "Event entry is null");
    return eventEntry_->GetRealStreamInfoByDevice(device, uid, streamInfo, hasStream);
}

int32_t AudioPolicyServer::GetAudioCapturerMicrophoneDescriptors(int32_t sessionId,
    vector<sptr<MicrophoneDescriptor>> &micDescs)
{
    micDescs = coreService_->GetAudioCapturerMicrophoneDescriptors(sessionId);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetAvailableMicrophones(std::vector<sptr<MicrophoneDescriptor>> &retMicList)
{
    retMicList = eventEntry_->GetAvailableMicrophones();
    return SUCCESS;
}

int32_t AudioPolicyServer::GetAudioDebugInfo(uint32_t sessionId,
    std::shared_ptr<AudioDebugInfo> &audioDebugInfo)
{
    CHECK_AND_RETURN_RET_LOG(eventEntry_ != nullptr, ERR_NULL_POINTER, "eventEntry_ is nullptr");
    auto callingUid = IPCSkeleton::GetCallingAppUid();
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission() ||
        coreService_->IsStreamBelongToUid(callingUid, sessionId), ERR_PERMISSION_DENIED,
        "GetAudioDebugInfo denied, sessionId:%{public}u, callingUid:%{public}d", sessionId, callingUid);
    if (!audioDebugInfo) {
        audioDebugInfo = std::make_shared<AudioDebugInfo>();
    }
    int32_t ret = eventEntry_->GetAudioDebugInfoBySessionId(sessionId, *audioDebugInfo);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret,
        "GetPipeDebugInfo failed, sessionId:%{public}u, ret:%{public}d", sessionId, ret);
    if (interruptService_ != nullptr) {
        interruptService_->GetFocusDebugInfoByStreamId(sessionId, *audioDebugInfo);
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::GetSessionDebugInfo(std::shared_ptr<AudioSessionDebugInfo> &sessionDebugInfo)
{
    CHECK_AND_RETURN_RET_LOG(interruptService_ != nullptr, ERR_NULL_POINTER, "interruptService_ is nullptr");
    auto sessionDebugInfoValue = std::make_shared<AudioSessionDebugInfo>();
    int32_t ret = interruptService_->GetSessionDebugInfo(IPCSkeleton::GetCallingPid(), *sessionDebugInfoValue);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "GetSessionDebugInfo failed, ret:%{public}d", ret);
    sessionDebugInfo = sessionDebugInfoValue;
    return SUCCESS;
}

int32_t AudioPolicyServer::SetDeviceAbsVolumeSupported(const std::string &macAddress, bool support,
    int32_t volume)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_BLUETOOTH_SA) {
        AUDIO_ERR_LOG("SetDeviceAbsVolumeSupported: Error caller uid: %{public}d", callerUid);
        return ERROR;
    }
    return audioVolumeManager_.SetDeviceAbsVolumeSupported(macAddress, support, volume);
}

int32_t AudioPolicyServer::SetA2dpDeviceVolume(const std::string &macAddress, int32_t volume,
    bool updateUi)
{
    VolumeEvent volumeEvent;
    volumeEvent.previousVolume = audioVolumeManager_.GetSystemVolumeLevelInterface(STREAM_MUSIC, 0);
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_BLUETOOTH_SA) {
        AUDIO_ERR_LOG("SetA2dpDeviceVolume: Error caller uid: %{public}d", callerUid);
        return ERROR;
    }

    AudioStreamType streamInFocus = AudioStreamType::STREAM_MUSIC; // use STREAM_MUSIC as default stream type

    if (!audioVolumeManager_.IsVolumeLevelValid(streamInFocus, volume)) {
        return ERR_NOT_SUPPORTED;
    }
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    VolumeScale buffedVolume = volume;
    int32_t ret = audioVolumeManager_.SetA2dpDeviceVolume(macAddress, buffedVolume);

    volumeEvent.volumeType = streamInFocus;
    volumeEvent.volume = volume;

    int32_t volumeLevelMax = -1;
    GetMaxVolumeLevel(static_cast<int32_t>(streamInFocus), volumeLevelMax);
    volumeEvent.volumeDegree = VolumeUtils::VolumeLevelToDegree(volume, volumeLevelMax);
    volumeEvent.updateUi = updateUi;
    volumeEvent.volumeGroupId = 0;
    volumeEvent.networkId = LOCAL_NETWORK_ID;
    volumeEvent.deviceType = audioActiveDevice_.GetCurrentOutputDeviceType();
    if (ret == SUCCESS && audioPolicyServerHandler_ != nullptr &&
        audioActiveDevice_.GetCurrentOutputDeviceType() == DEVICE_TYPE_BLUETOOTH_A2DP) {
        audioPolicyServerHandler_->SendVolumeKeyEventCallback(volumeEvent);
        audioPolicyServerHandler_->SendVolumeDegreeEventCallback(volumeEvent);
    }
    return ret;
}

int32_t AudioPolicyServer::SetNearlinkDeviceVolume(const std::string &macAddress, int32_t streamTypeIn,
    int32_t volume, bool updateUi)
{
    AudioStreamType streamType = static_cast<AudioStreamType>(streamTypeIn);
    std::vector<uid_t> allowedUids = { UID_NEARLINK_SA };
    bool ret = PermissionUtil::CheckCallingUidPermission(allowedUids);
    CHECK_AND_RETURN_RET_LOG(ret, ERR_PERMISSION_DENIED, "Uid Check Failed");

    CHECK_AND_RETURN_RET_LOG(audioVolumeManager_.IsVolumeLevelValid(streamType, volume), ERR_NOT_SUPPORTED,
        "Error volume level: %{public}d", volume);

    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    if (streamType == STREAM_MUSIC) {
        VolumeScale buffedVolume = volume;
        int32_t result = audioVolumeManager_.SetNearlinkDeviceVolume(macAddress, streamType, buffedVolume);
        CHECK_AND_RETURN_RET_LOG(result == SUCCESS, result, "Set volume failed");

        VolumeEvent volumeEvent = VolumeEvent(streamType, volume, updateUi);
        int32_t volumeLevelMax = -1;
        GetMaxVolumeLevel(streamTypeIn, volumeLevelMax);
        volumeEvent.volumeDegree = VolumeUtils::VolumeLevelToDegree(volume, volumeLevelMax);
        volumeEvent.deviceType = audioActiveDevice_.GetCurrentOutputDeviceType();

        CHECK_AND_RETURN_RET_LOG(audioPolicyServerHandler_ != nullptr, ERROR, "audioPolicyServerHandler_ is nullptr");
        if (audioActiveDevice_.GetCurrentOutputDeviceType() == DEVICE_TYPE_NEARLINK) {
            audioPolicyServerHandler_->SendVolumeKeyEventCallback(volumeEvent);
            audioPolicyServerHandler_->SendVolumeDegreeEventCallback(volumeEvent);
        }
    } else {
        return SetSystemVolumeLevelWithDeviceInternal(streamType, volume, updateUi, DEVICE_TYPE_NEARLINK);
    }

    return SUCCESS;
}

int32_t AudioPolicyServer::SetSleVoiceStatusFlag(bool isSleVoiceStatus)
{
    std::vector<uid_t> allowedUids = { UID_NEARLINK_SA };
    bool ret = PermissionUtil::CheckCallingUidPermission(allowedUids);
    CHECK_AND_RETURN_RET_LOG(ret, ERR_PERMISSION_DENIED, "Uid Check Failed");
    sleVoiceFlagFromNearlink_ = isSleVoiceStatus;
    return audioVolumeManager_.SetSleVoiceStatusFlag(isSleVoiceStatus);
}

int32_t AudioPolicyServer::DisableVolumeLimitWhenVoiceCall(bool disableVolumeLimit)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED,
        "DisableVolumeLimitWhenVoiceCall permission denied");
    return audioVolumeManager_.DisableVolumeLimitWhenVoiceCall(disableVolumeLimit);
}

int32_t AudioPolicyServer::GetSelectedInputDevice(std::shared_ptr<AudioDeviceDescriptor> &audioDeviceDescriptor)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    audioDeviceDescriptor = eventEntry_->GetSelectedInputDeviceByUid(callerUid);
    CHECK_AND_RETURN_RET_LOG(audioDeviceDescriptor != nullptr, SUCCESS, "audioDeviceDescriptor is nullptr");
    audioPolicyUtils_.UpdateDisplayName(audioDeviceDescriptor);
    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescs = { audioDeviceDescriptor };
    int32_t apiVersion = CheckAndGetApiVersion(deviceDescs, hasSystemPermission);
    AudioDeviceDescriptor::ClientInfo clientInfo { hasBTPermission, hasSystemPermission, apiVersion };
    clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(AudioBundleManager::GetBundleName(),
        audioDeviceDescriptor->deviceType_, hasSystemPermission);
    audioDeviceDescriptor->SetClientInfo(clientInfo);
    return SUCCESS;
}

int32_t AudioPolicyServer::ClearSelectedInputDevice()
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    eventEntry_->ClearSelectedInputDeviceByUid(callerUid);
    return SUCCESS;
}

int32_t AudioPolicyServer::PreferBluetoothAndNearlinkRecord(uint32_t category)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    return eventEntry_->PreferBluetoothAndNearlinkRecordByUid(callerUid,
        static_cast<BluetoothAndNearlinkPreferredRecordCategory>(category));
}

int32_t AudioPolicyServer::GetPreferBluetoothAndNearlinkRecord(uint32_t &category)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    auto preferCategory = eventEntry_->GetPreferBluetoothAndNearlinkRecordByUid(callerUid);
    category = static_cast<uint32_t>(preferCategory);
    return SUCCESS;
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioPolicyServer::GetAvailableDevicesInner(AudioDeviceUsage usage)
{
#ifdef MULTI_USER_ZONE
    return AudioZoneService::GetInstance().GetAvailableDevices(usage, IPCSkeleton::GetCallingAppUid());
#else
    return coreService_->GetAvailableDevices(usage);
#endif
}

bool AudioPolicyServer::VerifyUsageForAvailableDevices(AudioDeviceUsage usage)
{
    switch (usage) {
        case MEDIA_OUTPUT_DEVICES:
        case MEDIA_INPUT_DEVICES:
        case ALL_MEDIA_DEVICES:
        case CALL_OUTPUT_DEVICES:
        case CALL_INPUT_DEVICES:
        case ALL_CALL_DEVICES:
        case D_ALL_DEVICES:
            return true;
        default:
            return false;
    }
}

int32_t AudioPolicyServer::GetAvailableDevices(int32_t usageIn,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs)
{
    AudioDeviceUsage usage = static_cast<AudioDeviceUsage>(usageIn);
    CHECK_AND_RETURN_RET_LOG(VerifyUsageForAvailableDevices(usage), ERR_INVALID_PARAM,
        "Invalid device usage:%{public}d", usage);
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();

    descs = GetAvailableDevicesInner(usage);
#ifdef MULTI_BUS_ENABLE
    if (!hasSystemPermission) {
        AudioPolicyUtils::GetInstance().FilterSystemDevices(descs);
    }
#endif
    AudioPolicyUtils::GetInstance().FilterDevicesByTokenId(descs);
    audioPolicyService_.SyncInputDeviceScoId(descs);
    AudioDeviceDescriptor::MapInputDeviceType(descs);

    if (!hasSystemPermission) {
        for (auto &desc : descs) {
            SanitizeDescForNonSystemApp(desc);
        }
    }

    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    if (!hasBTPermission) {
        audioPolicyService_.UpdateDescWhenNoBTPermission(descs);
    }

    int32_t apiVersion = CheckAndGetApiVersion(descs, hasSystemPermission);
    AudioDeviceDescriptor::ClientInfo clientInfo { hasBTPermission, hasSystemPermission, apiVersion };
    for (auto &desc : descs) {
        CHECK_AND_RETURN_RET_LOG(desc, ERR_MEMORY_ALLOC_FAILED, "nullptr");
        clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(AudioBundleManager::GetBundleName(),
            desc->deviceType_, hasSystemPermission);
        desc->descriptorType_ = AudioDeviceDescriptor::AUDIO_DEVICE_DESCRIPTOR;
        desc->SetClientInfo(clientInfo);
    }

    return SUCCESS;
}

int32_t AudioPolicyServer::SetAvailableDeviceChangeCallback(int32_t /*clientId*/, int32_t usageIn,
    const sptr<IRemoteObject> &object)
{
    AudioDeviceUsage usage = static_cast<AudioDeviceUsage>(usageIn);
    CHECK_AND_RETURN_RET_LOG(object != nullptr, ERR_INVALID_PARAM,
        "SetAvailableDeviceChangeCallback set listener object is nullptr");
    CHECK_AND_RETURN_RET_LOG(VerifyUsageForAvailableDevices(usage), ERR_INVALID_PARAM,
        "Invalid AudioDeviceUsage");

    int32_t clientPid = IPCSkeleton::GetCallingPid();
    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    bool isCarDistributedEngine = (IPCSkeleton::GetCallingAppUid() == UID_CAR_DISTRIBUTED_ENGINE_SA);
    return audioPolicyService_.SetAvailableDeviceChangeCallback(clientPid, usage, object, hasBTPermission,
        isCarDistributedEngine);
}

int32_t AudioPolicyServer::UnsetAvailableDeviceChangeCallback(int32_t /*clientId*/, int32_t usageIn)
{
    AudioDeviceUsage usage = static_cast<AudioDeviceUsage>(usageIn);
    int32_t clientPid = IPCSkeleton::GetCallingPid();
    AUDIO_INFO_LOG("Start");
    if (audioPolicyServerHandler_ != nullptr) {
        audioPolicyServerHandler_->RemoveAvailableDeviceChangeMap(clientPid, usage);
    }
    return SUCCESS;
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::ConfigDistributedRoutingRole(
    const std::shared_ptr<AudioDeviceDescriptor> &descriptor, int32_t typeIn)
{
    CastType type = static_cast<CastType>(typeIn);
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("No system permission");
        return ERR_PERMISSION_DENIED;
    }
    std::lock_guard<std::mutex> lock(descLock_);
    coreService_->ConfigDistributedRoutingRole(descriptor, type);
    OnDistributedRoutingRoleChange(descriptor, type);
    return SUCCESS;
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::SetDistributedRoutingRoleCallback(const sptr<IRemoteObject> &object)
{
    CHECK_AND_RETURN_RET_LOG(object != nullptr, ERR_INVALID_PARAM,
        "SetDistributedRoutingRoleCallback set listener object is nullptr");
    int32_t clientPid = IPCSkeleton::GetCallingPid();
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    sptr<IStandardAudioRoutingManagerListener> listener = iface_cast<IStandardAudioRoutingManagerListener>(object);
    if (listener != nullptr && audioPolicyServerHandler_ != nullptr) {
        audioPolicyServerHandler_->AddDistributedRoutingRoleChangeCbsMap(clientPid, listener);
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::UnsetDistributedRoutingRoleCallback()
{
    int32_t clientPid = IPCSkeleton::GetCallingPid();
    AUDIO_INFO_LOG("Entered %{public}s", __func__);
    if (audioPolicyServerHandler_ != nullptr) {
        return audioPolicyServerHandler_->RemoveDistributedRoutingRoleChangeCbsMap(clientPid);
    }
    return SUCCESS;
}

void AudioPolicyServer::OnDistributedRoutingRoleChange(const std::shared_ptr<AudioDeviceDescriptor> descriptor,
    const CastType type)
{
    CHECK_AND_RETURN_LOG(audioPolicyServerHandler_ != nullptr, "audioPolicyServerHandler_ is nullptr");
    audioPolicyServerHandler_->SendDistributedRoutingRoleChange(descriptor, type);
}

void AudioPolicyServer::RegisterPowerStateListener()
{
    if (powerStateListener_ == nullptr) {
        powerStateListener_ = new (std::nothrow) PowerStateListener(this);
    }

    if (powerStateListener_ == nullptr) {
        AUDIO_ERR_LOG("create power state listener failed");
        return;
    }

    auto& powerMgrClient = OHOS::PowerMgr::PowerMgrClient::GetInstance();
    WatchTimeout guard("powerMgrClient.RegisterSyncSleepCallback:RegisterPowerStateListener");
    bool ret = powerMgrClient.RegisterSyncSleepCallback(powerStateListener_, SleepPriority::HIGH);
    guard.CheckCurrTimeout();
    if (!ret) {
        AUDIO_ERR_LOG("register sync sleep callback failed");
    } else {
        AUDIO_INFO_LOG("register sync sleep callback success");
    }
}

void AudioPolicyServer::UnRegisterPowerStateListener()
{
    if (powerStateListener_ == nullptr) {
        AUDIO_ERR_LOG("power state listener is null");
        return;
    }

    auto& powerMgrClient = OHOS::PowerMgr::PowerMgrClient::GetInstance();
    WatchTimeout guard("powerMgrClient.UnRegisterSyncSleepCallback:UnRegisterPowerStateListener");
    bool ret = powerMgrClient.UnRegisterSyncSleepCallback(powerStateListener_);
    guard.CheckCurrTimeout();
    if (!ret) {
        AUDIO_WARNING_LOG("unregister sync sleep callback failed");
    } else {
        powerStateListener_ = nullptr;
        AUDIO_INFO_LOG("unregister sync sleep callback success");
    }
}

void AudioPolicyServer::RegisterAppStateListener()
{
    AUDIO_INFO_LOG("OnAddSystemAbility app manager service start");
    if (appStateListener_ == nullptr) {
        appStateListener_ = new(std::nothrow) AppStateListener();
    }

    if (appStateListener_ == nullptr) {
        AUDIO_ERR_LOG("create app state listener failed");
        return;
    }

    appStateListener_->SetInterruptService(interruptService_);

    if (appManager_.RegisterAppStateCallback(appStateListener_) != AppExecFwk::AppMgrResultCode::RESULT_OK) {
        AUDIO_ERR_LOG("register app state callback failed");
    }
}

void AudioPolicyServer::RegisterAppStateObserver()
{
    if (appStateObserver_ != nullptr) {
        AUDIO_INFO_LOG("appStateObserver has been registered");
        return;
    }
    appStateObserver_ = sptr<AppStateObserver>(new (std::nothrow) AppStateObserver());
    if (appStateObserver_ == nullptr) {
        AUDIO_ERR_LOG("get appStateObserver failed");
        return;
    }
    int32_t result = appManager_.RegisterApplicationStateObserver(appStateObserver_);
    if (result != 0) {
        AUDIO_ERR_LOG("RegisterApplicationStateObserver failed result = %{public}d", result);
        appStateObserver_ = nullptr;
        return;
    }
}

void AudioPolicyServer::RegisterSyncHibernateListener()
{
    if (syncHibernateListener_ == nullptr) {
        syncHibernateListener_ = new (std::nothrow) SyncHibernateListener(this);
    }

    if (syncHibernateListener_ == nullptr) {
        AUDIO_ERR_LOG("create sync hibernate listener failed");
        return;
    }

    auto& powerMgrClient = OHOS::PowerMgr::PowerMgrClient::GetInstance();
    WatchTimeout guard("powerMgrClient.RegisterSyncHibernateCallback:RegisterSyncHibernateListener");
    bool ret = powerMgrClient.RegisterSyncHibernateCallback(syncHibernateListener_);
    guard.CheckCurrTimeout();
    if (!ret) {
        AUDIO_ERR_LOG("register sync hibernate callback failed");
    } else {
        AUDIO_INFO_LOG("register sync hibernate callback success");
    }
}

void AudioPolicyServer::UnRegisterSyncHibernateListener()
{
    if (syncHibernateListener_ == nullptr) {
        AUDIO_ERR_LOG("sync hibernate listener is null");
        return;
    }

    auto& powerMgrClient = OHOS::PowerMgr::PowerMgrClient::GetInstance();
    WatchTimeout guard("powerMgrClient.UnRegisterSyncHibernateCallback:UnRegisterSyncHibernateListener");
    bool ret = powerMgrClient.UnRegisterSyncHibernateCallback(syncHibernateListener_);
    guard.CheckCurrTimeout();
    if (!ret) {
        AUDIO_WARNING_LOG("unregister sync hibernate callback failed");
    } else {
        syncHibernateListener_ = nullptr;
        AUDIO_INFO_LOG("unregister sync hibernate callback success");
    }
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::IsSpatializationEnabled(bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        ret = false;
        return ERR_PERMISSION_DENIED;
    }
    ret = audioSpatializationService_.IsSpatializationEnabled();
    return SUCCESS;
}

int32_t AudioPolicyServer::IsSpatializationEnabled(const std::string &address, bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        ret = false;
        return ERR_PERMISSION_DENIED;
    }
    ret = audioSpatializationService_.IsSpatializationEnabled(address);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsSpatializationEnabledForCurrentDevice(bool &ret)
{
    ret = audioSpatializationService_.IsSpatializationEnabledForCurrentDevice();
    return SUCCESS;
}

int32_t AudioPolicyServer::SetSpatializationEnabled(bool enable)
{
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    return audioSpatializationService_.SetSpatializationEnabled(enable);
}

int32_t AudioPolicyServer::SetSpatializationEnabled(const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice,
    bool enable)
{
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    return audioSpatializationService_.SetSpatializationEnabled(selectedAudioDevice, enable);
}

int32_t AudioPolicyServer::IsHeadTrackingEnabled(bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    ret = audioSpatializationService_.IsHeadTrackingEnabled();
    return SUCCESS;
}

int32_t AudioPolicyServer::IsHeadTrackingEnabled(const std::string &address, bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    ret = audioSpatializationService_.IsHeadTrackingEnabled(address);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetHeadTrackingEnabled(bool enable)
{
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    return audioSpatializationService_.SetHeadTrackingEnabled(enable);
}

int32_t AudioPolicyServer::SetHeadTrackingEnabled(const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice,
    bool enable)
{
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    return audioSpatializationService_.SetHeadTrackingEnabled(selectedAudioDevice, enable);
}

int32_t AudioPolicyServer::IsAdaptiveSpatialRenderingEnabled(const std::string &address, bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    ret = audioSpatializationService_.IsAdaptiveSpatialRenderingEnabled(address);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetAdaptiveSpatialRenderingEnabled(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, const bool enable)
{
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    return audioSpatializationService_.SetAdaptiveSpatialRenderingEnabled(selectedAudioDevice, enable);
}

int32_t AudioPolicyServer::GetCurrentSpatialAudioSourceType(int32_t &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    ret = audioSpatializationService_.GetCurrentSpatialAudioSourceType();
    return SUCCESS;
}

int32_t AudioPolicyServer::IsPersonalizedSpatializationEnabled(const std::string &address, bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    ret = audioSpatializationService_.IsPersonalizedSpatializationEnabled(address);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetPersonalizedSpatializationEnabled(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, const bool enable)
{
    CHECK_AND_RETURN_RET_LOG(selectedAudioDevice != nullptr, ERR_INVALID_PARAM,
        "selectedAudioDevice is nullptr");
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    return audioSpatializationService_.SetPersonalizedSpatializationEnabled(selectedAudioDevice, enable);
}

int32_t AudioPolicyServer::DownloadPersonalizedHRTF(int32_t fd, int64_t length)
{
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    CHECK_AND_RETURN_RET_LOG(fd >= 0, ERR_INVALID_PARAM, "invalid fd");
    CHECK_AND_RETURN_RET_LOG(length > 0 && length <= MAX_HRTF_LENGTH, ERR_INVALID_PARAM, "invalid length");
    return audioSpatializationService_.DownloadPersonalizedHRTF(fd, length);
}

int32_t AudioPolicyServer::DownloadAudioEffectFile(int32_t fd, int64_t length, int32_t fileType)
{
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    CHECK_AND_RETURN_RET_LOG(fd >= 0, ERR_INVALID_PARAM, "invalid fd");
    CHECK_AND_RETURN_RET_LOG(length > 0 && length <= MAX_HRTF_LENGTH, ERR_INVALID_PARAM, "invalid length");
    AudioEffectFileType effectFileType = static_cast<AudioEffectFileType>(fileType);
    CHECK_AND_RETURN_RET_LOG(IsValidAudioEffectFileType(effectFileType), ERR_INVALID_PARAM, "invalid fileType");
    return audioSpatializationService_.DownloadAudioEffectFile(fd, length, effectFileType);
}

int32_t AudioPolicyServer::GetSpatializationState(int32_t streamUsage,
    AudioSpatializationState &state)
{
    state = audioSpatializationService_.GetSpatializationState(static_cast<StreamUsage>(streamUsage));
    return SUCCESS;
}

int32_t AudioPolicyServer::IsSpatializationSupported(bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    ret = audioSpatializationService_.IsSpatializationSupported();
    return SUCCESS;
}

int32_t AudioPolicyServer::IsSpatializationSupportedForDevice(const std::string &address, bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    ret = audioSpatializationService_.IsSpatializationSupportedForDevice(address);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsHeadTrackingSupported(bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    ret = audioSpatializationService_.IsHeadTrackingSupported();
    return SUCCESS;
}

int32_t AudioPolicyServer::IsHeadTrackingSupportedForDevice(const std::string &address, bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    ret = audioSpatializationService_.IsHeadTrackingSupportedForDevice(address);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsPersonalizedSpatializationSupported(bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    ret = audioSpatializationService_.IsPersonalizedSpatializationSupported();
    return SUCCESS;
}

int32_t AudioPolicyServer::UpdateSpatialDeviceState(const AudioSpatialDeviceState &audioSpatialDeviceState)
{
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    return audioSpatializationService_.UpdateSpatialDeviceState(audioSpatialDeviceState);
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::RegisterPolicyCallbackClient(const sptr<IRemoteObject> &object, const int32_t zoneID)
{
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(object != nullptr, ERR_INVALID_PARAM,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_CALLBACK_NULL_POINTER, "RegisterPolicyCallbackClient listener object is nullptr", false),
        "RegisterPolicyCallbackClient listener object is nullptr");

    sptr<IAudioPolicyClient> audioPolicyClient = iface_cast<IAudioPolicyClient>(object);
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(audioPolicyClient != nullptr, ERR_INVALID_PARAM,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_CALLBACK_NULL_POINTER, "RegisterPolicyCallbackClient listener obj cast failed", false),
        "RegisterPolicyCallbackClient listener obj cast failed");

    auto callback = std::make_shared<AudioPolicyClientHolder>(audioPolicyClient);
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(callback != nullptr, ERR_INVALID_PARAM,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_CALLBACK_NULL_POINTER, "Create AudioPolicyClientHolder failed", false),
        "Create AudioPolicyClientHolder failed");

    int32_t clientPid = IPCSkeleton::GetCallingPid();
    AUDIO_DEBUG_LOG("register clientPid: %{public}d", clientPid);

    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    bool hasSysPermission = PermissionUtil::VerifySystemPermission();
    bool isSystemService = PermissionUtil::VerifySystemPermission() && !PermissionUtil::VerifyIsSystemAppWithoutRoot();
    callback->hasBTPermission_ = hasBTPermission;
    callback->hasSystemPermission_ = hasSysPermission;
    callback->isSystemService_ = isSystemService;
    callback->apiVersion_ = GetApiTargetVersion();
    callback->bundleName_ = AudioBundleManager::GetBundleName();
    if (audioPolicyServerHandler_ != nullptr) {
        audioPolicyServerHandler_->AddAudioPolicyClientProxyMap(clientPid, callback);
    }

    RegisterClientDeathRecipient(object, LISTENER_CLIENT);
    return SUCCESS;
}

int32_t AudioPolicyServer::RegisterAudioZoneClient(const sptr<IRemoteObject> &object)
{
    CHECK_AND_RETURN_RET_LOG(object != nullptr, ERR_INVALID_PARAM,
        "RegisterAudioZoneClient listener object is nullptr");

    sptr<IStandardAudioZoneClient> client = iface_cast<IStandardAudioZoneClient>(object);
    CHECK_AND_RETURN_RET_LOG(client != nullptr, ERR_INVALID_PARAM,
        "RegisterAudioZoneClient listener obj cast failed");

    int32_t clientPid = IPCSkeleton::GetCallingPid();
    AUDIO_DEBUG_LOG("register clientPid: %{public}d", clientPid);

    AudioZoneService::GetInstance().RegisterAudioZoneClient(clientPid, client);

    RegisterClientDeathRecipient(object, LISTENER_CLIENT);
    return SUCCESS;
}

int32_t AudioPolicyServer::CreateAudioZone(const std::string &name, const AudioZoneContext &context, int32_t &zoneId,
    int32_t pid)
{
    CHECK_AND_RETURN_RET_LOG(!name.empty(), ERR_INVALID_PARAM, "audio zone name is empty");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    zoneId = AudioZoneService::GetInstance().CreateAudioZone(name, context, static_cast<pid_t>(pid));
    return SUCCESS;
}

int32_t AudioPolicyServer::ReleaseAudioZone(int32_t zoneId)
{
    CHECK_AND_RETURN_RET_LOG(zoneId > 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    AudioZoneService::GetInstance().ReleaseAudioZone(zoneId);
    return SUCCESS;
}

int32_t AudioPolicyServer::UpdateContextForAudioZone(int32_t zoneId, const AudioZoneContext &context)
{
    CHECK_AND_RETURN_RET_LOG(zoneId >= 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    AudioZoneService::GetInstance().UpdateContextForAudioZone(zoneId, context);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetAudioZoneForApp(const std::vector<int32_t> &userIds, std::vector<int32_t> &retUserIds)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    return AudioZoneService::GetInstance().GetAudioZoneForApp(userIds, retUserIds);
}

int32_t AudioPolicyServer::GetAllAudioZone(std::vector<std::shared_ptr<AudioZoneDescriptor>> &descs)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    descs = AudioZoneService::GetInstance().GetAllAudioZone();
    return SUCCESS;
}

int32_t AudioPolicyServer::GetAudioZone(int32_t zoneId, std::shared_ptr<AudioZoneDescriptor> &desc)
{
    CHECK_AND_RETURN_RET_LOG(zoneId > 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    desc = AudioZoneService::GetInstance().GetAudioZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(desc != nullptr, ERR_NULL_POINTER, "desc is nullptr");
    return SUCCESS;
}

int32_t AudioPolicyServer::GetAudioZoneByName(const std::string &name, int32_t &zoneId)
{
    CHECK_AND_RETURN_RET_LOG(!name.empty(), ERR_INVALID_PARAM, "audio zone name is empty");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    zoneId = AudioZoneService::GetInstance().GetAudioZoneByName(name);
    return SUCCESS;
}

int32_t AudioPolicyServer::BindDeviceToAudioZone(int32_t zoneId,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices)
{
    CHECK_AND_RETURN_RET_LOG(zoneId > 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    size_t size = devices.size();
    CHECK_AND_RETURN_RET_LOG(size > 0 && size < MAX_SIZE, ERR_INVALID_PARAM, "invalid device size: %{public}zu", size);
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    return AudioZoneService::GetInstance().BindDeviceToAudioZone(zoneId, devices);
}

int32_t AudioPolicyServer::UnBindDeviceToAudioZone(int32_t zoneId,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices)
{
    CHECK_AND_RETURN_RET_LOG(zoneId > 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    size_t size = devices.size();
    CHECK_AND_RETURN_RET_LOG(size > 0 && size < MAX_SIZE, ERR_INVALID_PARAM, "invalid device size: %{public}zu", size);
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    return AudioZoneService::GetInstance().UnBindDeviceToAudioZone(zoneId, devices);
}

int32_t AudioPolicyServer::EnableAudioZoneReport(bool enable)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    int32_t clientPid = IPCSkeleton::GetCallingPid();
    return AudioZoneService::GetInstance().EnableAudioZoneReport(clientPid, enable);
}

int32_t AudioPolicyServer::EnableAudioZoneChangeReport(int32_t zoneId, bool enable)
{
    CHECK_AND_RETURN_RET_LOG(zoneId > 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    int32_t clientPid = IPCSkeleton::GetCallingPid();
    return AudioZoneService::GetInstance().EnableAudioZoneChangeReport(clientPid, zoneId, enable);
}

int32_t AudioPolicyServer::AddUidToAudioZone(int32_t zoneId, int32_t uid)
{
#ifdef MULTI_USER_ZONE
    CHECK_AND_RETURN_RET_LOG(zoneId >= 0, ERR_INVALID_PARAM, "audio zone id is invalid");
#else
    CHECK_AND_RETURN_RET_LOG(zoneId > 0, ERR_INVALID_PARAM, "audio zone id is invalid");
#endif
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    return AudioZoneService::GetInstance().AddUidToAudioZone(zoneId, uid);
}

int32_t AudioPolicyServer::RemoveUidFromAudioZone(int32_t zoneId, int32_t uid)
{
#ifdef MULTI_USER_ZONE
    CHECK_AND_RETURN_RET_LOG(zoneId >= 0, ERR_INVALID_PARAM, "audio zone id is invalid");
#else
    CHECK_AND_RETURN_RET_LOG(zoneId > 0, ERR_INVALID_PARAM, "audio zone id is invalid");
#endif
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    int32_t ret = AudioZoneService::GetInstance().RemoveUidFromAudioZone(zoneId, uid);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "RemoveUidFromAudioZone failed");
    CHECK_AND_RETURN_RET_LOG(audioPolicyServerHandler_ != nullptr, ERROR, "audioPolicyServerHandler_ is nullptr");
    audioPolicyServerHandler_->SendPreferredOutputDeviceUpdated();
    return ret;
}

int32_t AudioPolicyServer::AddUidStreamsToAudioZone(int32_t zoneId, int32_t uid,
    const std::set<AudioZoneStream> &streams)
{
    CHECK_AND_RETURN_RET_LOG(zoneId > 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    const size_t size = streams.size();
    CHECK_AND_RETURN_RET_LOG(size > 0 && size <= MAX_STREAM_USAGE_COUNT, ERR_INVALID_PARAM, "size upper limit");
    return AudioZoneService::GetInstance().AddUidStreamsToAudioZone(zoneId, uid, streams);
}

int32_t AudioPolicyServer::RemoveUidStreamsFromAudioZone(int32_t zoneId, int32_t uid,
    const std::set<AudioZoneStream> &streams)
{
    CHECK_AND_RETURN_RET_LOG(zoneId > 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    const size_t size = streams.size();
    CHECK_AND_RETURN_RET_LOG(size > 0 && size <= MAX_STREAM_USAGE_COUNT, ERR_INVALID_PARAM, "size upper limit");
    return AudioZoneService::GetInstance().RemoveUidStreamsFromAudioZone(zoneId, uid, streams);
}

int32_t AudioPolicyServer::AddStreamToAudioZone(int32_t zoneId, const AudioZoneStream &stream)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    return AudioZoneService::GetInstance().AddStreamToAudioZone(zoneId, stream);
}

int32_t AudioPolicyServer::AddStreamsToAudioZone(int32_t zoneId, const std::vector<AudioZoneStream> &streams)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    return AudioZoneService::GetInstance().AddStreamsToAudioZone(zoneId, streams);
}

int32_t AudioPolicyServer::RemoveStreamFromAudioZone(int32_t zoneId, const AudioZoneStream &stream)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    return AudioZoneService::GetInstance().RemoveStreamFromAudioZone(zoneId, stream);
}

int32_t AudioPolicyServer::RemoveStreamsFromAudioZone(int32_t zoneId, const std::vector<AudioZoneStream> &streams)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    return AudioZoneService::GetInstance().RemoveStreamsFromAudioZone(zoneId, streams);
}

int32_t AudioPolicyServer::AddStreamIdToAudioZone(int32_t zoneId, uint32_t streamId)
{
    CHECK_AND_RETURN_RET_LOG(zoneId > 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    CHECK_AND_RETURN_RET_LOG(coreService_ != nullptr, ERR_NULL_POINTER, "coreService_ is nullptr");
    CHECK_AND_RETURN_RET_LOG(coreService_->IsValidRenderSessionId(streamId), ERR_INVALID_PARAM,
        "streamId is invalid");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    return AudioZoneService::GetInstance().AddStreamIdToAudioZone(zoneId, streamId);
}

int32_t AudioPolicyServer::AddDeviceTagToAudioZone(int32_t zoneId, const std::string &deviceTag)
{
    CHECK_AND_RETURN_RET_LOG(zoneId >= 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    CHECK_AND_RETURN_RET_LOG(!deviceTag.empty(), ERR_INVALID_PARAM, "deviceTag is empty");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    return AudioZoneService::GetInstance().AddDeviceTagToAudioZone(zoneId, deviceTag);
}

int32_t AudioPolicyServer::RemoveStreamIdFromAudioZone(int32_t zoneId, uint32_t streamId)
{
    CHECK_AND_RETURN_RET_LOG(zoneId > 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    CHECK_AND_RETURN_RET_LOG(coreService_ != nullptr, ERR_NULL_POINTER, "coreService_ is nullptr");
    CHECK_AND_RETURN_RET_LOG(coreService_->IsValidRenderSessionId(streamId), ERR_INVALID_PARAM,
        "streamId is invalid");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    return AudioZoneService::GetInstance().RemoveStreamIdFromAudioZone(zoneId, streamId);
}

int32_t AudioPolicyServer::PauseAudioFocusForExtAudioZone(const std::vector<int32_t> &zoneIds)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
        "No system permission");
    return AudioZoneService::GetInstance().PauseAudioFocusForExtAudioZone(zoneIds);
}

int32_t AudioPolicyServer::ResumeAudioFocusForExtAudioZone(const std::vector<int32_t> &zoneIds)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
        "No system permission");
    return AudioZoneService::GetInstance().ResumeAudioFocusForExtAudioZone(zoneIds);
}

int32_t AudioPolicyServer::SetZoneDeviceVisible(bool visible)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    AudioZoneService::GetInstance().SetZoneDeviceVisible(visible);
    return SUCCESS;
}

int32_t AudioPolicyServer::EnableSystemVolumeProxy(int32_t zoneId, int32_t deviceType, bool enable)
{
#ifdef FEATURE_AUDIO_ZONE_VOLUME
    CHECK_AND_RETURN_RET_LOG(zoneId >= 0, ERR_INVALID_PARAM, "audio zone id is invalid");
#else
    CHECK_AND_RETURN_RET_LOG(zoneId > 0, ERR_INVALID_PARAM, "audio zone id is invalid");
#endif
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    int32_t clientPid = IPCSkeleton::GetCallingPid();
    return AudioZoneService::GetInstance().EnableSystemVolumeProxy(clientPid, zoneId,
        static_cast<DeviceType>(deviceType), enable);
}

int32_t AudioPolicyServer::GetAudioInterruptForZone(int32_t zoneId,
    std::vector<std::map<AudioInterrupt, int32_t>> &retList, bool filterRemote)
{
    CHECK_AND_RETURN_RET_LOG(zoneId >= 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    retList = ToIpcInterrupts(AudioZoneService::GetInstance().GetAudioInterruptForZone(zoneId, filterRemote));
    return SUCCESS;
}

int32_t AudioPolicyServer::GetAudioInterruptForZone(int32_t zoneId, const std::string &deviceTag,
    std::vector<std::map<AudioInterrupt, int32_t>> &retList)
{
    CHECK_AND_RETURN_RET_LOG(zoneId >= 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    retList = ToIpcInterrupts(AudioZoneService::GetInstance().GetAudioInterruptForZone(zoneId, deviceTag));
    return SUCCESS;
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::EnableAudioZoneInterruptReport(int32_t zoneId, const std::string &deviceTag, bool enable)
{
    CHECK_AND_RETURN_RET_LOG(zoneId >= 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    int32_t clientPid = IPCSkeleton::GetCallingPid();
    return AudioZoneService::GetInstance().EnableAudioZoneInterruptReport(clientPid, zoneId, deviceTag, enable);
}

int32_t AudioPolicyServer::InjectInterruptToAudioZone(int32_t zoneId,
    const std::vector<std::map<AudioInterrupt, int32_t>> &interruptsIn)
{
    CHECK_AND_RETURN_RET_LOG(zoneId >= 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    size_t size = interruptsIn.size();
    CHECK_AND_RETURN_RET_LOG(size >= 0 && size < MAX_SIZE, ERR_INVALID_PARAM,
        "invalid interrupt size: %{public}zu", size);
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    auto interrupts = FromIpcInterrupts(interruptsIn);
    return AudioZoneService::GetInstance().InjectInterruptToAudioZone(zoneId, interrupts);
}

int32_t AudioPolicyServer::InjectInterruptToAudioZone(int32_t zoneId, const std::string &deviceTag,
    const std::vector<std::map<AudioInterrupt, int32_t>> &interruptsIn)
{
    CHECK_AND_RETURN_RET_LOG(zoneId >= 0, ERR_INVALID_PARAM, "audio zone id is invalid");
    size_t size = interruptsIn.size();
    CHECK_AND_RETURN_RET_LOG(size >= 0 && size < MAX_SIZE, ERR_INVALID_PARAM,
        "invalid interrupt size: %{public}zu", size);
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "no system permission");
    auto interrupts = FromIpcInterrupts(interruptsIn);
    return AudioZoneService::GetInstance().InjectInterruptToAudioZone(zoneId, deviceTag, interrupts);
}

int32_t AudioPolicyServer::SetCallDeviceActive(int32_t deviceTypeIn, bool active,
    const std::string &address, int32_t uid)
{
    InternalDeviceType deviceType = static_cast<InternalDeviceType>(deviceTypeIn);
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        AUDIO_ERR_LOG("No system permission");
        return ERR_SYSTEM_PERMISSION_DENIED;
    }
    switch (deviceType) {
        case DeviceType::DEVICE_TYPE_EARPIECE:
        case DeviceType::DEVICE_TYPE_SPEAKER:
        case DeviceType::DEVICE_TYPE_BLUETOOTH_SCO:
            break;
        default:
            AUDIO_ERR_LOG("device=%{public}d not supported", deviceType);
            return ERR_NOT_SUPPORTED;
    }
    return eventEntry_->SetCallDeviceActive(deviceType, active, address, uid);
}

int32_t AudioPolicyServer::GetActiveBluetoothDevice(std::shared_ptr<AudioDeviceDescriptor> &descs)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        AUDIO_ERR_LOG("No system permission");
        return ERR_PERMISSION_DENIED;
    }

    descs = eventEntry_->GetActiveBluetoothDevice();

    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    if (!hasBTPermission) {
        CHECK_AND_RETURN_RET_LOG(descs != nullptr, ERROR, "descs is nullptr");
        descs->deviceName_ = "";
        descs->macAddress_ = "";
    }

    return SUCCESS;
}

int32_t AudioPolicyServer::SkipDeviceTypes(bool skipped, const std::vector<int32_t> &deviceTypes,
    const sptr<IRemoteObject> &object)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
        "no system permission");
    if (object != nullptr) {
        sptr<AudioServerDeathRecipient> deathRecipient = new(std::nothrow) AudioServerDeathRecipient(
            IPCSkeleton::GetCallingPid(), IPCSkeleton::GetCallingAppUid());
        CHECK_AND_RETURN_RET_LOG(deathRecipient != nullptr, ERROR, "new AudioServerDeathRecipient failed");
        deathRecipient->SetNotifyCb([this] (pid_t pid, pid_t uid) {
            this->eventEntry_->SkipDeviceTypes(false, {});
        });
        CHECK_AND_RETURN_RET_LOG(object->AddDeathRecipient(deathRecipient), ERROR, "AddDeathRecipient failed");
    }
    std::vector<DeviceType> deviceTypeVec;
    deviceTypeVec.reserve(deviceTypes.size());
    for (auto deviceType : deviceTypes) {
        deviceTypeVec.push_back(static_cast<DeviceType>(deviceType));
    }
    return eventEntry_->SkipDeviceTypes(skipped, deviceTypeVec);
}

int32_t AudioPolicyServer::GetConverterConfig(ConverterConfig &cfg)
{
    cfg = AudioConverterParser::GetInstance().LoadConfig();
    return SUCCESS;
}

int32_t AudioPolicyServer::GetSpatializationSceneType(int32_t &type)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    type = static_cast<int32_t>(audioSpatializationService_.GetSpatializationSceneType());
    return SUCCESS;
}

int32_t AudioPolicyServer::SetSpatializationSceneType(int32_t spatializationSceneTypeIn)
{
    AudioSpatializationSceneType spatializationSceneType =
        static_cast<AudioSpatializationSceneType>(spatializationSceneTypeIn);
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_PERMISSION_DENIED;
    }
    return audioSpatializationService_.SetSpatializationSceneType(spatializationSceneType);
}

int32_t AudioPolicyServer::DisableSafeMediaVolume()
{
    if (!VerifyPermission(MODIFY_AUDIO_SETTINGS_PERMISSION)) {
        AUDIO_ERR_LOG("MODIFY_AUDIO_SETTINGS_PERMISSION permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        return ERR_SYSTEM_PERMISSION_DENIED;
    }
    return audioVolumeManager_.DisableSafeMediaVolume();
}

int32_t AudioPolicyServer::GetApiTargetVersion()
{
    AppExecFwk::BundleInfo bundleInfo = AudioBundleManager::GetBundleInfo();

    // Taking remainder of large integers
    int32_t apiTargetversion = bundleInfo.applicationInfo.apiTargetVersion % API_VERSION_REMAINDER;
    return apiTargetversion;
}

int32_t AudioPolicyServer::IsHighResolutionExist(bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        AUDIO_ERR_LOG("No system permission");
        return ERR_PERMISSION_DENIED;
    }
    ret = isHighResolutionExist_;
    return SUCCESS;
}

int32_t AudioPolicyServer::SetHighResolutionExist(bool highResExist)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        AUDIO_ERR_LOG("No system permission");
        return ERR_PERMISSION_DENIED;
    }
    isHighResolutionExist_ = highResExist;
    return SUCCESS;
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::GetMaxAmplitude(int32_t deviceId, float &ret)
{
    AudioInterrupt audioInterrupt;
    int32_t zoneID = 0;
    GetSessionInfoInFocus(audioInterrupt, zoneID);
    ret = audioActiveDevice_.GetMaxAmplitude(deviceId, audioInterrupt);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsHeadTrackingDataRequested(const std::string &macAddress, bool &ret)
{
    ret = audioSpatializationService_.IsHeadTrackingDataRequested(macAddress);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetAudioDeviceRefinerCallback(const sptr<IRemoteObject> &object)
{
    CHECK_AND_RETURN_RET_LOG(object != nullptr, ERR_INVALID_PARAM, "SetAudioDeviceRefinerCallback object is nullptr");
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_AUDIO) {
        return ERROR;
    }
    return audioRouterCenter_.SetAudioDeviceRefinerCallback(object);
}

int32_t AudioPolicyServer::UnsetAudioDeviceRefinerCallback()
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_AUDIO) {
        return ERROR;
    }
    return audioRouterCenter_.UnsetAudioDeviceRefinerCallback();
}

int32_t AudioPolicyServer::TriggerFetchDevice(const AudioStreamDeviceChangeReasonExt &reason)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_AUDIO) {
        return ERROR;
    }
    CHECK_AND_RETURN_RET_LOG(eventEntry_ != nullptr, ERR_NULL_POINTER, "eventEntry_ is nullptr");
    return eventEntry_->TriggerFetchDevice(reason);
}

int32_t AudioPolicyServer::SetPreferredDevice(int32_t preferredTypeIn,
    const std::shared_ptr<AudioDeviceDescriptor> &desc, int32_t uid)
{
    PreferredType preferredType = static_cast<PreferredType>(preferredTypeIn);
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_AUDIO) {
        AUDIO_ERR_LOG("No permission");
        return ERROR;
    }
    return audioPolicyUtils_.SetPreferredDevice(preferredType, desc, uid, "SetPreferredDevice");
}

int32_t AudioPolicyServer::SetDeviceVolumeBehavior(const std::string &networkId, int32_t deviceType,
    const VolumeBehavior &volumeBehavior)
{
    AUDIO_INFO_LOG("networkId [%{public}s], deviceType [%{public}d], isReady [%{public}d], "\
        "isVolumeControlDisabled [%{public}d], databaseVolumeName [%{public}s]",
        GetEncryptStr(networkId).c_str(), deviceType, volumeBehavior.isReady,
        volumeBehavior.isVolumeControlDisabled, volumeBehavior.databaseVolumeName.c_str());
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_AUDIO) {
        AUDIO_ERR_LOG("No permission");
        return ERR_PERMISSION_DENIED;
    }
    FetchDeviceInfo info = { STREAM_USAGE_MEDIA, "SetDeviceVolumeBehavior_1", ROUTER_TYPE_USER_SELECT};
    info.isRunning = true;
    auto mediaDeviceList = audioRouterCenter_.FetchOutputDevices(info);
    CHECK_AND_RETURN_RET_LOG(!mediaDeviceList.empty(), ERROR, "mediaDeviceList is empty");
    std::shared_ptr<AudioDeviceDescriptor> newMediaDescriptor = mediaDeviceList.front();
    CHECK_AND_RETURN_RET_LOG(newMediaDescriptor != nullptr, ERROR, "newMediaDescriptor is nullptr");

    info = { STREAM_USAGE_VOICE_COMMUNICATION, "SetDeviceVolumeBehavior_2", ROUTER_TYPE_USER_SELECT};
    info.isRunning = true;
    auto callDeviceList = audioRouterCenter_.FetchOutputDevices(info);
    CHECK_AND_RETURN_RET_LOG(!callDeviceList.empty(), ERROR, "callDeviceList is empty");
    std::shared_ptr<AudioDeviceDescriptor> newCallDescriptor = callDeviceList.front();
    CHECK_AND_RETURN_RET_LOG(newCallDescriptor != nullptr, ERROR, "newCallDescriptor is nullptr");

    DeviceType deviceTypeEnum = static_cast<DeviceType>(deviceType);
    if (networkId == newMediaDescriptor->networkId_ && deviceTypeEnum == newMediaDescriptor->deviceType_) {
        audioPolicyUtils_.SetPreferredDevice(AUDIO_MEDIA_RENDER, std::make_shared<AudioDeviceDescriptor>());
    }
    if (networkId == newCallDescriptor->networkId_ && deviceTypeEnum == newCallDescriptor->deviceType_) {
        audioPolicyUtils_.SetPreferredDevice(AUDIO_CALL_RENDER, std::make_shared<AudioDeviceDescriptor>(), SYSTEM_UID,
            "SetDeviceVolumeBehavior");
    }
    audioDeviceManager_.SetDeviceVolumeBehavior(networkId, deviceTypeEnum, volumeBehavior);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetStopStreamInfoWhenDisconnect(const std::string &networkId,
    const std::vector<int32_t> &usages, const std::vector<int32_t> &uids)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    CHECK_AND_RETURN_RET_LOG(callerUid == UID_AUDIO, ERR_PERMISSION_DENIED, "No permission");
    std::vector<StreamUsage> usagesNeedStop = {};
    for (const auto &usage : usages) {
        usagesNeedStop.emplace_back(static_cast<StreamUsage>(usage));
    }
    audioDeviceStatus_.SetStopStreamInfoWhenDisconnect(networkId, usagesNeedStop, uids);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetAudioDeviceAnahsCallback(const sptr<IRemoteObject> &object)
{
    CHECK_AND_RETURN_RET_LOG(object != nullptr, ERR_INVALID_PARAM, "SetAudioDeviceAnahsCallback object is nullptr");
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_AUDIO) {
        return ERROR;
    }
    return coreService_->SetAudioDeviceAnahsCallback(object);
}

int32_t AudioPolicyServer::UnsetAudioDeviceAnahsCallback()
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_AUDIO) {
        return ERROR;
    }
    return coreService_->UnsetAudioDeviceAnahsCallback();
}

void AudioPolicyServer::SendVolumeKeyEventToRssWhenAccountsChanged()
{
    AUDIO_INFO_LOG("Send VolumeKeyEvent to Rss");
    VolumeEvent volumeEvent;
    volumeEvent.volumeType = STREAM_MUSIC;
    volumeEvent.volume = audioVolumeManager_.GetSystemVolumeLevelInterface(STREAM_MUSIC);
    volumeEvent.volumeDegree = audioVolumeManager_.GetSystemVolumeDegreeInterface(STREAM_MUSIC);
    volumeEvent.updateUi = false;
    volumeEvent.notifyRssWhenAccountsChange = true;
    volumeEvent.deviceType = audioActiveDevice_.GetCurrentOutputDeviceType();
    if (audioPolicyServerHandler_ != nullptr) {
        audioPolicyServerHandler_->SendVolumeKeyEventCallback(volumeEvent);
        audioPolicyServerHandler_->SendVolumeDegreeEventCallback(volumeEvent);
    }
}

void AudioPolicyServer::NotifyAccountsChanged(const int &id, const int &oldId)
{
    CHECK_AND_RETURN_LOG(interruptService_ != nullptr, "interruptService_ is nullptr");
    audioPolicyService_.MuteMediaWhenAccountsChanged();
    interruptService_->SetUserId(id, oldId);
    interruptService_->ClearAudioFocusInfoListOnAccountsChanged(id, oldId);
    // Asynchronous clear audio focus infos
    usleep(WAIT_CLEAR_AUDIO_FOCUSINFOS_TIME_US);
    audioPolicyService_.NotifyAccountsChanged(id);
    SendVolumeKeyEventToRssWhenAccountsChanged();
    RegisterDefaultVolumeTypeListener();
    RegisterAccessibilityDuckFactorListener();
    RegisterPCModeListener();
}

void AudioPolicyServer::NotifySubProfileChanged()
{
    AUDIO_INFO_LOG("NotifySubProfileChanged received");
    audioPolicyService_.NotifySubProfileChanged();
}

void AudioPolicyServer::CheckHibernateState(bool hibernate)
{
    AudioServerProxy::GetInstance().CheckHibernateStateProxy(hibernate);
}

void AudioPolicyServer::UpdateSafeVolumeByS4()
{
    audioVolumeManager_.UpdateSafeVolumeByS4();
}

void AudioPolicyServer::UpdateAudioPowerState(AudioPowerState state)
{
    CHECK_AND_RETURN_LOG(coreService_ != nullptr, "coreService_ is nullptr");
    coreService_->SetAudioPowerState(state);
}

void AudioPolicyServer::CheckConnectedDevice()
{
    auto isUsbHeadsetConnected =
        audioConnectedDevice_.GetConnectedDeviceByType(DEVICE_TYPE_USB_HEADSET);
    auto isUsbArmHeadsetConnected =
        audioConnectedDevice_.GetConnectedDeviceByType(DEVICE_TYPE_USB_ARM_HEADSET);

    bool flag = (isUsbHeadsetConnected != nullptr || isUsbArmHeadsetConnected != nullptr) ? true : false;
    AudioServerProxy::GetInstance().SetDeviceConnectedFlag(flag);
}

void AudioPolicyServer::SetDeviceConnectedFlagFalseAfterDuration()
{
    usleep(DEVICE_CONNECTED_FLAG_DURATION_MS); // 3s
    AudioServerProxy::GetInstance().SetDeviceConnectedFlag(false);
}

// LCOV_EXCL_START
int32_t AudioPolicyServer::GetSupportedAudioEffectProperty(AudioEffectPropertyArray &propertyArray)
{
    bool ret = PermissionUtil::VerifySystemPermission();
    CHECK_AND_RETURN_RET_LOG(ret, ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    audioPolicyService_.GetSupportedAudioEffectProperty(propertyArray);
    size_t size = propertyArray.property.size();
    CHECK_AND_RETURN_RET_LOG(size <= AUDIO_EFFECT_COUNT_UPPER_LIMIT, ERROR,
        "get supported audio effect property size invalid.");
    return AUDIO_OK;
}

int32_t AudioPolicyServer::SetAudioEffectProperty(const AudioEffectPropertyArray &propertyArray)
{
    size_t size = propertyArray.property.size();
    CHECK_AND_RETURN_RET_LOG(size > 0 && size <= AUDIO_EFFECT_COUNT_UPPER_LIMIT,
        ERROR_INVALID_PARAM, "set audio effect property array size invalid");
    bool ret = PermissionUtil::VerifySystemPermission();
    CHECK_AND_RETURN_RET_LOG(ret, ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    return audioPolicyService_.SetAudioEffectProperty(propertyArray);
}

int32_t AudioPolicyServer::GetAudioEffectProperty(AudioEffectPropertyArray &propertyArray)
{
    bool ret = PermissionUtil::VerifySystemPermission();
    CHECK_AND_RETURN_RET_LOG(ret, ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    if (!VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS)) {
        AUDIO_ERR_LOG("MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
        return ERR_PERMISSION_DENIED;
    }
    int32_t res = audioPolicyService_.GetAudioEffectProperty(propertyArray);
    size_t size = propertyArray.property.size();
    CHECK_AND_RETURN_RET_LOG(size <= AUDIO_EFFECT_COUNT_UPPER_LIMIT, ERROR, "size invalid.");
    return res;
}
// LCOV_EXCL_STOP

int32_t AudioPolicyServer::InjectInterruption(const std::string &networkId, const InterruptEvent &event)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_CAST_ENGINE_SA) {
        AUDIO_ERR_LOG("InjectInterruption callerUid is Error: not cast_engine");
        return ERROR;
    }
    CHECK_AND_RETURN_RET_LOG(audioPolicyServerHandler_ != nullptr, ERROR, "audioPolicyServerHandler_ is nullptr");
    std::set<int32_t> sessionIds =
        AudioStreamCollector::GetAudioStreamCollector().GetSessionIdsOnRemoteDeviceByDeviceType(
            DEVICE_TYPE_REMOTE_CAST);

    if (interruptService_ != nullptr) {
        std::set<int32_t> fakeSessionIds =
            interruptService_->GetStreamIdsForAudioSessionByDeviceType(0, DEVICE_TYPE_REMOTE_CAST);
        sessionIds.insert(fakeSessionIds.begin(), fakeSessionIds.end());
    }

    InterruptEventInternal interruptEvent { event.eventType, event.forceType, event.hintType, 0.2f};
    ProcessRemoteInterrupt(sessionIds, interruptEvent);
    return SUCCESS;
}

bool AudioPolicyServer::CheckAudioSessionStrategy(const AudioSessionStrategy &sessionStrategy)
{
    bool result = false;
    switch (sessionStrategy.concurrencyMode) {
        case AudioConcurrencyMode::DEFAULT:
        case AudioConcurrencyMode::MIX_WITH_OTHERS:
        case AudioConcurrencyMode::DUCK_OTHERS:
        case AudioConcurrencyMode::PAUSE_OTHERS:
            result = true;
            break;
        default:
            AUDIO_ERR_LOG("Invalid concurrency mode: %{public}d!",
                static_cast<int32_t>(sessionStrategy.concurrencyMode));
            result = false;
            break;
    }
    return result;
}

int32_t AudioPolicyServer::ActivateAudioSession(int32_t strategyIn, const bool stateChangeCallbackFlag)
{
    AudioConcurrencyMode mode = static_cast<AudioConcurrencyMode>(strategyIn);
    AudioSessionStrategy strategy{mode};
    if (interruptService_ == nullptr) {
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_START_NULL_POINTER, "ActivateAudioSession interruptService_ is nullptr", false);
        AUDIO_ERR_LOG("interruptService_ is nullptr!");
        return ERR_UNKNOWN;
    }

    if (!CheckAudioSessionStrategy(strategy)) {
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_START_INVALID_PARAM, "ActivateAudioSession audio session strategy is invalid", false);
        AUDIO_ERR_LOG("The audio session strategy is invalid!");
        return ERR_INVALID_PARAM;
    }

    int32_t callerPid = IPCSkeleton::GetCallingPid();
    int32_t callerUid = IPCSkeleton::GetCallingAppUid();
    bool isStandalone = StandaloneModeManager::GetInstance().CheckAndRecordStandaloneApp(
        callerUid, callerPid, true);
    return ProcessActivateAudioSession(callerPid, callerUid, strategy, isStandalone, stateChangeCallbackFlag);
}

int32_t AudioPolicyServer::ProcessActivateAudioSession(const int32_t callerPid, const int32_t callerUid,
    const AudioSessionStrategy &strategy, const bool isStandalone, const bool stateChangeCallbackFlag)
{
    StreamUsage streamUsage = interruptService_->GetAudioSessionStreamUsage(callerPid);
    int32_t zoneId = AudioZoneService::GetInstance().FindAudioZone(callerUid, streamUsage, OUTPUT_DEVICE);
    AUDIO_INFO_LOG("activate audio session with concurrencyMode %{public}d for pid %{public}d, zoneId %{public}d, "
        "streamUsage:%{public}d", static_cast<int32_t>(strategy.concurrencyMode), callerPid, zoneId, streamUsage);
    int32_t ret = UpdateAudioSceneAfterActivateSession(zoneId, callerPid, strategy, isStandalone,
        stateChangeCallbackFlag, callerUid);
    if ((ret == SUCCESS) && (sessionService_.IsSessionNeedToFetchOutputDevice(callerPid)) &&
        (eventEntry_ != nullptr)) {
        eventEntry_->FetchOutputDeviceAndRoute("ActivateAudioSession",
            AudioStreamDeviceChangeReasonExt::ExtEnum::SET_DEFAULT_OUTPUT_DEVICE);
    }

    if (audioPolicyServerHandler_ != nullptr) {
        audioPolicyServerHandler_->SendAudioSessionDeviceChange(
            AudioStreamDeviceChangeReason::AUDIO_SESSION_ACTIVATE, callerPid);
    }

    return ret;
}

int32_t AudioPolicyServer::UpdateAudioSceneAfterActivateSession(const int32_t zoneId, const int32_t callerPid,
    const AudioSessionStrategy &strategy, const bool isStandalone, const bool stateChangeCallbackFlag,
    int32_t callerUid)
{
    std::lock_guard<std::mutex> lock(focusUpdateMutex_);
    bool isMediaPrivacyDevice = GetMediaDeviceState();
    AudioInterruptResult result = AudioZoneService::GetInstance().ActivateAudioSession(zoneId, callerPid,
        strategy, isStandalone, stateChangeCallbackFlag, callerUid, isMediaPrivacyDevice);
    CHECK_AND_RETURN_RET(result.needSetAudioScene, result.retCode);
    SetAudioSceneInternal(result.targetAudioScene, result.ownerUid, result.ownerPid);
    return result.retCode;
}

int32_t AudioPolicyServer::DeactivateAudioSession()
{
    if (interruptService_ == nullptr) {
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_STOP_OPERATION_FAILED, "DeactivateAudioSession interruptService_ is nullptr", false);
        AUDIO_ERR_LOG("interruptService_ is nullptr!");
        return ERR_UNKNOWN;
    }
    int32_t callerPid = IPCSkeleton::GetCallingPid();
    int32_t callerUid = IPCSkeleton::GetCallingAppUid();
    StreamUsage streamUsage = interruptService_->GetAudioSessionStreamUsage(callerPid);
    int32_t zoneId = AudioZoneService::GetInstance().FindAudioZone(callerUid, streamUsage, OUTPUT_DEVICE);
    AUDIO_INFO_LOG("deactivate audio session for pid %{public}d, zoneId %{public}d, streamUsage:%{public}d",
        callerPid, zoneId, streamUsage);
    bool isMediaPrivacyDevice = GetMediaDeviceState();
    return AudioZoneService::GetInstance().DeactivateAudioSession(zoneId, callerPid, isMediaPrivacyDevice);
}

int32_t AudioPolicyServer::IsAudioSessionActivated(bool &isActive)
{
    if (interruptService_ == nullptr) {
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_QUERY_NULL_POINTER, "IsAudioSessionActivated interruptService_ is nullptr", false);
        AUDIO_ERR_LOG("interruptService_ is nullptr!");
        isActive = false;
        return ERR_MEMORY_ALLOC_FAILED;
    }
    int32_t callerPid = IPCSkeleton::GetCallingPid();
    isActive = interruptService_->IsAudioSessionActivated(callerPid);
    AUDIO_INFO_LOG("callerPid %{public}d, isSessionActive: %{public}d.", callerPid, isActive);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsOtherMediaPlaying(bool &isExistence)
{
    if (interruptService_ == nullptr) {
        AUDIO_ERR_LOG("interruptService_ is nullptr!");
        isExistence = false;
        return ERR_MEMORY_ALLOC_FAILED;
    }
    isExistence = interruptService_->IsOtherMediaPlaying();
    return SUCCESS;
}

int32_t AudioPolicyServer::SetRegisterInterruptCallbackFlag(const uint32_t streamId, const bool interruptCallbackFlag)
{
    if (interruptService_ == nullptr) {
        AUDIO_ERR_LOG("interruptService_ is nullptr!");
        return ERR_UNKNOWN;
    }
    interruptService_->SetRegisterInterruptCallbackFlag(streamId, interruptCallbackFlag);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetRegisterStateChangeCallbackFlag(const bool stateChangeCallbackFlag)
{
    if (interruptService_ == nullptr) {
        AUDIO_ERR_LOG("interruptService_ is nullptr!");
        return ERR_UNKNOWN;
    }
    int32_t callerPid = IPCSkeleton::GetCallingPid();
    interruptService_->SetRegisterStateChangeCallbackFlag(callerPid, stateChangeCallbackFlag);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetAudioSessionScene(int32_t audioSessionScene)
{
    if (interruptService_ == nullptr) {
        AUDIO_ERR_LOG("interruptService_ is nullptr!");
        return ERR_UNKNOWN;
    }
    int32_t callerPid = IPCSkeleton::GetCallingPid();
    int32_t callerUid = IPCSkeleton::GetCallingAppUid();
    return interruptService_->SetAudioSessionScene(callerPid,
        static_cast<AudioSessionScene>(audioSessionScene), callerUid);
}

int32_t AudioPolicyServer::EnableMuteSuggestionWhenMixWithOthers(bool enable)
{
    if (interruptService_ == nullptr) {
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_CONFIG_NULL_POINTER, "EnableMuteSuggestionWhenMixWithOthers interruptService_ is nullptr", false);
        AUDIO_ERR_LOG("interruptService_ is nullptr!");
        return ERR_UNKNOWN;
    }
    int32_t callerPid = IPCSkeleton::GetCallingPid();
    return interruptService_->EnableMuteSuggestionWhenMixWithOthers(callerPid, enable);
}

int32_t AudioPolicyServer::SetAudioSessionCapturerMuteHint(bool mute)
{
    int32_t callerPid = IPCSkeleton::GetCallingPid();
    return sessionService_.SetAudioSessionCapturerMuteHint(callerPid, mute);
}

void AudioPolicyServer::SetStreamInterruptMute(uint32_t streamId, bool mute)
{
    CHECK_AND_RETURN_LOG(eventEntry_ != nullptr, "eventEntry_ is nullptr");
    eventEntry_->SetStreamInterruptMute(streamId, mute);
}

int32_t AudioPolicyServer::GetDefaultOutputDevice(int32_t &deviceType)
{
    if (eventEntry_ == nullptr) {
        AUDIO_ERR_LOG("eventEntry_ is nullptr!");
        return ERR_UNKNOWN;
    }

    DeviceType deviceTypeOut = DEVICE_TYPE_NONE;
    int32_t callerPid = IPCSkeleton::GetCallingPid();
    int32_t ret = eventEntry_->GetSessionDefaultOutputDevice(callerPid, deviceTypeOut);
    deviceType = static_cast<int32_t>(deviceTypeOut);
    return ret;
}

int32_t AudioPolicyServer::SetDefaultOutputDevice(int32_t deviceType)
{
    if ((eventEntry_ == nullptr) || (interruptService_ == nullptr)) {
        AUDIO_ERR_LOG("eventEntry_ or interruptService_ is nullptr!");
        return ERR_UNKNOWN;
    }

    int32_t callerPid = IPCSkeleton::GetCallingPid();
    int32_t callerUid = IPCSkeleton::GetCallingAppUid();
    int32_t ret = eventEntry_->SetSessionDefaultOutputDevice(callerPid,
        static_cast<DeviceType>(deviceType), callerUid);
    if ((ret == SUCCESS) && (sessionService_.IsSessionNeedToFetchOutputDevice(callerPid))) {
        eventEntry_->FetchOutputDeviceAndRoute("SetDefaultOutputDevice",
            AudioStreamDeviceChangeReasonExt::ExtEnum::SET_DEFAULT_OUTPUT_DEVICE);
    }

    return ret;
}

int32_t AudioPolicyServer::SetSplitModeReady()
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    CHECK_AND_RETURN_RET_LOG(eventEntry_ != nullptr, ERR_UNKNOWN, "eventEntry_ is nullptr!");
    CHECK_AND_RETURN_RET_LOG(callerUid == UID_CAR_DISTRIBUTED_ENGINE_SA, ERR_PERMISSION_DENIED,
        "callerUid %{public}d is not allow SetSplitModeReady", callerUid);
    return eventEntry_->SetSplitModeReady();
}

int32_t AudioPolicyServer::GetPreferredOutputDeviceExtByFilter(const AudioRendererFilter &filter,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices, bool &isInSplitCastMode, int32_t &splitCastUid)
{
    devices.clear();
    isInSplitCastMode = false;
    splitCastUid = INVALID_UID;
    CHECK_AND_RETURN_RET(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED);
    CHECK_AND_RETURN_RET(PermissionUtil::VerifyBluetoothPermission(), ERR_PERMISSION_DENIED);
    bool isSupportedUsage = std::find(AUDIO_SUPPORTED_STREAM_USAGES.begin(), AUDIO_SUPPORTED_STREAM_USAGES.end(),
        filter.rendererInfo.streamUsage) != AUDIO_SUPPORTED_STREAM_USAGES.end();
    CHECK_AND_RETURN_RET(filter.uid >= 0 && filter.streamId >= -1 && isSupportedUsage, ERR_INVALID_PARAM);
    CHECK_AND_RETURN_RET(eventEntry_ != nullptr, ERR_OPERATION_FAILED);
    int32_t ret = eventEntry_->GetPreferredOutputDeviceExtByFilter(filter, devices,
        isInSplitCastMode, splitCastUid);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    AudioPolicyUtils::GetInstance().FilterDevicesByTokenId(devices);
    if (devices.empty() && !isInSplitCastMode) {
        AUDIO_ERR_LOG("no preferred output device for uid %{public}d usage %{public}d after token filter",
            filter.uid, filter.rendererInfo.streamUsage);
        return ERR_OPERATION_FAILED;
    }
    int32_t apiVersion = CheckAndGetApiVersion(devices, true);
    for (auto &device : devices) {
        CHECK_AND_RETURN_RET(device != nullptr, ERR_OPERATION_FAILED);
        device->descriptorType_ = AudioDeviceDescriptor::AUDIO_DEVICE_DESCRIPTOR;
        device->SetClientInfo(AudioDeviceDescriptor::ClientInfo {true, true, apiVersion});
        device->deviceType_ = device->MapInternalToExternalDeviceType(apiVersion);
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::SetSupportReload(bool isSupportReload, const std::string &networkId)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    CHECK_AND_RETURN_RET_LOG(eventEntry_ != nullptr, ERR_UNKNOWN, "eventEntry_ is nullptr!");
    CHECK_AND_RETURN_RET_LOG(callerUid == UID_CAR_DISTRIBUTED_ENGINE_SA || callerUid == UID_AUDIO,
        ERR_PERMISSION_DENIED, "callerUid %{public}d is not allow SetSupportReload", callerUid);
    return eventEntry_->SetSupportReload(isSupportReload, networkId);
}

int32_t AudioPolicyServer::LoadSplitModule(const std::string &splitArgs, const std::string &networkId)
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != UID_CAR_DISTRIBUTED_ENGINE_SA) {
        AUDIO_ERR_LOG("callerUid %{public}d is not allow LoadSplitModule", callerUid);
        return ERR_PERMISSION_DENIED;
    }
    return eventEntry_->LoadSplitModule(splitArgs, networkId);
}

int32_t AudioPolicyServer::IsAllowedPlayback(int32_t uid, int32_t pid, uint32_t sessionId, int32_t streamUsageIn,
    bool &isAllowed, bool &silentControl)
{
    StreamUsage streamUsage = static_cast<StreamUsage>(streamUsageIn);
    if (streamUsage < STREAM_USAGE_INVALID || streamUsage > STREAM_USAGE_MAX) {
        return ERR_NOT_SUPPORTED;
    }
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    if (callerUid != MEDIA_SERVICE_UID) {
        auto callerPid = IPCSkeleton::GetCallingPid();
        if (!PermissionUtil::VerifySystemPermission() && !coreService_->IsStreamBelongToUid(callerUid, sessionId)) {
            AUDIO_ERR_LOG("The sessionId %{public}u does not belong to callerUid %{public}d",
                sessionId, callerUid);
            return ERR_UNKNOWN;
        }
        isAllowed = audioBackgroundManager_.IsAllowedPlayback(callerUid, callerPid, sessionId, streamUsage,
            silentControl);
        return SUCCESS;
    }

    isAllowed = audioBackgroundManager_.IsAllowedPlayback(uid, pid, sessionId, streamUsage, silentControl);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetVoiceRingtoneMute(bool isMute)
{
    constexpr int32_t callManagerUid = 1001; // "uid" : "call_manager"
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    // This function can only be used by foundation
    CHECK_AND_RETURN_RET_LOG(callerUid == callManagerUid, ERROR,
        "SetVoiceRingtoneMute callerUid is error: not call_manager");
    AUDIO_INFO_LOG("Set VoiceRingtone is %{public}d", isMute);
    return audioVolumeManager_.SetVoiceRingtoneMute(isMute);
}

int32_t AudioPolicyServer::NotifySessionStateChange(int32_t uid, int32_t pid, bool hasSession)
{
    AUDIO_INFO_LOG("UID:%{public}d, PID:%{public}d, Session State: %{public}d", uid, pid, hasSession);
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    // This function can only be used by av_session
    CHECK_AND_RETURN_RET_LOG(callerUid == UID_AVSESSION_SERVICE, ERROR,
        "NotifySessionStateChange callerUid is error: not av_session");
    return audioBackgroundManager_.NotifySessionStateChange(uid, pid, hasSession);
}

int32_t AudioPolicyServer::NotifyFreezeStateChange(const std::set<int32_t> &pidList, bool isFreeze)
{
    constexpr size_t size = 100;
    CHECK_AND_RETURN_RET_LOG(pidList.size() <= size, ERROR, "pidList more than 100.");
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    // This function can only be used by RSS
    CHECK_AND_RETURN_RET_LOG(callerUid == UID_RESOURCE_SCHEDULE_SERVICE, ERROR,
        "NotifyFreezeStateChange callerUid is error: not RSS");
    return audioBackgroundManager_.NotifyFreezeStateChange(pidList, isFreeze);
}

int32_t AudioPolicyServer::ResetAllProxy()
{
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    // This function can only be used by RSS
    CHECK_AND_RETURN_RET_LOG(callerUid == UID_RESOURCE_SCHEDULE_SERVICE, ERROR,
        "ResetAllProxy callerUid is error: not RSS");
    return audioBackgroundManager_.ResetAllProxy();
}

int32_t AudioPolicyServer::NotifyProcessBackgroundState(int32_t uid, int32_t pid)
{
    AUDIO_INFO_LOG("In");
    bool ret = PermissionUtil::VerifySystemPermission();
    CHECK_AND_RETURN_RET_LOG(ret, ERR_PERMISSION_DENIED, "No system permission");
    audioBackgroundManager_.NotifyAppStateChange(uid, pid, STATE_BACKGROUND);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetVirtualCall(bool isVirtual, int32_t uid)
{
    if (uid == 0 || !PermissionUtil::VerifySystemPermission()) {
        uid = IPCSkeleton::GetCallingAppUid();
    }
    AUDIO_INFO_LOG("Set VirtualCall is %{public}d, uid: %{public}d", isVirtual, uid);
    int32_t ret = audioDeviceCommon_.SetVirtualCall(uid, isVirtual);
    // The virtual call table is updated even when the sco operation fails. Only the virtual-to-real direction is
    // migrated: telephony sets it to false when a voip call is managed as a real call. The reverse reset may clear
    // the state of all uids and would wrongly downgrade running cellular call streams to voip.
    if (!isVirtual) {
        // The migration is routed through the event entry so that it takes the event lock and is serialized with
        // the other stream and device events.
        auto eventEntry = eventEntry_;
        CHECK_AND_RETURN_RET_LOG(eventEntry != nullptr, ret, "eventEntry_ is nullptr");
        auto task = [eventEntry]() {
            eventEntry->NotifyVirtualCallChanged();
        };
        if (audioPolicyServerHandler_ == nullptr ||
            !audioPolicyServerHandler_->PostTask(task, "NotifyVirtualCallChanged")) {
            AUDIO_WARNING_LOG("post nearlink migration task failed, notify synchronously");
            eventEntry->NotifyVirtualCallChanged();
        }
    }
    return ret;
}

int32_t AudioPolicyServer::GetVirtualCall(int32_t uid, bool &isVirtual)
{
    if (uid == 0) {
        uid = IPCSkeleton::GetCallingAppUid();
    }
    isVirtual = audioDeviceCommon_.GetVirtualCall(uid);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetDeviceConnectionStatus(const std::shared_ptr<AudioDeviceDescriptor> &desc,
    bool isConnected)
{
    AUDIO_INFO_LOG("deviceType: %{public}d, deviceRole: %{public}d, isConnected: %{public}d",
        desc->deviceType_, desc->deviceRole_, isConnected);

    std::vector<uid_t> allowedUids = {
        UID_TV_PROCESS_SA, UID_DP_PROCESS_SA, UID_PENCIL_PROCESS_SA, UID_NEARLINK_SA, UID_BLUETOOTH_SA
    };
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::CheckCallingUidPermission(allowedUids), ERR_PERMISSION_DENIED,
        "uid permission denied");

    bool ret = VerifyPermission(MANAGE_AUDIO_CONFIG);
    CHECK_AND_RETURN_RET_LOG(ret, ERR_PERMISSION_DENIED, "MANAGE_AUDIO_CONFIG permission denied");

    eventEntry_->OnDeviceStatusUpdated(*desc, isConnected);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetQueryAllowedPlaybackCallback(const sptr<IRemoteObject> &object)
{
    CHECK_AND_RETURN_RET_LOG(object != nullptr, ERR_NULL_OBJECT, "object is null");
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    // This function can only be used by av_session
    CHECK_AND_RETURN_RET_LOG(callerUid == UID_AVSESSION_SERVICE, ERROR,
        "SetQueryAllowedPlaybackCallback callerUid is error: not av_session");
    return audioBackgroundManager_.SetQueryAllowedPlaybackCallback(object);
}

int32_t AudioPolicyServer::SetBackgroundMuteCallback(const sptr<IRemoteObject> &object)
{
    CHECK_AND_RETURN_RET_LOG(object != nullptr, ERR_NULL_OBJECT, "object is null");
    auto callerUid = IPCSkeleton::GetCallingAppUid();
    // This function can only be used by media_service
    CHECK_AND_RETURN_RET_LOG(callerUid == MEDIA_SERVICE_UID, ERROR,
        "SetBackgroundMuteCallback callerUid is error: not media_service");
    return audioBackgroundManager_.SetBackgroundMuteCallback(object);
}

int32_t AudioPolicyServer::GetDirectPlaybackSupport(const AudioStreamInfo &streamInfo,
    int32_t streamUsage, int32_t &retMod)
{
    retMod = coreService_->GetDirectPlaybackSupport(streamInfo, static_cast<StreamUsage>(streamUsage));
    return SUCCESS;
}

int32_t AudioPolicyServer::GetMaxVolumeLevelByUsage(int32_t streamUsage, int32_t &retMaxVolumeLevel)
{
    CHECK_AND_RETURN_RET_LOG(streamUsage >= STREAM_USAGE_UNKNOWN && streamUsage <= STREAM_USAGE_MAX,
        ERR_INVALID_PARAM, "GetMaxVolumeLevelByUsage: Invalid streamUsage");
    int32_t volumeType = static_cast<int32_t>(VolumeUtils::GetVolumeTypeFromStreamUsage(
        static_cast<StreamUsage>(streamUsage)));
    GetMaxVolumeLevel(volumeType, retMaxVolumeLevel);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetMinVolumeLevelByUsage(int32_t streamUsage, int32_t &retMinVolumeLevel)
{
    CHECK_AND_RETURN_RET_LOG(streamUsage >= STREAM_USAGE_UNKNOWN && streamUsage <= STREAM_USAGE_MAX,
        ERR_INVALID_PARAM, "GetMinVolumeLevelByUsage: Invalid streamUsage");
    int32_t volumeType = static_cast<int32_t>(VolumeUtils::GetVolumeTypeFromStreamUsage(
        static_cast<StreamUsage>(streamUsage)));
    GetMinVolumeLevel(volumeType, retMinVolumeLevel);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetVolumeLevelByUsage(int32_t streamUsage, int32_t &retVolumeLevel)
{
    CHECK_AND_RETURN_RET_LOG(streamUsage >= STREAM_USAGE_UNKNOWN && streamUsage <= STREAM_USAGE_MAX,
        ERR_INVALID_PARAM, "GetVolumeLevelByUsage: Invalid streamUsage");
    int32_t volumeType = static_cast<int32_t>(VolumeUtils::GetVolumeTypeFromStreamUsage(
        static_cast<StreamUsage>(streamUsage)));
    GetSystemVolumeLevel(volumeType, DEFAULT_UID, retVolumeLevel);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetStreamMuteByUsage(int32_t streamUsage, bool &isMute)
{
    CHECK_AND_RETURN_RET_LOG(streamUsage >= STREAM_USAGE_UNKNOWN && streamUsage <= STREAM_USAGE_MAX,
        ERR_INVALID_PARAM, "GetStreamMuteByUsage: Invalid streamUsage");
    int32_t volumeType = static_cast<int32_t>(VolumeUtils::GetVolumeTypeFromStreamUsage(
        static_cast<StreamUsage>(streamUsage)));
    GetStreamMute(volumeType, isMute);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetVolumeInDbByStream(int32_t streamUsageIn, int32_t volumeLevel,
    int32_t deviceType, float &ret)
{
    StreamUsage streamUsage = static_cast<StreamUsage>(streamUsageIn);
    CHECK_AND_RETURN_RET_LOG(streamUsage >= STREAM_USAGE_UNKNOWN && streamUsage <= STREAM_USAGE_MAX,
        ERR_INVALID_PARAM, "GetVolumeInDbByStream: Invalid streamUsage");
    return GetSystemVolumeInDb(VolumeUtils::GetVolumeTypeFromStreamUsage(streamUsage), volumeLevel, deviceType, ret);
}

int32_t AudioPolicyServer::GetSupportedAudioVolumeTypes(std::vector<int32_t> &ret)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "No system permission");

    std::vector<AudioVolumeType> out = VolumeUtils::GetSupportedAudioVolumeTypes();
    ret.clear();
    for (auto &item : out) {
        ret.push_back(static_cast<int32_t>(item));
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::GetAudioVolumeTypeByStreamUsage(int32_t streamUsageIn, int32_t &ret)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "No system permission");

    StreamUsage streamUsage = static_cast<StreamUsage>(streamUsageIn);
    ret = static_cast<int32_t>(VolumeUtils::GetVolumeTypeFromStreamUsage(streamUsage));
    return SUCCESS;
}

int32_t AudioPolicyServer::GetStreamUsagesByVolumeType(int32_t audioVolumeTypeIn, std::vector<int32_t> &ret)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "No system permission");

    AudioVolumeType audioVolumeType = static_cast<AudioVolumeType>(audioVolumeTypeIn);
    std::vector<StreamUsage> out = VolumeUtils::GetStreamUsagesByVolumeType(audioVolumeType);

    ret.clear();
    for (auto &item : out) {
        ret.push_back(static_cast<int32_t>(item));
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::SetCallbackStreamUsageInfo(const std::set<int32_t> &streamUsages)
{
    size_t size = streamUsages.size();
    CHECK_AND_RETURN_RET_LOG(size <= MAX_STREAM_USAGE_COUNT, ERR_INVALID_PARAM, "size upper limit.");
    std::set<StreamUsage> streamUsagesTmp;
    for (auto streamUsage : streamUsages) {
        CHECK_AND_RETURN_RET_LOG(streamUsage >= STREAM_USAGE_UNKNOWN && streamUsage <= STREAM_USAGE_MAX,
            ERR_INVALID_PARAM, "streamUsage is invalid.");
        streamUsagesTmp.insert(static_cast<StreamUsage>(streamUsage));
    }

    if (audioPolicyServerHandler_ != nullptr) {
        return audioPolicyServerHandler_->SetCallbackStreamUsageInfo(streamUsagesTmp);
    } else {
        AUDIO_ERR_LOG("audioPolicyServerHandler_ is nullptr");
        return AUDIO_ERR;
    }
}

int32_t AudioPolicyServer::ForceStopAudioStream(int32_t audioTypeIn)
{
    StopAudioType audioType = static_cast<StopAudioType>(audioTypeIn);
    CHECK_AND_RETURN_RET_LOG(audioType >= STOP_ALL && audioType <= STOP_RECORD,
        ERR_INVALID_PARAM, "Invalid audioType");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "No system permission");
#ifdef AUDIO_BUILD_VARIANT_ROOT
    // root user case for auto test
    CHECK_AND_RETURN_RET_LOG(static_cast<uid_t>(IPCSkeleton::GetCallingAppUid()) == ROOT_UID,
        ERR_PERMISSION_DENIED, "not root user");
#else
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifyPermission(HIVIEWCARE_PERMISSION,
        IPCSkeleton::GetCallingTokenID()), ERR_PERMISSION_DENIED, "not hiviewcare");
#endif
    AUDIO_INFO_LOG("stop audio stream, type:%{public}d", audioType);
    return AudioServerProxy::GetInstance().ForceStopAudioStreamProxy(audioType);
}

int32_t AudioPolicyServer::IsCapturerFocusAvailable(const AudioCapturerInfo &capturerInfo, bool &ret)
{
    CHECK_AND_RETURN_RET_LOG(interruptService_ != nullptr, ERROR, "interruptService_ is nullptr");
    int32_t zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(IPCSkeleton::GetCallingAppUid(), INPUT_DEVICE);
    ret = interruptService_->IsCapturerFocusAvailable(zoneId, capturerInfo);
    return SUCCESS;
}

int32_t AudioPolicyServer::ForceVolumeKeyControlType(int32_t volumeType, int32_t duration, int32_t &ret)
{
    CHECK_AND_RETURN_RET_LOG(VerifyPermission(MODIFY_AUDIO_SETTINGS_PERMISSION), ERR_PERMISSION_DENIED,
        "MODIFY_AUDIO_SETTINGS_PERMISSION permission check failed");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "no system permission");
    ret = audioVolumeManager_.ForceVolumeKeyControlType(static_cast<AudioVolumeType>(volumeType), duration);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetSourceOutputStreamMuteByStreamId(int32_t sessionId, bool mute)
{
    return audioPolicyService_.SetSourceOutputStreamMuteByStreamId(sessionId, mute);
}

void AudioPolicyServer::NotifyVoipPriorityLoweredByMute(uint32_t streamId, bool lowered)
{
    AUDIO_INFO_LOG("NotifyVoipPriorityLoweredByMute: streamId %{public}u, lowered %{public}d",
        streamId, lowered);
    CHECK_AND_RETURN_LOG(eventEntry_ != nullptr, "eventEntry_ is nullptr");
    eventEntry_->TriggerVoipPriorityReload(streamId, lowered);
}

int32_t AudioPolicyServer::IsAcousticEchoCancelerSupported(int32_t sourceType, bool &ret)
{
    ret = AudioServerProxy::GetInstance().IsAcousticEchoCancelerSupported(static_cast<SourceType>(sourceType));
    return SUCCESS;
}


int32_t AudioPolicyServer::SetKaraokeParameters(int32_t deviceType, int32_t paramType, int32_t value, bool &ret)
{
    ret = AudioServerProxy::GetInstance().SetKaraokeParameters(
        static_cast<DeviceType>(deviceType), static_cast<KaraokeParamType>(paramType), value);
    // Only drive the nearlink transition when the downstream AudioServer actually accepted
    // the ENABLE parameter (passed BuildKaraokeParamString validation + HDI dispatch).
    CHECK_AND_RETURN_RET(ret && static_cast<KaraokeParamType>(paramType) ==
        KaraokeParamType::KARAOKE_PARAM_ENABLE, SUCCESS);
    audioVolumeManager_.SetNearlinkKaraokeVolumeMode(value != 0);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetLoopbackVolume(float volume, bool &ret)
{
    ret = false;
    CHECK_AND_RETURN_RET_LOG(volume >= 0.0f && volume <= 1.0f, SUCCESS,
        "SetLoopbackVolume invalid volume %{public}f", volume);

    int32_t callerPid = IPCSkeleton::GetCallingPid();
    bool isBack = true;
    const int32_t result = GetAppBackGroundState(callerPid, isBack);
    CHECK_AND_RETURN_RET_LOG(result == SUCCESS && !isBack, SUCCESS,
        "SetLoopbackVolume skipped, callingPid %{public}d, result %{public}d, isBack %{public}d",
        callerPid, result, isBack);

    AUDIO_INFO_LOG("SetLoopbackVolume callingPid %{public}d, volume %{public}f", callerPid, volume);
    loopbackVolume_.store(volume, std::memory_order_relaxed);
    ret = true;
    return SUCCESS;
}

int32_t AudioPolicyServer::GetLoopbackVolume(float &volume, bool &ret)
{
    volume = loopbackVolume_.load(std::memory_order_relaxed);
    ret = true;
    return SUCCESS;
}

int32_t AudioPolicyServer::IsAudioLoopbackSupported(int32_t modeIn, int32_t deviceType, bool &ret)
{
    AudioLoopbackMode mode = static_cast<AudioLoopbackMode>(modeIn);
    DeviceType type = static_cast<DeviceType>(deviceType);
    ret = AudioServerProxy::GetInstance().IsAudioLoopbackSupported(mode, type);
    if (ret && type == DEVICE_TYPE_NEARLINK) {
        if (type != audioActiveDevice_.GetCurrentOutputDeviceType()) {
            ret = false;
            return SUCCESS;
        }
        std::string remoteAddr = audioActiveDevice_.GetCurrentOutputDeviceMacAddr();
        ret = SleAudioDeviceManager::GetInstance().IsAudioLoopbackSupported(remoteAddr);
    }
    return SUCCESS;
}

bool AudioPolicyServer::IsDeviceSupportLoopback(std::shared_ptr<AudioDeviceDescriptor> device)
{
    DeviceType type = device->getType();
    if (type == DEVICE_TYPE_USB_ARM_HEADSET || type == DEVICE_TYPE_USB_HEADSET) {
        return AudioServerProxy::GetInstance().IsAudioLoopbackSupported(LOOPBACK_HARDWARE, type);
    }

    CHECK_AND_RETURN_RET(type == DEVICE_TYPE_NEARLINK, false);
    bool isPrimarySupport = AudioServerProxy::GetInstance().IsAudioLoopbackSupported(LOOPBACK_HARDWARE, type);
    CHECK_AND_RETURN_RET_LOG(isPrimarySupport, false, "Primary is not supported!");
    std::string remoteAddr = device->macAddress_;
    bool result = SleAudioDeviceManager::GetInstance().IsAudioLoopbackSupported(remoteAddr);
    return result;
}

int32_t AudioPolicyServer::GetLoopbackSupportedDevicePairs(
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &inputDevices,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &outputDevices, int32_t &ret)
{
    ret = ERROR;
    auto allInputs = audioConnectedDevice_.GetDevicesInner(INPUT_DEVICES_FLAG);
    auto allOutputs = audioConnectedDevice_.GetDevicesInner(OUTPUT_DEVICES_FLAG);

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> tempOutputs;
    bool isSupported = false;
    for (const auto &device : allOutputs) {
        if (g_maySupportedDeviceTypeSet.count(device->getType())) {
            CHECK_AND_CONTINUE(IsDeviceSupportLoopback(device));
            tempOutputs.push_back(device);
            isSupported = true;
        }
    }

    CHECK_AND_RETURN_RET_LOG(isSupported, SUCCESS, "No suppprted device.");

    for (const auto &output : tempOutputs) {
        auto outputType = output->getType();
        for (const auto &input : allInputs) {
            auto inputType = input->getType();
            CHECK_AND_CONTINUE(g_maySupportedDevicePairSet.count({inputType, outputType}));
            inputDevices.push_back(input);
            outputDevices.push_back(output);
        }
    }

    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    bool hasBTPermission = PermissionUtil::VerifyBluetoothPermission();
    AudioDeviceDescriptor::ClientInfo clientInfo { hasBTPermission, hasSystemPermission, GetApiTargetVersion() };
    std::string bundleName = AudioBundleManager::GetBundleName();
    // no nearlink_in
    for (auto &desc : outputDevices) {
        CHECK_AND_CONTINUE(desc != nullptr);
        clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(bundleName, desc->deviceType_,
            hasSystemPermission);
        desc->descriptorType_ = AudioDeviceDescriptor::AUDIO_DEVICE_DESCRIPTOR;
        desc->SetClientInfo(clientInfo);
    }
    for (auto &desc : inputDevices) {
        CHECK_AND_CONTINUE(desc != nullptr);
        clientInfo.isSupportedDevice_ = audioPolicyUtils_.IsSupportedDevice(bundleName, desc->deviceType_,
            hasSystemPermission);
        desc->descriptorType_ = AudioDeviceDescriptor::AUDIO_DEVICE_DESCRIPTOR;
        desc->SetClientInfo(clientInfo);
    }

    AUDIO_INFO_LOG("Find %{public}zu Supported device pair", inputDevices.size());
    ret = SUCCESS;

    return SUCCESS;
}

int32_t AudioPolicyServer::GetLoopbackPreferredDevicePair(bool isInterCall,
    std::shared_ptr<AudioDeviceDescriptor> &inputDevice,
    std::shared_ptr<AudioDeviceDescriptor> &outputDevice, int32_t &ret)
{
    ret = ERR_DEVICE_NOT_SUPPORTED;

    AudioRendererInfo rendererInfo;
    rendererInfo.contentType = ContentType::CONTENT_TYPE_MUSIC;
    rendererInfo.streamUsage = StreamUsage::STREAM_USAGE_MUSIC;
    rendererInfo.rendererFlags = STREAM_FLAG_FAST;
    rendererInfo.isLoopback = true;
    rendererInfo.loopbackMode = LOOPBACK_HARDWARE;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> tempOutputDevices = eventEntry_->
        GetPreferredOutputDeviceDescriptors(rendererInfo, IPCSkeleton::GetCallingAppUid(), LOCAL_NETWORK_ID);
    AudioPolicyUtils::GetInstance().FilterDevicesByTokenId(tempOutputDevices);
    CHECK_AND_RETURN_RET_LOG(!tempOutputDevices.empty(), SUCCESS, "No suppprted output device.");
    auto rawOutput = tempOutputDevices.front();
    CHECK_AND_RETURN_RET_LOG(rawOutput != nullptr, SUCCESS, "OutputDevice is nullptr");
    // The check must run before SanitizeAndSetClientInfo clears macAddress_: it queries SLE with the
    // descriptor's own mac, so the judged device is exactly the preferred device being returned.
    CHECK_AND_RETURN_RET_LOG(IsDeviceSupportLoopback(rawOutput), SUCCESS, "not supported OutputDevice: %{public}d",
        rawOutput->getType());
    // Re-take the front element: sanitizing replaced it with a copy whose macAddress_ is cleared.
    outputDevice = tempOutputDevices.front();
    CHECK_AND_RETURN_RET_LOG(outputDevice != nullptr, SUCCESS, "OutputDevice is nullptr");

    AudioCapturerInfo capturerInfo;
    capturerInfo.sourceType = SourceType::SOURCE_TYPE_MIC;
    capturerInfo.capturerFlags = STREAM_FLAG_FAST;
    capturerInfo.isLoopback = true;
    capturerInfo.loopbackMode = LOOPBACK_HARDWARE;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> tempInputDevices;
    int32_t result = GetPreferredInputDeviceDescriptors(capturerInfo, tempInputDevices);
    CHECK_AND_RETURN_RET_LOG(result == SUCCESS && !tempInputDevices.empty(), SUCCESS, "No suppprted input device.");
    inputDevice = tempInputDevices.front();
    CHECK_AND_RETURN_RET_LOG(inputDevice != nullptr, SUCCESS, "InputDevice is nullptr");
    inputDevice->deviceType_ = outputDevice->getType() == DEVICE_TYPE_NEARLINK &&
        inputDevice->getType() == DEVICE_TYPE_NEARLINK_IN ? DEVICE_TYPE_MIC : inputDevice->getType();
    CHECK_AND_RETURN_RET_LOG(g_maySupportedDevicePairSet.count({inputDevice->getType(), outputDevice->getType()}),
        SUCCESS, "not supported device pair, inputDevice: %{public}d, OutputDevice: %{public}d",
        inputDevice->getType(), outputDevice->getType());
    result = SanitizeAndSetClientInfo(tempOutputDevices, isInterCall);
    CHECK_AND_RETURN_RET_LOG(result == SUCCESS, SUCCESS, "SanitizeAndSetClientInfo failed");
    result = SanitizeAndSetClientInfo(tempInputDevices, isInterCall);
    CHECK_AND_RETURN_RET_LOG(result == SUCCESS, SUCCESS, "SanitizeAndSetClientInfo failed");
    outputDevice = tempOutputDevices.front();
    inputDevice = tempInputDevices.front();
    inputDevice->modemCallSupported_ = inputDevice->getType() == DEVICE_TYPE_USB_HEADSET ? true :
        (inputDevice->getType() == DEVICE_TYPE_USB_ARM_HEADSET ? false : inputDevice->modemCallSupported_);
    outputDevice->modemCallSupported_ = outputDevice->getType() == DEVICE_TYPE_USB_HEADSET ? true :
        (outputDevice->getType() == DEVICE_TYPE_USB_ARM_HEADSET ? false : outputDevice->modemCallSupported_);
    ret = SUCCESS;
    return SUCCESS;
}

int32_t AudioPolicyServer::UpdateDeviceInfo(const std::shared_ptr<AudioDeviceDescriptor> &deviceDesc, int32_t command)
{
    std::vector<uid_t> allowedUids = { UID_NEARLINK_SA };
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::CheckCallingUidPermission(allowedUids), ERR_PERMISSION_DENIED,
        "uid permission denied");

    CHECK_AND_RETURN_RET_LOG(deviceDesc != nullptr, ERR_INVALID_PARAM, "deviceDesc is nullptr");

    eventEntry_->OnDeviceInfoUpdated(*deviceDesc, static_cast<DeviceInfoUpdateCommand>(command));
    return SUCCESS;
}

int32_t AudioPolicyServer::SetSleAudioOperationCallback(const sptr<IRemoteObject> &object)
{
    CHECK_AND_RETURN_RET_LOG(object != nullptr, ERR_INVALID_PARAM, "object is nullptr");

    bool ret = PermissionUtil::VerifyIsAudio();
    CHECK_AND_RETURN_RET_LOG(ret, ERR_PERMISSION_DENIED, "Uid Check Failed");

    return audioPolicyService_.SetSleAudioOperationCallback(object);
}

int32_t AudioPolicyServer::SetCollaborativePlaybackEnabledForDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, bool enabled)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED, "No system permission");
    return audioCollaborativeService_.SetCollaborativePlaybackEnabledForDevice(selectedAudioDevice, enabled);
}

int32_t AudioPolicyServer::IsCollaborativePlaybackSupported(bool &ret)
{
    if (!PermissionUtil::VerifySystemPermission()) {
        ret = false;
        AUDIO_ERR_LOG("No system permission");
        return ERR_PERMISSION_DENIED;
    }
    ret = audioCollaborativeService_.IsCollaborativePlaybackSupported();
    return SUCCESS;
}

int32_t AudioPolicyServer::IsCollaborativePlaybackSupportedForDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, bool &isSupported)
{
    if (!PermissionUtil::VerifySystemPermission()) {
        isSupported = false;
        AUDIO_ERR_LOG("No system permission");
        return ERR_PERMISSION_DENIED;
    }
    isSupported = audioCollaborativeService_.IsCollaborativePlaybackSupportedForDevice(selectedAudioDevice);
    return SUCCESS;
}

int32_t AudioPolicyServer::IsCollaborativePlaybackEnabledForDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, bool &enabled)
{
    if (!PermissionUtil::VerifySystemPermission()) {
        enabled = false;
        AUDIO_ERR_LOG("No system permission");
        return ERR_PERMISSION_DENIED;
    }
    enabled = audioCollaborativeService_.IsCollaborativePlaybackEnabledForDevice(selectedAudioDevice);
    return SUCCESS;
}

int32_t AudioPolicyServer::CallRingtoneLibrary(bool isUpdateSimCard)
{
    Trace trace("AudioPolicyServer::CallRingtoneLibrary");
    AUDIO_INFO_LOG("Enter CallRingtoneLibrary");
    int32_t ret = ERROR;
    auto saManager = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
    CHECK_AND_RETURN_RET_LOG(saManager != nullptr, ret, "Get system ability manager failed.");

    AudioXCollie audioXCollie("CallRingtoneLibrary::start", DATASHARE_SERVICE_TIMEOUT_SECONDS,
        [](void *) {
            AUDIO_ERR_LOG("CallRingtoneLibrary timeout");
        }, nullptr, AUDIO_XCOLLIE_FLAG_LOG);

    auto remoteObj = saManager->GetSystemAbility(STORAGE_MANAGER_MANAGER_ID);
    CHECK_AND_RETURN_RET_LOG(remoteObj != nullptr, ret, "Get system ability failed.");

    auto dataShareHelper = DataShare::DataShareHelper::Creator(remoteObj, "datashare:///ringtone", "",
        DATASHARE_SERVICE_TIMEOUT_SECONDS);
    CHECK_AND_RETURN_RET_LOG(dataShareHelper != nullptr, ret, "Create dataShare failed, datashare or library error.");
    if (isUpdateSimCard) {
        AUDIO_WARNING_LOG("isUpdateSimCard");
        std::string uri = "datashare:///ringtone/SimCardSetting";
        Uri updateUri(uri);
        DataShare::DataSharePredicates predicates;
        const std::string selection = "isUpdateSimCard";
        predicates.SetWhereClause(selection);
        DataShare::DataShareValuesBucket valuesBucket;
        dataShareHelper->Update(updateUri, predicates, valuesBucket);
    }
    dataShareHelper->Release();
    char paramValue[RINGTONEPARA_SIZE] = {0};
    GetParameter(RINGTONE_PARAMETER_SCANNER_FIRST_KEY, "", paramValue, RINGTONEPARA_SIZE);
    if (strcmp(paramValue, RINGTONE_PARAMETER_SCANNER_FIRST_TRUE) == 0) {
        ret = SUCCESS;
    }
    AUDIO_WARNING_LOG("Exit CallRingtoneLibrary, ret:%{public}d", ret);
    return ret;
}

int32_t AudioPolicyServer::GetVADeviceBroker(sptr<IRemoteObject> &client)
{
    client = sptr<VADeviceBrokerStubImpl>::MakeSptr()->AsObject();
    return SUCCESS;
}

int32_t AudioPolicyServer::GetVADeviceController(const std::string& macAddress, sptr<IRemoteObject>& controller)
{
    VADeviceManager::GetInstance().GetDeviceController(macAddress, controller);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetUsbHeadsetType(const std::string &macAddress, int32_t deviceRole,
    int32_t &usbHeadsetType)
{
    DeviceRole role = static_cast<DeviceRole>(deviceRole);
    auto devDesc = audioConnectedDevice_.GetUsbDeviceDescriptor(macAddress, role);
    if (devDesc != nullptr) {
        usbHeadsetType = static_cast<int32_t>(devDesc->deviceType_);
    } else {
        usbHeadsetType = static_cast<int32_t>(DEVICE_TYPE_INVALID);
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::SetVADeviceExceptionFlag(const std::string& macAddress, bool exceptionFlag)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
        "No system permission");
    auto connectedDevices = AudioDeviceManager::GetAudioDeviceManager().GetConnectedDevices();
    for (auto &devDesc : connectedDevices) {
        if (devDesc != nullptr && devDesc->macAddress_ == macAddress &&
            (devDesc->deviceType_ == DEVICE_TYPE_BT_SPP || devDesc->deviceType_ == DEVICE_TYPE_NEARLINK_PORT)) {
            devDesc->exceptionFlag_ = exceptionFlag;
            AudioStreamDeviceChangeReasonExt reason = AudioStreamDeviceChangeReason::UNKNOWN;
            AudioDeviceManager::GetAudioDeviceManager().UpdateDevicesListInfo(
                std::make_shared<AudioDeviceDescriptor>(*devDesc), EXCEPTION_FLAG_UPDATE, reason);
            eventEntry_->FetchInputDeviceAndRoute("SetVADeviceExceptionFlag");
            break;
        }
    }
    return SUCCESS;
}


int32_t AudioPolicyServer::SelectPrivateDevice(int32_t devType, const std::string &macAddress)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
        "No system permission");
    eventEntry_->OnPrivacyDeviceSelected(static_cast<DeviceType>(devType), macAddress, "Nearlink");
    return SUCCESS;
}

int32_t AudioPolicyServer::ForceSelectDevice(int32_t devType, const std::string &macAddress,
    const sptr<AudioRendererFilter> &filter)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_SYSTEM_PERMISSION_DENIED,
        "No system permission");
    eventEntry_->OnForcedDeviceSelected(static_cast<DeviceType>(devType), macAddress, filter, "Nearlink");
    return SUCCESS;
}

int32_t AudioPolicyServer::SetActiveHfpDevice(const std::string &macAddress)
{
    if (!PermissionUtil::VerifySystemPermission()) {
        AUDIO_ERR_LOG("not system SA calling!");
        return ERR_OPERATION_FAILED;
    }
    return Bluetooth::AudioHfpManager::SetActiveHfpDevice(macAddress);
}

int32_t AudioPolicyServer::IsIntelligentNoiseReductionEnabledForCurrentDevice(int32_t sourceType, bool &ret)
{
    ret = audioPolicyService_.IsIntelligentNoiseReductionEnabledForCurrentDevice(
        static_cast<SourceType>(sourceType));
    return SUCCESS;
}

int32_t AudioPolicyServer::RestoreDistributedDeviceInfo()
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifyIsAudio(), ERR_PERMISSION_DENIED, "uid permission denied");
    CHECK_AND_RETURN_RET_LOG(coreService_ != nullptr, ERROR, "coreService_ is nullptr");

    AUDIO_INFO_LOG("start to restore device info");
    std::unique_lock<std::mutex> lock(distributeDeviceMutex_);
    bool canRestore = isFirstAudioServiceStart_.load() ||
        distributeDeviceCond_.wait_for(lock, std::chrono::milliseconds(RESTORE_INFO_LOCK_TIMEOUT_MS),
        [this]() { return isFirstAudioServiceStart_.load(); });
    CHECK_AND_RETURN_RET_LOG(canRestore, ERROR, "restore device info timeout");
    coreService_->RestoreDistributedDeviceInfo();
    return SUCCESS;
}

int32_t AudioPolicyServer::SetSystemVolumeDegree(int32_t streamTypeIn, int32_t volumeDegree, int32_t volumeFlag,
    int32_t uid, int32_t zoneId)
{
    AudioStreamType streamType = static_cast<AudioStreamType>(streamTypeIn);
    CHECK_AND_RETURN_RET_LOG(VerifyPermission(MANAGE_AUDIO_CONFIG), ERR_PERMISSION_DENIED,
        "MANAGE_AUDIO_CONFIG_PERMISSION permission check failed");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "no system permission");

    int32_t volumeDegreeMin = -1;
    GetMinVolumeDegree(streamTypeIn, static_cast<int32_t>(DEVICE_TYPE_NONE), volumeDegreeMin);
    CHECK_AND_RETURN_RET_LOG(volumeDegree >= volumeDegreeMin && volumeDegree <= MAX_VOLUME_DEGREE, ERR_INVALID_PARAM,
        "volumeDegree:%{public}d not in range:[%{public}d, %{public}d]",
        volumeDegree, volumeDegreeMin, MAX_VOLUME_DEGREE);

    if (!AudioVolumeUtils::GetInstance().IsVolumeTypeValid(streamType)) {
        return ERR_NOT_SUPPORTED;
    }
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    if (zoneId == INVALID_ZONEID) {
        int32_t callingUid = uid != 0 ? uid : IPCSkeleton::GetCallingAppUid();
        zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(callingUid, OUTPUT_DEVICE);
    }
    bool flag = volumeFlag == VolumeFlag::FLAG_SHOW_SYSTEM_UI;
    int32_t volumeLevelMax = -1;
    GetMaxVolumeLevel(streamTypeIn, volumeLevelMax);
    int32_t volumeLevel = VolumeUtils::VolumeDegreeToLevel(volumeDegree, volumeLevelMax);
    VolumeUpdateOption info = { flag, false, uid, volumeDegree };
    int32_t ret = audioVolumeManager_.SetSystemVolumeLevelWithOption(streamType, volumeLevel, zoneId, info);
    return ret;
}

int32_t AudioPolicyServer::GetSystemVolumeDegree(int32_t streamType, int32_t uid, int32_t &volumeDegree,
    int32_t zoneId)
{
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    AudioStreamType newStreamType = static_cast<AudioStreamType>(streamType);
    if (zoneId == INVALID_ZONEID) {
        int32_t callingUid = uid != 0 ? uid : IPCSkeleton::GetCallingAppUid();
        zoneId = AudioZoneService::GetInstance().FindAudioZoneByUid(callingUid, OUTPUT_DEVICE);
    }
    volumeDegree = audioVolumeManager_.GetSystemVolumeDegreeInterface(newStreamType, zoneId);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetSystemVolumeDegreeWithDevice(int32_t streamType, int32_t deviceType,
    const std::string &networkId, int32_t &volumeDegree)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "no system permission");
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    AudioStreamType newStreamType = static_cast<AudioStreamType>(streamType);

    volumeDegree = audioVolumeManager_.GetSystemVolumeDegree(newStreamType,
        static_cast<DeviceType>(deviceType), networkId);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetMinVolumeDegree(int32_t volumeType, int32_t deviceType, int32_t &volumeDegree)
{
    volumeDegree = audioVolumeManager_.GetMinVolumeDegree(static_cast<AudioVolumeType>(volumeType),
        static_cast<DeviceType>(deviceType));
    return SUCCESS;
}

int32_t AudioPolicyServer::UpdateSafeVolumeByStrMode()
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED,
        "UpdateSafeVolumeByStrMode: No system permission");
    return audioVolumeManager_.UpdateSafeVolumeByStrMode();
}

int32_t AudioPolicyServer::FactoryResetVolumeParameters()
{
    CHECK_AND_RETURN_RET_LOG(VerifyPermission(MANAGE_AUDIO_CONFIG), ERR_PERMISSION_DENIED,
        "MANAGE_AUDIO_CONFIG_PERMISSION permission check failed");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "no system permission");

    audioVolumeManager_.FactoryResetVolumeParameters();
    return SUCCESS;
}

int32_t AudioPolicyServer::RecordBootAnimationClientStateTime(const BootAnimationInfo &info)
{
    CHECK_AND_RETURN_RET(IPCSkeleton::GetCallingAppUid() == BOOT_ANIMATION_UID, ERROR);
    CHECK_AND_RETURN_RET(info.size() == static_cast<size_t>(BootAnimationState::MAX), ERR_INVALID_PARAM);
    audioPolicyDump_.RecordBootAnimationClientStateTime(info);
    return SUCCESS;
}

bool AudioPolicyServer::IsPublishCalled() const
{
    return isPublishCalled_;
}

int32_t AudioPolicyServer::SetCustomAudioMix(const std::string &zoneName, const std::vector<AudioZoneMix> &audioMixes)
{
    AUDIO_INFO_LOG("enter");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    return AudioPipeSelector::GetPipeSelector()->SetCustomAudioMix(zoneName, audioMixes);
}

int32_t AudioPolicyServer::GetAudioSceneFromAllZones(int32_t &audioScene)
{
    audioScene = static_cast<int32_t>(audioPolicyService_.GetAudioSceneFromAllZones());
    return SUCCESS;
}

int32_t AudioPolicyServer::NotifyStreamSilentChange(int32_t callerPid, uint32_t streamId)
{
    AudioZoneService::GetInstance().NotifyStreamSilentChange(callerPid, streamId);
    return SUCCESS;
}

int32_t AudioPolicyServer::SetAudioSessionBehavior(const uint32_t behavior)
{
    if (interruptService_ == nullptr) {
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_CONFIG_NULL_POINTER, "SetAudioSessionBehavior interruptService_ is nullptr", false);
        AUDIO_ERR_LOG("interruptService_ is nullptr!");
        return ERR_UNKNOWN;
    }
    int32_t callerPid = IPCSkeleton::GetCallingPid();
    int32_t callerUid = IPCSkeleton::GetCallingAppUid();
    return interruptService_->SetAudioSessionBehavior(callerPid, behavior, callerUid);
}

int32_t AudioPolicyServer::GetActiveStreamsVolumeInfo(std::vector<ActiveStreamVolumeInfo> &activeStreamsVolumeInfo)
{
    AUDIO_INFO_LOG("enter");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    std::lock_guard<std::mutex> lock(systemVolumeMutex_);
    CHECK_AND_RETURN_RET_LOG(coreService_ != nullptr, ERR_NULL_POINTER, "coreService is nullptr");
    int32_t ret = coreService_->GetActiveStreamsVolumeInfo(activeStreamsVolumeInfo);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "GetActiveStreamsVolumeInfo failed");
    return GetAncoActiveStreamsVolumeInfo(activeStreamsVolumeInfo);
}

int32_t AudioPolicyServer::GetAncoActiveStreamsVolumeInfo(std::vector<ActiveStreamVolumeInfo> &activeStreamsVolumeInfo)
{
    std::vector<AncoPlaybackInfo> ancoPlaybackInfos;
    audioPolicyService_.GetAncoPlaybackInfo(ancoPlaybackInfos);
    for (const auto &info : ancoPlaybackInfos) {
        if (info.GetPlaybackState() != ANCO_PLAYBACK_STATE_PLAYING) {
            continue;
        }
        int32_t systemAppVolumePercentage = 0;
        audioVolumeManager_.GetSystemAppVolumePercentage(info.GetUid(), systemAppVolumePercentage);
        AudioVolumeType volumeType = VolumeUtils::GetVolumeTypeFromStreamUsage(
            static_cast<StreamUsage>(info.GetUsage()));
        ActiveStreamVolumeInfo activeStreamVolumeInfo {volumeType, systemAppVolumePercentage, info.GetUid()};
        if (std::find(activeStreamsVolumeInfo.begin(), activeStreamsVolumeInfo.end(),
            activeStreamVolumeInfo) == activeStreamsVolumeInfo.end()) {
            activeStreamsVolumeInfo.push_back(activeStreamVolumeInfo);
        }
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::SetAudioZoneVolumeConfig(const std::string &zoneName,
    const std::vector<AudioZoneVolumeConfig> &configs)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    return audioVolumeManager_.SetAudioZoneVolumeConfig(zoneName, configs);
}

int32_t AudioPolicyServer::TriggerAudioZoneVolumeSync()
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    audioVolumeManager_.TriggerAudioZoneVolumeSync(DEFAULT_ZONEID);
    const std::vector<std::shared_ptr<AudioZoneDescriptor>> audioZones
        = AudioZoneService::GetInstance().GetAllAudioZone();
    for (const auto &zone : audioZones) {
        audioVolumeManager_.TriggerAudioZoneVolumeSync(zone->zoneId_);
    }
    return SUCCESS;
}

int32_t AudioPolicyServer::IsAudioSeparationEffectSupported(bool &ret)
{
    bool hasSystemPermission = PermissionUtil::VerifySystemPermission();
    if (!hasSystemPermission) {
        ret = false;
        return ERR_SYSTEM_PERMISSION_DENIED;
    }
    ret = audioEffectService_.IsAudioSeparationEffectSupported();
    return SUCCESS;
}

int32_t AudioPolicyServer::SetAudioSeparationEffectEnabled(bool enabled, int32_t uid, int64_t streamId)
{
    CHECK_AND_RETURN_RET_LOG(VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS),
        ERR_PERMISSION_DENIED, "MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    int32_t ret = audioEffectService_.SetAudioSeparationEffectEnabled(enabled, uid, streamId);
    if (ret == AUDIO_OK && audioPolicyServerHandler_ != nullptr) {
        audioPolicyServerHandler_->SendAudioSeparationEffectEnabledChangeEvent(enabled);
    }
    return ret;
}

int32_t AudioPolicyServer::SetAudioSeparationEffectVolume(int32_t type, double volume)
{
    CHECK_AND_RETURN_RET_LOG(VerifyPermission(MANAGE_SYSTEM_AUDIO_EFFECTS),
        ERR_PERMISSION_DENIED, "MANAGE_SYSTEM_AUDIO_EFFECTS permission check failed");
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "No system permission");
    return audioEffectService_.SetAudioSeparationEffectVolume(static_cast<AudioSeparationVolumeType>(type), volume);
}

int32_t AudioPolicyServer::CreateLoopback(int32_t mode, int32_t type,
    const sptr<IRemoteObject> &cbObject, sptr<IRemoteObject> &loopback, int32_t &ret)
{
    ret = ERR_INVALID_PARAM;
    CHECK_AND_RETURN_RET_LOG(loopbackManager_ != nullptr, SUCCESS, "loopbackManager is nullptr");
    CHECK_AND_RETURN_RET_LOG(cbObject != nullptr, SUCCESS, "cbObject is nullptr");

    sptr<ILoopbackCallback> callbackProxy = iface_cast<ILoopbackCallback>(cbObject);
    CHECK_AND_RETURN_RET_LOG(callbackProxy != nullptr, SUCCESS, "iface_cast ILoopbackCallback failed");

    LoopbackType loopbackType = static_cast<LoopbackType>(type);
    if (loopbackType != LOOPBACK_TYPE_NORMAL) {
        ret = ERR_SYSTEM_PERMISSION_DENIED;
        CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), SUCCESS, "no system permission");
    }
    int32_t pid = IPCSkeleton::GetCallingPid();
    ret = loopbackManager_->CreateLoopback(static_cast<AudioLoopbackMode>(mode),
        loopbackType, callbackProxy, loopback, pid);
    return SUCCESS;
}

int32_t AudioPolicyServer::DestroyLoopback(int32_t type, int32_t &ret)
{
    CHECK_AND_RETURN_RET_LOG(loopbackManager_ != nullptr, ERR_NULL_POINTER, "loopbackManager is nullptr");
    int32_t pid = IPCSkeleton::GetCallingPid();
    ret = loopbackManager_->DestroyLoopback(static_cast<LoopbackType>(type), pid);
    return SUCCESS;
}

int32_t AudioPolicyServer::GetAppBackGroundState(int32_t pid, bool &isBack)
{
    int32_t callingUid = IPCSkeleton::GetCallingAppUid();
    int32_t callingPid = IPCSkeleton::GetCallingPid();
    if (callingUid != MEDIA_SERVICE_UID && pid != callingPid) {
        AUDIO_ERR_LOG("permission denied, callingUid: %{public}d, callingPid: %{public}d, pid: %{public}d",
            callingUid, callingPid, pid);
        return ERR_PERMISSION_DENIED;
    }
    AppExecFwk::RunningProcessInfo processInfo;
    int32_t ret = appManager_.GetRunningProcessInfoByPid(pid, processInfo);
    CHECK_AND_RETURN_RET_LOG(ret == AppExecFwk::AppMgrResultCode::RESULT_OK, ERR_INVALID_PARAM,
        "GetRunningProcessInfoByPid failed, pid: %{public}d", pid);
    isBack = !(processInfo.state_ == AppExecFwk::AppProcessState::APP_STATE_FOREGROUND);
    AUDIO_INFO_LOG("pid: %{public}d, isBack: %{public}d", pid, isBack);
    return SUCCESS;
}

int32_t AudioPolicyServer::EnableSystemRecordController(bool show, const SystemRecordControllerConfig &config,
    const sptr<IRemoteObject> &object)
{
    int32_t uid = IPCSkeleton::GetCallingAppUid();
    int32_t pid = IPCSkeleton::GetCallingPid();
    if (show) {
        sptr<AudioServerDeathRecipient> recipient = new AudioServerDeathRecipient(pid, uid);
        CHECK_AND_RETURN_RET_LOG(recipient && object, ERR_INVALID_PARAM, "recipient/remote object is null");
        recipient->SetNotifyCb([](pid_t pid, pid_t uid) {
            AudioRecordController::GetInstance().OnAppDied(uid, pid);
        });
        object->AddDeathRecipient(recipient);
    }
    return AudioRecordController::GetInstance().EnableSystemRecordController(show, config, uid, pid);
}

int32_t AudioPolicyServer::FetchOutputDevicesByFilter(int32_t usage, int32_t bypass,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs)
{
    CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(),
        ERR_SYSTEM_PERMISSION_DENIED, "no system permission");
    FetchDeviceInfo info = {static_cast<StreamUsage>(usage), "FetchOutputDevicesByFilter",
                            static_cast<RouterType>(bypass)};
    descs = audioRouterCenter_.FetchOutputDevices(info);
    return SUCCESS;
}

} // namespace AudioStandard
} // namespace OHOS
