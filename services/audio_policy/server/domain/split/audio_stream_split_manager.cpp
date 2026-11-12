/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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
#undef LOG_TAG
#define LOG_TAG "AudioStreamSplitManager"
#include "audio_stream_split_manager.h"

#include <chrono>
#include <algorithm>
#include <set>
#include "audio_core_service.h"
#include "audio_bundle_manager.h"
#include "audio_utils.h"
#include "audio_errors.h"
#include "audio_stream_collector.h"
#include "audio_zone_service.h"
#include "audio_device_manager.h"
#include "hisysevent.h"
#include "ipc_skeleton.h"

namespace OHOS {
namespace AudioStandard {
namespace {
constexpr int64_t WEAR_TIMEOUT_MS = 30000;
const std::set<StreamUsage> MEDIA_SPLIT_USAGES = {
    STREAM_USAGE_MEDIA, STREAM_USAGE_MOVIE, STREAM_USAGE_GAME, STREAM_USAGE_AUDIOBOOK,
    STREAM_USAGE_NAVIGATION, STREAM_USAGE_VOICE_MESSAGE, STREAM_USAGE_VOICE_ASSISTANT,
};

int64_t GetSplitTimeMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

bool IsShortRangeDevice(DeviceType type)
{
    return type == DEVICE_TYPE_BLUETOOTH_A2DP || type == DEVICE_TYPE_BLUETOOTH_SCO ||
        type == DEVICE_TYPE_NEARLINK || type == DEVICE_TYPE_HEARING_AID ||
        type == DEVICE_TYPE_BT_SPP || type == DEVICE_TYPE_NEARLINK_PORT;
}

std::shared_ptr<AudioDeviceDescriptor> CloneSplitDevice(const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    CHECK_AND_RETURN_RET(device != nullptr, nullptr);
    auto result = std::make_shared<AudioDeviceDescriptor>(*device);
    if (device->pairDeviceDescriptor_ != nullptr) {
        result->pairDeviceDescriptor_ = std::make_shared<AudioDeviceDescriptor>(*device->pairDeviceDescriptor_);
        result->pairDeviceDescriptor_->pairDeviceDescriptor_.reset();
    }
    return result;
}

class SplitWearTimeoutAction : public AsyncActionHandler::AsyncAction {
public:
    explicit SplitWearTimeoutAction(uint64_t generation) : generation_(generation) {}
    void Exec() override
    {
        auto core = AudioCoreService::GetCoreService();
        if (core != nullptr && core->GetEventEntry() != nullptr) {
            core->GetEventEntry()->HandleStreamSplitTimeout(generation_);
        }
    }
private:
    uint64_t generation_;
};
} // namespace

AudioStreamSplitManager &AudioStreamSplitManager::GetInstance()
{
    static AudioStreamSplitManager instance;
    return instance;
}

bool AudioStreamSplitManager::IsCallUsage(StreamUsage usage)
{
    return usage == STREAM_USAGE_VOICE_COMMUNICATION || usage == STREAM_USAGE_VIDEO_COMMUNICATION;
}

AudioStreamSplitState AudioStreamSplitManager::GetSplitStatus() const
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    auto result = state_;
    result.device = CloneSplitDevice(state_.device);
    for (auto &device : result.boundDevices) {
        device = CloneSplitDevice(device);
    }
    return result;
}

bool AudioStreamSplitManager::IsCallSplit() const
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    return state_.device != nullptr && IsCallUsage(state_.usage);
}

bool AudioStreamSplitManager::IsStreamSplit(int32_t uid, uint32_t streamId, StreamUsage usage) const
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    if (state_.device == nullptr || state_.uid != uid) {
        return false;
    }
    if (IsCallUsage(state_.usage)) {
        return state_.callStreamId == streamId;
    }
    return MEDIA_SPLIT_USAGES.count(usage) != 0;
}

bool AudioStreamSplitManager::DevicesConflict(const AudioDeviceDescriptor &first,
    const AudioDeviceDescriptor &second)
{
    if (first.networkId_ != LOCAL_NETWORK_ID || second.networkId_ != LOCAL_NETWORK_ID ||
        first.deviceType_ == DEVICE_TYPE_NONE || second.deviceType_ == DEVICE_TYPE_NONE) {
        return false;
    }
    if (IsShortRangeDevice(first.deviceType_) && IsShortRangeDevice(second.deviceType_)) {
        return true;
    }
    return first.deviceType_ == second.deviceType_ && first.macAddress_ == second.macAddress_;
}

