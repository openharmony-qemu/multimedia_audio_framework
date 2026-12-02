/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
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
#define LOG_TAG "AudioPolicyServerHandler"
#endif

#include "audio_policy_server_handler.h"
#include "audio_policy_service.h"
#include "audio_core_service.h"
#include "istandard_audio_routing_manager_listener.h"
#include "iaudio_policy_client.h"
#include "audio_policy_client_holder.h"
#include "audio_policy_manager_listener.h"
#include "audio_bundle_manager.h"
#include "audio_active_device.h"
#include "audio_zone_service.h"
#include "audio_policy_utils.h"
#include "audio_info.h"
#include "stream_dfx_manager.h"
#include "ipc_skeleton.h"
#include "audio_utils.h"
#include "os_account_manager.h"

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B87
namespace OHOS {
namespace AudioStandard {
constexpr int32_t RSS_UID = 1096;
static const int32_t FOCUS_REQUESTED_TIMEOUT_SECONDS = 60;

static std::string GeneratePidsStrForPrinting(
    const std::unordered_map<int32_t, std::shared_ptr<AudioPolicyClientHolder>> &unorderedMap)
{
    std::string retString = "[";
    for (const auto &[pid, iAudioPolicyClient] : unorderedMap) {
        retString += (std::to_string(pid) + ',');
    }
    retString += ']';
    return retString;
}

AudioPolicyServerHandler::AudioPolicyServerHandler() : AppExecFwk::EventHandler(
    AppExecFwk::EventRunner::Create("OS_APAsyncRunner", AppExecFwk::ThreadMode::FFRT))
{
    AUDIO_DEBUG_LOG("ctor");
}

AudioPolicyServerHandler::~AudioPolicyServerHandler()
{
    AUDIO_WARNING_LOG("dtor should not happen");
};

void AudioPolicyServerHandler::Init(std::shared_ptr<IAudioInterruptEventDispatcher> dispatcher)
{
    interruptEventDispatcher_ = dispatcher;
}

void AudioPolicyServerHandler::AddAudioPolicyClientProxyMap(int32_t clientPid,
    const std::shared_ptr<AudioPolicyClientHolder> &cb)
{
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    if (cb != nullptr) {
        cb->tokenId_ = IPCSkeleton::GetCallingTokenID();
        AUDIO_INFO_LOG("clientPid [%{public}d] tokenId [%{public}u]", clientPid, cb->tokenId_);
    }
    auto [it, res] = audioPolicyClientProxyAPSCbsMap_.try_emplace(clientPid, cb);
    if (!res) {
        if (cb == it->second) {
            AUDIO_WARNING_LOG("Duplicate registration");
        } else {
            AUDIO_ERR_LOG("client registers multiple callbacks, the callback may be lost.");
        }
    }
    pidsStrForPrinting_ = GeneratePidsStrForPrinting(audioPolicyClientProxyAPSCbsMap_);
    AUDIO_INFO_LOG("group data num [%{public}zu] pid [%{public}d] map %{public}s",
        audioPolicyClientProxyAPSCbsMap_.size(), clientPid, pidsStrForPrinting_.c_str());
}

void AudioPolicyServerHandler::RemoveAudioPolicyClientProxyMap(pid_t clientPid)
{
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    audioPolicyClientProxyAPSCbsMap_.erase(clientPid);
    clientCallbacksMap_.erase(clientPid);
    clientSystemVolumeFilterMap_.erase(clientPid);
    pidUidMap_.erase(clientPid);
    pidsStrForPrinting_ = GeneratePidsStrForPrinting(audioPolicyClientProxyAPSCbsMap_);
    AUDIO_INFO_LOG("RemoveAudioPolicyClientProxyMap, group data num [%{public}zu] map %{public}s",
        audioPolicyClientProxyAPSCbsMap_.size(), pidsStrForPrinting_.c_str());
}

void AudioPolicyServerHandler::AddExternInterruptCbsMap(int32_t clientId,
    const std::shared_ptr<AudioInterruptCallback> &callback)
{
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    amInterruptCbsMap_[clientId] = callback;
    AUDIO_INFO_LOG("AddExternInterruptCbsMap, group data num [%{public}zu]",
        amInterruptCbsMap_.size());
}

int32_t AudioPolicyServerHandler::RemoveExternInterruptCbsMap(int32_t clientId)
{
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    if (amInterruptCbsMap_.erase(clientId) == 0) {
        AUDIO_ERR_LOG("RemoveExternInterruptCbsMap client %{public}d not present", clientId);
        return ERR_INVALID_OPERATION;
    }
    return SUCCESS;
}

void AudioPolicyServerHandler::AddAvailableDeviceChangeMap(int32_t clientId, const AudioDeviceUsage usage,
    const std::shared_ptr<AudioPolicyManagerListenerCallback> &callback)
{
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    if (callback != nullptr) {
        callback->tokenId_ = IPCSkeleton::GetCallingTokenID();
        AUDIO_INFO_LOG("clientId [%{public}d] tokenId [%{public}u]", clientId, callback->tokenId_);
    }
    availableDeviceChangeCbsMap_[{clientId, usage}] = callback;
    AUDIO_INFO_LOG("AddAvailableDeviceChangeMap, group data num [%{public}zu]", availableDeviceChangeCbsMap_.size());
}

void AudioPolicyServerHandler::RemoveAvailableDeviceChangeMap(const int32_t clientId, AudioDeviceUsage usage)
{
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    if (availableDeviceChangeCbsMap_.erase({clientId, usage}) == 0) {
        AUDIO_INFO_LOG("client not present in %{public}s", __func__);
    }
    // for routing manager napi remove all device change callback
    if (usage == AudioDeviceUsage::D_ALL_DEVICES) {
        for (auto it = availableDeviceChangeCbsMap_.begin(); it != availableDeviceChangeCbsMap_.end();) {
            if ((*it).first.first == clientId) {
                it = availableDeviceChangeCbsMap_.erase(it);
            } else {
                it++;
            }
        }
    }
    AUDIO_INFO_LOG("RemoveAvailableDeviceChangeMap, group data num [%{public}zu]",
        availableDeviceChangeCbsMap_.size());
}

void AudioPolicyServerHandler::AddDistributedRoutingRoleChangeCbsMap(int32_t clientId,
    const sptr<IStandardAudioRoutingManagerListener> &callback)
{
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    if (callback != nullptr) {
        distributedRoutingRoleChangeCbsMap_[clientId] = callback;
    }
    AUDIO_DEBUG_LOG("SetDistributedRoutingRoleCallback: distributedRoutingRoleChangeCbsMap_ size: %{public}zu",
        distributedRoutingRoleChangeCbsMap_.size());
}

int32_t AudioPolicyServerHandler::RemoveDistributedRoutingRoleChangeCbsMap(int32_t clientId)
{
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    if (distributedRoutingRoleChangeCbsMap_.erase(clientId) == 0) {
        AUDIO_ERR_LOG("RemoveDistributedRoutingRoleChangeCbsMap clientPid %{public}d not present", clientId);
        return ERR_INVALID_OPERATION;
    }

    AUDIO_DEBUG_LOG("UnsetDistributedRoutingRoleCallback: distributedRoutingRoleChangeCbsMap_ size: %{public}zu",
        distributedRoutingRoleChangeCbsMap_.size());
    return SUCCESS;
}

bool AudioPolicyServerHandler::SendDeviceChangedCallback(
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc, bool isConnected, const int32_t zoneId)
{
    Trace trace("AudioPolicyServerHandler::SendDeviceChangedCallback");
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->deviceChangeAction.type = isConnected ? DeviceChangeType::CONNECT : DeviceChangeType::DISCONNECT;
    eventContextObj->deviceChangeAction.deviceDescriptors = desc;
    eventContextObj->zoneId = zoneId;

    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::AUDIO_DEVICE_CHANGE, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendDeviceChangedCallback event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendDeviceInfoUpdatedCallback(
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->deviceChangeAction.deviceDescriptors = desc;

    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::AUDIO_DEVICE_INFO_UPDATE, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendDeviceInfoUpdatedCallback event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendPreferredDeviceSetEvent(const PreferredType preferredType,
    const std::shared_ptr<AudioDeviceDescriptor> &deviceDesc, const int32_t uid, const std::string &caller)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->preferredType_ = preferredType;
    eventContextObj->descriptor = deviceDesc;
    eventContextObj->uid_ = uid;
    eventContextObj->caller_ = caller;

    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::PREFERRED_DEVICE_SET, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send PreferredDeviceUpdated event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendMicrophoneBlockedCallback(
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc, DeviceBlockStatus status)
{
    Trace trace("AudioPolicyServerHandler::SendMicrophoneBlockedCallback");
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->microphoneBlockedInfo.blockStatus = status;
    eventContextObj->microphoneBlockedInfo.devices = desc;

    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::MICROPHONE_BLOCKED, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendMicrophoneBlockedCallback event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendAvailableDeviceChange(
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &desc, bool isConnected, const int32_t zoneId)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->deviceChangeAction.type = isConnected ? DeviceChangeType::CONNECT : DeviceChangeType::DISCONNECT;
    eventContextObj->deviceChangeAction.deviceDescriptors = desc;
    eventContextObj->zoneId = zoneId;

    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::AVAILABLE_AUDIO_DEVICE_CHANGE,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendAvailableDeviceChange event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendVolumeKeyEventCallback(const VolumeEvent &volumeEvent, const int32_t zoneId)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    if (volumeEvent.volumeType == AudioStreamType::STREAM_VOICE_CALL_ASSISTANT) {
        return false;
    }
    if (volumeEvent.volumeType == AudioStreamType::STREAM_NOTIFICATION &&
        VolumeUtils::IsNotificationFollowRingtone()) {
        AUDIO_INFO_LOG("NotificationFollowRingtone is true. No need send notification event.");
        return false;
    }

    eventContextObj->volumeEvent = volumeEvent;
    eventContextObj->zoneId = zoneId;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::VOLUME_KEY_EVENT, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendVolumeKeyEventCallback event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendVolumeDegreeEventCallback(const VolumeEvent &volumeEvent, const int32_t zoneId)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    if (volumeEvent.volumeType == AudioStreamType::STREAM_VOICE_CALL_ASSISTANT) {
        return false;
    }
    if (volumeEvent.volumeType == AudioStreamType::STREAM_NOTIFICATION &&
        VolumeUtils::IsNotificationFollowRingtone()) {
        AUDIO_INFO_LOG("NotificationFollowRingtone is true. No need send notification event.");
        return false;
    }

    eventContextObj->volumeEvent = volumeEvent;
    eventContextObj->zoneId = zoneId;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::VOLUME_DEGREE_EVENT, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "send event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendVolumeLimitExceededCallback(const VolumeLimitExceedEvent &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->volumeLimitExceedEvent = event;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(
        EventAudioServerCmd::VOLUME_LIMIT_EXCEEDED_EVENT, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "send event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendAudioSessionDeactiveCallback(
    const std::pair<int32_t, AudioSessionDeactiveEvent> &sessionDeactivePair)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->sessionDeactivePair = sessionDeactivePair;
    lock_guard<mutex> runnerlock(runnerMutex_);
    AUDIO_INFO_LOG("Send AudioSessionDeactiveCallback pid %{public}d", sessionDeactivePair.first);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::AUDIO_SESSION_DEACTIVE_EVENT,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendAudioSessionDeactiveCallback event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendAudioFocusInfoChangeCallback(int32_t callbackCategory,
    const AudioInterrupt &audioInterrupt, const std::list<std::pair<AudioInterrupt, AudioFocuState>> &focusInfoList)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->audioInterrupt = audioInterrupt;
    eventContextObj->focusInfoList = focusInfoList;
    bool ret = false;

    lock_guard<mutex> runnerlock(runnerMutex_);
    if (callbackCategory == FocusCallbackCategory::REQUEST_CALLBACK_CATEGORY) {
        ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::REQUEST_CATEGORY_EVENT, eventContextObj));
        CHECK_AND_RETURN_RET_LOG(ret, ret, "Send REQUEST_CATEGORY_EVENT event failed");
    } else if (callbackCategory == FocusCallbackCategory::ABANDON_CALLBACK_CATEGORY) {
        ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::ABANDON_CATEGORY_EVENT, eventContextObj));
        CHECK_AND_RETURN_RET_LOG(ret, ret, "Send ABANDON_CATEGORY_EVENT event failed");
    }
    ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::FOCUS_INFOCHANGE, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send FOCUS_INFOCHANGE event failed");

    return ret;
}

