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
#ifndef AUDIO_STREAM_SPLIT_MANAGER_H
#define AUDIO_STREAM_SPLIT_MANAGER_H

#include <atomic>
#include <mutex>
#include <set>
#include <string>
#include "audio_device_descriptor.h"
#include "audio_info.h"

namespace OHOS {
namespace AudioStandard {
enum class SplitType {
    MEDIA,
    CALL,
};

enum class SplitExitReason {
    USER_EXIT,
    DEVICE_OFFLINE,
    APP_KILLED,
    PREEMPTED,
    CONFLICT,
    WEAR_TIMEOUT,
    SPLIT_UNSUPPORTED,
    CALL_END,
    // The owner replaced its own split endpoint with another one.
    REPLACED,
};

// Split is scoped to one application (uid). A media split moves the media usages of
// that application to the split device; a call split moves its call usages there and
// leaves media on the default route.
struct AudioStreamSplitState {
    int32_t uid = INVALID_UID;
    int32_t zoneId = 0;
    SplitType splitType = SplitType::MEDIA;
    std::shared_ptr<AudioDeviceDescriptor> splitDevice;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> boundDevices;
    bool unworn = false;
    bool suspended = false;
    // Snapshot of the manager level "phone acts as a Bluetooth HFP sink" flag. While it
    // is set the split binding is kept but the split path stays closed.
    bool phoneAsBtSinkInCall = false;
    uint64_t generation = 0;
    int64_t startTimeMs = 0;
};

// The split is process wide state, so the manager is a static class instead of a
// singleton object. Mutations run under AudioCoreService::EventEntry::eventMutex_.
// The state mutex protects snapshots only; zone, routing and IPC calls never hold it.
class AudioStreamSplitManager {
public:
    AudioStreamSplitManager() = delete;
    AudioStreamSplitManager(const AudioStreamSplitManager &) = delete;
    AudioStreamSplitManager &operator=(const AudioStreamSplitManager &) = delete;

    // Whole feature gate, backed by the const.multimedia.audio.supportLocalCast product
    // property (the property keeps the product wording "local cast"). When it is off the
    // manager is inert and the routing paths behave exactly as they did before stream
    // splitting existed.
    static bool IsStreamSplitEnabled();
    // Test only: forces the gate on in unit tests, where a const.* product property
    // cannot be written at runtime. Production code never calls this.
    static void SetStreamSplitEnabledForTest(bool enabled);
    static int32_t StartSplit(int32_t uid, const std::shared_ptr<AudioDeviceDescriptor> &device,
        SplitType type = SplitType::MEDIA);
    static void StopSplit(SplitExitReason reason, const AudioDeviceDescriptor *offlineDevice = nullptr);
    static AudioStreamSplitState GetSplitStatus();
    static bool IsStreamSplit(int32_t uid, StreamUsage usage);
    static bool IsCallSplitActive();
    // Every route except the split owner must avoid the split endpoint. Callers that
    // legitimately act in the owner's name pass the owner uid explicitly.
    static bool IsDeviceConflict(const AudioDeviceDescriptor &device, int32_t uid = INVALID_UID);
    static bool DevicesConflict(const AudioDeviceDescriptor &first, const AudioDeviceDescriptor &second);
    static bool IsSplitUsage(StreamUsage usage);
    static SplitType GetSplitType(StreamUsage usage);
    static const std::set<StreamUsage> &GetSplitUsages(SplitType type);
    static void HandleDeviceOffline(const AudioDeviceDescriptor &device);
    static void HandleDeviceInfoUpdated(const AudioDeviceDescriptor &device, DeviceInfoUpdateCommand command);
    static void HandleAppExit(int32_t uid);
    static void HandleWearTimeout(uint64_t generation);
    // A call split only covers this call. Another call preempts it and the end of the
    // owner's call reclaims it, so the next call never inherits the binding.
    static void HandleCallStreamStateChanged(int32_t uid, StreamUsage usage, bool started);
    // The phone itself answers a call as a Bluetooth HFP sink. The DSP cannot run the
    // split path and the call at the same time, so the split is paused until inCall is false.
    static void HandleBluetoothSinkCallUpdated(bool inCall);
    // Hearing aid uses the short range radio exclusively, so splitting is not supported
    // while one is connected.
    static void SetSplitSupported(bool supported);
    static bool IsSplitSupported();
    // Drops the split state without touching zones or routing. Used when the zone service
    // is torn down and its zones are released wholesale.
    static void ResetForServiceDeinit();

    static std::string GetSplitDeviceTypeName(const std::shared_ptr<AudioDeviceDescriptor> &device);
    static std::string GetSplitExitReasonName(SplitExitReason reason);
    static bool IsWirelessDevice(DeviceType type);

private:
    static int32_t ValidateSplitDevice(const std::shared_ptr<AudioDeviceDescriptor> &device);
    static bool IsSameSplit(const AudioStreamSplitState &previous, int32_t uid,
        const std::shared_ptr<AudioDeviceDescriptor> &device, SplitType type);
    static void UpdateSplitDeviceInfo(const std::shared_ptr<AudioDeviceDescriptor> &target,
        const AudioDeviceDescriptor &device, DeviceInfoUpdateCommand command);
    // The zone keeps the descriptor instance owned by the global connected list, which is only
    // refreshed on connect. Push the validated device info onto that instance, because routing
    // hands it to the pipe.
    static void SyncZoneDeviceInfo(int32_t zoneId,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices);
    static int32_t CheckSplitZoneConflict(int32_t uid, int32_t splitZoneId, SplitType type);
    static int32_t CreateSplitZone(int32_t uid, const std::shared_ptr<AudioDeviceDescriptor> &device,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices,
        const AudioStreamSplitState &previous, SplitType type, int32_t &zoneId);
    static void RestoreSplitZoneBinding(int32_t uid, const AudioStreamSplitState &previous, int32_t zoneId,
        const std::shared_ptr<AudioDeviceDescriptor> &device,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices);
    static void PreemptPreviousSplit(const AudioStreamSplitState &previous, int32_t uid,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices);
    static void CommitSplitState(int32_t uid, int32_t zoneId,
        const std::shared_ptr<AudioDeviceDescriptor> &device,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices, SplitType type);
    // A call split drives the phone call scene so that the call path and the media
    // path stay separated. The scene is never taken away from another call owner.
    static void ApplyCallScene(int32_t uid);
    static void ResetCallSceneIfNeeded(const AudioStreamSplitState &previous, bool callOwnerGone = false);
    static void ReleaseCallScene(int32_t uid);
    static void HandlePendingCallScene(int32_t uid, bool started);
    static void ApplySplitCategoryChange(const AudioStreamSplitState &state, bool unworn);
    static void ApplySplitSuspendChange(const AudioStreamSplitState &state, bool suspended);
    static void DestroySplitZone(const AudioStreamSplitState &state, bool deviceOffline,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &reservedDevices = {});
    static void RecordSplitEvent(const AudioStreamSplitState &state, bool start, SplitExitReason reason);

    static std::mutex stateMutex_;
    static AudioStreamSplitState state_;
    static uint64_t generation_;
    static bool phoneAsBtSinkInCall_;
    static bool isSplitSupported_;
    // Test only override of the whole feature gate; always false in production.
    static std::atomic<bool> streamSplitEnabledForTest_;
    // Uid whose phone call scene is still held after its call split was released while a
    // call was running. The scene is dropped when that call finally ends.
    static int32_t pendingCallSceneUid_;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // AUDIO_STREAM_SPLIT_MANAGER_H