bool AudioStreamSplitManager::IsDeviceConflict(const AudioDeviceDescriptor &device, int32_t uid) const
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    return state_.device != nullptr && state_.uid != uid && DevicesConflict(*state_.device, device);
}

int32_t AudioStreamSplitManager::ValidateSplitDevice(const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    CHECK_AND_RETURN_RET(device != nullptr, ERR_INVALID_PARAM);
    CHECK_AND_RETURN_RET(device->networkId_ == LOCAL_NETWORK_ID && device->deviceRole_ == OUTPUT_DEVICE &&
        OUTPUT_DEVICE_TYPE_SET.count(device->deviceType_) != 0 && device->deviceCategory_ != BT_CAR,
        ERR_INVALID_PARAM);
    CHECK_AND_RETURN_RET(device->isEnable_ && !device->exceptionFlag_ && device->connectState_ == CONNECTED &&
        device->deviceCategory_ != BT_UNWEAR_HEADPHONE, ERR_INVALID_PARAM);
    CHECK_AND_RETURN_RET(device->deviceType_ != DEVICE_TYPE_REMOTE_CAST &&
        device->deviceType_ != DEVICE_TYPE_REMOTE_DAUDIO && device->deviceType_ != DEVICE_TYPE_FILE_SINK,
        ERR_NOT_SUPPORTED);
    return SUCCESS;
}

void AudioStreamSplitManager::ResolveSplitUsage(int32_t uid, StreamUsage &usage, uint32_t streamId)
{
    CHECK_AND_RETURN(usage == STREAM_USAGE_UNKNOWN);
    usage = STREAM_USAGE_MEDIA;
    std::vector<std::shared_ptr<AudioRendererChangeInfo>> renderers;
    AudioStreamCollector::GetAudioStreamCollector().GetCurrentRendererChangeInfos(renderers);
    for (const auto &renderer : renderers) {
        CHECK_AND_CONTINUE(renderer != nullptr && renderer->clientUID == uid &&
            renderer->rendererState == RENDERER_RUNNING && IsCallUsage(renderer->rendererInfo.streamUsage));
        CHECK_AND_CONTINUE(streamId == INVALID_STREAM_ID ||
            static_cast<uint32_t>(renderer->sessionId) == streamId);
        usage = renderer->rendererInfo.streamUsage;
        break;
    }
}

int32_t AudioStreamSplitManager::ResolveCallStreamId(int32_t uid, StreamUsage usage, uint32_t &streamId)
{
    std::vector<std::shared_ptr<AudioRendererChangeInfo>> renderers;
    AudioStreamCollector::GetAudioStreamCollector().GetCurrentRendererChangeInfos(renderers);
    auto it = std::find_if(renderers.begin(), renderers.end(), [uid, usage, streamId](const auto &info) {
        return info != nullptr && info->clientUID == uid && info->rendererInfo.streamUsage == usage &&
            info->rendererState == RENDERER_RUNNING &&
            (streamId == INVALID_STREAM_ID || static_cast<uint32_t>(info->sessionId) == streamId);
    });
    CHECK_AND_RETURN_RET(it != renderers.end(), ERR_INVALID_PARAM);
    streamId = static_cast<uint32_t>((*it)->sessionId);
    return SUCCESS;
}

bool AudioStreamSplitManager::IsSameSplit(const AudioStreamSplitState &previous, int32_t uid, StreamUsage usage,
    uint32_t streamId, const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    return previous.uid == uid && previous.device != nullptr && previous.usage == usage &&
        previous.device->IsSameDeviceDesc(*device) &&
        (!IsCallUsage(usage) || previous.callStreamId == streamId);
}