bool AudioPolicyServerHandler::SendRingerModeUpdatedCallback(const AudioRingerMode &ringMode)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->ringMode = ringMode;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::RINGER_MODEUPDATE_EVENT, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send RINGER_MODEUPDATE_EVENT event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendActiveVolumeTypeChangeCallback(const AudioVolumeType &volumeType)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->volumeType = volumeType;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::ACTIVE_VOLUME_TYPE_CHANGE_EVENT,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send ACTIVE_VOLUME_TYPE_CHANGE_EVENT event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendSelfAppVolumeChangeCallback(int32_t appUid, const VolumeEvent &volumeEvent)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->appUid = appUid;
    eventContextObj->volumeEvent = volumeEvent;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::SELF_APP_VOLUME_CHANGE_EVENT,
        eventContextObj));
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(ret == SUCCESS, ret,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            ERR_VOLUME_CALLBACK_FAILED, "Send SELF_APP_VOLUME_CHANGE_EVENT event failed", false),
        "Send SELF_APP_VOLUME_CHANGE_EVENT event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendSystemAppVolumeChangeCallback(int32_t appUid, const VolumeEvent &volumeEvent)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->appUid = appUid;
    eventContextObj->volumeEvent = volumeEvent;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::SYSTEM_APP_VOLUME_CHANGE_EVENT,
        eventContextObj));
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(ret, ret,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            ERR_VOLUME_CALLBACK_FAILED, "Send SYSTEM_APP_VOLUME_CHANGE_EVENT event failed", false),
        "Send SYSTEM_APP_VOLUME_CHANGE_EVENT event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendMicStateUpdatedCallback(const MicStateChangeEvent &micStateChangeEvent)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->micStateChangeEvent = micStateChangeEvent;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::MIC_STATE_CHANGE_EVENT, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send MIC_STATE_CHANGE_EVENT event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendMicStateWithClientIdCallback(const MicStateChangeEvent &micStateChangeEvent,
    int32_t clientId)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->micStateChangeEvent = micStateChangeEvent;
    eventContextObj->clientId = clientId;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::MIC_STATE_CHANGE_EVENT_WITH_CLIENTID,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send MIC_STATE_CHANGE_EVENT_WITH_CLIENTID event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendRecordControllerEnabledChangeCallback(
    const SystemRecordControllerChangeInfo &changeInfo)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->recordControllerChangeInfo = changeInfo;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(
        EventAudioServerCmd::RECORD_CONTROLLER_ENABLED_CHANGE_EVENT, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send RECORD_CONTROLLER_ENABLED_CHANGE_EVENT event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendInterruptEventInternalCallback(const InterruptEventInternal &interruptEvent)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->interruptEvent = interruptEvent;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::INTERRUPT_EVENT, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send INTERRUPT_EVENT event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendInterruptEventWithStreamIdCallback(const InterruptEventInternal &interruptEvent,
    const uint32_t &streamId)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(eventContextObj != nullptr, false,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            INTERRUPT_CALLBACK_NULL_POINTER, "EventContextObj get nullptr", false),
        "EventContextObj get nullptr");
    eventContextObj->interruptEvent = interruptEvent;
    eventContextObj->sessionId = streamId;
    lock_guard<mutex> runnerlock(runnerMutex_);
    AUDIO_INFO_LOG("Send interrupt event with streamId callback, streamId = %{public}u", streamId);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::INTERRUPT_EVENT_WITH_STREAMID,
        eventContextObj));
    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(ret, ret,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            INTERRUPT_CALLBACK_NULL_POINTER, "Send INTERRUPT_EVENT_WITH_STREAMID event failed", false),
        "Send INTERRUPT_EVENT_WITH_STREAMID event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendInterruptEventCallbackForAudioSession(const InterruptEventInternal &interruptEvent,
    const AudioInterrupt &audioInterrupt)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->interruptEvent = interruptEvent;
    eventContextObj->audioInterrupt = audioInterrupt;
    lock_guard<mutex> runnerlock(runnerMutex_);
    AUDIO_INFO_LOG("Send InterruptEventCallbackForAudioSession pid %{public}d", audioInterrupt.pid);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::INTERRUPT_EVENT_FOR_AUDIO_SESSION,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send INTERRUPT_EVENT_FOR_AUDIO_SESSION event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendInterruptEventWithClientIdCallback(const InterruptEventInternal &interruptEvent,
    const int32_t &clientId)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->interruptEvent = interruptEvent;
    eventContextObj->clientId = clientId;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::INTERRUPT_EVENT_WITH_CLIENTID,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send INTERRUPT_EVENT_WITH_CLIENTID event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendPreferredOutputDeviceUpdated()
{
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(
        EventAudioServerCmd::PREFERRED_OUTPUT_DEVICE_UPDATED));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendPreferredOutputDeviceUpdated event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendPreferredInputDeviceUpdated()
{
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::PREFERRED_INPUT_DEVICE_UPDATED));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendPreferredInputDeviceUpdated event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendDistributedRoutingRoleChange(
    const std::shared_ptr<AudioDeviceDescriptor> descriptor, const CastType &type)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->descriptor = descriptor;
    eventContextObj->type = type;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::DISTRIBUTED_ROUTING_ROLE_CHANGE,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendDistributedRoutingRoleChange event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendAudioSessionDeviceChange(
    const AudioStreamDeviceChangeReason changeReason, int callerPid)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->reason_ = changeReason;
    eventContextObj->callerPid_ = callerPid;

    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::SESSION_DEVICE_CHANGE,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendAudionSessionOutputDeviceChange event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendAudioSessionInputDeviceChange(
    const AudioStreamDeviceChangeReason changeReason, int callerPid)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->reason_ = changeReason;
    eventContextObj->callerPid_ = callerPid;

    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::SESSION_INPUT_DEVICE_CHANGE,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendAudionSessionInputDeviceChange event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendRendererInfoEvent(
    const std::vector<std::shared_ptr<AudioRendererChangeInfo>> &audioRendererChangeInfos)
{
    std::vector<std::shared_ptr<AudioRendererChangeInfo>> rendererChangeInfos;
    for (const auto &changeInfo : audioRendererChangeInfos) {
        rendererChangeInfos.push_back(std::make_shared<AudioRendererChangeInfo>(*changeInfo));
    }

    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->audioRendererChangeInfos = move(rendererChangeInfos);

    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::RENDERER_INFO_EVENT,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendRendererInfoEvent event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendCapturerInfoEvent(
    const std::vector<std::shared_ptr<AudioCapturerChangeInfo>> &audioCapturerChangeInfos)
{
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> capturerChangeInfos;
    for (const auto &changeInfo : audioCapturerChangeInfos) {
        capturerChangeInfos.push_back(std::make_shared<AudioCapturerChangeInfo>(*changeInfo));
    }

    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->audioCapturerChangeInfos = move(capturerChangeInfos);

    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::CAPTURER_INFO_EVENT,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendRendererInfoEvent event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendRendererDeviceChangeEvent(const int32_t clientPid, const uint32_t sessionId,
    const AudioDeviceDescriptor &outputDeviceInfo, const AudioStreamDeviceChangeReasonExt reason,
    const AudioDeviceDescriptor &preOutputDeviceInfo)
{
    std::shared_ptr<RendererDeviceChangeEvent> eventContextObj = std::make_shared<RendererDeviceChangeEvent>(
        clientPid, sessionId, outputDeviceInfo, reason, preOutputDeviceInfo);
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");

    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::RENDERER_DEVICE_CHANGE_EVENT,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "SendRendererDeviceChangeEvent event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendCapturerCreateEvent(AudioCapturerInfo capturerInfo,
    AudioStreamInfo streamInfo, uint64_t sessionId, bool isSync, int32_t &error)
{
    auto eventContextObj = std::make_shared<CapturerCreateEvent>(capturerInfo, streamInfo, sessionId, SUCCESS);
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");

    bool ret;
    if (isSync) {
        ret = SendSyncEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::ON_CAPTURER_CREATE,
            eventContextObj));
        error = eventContextObj->error_;
    } else {
        ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::ON_CAPTURER_CREATE,
            eventContextObj));
        error = SUCCESS;
    }
    CHECK_AND_RETURN_RET_LOG(ret, ret, "failed");
    return ret;
}

bool AudioPolicyServerHandler::SendCapturerRemovedEvent(uint64_t sessionId, bool isSync)
{
    auto eventContextObj = std::make_shared<uint64_t>(sessionId);
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");

    bool ret;
    if (isSync) {
        ret = SendSyncEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::ON_CAPTURER_REMOVED,
            eventContextObj));
    } else {
        ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::ON_CAPTURER_REMOVED,
            eventContextObj));
    }
    CHECK_AND_RETURN_RET_LOG(ret, ret, "failed");
    return ret;
}

bool AudioPolicyServerHandler::SendWakeupCloseEvent(bool isSync)
{
    bool ret;
    if (isSync) {
        ret = SendSyncEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::ON_WAKEUP_CLOSE));
    } else {
        ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::ON_WAKEUP_CLOSE));
    }
    CHECK_AND_RETURN_RET_LOG(ret, ret, "failed");
    return ret;
}

bool AudioPolicyServerHandler::SendRecreateRendererStreamEvent(
    int32_t clientId, uint32_t sessionID, uint32_t routeFlag, const AudioStreamDeviceChangeReasonExt reason)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->clientId = clientId;
    eventContextObj->sessionId = sessionID;
    eventContextObj->reason_ = reason;
    eventContextObj->routeFlag = routeFlag;
    return SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::RECREATE_RENDERER_STREAM_EVENT,
        eventContextObj));
}

bool AudioPolicyServerHandler::SendRecreateCapturerStreamEvent(
    int32_t clientId, uint32_t sessionID, uint32_t routeFlag, const AudioStreamDeviceChangeReasonExt reason)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->clientId = clientId;
    eventContextObj->sessionId = sessionID;
    eventContextObj->reason_ = reason;
    eventContextObj->routeFlag = routeFlag;
    return SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::RECREATE_CAPTURER_STREAM_EVENT,
        eventContextObj));
}

bool AudioPolicyServerHandler::SendNnStateChangeCallback(const int32_t &state)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->nnState = state;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::NN_STATE_CHANGE, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send NN_STATE_CHANGE event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendHeadTrackingDeviceChangeEvent(
    const std::unordered_map<std::string, bool> &changeInfo)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->headTrackingDeviceChangeInfo = changeInfo;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::HEAD_TRACKING_DEVICE_CHANGE,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send HEAD_TRACKING_DEVICE_CHANGE event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendSpatializatonEnabledChangeEvent(const bool &enabled)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->spatializationEnabled = enabled;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::SPATIALIZATION_ENABLED_CHANGE,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send SPATIALIZATION_ENABLED_CHANGE event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendDeviceConfigChangedEvent(const std::shared_ptr<AudioDeviceDescriptor>
    &selectedAudioDevice)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->descriptor = selectedAudioDevice;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::DEVICE_CONFIG_CHANGED,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send DEVICE_CONFIG_CHANGED event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendSpatializatonEnabledChangeForAnyDeviceEvent(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, const bool &enabled)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->spatializationEnabled = enabled;
    eventContextObj->descriptor = selectedAudioDevice;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::SPATIALIZATION_ENABLED_CHANGE_FOR_ANY_DEVICE,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send SPATIALIZATION_ENABLED_CHANGE event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendSpatializatonEnabledChangeForCurrentDeviceEvent(const bool &enabled)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->spatializationEnabled = enabled;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(
        EventAudioServerCmd::SPATIALIZATION_ENABLED_CHANGE_FOR_CURRENT_DEVICE, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send SPATIALIZATION_ENABLED_CHANGE_FOR_CURRENT_DEVICE event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendAdaptiveSpatialRenderingEnabledChangeForAnyDeviceEvent(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, const bool &enabled)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->adaptiveSpatialRenderingEnabled = enabled;
    eventContextObj->descriptor = selectedAudioDevice;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(
        EventAudioServerCmd::ADAPTIVE_SPATIAL_RENDERING_ENABLED_CHANGE_FOR_ANY_DEVICE, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send ADAPTIVE_SPATIAL_RENDERING_ENABLED_CHANGE_FOR_ANY_DEVICE event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendSpatialAudioSourceTypeChangeEvent(SpatialAudioSourceType mode)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->mode = mode;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(
        EventAudioServerCmd::EFFECT_MODE_CHANGE_FOR_ANY_DEVICE, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send EFFECT_MODE_CHANGE_FOR_ANY_DEVICE event failed");
    AUDIO_INFO_LOG("Send EFFECT_MODE_CHANGE_FOR_ANY_DEVICE event %{public}d", mode);
    return ret;
}

bool AudioPolicyServerHandler::SendPersonalizedSpatializationEnabledChangeForAnyDeviceEvent(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, const bool &enabled)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->personalizedSpatializationEnabled = enabled;
    eventContextObj->descriptor = selectedAudioDevice;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(
        EventAudioServerCmd::PERSONALIZED_SPATIALIZATION_ENABLED_CHANGE_FOR_ANY_DEVICE, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send PERSONALIZED_SPATIALIZATION_ENABLED_CHANGE_FOR_ANY_DEVICE event failed");
    AUDIO_INFO_LOG("Send PERSONALIZED_SPATIALIZATION_ENABLED_CHANGE_FOR_ANY_DEVICE event");
    return ret;
}

bool AudioPolicyServerHandler::SendAudioSeparationEffectEnabledChangeEvent(const bool &enabled)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->audioSeparationEffectEnabled = enabled;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(
        EventAudioServerCmd::AUDIO_SEPARATION_EFFECT_ENABLED_CHANGE, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send AUDIO_SEPARATION_EFFECT_ENABLED_CHANGE event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendHeadTrackingEnabledChangeEvent(const bool &enabled)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->headTrackingEnabled = enabled;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::HEAD_TRACKING_ENABLED_CHANGE,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send HEAD_TRACKING_ENABLED_CHANGE event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendAudioSceneChangeEvent(const AudioScene &audioScene)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->audioScene = audioScene;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::AUDIO_SCENE_CHANGE,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send HEAD_TRACKING_ENABLED_CHANGE event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendHeadTrackingEnabledChangeForAnyDeviceEvent(
    const std::shared_ptr<AudioDeviceDescriptor> &selectedAudioDevice, const bool &enabled)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->headTrackingEnabled = enabled;
    eventContextObj->descriptor = selectedAudioDevice;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::HEAD_TRACKING_ENABLED_CHANGE_FOR_ANY_DEVICE,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send HEAD_TRACKING_ENABLED_CHANGE event failed");
    return ret;
}

bool AudioPolicyServerHandler::SendFormatUnsupportedErrorEvent(const AudioErrors &errorCode)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->errorCode = errorCode;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::FORMAT_UNSUPPORTED_ERROR, eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send FORMAT_UNSUPPORTED_ERROR event failed");
    return ret;
}

bool AudioPolicyServerHandler::CheckCallbackTokenId(
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs, uint32_t callbackTokenId)
{
    CHECK_AND_RETURN_RET_LOG(deviceDescs.size() > 0, true, "deviceDescriptors is empty");
    uint32_t deviceTokenId = deviceDescs[0]->deviceTokenId_;
    CHECK_AND_RETURN_RET(deviceTokenId != 0, true);
    AUDIO_INFO_LOG("deviceTokenId: %{public}u, callbackTokenId: %{public}u", deviceTokenId, callbackTokenId);
    return deviceTokenId == callbackTokenId;
}

#ifdef MULTI_USER_ZONE
bool AudioPolicyServerHandler::CheckCallbackVisibleMode(
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs, int32_t pid, int32_t zoneId,
    bool isSystemService)
{
    CHECK_AND_RETURN_RET_LOG(deviceDescs.size() > 0 && deviceDescs[0] != nullptr, true, "deviceDescriptors is empty");
    VisibleMode visibleMode = deviceDescs[0]->visibleMode_;
    AUDIO_INFO_LOG("visibleMode: %{public}d", visibleMode);
    CHECK_AND_RETURN_RET(visibleMode != GLOBAL_VISIBLE, true);

    AUDIO_INFO_LOG("isSystemService: %{public}d", isSystemService);
    CHECK_AND_RETURN_RET(visibleMode != SYSTEM_SERVICE_VISIBLE, isSystemService);

    CHECK_AND_RETURN_RET_LOG(pidUidMap_.count(pid) > 0, false, "can not find pid %{public}d in map", pid);
    int32_t uid = pidUidMap_[pid];
    int32_t zoneIdByUid = AudioZoneService::GetInstance().FindAudioZoneByUid(uid);
    AUDIO_INFO_LOG("uid: %{public}d, zoneIdByUserId: %{public}d, targetZoneId: %{public}d",
        uid, zoneIdByUid, zoneId);
    return zoneId == zoneIdByUid || isSystemService;
}
#endif

void AudioPolicyServerHandler::HandleDeviceChangedCallback(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        if (it->second && eventContextObj->deviceChangeAction.deviceDescriptors.size() > 0) {
            DeviceChangeAction deviceChangeAction = eventContextObj->deviceChangeAction;
#ifdef MULTI_BUS_ENABLE
            if (!(it->second->hasSystemPermission_)) {
                AudioPolicyUtils::GetInstance().FilterSystemDevices(deviceChangeAction.deviceDescriptors);
                CHECK_AND_CONTINUE(deviceChangeAction.deviceDescriptors.size() > 0);
            }
#endif
            if (!(it->second->hasBTPermission_)) {
                AudioPolicyService::GetAudioPolicyService().
                    UpdateDescWhenNoBTPermission(deviceChangeAction.deviceDescriptors);
            }
            if (clientCallbacksMap_.count(it->first) > 0 &&
                clientCallbacksMap_[it->first].count(CALLBACK_SET_DEVICE_CHANGE) > 0 &&
                clientCallbacksMap_[it->first][CALLBACK_SET_DEVICE_CHANGE]) {
                auto deviceDescs = deviceChangeAction.deviceDescriptors;
                auto tokenId = it->second->tokenId_;
                CHECK_AND_CONTINUE(CheckCallbackTokenId(deviceDescs, tokenId));
#ifdef MULTI_USER_ZONE
                int32_t pid = it->first;
                int32_t zoneId = eventContextObj->zoneId;
                auto isSystemService = it->second->isSystemService_;
                CHECK_AND_CONTINUE(CheckCallbackVisibleMode(deviceDescs, pid, zoneId, isSystemService));
#endif
                AUDIO_INFO_LOG("Send DeviceChange deviceType[%{public}d] change to clientPid[%{public}d]",
                    deviceChangeAction.deviceDescriptors[0]->deviceType_, it->first);
                it->second->OnDeviceChange(deviceChangeAction);
            }
        }
    }
}

