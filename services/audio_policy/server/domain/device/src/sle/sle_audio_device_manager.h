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

#ifndef SLE_AUDIO_DEVICE_MANAGER_H
#define SLE_AUDIO_DEVICE_MANAGER_H

#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "audio_general_manager.h"
#include "audio_stream_descriptor.h"
#include "istandard_sle_audio_operation_callback.h"
#include "audio_common_utils.h"

namespace OHOS {
namespace AudioStandard {
struct SleVolumeConfigInfo {
    AudioVolumeType volumeType = STREAM_DEFAULT;
    int32_t volumeLevel = -1;
    int32_t volumeDegree = -1;
    bool isMute = false;

    SleVolumeConfigInfo() = default;
    SleVolumeConfigInfo(AudioVolumeType volumeType, int32_t volume) : volumeType(volumeType), volumeLevel(volume) {}
};

enum SleAudioStreamType : uint32_t {
    SLE_AUDIO_STREAM_NONE = 0x00000000,
    SLE_AUDIO_STREAM_UNDEFINED = 0x00000001,
    SLE_AUDIO_STREAM_MUSIC = 0x00000002,
    SLE_AUDIO_STREAM_VOICE_CALL = 0x00000004,
    SLE_AUDIO_STREAM_VOICE_ASSISTANT = 0x00000008,
    SLE_AUDIO_STREAM_RING = 0x00000010,
    SLE_AUDIO_STREAM_VOIP = 0x00000020,
    SLE_AUDIO_STREAM_GAME = 0x00000040,
    SLE_AUDIO_STREAM_RECORD = 0x00000080,
    SLE_AUDIO_STREAM_ALERT = 0x00000100,
    SLE_AUDIO_STREAM_VIDEO = 0x00000200,
    SLE_AUDIO_STREAM_GUID = 0x00000400,
    SLE_AUDIO_STREAM_ALARM = 0x00000800,
    SLE_AUDIO_STREAM_SING = 0x00001000,
};

enum SleTimeout : int32_t {
    SLE_STANDARD_TIMEOUT_MS = 1000,
    SLE_EXTENDED_TIMEOUT_MS = 2000,
    SLE_COLLABORATION_TIMEOUT_MS = 200,
};

class SleAudioDeviceManager : public SleAudioOperationCallback {
public:
    static SleAudioDeviceManager &GetInstance()
    {
        static SleAudioDeviceManager instance;
        return instance;
    }

    int32_t SetSleAudioOperationCallback(const sptr<IStandardSleAudioOperationCallback> &callback);

    // Callback Interface Implementations
    void GetSleAudioDeviceList(std::vector<AudioDeviceDescriptor> &devices) override;
    void GetSleVirtualAudioDeviceList(std::vector<AudioDeviceDescriptor> &devices) override;
    bool IsInBandRingOpen(const std::string &device) const override;
    uint32_t GetSupportStreamType(const std::string &device) const override;
    int32_t SetActiveSinkDevice(const std::string &device, uint32_t streamType) override;
    int32_t StartPlaying(const std::string &device, uint32_t streamType,
        int32_t timeoutMs = SLE_STANDARD_TIMEOUT_MS) override;
    int32_t StopPlaying(const std::string &device, uint32_t streamType) override;
    int32_t ConnectAllowedProfiles(const std::string &remoteAddr) const override;
    int32_t SetDeviceAbsVolume(const std::string &remoteAddr, uint32_t volume, uint32_t streamType) override;
    int32_t SendUserSelection(const std::string &device, uint32_t streamType, int32_t eventType) override;
    int32_t GetRenderPosition(const std::string &device, uint32_t &delayValue) override;
    int32_t GetDeviceProductId(const std::string &remoteAddr, std::string &productId) override;

    // Parameter Conversion Interface
    int32_t SetActiveDevice(const AudioDeviceDescriptor &deviceDesc, StreamUsage streamUsage,
        int32_t uid = INVALID_UID, bool isLoopback = false);
    int32_t SetActiveDevice(const AudioDeviceDescriptor &deviceDesc, SourceType sourceType,
        int32_t uid = INVALID_UID, bool isLoopback = false);
    int32_t StartPlaying(const AudioDeviceDescriptor &deviceDesc, StreamUsage streamUsage,
        int32_t uid = INVALID_UID, bool isLoopback = false);
    int32_t StopPlaying(const AudioDeviceDescriptor &deviceDesc, StreamUsage streamUsage,
        int32_t uid = INVALID_UID);
    int32_t StartPlaying(const AudioDeviceDescriptor &deviceDesc, SourceType sourceType,
        int32_t uid = INVALID_UID, bool isLoopback = false);
    int32_t StopPlaying(const AudioDeviceDescriptor &deviceDesc, SourceType sourceType,
        int32_t uid = INVALID_UID);
    int32_t SendUserSelection(const AudioDeviceDescriptor &deviceDesc,
        StreamUsage streamUsage, SleSelectState eventType = USER_SELECT_SLE);
    int32_t SendUserSelection(const AudioDeviceDescriptor &deviceDesc,
        SourceType sourceType, SleSelectState eventType = USER_SELECT_SLE);
    int32_t SetDeviceAbsVolume(const std::string &device, AudioStreamType streamType, int32_t volume);
    bool IsAudioLoopbackSupported(const std::string &remoteAddr) const override;