int32_t AudioStreamSplitManager::CheckSplitZoneAvailable(int32_t uid, StreamUsage usage, uint32_t streamId,
    int32_t splitZoneId) const
{
    auto &zones = AudioZoneService::GetInstance();
    int32_t existingZone = zones.FindAudioZone(uid, usage, OUTPUT_DEVICE, streamId);
    CHECK_AND_RETURN_RET(existingZone == 0 || existingZone == splitZoneId, ERR_INVALID_OPERATION);
    CHECK_AND_RETURN_RET(!IsCallUsage(usage), SUCCESS);
    for (const auto &mediaUsage : MEDIA_SPLIT_USAGES) {
        int32_t ownerZone = zones.FindAudioZone(uid, mediaUsage, OUTPUT_DEVICE);
        CHECK_AND_RETURN_RET(ownerZone == 0 || ownerZone == splitZoneId, ERR_INVALID_OPERATION);
    }
    return SUCCESS;
}

int32_t AudioStreamSplitManager::CreateSplitZone(int32_t uid, StreamUsage usage,
    const std::shared_ptr<AudioDeviceDescriptor> &device,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices,
    const AudioStreamSplitState &previous, int32_t &zoneId)
{
    auto &zones = AudioZoneService::GetInstance();
    AudioZoneContext context;
    context.backStrategy_ = MediaBackStrategy::KEEP;
    context.supportType_ = IsCallUsage(usage) ? AudioZoneSupportType::PLAY_AND_RECORD : AudioZoneSupportType::PLAY_ONLY;
    zoneId = zones.CreateAudioZone("AudioStreamSplit_" + std::to_string(++generation_), context, 0, true);
    CHECK_AND_RETURN_RET(zoneId > 0, ERR_OPERATION_FAILED);
    int32_t ret = zones.BindDeviceToAudioZone(zoneId, boundDevices, false);
    if (ret == SUCCESS) {
        ret = zones.SetAudioZoneDevicesAvailable(zoneId, boundDevices, true);
    }
    if (ret != SUCCESS) {
        zones.ReleaseAudioZone(zoneId, true);
        return ret;
    }
    // Isolate call playback and capture focus together. Other usages of the
    // same UID remain in their original zone and cannot inherit a call split.
    ret = IsCallUsage(usage) ? zones.AddUidUsagesToAudioZone(zoneId, uid, {usage}, true) :
        zones.AddUidUsagesToAudioZone(zoneId, uid, MEDIA_SPLIT_USAGES, true);
    if (ret == SUCCESS) {
        return SUCCESS;
    }
    RestoreSplitZoneBinding(uid, previous, zoneId, device, boundDevices);
    return ret;
}

void AudioStreamSplitManager::RestoreSplitZoneBinding(int32_t uid, const AudioStreamSplitState &previous,
    int32_t zoneId, const std::shared_ptr<AudioDeviceDescriptor> &device,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices)
{
    auto &zones = AudioZoneService::GetInstance();
    if (previous.device != nullptr && previous.uid == uid) {
        if (IsCallUsage(previous.usage)) {
            zones.AddUidUsagesToAudioZone(previous.zoneId, previous.uid, {previous.usage}, true);
        } else {
            zones.AddUidUsagesToAudioZone(previous.zoneId, previous.uid, MEDIA_SPLIT_USAGES, true);
        }
    }
    if (previous.device == nullptr || !previous.device->IsSameDeviceDesc(*device)) {
        zones.UnBindDeviceToAudioZone(zoneId, boundDevices, false);
    }
    zones.ReleaseAudioZone(zoneId, true);
}

void AudioStreamSplitManager::PreemptPreviousSplit(const AudioStreamSplitState &previous,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices)
{
    CHECK_AND_RETURN(previous.device != nullptr);
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        state_ = {};
    }
    // The staged zone already owns this device when replacing on the same
    // endpoint. Do not put it back into the global device list.
    DestroySplitZone(previous, false, boundDevices);
    RecordSplitEvent(previous, false, SplitExitReason::PREEMPTED);
    for (const auto &oldBound : previous.boundDevices) {
        AudioDeviceManager::GetAudioDeviceManager().SetSplitDevice(oldBound, false);
    }
}