void AudioPolicyServerHandler::HandleDeviceInfoUpdatedCallback(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        if (it->second && eventContextObj->deviceChangeAction.deviceDescriptors.size() > 0) {
            DeviceChangeAction deviceChangeAction = eventContextObj->deviceChangeAction;
            if (!(it->second->hasBTPermission_)) {
                AudioPolicyService::GetAudioPolicyService().
                    UpdateDescWhenNoBTPermission(deviceChangeAction.deviceDescriptors);
            }
            if (clientCallbacksMap_.count(it->first) > 0 &&
                clientCallbacksMap_[it->first].count(CALLBACK_SET_DEVICE_INFO_UPDATE) > 0 &&
                clientCallbacksMap_[it->first][CALLBACK_SET_DEVICE_INFO_UPDATE]) {
                AUDIO_INFO_LOG("Send DeviceInfoUpdate deviceType[%{public}d] change to clientPid[%{public}d]",
                    deviceChangeAction.deviceDescriptors[0]->deviceType_, it->first);
                it->second->OnDeviceInfoUpdate(deviceChangeAction);
            }
        }
    }
}

void AudioPolicyServerHandler::HandleMicrophoneBlockedCallback(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);

    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        if (it->second && eventContextObj->microphoneBlockedInfo.devices.size() > 0) {
            MicrophoneBlockedInfo microphoneBlockedInfo = eventContextObj->microphoneBlockedInfo;
            if (clientCallbacksMap_.count(it->first) > 0 &&
                clientCallbacksMap_[it->first].count(CALLBACK_SET_MICROPHONE_BLOCKED) > 0 &&
                clientCallbacksMap_[it->first][CALLBACK_SET_MICROPHONE_BLOCKED]) {
                it->second->OnMicrophoneBlocked(microphoneBlockedInfo);
            }
        }
    }
}

void AudioPolicyServerHandler::HandleAvailableDeviceChange(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = availableDeviceChangeCbsMap_.begin(); it != availableDeviceChangeCbsMap_.end(); ++it) {
        AudioDeviceUsage usage = it->first.second;
        DeviceChangeAction deviceChangeAction = eventContextObj->deviceChangeAction;
        deviceChangeAction.deviceDescriptors = AudioPolicyService::GetAudioPolicyService().
            DeviceFilterByUsageInner(it->first.second, deviceChangeAction.deviceDescriptors);
#ifdef MULTI_BUS_ENABLE
        if (it->second && !(it->second->hasSystemPermission_)) {
            AudioPolicyUtils::GetInstance().FilterSystemDevices(deviceChangeAction.deviceDescriptors);
        }
#endif
        if (it->second && deviceChangeAction.deviceDescriptors.size() > 0) {
            if (!(it->second->hasBTPermission_)) {
                AudioPolicyService::GetAudioPolicyService().
                    UpdateDescWhenNoBTPermission(deviceChangeAction.deviceDescriptors);
            }
            auto deviceDescs = deviceChangeAction.deviceDescriptors;
            auto tokenId = it->second->tokenId_;
            CHECK_AND_CONTINUE(CheckCallbackTokenId(deviceDescs, tokenId));
#ifdef MULTI_USER_ZONE
            int32_t pid = it->first.first;
            int32_t zoneId = eventContextObj->zoneId;
            auto isSystemService = it->second->isSystemService_;
            CHECK_AND_CONTINUE(CheckCallbackVisibleMode(deviceDescs, pid, zoneId, isSystemService));
#endif
            it->second->OnAvailableDeviceChange(usage, deviceChangeAction);
        }
    }
}

void AudioPolicyServerHandler::HandleVolumeChangeCallback(int32_t clientId,
    std::shared_ptr<AudioPolicyClientHolder> audioPolicyClient, const VolumeEvent &volumeEvent)
{
    bool callbackRegistered = clientCallbacksMap_.count(clientId) > 0 &&
        clientCallbacksMap_[clientId].count(CALLBACK_STREAM_VOLUME_CHANGE) > 0;
    bool callbackEnabled = clientCallbacksMap_[clientId][CALLBACK_STREAM_VOLUME_CHANGE];
    if (!callbackRegistered || !callbackEnabled) {
        return;
    }
    AudioVolumeType volumeType = VolumeUtils::GetVolumeTypeFromStreamType(volumeEvent.volumeType);
    std::set<StreamUsage> streamUsages;
    {
        std::lock_guard<std::mutex> streamUsagelock(clientCbStreamUsageMapMutex_);
        if (clientCbStreamUsageMap_.count(clientId) > 0) {
            streamUsages = VolumeUtils::GetOverlapStreamUsageSet(clientCbStreamUsageMap_[clientId], volumeType);
        }
    }
    for (auto streamUsage : streamUsages) {
        StreamVolumeEvent streamVolumeEvent;
        streamVolumeEvent.streamUsage = streamUsage;
        streamVolumeEvent.volume = volumeEvent.volume;
        streamVolumeEvent.updateUi = volumeEvent.updateUi;
        streamVolumeEvent.volumeGroupId = volumeEvent.volumeGroupId;
        streamVolumeEvent.networkId = volumeEvent.networkId;
        streamVolumeEvent.volumeMode = volumeEvent.volumeMode;
        streamVolumeEvent.previousVolume = volumeEvent.previousVolume;
        streamVolumeEvent.deviceType = volumeEvent.deviceType;
        audioPolicyClient->OnStreamVolumeChange(streamVolumeEvent);
    }
}

void AudioPolicyServerHandler::HandleVolumeKeyEventToRssWhenAccountsChange(
    std::shared_ptr<EventContextObj> &eventContextObj)
{
    auto it = audioPolicyClientProxyAPSCbsMap_.find(pidOfRss_);
    if (it != audioPolicyClientProxyAPSCbsMap_.end()) {
        std::shared_ptr<AudioPolicyClientHolder> volumeChangeCb = it->second;
        if (volumeChangeCb == nullptr) {
            AUDIO_ERR_LOG("volumeChangeCb: nullptr for client : %{public}d", it->first);
            return;
        }
        AUDIO_PRERELEASE_LOGI("Trigger volumeChangeCb clientPid : %{public}d, volumeType : %{public}d," \
            " volume : %{public}d, updateUi : %{public}d, deviceType : %{public}d",
            it->first,
            static_cast<int32_t>(eventContextObj->volumeEvent.volumeType),
            eventContextObj->volumeEvent.volume,
            static_cast<int32_t>(eventContextObj->volumeEvent.updateUi),
            static_cast<int32_t>(eventContextObj->volumeEvent.deviceType));
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SET_VOLUME_KEY_EVENT) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SET_VOLUME_KEY_EVENT]) {
            volumeChangeCb->OnVolumeKeyEvent(eventContextObj->volumeEvent);
        }
    }
}

void AudioPolicyServerHandler::SetAudioClientInfoMgrCallback(sptr<IStandardAudioPolicyManagerListener> &callback)
{
    AUDIO_INFO_LOG("in");
    CHECK_AND_RETURN_LOG(callback != nullptr, "callback is nullptr");
    audioClientInfoMgrCallback_ = callback;
}

bool AudioPolicyServerHandler::IsForceGetDevByVolumeType(int32_t uid)
{
    std::string bundleName = AudioBundleManager::GetBundleNameFromUid(uid);
    CHECK_AND_RETURN_RET_LOG(audioClientInfoMgrCallback_ != nullptr, false, "callback is nullptr");
    bool ret = false;
    audioClientInfoMgrCallback_->OnQueryIsForceGetDevByVolumeType(bundleName, ret);
    return ret;
}

void AudioPolicyServerHandler::CheckVolumeKeyEventForRSS(int32_t pid, VolumeEvent &volumeEvent)
{
    CHECK_AND_RETURN(volumeEvent.volume == 0);
    int32_t uid = pidUidMap_.count(pid) > 0 ? pidUidMap_[pid] : -1;
    CHECK_AND_RETURN(uid == RSS_UID);
    volumeEvent.volume = AudioVolumeManager::GetInstance().GetVolumeForHiplayDevice(volumeEvent.volumeType);
}

bool AudioPolicyServerHandler::ShouldUseSystemPreferredDeviceForVolume(int32_t uid)
{
    std::string bundleName = AudioBundleManager::GetBundleNameFromUid(uid);
    CHECK_AND_RETURN_RET_LOG(audioClientInfoMgrCallback_ != nullptr, false, "callback is nullptr");
    bool ret = false;
    audioClientInfoMgrCallback_->OnQueryUseSystemPreferredDeviceForVolume(bundleName, ret);
    return ret;
}

bool AudioPolicyServerHandler::IsForceGetZoneDevice(int32_t uid)
{
    std::string bundleName = AudioBundleManager::GetBundleNameFromUid(uid);
    CHECK_AND_RETURN_RET_LOG(audioClientInfoMgrCallback_ != nullptr, false, "callback is nullptr");
    bool ret = false;
    audioClientInfoMgrCallback_->OnQueryIsForceGetZoneDevice(bundleName, ret);
    return ret;
}

void AudioPolicyServerHandler::ValidatePreferredOutputDeviceCallback(int32_t clientPid,
    StreamUsage streamUsage, std::vector<std::shared_ptr<AudioDeviceDescriptor>> &deviceDescs)
{
    auto uidIt = pidUidMap_.find(clientPid);
    CHECK_AND_RETURN(uidIt != pidUidMap_.end() && IsForceGetZoneDevice(uidIt->second));
    auto desc = AudioActiveDevice::GetInstance().GetDeviceForVolume(
        VolumeUtils::GetVolumeTypeFromStreamUsage(streamUsage));
    CHECK_AND_RETURN_LOG(desc != nullptr, "get device for volume is nullptr");
    deviceDescs.clear();
    deviceDescs.push_back(desc);
    return;
}

bool AudioPolicyServerHandler::HasVolumeKeyEventCallbacks(int32_t clientPid)
{
    auto clientCallbacksIt = clientCallbacksMap_.find(clientPid);
    if (clientCallbacksIt == clientCallbacksMap_.end()) {
        return false;
    }
    auto &callbacks = clientCallbacksIt->second;
    return (callbacks.count(CALLBACK_SET_VOLUME_KEY_EVENT) > 0 &&
        callbacks[CALLBACK_SET_VOLUME_KEY_EVENT]) ||
        (callbacks.count(CALLBACK_SYSTEM_VOLUME_CHANGE) > 0 &&
        callbacks[CALLBACK_SYSTEM_VOLUME_CHANGE]) ||
        (callbacks.count(CALLBACK_STREAM_VOLUME_CHANGE) > 0 &&
        callbacks[CALLBACK_STREAM_VOLUME_CHANGE]);
}

bool AudioPolicyServerHandler::IsTargetDeviceForVolumeKeyEvent(int32_t pid, const VolumeEvent &volumeEvent)
{
    CHECK_AND_RETURN_RET(volumeEvent.deviceType != DEVICE_TYPE_NONE, true);

    int32_t uid = pidUidMap_.count(pid) > 0 ? pidUidMap_[pid] : -1;
    if (!Util::IsEnhancedRoutingSupported()) {
        bool isForceVerify = IsForceGetDevByVolumeType(uid);
        CHECK_AND_RETURN_RET(!isForceVerify, true);
    }
    auto deviceDesc = AudioActiveDevice::GetInstance().GetActiveDeviceForVolume(uid);
    CHECK_AND_RETURN_RET(deviceDesc != nullptr, true);
    bool ret = volumeEvent.deviceType == deviceDesc->deviceType_ && volumeEvent.networkId == deviceDesc->networkId_;
    AUDIO_INFO_LOG("uid: %{public}d, [%{public}d, %{public}s] is target device [%{public}d, %{public}s]: %{public}s",
        uid, deviceDesc->deviceType_, GetEncryptStr(deviceDesc->networkId_).c_str(), volumeEvent.deviceType,
        GetEncryptStr(volumeEvent.networkId).c_str(), ret ? "true" : "false");
    return ret;
}

