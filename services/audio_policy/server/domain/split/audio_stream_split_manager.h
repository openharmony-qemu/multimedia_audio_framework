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

#include <mutex>
#include "audio_device_descriptor.h"
#include "audio_info.h"

namespace OHOS {
namespace AudioStandard {
enum class SplitExitReason {
    USER_EXIT,
    DEVICE_OFFLINE,
    APP_KILLED,
    CALL_END,
    PREEMPTED,
    CONFLICT,
    WEAR_TIMEOUT,
};

struct AudioStreamSplitState {
    int32_t uid = INVALID_UID;
    int32_t zoneId = 0;
    uint32_t callStreamId = INVALID_STREAM_ID;
    StreamUsage usage = STREAM_USAGE_UNKNOWN;
    std::shared_ptr<AudioDeviceDescriptor> device;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> boundDevices;
    bool unworn = false;
    bool suspended = false;
    uint64_t generation = 0;
    int64_t startTimeMs = 0;
};

// Mutations run under AudioCoreService::EventEntry::eventMutex_. The state
// mutex protects snapshots only; zone, routing and IPC calls never hold it.
class AudioStreamSplitManager {
public:
    static AudioStreamSplitManager &GetInstance();
    int32_t StartSplit(int32_t uid, StreamUsage usage, uint32_t streamId,
        const std::shared_ptr<AudioDeviceDescriptor> &device);
    void StopSplit(SplitExitReason reason, const AudioDeviceDescriptor *offlineDevice = nullptr);
    AudioStreamSplitState GetSplitStatus() const;
    bool IsCallSplit() const;
    bool IsStreamSplit(int32_t uid, uint32_t streamId, StreamUsage usage) const;
    bool IsDeviceConflict(const AudioDeviceDescriptor &device, int32_t uid = INVALID_UID) const;
    static bool DevicesConflict(const AudioDeviceDescriptor &first, const AudioDeviceDescriptor &second);
    static bool IsCallUsage(StreamUsage usage);
    void HandleDeviceOffline(const AudioDeviceDescriptor &device);
    void HandleDeviceInfoUpdated(const AudioDeviceDescriptor &device, DeviceInfoUpdateCommand command);
    void HandleAppExit(int32_t uid);
    void HandleStreamState(int32_t uid, uint32_t streamId, StreamUsage usage, RendererState state);
    void HandleWearTimeout(uint64_t generation);

private:
    AudioStreamSplitManager() = default;
    static int32_t ValidateSplitDevice(const std::shared_ptr<AudioDeviceDescriptor> &device);
    static void ResolveSplitUsage(int32_t uid, StreamUsage &usage, uint32_t streamId);
    static int32_t ResolveCallStreamId(int32_t uid, StreamUsage usage, uint32_t &streamId);
    static bool IsSameSplit(const AudioStreamSplitState &previous, int32_t uid, StreamUsage usage,
        uint32_t streamId, const std::shared_ptr<AudioDeviceDescriptor> &device);
    static void UpdateSplitDeviceInfo(const std::shared_ptr<AudioDeviceDescriptor> &target,
        const AudioDeviceDescriptor &device, DeviceInfoUpdateCommand command);
    int32_t CheckSplitZoneAvailable(int32_t uid, StreamUsage usage, uint32_t streamId, int32_t splitZoneId) const;
    int32_t CreateSplitZone(int32_t uid, StreamUsage usage, const std::shared_ptr<AudioDeviceDescriptor> &device,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices,
        const AudioStreamSplitState &previous, int32_t &zoneId);
    void RestoreSplitZoneBinding(int32_t uid, const AudioStreamSplitState &previous, int32_t zoneId,
        const std::shared_ptr<AudioDeviceDescriptor> &device,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices);
    void PreemptPreviousSplit(const AudioStreamSplitState &previous,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices);
    void CommitSplitState(int32_t uid, StreamUsage usage, uint32_t streamId, int32_t zoneId,
        const std::shared_ptr<AudioDeviceDescriptor> &device,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &boundDevices);
    void HandleSplitCategoryUpdated(AudioStreamSplitState &state, const AudioDeviceDescriptor &device);
    void HandleSplitSuspendUpdated(AudioStreamSplitState &state);
    void DestroySplitZone(const AudioStreamSplitState &state, bool deviceOffline,
        const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &reservedDevices = {});
    void RecordSplitEvent(const AudioStreamSplitState &state, bool start, SplitExitReason reason);
    mutable std::mutex stateMutex_;
    AudioStreamSplitState state_;
    uint64_t generation_ = 0;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // AUDIO_STREAM_SPLIT_MANAGER_H
