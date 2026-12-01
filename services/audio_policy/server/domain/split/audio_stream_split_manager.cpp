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
#include <cctype>
#include <set>
#include "parameters.h"
#include "audio_core_service.h"
#include "audio_bundle_manager.h"
#include "audio_utils.h"
#include "audio_errors.h"
#include "audio_zone_service.h"
#include "audio_device_manager.h"
#include "audio_pipe_manager.h"
#include "audio_scene_manager.h"
#include "audio_stream_collector.h"
#include "audio_stream_change_info.h"
#include "hisysevent.h"
#include "ipc_skeleton.h"

namespace OHOS {
namespace AudioStandard {
namespace {
constexpr int64_t WEAR_TIMEOUT_MS = 30000;
constexpr int32_t NO_SCENE_OWNER = 0;
const std::set<StreamUsage> MEDIA_SPLIT_USAGES = {
    STREAM_USAGE_MEDIA, STREAM_USAGE_MOVIE, STREAM_USAGE_GAME, STREAM_USAGE_AUDIOBOOK,
    STREAM_USAGE_NAVIGATION, STREAM_USAGE_VOICE_MESSAGE, STREAM_USAGE_VOICE_ASSISTANT,
};
// Only VOIP and video calls can be split. Modem calls keep the platform call routing
// and only preempt an existing call split when a new call is answered.
const std::set<StreamUsage> CALL_SPLIT_USAGES = {
    STREAM_USAGE_VOICE_COMMUNICATION, STREAM_USAGE_VIDEO_COMMUNICATION,
};

// One clock for both the wall clock timestamp and the elapsed duration. Using the wall
// clock keeps the statistic consistent with every other HiSysEvent timestamp.
int64_t GetCurrentTimeMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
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

std::mutex AudioStreamSplitManager::stateMutex_;
AudioStreamSplitState AudioStreamSplitManager::state_;
uint64_t AudioStreamSplitManager::generation_ = 0;
bool AudioStreamSplitManager::phoneAsBtSinkInCall_ = false;
bool AudioStreamSplitManager::isSplitSupported_ = true;
std::atomic<bool> AudioStreamSplitManager::streamSplitEnabledForTest_{false};
int32_t AudioStreamSplitManager::pendingCallSceneUid_ = INVALID_UID;

bool AudioStreamSplitManager::IsStreamSplitEnabled()
{
    // Product level master switch. Reading it once keeps every routing decision cheap and
    // gives the whole feature a single, consistent gate.
    static const bool enabled = system::GetBoolParameter("const.multimedia.audio.supportLocalCast", false);
    return enabled || streamSplitEnabledForTest_.load(std::memory_order_relaxed);
}

void AudioStreamSplitManager::SetStreamSplitEnabledForTest(bool enabled)
{
    AUDIO_INFO_LOG("stream split test gate: %{public}d", enabled);
    streamSplitEnabledForTest_.store(enabled, std::memory_order_relaxed);
}

bool AudioStreamSplitManager::IsSplitUsage(StreamUsage usage)
{
    return MEDIA_SPLIT_USAGES.count(usage) != 0 || CALL_SPLIT_USAGES.count(usage) != 0;
}

SplitType AudioStreamSplitManager::GetSplitType(StreamUsage usage)
{
    return CALL_SPLIT_USAGES.count(usage) != 0 ? SplitType::CALL : SplitType::MEDIA;
}

const std::set<StreamUsage> &AudioStreamSplitManager::GetSplitUsages(SplitType type)
{
    return type == SplitType::CALL ? CALL_SPLIT_USAGES : MEDIA_SPLIT_USAGES;
}

AudioStreamSplitState AudioStreamSplitManager::GetSplitStatus()
{
    AudioStreamSplitState result;
    CHECK_AND_RETURN_RET(IsStreamSplitEnabled(), result);
    std::lock_guard<std::mutex> lock(stateMutex_);
    result = state_;
    result.phoneAsBtSinkInCall = phoneAsBtSinkInCall_;
    result.splitDevice = CloneSplitDevice(state_.splitDevice);
    for (auto &device : result.boundDevices) {
        device = CloneSplitDevice(device);
    }
    return result;
}

bool AudioStreamSplitManager::IsStreamSplit(int32_t uid, StreamUsage usage)
{
    CHECK_AND_RETURN_RET(IsStreamSplitEnabled(), false);
    std::lock_guard<std::mutex> lock(stateMutex_);
    return state_.splitDevice != nullptr && state_.uid == uid &&
        GetSplitUsages(state_.splitType).count(usage) != 0;
}

bool AudioStreamSplitManager::IsCallSplitActive()
{
    CHECK_AND_RETURN_RET(IsStreamSplitEnabled(), false);
    std::lock_guard<std::mutex> lock(stateMutex_);
    return state_.splitDevice != nullptr && state_.splitType == SplitType::CALL;
}

bool AudioStreamSplitManager::DevicesConflict(const AudioDeviceDescriptor &first,
    const AudioDeviceDescriptor &second)
{
    if (first.networkId_ != LOCAL_NETWORK_ID || second.networkId_ != LOCAL_NETWORK_ID ||
        first.deviceType_ == DEVICE_TYPE_NONE || second.deviceType_ == DEVICE_TYPE_NONE) {
        return false;
    }
    if (IsWirelessDevice(first.deviceType_) && IsWirelessDevice(second.deviceType_)) {
        return true;
    }
    return first.deviceType_ == second.deviceType_ && first.macAddress_ == second.macAddress_;
}

bool AudioStreamSplitManager::IsDeviceConflict(const AudioDeviceDescriptor &device, int32_t uid)
{
    CHECK_AND_RETURN_RET(IsStreamSplitEnabled(), false);
    std::lock_guard<std::mutex> lock(stateMutex_);
    return state_.splitDevice != nullptr && state_.uid != uid && DevicesConflict(*state_.splitDevice, device);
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

bool AudioStreamSplitManager::IsSameSplit(const AudioStreamSplitState &previous, int32_t uid,
    const std::shared_ptr<AudioDeviceDescriptor> &device, SplitType type)
{
    return previous.uid == uid && previous.splitType == type && previous.splitDevice != nullptr &&
        previous.splitDevice->IsSameDeviceDesc(*device);
}

int32_t AudioStreamSplitManager::CheckSplitZoneConflict(int32_t uid, int32_t splitZoneId, SplitType type)
{
    auto &zones = AudioZoneService::GetInstance();
    for (const auto &splitUsage : GetSplitUsages(type)) {
        int32_t ownerZone = zones.FindAudioZone(uid, splitUsage, OUTPUT_DEVICE);
        CHECK_AND_RETURN_RET(ownerZone == 0 || ownerZone == splitZoneId, ERR_INVALID_OPERATION);
    }
    return SUCCESS;
}

int32_t AudioStreamSplitManager::CreateSplitZone(int32_t uid,
    const std::shared_ptr<AudioDeviceDescriptor> &device,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices,
    const AudioStreamSplitState &previous, SplitType type, int32_t &zoneId)
{
    auto &zones = AudioZoneService::GetInstance();
    AudioZoneContext context;
    context.backStrategy_ = MediaBackStrategy::KEEP;
    context.supportType_ = AudioZoneSupportType::PLAY_ONLY;
    uint64_t generation = 0;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        generation = ++generation_;
    }
    // The zone call must not run while holding stateMutex_: it takes the zone lock and may
    // call back into the interrupt service.
    zoneId = zones.CreateAudioZone("AudioStreamSplit_" + std::to_string(generation), context, 0, true);
    CHECK_AND_RETURN_RET(zoneId > 0, ERR_OPERATION_FAILED);
    int32_t ret = zones.BindDeviceToAudioZone(zoneId, boundDevices, false);
    if (ret == SUCCESS) {
        ret = zones.SetAudioZoneDevicesAvailable(zoneId, boundDevices, true);
    }
    if (ret == SUCCESS) {
        // The bind above prefers the descriptor instance owned by the global connected list.
        // That instance is only refreshed when a device connects, so a category change that
        // happened before this split existed never reached it. The devices validated by the
        // caller are the authoritative ones: push their state onto the instance the zone and
        // the pipe share, otherwise the stream is routed to a stale device.
        SyncZoneDeviceInfo(zoneId, boundDevices);
    }
    if (ret != SUCCESS) {
        zones.ReleaseAudioZone(zoneId, true);
        return ret;
    }
    // A media split moves only media usages of the split UID into the split zone; a call
    // split moves only its call usages. Every other usage keeps the default route.
    std::set<AudioZoneStream> splitStreams;
    for (const auto &usage : GetSplitUsages(type)) {
        splitStreams.insert(AudioZoneStream(usage));
    }
    ret = zones.AddUidStreamsToAudioZone(zoneId, uid, splitStreams, true);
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
    if (previous.splitDevice != nullptr && previous.uid == uid) {
        std::set<AudioZoneStream> prevSplitStreams;
        for (const auto &usage : GetSplitUsages(previous.splitType)) {
            prevSplitStreams.insert(AudioZoneStream(usage));
        }
        zones.AddUidStreamsToAudioZone(previous.zoneId, previous.uid, prevSplitStreams, true);
    }
    if (previous.splitDevice == nullptr || !previous.splitDevice->IsSameDeviceDesc(*device)) {
        zones.UnBindDeviceToAudioZone(zoneId, boundDevices, false);
    }
    zones.ReleaseAudioZone(zoneId, true);
}

void AudioStreamSplitManager::PreemptPreviousSplit(const AudioStreamSplitState &previous, int32_t uid,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices)
{
    CHECK_AND_RETURN(previous.splitDevice != nullptr);
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        state_ = {};
    }
    // Replacing the endpoint of the same application is not a preemption; it is the same
    // owner moving its own split. Only a different application preempts.
    const SplitExitReason reason = previous.uid == uid ? SplitExitReason::REPLACED : SplitExitReason::PREEMPTED;
    // The staged zone already owns this device when replacing on the same
    // endpoint. Do not put it back into the global device list.
    DestroySplitZone(previous, false, boundDevices);
    RecordSplitEvent(previous, false, reason);
    ResetCallSceneIfNeeded(previous);
}

void AudioStreamSplitManager::CommitSplitState(int32_t uid, int32_t zoneId,
    const std::shared_ptr<AudioDeviceDescriptor> &device,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices, SplitType type)
{
    AudioStreamSplitState next;
    next.uid = uid;
    next.zoneId = zoneId;
    next.splitType = type;
    next.splitDevice = CloneSplitDevice(device);
    next.splitDevice->isSupportSplit_ = next.splitDevice->IsSplitSupported();
    // Only the split route marks its endpoints, so that a stream device can be recognised
    // as living on the split path without consulting the manager.
    next.splitDevice->isSplitDevice_ = true;
    for (const auto &bound : boundDevices) {
        auto clone = CloneSplitDevice(bound);
        CHECK_AND_CONTINUE(clone != nullptr);
        clone->isSupportSplit_ = clone->IsSplitSupported();
        clone->isSplitDevice_ = true;
        next.boundDevices.push_back(clone);
    }
    next.startTimeMs = GetCurrentTimeMs();
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        next.phoneAsBtSinkInCall = phoneAsBtSinkInCall_;
        next.generation = generation_;
        state_ = next;
        // The scene now belongs to this split; any pending reclaim is obsolete.
        pendingCallSceneUid_ = INVALID_UID;
    }
    RecordSplitEvent(next, true, SplitExitReason::USER_EXIT);
    if (next.phoneAsBtSinkInCall) {
        // The DSP keeps the call path; a split created during a Bluetooth sink call
        // stays bound but does not open its path until the call ends.
        AudioZoneService::GetInstance().SetAudioZoneDevicesAvailable(next.zoneId, next.boundDevices, false);
        AudioZoneService::GetInstance().PauseAudioFocusForExtAudioZone({next.zoneId});
    }
    if (type == SplitType::CALL) {
        ApplyCallScene(uid);
    }
}

void AudioStreamSplitManager::ApplyCallScene(int32_t uid)
{
    auto core = AudioCoreService::GetCoreService();
    CHECK_AND_RETURN(core != nullptr);
    // Only apply the phone call scene while the owner really has a running call, and never
    // take the scene away from another application that owns it.
    auto pipeManager = AudioPipeManager::GetPipeManager();
    CHECK_AND_RETURN(pipeManager != nullptr && pipeManager->HasRunningCallOfUid(uid));
    auto &sceneManager = AudioSceneManager::GetInstance();
    int32_t ownerUid = sceneManager.GetAudioSceneOwnerUid();
    CHECK_AND_RETURN(ownerUid == uid || ownerUid == NO_SCENE_OWNER);
    AUDIO_INFO_LOG("call split starts, switch to phone call scene for uid %{public}d", uid);
    core->SetAudioScene(AUDIO_SCENE_PHONE_CALL, uid);
}

void AudioStreamSplitManager::ReleaseCallScene(int32_t uid)
{
    auto &sceneManager = AudioSceneManager::GetInstance();
    CHECK_AND_RETURN(sceneManager.GetAudioSceneOwnerUid() == uid);
    CHECK_AND_RETURN(sceneManager.GetAudioScene(true) != AUDIO_SCENE_DEFAULT);
    auto core = AudioCoreService::GetCoreService();
    CHECK_AND_RETURN(core != nullptr);
    AUDIO_INFO_LOG("call split ends, reset audio scene for uid %{public}d", uid);
    core->SetAudioScene(AUDIO_SCENE_DEFAULT, 0, 0);
}

void AudioStreamSplitManager::ResetCallSceneIfNeeded(const AudioStreamSplitState &previous, bool callOwnerGone)
{
    CHECK_AND_RETURN(previous.splitType == SplitType::CALL);
    if (!callOwnerGone) {
        auto pipeManager = AudioPipeManager::GetPipeManager();
        if (pipeManager != nullptr && pipeManager->HasRunningSplitCallOfUid(previous.uid)) {
            // The owner still has a running split call. Keeping the scene is correct, but it
            // must be released when that call finally ends instead of leaking forever.
            std::lock_guard<std::mutex> lock(stateMutex_);
            pendingCallSceneUid_ = previous.uid;
            AUDIO_INFO_LOG("call split released, keep scene until uid %{public}d call ends", previous.uid);
            return;
        }
    }
    ReleaseCallScene(previous.uid);
}

void AudioStreamSplitManager::HandlePendingCallScene(int32_t uid, bool started)
{
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        CHECK_AND_RETURN(pendingCallSceneUid_ == uid);
    }
    CHECK_AND_RETURN(!started);
    auto pipeManager = AudioPipeManager::GetPipeManager();
    CHECK_AND_RETURN(pipeManager == nullptr || !pipeManager->HasRunningSplitCallOfUid(uid));
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        CHECK_AND_RETURN(pendingCallSceneUid_ == uid);
        pendingCallSceneUid_ = INVALID_UID;
    }
    ReleaseCallScene(uid);
}

