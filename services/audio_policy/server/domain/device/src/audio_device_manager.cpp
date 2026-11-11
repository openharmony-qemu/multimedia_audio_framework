/*
 * Copyright (c) 2023 Huawei Device Co., Ltd.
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
#define LOG_TAG "AudioDeviceManager"
#endif

#include "audio_device_manager.h"

#include "ipc_skeleton.h"
#include "audio_utils.h"
#include "audio_errors.h"
#include "audio_device_parser.h"
#include "audio_policy_utils.h"
#include "audio_bluetooth_manager.h"
#include "audio_adapter_manager.h"
#include "audio_device_status.h"
#include "audio_pipe_manager.h"
#include "audio_scene_manager.h"
#include "audio_zone_service.h"
#include "audio_connected_device.h"

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B87
namespace OHOS {
namespace AudioStandard {
using namespace std;
constexpr int32_t MS_PER_S = 1000;
constexpr int32_t NS_PER_MS = 1000000;
const int32_t ADDRESS_STR_LEN = 17;
const int32_t START_POS = 6;
const int32_t END_POS = 13;

// LCOV_EXCL_START
static std::string GetEncryptAddr(const std::string &addr)
{
    if (addr.empty() || addr.length() != ADDRESS_STR_LEN) {
        string macHead("card=");
        if (addr.find(macHead, 0) == 0) {
            auto pos = macHead.length();
            auto end = addr.find(';', macHead.length());
            auto num = end == string::npos ? addr.substr(pos) : addr.substr(pos, end - pos);
            return string("c**") + num + "**";
        }
        return "";
    }
    std::string tmp = "**:**:**:**:**:**";
    std::string out = addr;
    for (int i = START_POS; i <= END_POS; i++) {
        out[i] = tmp[i];
    }
    return out;
}

AudioDeviceManager::AudioDeviceManager()
{
}

static int64_t GetCurrentTimeMS()
{
    timespec tm {};
    clock_gettime(CLOCK_MONOTONIC, &tm);
    return tm.tv_sec * MS_PER_S + (tm.tv_nsec / NS_PER_MS);
}

void AudioDeviceManager::ParseDeviceXml()
{
    AUDIO_INFO_LOG("In");
    unique_ptr<AudioDeviceParser> audioDeviceParser = make_unique<AudioDeviceParser>(this);
    if (audioDeviceParser->LoadConfiguration()) {
        AUDIO_INFO_LOG("Audio device manager load configuration successfully.");
    }
    AUDIO_INFO_LOG("Out");
}

void AudioDeviceManager::OnXmlParsingCompleted(
    const unordered_map<AudioDevicePrivacyType, list<DevicePrivacyInfo>> &xmlData)
{
    CHECK_AND_RETURN_LOG(!xmlData.empty(), "Failed to parse xml file.");

    devicePrivacyMaps_ = xmlData;

    auto privacyDevices = devicePrivacyMaps_.find(AudioDevicePrivacyType::TYPE_PRIVACY);
    if (privacyDevices != devicePrivacyMaps_.end()) {
        privacyDeviceList_ = privacyDevices->second;
    }

    auto publicDevices = devicePrivacyMaps_.find(AudioDevicePrivacyType::TYPE_PUBLIC);
    if (publicDevices != devicePrivacyMaps_.end()) {
        publicDeviceList_ = publicDevices->second;
    }

    auto negativeDevices = devicePrivacyMaps_.find(AudioDevicePrivacyType::TYPE_NEGATIVE);
    if (negativeDevices != devicePrivacyMaps_.end()) {
        negativeDeviceList_ = negativeDevices->second;
    }
}

bool AudioDeviceManager::CheckNearlinkInHQRecordingSupport(
    const shared_ptr<AudioDeviceDescriptor> &devDesc, DeviceRole devRole, DeviceUsage devUsage)
{
    if (devDesc->deviceType_ == DEVICE_TYPE_NEARLINK_IN &&
        devRole == INPUT_DEVICE &&
        devUsage == MEDIA) {
        if (!devDesc->highQualityRecordingSupported_) {
            AUDIO_INFO_LOG("Nearlink In device not support HQ recording.");
            return false;
        }
    }
    return true;
}

bool AudioDeviceManager::DeviceAttrMatch(const shared_ptr<AudioDeviceDescriptor> &devDesc,
    AudioDevicePrivacyType privacyType, DeviceRole devRole, DeviceUsage devUsage)
{
    list<DevicePrivacyInfo> deviceList;
    if (privacyType == TYPE_PRIVACY) {
        deviceList = privacyDeviceList_;
    } else if (privacyType == TYPE_PUBLIC) {
        deviceList = publicDeviceList_;
    } else if (privacyType == TYPE_NEGATIVE) {
        deviceList = negativeDeviceList_;
    } else {
        return false;
    }

    if (devDesc->connectState_ == VIRTUAL_CONNECTED) {
        return false;
    }

    if (devDesc->deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO &&
        devUsage == MEDIA &&
        devRole == OUTPUT_DEVICE) {
        AUDIO_INFO_LOG("bluetooth sco not support in media output scene");
        return false;
    }

    CHECK_AND_RETURN_RET_LOG(CheckNearlinkInHQRecordingSupport(devDesc, devRole, devUsage),
        false, "Nearlink In device not support HQ recording.");

    for (auto &devInfo : deviceList) {
        if ((devInfo.deviceType == devDesc->deviceType_) &&
            (devRole == devDesc->deviceRole_) &&
            ((devInfo.deviceUsage & devUsage) != 0) &&
            ((devInfo.deviceCategory == devDesc->deviceCategory_) ||
            ((devInfo.deviceCategory & devDesc->deviceCategory_) != 0))) {
            return true;
        }
    }

    return false;
}

bool AudioDeviceManager::IsDescMatchedInVector(const shared_ptr<AudioDeviceDescriptor> &devDesc,
    list<DevicePrivacyInfo> &deviceList)
{
    for (auto &devInfo : deviceList) {
        if ((devInfo.deviceType == devDesc->deviceType_) &&
            (devInfo.deviceUsage & devDesc->deviceUsage_) &&
            ((devInfo.deviceCategory == devDesc->deviceCategory_) ||
            (devInfo.deviceCategory & devDesc->deviceCategory_) != 0)) {
            return true;
        }
    }

    return false;
}

AudioDevicePrivacyType AudioDeviceManager::GetDevicePrivacyType(const shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    CHECK_AND_RETURN_RET_LOG(devDesc != nullptr, AudioDevicePrivacyType::TYPE_NEGATIVE, "devDesc is nullptr");

    if (IsDescMatchedInVector(devDesc, privacyDeviceList_)) {
        return AudioDevicePrivacyType::TYPE_PRIVACY;
    }

    if (IsDescMatchedInVector(devDesc, publicDeviceList_)) {
        return AudioDevicePrivacyType::TYPE_PUBLIC;
    }

    return AudioDevicePrivacyType::TYPE_NEGATIVE;
}

void AudioDeviceManager::FillArrayWhenDeviceAttrMatch(const shared_ptr<AudioDeviceDescriptor> &devDesc,
    AudioDevicePrivacyType privacyType, DeviceRole devRole, DeviceUsage devUsage, string logName,
    vector<shared_ptr<AudioDeviceDescriptor>> &descArray)
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    bool result = DeviceAttrMatch(devDesc, privacyType, devRole, devUsage);
    if (result) {
        descArray.push_back(make_shared<AudioDeviceDescriptor>(*devDesc));
        AUDIO_WARNING_LOG("Add to %{public}s list, and then %{public}s",
            logName.c_str(), AudioPolicyUtils::GetInstance().GetDevicesStr(descArray).c_str());
    }
}

void AudioDeviceManager::AddRemoteRenderDev(const shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    if ((devDesc->networkId_ != LOCAL_NETWORK_ID || devDesc->deviceType_ == DEVICE_TYPE_REMOTE_CAST) &&
        devDesc->deviceRole_ == DeviceRole::OUTPUT_DEVICE) {
        remoteRenderDevices_.push_back(devDesc);
    }
}

void AudioDeviceManager::AddRemoteCaptureDev(const shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    if (devDesc->networkId_ != LOCAL_NETWORK_ID && devDesc->deviceRole_ == DeviceRole::INPUT_DEVICE) {
        remoteCaptureDevices_.push_back(devDesc);
    }
}

void AudioDeviceManager::MakePairedDeviceDescriptor(const shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    auto isPresent = [&devDesc] (const shared_ptr<AudioDeviceDescriptor> &desc) {
        return devDesc->IsPairedDeviceDesc(*desc);
    };

    if (devDesc->deviceRole_ == INPUT_DEVICE || devDesc->deviceRole_ == OUTPUT_DEVICE) {
        auto it = find_if(connectedDevices_.begin(), connectedDevices_.end(), isPresent);
        if (it != connectedDevices_.end()) {
            devDesc->pairDeviceDescriptor_ = *it;
            (*it)->pairDeviceDescriptor_ = devDesc;
        }
        if (devDesc->deviceRole_ == INPUT_DEVICE) {
            MakePairedDefaultDeviceDescriptor(devDesc, OUTPUT_DEVICE);
        } else {
            MakePairedDefaultDeviceDescriptor(devDesc, INPUT_DEVICE);
        }
    }
}

void AudioDeviceManager::MakePairedDefaultDeviceDescriptor(const shared_ptr<AudioDeviceDescriptor> &devDesc,
    DeviceRole devRole)
{
    // EARPIECE -> MIC ; SPEAKER -> MIC ; MIC -> SPEAKER
    auto isPresent = [&devDesc, &devRole] (const shared_ptr<AudioDeviceDescriptor> &desc) {
        if ((devDesc->deviceType_ == DEVICE_TYPE_EARPIECE || devDesc->deviceType_ == DEVICE_TYPE_SPEAKER) &&
            devRole == INPUT_DEVICE && desc->deviceType_ == DEVICE_TYPE_MIC &&
            desc->networkId_ == devDesc->networkId_) {
            return true;
        } else if (devDesc->deviceType_ == DEVICE_TYPE_MIC && devRole == OUTPUT_DEVICE &&
            desc->deviceType_ == DEVICE_TYPE_SPEAKER && desc->networkId_ == devDesc->networkId_) {
            return true;
        }
        return false;
    };

    auto it = find_if(connectedDevices_.begin(), connectedDevices_.end(), isPresent);
    if (it != connectedDevices_.end()) {
        MakePairedDefaultDeviceImpl(devDesc, *it);
    }

    if (!AudioPipeManager::GetPipeManager()->HasPrimarySink()) {
        MakePairedDPDeviceDescriptor(devDesc, devRole);
    }
}

void AudioDeviceManager::MakePairedDefaultDeviceImpl(const shared_ptr<AudioDeviceDescriptor> &devDesc,
    const shared_ptr<AudioDeviceDescriptor> &connectedDesc)
{
    devDesc->pairDeviceDescriptor_ = connectedDesc;
    if (devDesc->deviceType_ == DEVICE_TYPE_EARPIECE && earpiece_ != NULL &&
        earpiece_->networkId_ == connectedDesc->networkId_) {
        earpiece_->pairDeviceDescriptor_ = connectedDesc;
    } else if (devDesc->deviceType_ == DEVICE_TYPE_SPEAKER && speaker_ != NULL && defalutMic_ != NULL) {
        if (speaker_->networkId_ == connectedDesc->networkId_) {
            speaker_->pairDeviceDescriptor_ = connectedDesc;
        }
        if (defalutMic_->networkId_ == devDesc->networkId_) {
            defalutMic_->pairDeviceDescriptor_ = devDesc;
        }
        connectedDesc->pairDeviceDescriptor_ = devDesc;
    } else if (devDesc->deviceType_ == DEVICE_TYPE_MIC && defalutMic_ != NULL && speaker_ != NULL) {
        if (defalutMic_->networkId_ == connectedDesc->networkId_) {
            defalutMic_->pairDeviceDescriptor_ = connectedDesc;
        }
        if (speaker_->networkId_ == devDesc->networkId_) {
            speaker_->pairDeviceDescriptor_ = devDesc;
        }
        connectedDesc->pairDeviceDescriptor_ = devDesc;
    }
}

void AudioDeviceManager::MakePairedDPDeviceDescriptor(const shared_ptr<AudioDeviceDescriptor> &devDesc,
    DeviceRole devRole)
{
    // DP -> MIC ; MIC -> DP
    auto isPresent = [&devDesc, &devRole] (const shared_ptr<AudioDeviceDescriptor> &desc) {
        if (devDesc->deviceType_ == DEVICE_TYPE_DP && devRole == INPUT_DEVICE &&
            desc->deviceType_ == DEVICE_TYPE_MIC && desc->networkId_ == devDesc->networkId_) {
            return true;
        } else if (devDesc->deviceType_ == DEVICE_TYPE_MIC && devRole == OUTPUT_DEVICE &&
            desc->deviceType_ == DEVICE_TYPE_DP && desc->networkId_ == devDesc->networkId_) {
            return true;
        }
        return false;
    };

    auto it = find_if(connectedDevices_.begin(), connectedDevices_.end(), isPresent);
    if (it != connectedDevices_.end()) {
        MakePairedDPDeviceImpl(devDesc, *it);
    }
}

void AudioDeviceManager::MakePairedDPDeviceImpl(const shared_ptr<AudioDeviceDescriptor> &devDesc,
    const shared_ptr<AudioDeviceDescriptor> &connectedDesc)
{
    devDesc->pairDeviceDescriptor_ = connectedDesc;
    if (devDesc->deviceType_ == DEVICE_TYPE_DP && defalutMic_ != NULL) {
        if (defalutMic_->networkId_ == devDesc->networkId_) {
            defalutMic_->pairDeviceDescriptor_ = devDesc;
        }
        connectedDesc->pairDeviceDescriptor_ = devDesc;
    } else if (devDesc->deviceType_ == DEVICE_TYPE_MIC && defalutMic_ != NULL) {
        if (defalutMic_->networkId_ == connectedDesc->networkId_) {
            defalutMic_->pairDeviceDescriptor_ = connectedDesc;
        }
        connectedDesc->pairDeviceDescriptor_ = devDesc;
    }
}

bool AudioDeviceManager::IsArmUsbDevice(const AudioDeviceDescriptor &desc)
{
    auto isPresent = [&desc] (const auto &connDesc) {
        return connDesc->deviceId_ == desc.deviceId_;
    };
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    auto itr = std::find_if(connectedDevices_.begin(), connectedDevices_.end(), isPresent);
    if (itr == connectedDevices_.end()) {
        return false;
    }

    return (*itr)->deviceType_ == DEVICE_TYPE_USB_ARM_HEADSET;
}

void AudioDeviceManager::AddConnectedDevices(const shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    connectedDevices_.insert(connectedDevices_.begin(), devDesc);
    AUDIO_INFO_LOG("Connected list %{public}s",
        AudioPolicyUtils::GetInstance().GetDevicesStr(connectedDevices_).c_str());
}

void AudioDeviceManager::RemoveConnectedDevices(const shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    Trace trace("AudioDeviceManager::RemoveConnectedDevices");
    auto isPresent = [&devDesc](const shared_ptr<AudioDeviceDescriptor> &descriptor) {
        if (descriptor->deviceType_ == devDesc->deviceType_ &&
            descriptor->networkId_ == devDesc->networkId_) {
            if (IsUsb(descriptor->deviceType_)) {
                return descriptor->macAddress_ == devDesc->macAddress_ &&
                    descriptor->deviceRole_ == devDesc->deviceRole_;
            }
            // if the disconnecting device, need to compare mac address in addition.
            return descriptor->macAddress_ == devDesc->macAddress_;
        }
        return false;
    };

    for (auto it = connectedDevices_.begin(); it != connectedDevices_.end();) {
        Trace traceSec("AudioDeviceManager::RemoveConnectedDevices:erase");
        it = find_if(it, connectedDevices_.end(), isPresent);
        if (it != connectedDevices_.end()) {
            if (devDesc->connectState_ != VIRTUAL_CONNECTED && IsVirtualDevicesExist(devDesc)) {
                (*it)->connectState_ = VIRTUAL_CONNECTED;
                ++it;
                continue;
            }
            if ((*it)->pairDeviceDescriptor_ != nullptr) {
                (*it)->pairDeviceDescriptor_->pairDeviceDescriptor_ = nullptr;
            }
            it = connectedDevices_.erase(it);
        }
    }
    AUDIO_INFO_LOG("Connected list %{public}s",
        AudioPolicyUtils::GetInstance().GetDevicesStr(connectedDevices_).c_str());
}

bool AudioDeviceManager::IsConnectedDevices(const std::shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    CHECK_AND_RETURN_RET_LOG(devDesc != nullptr, false, "Invalid device descriptor");
    auto isPresent = [&devDesc](const shared_ptr<AudioDeviceDescriptor> &desc) {
        return desc->connectState_ != VIRTUAL_CONNECTED &&
            desc->deviceType_ == devDesc->deviceType_ &&
            desc->networkId_ == devDesc->networkId_ &&
            desc->macAddress_ == devDesc->macAddress_;
    };
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    bool isConnectedDevice = false;
    auto itr = find_if(connectedDevices_.begin(), connectedDevices_.end(), isPresent);
    if (itr != connectedDevices_.end()) {
        isConnectedDevice = true;
    }
    AUDIO_INFO_LOG("isConnectedDevice %{public}d, connected list %{public}s", isConnectedDevice,
        AudioPolicyUtils::GetInstance().GetDevicesStr(connectedDevices_).c_str());
    return isConnectedDevice;
}

bool AudioDeviceManager::IsScoConnected(const std::string &macAddress)
{
    auto pred = [&macAddress](const shared_ptr<AudioDeviceDescriptor> &item) {
        return item &&
            item->deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO &&
            item->deviceRole_ == OUTPUT_DEVICE &&
            item->isEnable_ &&
            item->connectState_ == CONNECTED &&
            item->macAddress_ == macAddress;
    };
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    return find_if(connectedDevices_.begin(), connectedDevices_.end(), pred) != connectedDevices_.end();
}

bool AudioDeviceManager::HasConnectedA2dp()
{
    auto isPresent = [](const shared_ptr<AudioDeviceDescriptor> &desc) {
        return desc != nullptr &&
            desc->deviceType_ == DEVICE_TYPE_BLUETOOTH_A2DP &&
            desc->connectState_ != VIRTUAL_CONNECTED;
    };
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    auto it = find_if(connectedDevices_.begin(), connectedDevices_.end(), isPresent);
    return it != connectedDevices_.end();
}

void AudioDeviceManager::UpdateVirtualDevices(const std::shared_ptr<AudioDeviceDescriptor> &devDesc, bool isConnected)
{
    CHECK_AND_RETURN_LOG(devDesc != nullptr, "Invalid device descriptor");
    auto isPresent = [&devDesc](const shared_ptr<AudioDeviceDescriptor> &desc) {
        return desc->deviceType_ == devDesc->deviceType_ &&
            desc->networkId_ == devDesc->networkId_ &&
            desc->macAddress_ == devDesc->macAddress_;
    };
    if (isConnected) {
        std::lock_guard<std::mutex> lock(virtualDevicesMutex_);
        auto it = find_if(virtualDevices_.begin(), virtualDevices_.end(), isPresent);
        if (it == virtualDevices_.end()) {
            virtualDevices_.push_back(devDesc);
        }
    } else {
        std::lock_guard<std::mutex> lock(virtualDevicesMutex_);
        virtualDevices_.erase(std::remove_if(virtualDevices_.begin(), virtualDevices_.end(), isPresent),
            virtualDevices_.end());
    }
    AUDIO_INFO_LOG("VirtualDevices list %{public}s",
        AudioPolicyUtils::GetInstance().GetDevicesStr(virtualDevices_).c_str());
}

bool AudioDeviceManager::IsVirtualDevicesExist(const std::shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    CHECK_AND_RETURN_RET_LOG(devDesc != nullptr, false, "Invalid device descriptor");
    auto isPresent = [&devDesc](const shared_ptr<AudioDeviceDescriptor> &desc) {
        return desc->deviceType_ == devDesc->deviceType_ &&
            desc->networkId_ == devDesc->networkId_ &&
            desc->macAddress_ == devDesc->macAddress_;
    };

    std::lock_guard<std::mutex> lock(virtualDevicesMutex_);
    auto it = find_if(virtualDevices_.begin(), virtualDevices_.end(), isPresent);
    bool isExist = it != virtualDevices_.end();
    AUDIO_INFO_LOG("isVirtualDevicesExist %{public}d, virtualDevices list %{public}s", isExist,
        AudioPolicyUtils::GetInstance().GetDevicesStr(virtualDevices_).c_str());
    return isExist;
}

void AudioDeviceManager::AddDefaultDevices(const std::shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    DeviceType devType = devDesc->deviceType_;
    bool defaultMicCondition = devType == DEVICE_TYPE_MIC;
#ifdef MULTI_BUS_ENABLE
    defaultMicCondition = defaultMicCondition && devDesc->macAddress_.empty();
#endif
    if (devType == DEVICE_TYPE_EARPIECE) {
        earpiece_ = devDesc;
    } else if (devType == DEVICE_TYPE_SPEAKER) {
        speaker_ = devDesc;
    } else if (defaultMicCondition) {
        defalutMic_ = devDesc;
    }
}

void AudioDeviceManager::UpdateDeviceInfo(shared_ptr<AudioDeviceDescriptor> &deviceDesc)
{
    if (deviceDesc->connectTimeStamp_ == 0) {
        deviceDesc->connectTimeStamp_ = GetCurrentTimeMS();
    }
    MakePairedDeviceDescriptor(deviceDesc);
}

void AudioDeviceManager::AddCommunicationDevices(const shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_PRIVACY, OUTPUT_DEVICE, VOICE, "communication render privacy device",
        commRenderPrivacyDevices_);
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_PUBLIC, OUTPUT_DEVICE, VOICE, "communication render public device",
        commRenderPublicDevices_);
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_NEGATIVE, OUTPUT_DEVICE, VOICE, "communication render negative device",
        commRenderNegativeDevices_);
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_PRIVACY, INPUT_DEVICE, VOICE, "communication capture privacy device",
        commCapturePrivacyDevices_);
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_PUBLIC, INPUT_DEVICE, VOICE, "communication capture public device",
        commCapturePublicDevices_);
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_NEGATIVE, INPUT_DEVICE, VOICE, "communication capture negative device",
        commCaptureNegativeDevices_);
}

void AudioDeviceManager::AddMediaDevices(const shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_PRIVACY, OUTPUT_DEVICE, MEDIA, "media render privacy device",
        mediaRenderPrivacyDevices_);
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_PUBLIC, OUTPUT_DEVICE, MEDIA, "media render public device",
        mediaRenderPublicDevices_);
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_NEGATIVE, OUTPUT_DEVICE, MEDIA, "media render negative device",
        mediaRenderNegativeDevices_);
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_PRIVACY, INPUT_DEVICE, MEDIA, "media capture privacy device",
        mediaCapturePrivacyDevices_);
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_PUBLIC, INPUT_DEVICE, MEDIA, "media capture public device",
        mediaCapturePublicDevices_);
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_NEGATIVE, INPUT_DEVICE, MEDIA, "media capture negative device",
        mediaCaptureNegativeDevices_);
}

void AudioDeviceManager::AddCaptureDevices(const shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_PRIVACY, INPUT_DEVICE, ALL_USAGE, "capture privacy device",
        capturePrivacyDevices_);
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_PUBLIC, INPUT_DEVICE, ALL_USAGE, "capture public device",
        capturePublicDevices_);
    FillArrayWhenDeviceAttrMatch(devDesc, TYPE_NEGATIVE, INPUT_DEVICE, ALL_USAGE, "capture negative device",
        captureNegativeDevices_);
    if (devDesc->isVrSupported_ == true) {
        AUDIO_INFO_LOG("Device supports recognition in");
        FillArrayWhenDeviceAttrMatch(devDesc, TYPE_PRIVACY, INPUT_DEVICE, RECOGNITION,
            "capture recognition privacy device", reconCapturePrivacyDevices_);
    }
}

void AudioDeviceManager::HandleScoWithDefaultCategory(const shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    if (devDesc->connectState_ != VIRTUAL_CONNECTED &&
        devDesc->deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO &&
        devDesc->deviceCategory_ == CATEGORY_DEFAULT &&
        devDesc->isEnable_) {
        if (devDesc->deviceRole_ == INPUT_DEVICE) {
            commCapturePrivacyDevices_.push_back(devDesc);
        } else if (devDesc->deviceRole_ == OUTPUT_DEVICE) {
            commRenderPrivacyDevices_.push_back(devDesc);
        }
    }
}

bool AudioDeviceManager::UpdateExistDeviceDescriptor(const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor)
{
    auto isPresent = [&deviceDescriptor](const shared_ptr<AudioDeviceDescriptor> &descriptor) {
        if (descriptor->deviceType_ == deviceDescriptor->deviceType_ &&
            descriptor->networkId_ == deviceDescriptor->networkId_ &&
            descriptor->deviceRole_ == deviceDescriptor->deviceRole_) {
            switch (descriptor->deviceType_) {
#ifdef MULTI_BUS_ENABLE
                case DEVICE_TYPE_MIC:
#endif
                case DEVICE_TYPE_USB_HEADSET:
                case DEVICE_TYPE_USB_ARM_HEADSET:
                case DEVICE_TYPE_BLUETOOTH_A2DP:
                case DEVICE_TYPE_BLUETOOTH_SCO:
                case DEVICE_TYPE_NEARLINK:
                case DEVICE_TYPE_NEARLINK_IN:
                case DEVICE_TYPE_REMOTE_DAUDIO:
                case DEVICE_TYPE_BT_SPP:
                case DEVICE_TYPE_NEARLINK_PORT:
                    return descriptor->macAddress_ == deviceDescriptor->macAddress_;
                default:
                    return true;
            }
        }
        return false;
    };

    auto iter = std::find_if(connectedDevices_.begin(), connectedDevices_.end(), isPresent);
    if (iter != connectedDevices_.end()) {
        deviceDescriptor->deviceId_ = (*iter)->deviceId_;
        **iter = deviceDescriptor;
        UpdateDeviceInfo(*iter);
        return true;
    }
    return false;
}

void AudioDeviceManager::RemoveVirtualConnectedDevice(const shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    auto isPresent = [&devDesc](const shared_ptr<AudioDeviceDescriptor> &descriptor) {
        return descriptor->deviceType_ == devDesc->deviceType_
            && descriptor->deviceRole_ == devDesc->deviceRole_
            && descriptor->networkId_ == devDesc->networkId_
            && descriptor->macAddress_ == devDesc->macAddress_
            && descriptor->connectState_ == VIRTUAL_CONNECTED;
    };
    connectedDevices_.erase(std::remove_if(connectedDevices_.begin(), connectedDevices_.end(), isPresent),
        connectedDevices_.end());
}

void AudioDeviceManager::AddNewDevice(const std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor)
{
    deviceDescriptor->isSupportSplit_ = deviceDescriptor->IsSplitSupported();
    deviceDescriptor->connectState_ = AudioCoreConfigManager::GetInstance().IsDeviceSimulated(deviceDescriptor)
        ? SIMULATED_CONNECTED : deviceDescriptor->connectState_;
    shared_ptr<AudioDeviceDescriptor> devDesc = make_shared<AudioDeviceDescriptor>(deviceDescriptor);
    CHECK_AND_RETURN_LOG(devDesc != nullptr, "Memory allocation failed");

    int32_t audioId = deviceDescriptor->deviceId_;
    AUDIO_INFO_LOG("add type:id %{public}d:%{public}d", deviceDescriptor->getType(), audioId);

    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    RemoveVirtualConnectedDevice(devDesc);
    if (UpdateExistDeviceDescriptor(deviceDescriptor)) {
        AUDIO_WARNING_LOG("The device has been added and will not be added again.");
        return;
    }
    AddConnectedDevices(devDesc);

    if (devDesc->networkId_ != LOCAL_NETWORK_ID || devDesc->deviceType_ == DEVICE_TYPE_REMOTE_CAST) {
        AddRemoteRenderDev(devDesc);
        AddRemoteCaptureDev(devDesc);
    } else {
        HandleScoWithDefaultCategory(devDesc);
        AddDefaultDevices(deviceDescriptor);
        AddCommunicationDevices(devDesc);
        AddMediaDevices(devDesc);
        AddCaptureDevices(devDesc);
    }
    UpdateDeviceInfo(devDesc);
}

std::string AudioDeviceManager::GetConnDevicesStr()
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    return AudioPolicyUtils::GetInstance().GetDevicesStr(connectedDevices_);
}

void AudioDeviceManager::RemoveMatchDeviceInArray(const AudioDeviceDescriptor &devDesc, string logName,
    vector<shared_ptr<AudioDeviceDescriptor>> &descArray)
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    auto isPresent = [&devDesc] (const shared_ptr<AudioDeviceDescriptor> &desc) {
        CHECK_AND_RETURN_RET_LOG(desc != nullptr, false, "Invalid device descriptor");
        return devDesc.deviceType_ == desc->deviceType_ && devDesc.macAddress_ == desc->macAddress_ &&
            devDesc.networkId_ == desc->networkId_ &&
            (!IsUsb(desc->deviceType_) || devDesc.deviceRole_ == desc->deviceRole_);
    };

    auto removeBeginIt = std::remove_if(descArray.begin(), descArray.end(), isPresent);
    size_t deleteNum = static_cast<uint32_t>(descArray.end() - removeBeginIt);
    descArray.erase(removeBeginIt, descArray.end());

    AUDIO_WARNING_LOG("Remove %{public}zu desc from %{public}s list, and then %{public}s", deleteNum,
        logName.c_str(), AudioPolicyUtils::GetInstance().GetDevicesStr(descArray).c_str());
}

void AudioDeviceManager::RemoveNewDevice(const std::shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    Trace trace("AudioDeviceManager::RemoveNewDevice");
    int32_t audioId = devDesc->deviceId_;
    AUDIO_INFO_LOG("remove type:id %{public}d:%{public}d ", devDesc->getType(), audioId);

    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    RemoveConnectedDevices(devDesc);
    UpdateVirtualDevices(devDesc, false);
    RemoveRemoteDevices(devDesc);
    RemoveCommunicationDevices(devDesc);
    RemoveMediaDevices(devDesc);
    RemoveCaptureDevices(devDesc);
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetRemoteRenderDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : remoteRenderDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetRemoteCaptureDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : remoteCaptureDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetCommRenderPrivacyDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : commRenderPrivacyDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetCommRenderPublicDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : commRenderPublicDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetCommRenderBTCarDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> carDescs;
    for (const auto &desc : commRenderPublicDevices_) {
        if (desc == nullptr || desc->deviceCategory_ != BT_CAR) {
            continue;
        }
        carDescs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return carDescs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetCommCapturePrivacyDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : commCapturePrivacyDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetCommCapturePublicDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : commCapturePublicDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetMediaRenderPrivacyDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : mediaRenderPrivacyDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetMediaRenderPublicDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : mediaRenderPublicDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetMediaCapturePrivacyDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : mediaCapturePrivacyDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetMediaCapturePublicDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : mediaCapturePublicDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetCapturePrivacyDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : capturePrivacyDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetCapturePublicDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : capturePublicDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetRecongnitionCapturePrivacyDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : reconCapturePrivacyDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetCommRenderNegativeDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : commRenderNegativeDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetCommCaptureNegativeDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : commCaptureNegativeDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetMediaRenderNegativeDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : mediaRenderNegativeDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetMediaCaptureNegativeDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : mediaCaptureNegativeDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetCaptureNegativeDevices()
{
    std::lock_guard<std::mutex> lock(descArrayMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> descs;
    for (const auto &desc : captureNegativeDevices_) {
        if (desc == nullptr) {
            continue;
        }
        descs.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return descs;
}
// LCOV_EXCL_STOP
shared_ptr<AudioDeviceDescriptor> AudioDeviceManager::GetCommRenderDefaultDevice(StreamUsage streamUsage)
{
    if (streamUsage < STREAM_USAGE_UNKNOWN || streamUsage > STREAM_USAGE_VOICE_TRANSFER_RINGTONE) {
        AUDIO_DEBUG_LOG("Invalid stream usage");
    }

    shared_ptr<AudioDeviceDescriptor> devDesc;
    if (hasEarpiece_ && streamUsage != STREAM_USAGE_VIDEO_COMMUNICATION && streamUsage != STREAM_USAGE_INTERPHONE) {
        devDesc = make_shared<AudioDeviceDescriptor>(earpiece_);
    } else {
        devDesc = make_shared<AudioDeviceDescriptor>(speaker_);
    }
    return devDesc;
}

shared_ptr<AudioDeviceDescriptor> AudioDeviceManager::GetRenderDefaultDevice()
{
    shared_ptr<AudioDeviceDescriptor> devDesc = make_shared<AudioDeviceDescriptor>(speaker_);
    return devDesc;
}

shared_ptr<AudioDeviceDescriptor> AudioDeviceManager::GetCaptureDefaultDevice()
{
    shared_ptr<AudioDeviceDescriptor> devDesc = make_shared<AudioDeviceDescriptor>(defalutMic_);
    return devDesc;
}

shared_ptr<AudioDeviceDescriptor> AudioDeviceManager::FindConnectedDeviceById(const int32_t deviceId)
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    auto it = std::find_if(connectedDevices_.cbegin(), connectedDevices_.cend(), [deviceId](auto &item) {
        return item->deviceId_ == deviceId;
    });
    return it == connectedDevices_.cend() ? nullptr : *it;
}

bool AudioDeviceManager::SetSupportReload(const std::string &networkId, DeviceType deviceType,
    DeviceRole deviceRole, bool isSupportReload)
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    auto it = std::find_if(connectedDevices_.cbegin(), connectedDevices_.cend(),
        [&networkId, &deviceType, &deviceRole] (auto &desc) {
            return desc != nullptr && desc->networkId_ == networkId && desc->deviceType_ == deviceType &&
                desc->deviceRole_ == deviceRole;
        });
    CHECK_AND_RETURN_RET(it != connectedDevices_.cend(), false);
    (*it)->isSupportReload_ = isSupportReload;
    AUDIO_INFO_LOG("set audio device, isSupportReload: %{public}d, networkId [%{public}s]", isSupportReload,
        GetEncryptStr(networkId).c_str());
    return true;
}

shared_ptr<AudioDeviceDescriptor> AudioDeviceManager::GetActiveScoDevice(std::string scoMac, DeviceRole role)
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    for (auto &dev : connectedDevices_) {
        CHECK_AND_RETURN_RET_LOG(dev != nullptr, make_shared<AudioDeviceDescriptor>(),
            "Device is nullptr");
        if (dev->deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO && dev->macAddress_ == scoMac
            && dev->deviceRole_ == role) {
            return make_shared<AudioDeviceDescriptor>(*dev);
        }
    }
    return make_shared<AudioDeviceDescriptor>();
}


// LCOV_EXCL_START
void AudioDeviceManager::AddAvailableDevicesByUsage(const AudioDeviceUsage usage,
    const DevicePrivacyInfo &deviceInfo, const std::shared_ptr<AudioDeviceDescriptor> &dev,
    std::vector<shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptors)
{
    CHECK_AND_RETURN_LOG(dev != nullptr, "nullptr dev");
    switch (usage) {
        case MEDIA_OUTPUT_DEVICES:
            if ((static_cast<uint32_t>(dev->deviceRole_) & OUTPUT_DEVICE) &&
                (static_cast<uint32_t>(deviceInfo.deviceUsage) & MEDIA) &&
                (dev->deviceType_ != DEVICE_TYPE_BLUETOOTH_SCO)) {
                audioDeviceDescriptors.push_back(make_shared<AudioDeviceDescriptor>(dev));
            }
            break;
        case MEDIA_INPUT_DEVICES:
            if ((static_cast<uint32_t>(dev->deviceRole_) & INPUT_DEVICE) &&
                (static_cast<uint32_t>(deviceInfo.deviceUsage) & MEDIA)) {
                audioDeviceDescriptors.push_back(make_shared<AudioDeviceDescriptor>(dev));
            }
            break;
        case ALL_MEDIA_DEVICES:
            if (static_cast<uint32_t>(deviceInfo.deviceUsage) & MEDIA) {
                audioDeviceDescriptors.push_back(make_shared<AudioDeviceDescriptor>(dev));
            }
            break;
        case CALL_OUTPUT_DEVICES:
            if ((static_cast<uint32_t>(dev->deviceRole_) & OUTPUT_DEVICE) &&
                (static_cast<uint32_t>(deviceInfo.deviceUsage) & VOICE)) {
                audioDeviceDescriptors.push_back(make_shared<AudioDeviceDescriptor>(dev));
            }
            break;
        case CALL_INPUT_DEVICES:
            if ((static_cast<uint32_t>(dev->deviceRole_) & INPUT_DEVICE) &&
                (static_cast<uint32_t>(deviceInfo.deviceUsage) & VOICE)) {
                audioDeviceDescriptors.push_back(make_shared<AudioDeviceDescriptor>(dev));
            }
            break;
        case ALL_CALL_DEVICES:
            if (static_cast<uint32_t>(deviceInfo.deviceUsage) & VOICE) {
                audioDeviceDescriptors.push_back(make_shared<AudioDeviceDescriptor>(dev));
            }
            break;
        default:
            break;
    }
}

std::shared_ptr<AudioDeviceDescriptor> AudioDeviceManager::GetExistedDevice(
    const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    CHECK_AND_RETURN_RET_LOG(device->deviceType_ != DEVICE_TYPE_NONE, device, "device is nullptr");
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    for (const auto &dev : connectedDevices_) {
        if (dev->IsSameDeviceInfo(*device)) {
            return make_shared<AudioDeviceDescriptor>(*dev);
        }
    }
    return make_shared<AudioDeviceDescriptor>();
}

bool AudioDeviceManager::IsExistedDevice(const std::shared_ptr<AudioDeviceDescriptor> &device,
    const vector<shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptors)
{
    bool isExistedDev = false;
    for (const auto &dev : audioDeviceDescriptors) {
        if (device->deviceType_ == dev->deviceType_ &&
            device->networkId_ == dev->networkId_ &&
            device->deviceRole_ == dev->deviceRole_ &&
            device->macAddress_ == dev->macAddress_) {
            isExistedDev = true;
        }
    }
    return isExistedDev;
}

void AudioDeviceManager::GetAvailableDevicesWithUsage(const AudioDeviceUsage usage,
    const list<DevicePrivacyInfo> &deviceInfos, const std::shared_ptr<AudioDeviceDescriptor> &dev,
    vector<shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptors)
{
    for (auto &deviceInfo : deviceInfos) {
        CHECK_AND_BREAK_LOG(dev != nullptr, "dev is nullptr");
        if (dev->deviceType_ != deviceInfo.deviceType ||
            IsExistedDevice(dev, audioDeviceDescriptors)) {
            continue;
        }
        AddAvailableDevicesByUsage(usage, deviceInfo, dev, audioDeviceDescriptors);
    }
}

void AudioDeviceManager::AddAvailableDevicesByUsageAndPrivacy(AudioDeviceUsage usage,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &resultDevices)
{
    for (const auto &dev : devices) {
        CHECK_AND_CONTINUE_LOG(dev != nullptr, "dev is null from devices");
        CHECK_AND_CONTINUE(!(dev->deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO && dev->isExclusiveMicScoUnavailable_));
        for (const auto &devicePrivacy : devicePrivacyMaps_) {
            const list<DevicePrivacyInfo> &deviceInfos = devicePrivacy.second;
            std::shared_ptr<AudioDeviceDescriptor> desc = std::make_shared<AudioDeviceDescriptor>(*dev);
            GetAvailableDevicesWithUsage(usage, deviceInfos, desc, resultDevices);
        }
        if (dev->deviceType_ == DEVICE_TYPE_BT_SPP && dev->isUnidirectional_ && ((usage & MEDIA_INPUT_DEVICES) != 0)) {
            resultDevices.push_back(std::make_shared<AudioDeviceDescriptor>(*dev));
        }
    }
}

void AudioDeviceManager::AddMatchedDevice(const vector<shared_ptr<AudioDeviceDescriptor>> &src,
    vector<shared_ptr<AudioDeviceDescriptor>> &dst,
    function<bool(const AudioDeviceDescriptor &desc)> isMatched)
{
    for (const auto &desc : src) {
        if (desc != nullptr && isMatched(*desc)) {
            dst.push_back(make_shared<AudioDeviceDescriptor>(*desc));
        }
    }
}

void AudioDeviceManager::GetDefaultAvailableDevicesByUsage(AudioDeviceUsage usage,
    vector<shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptors)
{
    if (((usage & MEDIA_OUTPUT_DEVICES) != 0) || ((usage & CALL_OUTPUT_DEVICES) != 0)) {
        if (speaker_ != nullptr) {
            audioDeviceDescriptors.push_back(make_shared<AudioDeviceDescriptor>(speaker_));
        }
        AddMatchedDevice(connectedDevices_, audioDeviceDescriptors, [](const AudioDeviceDescriptor &desc) {
            return desc.deviceType_ == DEVICE_TYPE_SPEAKER && desc.networkId_ != LOCAL_NETWORK_ID;
        });
    }

    if (((usage & MEDIA_INPUT_DEVICES) != 0) || ((usage & CALL_INPUT_DEVICES) != 0)) {
#ifdef MULTI_BUS_ENABLE
        AddMatchedDevice(connectedDevices_, audioDeviceDescriptors, [](const AudioDeviceDescriptor &desc) {
            return desc.deviceType_ == DEVICE_TYPE_MIC && desc.networkId_ == LOCAL_NETWORK_ID;
        });
#else
        if (defalutMic_ != nullptr) {
            audioDeviceDescriptors.push_back(make_shared<AudioDeviceDescriptor>(defalutMic_));
        }
#endif
        AddMatchedDevice(connectedDevices_, audioDeviceDescriptors, [](const AudioDeviceDescriptor &desc) {
            return desc.deviceType_ == DEVICE_TYPE_MIC && desc.networkId_ != LOCAL_NETWORK_ID;
        });
    }

    if ((usage & CALL_OUTPUT_DEVICES) != 0) {
        if (earpiece_ != nullptr) {
            audioDeviceDescriptors.push_back(make_shared<AudioDeviceDescriptor>(earpiece_));
        }
        AddMatchedDevice(connectedDevices_, audioDeviceDescriptors, [](const AudioDeviceDescriptor &desc) {
            return desc.deviceType_ == DEVICE_TYPE_EARPIECE && desc.networkId_ != LOCAL_NETWORK_ID;
        });
    }
}

// GetRemoteAvailableDevicesByUsage must be called with AudioDeviceManager::currentActiveDevicesMutex_lock
void AudioDeviceManager::GetRemoteAvailableDevicesByUsage(AudioDeviceUsage usage,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptor)
{
    if ((usage & MEDIA_OUTPUT_DEVICES) != 0) {
        for (const auto &desc : connectedDevices_) {
            if (desc->deviceType_ == DEVICE_TYPE_REMOTE_CAST && desc->networkId_ == LOCAL_NETWORK_ID) {
                audioDeviceDescriptor.push_back(make_shared<AudioDeviceDescriptor>(*desc));
            }
        }
    }
}

VolumeBehavior AudioDeviceManager::GetDeviceVolumeBehavior(const std::string &networkId, DeviceType deviceType)
{
    AUDIO_INFO_LOG("deviceType [%{public}d]", deviceType);
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    VolumeBehavior volumeBehavior;
    for (auto &desc : connectedDevices_) {
        if (desc->deviceType_ != deviceType || desc->networkId_ != networkId) {
            continue;
        }
        // Find the target device.
        if (desc->volumeBehavior_.isReady) {
            volumeBehavior.isReady = true;
            volumeBehavior.isVolumeControlDisabled = desc->volumeBehavior_.isVolumeControlDisabled;
            volumeBehavior.databaseVolumeName = desc->volumeBehavior_.databaseVolumeName;
            AUDIO_INFO_LOG("isVolumeControlDisabled [%{public}d], databaseVolumeName [%{public}s]",
                volumeBehavior.isVolumeControlDisabled, volumeBehavior.databaseVolumeName.c_str());
        } else {
            AUDIO_WARNING_LOG("The target device is found. But the isReady is false!");
        }
    }
    return volumeBehavior;
}

int32_t AudioDeviceManager::SetDeviceVolumeBehavior(const std::string &networkId, DeviceType deviceType,
    VolumeBehavior volumeBehavior)
{
    AUDIO_INFO_LOG("SetDeviceVolumeBehavior: networkId [%{public}s], deviceType [%{public}d]",
        GetEncryptStr(networkId).c_str(), deviceType);
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    remoteInfoNetworkId_ = networkId;
    remoteInfoDeviceType_ = deviceType;
    for (auto &desc : connectedDevices_) {
        if (desc->deviceType_ != remoteInfoDeviceType_ || desc->networkId_ != remoteInfoNetworkId_) {
            continue;
        }
        // Find the target device.
        // only update target info.
        desc->volumeBehavior_.isReady = volumeBehavior.isReady;
        desc->volumeBehavior_.isVolumeControlDisabled = volumeBehavior.isVolumeControlDisabled;
        desc->volumeBehavior_.databaseVolumeName = volumeBehavior.databaseVolumeName;
        AUDIO_INFO_LOG("isVolumeControlDisabled [%{public}d], databaseVolumeName [%{public}s]",
            volumeBehavior.isVolumeControlDisabled, volumeBehavior.databaseVolumeName.c_str());
        AudioAdapterManager::GetInstance().UpdateVolumeWhenDeviceConnect(desc);
    }
    return SUCCESS;
}

std::vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetAvailableDevicesByUsage(AudioDeviceUsage usage)
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    std::vector<shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors;
    GetDefaultAvailableDevicesByUsage(usage, audioDeviceDescriptors);
    GetRemoteAvailableDevicesByUsage(usage, audioDeviceDescriptors);
    AddAvailableDevicesByUsageAndPrivacy(usage, connectedDevices_, audioDeviceDescriptors);
    // If there are distributed devices, place them at a higher priority in the sorting order.
    if (remoteInfoNetworkId_ != "" && remoteInfoDeviceType_ != DEVICE_TYPE_DEFAULT) {
        ReorderAudioDevices(audioDeviceDescriptors, remoteInfoNetworkId_, remoteInfoDeviceType_);
    }
    return audioDeviceDescriptors;
}

void AudioDeviceManager::ReorderAudioDevices(
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> &audioDeviceDescriptors,
    const std::string &remoteInfoNetworkId, DeviceType remoteInfoDeviceType)
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> nonLocalSpeakerDevices;
    for (auto &desc : audioDeviceDescriptors) {
        if (desc->deviceType_ == DEVICE_TYPE_SPEAKER && desc->networkId_ != LOCAL_NETWORK_ID) {
            nonLocalSpeakerDevices.push_back(std::move(desc));
        }
    }
    audioDeviceDescriptors.erase(std::remove_if(audioDeviceDescriptors.begin(), audioDeviceDescriptors.end(),
        [](const auto &device) {return device == nullptr;}), audioDeviceDescriptors.end());
    std::sort(nonLocalSpeakerDevices.begin(), nonLocalSpeakerDevices.end(),
        [](const auto &a, const auto &b) {return a->deviceId_ < b->deviceId_;});
    audioDeviceDescriptors.insert(audioDeviceDescriptors.end(),
        std::make_move_iterator(nonLocalSpeakerDevices.begin()),
        std::make_move_iterator(nonLocalSpeakerDevices.end()));

    if (remoteInfoNetworkId != "" && remoteInfoDeviceType == DEVICE_TYPE_REMOTE_CAST) {
        std::vector<std::shared_ptr<AudioDeviceDescriptor>> remoteCastDevices;
        for (auto &desc : audioDeviceDescriptors) {
            if (desc->deviceType_ == DEVICE_TYPE_REMOTE_CAST) {
                remoteCastDevices.push_back(std::move(desc));
            }
        }
        audioDeviceDescriptors.erase(std::remove_if(audioDeviceDescriptors.begin(), audioDeviceDescriptors.end(),
            [](const auto &device) {return device == nullptr;}), audioDeviceDescriptors.end());
        std::sort(remoteCastDevices.begin(), remoteCastDevices.end(),
            [](const auto &a, const auto &b) {return a->deviceId_ < b->deviceId_;});

        audioDeviceDescriptors.insert(audioDeviceDescriptors.end(),
            std::make_move_iterator(remoteCastDevices.begin()),
            std::make_move_iterator(remoteCastDevices.end()));
    }
}

unordered_map<AudioDevicePrivacyType, list<DevicePrivacyInfo>> AudioDeviceManager::GetDevicePrivacyMaps()
{
    return devicePrivacyMaps_;
}

std::vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetAvailableBluetoothDevice(DeviceType devType,
    const std::string &macAddress)
{
    std::vector<shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors;

    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    for (const auto &desc : connectedDevices_) {
        if (desc->deviceType_ == devType && desc->macAddress_ == macAddress) {
            audioDeviceDescriptors.push_back(make_shared<AudioDeviceDescriptor>(*desc));
        }
    }
    return audioDeviceDescriptors;
}

std::vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetConnectedDevicesByTypesAndRole(
    const std::vector<DeviceType> &types, DeviceRole role)
{
    std::vector<shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors;

    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    for (const auto &desc : connectedDevices_) {
        if (std::find(types.begin(), types.end(), desc->deviceType_) != types.end() &&
            desc->deviceRole_ == role &&
            desc->connectState_ != VIRTUAL_CONNECTED) {
            audioDeviceDescriptors.push_back(make_shared<AudioDeviceDescriptor>(*desc));
        }
    }
    return audioDeviceDescriptors;
}

std::vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetConnectedDevices()
{
    std::vector<shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors;

    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    for (const auto &desc : connectedDevices_) {
        audioDeviceDescriptors.push_back(make_shared<AudioDeviceDescriptor>(*desc));
    }
    return audioDeviceDescriptors;
}

bool AudioDeviceManager::GetScoState()
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    bool isScoStateConnect = Bluetooth::AudioHfpManager::IsAudioScoStateConnect();
    for (const auto &desc : connectedDevices_) {
        CHECK_AND_CONTINUE_LOG(desc != nullptr, "Device is nullptr, continue");
        if (desc->deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO && isScoStateConnect) {
            return true;
        }
    }
    return false;
}

bool AudioDeviceManager::UpdateDevicesListInfo(const std::shared_ptr<AudioDeviceDescriptor> &devDesc,
    const DeviceInfoUpdateCommand updateCommand, AudioStreamDeviceChangeReasonExt &reason)
{
    CHECK_AND_RETURN_RET_LOG(devDesc != nullptr, false, "desc is nullptr");

    bool ret = false;
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    ret = AudioPolicyUtils::GetInstance().UpdateDevicesListInfo(connectedDevices_, devDesc, updateCommand, reason);

    CHECK_AND_RETURN_RET(updateCommand == CATEGORY_UPDATE, ret);
    for (const auto &desc : connectedDevices_) {
        CHECK_AND_CONTINUE(desc != nullptr && AudioPolicyUtils::GetInstance().IsDeviceMatch(desc, devDesc));
        desc->isSupportSplit_ = desc->IsSplitSupported();
    }
    UpdateBtDeviceListForCategory(devDesc);
    return ret;
}

void AudioDeviceManager::SetSplitDevice(const std::shared_ptr<AudioDeviceDescriptor> &devDesc, bool isSplitDevice)
{
    CHECK_AND_RETURN_LOG(devDesc != nullptr, "desc is nullptr");
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    for (const auto &desc : connectedDevices_) {
        CHECK_AND_CONTINUE(desc != nullptr && desc->IsSameDeviceDesc(*devDesc));
        desc->isSplitDevice_ = isSplitDevice;
        AUDIO_INFO_LOG("set split device %{public}d to %{public}d", desc->deviceType_, isSplitDevice);
    }
    AudioConnectedDevice::GetInstance().SetSplitDevice(devDesc, isSplitDevice);
}

// must be called with currentActiveDevicesMutex_ held
void AudioDeviceManager::UpdateBtDeviceListForCategory(const std::shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    for (auto &desc : connectedDevices_) {
        CHECK_AND_CONTINUE(AudioPolicyUtils::GetInstance().IsDeviceMatch(desc, devDesc));
        RemoveBtFromOtherList(*desc);
    }
    for (auto &desc : connectedDevices_) {
        CHECK_AND_CONTINUE(AudioPolicyUtils::GetInstance().IsDeviceMatch(desc, devDesc));
        if (devDesc->deviceCategory_ != BT_UNWEAR_HEADPHONE) {
            AddBtToOtherList(desc);
        }
    }
}

void AudioDeviceManager::UpdateEarpieceStatus(const bool hasEarPiece)
{
    hasEarpiece_ = hasEarPiece;
}

void AudioDeviceManager::AddBtToOtherList(const shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    if (devDesc->networkId_ != LOCAL_NETWORK_ID) {
        AddRemoteRenderDev(devDesc);
        AddRemoteCaptureDev(devDesc);
    } else {
        HandleScoWithDefaultCategory(devDesc);
        AddCommunicationDevices(devDesc);
        AddMediaDevices(devDesc);
        AddCaptureDevices(devDesc);
    }
}

void AudioDeviceManager::RemoveBtFromOtherList(const AudioDeviceDescriptor &devDesc)
{
    if (devDesc.networkId_ != LOCAL_NETWORK_ID) {
        RemoveRemoteDevices(devDesc);
    } else {
        RemoveCommunicationDevices(devDesc);
        RemoveMediaDevices(devDesc);
        RemoveCaptureDevices(devDesc);
    }
}

void AudioDeviceManager::RemoveRemoteDevices(const AudioDeviceDescriptor &devDesc)
{
    RemoveMatchDeviceInArray(devDesc, "remote render device", remoteRenderDevices_);
    RemoveMatchDeviceInArray(devDesc, "remote capture device", remoteCaptureDevices_);
}

void AudioDeviceManager::RemoveCommunicationDevices(const AudioDeviceDescriptor &devDesc)
{
    RemoveMatchDeviceInArray(devDesc, "communication render privacy device", commRenderPrivacyDevices_);
    RemoveMatchDeviceInArray(devDesc, "communication render public device", commRenderPublicDevices_);
    RemoveMatchDeviceInArray(devDesc, "communication render negative device", commRenderNegativeDevices_);
    RemoveMatchDeviceInArray(devDesc, "communication capture privacy device", commCapturePrivacyDevices_);
    RemoveMatchDeviceInArray(devDesc, "communication capture public device", commCapturePublicDevices_);
    RemoveMatchDeviceInArray(devDesc, "communication capture negative device", commCaptureNegativeDevices_);
}

void AudioDeviceManager::RemoveMediaDevices(const AudioDeviceDescriptor &devDesc)
{
    RemoveMatchDeviceInArray(devDesc, "media render privacy device", mediaRenderPrivacyDevices_);
    RemoveMatchDeviceInArray(devDesc, "media render public device", mediaRenderPublicDevices_);
    RemoveMatchDeviceInArray(devDesc, "media render negative device", mediaRenderNegativeDevices_);
    RemoveMatchDeviceInArray(devDesc, "media capture privacy device", mediaCapturePrivacyDevices_);
    RemoveMatchDeviceInArray(devDesc, "media capture public device", mediaCapturePublicDevices_);
    RemoveMatchDeviceInArray(devDesc, "media capture negative device", mediaCaptureNegativeDevices_);
}

void AudioDeviceManager::RemoveCaptureDevices(const AudioDeviceDescriptor &devDesc)
{
    RemoveMatchDeviceInArray(devDesc, "capture privacy device", capturePrivacyDevices_);
    RemoveMatchDeviceInArray(devDesc, "capture public device", capturePublicDevices_);
    RemoveMatchDeviceInArray(devDesc, "capture negative device", captureNegativeDevices_);
    RemoveMatchDeviceInArray(devDesc, "capture recognition privacy device", reconCapturePrivacyDevices_);
}

vector<shared_ptr<AudioDeviceDescriptor>> AudioDeviceManager::GetDevicesByFilter(DeviceType devType, DeviceRole devRole,
    const string &macAddress, const string &networkId, ConnectState connectState)
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    vector<shared_ptr<AudioDeviceDescriptor>> audioDeviceDescriptors;
    for (const auto &desc : connectedDevices_) {
        if ((devType == DEVICE_TYPE_NONE || devType == desc->deviceType_) &&
            (devRole == DEVICE_ROLE_NONE || devRole == desc->deviceRole_) &&
            (macAddress == "" || macAddress == desc->macAddress_) &&
            (networkId == "" || networkId == desc->networkId_) && (connectState == desc->connectState_)) {
            audioDeviceDescriptors.push_back(desc);
        }
    }
    AUDIO_DEBUG_LOG("Filter device size %{public}zu", audioDeviceDescriptors.size());
    return audioDeviceDescriptors;
}

DeviceUsage AudioDeviceManager::GetDeviceUsage(const AudioDeviceDescriptor &desc)
{
    AUDIO_DEBUG_LOG("device type [%{public}d] category [%{public}d]", desc.deviceType_, desc.deviceCategory_);
    DeviceUsage usage = MEDIA;
    for (auto &devInfo : privacyDeviceList_) {
        if ((devInfo.deviceType == desc.deviceType_) &&
            ((devInfo.deviceCategory & desc.deviceCategory_) || devInfo.deviceCategory == 0)) {
            return devInfo.deviceUsage;
        }
    }

    for (auto &devInfo : publicDeviceList_) {
        if ((devInfo.deviceType == desc.deviceType_) &&
            ((devInfo.deviceCategory & desc.deviceCategory_) || devInfo.deviceCategory == 0)) {
            return devInfo.deviceUsage;
        }
    }

    if (DEVICE_TYPE_BLUETOOTH_A2DP == desc.deviceType_) {
        usage = MEDIA;
    }

    if (DEVICE_TYPE_BLUETOOTH_SCO == desc.deviceType_) {
        usage = VOICE;
    }

    return usage;
}

void AudioDeviceManager::OnReceiveUpdateDeviceNameEvent(const std::string macAddress, const std::string deviceName)
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    for (auto device : connectedDevices_) {
        if (device->macAddress_ == macAddress) {
            device->deviceName_ = deviceName;
        }
    }
}

bool AudioDeviceManager::IsDeviceConnected(std::shared_ptr<AudioDeviceDescriptor> &audioDeviceDescriptors)
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    size_t connectedDevicesNum = connectedDevices_.size();
    for (size_t i = 0; i < connectedDevicesNum; i++) {
        if (connectedDevices_[i] != nullptr) {
            if (connectedDevices_[i]->deviceRole_ == audioDeviceDescriptors->deviceRole_
                && connectedDevices_[i]->deviceType_ == audioDeviceDescriptors->deviceType_
                && connectedDevices_[i]->networkId_ == audioDeviceDescriptors->networkId_
                && connectedDevices_[i]->macAddress_ == audioDeviceDescriptors->macAddress_
                && connectedDevices_[i]->volumeGroupId_ == audioDeviceDescriptors->volumeGroupId_) {
                return true;
            }
        }
    }
    AUDIO_WARNING_LOG("Role:%{public}d networkId:%{public}s Type:%{public}d macAddress:%{public}s device not found",
        audioDeviceDescriptors->deviceRole_, GetEncryptStr(audioDeviceDescriptors->networkId_).c_str(),
        audioDeviceDescriptors->deviceType_, GetEncryptAddr(audioDeviceDescriptors->macAddress_).c_str());
    return false;
}

bool AudioDeviceManager::IsVirtualConnectedDevice(const std::shared_ptr<AudioDeviceDescriptor> &selectedDesc)
{
    CHECK_AND_RETURN_RET_LOG(selectedDesc != nullptr, false, "Invalid device descriptor");
    auto isVirtual = [&selectedDesc](const shared_ptr<AudioDeviceDescriptor>& desc) {
        return desc->connectState_ == VIRTUAL_CONNECTED
            && desc->deviceRole_ == selectedDesc->deviceRole_
            && desc->deviceType_ == selectedDesc->deviceType_
            && desc->networkId_ == selectedDesc->networkId_
            && desc->macAddress_ == selectedDesc->macAddress_;
    };
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    bool isVirtualDevice = false;
    auto itr = std::find_if(connectedDevices_.begin(), connectedDevices_.end(), isVirtual);
    if (itr != connectedDevices_.end()) {
        isVirtualDevice = true;
        AUDIO_INFO_LOG("Device[%{public}s] is virtual connection",
            GetEncryptAddr(selectedDesc->macAddress_).c_str());
    }
    return isVirtualDevice;
}

int32_t AudioDeviceManager::UpdateDeviceDescDeviceId(std::shared_ptr<AudioDeviceDescriptor> &deviceDescriptor)
{
    CHECK_AND_RETURN_RET_LOG(deviceDescriptor != nullptr, ERROR, "Invalid device descriptor");
    auto isPresent = [&deviceDescriptor](const shared_ptr<AudioDeviceDescriptor> &desc) {
        return desc->deviceRole_ == deviceDescriptor->deviceRole_
            && desc->deviceType_ == deviceDescriptor->deviceType_
            && desc->networkId_ == deviceDescriptor->networkId_
            && desc->macAddress_ == deviceDescriptor->macAddress_;
    };
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    auto itr = std::find_if(connectedDevices_.begin(), connectedDevices_.end(), isPresent);
    CHECK_AND_RETURN_RET_LOG(itr != connectedDevices_.end(), ERROR, "Device not found");
    deviceDescriptor->deviceId_ = (*itr)->deviceId_;
    return SUCCESS;
}

shared_ptr<AudioDeviceDescriptor> AudioDeviceManager::GetBuiltinOutputDevice(DeviceType devType)
{
    shared_ptr<AudioDeviceDescriptor> devDesc = nullptr;
    if (devType == DEVICE_TYPE_EARPIECE) {
        devDesc = make_shared<AudioDeviceDescriptor>(earpiece_);
    } else if (devType == DEVICE_TYPE_SPEAKER) {
        devDesc = make_shared<AudioDeviceDescriptor>(speaker_);
    }
    return devDesc;
}

void AudioDeviceManager::Dump(std::string &dumpString)
{
}

void AudioDeviceManager::GetAllConnectedDeviceByType(std::string networkId, DeviceType deviceType,
    std::string macAddress, DeviceRole deviceRole, std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descForCb)
{
    auto isPresent =
        [&networkId, &deviceType, &macAddress, &deviceRole](const shared_ptr<AudioDeviceDescriptor> &desc) {
        return networkId == desc->networkId_ && deviceType == desc->deviceType_ &&
            macAddress == desc->macAddress_ && (!IsUsb(deviceType) || deviceRole == desc->deviceRole_);
    };
    auto it = find_if(connectedDevices_.begin(), connectedDevices_.end(), isPresent);
    while (it != connectedDevices_.end()) {
        descForCb.push_back(*it);
        it = find_if(std::next(it), connectedDevices_.end(), isPresent);
    }
    return;
}

bool AudioDeviceManager::ExistsByType(DeviceType devType)
{
    std::lock_guard<std::mutex> lg(currentActiveDevicesMutex_);
    auto it = find_if(connectedDevices_.cbegin(), connectedDevices_.cend(), [devType](auto &item) {
        return item->deviceType_ == devType;
    });
    return it != connectedDevices_.cend();
}

bool AudioDeviceManager::ExistsByTypeAndAddress(DeviceType devType, const string &address)
{
    std::lock_guard<std::mutex> lg(currentActiveDevicesMutex_);
    auto it = find_if(connectedDevices_.cbegin(), connectedDevices_.cend(), [devType, &address](auto &item) {
        return item->deviceType_ == devType && item->macAddress_ == address;
    });
    return it != connectedDevices_.cend();
}

bool AudioDeviceManager::ExistSameRemoteDeviceByMacAddress(std::shared_ptr<AudioDeviceDescriptor> desc)
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    std::vector<shared_ptr<AudioDeviceDescriptor>> descs;
    GetDefaultAvailableDevicesByUsage(MEDIA_OUTPUT_DEVICES, descs);
    for (const auto &ds : descs) {
        CHECK_AND_CONTINUE(ds->networkId_ != LOCAL_NETWORK_ID && !ds->macAddress_.empty());
        if (ds->macAddress_ == desc->macAddress_) {
            AUDIO_INFO_LOG("same mac remote hicar exist, skip a2dp");
            return true;
        }
    }
    return false;
}

int32_t AudioDeviceManager::GetDevicePriority(const std::shared_ptr<AudioDeviceDescriptor> &desc)
{
    if (desc->deviceType_ == DEVICE_TYPE_DP && AudioZoneService::GetInstance().CheckDeviceInAudioZone(*desc)) {
        return PRIORITY_DISTRIBUTED;
    }
    if (DeviceAttrMatch(desc, TYPE_PRIVACY, OUTPUT_DEVICE, ALL_USAGE)) {
        return PRIORITY_PRIVACY;
    }
    if (DeviceAttrMatch(desc, TYPE_PUBLIC, OUTPUT_DEVICE, ALL_USAGE)) {
        return PRIORITY_PUBLIC;
    }
    if (desc->deviceType_ == DEVICE_TYPE_SPEAKER && desc->networkId_ != LOCAL_NETWORK_ID) {
        return PRIORITY_DISTRIBUTED;
    }
    if (desc->deviceType_ == DEVICE_TYPE_REMOTE_CAST) {
        return PRIORITY_DISTRIBUTED;
    }
    return PRIORITY_BASE;
}

bool AudioDeviceManager::IsDeviceAvailable(AudioDeviceUsage audioDevUsage,
    const std::shared_ptr<AudioDeviceDescriptor> &desc)
{
    auto IsDeviceUsageSupported = [](AudioDeviceUsage audioDevUsage,
        const std::shared_ptr<AudioDeviceDescriptor> &deviceDesc) -> bool {
        CHECK_AND_RETURN_RET_LOG(deviceDesc != nullptr, false, "deviceDesc is nullptr");
        uint32_t deviceUsage = static_cast<uint32_t>(deviceDesc->deviceUsage_);
        switch (audioDevUsage) {
            case MEDIA_OUTPUT_DEVICES:
            case MEDIA_INPUT_DEVICES:
                return (deviceUsage & MEDIA) != 0;
            case CALL_OUTPUT_DEVICES:
            case CALL_INPUT_DEVICES:
                return (deviceUsage & VOICE) != 0;
            default:
                return false;
        }
    };
    if (desc != nullptr && !desc->exceptionFlag_ && desc->isEnable_ &&
        (desc->deviceType_ != DEVICE_TYPE_BLUETOOTH_SCO ||
        desc->connectState_ != SUSPEND_CONNECTED) &&
        desc->connectState_ != VIRTUAL_CONNECTED &&
        IsDeviceUsageSupported(audioDevUsage, desc)) {
        return true;
    }
    return false;
}

void AudioDeviceManager::UpdateDeviceDescriptorByCapability(std::shared_ptr<AudioDeviceDescriptor> deviceDescriptor,
    AudioPin hdiPin)
{
    CHECK_AND_RETURN_LOG(deviceDescriptor != nullptr, "devDesc is nullptr");
    auto isPresent = [&deviceDescriptor](const shared_ptr<AudioDeviceDescriptor> &desc) {
        return desc->deviceRole_ == deviceDescriptor->deviceRole_
            && desc->deviceType_ == deviceDescriptor->deviceType_
            && desc->networkId_ == deviceDescriptor->networkId_
            && desc->macAddress_ == deviceDescriptor->macAddress_;
    };
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    auto itr = std::find_if(connectedDevices_.begin(), connectedDevices_.end(), isPresent);
    CHECK_AND_RETURN_LOG(itr != connectedDevices_.end(), "Device not found");
    AudioDeviceStatus::GetInstance().UpdateDeviceDescriptorByCapability(*(*itr), hdiPin);
}

void AudioDeviceManager::UpdateWirelessDeviceSilentState(const std::shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    for (auto &desc : connectedDevices_) {
        if (desc != nullptr &&
            desc->macAddress_ == devDesc->macAddress_ &&
            desc->isSilent_ != devDesc->isSilent_) {
            desc->isSilent_ = devDesc->isSilent_;
        }
    }
}

// Update silent state for all connected wireless devices (A2DP, SCO, NearLink)
void AudioDeviceManager::UpdateAllWirelessDevicesSilentState()
{
    std::vector<DeviceType> wirelessTypes = {
        DEVICE_TYPE_BLUETOOTH_A2DP, DEVICE_TYPE_BLUETOOTH_SCO, DEVICE_TYPE_NEARLINK
    };
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> wirelessDevices;
    {
        std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
        for (auto &deviceType : wirelessTypes) {
            for (auto &desc : connectedDevices_) {
                if (desc != nullptr && desc->deviceType_ == deviceType && desc->deviceRole_ == OUTPUT_DEVICE) {
                    wirelessDevices.push_back(std::make_shared<AudioDeviceDescriptor>(*desc));
                }
            }
        }
    }
    bool isSilent = CheckAllStreamsSilentOrStandByOnDevice();
    for (auto &devDesc : wirelessDevices) {
        devDesc->isSilent_ = isSilent;
        UpdateWirelessDeviceSilentState(devDesc);
    }
}

bool AudioDeviceManager::RestoreWirelessDeviceSilentState()
{
    bool isStatusUpdated = false;
    bool areAllRunningStreamsSilent = CheckAllStreamsSilentOrStandByOnDevice();
    CHECK_AND_RETURN_RET(!areAllRunningStreamsSilent, isStatusUpdated);
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    for (auto &desc : connectedDevices_) {
        if (desc != nullptr && desc->isSilent_) {
            desc->isSilent_ = false;
            isStatusUpdated = true;
        }
    }
    return isStatusUpdated;
}

void AudioDeviceManager::UpdateDeviceVisibleMode(const std::shared_ptr<AudioDeviceDescriptor> &devDesc)
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    for (auto &desc : connectedDevices_) {
        CHECK_AND_CONTINUE_LOG(desc != nullptr, "desc is nullptr");
        CHECK_AND_CONTINUE(desc->networkId_ == devDesc->networkId_ &&
            desc->deviceType_ == devDesc->deviceType_ &&
            desc->macAddress_ == devDesc->macAddress_ &&
            desc->deviceRole_ == devDesc->deviceRole_ &&
            desc->visibleMode_ != devDesc->visibleMode_);
        desc->visibleMode_ = devDesc->visibleMode_;
    }
}

// Check whether all output streams are silent or standby
bool AudioDeviceManager::CheckAllStreamsSilentOrStandByOnDevice()
{
    if (AudioSceneManager::GetInstance().IsVoiceCallRelatedScene()) {
        return false;
    }

    auto pipeManager = AudioPipeManager::GetPipeManager();
    CHECK_AND_RETURN_RET_LOG(pipeManager != nullptr, false, "pipeManager is nullptr");
    auto allStreams = pipeManager->GetAllOutputStreamDescs();
    if (allStreams.size() == 0) {
        return false;
    }
    bool hasRunningSilentStream  = false;
    for (auto &streamDesc : allStreams) {
        if (streamDesc == nullptr) {
            continue;
        }
        auto mainDevice = streamDesc->GetMainNewDeviceDesc();
        if (mainDevice == nullptr) {
            continue;
        }
        if (streamDesc->IsRunning()) {
            if (!pipeManager->IsStreamSilent(streamDesc->sessionId_) && !streamDesc->isStandby_.load()) {
                return false;
            }
            hasRunningSilentStream  = true;
        }
    }
    return hasRunningSilentStream ;
}

// This function is only used in AudioRouterCenter
bool AudioDeviceManager::HasSpecificDevicesConnected()
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    for (const auto &deviceDesc : connectedDevices_) {
        CHECK_AND_CONTINUE(deviceDesc != nullptr);
        if ((AudioPolicyUtils::GetInstance().IsWirelessDevice(deviceDesc->deviceType_) &&
            deviceDesc->connectState_ != VIRTUAL_CONNECTED) ||
            deviceDesc->deviceType_ == DEVICE_TYPE_USB_ARM_HEADSET ||
            deviceDesc->deviceType_ == DEVICE_TYPE_ACCESSORY ||
            deviceDesc->deviceType_ == DEVICE_TYPE_BT_SPP) {
            return true;
        }
    }
    return false;
}

bool AudioDeviceManager::HasScoDevicesRealConnected()
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    for (const auto &deviceDesc : connectedDevices_) {
        CHECK_AND_CONTINUE(deviceDesc != nullptr);
        if (deviceDesc->deviceType_ == DEVICE_TYPE_BLUETOOTH_SCO &&
            deviceDesc->connectState_ != VIRTUAL_CONNECTED) {
            return true;
        }
    }
    return false;
}

shared_ptr<AudioDeviceDescriptor> AudioDeviceManager::GetSingleMicSppDevice()
{
    std::lock_guard<std::mutex> currentActiveDevicesLock(currentActiveDevicesMutex_);
    auto it = std::find_if(connectedDevices_.cbegin(), connectedDevices_.cend(), [](const auto &item) {
        return item->isUnidirectional_;
    });
    return it == connectedDevices_.cend() ? nullptr : *it;
}
}
}