void AudioStreamSplitManager::CommitSplitState(int32_t uid, StreamUsage usage, uint32_t streamId, int32_t zoneId,
    const std::shared_ptr<AudioDeviceDescriptor> &device,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices)
{
    AudioStreamSplitState next;
    next.uid = uid;
    next.zoneId = zoneId;
    next.usage = usage;
    next.callStreamId = IsCallUsage(usage) ? streamId : INVALID_STREAM_ID;
    next.device = CloneSplitDevice(device);
    next.device->isSupportSplit_ = next.device->IsSplitSupported();
    next.device->isSplitDevice_ = true;
    for (const auto &bound : boundDevices) {
        auto clone = CloneSplitDevice(bound);
        CHECK_AND_CONTINUE(clone != nullptr);
        clone->isSupportSplit_ = clone->IsSplitSupported();
        clone->isSplitDevice_ = true;
        next.boundDevices.push_back(clone);
    }
    next.startTimeMs = GetSplitTimeMs();
    next.generation = generation_;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        state_ = next;
    }
    for (const auto &bound : boundDevices) {
        AudioDeviceManager::GetAudioDeviceManager().SetSplitDevice(bound, true);
    }
    RecordSplitEvent(next, true, SplitExitReason::USER_EXIT);
    auto core = AudioCoreService::GetCoreService();
    if (core != nullptr) {
        core->UpdateStreamSplitFlags();
    }
}

int32_t AudioStreamSplitManager::StartSplit(int32_t uid, StreamUsage usage, uint32_t streamId,
    const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    CHECK_AND_RETURN_RET(uid > 0, ERR_INVALID_PARAM);
    int32_t ret = ValidateSplitDevice(device);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    ResolveSplitUsage(uid, usage, streamId);
    CHECK_AND_RETURN_RET(MEDIA_SPLIT_USAGES.count(usage) != 0 || IsCallUsage(usage), ERR_INVALID_PARAM);
    auto previous = GetSplitStatus();
    auto &zones = AudioZoneService::GetInstance();
    CHECK_AND_RETURN_RET(zones.GetAudioZone(0) != nullptr, ERR_OPERATION_FAILED);
    ret = CheckSplitZoneAvailable(uid, usage, streamId, previous.zoneId);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    if (IsCallUsage(usage)) {
        ret = ResolveCallStreamId(uid, usage, streamId);
        CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    }
    if (IsSameSplit(previous, uid, usage, streamId, device)) {
        return SUCCESS;
    }
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> boundDevices = {device};
    if (IsCallUsage(usage)) {
        auto input = device->pairDeviceDescriptor_;
        CHECK_AND_RETURN_RET(input != nullptr && input->deviceRole_ == INPUT_DEVICE &&
            input->networkId_ == LOCAL_NETWORK_ID && input->isEnable_ && !input->exceptionFlag_ &&
            input->connectState_ == CONNECTED, ERR_NOT_SUPPORTED);
        boundDevices.push_back(input);
    }
    int32_t zoneId = 0;
    ret = CreateSplitZone(uid, usage, device, boundDevices, previous, zoneId);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    PreemptPreviousSplit(previous, boundDevices);
    CommitSplitState(uid, usage, streamId, zoneId, device, boundDevices);
    return SUCCESS;
}

void AudioStreamSplitManager::DestroySplitZone(const AudioStreamSplitState &state, bool deviceOffline,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &reservedDevices)
{
    // Reclaim resources owned by this service even when call-end notification
    // arrives under an ordinary application's IPC identity.
    std::string identity = IPCSkeleton::ResetCallingIdentity();
    auto &zones = AudioZoneService::GetInstance();
    if (!deviceOffline) {
        zones.SetAudioZoneDevicesAvailable(state.zoneId, state.boundDevices, true);
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> toRestore;
        for (const auto &device : state.boundDevices) {
            bool reserved = std::any_of(reservedDevices.begin(), reservedDevices.end(), [&device](const auto &next) {
                return next != nullptr && device != nullptr && next->IsSameDeviceDesc(*device);
            });
            if (!reserved) {
                toRestore.push_back(device);
            }
        }
        zones.UnBindDeviceToAudioZone(state.zoneId, toRestore, false);
    }
    zones.ReleaseAudioZone(state.zoneId, true);
    IPCSkeleton::SetCallingIdentity(identity);
}