bool AudioPolicyServerHandler::IsTargetZoneForVolumeKeyEvent(int32_t pid, int32_t zoneId)
{
    CHECK_AND_RETURN_RET(pidUidMap_.count(pid) > 0, true);
    int32_t uid = pidUidMap_[pid];
    int zoneIdForUid = AudioZoneService::GetInstance().FindAudioZoneByUid(uid, OUTPUT_DEVICE);
    AUDIO_INFO_LOG("uid: %{public}d, zoneId: %{public}d, target zoneId: %{public}d, is target zone: %{public}s",
        uid, zoneIdForUid, zoneId, zoneId == zoneIdForUid ? "true" : "false");
    return zoneId == zoneIdForUid;
}

void AudioPolicyServerHandler::HandleVolumeKeyEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    AudioCoreService::GetCoreService()->OnVolumeChanged(eventContextObj->volumeEvent, eventContextObj->zoneId);
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    if (eventContextObj->volumeEvent.notifyRssWhenAccountsChange) {
        return HandleVolumeKeyEventToRssWhenAccountsChange(eventContextObj);
    }
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> volumeChangeCb = it->second;
        if (volumeChangeCb == nullptr) {
            AUDIO_ERR_LOG("volumeChangeCb: nullptr for client : %{public}d", it->first);
            continue;
        }
        VolumeEvent callbackVolumeEvent = eventContextObj->volumeEvent;
        CheckVolumeKeyEventForRSS(it->first, callbackVolumeEvent);
        AudioVolumeType volumeType = VolumeUtils::GetVolumeTypeFromStreamType(callbackVolumeEvent.volumeType);
        if ((volumeType == STREAM_SYSTEM || volumeType == STREAM_ULTRASONIC) &&
            !volumeChangeCb->hasSystemPermission_) {
            AUDIO_DEBUG_LOG("volumeChangeCb: Non system applications do not send system callbacks");
            continue;
        }
        AUDIO_PRERELEASE_LOGI("Trigger volumeChangeCb clientPid : %{public}d, volumeType : %{public}d," \
            " volume : %{public}d, updateUi : %{public}d, previousVolume : %{public}d, deviceType : %{public}d",
            it->first, static_cast<int32_t>(callbackVolumeEvent.volumeType), callbackVolumeEvent.volume,
            static_cast<int32_t>(callbackVolumeEvent.updateUi), callbackVolumeEvent.previousVolume,
            static_cast<int32_t>(callbackVolumeEvent.deviceType));
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SYSTEM_VOLUME_CHANGE_BY_FILTER) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SYSTEM_VOLUME_CHANGE_BY_FILTER]) {
            NotifySystemVolumeChangeByFilter(it->first, volumeChangeCb, callbackVolumeEvent);
        }
        CHECK_AND_CONTINUE(HasVolumeKeyEventCallbacks(it->first));
#ifdef FEATURE_AUDIO_ZONE_VOLUME
        CHECK_AND_CONTINUE(IsTargetZoneForVolumeKeyEvent(it->first, eventContextObj->zoneId));
#endif
        CHECK_AND_CONTINUE(IsTargetDeviceForVolumeKeyEvent(it->first, callbackVolumeEvent));
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SET_VOLUME_KEY_EVENT) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SET_VOLUME_KEY_EVENT]) {
            volumeChangeCb->OnVolumeKeyEvent(callbackVolumeEvent);
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SYSTEM_VOLUME_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SYSTEM_VOLUME_CHANGE]) {
            volumeChangeCb->OnSystemVolumeChange(callbackVolumeEvent);
        }
        HandleVolumeChangeCallback(it->first, volumeChangeCb, callbackVolumeEvent);
    }
}

void AudioPolicyServerHandler::NotifySystemVolumeChangeByFilter(int32_t clientId,
    std::shared_ptr<AudioPolicyClientHolder> audioPolicyClient, const VolumeEvent &volumeEvent)
{
    std::lock_guard<std::mutex> filterLock(clientSystemVolumeFilterMapMutex_);
    auto filterIt = clientSystemVolumeFilterMap_.find(clientId);
    if (filterIt != clientSystemVolumeFilterMap_.end()) {
        for (const auto &filter : filterIt->second) {
            auto appPreferDeviceDesc = AudioActiveDevice::GetInstance().GetActiveDeviceForVolume(filter.uid);
            CHECK_AND_CONTINUE_LOG(appPreferDeviceDesc != nullptr, "appPreferDeviceDesc is nullptr");
            bool isSameDevice = volumeEvent.deviceType == appPreferDeviceDesc->deviceType_ &&
                volumeEvent.networkId == appPreferDeviceDesc->networkId_;
            CHECK_AND_CONTINUE(isSameDevice);
            audioPolicyClient->OnSystemVolumeChangeByFilter(filter, volumeEvent);
        }
    }
}

void AudioPolicyServerHandler::HandleVolumeDegreeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> volumeChangeCb = it->second;
        if (volumeChangeCb == nullptr) {
            AUDIO_ERR_LOG("nullptr for client : %{public}d", it->first);
            continue;
        }
        if (VolumeUtils::GetVolumeTypeFromStreamType(eventContextObj->volumeEvent.volumeType) == STREAM_SYSTEM &&
            !volumeChangeCb->hasSystemPermission_) {
            AUDIO_DEBUG_LOG("Non system applications do not send system callbacks");
            continue;
        }
#ifdef FEATURE_AUDIO_ZONE_VOLUME
        CHECK_AND_CONTINUE(IsTargetZoneForVolumeKeyEvent(it->first, eventContextObj->zoneId));
#endif
        AUDIO_PRERELEASE_LOGI("clientPid : %{public}d, volumeType : %{public}d," \
            " volumeDegree : %{public}d, updateUi : %{public}d, deviceType : %{public}d",
            it->first,
            static_cast<int32_t>(eventContextObj->volumeEvent.volumeType),
            eventContextObj->volumeEvent.volumeDegree,
            static_cast<int32_t>(eventContextObj->volumeEvent.updateUi),
            static_cast<int32_t>(eventContextObj->volumeEvent.deviceType));
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SET_VOLUME_DEGREE_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SET_VOLUME_DEGREE_CHANGE]) {
            volumeChangeCb->OnVolumeDegreeEvent(eventContextObj->volumeEvent);
        }
    }
}

void AudioPolicyServerHandler::HandleVolumeLimitExceeded(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (const auto &item : audioPolicyClientProxyAPSCbsMap_) {
        const std::shared_ptr<AudioPolicyClientHolder> &callback = item.second;
        CHECK_AND_CONTINUE(callback != nullptr && callback->hasSystemPermission_);
        if (clientCallbacksMap_.count(item.first) > 0 &&
            clientCallbacksMap_[item.first].count(CALLBACK_VOLUME_LIMIT_EXCEEDED) > 0 &&
            clientCallbacksMap_[item.first][CALLBACK_VOLUME_LIMIT_EXCEEDED]) {
            callback->OnVolumeLimitExceeded(eventContextObj->volumeLimitExceedEvent);
        }
    }
}

void AudioPolicyServerHandler::HandleAudioSessionDeactiveCallback(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    int32_t clientPid = eventContextObj->sessionDeactivePair.first;
    auto iterator = audioPolicyClientProxyAPSCbsMap_.find(clientPid);
    if (iterator == audioPolicyClientProxyAPSCbsMap_.end()) {
        AUDIO_ERR_LOG("AudioSessionDeactiveCallback: no client callback for client pid %{public}d", clientPid);
        return;
    }
    if (clientCallbacksMap_.count(iterator->first) > 0 &&
        clientCallbacksMap_[iterator->first].count(CALLBACK_AUDIO_SESSION) > 0 &&
        clientCallbacksMap_[iterator->first][CALLBACK_AUDIO_SESSION]) {
        // the client has registered audio session callback.
        std::shared_ptr<AudioPolicyClientHolder> audioSessionCb = iterator->second;
        if (audioSessionCb == nullptr) {
            AUDIO_ERR_LOG("AudioSessionDeactiveCallback: nullptr for client pid %{public}d", clientPid);
            return;
        }
        AUDIO_INFO_LOG("Trigger AudioSessionDeactiveCallback for client pid : %{public}d", clientPid);
        audioSessionCb->OnAudioSessionDeactive(eventContextObj->sessionDeactivePair.second);
    } else {
        AUDIO_ERR_LOG("AudioSessionDeactiveCallback: no registered callback for pid %{public}d", clientPid);
    }
}

void AudioPolicyServerHandler::HandleRequestCateGoryEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    AudioXCollie audioXCollie("AudioPolicyServerHandler::HandleRequestCateGoryEvent", FOCUS_REQUESTED_TIMEOUT_SECONDS,
        [](void *) {
            AUDIO_ERR_LOG("HandleRequestCateGoryEvent timeout");
        }, nullptr, AUDIO_XCOLLIE_FLAG_LOG | AUDIO_XCOLLIE_FLAG_RECOVERY);

    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_FOCUS_INFO_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_FOCUS_INFO_CHANGE]) {
            it->second->OnAudioFocusRequested(eventContextObj->audioInterrupt);
        }
    }
}

void AudioPolicyServerHandler::HandleAbandonCateGoryEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_FOCUS_INFO_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_FOCUS_INFO_CHANGE]) {
            it->second->OnAudioFocusAbandoned(eventContextObj->audioInterrupt);
        }
    }
}

void AudioPolicyServerHandler::HandleFocusInfoChangeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    AUDIO_INFO_LOG("focusInfoList :%{public}zu", eventContextObj->focusInfoList.size());
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_FOCUS_INFO_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_FOCUS_INFO_CHANGE]) {
            it->second->OnAudioFocusInfoChange(eventContextObj->focusInfoList);
        }
    }
}

void AudioPolicyServerHandler::HandleActiveVolumeTypeChangeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> activeVolumeTypeChangeListenerCb = it->second;
        if (activeVolumeTypeChangeListenerCb == nullptr) {
            AUDIO_ERR_LOG("activeVolumeTypeChangeListenerCb: nullptr for client : %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_ACTIVE_VOLUME_TYPE_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_ACTIVE_VOLUME_TYPE_CHANGE]) {
            activeVolumeTypeChangeListenerCb->OnActiveVolumeTypeChanged(eventContextObj->volumeType);
        }
    }
}

void AudioPolicyServerHandler::HandleSelfAppVolumeChangeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> appVolumeChangeListenerCb = it->second;
        if (appVolumeChangeListenerCb == nullptr) {
            AUDIO_ERR_LOG("appVolumeChangeListenerCb nullptr for client %{public}d", it->first);
            continue;
        }

        AUDIO_INFO_LOG("appVolumeChangeListenerCb client %{public}d :volumeMode %{public}d :appUid%{public}d",
            it->first, static_cast<int32_t>(eventContextObj->volumeEvent.volumeMode), eventContextObj->appUid);
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SELF_APP_VOLUME_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SELF_APP_VOLUME_CHANGE]) {
            appVolumeChangeListenerCb->OnSelfAppVolumeChanged(eventContextObj->appUid, eventContextObj->volumeEvent);
        }
    }
}

void AudioPolicyServerHandler::HandleSystemAppVolumeChangeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        CHECK_AND_CONTINUE_LOG(it->second != nullptr, "nullptr for client %{public}d", it->first);

        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_APP_VOLUME_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_APP_VOLUME_CHANGE]) {
            AUDIO_INFO_LOG("client:%{public}d, appUid:%{public}d", it->first, eventContextObj->appUid);
            it->second->OnSystemAppVolumeChanged(eventContextObj->appUid, eventContextObj->volumeEvent);
        }
    }
}

void AudioPolicyServerHandler::HandleRingerModeUpdatedEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> ringerModeListenerCb = it->second;
        if (ringerModeListenerCb == nullptr) {
            AUDIO_ERR_LOG("ringerModeListenerCb nullptr for client %{public}d", it->first);
            continue;
        }

        AUDIO_INFO_LOG("Trigger ringerModeListenerCb client %{public}d :RingerMode %{public}d", it->first,
            static_cast<int32_t>(eventContextObj->ringMode));
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SET_RINGER_MODE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SET_RINGER_MODE]) {
            ringerModeListenerCb->OnRingerModeUpdated(eventContextObj->ringMode);
        }
    }
}

void AudioPolicyServerHandler::HandleMicStateUpdatedEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> micStateChangeListenerCb = it->second;
        if (micStateChangeListenerCb == nullptr) {
            AUDIO_ERR_LOG("callback is nullptr for client %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SET_MIC_STATE_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SET_MIC_STATE_CHANGE]) {
            micStateChangeListenerCb->OnMicStateUpdated(eventContextObj->micStateChangeEvent);
        }
    }
}

void AudioPolicyServerHandler::HandleMicStateUpdatedEventWithClientId(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    int32_t clientId = eventContextObj->clientId;
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        if (it->first != clientId) {
            AUDIO_DEBUG_LOG("This client %{public}d is not need to trigger the callback ", it->first);
            continue;
        }
        std::shared_ptr<AudioPolicyClientHolder> micStateChangeListenerCb = it->second;
        if (micStateChangeListenerCb == nullptr) {
            AUDIO_ERR_LOG("callback is nullptr for client %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SET_MIC_STATE_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SET_MIC_STATE_CHANGE]) {
            micStateChangeListenerCb->OnMicStateUpdated(eventContextObj->micStateChangeEvent);
        }
    }
}

void AudioPolicyServerHandler::HandleRecordControllerEnabledChangeEvent(
    const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> cb = it->second;
        if (cb == nullptr) {
            AUDIO_ERR_LOG("callback is nullptr for client %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SET_RECORD_CONTROLLER_ENABLED_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SET_RECORD_CONTROLLER_ENABLED_CHANGE]) {
            cb->OnRecordControllerEnabledChange(eventContextObj->recordControllerChangeInfo);
        }
    }
}

void AudioPolicyServerHandler::HandleInterruptEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");

    std::unique_lock<std::mutex> lock(handleMapMutex_);
    std::shared_ptr<IAudioInterruptEventDispatcher> dispatcher = interruptEventDispatcher_.lock();
    lock.unlock();
    if (dispatcher != nullptr) {
        dispatcher->DispatchInterruptEventWithStreamId(0, eventContextObj->interruptEvent);
    }
}

void AudioPolicyServerHandler::HandleInterruptEventWithStreamId(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");

    std::unique_lock<std::mutex> lock(handleMapMutex_);
    std::shared_ptr<IAudioInterruptEventDispatcher> dispatcher = interruptEventDispatcher_.lock();
    lock.unlock();
    if (dispatcher != nullptr) {
        dispatcher->DispatchInterruptEventWithStreamId(eventContextObj->sessionId,
            eventContextObj->interruptEvent);
    }
}

