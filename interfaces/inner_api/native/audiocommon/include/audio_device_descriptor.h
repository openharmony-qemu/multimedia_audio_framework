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

#ifndef AUDIO_DEVICE_DESCRIPTOR_H
#define AUDIO_DEVICE_DESCRIPTOR_H

#include <memory>
#include <map>
#include "parcel.h"
#include "audio_device_info.h"
#include "audio_info.h"
#include <optional>

namespace OHOS {
namespace AudioStandard {

inline bool IsUsb(DeviceType deviceType)
{
    return deviceType == DEVICE_TYPE_USB_HEADSET || deviceType == DEVICE_TYPE_USB_ARM_HEADSET ||
        deviceType == DEVICE_TYPE_LINE_DIGITAL;
}

inline bool IsBtDevice(DeviceType deviceType)
{
    return deviceType == DEVICE_TYPE_BLUETOOTH_SCO || deviceType == DEVICE_TYPE_BLUETOOTH_A2DP ||
        deviceType == DEVICE_TYPE_BLUETOOTH_A2DP_IN;
}

inline bool IsBtOrSppDevice(DeviceType deviceType)
{
    return IsBtDevice(deviceType) || deviceType == DEVICE_TYPE_BT_SPP;
}

inline bool IsBtInputDevice(DeviceType deviceType)
{
    return deviceType == DEVICE_TYPE_BLUETOOTH_SCO || deviceType == DEVICE_TYPE_BLUETOOTH_A2DP_IN ||
        deviceType == DEVICE_TYPE_BT_SPP;
}

inline bool IsNearlinkDevice(DeviceType deviceType)
{
    return deviceType == DEVICE_TYPE_NEARLINK || deviceType == DEVICE_TYPE_NEARLINK_IN;
}

inline bool IsNearlinkOrPortDevice(DeviceType deviceType)
{
    return IsNearlinkDevice(deviceType) || deviceType == DEVICE_TYPE_NEARLINK_PORT;
}

inline bool IsNearlinkInputDevice(DeviceType deviceType)
{
    return deviceType == DEVICE_TYPE_NEARLINK_IN || deviceType == DEVICE_TYPE_NEARLINK_PORT;
}

class AudioDeviceDescriptor;
// input device and putput device
using AudioDevicePair = std::pair<std::shared_ptr<AudioDeviceDescriptor>, std::shared_ptr<AudioDeviceDescriptor>>;
using DevicePair = AudioDevicePair; // Kept for backward compatibility.

/**
 * @brief The AudioDeviceDescriptor provides
 *         different sets of audio devices and their roles
 */
class AudioDeviceDescriptor : public Parcelable {
public:
    enum {
        AUDIO_DEVICE_DESCRIPTOR,
        DEVICE_INFO,
    };

    class ClientInfo {
    public:
        bool hasBTPermission_ = false;
        bool hasSystemPermission_ = false;
        int32_t apiVersion_ = 0;
        bool isSupportedDevice_ = true;

        ClientInfo() = default;
        ClientInfo(int32_t apiVersion)
            : apiVersion_(apiVersion) {}
        ClientInfo(bool hasBTPermission, bool hasSystemPermission, int32_t apiVersion)
            : hasBTPermission_(hasBTPermission), hasSystemPermission_(hasSystemPermission), apiVersion_(apiVersion) {}
    };

    AudioDeviceDescriptor(int32_t descriptorType = AUDIO_DEVICE_DESCRIPTOR);

    AudioDeviceDescriptor(DeviceType type, DeviceRole role);

    AudioDeviceDescriptor(DeviceType type, DeviceRole role, int32_t interruptGroupId, int32_t volumeGroupId,
        std::string networkId);

    AudioDeviceDescriptor(const AudioDeviceDescriptor &deviceDescriptor);

    AudioDeviceDescriptor(const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor);

    virtual ~AudioDeviceDescriptor();

    DeviceType getType() const;

    DeviceRole getRole() const;

    int32_t GetDeviceId() const;

    std::string GetMacAddress() const;

    uint32_t GetDeviceSupportMmap() const;

    std::list<DeviceStreamInfo> GetAudioStreamInfo() const;

    std::unordered_map<std::string, std::string> ParseAudioParameters(const std::string &audioParameters);

    void UpdateDeviceInfoByAudioParameters(const std::string &audioParameters);

    DeviceCategory GetDeviceCategory() const;

    void SetDevicePrivacyType(AudioDevicePrivacyType privacyType);

    AudioDevicePrivacyType GetDevicePrivacyType() const;

    bool IsAudioDeviceDescriptor() const;

    bool Marshalling(Parcel &parcel) const override;