void AudioStreamSplitManager::StopSplit(SplitExitReason reason, const AudioDeviceDescriptor *offlineDevice)
{
    AudioStreamSplitState previous;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        previous = state_;
        state_ = {};
    }
    CHECK_AND_RETURN(previous.device != nullptr);
    for (const auto &bound : previous.boundDevices) {
        AudioDeviceManager::GetAudioDeviceManager().SetSplitDevice(bound, false);
    }
    if (offlineDevice != nullptr) {
        DestroySplitZone(previous, false, {std::make_shared<AudioDeviceDescriptor>(*offlineDevice)});
    } else {
        DestroySplitZone(previous, reason == SplitExitReason::DEVICE_OFFLINE);
    }
    RecordSplitEvent(previous, false, reason);
    auto core = AudioCoreService::GetCoreService();
    if (core != nullptr) {
        core->NotifyStreamSplitStateChanged();
    }
}

void AudioStreamSplitManager::HandleDeviceOffline(const AudioDeviceDescriptor &device)
{
    auto state = GetSplitStatus();
    if (state.device != nullptr && std::any_of(state.boundDevices.begin(), state.boundDevices.end(),
        [&device](const auto &bound) { return bound != nullptr && bound->IsSameDeviceDesc(device); })) {
        StopSplit(SplitExitReason::DEVICE_OFFLINE, &device);
    }
}

void AudioStreamSplitManager::HandleAppExit(int32_t uid)
{
    if (GetSplitStatus().uid == uid) {
        StopSplit(SplitExitReason::APP_KILLED);
    }
}

void AudioStreamSplitManager::HandleStreamState(int32_t uid, uint32_t streamId,
    StreamUsage usage, RendererState rendererState)
{
    auto state = GetSplitStatus();
    CHECK_AND_RETURN(state.device != nullptr);
    if (IsCallUsage(state.usage) && ((state.callStreamId == streamId && state.uid == uid &&
        (rendererState == RENDERER_STOPPED || rendererState == RENDERER_RELEASED)) ||
        (rendererState == RENDERER_RUNNING && (IsCallUsage(usage) ||
        usage == STREAM_USAGE_VOICE_MODEM_COMMUNICATION) && state.callStreamId != streamId))) {
        StopSplit(SplitExitReason::CALL_END);
    } else if (state.uid == uid && state.unworn && rendererState == RENDERER_RUNNING &&
        (IsCallUsage(state.usage) ? state.callStreamId == streamId : MEDIA_SPLIT_USAGES.count(usage) != 0)) {
        StopSplit(SplitExitReason::USER_EXIT);
    }
}

void AudioStreamSplitManager::UpdateSplitDeviceInfo(const std::shared_ptr<AudioDeviceDescriptor> &target,
    const AudioDeviceDescriptor &device, DeviceInfoUpdateCommand command)
{
    CHECK_AND_RETURN(target != nullptr && target->IsSameDeviceDesc(device));
    if (command == CATEGORY_UPDATE) {
        target->deviceCategory_ = device.deviceCategory_;
        target->isSupportSplit_ = target->IsSplitSupported();
    } else if (command == CONNECTSTATE_UPDATE) {
        target->connectState_ = device.connectState_;
    } else if (command == ENABLE_UPDATE) {
        target->isEnable_ = device.isEnable_;
    } else if (command == EXCEPTION_FLAG_UPDATE) {
        target->exceptionFlag_ = device.exceptionFlag_;
    }
}

void AudioStreamSplitManager::HandleSplitCategoryUpdated(AudioStreamSplitState &state,
    const AudioDeviceDescriptor &device)
{
    bool unworn = device.deviceCategory_ == BT_UNWEAR_HEADPHONE;
    CHECK_AND_RETURN(unworn != state.unworn);
    state.unworn = unworn;
    state.generation = ++generation_;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        state_ = state;
    }
    if (!unworn) {
        if (!state.suspended) {
            AudioZoneService::GetInstance().SetAudioZoneDevicesAvailable(state.zoneId, state.boundDevices, true);
            AudioZoneService::GetInstance().ResumeAudioFocusForExtAudioZone({state.zoneId});
        }
        return;
    }
    AudioZoneService::GetInstance().SetAudioZoneDevicesAvailable(state.zoneId, state.boundDevices, false);
    AudioZoneService::GetInstance().PauseAudioFocusForExtAudioZone({state.zoneId});
    auto core = AudioCoreService::GetCoreService();
    CHECK_AND_RETURN(core != nullptr);
    auto handler = core->GetAsyncActionHandler();
    if (handler == nullptr || !handler->PostAsyncAction({
        std::make_shared<SplitWearTimeoutAction>(state.generation), WEAR_TIMEOUT_MS})) {
        StopSplit(SplitExitReason::WEAR_TIMEOUT);
    }
}