bool AudioPolicyServerHandler::BuildStateChangedEvent(InterruptHint hintType, float &duckVolume,
    AudioSessionStateChangedEvent &stateChangedEvent)
{
    switch (hintType) {
        case INTERRUPT_HINT_RESUME:
            stateChangedEvent.stateChangeHint = AudioSessionStateChangeHint::RESUME;
            break;
        case INTERRUPT_HINT_PAUSE:
            stateChangedEvent.stateChangeHint = AudioSessionStateChangeHint::PAUSE;
            break;
        case INTERRUPT_HINT_STOP:
            // duckVolume = -1.0f, means timeout stop
            if (duckVolume == -1.0f) {
                duckVolume = 1.0f;
                stateChangedEvent.stateChangeHint = AudioSessionStateChangeHint::TIME_OUT_STOP;
            } else {
                stateChangedEvent.stateChangeHint = AudioSessionStateChangeHint::STOP;
            }
            break;
        case INTERRUPT_HINT_DUCK:
            stateChangedEvent.stateChangeHint = AudioSessionStateChangeHint::DUCK;
            break;
        case INTERRUPT_HINT_UNDUCK:
            stateChangedEvent.stateChangeHint = AudioSessionStateChangeHint::UNDUCK;
            break;
        case INTERRUPT_HINT_MUTE_SUGGESTION:
            stateChangedEvent.stateChangeHint = AudioSessionStateChangeHint::MUTE_SUGGESTION;
            break;
        case INTERRUPT_HINT_UNMUTE_SUGGESTION:
            stateChangedEvent.stateChangeHint = AudioSessionStateChangeHint::UNMUTE_SUGGESTION;
            break;
        case INTERRUPT_HINT_MUTE:
            stateChangedEvent.stateChangeHint = AudioSessionStateChangeHint::MUTE;
            break;
        case INTERRUPT_HINT_UNMUTE:
            stateChangedEvent.stateChangeHint = AudioSessionStateChangeHint::UNMUTE;
            break;
        default:
            return false;
    }
    return true;
}

void AudioPolicyServerHandler::HandleInterruptEventForAudioSession(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    int32_t clientPid = eventContextObj->audioInterrupt.pid;
    auto iterator = audioPolicyClientProxyAPSCbsMap_.find(clientPid);
    if (iterator == audioPolicyClientProxyAPSCbsMap_.end()) {
        AUDIO_ERR_LOG("No client callback for client pid %{public}d", clientPid);
        return;
    }

    InterruptHint hintType = eventContextObj->interruptEvent.hintType;
    AudioSessionStateChangedEvent stateChangedEvent;
    CHECK_AND_RETURN_LOG(BuildStateChangedEvent(hintType, eventContextObj->interruptEvent.duckVolume,
        stateChangedEvent), "unsupported hintType %{public}d", static_cast<int32_t>(hintType));

    if (clientCallbacksMap_.count(iterator->first) > 0 &&
        clientCallbacksMap_[iterator->first].count(CALLBACK_AUDIO_SESSION_STATE) > 0 &&
        clientCallbacksMap_[iterator->first][CALLBACK_AUDIO_SESSION_STATE]) {
        // the client has registered audio session callback.
        std::shared_ptr<AudioPolicyClientHolder> audioSessionCb = iterator->second;
        if (audioSessionCb == nullptr) {
            AUDIO_ERR_LOG("audioSessionCb is nullptr for client pid %{public}d", clientPid);
            return;
        }
        AUDIO_INFO_LOG("Trigger for client pid : %{public}d", clientPid);
        audioSessionCb->OnAudioSessionStateChanged(stateChangedEvent);
        PublishCtrlCmdEvent(hintType, eventContextObj->audioInterrupt.uid, eventContextObj->audioInterrupt.streamId);
    } else {
        AUDIO_ERR_LOG("No registered callback for pid %{public}d", clientPid);
    }
}

void AudioPolicyServerHandler::HandleInterruptEventWithClientId(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");

    std::lock_guard<std::mutex> lock(handleMapMutex_);
    std::shared_ptr<AudioInterruptCallback> policyListenerCb = amInterruptCbsMap_[eventContextObj->clientId];
    CHECK_AND_RETURN_LOG(policyListenerCb != nullptr, "policyListenerCb get nullptr");
    policyListenerCb->OnInterrupt(eventContextObj->interruptEvent);
}

void AudioPolicyServerHandler::HandlePreferredOutputDeviceUpdated()
{
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    std::stringstream ss;
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        ProcessPreferredOutputDeviceForClient(it->first, it->second, ss);
    }
    CHECK_AND_RETURN(!ss.str().empty());
    AUDIO_INFO_LOG("Updated: %{public}s", ss.str().c_str());
}

void AudioPolicyServerHandler::ProcessPreferredOutputDeviceForClient(int32_t clientPid,
    const std::shared_ptr<AudioPolicyClientHolder>& clientHolder, std::stringstream &ss)
{
    std::vector<AudioRendererFilter> rendererFilterList = GetCallbackRendererInfoList(clientPid);
    std::stringstream clientSs;
    for (auto rendererFilter : rendererFilterList) {
        auto deviceDescs = AudioCoreService::GetCoreService()->
            GetPreferredOutputDeviceDescInner(rendererFilter.rendererInfo, LOCAL_NETWORK_ID, rendererFilter.uid);
        ValidatePreferredOutputDeviceCallback(clientPid, rendererFilter.rendererInfo.streamUsage, deviceDescs);
        AudioCoreService::GetCoreService()->UpdateSinkLatencyForOutputDevices(rendererFilter.rendererInfo,
            static_cast<uint32_t>(rendererFilter.streamId), deviceDescs);
        for (auto &desc : deviceDescs) {
            CHECK_AND_CONTINUE(desc != nullptr);
            desc->descriptorType_ = AudioDeviceDescriptor::AUDIO_DEVICE_DESCRIPTOR;
        }
        if (!clientHolder->hasBTPermission_) {
            AudioPolicyService::GetAudioPolicyService().UpdateDescWhenNoBTPermission(deviceDescs);
        }
        CHECK_AND_CONTINUE(IsCallbackRegistered(clientPid, CALLBACK_PREFERRED_OUTPUT_DEVICE_CHANGE));
        CHECK_AND_CONTINUE_LOG(!deviceDescs.empty() && deviceDescs[0] != nullptr, "device is null.");
        auto tokenId = clientHolder->tokenId_;
        CHECK_AND_CONTINUE(CheckCallbackTokenId(deviceDescs, tokenId));

        int32_t uid = rendererFilter.uid;
        StreamUsage streamUsage = rendererFilter.rendererInfo.streamUsage;

        clientHolder->OnPreferredOutputDeviceUpdated(rendererFilter.rendererInfo, uid, deviceDescs);

        clientSs << uid << ":" << static_cast<int32_t>(streamUsage)
                 << "->" << deviceDescs[0]->deviceType_ << ":" << deviceDescs[0]->deviceId_ << ",";
    }

    std::string clientStr = clientSs.str();
    if (!clientStr.empty()) {
        ss << clientPid << "(" << clientStr << ") ";
    }
}

bool AudioPolicyServerHandler::IsCallbackRegistered(int32_t clientPid, CallbackChange callbackType)
{
    return clientCallbacksMap_.count(clientPid) > 0 &&
        clientCallbacksMap_[clientPid].count(callbackType) > 0 &&
        clientCallbacksMap_[clientPid][callbackType];
}

void AudioPolicyServerHandler::HandlePreferredInputDeviceUpdated()
{
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    std::stringstream ss;
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        ProcessPreferredInputDeviceForClient(it->first, it->second, ss);
    }
    CHECK_AND_RETURN(!ss.str().empty());
    AUDIO_INFO_LOG("Updated: %{public}s", ss.str().c_str());
}

void AudioPolicyServerHandler::ProcessPreferredInputDeviceForClient(int32_t clientPid,
    const std::shared_ptr<AudioPolicyClientHolder>& clientHolder, std::stringstream &ss)
{
    std::vector<AudioCapturerFilter> capturerFilterList = GetCallbackCapturerInfoList(clientPid);
    std::stringstream clientSs;
    for (auto capturerFilter : capturerFilterList) {
        auto deviceDescs = AudioCoreService::GetCoreService()->
            GetPreferredInputDeviceDescInner(capturerFilter.capturerInfo, LOCAL_NETWORK_ID, capturerFilter.uid);
        AudioPolicyService::GetAudioPolicyService().SyncInputDeviceScoId(deviceDescs);
        AudioDeviceDescriptor::MapInputDeviceType(deviceDescs);
        if (!clientHolder->hasBTPermission_) {
            AudioPolicyService::GetAudioPolicyService().UpdateDescWhenNoBTPermission(deviceDescs);
        }
        for (auto &desc : deviceDescs) {
            CHECK_AND_CONTINUE(desc != nullptr);
            desc->descriptorType_ = AudioDeviceDescriptor::AUDIO_DEVICE_DESCRIPTOR;
        }
        CHECK_AND_CONTINUE(IsCallbackRegistered(clientPid, CALLBACK_PREFERRED_INPUT_DEVICE_CHANGE));
        CHECK_AND_CONTINUE_LOG(!deviceDescs.empty() && deviceDescs[0] != nullptr, "device is null.");
        auto tokenId = clientHolder->tokenId_;
        CHECK_AND_CONTINUE(CheckCallbackTokenId(deviceDescs, tokenId));

        int32_t uid = capturerFilter.uid;
        SourceType sourceType = capturerFilter.capturerInfo.sourceType;

        clientHolder->OnPreferredInputDeviceUpdated(capturerFilter.capturerInfo, uid, deviceDescs);

        clientSs << uid << ":" << static_cast<int32_t>(sourceType)
                 << "->" << deviceDescs[0]->deviceType_ << ":" << deviceDescs[0]->deviceId_ << ",";
    }

    std::string clientStr = clientSs.str();
    if (!clientStr.empty()) {
        ss << clientPid << "(" << clientStr << ") ";
    }
}

void AudioPolicyServerHandler::ClearPreferredDeviceDedupCache(int32_t clientId, CallbackChange callbackchange)
{
    if (callbackchange == CALLBACK_PREFERRED_OUTPUT_DEVICE_CHANGE) {
        {
            std::lock_guard<std::mutex> rendererLock(clientCbRendererInfoMapMutex_);
            clientCbRendererInfoMap_.erase(clientId);
        }
    } else if (callbackchange == CALLBACK_PREFERRED_INPUT_DEVICE_CHANGE) {
        {
            std::lock_guard<std::mutex> capturerLock(clientCbCapturerFilterMapMutex_);
            clientCbCapturerFilterMap_.erase(clientId);
        }
    }
}

void AudioPolicyServerHandler::HandleDistributedRoutingRoleChangeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = distributedRoutingRoleChangeCbsMap_.begin(); it != distributedRoutingRoleChangeCbsMap_.end(); it++) {
        it->second->OnDistributedRoutingRoleChange(eventContextObj->descriptor, eventContextObj->type);
    }
}

void AudioPolicyServerHandler::HandleAudioSessionDeviceChangeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::unordered_map<int32_t, std::shared_ptr<AudioPolicyClientHolder>> audioPolicyClientProxyAPSCbsMap;
    std::unordered_map<int32_t, std::unordered_map<CallbackChange, bool>> clientCallbacksMap;
    std::unordered_map<int32_t, int32_t> pidUidMap;

    {
        std::lock_guard<std::mutex> lock(handleMapMutex_);
        audioPolicyClientProxyAPSCbsMap = audioPolicyClientProxyAPSCbsMap_;
        clientCallbacksMap = clientCallbacksMap_;
        pidUidMap = pidUidMap_;
    }

    for (auto it = audioPolicyClientProxyAPSCbsMap.begin(); it != audioPolicyClientProxyAPSCbsMap.end(); ++it) {
        if ((eventContextObj->callerPid_ != -1) && (it->first != eventContextObj->callerPid_)) {
            AUDIO_INFO_LOG("current callerPid is %{public}d, not %{public}d", it->first, eventContextObj->callerPid_);
            continue;
        }

        std::shared_ptr<AudioPolicyClientHolder> sessionDeviceChangeCb = it->second;
        if (sessionDeviceChangeCb == nullptr) {
            AUDIO_ERR_LOG("sessionDeviceChangeCb : nullptr for client : %{public}d", it->first);
            continue;
        }

        if ((clientCallbacksMap.count(it->first) > 0) &&
            (clientCallbacksMap[it->first].count(CALLBACK_AUDIO_SESSION_DEVICE) > 0) &&
            (clientCallbacksMap[it->first][CALLBACK_AUDIO_SESSION_DEVICE])) {
            AudioSessionService &audioSessionService = OHOS::Singleton<AudioSessionService>::GetInstance();
            if (!audioSessionService.IsAudioSessionActivated(it->first)) {
                continue;
            }

            CurrentOutputDeviceChangedEvent deviceChangedEvent;
            AudioRendererInfo rendererInfo;
            auto streamUsage = audioSessionService.GetAudioSessionStreamUsage(it->first);
            rendererInfo.streamUsage = (streamUsage <= STREAM_USAGE_UNKNOWN || streamUsage > STREAM_USAGE_MAX) ?
                STREAM_USAGE_MUSIC : streamUsage;
            auto uidIt = pidUidMap.find(it->first);
            auto uid = uidIt != pidUidMap.end() ? uidIt->second : INVALID_UID;
            deviceChangedEvent.devices = AudioCoreService::GetCoreService()->GetPreferredOutputDeviceDescInner(
                rendererInfo, LOCAL_NETWORK_ID, uid);

            CHECK_AND_CONTINUE_LOG((deviceChangedEvent.devices.size() > 0) &&
                (deviceChangedEvent.devices[0] != nullptr), "get invalid preferred output devices list");

            int32_t ret = audioSessionService.FillCurrentOutputDeviceChangedEvent(
                it->first, eventContextObj->reason_, deviceChangedEvent);
            if (ret != SUCCESS) {
                continue;
            }

            sessionDeviceChangeCb->OnAudioSessionCurrentDeviceChanged(deviceChangedEvent);
        }
    }
}