    // Core Device Management Methods
    int32_t AddNearlinkDevice(const AudioDeviceDescriptor &deviceDesc);
    int32_t RemoveNearlinkDevice(const AudioDeviceDescriptor &deviceDesc);
    void UpdateSleStreamTypeCount(const std::shared_ptr<AudioStreamDescriptor> &streamDesc, bool isRemoved = false);
    void ResetSleStreamTypeCount(const std::string &deviceAddr);
    // Returns the nearlink stream type map of the device, stream type -> (session ID -> stream owner uid).
    std::unordered_map<uint32_t, std::unordered_map<uint32_t, int32_t>> GetNearlinkStreamTypeMapByDevice(
        const std::string &deviceAddr);
    // Converts the running voip streams whose virtual call state has been changed to the cellular stream type.
    void MigrateVirtualCallStreams();

    // Device Volume Manager
    int32_t SetNearlinkDeviceMute(const std::string &device, AudioStreamType streamType, bool isMute);
    int32_t SetNearlinkDeviceVolume(const std::string &device, AudioStreamType streamType,
        VolumeScale &volume);
    int32_t GetVolumeDegreeByVolumeType(AudioVolumeType volumeType, const AudioDeviceDescriptor &deviceDesc);
    int32_t GetVolumeLevelByVolumeType(AudioVolumeType volumeType, const AudioDeviceDescriptor &deviceDesc);
    bool GetMuteStatusByVolumeType(AudioVolumeType volumeType, const std::string &nearLinkDevice);
    std::string GetActivatedDevice();

    uint32_t GetSleStreamTypeByStreamUsage(StreamUsage streamUsage, int32_t uid = INVALID_UID, bool isLoopback = false);
    uint32_t GetSleStreamTypeBySourceType(SourceType sourceType, int32_t uid = INVALID_UID) const;
    bool IsGameApp(int32_t uid);
private:
    SleAudioDeviceManager() = default;
    virtual ~SleAudioDeviceManager() = default;

    void UpdateStreamTypeMap(const std::string &deviceAddr, uint32_t streamType, uint32_t sessionId, bool isAdd,
        int32_t uid = INVALID_UID);
    // Drops the previous record of the session and stops the previous
    // stream when no other session shares it, then registers the session and its owner uid under the given type.
    void AddStreamTypeSessionLocked(const std::string &deviceAddr, uint32_t streamType, uint32_t sessionId,
        int32_t uid);
    // Drops the session from the record that owns it and stops the stream when no other session shares it.
    void RemoveStreamTypeSessionLocked(const std::string &deviceAddr, uint32_t sessionId);
    struct VoipSessionInfo {
        std::string deviceAddr;
        uint32_t sessionId;
        int32_t uid;
    };
    // Collects the recorded voip sessions whose virtual call state has been changed.
    std::vector<VoipSessionInfo> GetVoipSessionsToMigrate();
    // Updates the recorded sessions from the voip record to the voice call record.
    void UpdateRecordedSessions(std::unordered_map<uint32_t, int32_t> &sessionUidMap,
        std::unordered_map<uint32_t, int32_t> &voiceCallSessionUidMap,
        const std::vector<VoipSessionInfo> &voipSessions);

    bool IsNearlinkDevice(DeviceType deviceType);
    bool IsMoveToNearlinkDevice(const std::shared_ptr<AudioStreamDescriptor> &streamDesc);
    bool IsNearlinkMoveToOtherDevice(const std::shared_ptr<AudioStreamDescriptor> &streamDesc);

    sptr<IStandardSleAudioOperationCallback> callback_ = nullptr;

    std::mutex deviceVolumeConfigMutex_;
    std::unordered_map<std::string, std::pair<SleVolumeConfigInfo, SleVolumeConfigInfo>> deviceVolumeConfigInfo_;

    std::mutex startedSleStreamTypeMutex_;
    // Maps device MAC -> (stream type -> StreamTypeInfo (session ID -> owner uid, flag of isStarted))
    struct StreamTypeInfo {
        std::unordered_map<uint32_t, int32_t> sessionUidMap;
        bool isStarted = false;
    };
    std::unordered_map<std::string, std::unordered_map<uint32_t, StreamTypeInfo>> startedSleStreamType_;
    std::mutex clientTypeMapMutex_;
    std::unordered_map<int32_t, bool> clientTypeMap_;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // SLE_AUDIO_DEVICE_MANAGER_H