void AudioStreamSplitManager::HandleSplitSuspendUpdated(AudioStreamSplitState &state)
{
    bool suspended = !state.device->isEnable_ || state.device->exceptionFlag_ ||
        state.device->connectState_ == SUSPEND_CONNECTED;
    CHECK_AND_RETURN(suspended != state.suspended);
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        state_.suspended = suspended;
    }
    if (suspended) {
        AudioZoneService::GetInstance().SetAudioZoneDevicesAvailable(state.zoneId, state.boundDevices, false);
        AudioZoneService::GetInstance().PauseAudioFocusForExtAudioZone({state.zoneId});
    } else if (!state.unworn) {
        AudioZoneService::GetInstance().SetAudioZoneDevicesAvailable(state.zoneId, state.boundDevices, true);
        AudioZoneService::GetInstance().ResumeAudioFocusForExtAudioZone({state.zoneId});
    }
}

void AudioStreamSplitManager::HandleDeviceInfoUpdated(const AudioDeviceDescriptor &device,
    DeviceInfoUpdateCommand command)
{
    auto state = GetSplitStatus();
    CHECK_AND_RETURN(state.device != nullptr && state.device->IsSameDeviceDesc(device));
    CHECK_AND_RETURN(AudioCoreService::GetCoreService() != nullptr);
    UpdateSplitDeviceInfo(state.device, device, command);
    for (const auto &bound : state.boundDevices) {
        UpdateSplitDeviceInfo(bound, device, command);
    }
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        state_ = state;
    }
    if (command == CATEGORY_UPDATE) {
        HandleSplitCategoryUpdated(state, device);
    } else if (command == CONNECTSTATE_UPDATE || command == ENABLE_UPDATE || command == EXCEPTION_FLAG_UPDATE) {
        HandleSplitSuspendUpdated(state);
    }
}

void AudioStreamSplitManager::HandleWearTimeout(uint64_t generation)
{
    auto state = GetSplitStatus();
    if (state.device != nullptr && state.unworn && state.generation == generation) {
        StopSplit(SplitExitReason::WEAR_TIMEOUT);
    }
}

void AudioStreamSplitManager::RecordSplitEvent(const AudioStreamSplitState &state, bool start,
    SplitExitReason reason)
{
    // Raw application identities and addresses are intentionally excluded from
    // diagnostics. HiSysEvent supplies the event timestamp.
    int64_t duration = start ? 0 : GetSplitTimeMs() - state.startTimeMs;
    auto writeEvent = [state, start, reason, duration]() {
        HiSysEventWrite(HiviewDFX::HiSysEvent::Domain::AUDIO, "AUDIO_STREAM_SPLIT",
            HiviewDFX::HiSysEvent::EventType::STATISTIC, "EVENT_TYPE", start ? "split_start" : "split_end",
            "DEVICE_TYPE", static_cast<int32_t>(state.device->deviceType_),
            "APP_NAME", GetEncryptStr(AudioBundleManager::GetBundleNameFromUid(state.uid)),
            "APP_UID", GetEncryptStr(std::to_string(state.uid)),
            "SPLIT_TYPE", IsCallUsage(state.usage) ? "voip_call" : "media",
            "DURATION_MS", duration, "EXIT_REASON", static_cast<int32_t>(reason));
    };
    auto handler = AudioCoreService::GetCoreService()->GetAsyncActionHandler();
    if (handler == nullptr || !handler->PostTask(writeEvent, "AudioStreamSplitStatistic")) {
        writeEvent();
    }
}
} // namespace AudioStandard
} // namespace OHOS