int32_t AudioStreamSplitManager::StartSplit(int32_t uid,
    const std::shared_ptr<AudioDeviceDescriptor> &device, SplitType type)
{
    CHECK_AND_RETURN_RET(IsStreamSplitEnabled(), ERR_NOT_SUPPORTED);
    CHECK_AND_RETURN_RET(uid > 0, ERR_INVALID_PARAM);
    CHECK_AND_RETURN_RET_LOG(IsSplitSupported(), ERR_NOT_SUPPORTED,
        "split is not supported, hearing aid is connected");
    int32_t ret = ValidateSplitDevice(device);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    auto previous = GetSplitStatus();
    ret = CheckSplitZoneConflict(uid, previous.zoneId, type);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    if (IsSameSplit(previous, uid, device, type)) {
        return SUCCESS;
    }
    // A call split owns its endpoint for privacy: a media split never preempts it.
    if (previous.splitDevice != nullptr && previous.splitType == SplitType::CALL && type != SplitType::CALL) {
        AUDIO_WARNING_LOG("media split refused, call split of uid %{public}d is active", previous.uid);
        return DEVICE_CONFLICT_WITH_CALL_SPLIT;
    }
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> boundDevices = {device};
    int32_t zoneId = 0;
    ret = CreateSplitZone(uid, device, boundDevices, previous, type, zoneId);
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    PreemptPreviousSplit(previous, uid, boundDevices);
    CommitSplitState(uid, zoneId, device, boundDevices, type);
    return SUCCESS;
}