void AudioPolicyServerHandler::HandleAudioSessionInputDeviceChangeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::unordered_map<int32_t, std::shared_ptr<AudioPolicyClientHolder>> audioPolicyClientProxyAPSCbsMap;
    std::unordered_map<int32_t, std::unordered_map<CallbackChange, bool>> clientCallbacksMap;
    std::unordered_map<int32_t, int32_t> pidUidMap;

    {
        std::lock_guard<std::mutex> lock(handleMapMutex_);
        audioPolicyClientProxyAPSCbsMap = audioPolicyClientProxyAPSCbsMap_;
        clientCallbacksMap = clientCallbacksMap_;
        pidUidMap = pidUidMap_;
    }

    for (auto it = audioPolicyClientProxyAPSCbsMap.begin(); it != audioPolicyClientProxyAPSCbsMap.end(); ++it) {
        if ((eventContextObj->callerPid_ != -1) && (it->first != eventContextObj->callerPid_)) {
            AUDIO_INFO_LOG("current callerPid is %{public}d, not %{public}d", it->first, eventContextObj->callerPid_);
            continue;
        }

        std::shared_ptr<AudioPolicyClientHolder> sessionDeviceChangeCb = it->second;
        if (sessionDeviceChangeCb == nullptr) {
            AUDIO_ERR_LOG("sessionDeviceChangeCb : nullptr for client : %{public}d", it->first);
            continue;
        }

        if ((clientCallbacksMap.count(it->first) > 0) &&
            (clientCallbacksMap[it->first].count(CALLBACK_AUDIO_SESSION_INPUT_DEVICE) > 0) &&
            (clientCallbacksMap[it->first][CALLBACK_AUDIO_SESSION_INPUT_DEVICE])) {
            AudioSessionService &audioSessionService = OHOS::Singleton<AudioSessionService>::GetInstance();
            if (!audioSessionService.IsAudioSessionActivated(it->first)) {
                continue;
            }

            CurrentInputDeviceChangedEvent deviceChangedEvent;
            auto uidIt = pidUidMap.find(it->first);
            CHECK_AND_CONTINUE(uidIt != pidUidMap.end());
            AudioCapturerInfo capturerInfo;
            capturerInfo.sourceType = SourceType::SOURCE_TYPE_MIC;
            deviceChangedEvent.devices = AudioCoreService::GetCoreService()->GetEventEntry()->
                GetPreferredInputDeviceDescriptors(capturerInfo, uidIt->second);

            CHECK_AND_CONTINUE_LOG((deviceChangedEvent.devices.size() > 0) &&
                (deviceChangedEvent.devices[0] != nullptr), "get invalid preferred output devices list");
            bool isSessionInputDeviceChanged =
                audioSessionService.IsSessionInputDeviceChanged(it->first, deviceChangedEvent.devices[0]);
            CHECK_AND_CONTINUE_LOG((!isSessionInputDeviceChanged ||
                (eventContextObj->reason_ == AudioStreamDeviceChangeReason::AUDIO_SESSION_ACTIVATE)),
                "device of session %{public}d is not changed", it->first);
            deviceChangedEvent.changeReason = eventContextObj->reason_;

            sessionDeviceChangeCb->OnAudioSessionCurrentInputDeviceChanged(deviceChangedEvent);
        }
    }
}

void AudioPolicyServerHandler::HandleRendererInfoEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    Trace trace("AudioPolicyServerHandler::HandleRendererInfoEvent");
    std::vector<std::shared_ptr<AudioRendererChangeInfo>> filteredRendererChangeInfos;
    for (auto &changeInfo : eventContextObj->audioRendererChangeInfos) {
        CHECK_AND_CONTINUE_LOG(changeInfo != nullptr, "changeInfo is nullptr, continue");
        auto copyInfo = std::make_shared<AudioRendererChangeInfo>(*changeInfo);
        AudioPolicyService::GetAudioPolicyService().
            UpdateDescWhenNoBTPermission(copyInfo->outputDeviceInfo);
        filteredRendererChangeInfos.push_back(copyInfo);
    }
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        Trace traceFor("for pid:" + std::to_string(it->first));
        std::shared_ptr<AudioPolicyClientHolder> rendererStateChangeCb = it->second;
        CHECK_AND_CONTINUE_LOG(rendererStateChangeCb != nullptr,
            "rendererStateChangeCb : nullptr for client : %{public}d", it->first);
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_RENDERER_STATE_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_RENDERER_STATE_CHANGE]) {
            Trace traceCallback("rendererStateChangeCb->OnRendererStateChange");
            if (rendererStateChangeCb->hasBTPermission_) {
                rendererStateChangeCb->OnRendererStateChange(eventContextObj->audioRendererChangeInfos);
            } else {
                rendererStateChangeCb->OnRendererStateChange(filteredRendererChangeInfos);
            }
        }
    }
    HILOG_COMM_INFO("[HandleRendererInfoEvent]pids: %{public}s size: %{public}zu", pidsStrForPrinting_.c_str(),
        audioPolicyClientProxyAPSCbsMap_.size());
}

void AudioPolicyServerHandler::HandleCapturerInfoEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    std::vector<std::shared_ptr<AudioCapturerChangeInfo>> filteredCapturerChangeInfos;
    for (auto &changeInfo : eventContextObj->audioCapturerChangeInfos) {
        CHECK_AND_CONTINUE_LOG(changeInfo != nullptr, "changeInfo is nullptr, continue");
        auto copyInfo = std::make_shared<AudioCapturerChangeInfo>(*changeInfo);
        AudioPolicyService::GetAudioPolicyService().
            UpdateDescWhenNoBTPermission(copyInfo->inputDeviceInfo);
        filteredCapturerChangeInfos.push_back(copyInfo);
    }
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> capturerStateChangeCb = it->second;
        CHECK_AND_CONTINUE_LOG(capturerStateChangeCb != nullptr,
            "capturerStateChangeCb : nullptr for client : %{public}d", it->first);
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_CAPTURER_STATE_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_CAPTURER_STATE_CHANGE]) {
            if (capturerStateChangeCb->hasBTPermission_) {
                capturerStateChangeCb->OnCapturerStateChange(eventContextObj->audioCapturerChangeInfos);
            } else {
                capturerStateChangeCb->OnCapturerStateChange(filteredCapturerChangeInfos);
            }
        }
    }
}

void AudioPolicyServerHandler::HandleRendererDeviceChangeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    CHECK_AND_RETURN_LOG(event != nullptr, "event get nullptr");
    std::shared_ptr<RendererDeviceChangeEvent> eventContextObj = event->GetSharedObject<RendererDeviceChangeEvent>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    const auto &[pid, sessionId, outputDeviceInfo, reason, preOutputDeviceInfo] = *eventContextObj;
    bool cbFlag = false;
    Trace trace("AudioPolicyServerHandler::HandleRendererDeviceChangeEvent pid:" + std::to_string(pid));
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    if (audioPolicyClientProxyAPSCbsMap_.count(pid) == 0) {
        return;
    }
    std::shared_ptr<AudioPolicyClientHolder> rendererDeviceChangeCb = audioPolicyClientProxyAPSCbsMap_.at(pid);
    CHECK_AND_RETURN_LOG(rendererDeviceChangeCb != nullptr,
        "rendererDeviceChangeCb : nullptr for client : %{public}" PRId32 "", pid);
    AudioDeviceDescriptor filteredOutputDeviceInfo = outputDeviceInfo;
    AudioDeviceDescriptor filteredPreOutputDeviceInfo = preOutputDeviceInfo;
    if (!rendererDeviceChangeCb->hasBTPermission_) {
        AudioPolicyService::GetAudioPolicyService().UpdateDescWhenNoBTPermission(filteredOutputDeviceInfo);
        AudioPolicyService::GetAudioPolicyService().UpdateDescWhenNoBTPermission(filteredPreOutputDeviceInfo);
    }
    Trace traceCallback("rendererDeviceChangeCb->OnRendererDeviceChange sessionId:" + std::to_string(sessionId));
    if (clientCallbacksMap_.count(pid) > 0 &&
        clientCallbacksMap_[pid].count(CALLBACK_DEVICE_CHANGE_WITH_INFO) > 0 &&
        clientCallbacksMap_[pid][CALLBACK_DEVICE_CHANGE_WITH_INFO]) {
        cbFlag = true;
        rendererDeviceChangeCb->OnRendererDeviceChange(sessionId, filteredOutputDeviceInfo,
            reason, filteredPreOutputDeviceInfo);
    }
    AUDIO_INFO_LOG("deviceType:%{public}d pid:%{public}d cbFlag:%{public}d",
        filteredOutputDeviceInfo.deviceType_, pid, cbFlag);
}

void AudioPolicyServerHandler::HandleCapturerCreateEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<CapturerCreateEvent> eventContextObj = event->GetSharedObject<CapturerCreateEvent>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");

    uint64_t sessionId = eventContextObj->sessionId_;
    SessionInfo sessionInfo{eventContextObj->capturerInfo_.sourceType, eventContextObj->streamInfo_.samplingRate,
        eventContextObj->streamInfo_.channels};

    if (AudioCoreService::GetCoreService() != nullptr &&
        AudioCoreService::GetCoreService()->GetEventEntry() != nullptr) {
        eventContextObj->error_ = AudioCoreService::GetCoreService()->GetEventEntry()->OnCapturerSessionAdded(sessionId,
            sessionInfo, eventContextObj->streamInfo_);
    }
}

void AudioPolicyServerHandler::HandleCapturerRemovedEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<uint64_t> eventContextObj = event->GetSharedObject<uint64_t>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");

    uint64_t sessionId = *eventContextObj;

    if (AudioCoreService::GetCoreService() != nullptr &&
        AudioCoreService::GetCoreService()->GetEventEntry() != nullptr) {
        AudioCoreService::GetCoreService()->GetEventEntry()->OnCapturerSessionRemoved(sessionId);
    }
}

void AudioPolicyServerHandler::HandleWakeupCloseEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    if (AudioCoreService::GetCoreService() != nullptr &&
        AudioCoreService::GetCoreService()->GetEventEntry() != nullptr) {
        AudioCoreService::GetCoreService()->GetEventEntry()->CloseWakeUpAudioCapturer();
    }
}

void AudioPolicyServerHandler::HandleSendRecreateRendererStreamEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    RestoreInfo restoreInfo;
    restoreInfo.restoreReason = DEVICE_CHANGED;
    restoreInfo.deviceChangeReason = static_cast<int32_t>(eventContextObj->reason_);
    restoreInfo.routeFlag = static_cast<uint32_t>(eventContextObj->routeFlag);
    AudioPolicyService::GetAudioPolicyService().RestoreSession(eventContextObj->sessionId, restoreInfo);
}

void AudioPolicyServerHandler::HandleSendRecreateCapturerStreamEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    RestoreInfo restoreInfo;
    restoreInfo.restoreReason = DEVICE_CHANGED;
    restoreInfo.deviceChangeReason = static_cast<int32_t>(eventContextObj->reason_);
    restoreInfo.routeFlag = static_cast<uint32_t>(eventContextObj->routeFlag);
    AudioPolicyService::GetAudioPolicyService().RestoreSession(eventContextObj->sessionId, restoreInfo);
}

void AudioPolicyServerHandler::HandleNnStateChangeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> nnStateChangeCb = it->second;
        if (nnStateChangeCb == nullptr) {
            AUDIO_ERR_LOG("nnStateChangeCb : nullptr for client : %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_NN_STATE_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_NN_STATE_CHANGE]) {
            nnStateChangeCb->OnNnStateChange(eventContextObj->nnState);
        }
    }
}

void AudioPolicyServerHandler::HandleHeadTrackingDeviceChangeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> headTrackingDeviceChangeCb = it->second;
        if (headTrackingDeviceChangeCb == nullptr) {
            AUDIO_ERR_LOG("headTrackingDeviceChangeCb : nullptr for client : %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_HEAD_TRACKING_DATA_REQUESTED_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_HEAD_TRACKING_DATA_REQUESTED_CHANGE]) {
            headTrackingDeviceChangeCb->OnHeadTrackingDeviceChange(eventContextObj->headTrackingDeviceChangeInfo);
        }
    }
}

void AudioPolicyServerHandler::HandleSpatializatonEnabledChangeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> spatializationEnabledChangeCb = it->second;
        if (spatializationEnabledChangeCb == nullptr) {
            AUDIO_ERR_LOG("spatializationEnabledChangeCb : nullptr for client : %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SPATIALIZATION_ENABLED_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SPATIALIZATION_ENABLED_CHANGE]) {
            spatializationEnabledChangeCb->OnSpatializationEnabledChange(eventContextObj->spatializationEnabled);
        }
    }
}

void AudioPolicyServerHandler::HandleSpatializatonEnabledChangeForAnyDeviceEvent(
    const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> spatializationEnabledChangeCb = it->second;
        if (spatializationEnabledChangeCb == nullptr) {
            AUDIO_ERR_LOG("spatializationEnabledChangeCb : nullptr for client : %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SPATIALIZATION_ENABLED_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SPATIALIZATION_ENABLED_CHANGE]) {
            spatializationEnabledChangeCb->OnSpatializationEnabledChangeForAnyDevice(eventContextObj->descriptor,
                eventContextObj->spatializationEnabled);
        }
    }
}

void AudioPolicyServerHandler::HandleSpatializatonEnabledChangeForCurrentDeviceEvent(
    const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> spatializationEnabledChangeForCurrentDeviceCb = it->second;
        if (spatializationEnabledChangeForCurrentDeviceCb == nullptr) {
            AUDIO_ERR_LOG("spatializationEnabledChangeForCurrentDeviceCb : nullptr for client : %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SPATIALIZATION_ENABLED_CHANGE_FOR_CURRENT_DEVICE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SPATIALIZATION_ENABLED_CHANGE_FOR_CURRENT_DEVICE]) {
            spatializationEnabledChangeForCurrentDeviceCb->OnSpatializationEnabledChangeForCurrentDevice(
                eventContextObj->spatializationEnabled);
        }
    }
}

void AudioPolicyServerHandler::HandleHeadTrackingEnabledChangeEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> headTrackingEnabledChangeCb = it->second;
        if (headTrackingEnabledChangeCb == nullptr) {
            AUDIO_ERR_LOG("headTrackingEnabledChangeCb : nullptr for client : %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_HEAD_TRACKING_ENABLED_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_HEAD_TRACKING_ENABLED_CHANGE]) {
            headTrackingEnabledChangeCb->OnHeadTrackingEnabledChange(eventContextObj->headTrackingEnabled);
        }
    }
}