    void UnmarshallingSelf(Parcel &parcel);

    void UnmarshallingSelfExt(Parcel &parcel);

    static AudioDeviceDescriptor *Unmarshalling(Parcel &parcel);

    static void MapInputDeviceType(std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs);

    void SetDeviceInfo(std::string deviceName, std::string macAddress);

    void SetDeviceCapability(const std::list<DeviceStreamInfo> &audioStreamInfo, int32_t channelMask,
        int32_t channelIndexMasks = 0);

    void SetExtraDeviceInfo(const DStatusInfo &statusInfo, bool hasSystemPermission);

    bool IsSameDeviceDesc(const AudioDeviceDescriptor &deviceDescriptor) const;

    bool IsSameDeviceDescPtr(const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor) const;

    bool IsSameBtDeviceDesc(const AudioDeviceDescriptor &deviceDescriptor) const;

    bool IsSameBtDeviceDescPtr(const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor) const;

    bool IsSameBtOrSppDeviceDesc(const AudioDeviceDescriptor &deviceDescriptor) const;

    bool IsSameBtOrSppDeviceDescPtr(const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor) const;

    bool IsSameNearlinkOrPortDeviceDesc(const AudioDeviceDescriptor &deviceDescriptor) const;

    bool IsSameNearlinkOrPortDeviceDescPtr(const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor) const;

    bool IsSameDeviceInfo(const AudioDeviceDescriptor &deviceInfo) const;

    bool IsPairedDeviceDesc(const AudioDeviceDescriptor &deviceDescriptor) const;

    bool IsDistributedSpeaker() const;

    bool IsA2dpOffload() const;

    // Whether this device is capable of being an audio stream split target. This only
    // checks static capability, runtime availability must be checked separately.
    bool IsSplitSupported() const;

    bool IsSystemVisibility() const;

    bool IsSpeakerOrEarpiece() const;

    bool IsRemote() const;

    bool IsRemoteDevice() const;

    HdPlaybackMode GetHdPlaybackMode() const;

    DeviceType MapInternalToExternalDeviceType(int32_t apiVersion, bool isSupportedDevice = true) const;

    DeviceStreamInfo GetDeviceStreamInfo(void) const;

    void BuildCapabilitiesFromDeviceStreamInfo();

    void Dump(std::string &dumpString);

    std::string GetDeviceTypeString();

    std::string GetKey();

    std::string GetName();

    struct AudioDeviceDescriptorHash {
        size_t operator()(const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor) const
        {
            if (deviceDescriptor == nullptr) {
                return 0;
            }
            if (!deviceDescriptor->macAddress_.empty()) {
                return std::hash<std::string>{} (deviceDescriptor->macAddress_) ^
                std::hash<std::string>{} (deviceDescriptor->networkId_);
            }
            return std::hash<int32_t>{}(static_cast<int32_t>(deviceDescriptor->deviceType_)) ^
                std::hash<std::string>{}(deviceDescriptor->macAddress_) ^
                std::hash<std::string>{}(deviceDescriptor->networkId_);
        }
    };

    struct AudioDeviceDescriptorEqual {
        bool operator()(const std::shared_ptr<AudioDeviceDescriptor> &lhs,
            const std::shared_ptr<AudioDeviceDescriptor> &rhs) const
        {
            if (lhs == nullptr && rhs == nullptr) {
                return true;
            }
            if (lhs == nullptr || rhs == nullptr) {
                return false;
            }
            if (!lhs->macAddress_.empty() && !rhs->macAddress_.empty()) {
                return lhs->macAddress_ == rhs->macAddress_ &&
                lhs->networkId_ == rhs->networkId_;
            }
            return lhs->deviceType_ == rhs->deviceType_ &&
                lhs->macAddress_ == rhs->macAddress_ &&
                lhs->networkId_ == rhs->networkId_;
        }
    };

    void SetClientInfo(const ClientInfo &clientInfo) const;
private:
    static void FixApiCompatibility(int apiVersion, DeviceRole deviceRole,
        DeviceType &deviceType, int32_t &deviceId, std::list<DeviceStreamInfo> &streamInfo);

    bool MarshallingInner(Parcel &parcel) const;

    bool MarshallingToDeviceInfo(Parcel &parcel, bool hasBTPermission, bool hasSystemPermission,
        int32_t apiVersion, bool isSupportedDevice = true) const;
    
    bool MarshallingInnerdata(Parcel &parcel, int32_t devType, const std::list<AudioStreamInfo> &capabilities) const;