void AudioStreamSplitManager::DestroySplitZone(const AudioStreamSplitState &state, bool deviceOffline,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &reservedDevices)
{
    // Reclaim zone resources under the service identity so that the operation
    // is not limited by the identity of the triggering caller.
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
                // The device goes back to the global list, where it is no longer an endpoint
                // of the split route. Drop the marker on the copy so that a later plain
                // stream routed to the same device is not reported as a split stream.
                auto restore = std::make_shared<AudioDeviceDescriptor>(*device);
                restore->isSplitDevice_ = false;
                toRestore.push_back(restore);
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
    CHECK_AND_RETURN(previous.splitDevice != nullptr);
    if (offlineDevice != nullptr) {
        DestroySplitZone(previous, false, {std::make_shared<AudioDeviceDescriptor>(*offlineDevice)});
    } else {
        DestroySplitZone(previous, reason == SplitExitReason::DEVICE_OFFLINE);
    }
    RecordSplitEvent(previous, false, reason);
    ResetCallSceneIfNeeded(previous, reason == SplitExitReason::APP_KILLED);
    auto core = AudioCoreService::GetCoreService();
    if (core != nullptr) {
        core->NotifyStreamSplitStateChanged();
        // The routing of every usages of the owner changes with the split, so the device
        // must be re-fetched here. Callers that used to fetch on their own no longer need to.
        core->TriggerFetchDevice(AudioStreamDeviceChangeReason::UNKNOWN);
    }
}