void AudioPolicyServerHandler::HandleAudioSceneChange(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> audioSceneChangeCb = it->second;
        if (audioSceneChangeCb == nullptr) {
            AUDIO_ERR_LOG("audioSceneChangeCb : nullptr for client : %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_SET_AUDIO_SCENE_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_SET_AUDIO_SCENE_CHANGE]) {
            audioSceneChangeCb->OnAudioSceneChange(eventContextObj->audioScene);
        }
    }
}

void AudioPolicyServerHandler::HandleDeviceConfigChangedEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    CHECK_AND_RETURN_LOG(eventContextObj->descriptor != nullptr, "EventContextObj->descriptor get nullptr");
    std::shared_ptr<AudioCoreService> audioCoreService = AudioCoreService::GetCoreService();
    CHECK_AND_RETURN_LOG(audioCoreService != nullptr, "AudioCoreService is nullptr");
    std::shared_ptr<AudioCoreService::EventEntry> eventEntry = audioCoreService->GetEventEntry();
    CHECK_AND_RETURN_LOG(eventEntry != nullptr, "AudioCoreService GetEventEntry get nullptr");
    eventEntry->HandleDeviceConfigChanged(eventContextObj->descriptor);
}

void AudioPolicyServerHandler::HandleHeadTrackingEnabledChangeForAnyDeviceEvent(
    const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> headTrackingEnabledChangeCb = it->second;
        if (headTrackingEnabledChangeCb == nullptr) {
            AUDIO_ERR_LOG("headTrackingEnabledChangeCb : nullptr for client : %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_HEAD_TRACKING_ENABLED_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_HEAD_TRACKING_ENABLED_CHANGE]) {
            headTrackingEnabledChangeCb->OnHeadTrackingEnabledChangeForAnyDevice(eventContextObj->descriptor,
                eventContextObj->headTrackingEnabled);
        }
    }
}

void AudioPolicyServerHandler::HandleFormatUnsupportedErrorEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> formatUnsupportedErrorCb = it->second;
        if (formatUnsupportedErrorCb == nullptr) {
            AUDIO_ERR_LOG("formatUnsupportedErrorCb : nullptr for client : %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_FORMAT_UNSUPPORTED_ERROR) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_FORMAT_UNSUPPORTED_ERROR]) {
            formatUnsupportedErrorCb->OnFormatUnsupportedError(eventContextObj->errorCode);
        }
    }
}

void AudioPolicyServerHandler::HandleAdaptiveSpatialRenderingEnabledChangeForAnyDeviceEvent(
    const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    AUDIO_INFO_LOG("AudioPolicyServerHandler::HandleAdaptiveSpatialRenderingEnabledChangeForAnyDeviceEvent");
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> adaptiveSpatialRenderingEnabledChangeCb = it->second;
        CHECK_AND_CONTINUE_LOG(adaptiveSpatialRenderingEnabledChangeCb != nullptr,
            "adaptiveSpatialRenderingEnabledChangeCb : nullptr for client : %{public}d", it->first);
        CHECK_AND_CONTINUE(clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_ADAPTIVE_SPATIAL_RENDERING_ENABLED_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_ADAPTIVE_SPATIAL_RENDERING_ENABLED_CHANGE]);
        adaptiveSpatialRenderingEnabledChangeCb->OnAdaptiveSpatialRenderingEnabledChangeForAnyDevice(
            eventContextObj->descriptor, eventContextObj->adaptiveSpatialRenderingEnabled);
    }
}

void AudioPolicyServerHandler::HandleSpatialAudioSourceTypeChange(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    // Snapshot enabled holders under handleMapMutex_, then dispatch outside it: the client callback is a
    // synchronous binder call whose reply timing is controlled by the peer, so holding the mutex across it
    // lets one non-replying client block the whole callback fabric (same pattern as HandleInterruptEvent).
    std::vector<std::shared_ptr<AudioPolicyClientHolder>> spatialAudioSourceTypeChangeCbs;
    {
        std::lock_guard<std::mutex> lock(handleMapMutex_);
        for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end();
            ++it) {
            std::shared_ptr<AudioPolicyClientHolder> spatialAudioSourceTypeChangeCb = it->second;
            if (spatialAudioSourceTypeChangeCb == nullptr) {
                AUDIO_ERR_LOG("spatialAudioSourceTypeChangeCb : nullptr for client : %{public}d", it->first);
                continue;
            }
            if (clientCallbacksMap_.count(it->first) > 0 &&
                clientCallbacksMap_[it->first].count(CALLBACK_SPATIAL_AUDIO_SOURCE_TYPE_CHANGE) > 0 &&
                clientCallbacksMap_[it->first][CALLBACK_SPATIAL_AUDIO_SOURCE_TYPE_CHANGE]) {
                AUDIO_INFO_LOG("AudioPolicyServerHandler::HandleSpatialAudioSourceTypeChange enabled %{public}d",
                    eventContextObj->mode);
                spatialAudioSourceTypeChangeCbs.push_back(spatialAudioSourceTypeChangeCb);
            }
        }
    }
    for (const auto &spatialAudioSourceTypeChangeCb : spatialAudioSourceTypeChangeCbs) {
        spatialAudioSourceTypeChangeCb->OnSpatialAudioSourceTypeChange(eventContextObj->mode);
    }
}

void AudioPolicyServerHandler::HandlePersonalizedSpatializationEnabledChangeForAnyDeviceEvent(
    const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    AUDIO_INFO_LOG("AudioPolicyServerHandler::HandlePersonalizedSpatializationEnabledChangeForAnyDeviceEvent");
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> personalizedSpatializationEnabledChangeCb = it->second;
        CHECK_AND_CONTINUE_LOG(personalizedSpatializationEnabledChangeCb != nullptr,
            "PersonalizedSpatializationEnabledChangeCb : nullptr for client : %{public}d", it->first);
        CHECK_AND_CONTINUE(clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_PERSONALIZE_SPATIALIZATION_ENABLED_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_PERSONALIZE_SPATIALIZATION_ENABLED_CHANGE]);
        personalizedSpatializationEnabledChangeCb->OnPersonalizedSpatializationEnabledChangeForAnyDevice(
            eventContextObj->descriptor, eventContextObj->personalizedSpatializationEnabled);
    }
}

void AudioPolicyServerHandler::HandleAudioSeparationEffectEnabledChangeEvent(
    const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> separationEnabledChangeCb = it->second;
        CHECK_AND_CONTINUE_LOG(separationEnabledChangeCb != nullptr,
            "separationEnabledChangeCb : nullptr for client : %{public}d", it->first);
        CHECK_AND_CONTINUE(clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_AUDIO_SEPARATION_EFFECT_ENABLED_CHANGE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_AUDIO_SEPARATION_EFFECT_ENABLED_CHANGE]);
        separationEnabledChangeCb->OnAudioSeparationEffectEnabledChange(
            eventContextObj->audioSeparationEffectEnabled);
    }
}

// Run with event-runner mutex hold, lock any mutex that SendSyncEvent-calling holds may cause dead lock.
void AudioPolicyServerHandler::HandleServiceEvent(const uint32_t &eventId,
    const AppExecFwk::InnerEvent::Pointer &event)
{
    HandleOtherServiceEvent(eventId, event);
    HandleOtherServiceSecondEvent(eventId, event);
    switch (eventId) {
        case EventAudioServerCmd::AUDIO_DEVICE_CHANGE:
            HandleDeviceChangedCallback(event);
            break;
        case EventAudioServerCmd::AUDIO_DEVICE_INFO_UPDATE:
            HandleDeviceInfoUpdatedCallback(event);
            break;
        case EventAudioServerCmd::PREFERRED_OUTPUT_DEVICE_UPDATED:
            HandlePreferredOutputDeviceUpdated();
            break;
        case EventAudioServerCmd::PREFERRED_INPUT_DEVICE_UPDATED:
            HandlePreferredInputDeviceUpdated();
            break;
        case EventAudioServerCmd::AVAILABLE_AUDIO_DEVICE_CHANGE:
            HandleAvailableDeviceChange(event);
            break;
        case EventAudioServerCmd::RENDERER_INFO_EVENT:
            HandleRendererInfoEvent(event);
            break;
        case EventAudioServerCmd::CAPTURER_INFO_EVENT:
            HandleCapturerInfoEvent(event);
            break;
        case EventAudioServerCmd::RENDERER_DEVICE_CHANGE_EVENT:
            HandleRendererDeviceChangeEvent(event);
            break;
        case EventAudioServerCmd::ON_CAPTURER_CREATE:
            HandleCapturerCreateEvent(event);
            break;
        case EventAudioServerCmd::ON_CAPTURER_REMOVED:
            HandleCapturerRemovedEvent(event);
            break;
        case EventAudioServerCmd::ON_WAKEUP_CLOSE:
            HandleWakeupCloseEvent(event);
            break;
        case EventAudioServerCmd::RECREATE_RENDERER_STREAM_EVENT:
            HandleSendRecreateRendererStreamEvent(event);
            break;
        case EventAudioServerCmd::RECREATE_CAPTURER_STREAM_EVENT:
            HandleSendRecreateCapturerStreamEvent(event);
            break;
        default:
            break;
    }
}

void AudioPolicyServerHandler::HandleOtherServiceEvent(const uint32_t &eventId,
    const AppExecFwk::InnerEvent::Pointer &event)
{
    switch (eventId) {
        case EventAudioServerCmd::SPATIALIZATION_ENABLED_CHANGE_FOR_ANY_DEVICE:
            HandleSpatializatonEnabledChangeForAnyDeviceEvent(event);
            break;
        case EventAudioServerCmd::HEAD_TRACKING_ENABLED_CHANGE_FOR_ANY_DEVICE:
            HandleHeadTrackingEnabledChangeForAnyDeviceEvent(event);
            break;
        case EventAudioServerCmd::AUDIO_SESSION_DEACTIVE_EVENT:
            HandleAudioSessionDeactiveCallback(event);
            break;
        case EventAudioServerCmd::MICROPHONE_BLOCKED:
            HandleMicrophoneBlockedCallback(event);
            break;
        case EventAudioServerCmd::NN_STATE_CHANGE:
            HandleNnStateChangeEvent(event);
            break;
        case EventAudioServerCmd::AUDIO_ZONE_EVENT:
            HandleAudioZoneEvent(event);
            break;
        case EventAudioServerCmd::AUDIO_SCENE_CHANGE:
            HandleAudioSceneChange(event);
            break;
        case EventAudioServerCmd::SPATIALIZATION_ENABLED_CHANGE_FOR_CURRENT_DEVICE:
            HandleSpatializatonEnabledChangeForCurrentDeviceEvent(event);
            break;
        case EventAudioServerCmd::SELF_APP_VOLUME_CHANGE_EVENT:
            HandleSelfAppVolumeChangeEvent(event);
            break;
        case EventAudioServerCmd::SYSTEM_APP_VOLUME_CHANGE_EVENT:
            HandleSystemAppVolumeChangeEvent(event);
            break;
        case EventAudioServerCmd::ACTIVE_VOLUME_TYPE_CHANGE_EVENT:
            HandleActiveVolumeTypeChangeEvent(event);
            break;
        case EventAudioServerCmd::FORMAT_UNSUPPORTED_ERROR:
            HandleFormatUnsupportedErrorEvent(event);
            break;
        case EventAudioServerCmd::SESSION_DEVICE_CHANGE:
            HandleAudioSessionDeviceChangeEvent(event);
            break;
        case EventAudioServerCmd::SESSION_INPUT_DEVICE_CHANGE:
            HandleAudioSessionInputDeviceChangeEvent(event);
            break;
        default:
            break;
    }
}

void AudioPolicyServerHandler::HandleOtherServiceSecondEvent(const uint32_t &eventId,
    const AppExecFwk::InnerEvent::Pointer &event)
{
    switch (eventId) {
        case EventAudioServerCmd::COLLABORATION_ENABLED_CHANGE_FOR_CURRENT_DEVICE:
            HandleCollaborationEnabledChangeForCurrentDeviceEvent(event);
            break;
        case EventAudioServerCmd::PREFERRED_DEVICE_SET:
            HandlePreferredDeviceSetEvent(event);
            break;
        case EventAudioServerCmd::DEVICE_CONFIG_CHANGED:
            HandleDeviceConfigChangedEvent(event);
            break;
        case EventAudioServerCmd::VOLUME_DEGREE_EVENT:
            HandleVolumeDegreeEvent(event);
            break;
        case EventAudioServerCmd::VOLUME_LIMIT_EXCEEDED_EVENT:
            HandleVolumeLimitExceeded(event);
            break;
        case EventAudioServerCmd::PERSONALIZED_SPATIALIZATION_ENABLED_CHANGE_FOR_ANY_DEVICE:
            HandlePersonalizedSpatializationEnabledChangeForAnyDeviceEvent(event);
            break;
        case EventAudioServerCmd::RECORD_CONTROLLER_ENABLED_CHANGE_EVENT:
            HandleRecordControllerEnabledChangeEvent(event);
            break;
        case EventAudioServerCmd::AUDIO_SEPARATION_EFFECT_ENABLED_CHANGE:
            HandleAudioSeparationEffectEnabledChangeEvent(event);
            break;
        default:
            break;
    }
}