    // includeSplitDevice controls whether the runtime split marker is exported. It is only
    // meaningful for the stream change information read by privileged clients, and is left
    // out for callers that are not allowed to know the split layout.
    bool MarshallingExt(Parcel &parcel, bool includeSplitDevice) const;
public:
    DeviceType deviceType_ = DEVICE_TYPE_NONE;
    DeviceRole deviceRole_ = DEVICE_ROLE_NONE;
    int32_t deviceId_ = 0;
    int32_t channelMasks_ = 0;
    int32_t channelIndexMasks_ = 0;
    std::string deviceName_;
    std::string macAddress_;
    int32_t interruptGroupId_ = 0;
    int32_t volumeGroupId_ = 0;
    std::string networkId_;
    uint16_t dmDeviceType_{0};
    std::string displayName_;
    std::string model_ = "unknown";
    std::list<DeviceStreamInfo> audioStreamInfo_;
    std::list<AudioStreamInfo> capabilities_;
    DeviceCategory deviceCategory_ = CATEGORY_DEFAULT;
    AudioDevicePrivacyType privacyType_ = TYPE_NEGATIVE;
    ConnectState connectState_ = CONNECTED;
    DeviceUsage deviceUsage_ = ALL_USAGE;
    // AudioDeviceDescriptor
    bool exceptionFlag_ = false;
    // used for priority, is not real connect timestamp
    int64_t connectTimeStamp_ = 0;
    std::shared_ptr<AudioDeviceDescriptor> pairDeviceDescriptor_;
    bool isScoRealConnected_ = false;
    bool isEnable_ = true;
    bool isExclusiveMicScoUnavailable_ = false;
    int32_t mediaVolume_ = 0;
    int32_t callVolume_ = 0;
    // DeviceInfo
    bool isLowLatencyDevice_ = false;
    int32_t a2dpOffloadFlag_ = NO_A2DP_DEVICE;
    // Other
    int32_t descriptorType_ = AUDIO_DEVICE_DESCRIPTOR;
    bool spatializationSupported_ = false;
    bool hasPair_{false};
    RouterType routerType_ = ROUTER_TYPE_NONE;
    bool isVrSupported_ = true;
    mutable std::optional<ClientInfo> clientInfo_ = std::nullopt;
    VolumeBehavior volumeBehavior_;
    bool modemCallSupported_ = true;
    bool highQualityRecordingSupported_ = false;
    bool isUnidirectional_ = false;
    bool hasStreamRunning_ = false;
    std::string dmDeviceInfo_ = "";
    HdPlaybackMode hdPlaybackMode_ = HD_NOT_SUPPORTED;
    bool isSupportRemoteMultichannel_ = true;
    uint32_t deviceTokenId_ = 0;
    bool isSupportWearDetectionEnable_ = false;
    bool isSupportMultiZone_ = false;
    // Whether this device can be selected as an audio stream split target. The value is
    // derived from the device fields (see IsSplitSupported), so it is only a cache for
    // in-process readers: the IPC value is recomputed while marshalling and must not be
    // taken from this member.
    bool isSupportSplit_ = false;
    // Whether this descriptor was produced by the stream split route. The server sets it on
    // the per-fetch copy handed to routing, on the split manager snapshot and on the
    // renderer change info. It travels over IPC only for Bluetooth and system callers,
    // because the Bluetooth module uses it to tell which streams already run on the split
    // path. It is never written on a descriptor owned by the zone or the connected list.
    bool isSplitDevice_ = false;
    bool isSupportReload_ = true;
    VisibleMode visibleMode_ = GLOBAL_VISIBLE;
    bool isSupportCommunicationSharing_ = false;
    // only used in server-end, no need marshalling/unmarshalling
    DeviceVisibility deviceVisibility_ = PUBLIC_VISIBILITY;

    // Raw sink/HDI baseline latency. The value is in milliseconds and is usable
    // only when sinkLatencyValid_ is true. It does not include pipeline latency.
    uint32_t sinkLatencyMs_ = 0;
    bool sinkLatencyValid_ = false;

    uint32_t glassesWearCount_ = 0;
    static constexpr int64_t TEN_YEARS_MS = 10LL*365*24*3600*1000;
    static constexpr uint32_t WEAR_FIRST = 1;
    static constexpr uint32_t WEAR_AGAIN = 2;
    bool isSilent_ = false;
    bool isPriorityReduced_ = false;

private:
    void CopyBaseFields(const AudioDeviceDescriptor &deviceDescriptor);
    void CopyExtendedFields(const AudioDeviceDescriptor &deviceDescriptor);

private:
    bool IsOutput()
    {
        return deviceRole_ == OUTPUT_DEVICE;
    }
    static const std::map<DeviceType, std::string> deviceTypeStringMap;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // AUDIO_DEVICE_DESCRIPTOR_H