void AudioStreamSplitManager::HandleDeviceOffline(const AudioDeviceDescriptor &device)
{
    CHECK_AND_RETURN(IsStreamSplitEnabled());
    auto state = GetSplitStatus();
    if (state.splitDevice != nullptr && std::any_of(state.boundDevices.begin(), state.boundDevices.end(),
        [&device](const auto &bound) { return bound != nullptr && bound->IsSameDeviceDesc(device); })) {
        StopSplit(SplitExitReason::DEVICE_OFFLINE, &device);
    }
}

void AudioStreamSplitManager::HandleAppExit(int32_t uid)
{
    CHECK_AND_RETURN(IsStreamSplitEnabled());
    if (GetSplitStatus().uid == uid) {
        StopSplit(SplitExitReason::APP_KILLED);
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

void AudioStreamSplitManager::SyncZoneDeviceInfo(int32_t zoneId,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices)
{
    auto zoneDevices = AudioZoneService::GetInstance().GetAllOutputDevices(zoneId);
    for (const auto &device : devices) {
        CHECK_AND_CONTINUE(device != nullptr);
        auto it = std::find_if(zoneDevices.begin(), zoneDevices.end(),
            [&device](const auto &zoneDevice) {
                return zoneDevice != nullptr && zoneDevice->IsSameDeviceDesc(*device);
            });
        // When the zone already owns the instance it kept from the connected list, that
        // instance may still describe the state the device had when it connected.
        CHECK_AND_CONTINUE(it != zoneDevices.end() && *it != nullptr);
        UpdateSplitDeviceInfo(*it, *device, CATEGORY_UPDATE);
        UpdateSplitDeviceInfo(*it, *device, CONNECTSTATE_UPDATE);
        UpdateSplitDeviceInfo(*it, *device, ENABLE_UPDATE);
        UpdateSplitDeviceInfo(*it, *device, EXCEPTION_FLAG_UPDATE);
        AUDIO_INFO_LOG("split zone %{public}d syncs device %{public}d, category %{public}d, support split %{public}d",
            zoneId, (*it)->deviceType_, (*it)->deviceCategory_, (*it)->isSupportSplit_);
    }
}

void AudioStreamSplitManager::ApplySplitCategoryChange(const AudioStreamSplitState &state, bool unworn)
{
    if (!unworn) {
        if (!state.suspended && !state.phoneAsBtSinkInCall) {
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

void AudioStreamSplitManager::ApplySplitSuspendChange(const AudioStreamSplitState &state, bool suspended)
{
    if (suspended) {
        AudioZoneService::GetInstance().SetAudioZoneDevicesAvailable(state.zoneId, state.boundDevices, false);
        AudioZoneService::GetInstance().PauseAudioFocusForExtAudioZone({state.zoneId});
    } else if (!state.unworn && !state.phoneAsBtSinkInCall) {
        AudioZoneService::GetInstance().SetAudioZoneDevicesAvailable(state.zoneId, state.boundDevices, true);
        AudioZoneService::GetInstance().ResumeAudioFocusForExtAudioZone({state.zoneId});
    }
}

void AudioStreamSplitManager::HandleDeviceInfoUpdated(const AudioDeviceDescriptor &device,
    DeviceInfoUpdateCommand command)
{
    CHECK_AND_RETURN(IsStreamSplitEnabled());
    CHECK_AND_RETURN(AudioCoreService::GetCoreService() != nullptr);
    CHECK_AND_RETURN(command == CATEGORY_UPDATE || command == CONNECTSTATE_UPDATE ||
        command == ENABLE_UPDATE || command == EXCEPTION_FLAG_UPDATE);
    bool unworn = false;
    bool suspended = false;
    AudioStreamSplitState snapshot;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        CHECK_AND_RETURN(state_.splitDevice != nullptr && state_.splitDevice->IsSameDeviceDesc(device));
        // Only the device snapshot is updated in place. The derived flags are recomputed
        // here and handed to the zone logic outside the lock, so a concurrent snapshot
        // reader never sees a half written state.
        UpdateSplitDeviceInfo(state_.splitDevice, device, command);
        for (const auto &bound : state_.boundDevices) {
            UpdateSplitDeviceInfo(bound, device, command);
        }
        if (command == CATEGORY_UPDATE) {
            unworn = state_.splitDevice->deviceCategory_ == BT_UNWEAR_HEADPHONE;
            CHECK_AND_RETURN(unworn != state_.unworn);
            state_.unworn = unworn;
            state_.generation = ++generation_;
        } else {
            suspended = !state_.splitDevice->isEnable_ || state_.splitDevice->exceptionFlag_ ||
                state_.splitDevice->connectState_ == SUSPEND_CONNECTED;
            CHECK_AND_RETURN(suspended != state_.suspended);
            state_.suspended = suspended;
        }
        snapshot = state_;
        snapshot.phoneAsBtSinkInCall = phoneAsBtSinkInCall_;
    }
    if (command == CATEGORY_UPDATE) {
        ApplySplitCategoryChange(snapshot, unworn);
    } else {
        ApplySplitSuspendChange(snapshot, suspended);
    }
}

void AudioStreamSplitManager::HandleWearTimeout(uint64_t generation)
{
    CHECK_AND_RETURN(IsStreamSplitEnabled());
    auto state = GetSplitStatus();
    if (state.splitDevice != nullptr && state.unworn && state.generation == generation) {
        StopSplit(SplitExitReason::WEAR_TIMEOUT);
    }
}

void AudioStreamSplitManager::HandleCallStreamStateChanged(int32_t uid, StreamUsage usage, bool started)
{
    CHECK_AND_RETURN(IsStreamSplitEnabled());
    auto state = GetSplitStatus();
    if (state.splitDevice == nullptr || state.splitType != SplitType::CALL) {
        // No call split is active, but a released call split may still be holding the phone
        // call scene for this very call.
        HandlePendingCallScene(uid, started);
        return;
    }
    auto &collector = AudioStreamCollector::GetAudioStreamCollector();
    CHECK_AND_RETURN(collector.IsCallStreamUsage(usage));
    if (started) {
        if (uid == state.uid) {
            // The owner's call finally runs. The split could have been created before the
            // call started, so make sure the call scene is applied now.
            ApplyCallScene(uid);
            return;
        }
        // A call split only serves the call that created it. Any new call from another
        // application preempts it so that the new call starts from the default route.
        AUDIO_INFO_LOG("new call of uid %{public}d preempts call split of uid %{public}d",
            uid, state.uid);
        StopSplit(SplitExitReason::PREEMPTED);
        return;
    }
    // The owner keeps the split until its last call stream is gone. Media usages of the
    // same application never extend the split lifetime.
    CHECK_AND_RETURN(uid == state.uid);
    auto pipeManager = AudioPipeManager::GetPipeManager();
    CHECK_AND_RETURN(pipeManager == nullptr || !pipeManager->HasRunningSplitCallOfUid(state.uid));
    AUDIO_INFO_LOG("call of uid %{public}d ended, reclaim call split", uid);
    StopSplit(SplitExitReason::CALL_END);
}

void AudioStreamSplitManager::HandleBluetoothSinkCallUpdated(bool inCall)
{
    CHECK_AND_RETURN(IsStreamSplitEnabled());
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        CHECK_AND_RETURN(phoneAsBtSinkInCall_ != inCall);
        phoneAsBtSinkInCall_ = inCall;
    }
    AUDIO_INFO_LOG("bluetooth sink call updated, inCall: %{public}d", inCall);
    auto state = GetSplitStatus();
    CHECK_AND_RETURN(state.splitDevice != nullptr);
    if (inCall) {
        AudioZoneService::GetInstance().SetAudioZoneDevicesAvailable(state.zoneId, state.boundDevices, false);
        AudioZoneService::GetInstance().PauseAudioFocusForExtAudioZone({state.zoneId});
    } else if (!state.unworn && !state.suspended) {
        AudioZoneService::GetInstance().SetAudioZoneDevicesAvailable(state.zoneId, state.boundDevices, true);
        AudioZoneService::GetInstance().ResumeAudioFocusForExtAudioZone({state.zoneId});
    }
}

void AudioStreamSplitManager::SetSplitSupported(bool supported)
{
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        CHECK_AND_RETURN(isSplitSupported_ != supported);
        isSplitSupported_ = supported;
    }
    AUDIO_INFO_LOG("split supported updated, supported: %{public}d", supported);
    CHECK_AND_RETURN(!supported);
    StopSplit(SplitExitReason::SPLIT_UNSUPPORTED);
}

bool AudioStreamSplitManager::IsSplitSupported()
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    return isSplitSupported_;
}

void AudioStreamSplitManager::ResetForServiceDeinit()
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    // The zone service releases every zone itself, so no zone or routing side effect is
    // allowed here: a fetch during teardown would run against a half torn down service.
    state_ = {};
    phoneAsBtSinkInCall_ = false;
    isSplitSupported_ = true;
    pendingCallSceneUid_ = INVALID_UID;
}