void AudioPolicyServerHandler::ProcessEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    uint32_t eventId = event->GetInnerEventId();
    HandleServiceEvent(eventId, event);
    switch (eventId) {
        case EventAudioServerCmd::VOLUME_KEY_EVENT:
            HandleVolumeKeyEvent(event);
            break;
        case EventAudioServerCmd::REQUEST_CATEGORY_EVENT:
            HandleRequestCateGoryEvent(event);
            break;
        case EventAudioServerCmd::ABANDON_CATEGORY_EVENT:
            HandleAbandonCateGoryEvent(event);
            break;
        case EventAudioServerCmd::FOCUS_INFOCHANGE:
            HandleFocusInfoChangeEvent(event);
            break;
        case EventAudioServerCmd::RINGER_MODEUPDATE_EVENT:
            HandleRingerModeUpdatedEvent(event);
            break;
        case EventAudioServerCmd::MIC_STATE_CHANGE_EVENT:
            HandleMicStateUpdatedEvent(event);
            break;
        case EventAudioServerCmd::MIC_STATE_CHANGE_EVENT_WITH_CLIENTID:
            HandleMicStateUpdatedEventWithClientId(event);
            break;
        case EventAudioServerCmd::INTERRUPT_EVENT:
            HandleInterruptEvent(event);
            break;
        case EventAudioServerCmd::INTERRUPT_EVENT_WITH_STREAMID:
            HandleInterruptEventWithStreamId(event);
            break;
        case EventAudioServerCmd::INTERRUPT_EVENT_FOR_AUDIO_SESSION:
            HandleInterruptEventForAudioSession(event);
            break;
        case EventAudioServerCmd::INTERRUPT_EVENT_WITH_CLIENTID:
            HandleInterruptEventWithClientId(event);
            break;
        case EventAudioServerCmd::DISTRIBUTED_ROUTING_ROLE_CHANGE:
            HandleDistributedRoutingRoleChangeEvent(event);
            break;
        case EventAudioServerCmd::HEAD_TRACKING_DEVICE_CHANGE:
            HandleHeadTrackingDeviceChangeEvent(event);
            break;
        case EventAudioServerCmd::SPATIALIZATION_ENABLED_CHANGE:
            HandleSpatializatonEnabledChangeEvent(event);
            break;
        case EventAudioServerCmd::HEAD_TRACKING_ENABLED_CHANGE:
            HandleHeadTrackingEnabledChangeEvent(event);
            break;
        case EventAudioServerCmd::ADAPTIVE_SPATIAL_RENDERING_ENABLED_CHANGE_FOR_ANY_DEVICE:
            HandleAdaptiveSpatialRenderingEnabledChangeForAnyDeviceEvent(event);
            break;
        case EventAudioServerCmd::EFFECT_MODE_CHANGE_FOR_ANY_DEVICE:
            HandleSpatialAudioSourceTypeChange(event);
            break;
        default:
            break;
    }
}

int32_t AudioPolicyServerHandler::SetClientCallbacksEnable(const CallbackChange &callbackchange, const bool &enable)
{
    if (callbackchange <= CALLBACK_UNKNOWN || callbackchange >= CALLBACK_MAX) {
        AUDIO_ERR_LOG("Illegal parameter");
        return AUDIO_ERR;
    }

    int32_t clientId = IPCSkeleton::GetCallingPid();
    int32_t uid = IPCSkeleton::GetCallingAppUid();
    std::lock_guard<std::mutex> runnerlock(handleMapMutex_);
    pidUidMap_[clientId] = uid;
    if (uid == RSS_UID) {
        pidOfRss_ = clientId;
    }
    clientCallbacksMap_[clientId][callbackchange] = enable;
    if (!enable) {
        ClearPreferredDeviceDedupCache(clientId, callbackchange);
    }
    string str = (enable ? "true" : "false");
    AUDIO_INFO_LOG("Set clientId:%{public}d, callbacks:%{public}d, enable:%{public}s",
        clientId, callbackchange, str.c_str());
    return AUDIO_OK;
}

int32_t AudioPolicyServerHandler::SetCallbackRendererInfo(const AudioRendererInfo &rendererInfo, const int32_t uid)
{
    if (IPCSkeleton::GetCallingAppUid() != uid) {
        CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED,
            "Permission denied for setting callback renderer info with different uid");
    }
    int32_t clientPid = IPCSkeleton::GetCallingPid();
    lock_guard<mutex> lock(clientCbRendererInfoMapMutex_);
    auto &rendererList = clientCbRendererInfoMap_[clientPid];
    auto it = std::find_if(rendererList.begin(), rendererList.end(),
        [&rendererInfo, uid](const AudioRendererFilter &existingFilter) {
            return existingFilter.uid == uid &&
                existingFilter.rendererInfo.streamUsage == rendererInfo.streamUsage;
        });
    if (it == rendererList.end()) {
        AudioRendererFilter newFilter;
        newFilter.uid = uid;
        newFilter.rendererInfo = rendererInfo;
        rendererList.push_back(newFilter);
    }
    return AUDIO_OK;
}

std::vector<AudioRendererFilter> AudioPolicyServerHandler::GetCallbackRendererInfoList(int32_t clientPid)
{
    lock_guard<mutex> lock(clientCbRendererInfoMapMutex_);
    auto it = clientCbRendererInfoMap_.find(clientPid);
    if (it == clientCbRendererInfoMap_.end()) {
        return {};
    }
    return it->second;
}

int32_t AudioPolicyServerHandler::SetCallbackCapturerInfo(const AudioCapturerInfo &capturerInfo, const int32_t uid)
{
    if (IPCSkeleton::GetCallingAppUid() != uid) {
        CHECK_AND_RETURN_RET_LOG(PermissionUtil::VerifySystemPermission(), ERR_PERMISSION_DENIED,
            "Permission denied for setting callback capturer info with different uid");
    }
    int32_t clientPid = IPCSkeleton::GetCallingPid();
    lock_guard<mutex> lock(clientCbCapturerFilterMapMutex_);
    auto &capturerFilterList = clientCbCapturerFilterMap_[clientPid];
    auto it = std::find_if(capturerFilterList.begin(), capturerFilterList.end(),
        [&capturerInfo, uid](const AudioCapturerFilter &existingFilter) {
            return existingFilter.uid == uid &&
                existingFilter.capturerInfo.sourceType == capturerInfo.sourceType;
        });
    if (it == capturerFilterList.end()) {
        AudioCapturerFilter newFilter;
        newFilter.uid = uid;
        newFilter.capturerInfo = capturerInfo;
        capturerFilterList.push_back(newFilter);
    }
    return AUDIO_OK;
}

std::vector<AudioCapturerFilter> AudioPolicyServerHandler::GetCallbackCapturerInfoList(int32_t clientPid)
{
    lock_guard<mutex> lock(clientCbCapturerFilterMapMutex_);
    auto it = clientCbCapturerFilterMap_.find(clientPid);
    if (it == clientCbCapturerFilterMap_.end()) {
        return {};
    }
    return it->second;
}

int32_t AudioPolicyServerHandler::SetSystemVolumeChangeCallbackInfo(
    int32_t clientPid, const SystemVolumeFilter &filter)
{
    lock_guard<mutex> lock(clientSystemVolumeFilterMapMutex_);
    auto &filterList = clientSystemVolumeFilterMap_[clientPid];
    auto it = std::find_if(filterList.begin(), filterList.end(),
        [&filter](const SystemVolumeFilter &existingFilter) {
            return existingFilter.uid == filter.uid;
        });
    if (it == filterList.end()) {
        filterList.push_back(filter);
        AUDIO_INFO_LOG("SetSystemVolumeChangeCallbackInfo: clientPid=%{public}d, uid=%{public}d",
            clientPid, filter.uid);
    }
    return SUCCESS;
}

int32_t AudioPolicyServerHandler::RemoveSystemVolumeChangeCallbackInfo(
    int32_t clientPid, const SystemVolumeFilter &filter)
{
    lock_guard<mutex> lock(clientSystemVolumeFilterMapMutex_);
    auto &filterList = clientSystemVolumeFilterMap_[clientPid];
    auto it = std::find_if(filterList.begin(), filterList.end(),
        [&filter](const SystemVolumeFilter &existingFilter) {
            return existingFilter.uid == filter.uid;
        });
    if (it != filterList.end()) {
        filterList.erase(it);
        AUDIO_INFO_LOG("RemoveSystemVolumeChangeCallbackInfo: clientPid=%{public}d, uid=%{public}d",
            clientPid, filter.uid);
    }
    if (filterList.empty()) {
        clientSystemVolumeFilterMap_.erase(clientPid);
    }
    return SUCCESS;
}

int32_t AudioPolicyServerHandler::RemoveAllSystemVolumeChangeCallbackInfo(int32_t clientPid)
{
    lock_guard<mutex> lock(clientSystemVolumeFilterMapMutex_);
    clientSystemVolumeFilterMap_.erase(clientPid);
    AUDIO_INFO_LOG("RemoveAllSystemVolumeChangeCallbackInfo: clientPid=%{public}d", clientPid);
    return SUCCESS;
}

void AudioPolicyServerHandler::SetAudioZoneEventDispatcher(const std::shared_ptr<IAudioZoneEventDispatcher> dispatcher)
{
    audioZoneEventDispatcher_ = dispatcher;
}

bool AudioPolicyServerHandler::SendAudioZoneEvent(std::shared_ptr<AudioZoneEvent> event)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_RET_LOG(eventContextObj != nullptr, false, "EventContextObj get nullptr");
    eventContextObj->audioZoneEvent = event;
    AUDIO_INFO_LOG("send audio zone event");
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(EventAudioServerCmd::AUDIO_ZONE_EVENT,
        eventContextObj));
    CHECK_AND_RETURN_RET_LOG(ret, ret, "Send audio zone event failed");
    return ret;
}

void AudioPolicyServerHandler::HandleAudioZoneEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");

    std::unique_lock<std::mutex> lock(handleMapMutex_);
    std::shared_ptr<IAudioZoneEventDispatcher> dispatcher = audioZoneEventDispatcher_.lock();
    lock.unlock();
    CHECK_AND_RETURN_LOG(dispatcher != nullptr, "dispatcher is nullptr");
    dispatcher->DispatchEvent(eventContextObj->audioZoneEvent);
}

int32_t AudioPolicyServerHandler::SetCallbackStreamUsageInfo(const std::set<StreamUsage> &streamUsages)
{
    int32_t clientId = IPCSkeleton::GetCallingPid();
    AUDIO_INFO_LOG("Set clientId:%{public}d, streamUsages size:%{public}d", clientId, (int32_t)streamUsages.size());
    lock_guard<mutex> lock(clientCbStreamUsageMapMutex_);
    if (streamUsages.empty() && clientCbStreamUsageMap_.count(clientId)) {
        clientCbStreamUsageMap_.erase(clientId);
    } else {
        clientCbStreamUsageMap_[clientId] = streamUsages;
    }
    return AUDIO_OK;
}

void AudioPolicyServerHandler::SendCollaborationEnabledChangeForCurrentDeviceEvent(const bool &enabled)
{
    std::shared_ptr<EventContextObj> eventContextObj = std::make_shared<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    eventContextObj->collaborationEnabled = enabled;
    lock_guard<mutex> runnerlock(runnerMutex_);
    bool ret = SendEvent(AppExecFwk::InnerEvent::Get(
        EventAudioServerCmd::COLLABORATION_ENABLED_CHANGE_FOR_CURRENT_DEVICE, eventContextObj));
    CHECK_AND_RETURN_LOG(ret, "Send COLLABORATION_ENABLED_CHANGE_FOR_CURRENT_DEVICE event failed");
}

void AudioPolicyServerHandler::HandleCollaborationEnabledChangeForCurrentDeviceEvent(
    const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        std::shared_ptr<AudioPolicyClientHolder> collaborationEnabledChangeForCurrentDeviceCb = it->second;
        if (collaborationEnabledChangeForCurrentDeviceCb == nullptr) {
            AUDIO_ERR_LOG("collaborationEnabledChangeForCurrentDeviceCb : nullptr for client : %{public}d", it->first);
            continue;
        }
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_COLLABORATION_ENABLED_CHANGE_FOR_CURRENT_DEVICE) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_COLLABORATION_ENABLED_CHANGE_FOR_CURRENT_DEVICE]) {
            collaborationEnabledChangeForCurrentDeviceCb->OnCollaborationEnabledChangeForCurrentDevice(
                eventContextObj->collaborationEnabled);
        }
    }
}

void AudioPolicyServerHandler::HandlePreferredDeviceSetEvent(const AppExecFwk::InnerEvent::Pointer &event)
{
    std::shared_ptr<EventContextObj> eventContextObj = event->GetSharedObject<EventContextObj>();
    CHECK_AND_RETURN_LOG(eventContextObj != nullptr, "EventContextObj get nullptr");
    std::lock_guard<std::mutex> lock(handleMapMutex_);
    for (auto it = audioPolicyClientProxyAPSCbsMap_.begin(); it != audioPolicyClientProxyAPSCbsMap_.end(); ++it) {
        if (clientCallbacksMap_.count(it->first) > 0 &&
            clientCallbacksMap_[it->first].count(CALLBACK_PREFERRED_DEVICE_SET) > 0 &&
            clientCallbacksMap_[it->first][CALLBACK_PREFERRED_DEVICE_SET]) {
            std::shared_ptr<AudioPolicyClientHolder> preferredDeviceSetCb = it->second;
            CHECK_AND_CONTINUE(preferredDeviceSetCb != nullptr && preferredDeviceSetCb->hasSystemPermission_);
            PreferredType preferredType = eventContextObj->preferredType_;
            std::shared_ptr<AudioDeviceDescriptor> deviceDesc = eventContextObj->descriptor;
            std::vector<std::shared_ptr<AudioDeviceDescriptor>> deviceDescs;
            deviceDescs.push_back(deviceDesc);
            int32_t uid = eventContextObj->uid_;
            std::string caller = eventContextObj->caller_;
            if (!(preferredDeviceSetCb->hasBTPermission_)) {
                AudioPolicyService::GetAudioPolicyService().UpdateDescWhenNoBTPermission(deviceDescs);
            }
            AUDIO_INFO_LOG("preferredType[%{public}d] deviceType[%{public}d] to clientPid[%{public}d]",
                preferredType, deviceDescs[0]->deviceType_, it->first);
            preferredDeviceSetCb->OnPreferredDeviceSet(preferredType, deviceDescs[0], uid, caller);
        }
    }
}

void AudioPolicyServerHandler::PublishCtrlCmdEvent(int32_t hintType, int32_t uid, int32_t streamId)
{
    OHOS::AAFwk::Want want;
    want.SetAction("usual.event.AUDIO_FOCUS_CHANGE_EVENT");
    want.SetParam("hintType", hintType);
    want.SetParam("uid", uid);
    want.SetParam("streamId", streamId);
    EventFwk::CommonEventData data { want };
    EventFwk::CommonEventPublishInfo publishInfo;
    publishInfo.SetSubscriberUid({ RSS_UID });
    int32_t ret = EventFwk::CommonEventManager::NewPublishCommonEvent(data, publishInfo);
    AUDIO_INFO_LOG("publish ret:%{public}d hintType:%{public}d uid:%{public}d streamId:%{public}d",
        ret, hintType, uid, streamId);
}

std::shared_ptr<AudioPolicyClientHolder> AudioPolicyServerHandler::GetAudioPolicyClientHolder(int32_t clientId)
{
    lock_guard<mutex> lock(handleMapMutex_);
    auto it = audioPolicyClientProxyAPSCbsMap_.find(clientId);
    if (it != audioPolicyClientProxyAPSCbsMap_.end()) {
        return it->second;
    }
    return nullptr;
}
} // namespace AudioStandard
} // namespace OHOS