std::string AudioStreamSplitManager::GetSplitDeviceTypeName(
    const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    CHECK_AND_RETURN_RET(device != nullptr, "unknown");
    std::string name = device->GetDeviceTypeString();
    std::transform(name.begin(), name.end(), name.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return name;
}

std::string AudioStreamSplitManager::GetSplitExitReasonName(SplitExitReason reason)
{
    switch (reason) {
        case SplitExitReason::DEVICE_OFFLINE:
            return "device_offline";
        case SplitExitReason::APP_KILLED:
            return "app_killed";
        case SplitExitReason::PREEMPTED:
            return "preempted";
        case SplitExitReason::REPLACED:
            return "replaced";
        case SplitExitReason::CONFLICT:
            return "conflict";
        case SplitExitReason::WEAR_TIMEOUT:
            return "wear_timeout";
        case SplitExitReason::SPLIT_UNSUPPORTED:
            return "split_unsupported";
        case SplitExitReason::CALL_END:
            return "call_end";
        case SplitExitReason::USER_EXIT:
        default:
            return "user_exit";
    }
}

// Devices that take over the phone's wireless egress, so splitting one of them means the
// other one has to leave the phone. Wider than AudioPolicyUtils::IsWirelessDevice (it also
// covers HEARING_AID, BT_SPP and NEARLINK_PORT); keep the sets separate unless the split
// conflict rules are re-checked as well.
bool AudioStreamSplitManager::IsWirelessDevice(DeviceType type)
{
    return type == DEVICE_TYPE_BLUETOOTH_A2DP || type == DEVICE_TYPE_BLUETOOTH_SCO ||
        type == DEVICE_TYPE_NEARLINK || type == DEVICE_TYPE_HEARING_AID ||
        type == DEVICE_TYPE_BT_SPP || type == DEVICE_TYPE_NEARLINK_PORT;
}

void AudioStreamSplitManager::RecordSplitEvent(const AudioStreamSplitState &state, bool start,
    SplitExitReason reason)
{
    CHECK_AND_RETURN(state.splitDevice != nullptr);
    // Only the application package name and uid are recorded. Addresses, PCM content and
    // any other application data never reach this event.
    const std::string deviceType = GetSplitDeviceTypeName(state.splitDevice);
    const std::string exitReason = GetSplitExitReasonName(reason);
    const std::string splitType = state.splitType == SplitType::CALL ? "voip_call" : "media";
    const int32_t uid = state.uid;
    const int64_t startTimeMs = state.startTimeMs;
    auto writeEvent = [start, deviceType, exitReason, splitType, uid, startTimeMs]() {
        if (start) {
            HiSysEventWrite(HiviewDFX::HiSysEvent::Domain::AUDIO, "AUDIO_STREAM_SPLIT",
                HiviewDFX::HiSysEvent::EventType::STATISTIC, "EVENT_TYPE", "split_start",
                "DEVICE_TYPE", deviceType, "APP_NAME", AudioBundleManager::GetBundleNameFromUid(uid),
                "APP_UID", uid, "SPLIT_TYPE", splitType, "TIMESTAMP", GetCurrentTimeMs());
            return;
        }
        HiSysEventWrite(HiviewDFX::HiSysEvent::Domain::AUDIO, "AUDIO_STREAM_SPLIT",
            HiviewDFX::HiSysEvent::EventType::STATISTIC, "EVENT_TYPE", "split_end",
            "DEVICE_TYPE", deviceType, "APP_NAME", AudioBundleManager::GetBundleNameFromUid(uid),
            "APP_UID", uid, "SPLIT_TYPE", splitType, "DURATION_MS", GetCurrentTimeMs() - startTimeMs,
            "EXIT_REASON", exitReason, "TIMESTAMP", GetCurrentTimeMs());
    };
    auto core = AudioCoreService::GetCoreService();
    auto handler = core == nullptr ? nullptr : core->GetAsyncActionHandler();
    if (handler == nullptr || !handler->PostTask(writeEvent, "AudioStreamSplitStatistic")) {
        writeEvent();
    }
}
} // namespace AudioStandard
} // namespace OHOS
