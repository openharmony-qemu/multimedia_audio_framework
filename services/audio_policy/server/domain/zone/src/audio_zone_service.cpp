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
#undef LOG_TAG
#define LOG_TAG "AudioZoneService"

#include "audio_zone_service.h"
#include "audio_stream_split_manager.h"
#include "audio_log.h"
#include "audio_info.h"
#include "audio_errors.h"
#include "audio_zone.h"
#include "audio_zone_utils.h"
#include "audio_zone_client_manager.h"
#include "audio_zone_interrupt_reporter.h"
#include "audio_device_lock.h"
#include "audio_connected_device.h"
#include "audio_core_service.h"
#include "audio_device_manager.h"
#include "audio_connected_device.h"
#include "audio_volume_manager.h"
#include "stream_dfx_manager.h"
#include "os_account_manager.h"
#include "audio_remote_call_zone_service.h"

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B87
namespace OHOS {
namespace AudioStandard {
static constexpr int32_t ZONEID_DEFAULT = 0;

AudioZoneService& AudioZoneService::GetInstance()
{
    static AudioZoneService service;
    return service;
}

void AudioZoneService::Init(std::shared_ptr<AudioPolicyServerHandler> handler,
    std::shared_ptr<AudioInterruptService> interruptService)
{
    CHECK_AND_RETURN_LOG(handler != nullptr && interruptService != nullptr,
        "handler or interruptService is nullptr");
    interruptService_ = interruptService;
    zoneClientManager_ = std::make_shared<AudioZoneClientManager>(handler);
    CHECK_AND_RETURN_LOG(zoneClientManager_ != nullptr, "create audio zone client manager failed");
    handler->SetAudioZoneEventDispatcher(zoneClientManager_);
    sessionTimeoutCallbackPtr_ = std::shared_ptr<SessionTimeOutCallback>(this, [](SessionTimeOutCallback*) {});
    OHOS::Singleton<AudioSessionService>::GetInstance().SetSessionTimeOutCallback(sessionTimeoutCallbackPtr_);
    std::shared_ptr<AudioZone> zone = std::make_shared<AudioZone>(zoneClientManager_);
    zoneMaps_[0] = zone;
}

void AudioZoneService::DeInit()
{
    // Zone storage is cleared below, so the split state is dropped without re-fetching
    // routing against a service that is being torn down.
    AudioStreamSplitManager::ResetForServiceDeinit();
    std::lock_guard<std::mutex> lock(zoneMutex_);
    zoneMaps_.clear();
    zoneReportClientList_.clear();
    AudioZoneInterruptReporter::DisableAllInterruptReport();
    zoneClientManager_ = nullptr;
    interruptService_ = nullptr;
    sessionTimeoutCallbackPtr_ = nullptr;
}

int32_t AudioZoneService::CreateAudioZone(const std::string &name, const AudioZoneContext &context, pid_t clientPid)
{
    return CreateAudioZone(name, context, clientPid, false);
}

int32_t AudioZoneService::CreateAudioZone(const std::string &name, const AudioZoneContext &context, pid_t clientPid,
    bool isInternal)
{
    std::shared_ptr<AudioZone> zone = std::make_shared<AudioZone>(zoneClientManager_, name, context, clientPid);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, ERROR, "zone is nullptr");
    int32_t zoneId = zone->GetId();
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_RETURN_RET_LOG(zoneMaps_.find(zoneId) == zoneMaps_.end(),
            ERROR, "zone id %{public}d is duplicate", zoneId);

        zoneMaps_[zoneId] = zone;

        CHECK_AND_RETURN_RET_LOG(zoneClientManager_ != nullptr, ERROR, "zoneClientManager_ is nullptr");
        for (auto &pid : zoneReportClientList_) {
            zoneClientManager_->SendZoneAddEvent(pid, zone->GetDescriptor());
        }
        tmp = interruptService_;
    }
    CHECK_AND_CALL_FUNC_RETURN_RET(tmp != nullptr, ERROR,
        HILOG_COMM_ERROR("[CreateAudioZone]interruptService_ tmp is nullptr"));
    int32_t createResult = tmp->CreateAudioInterruptZone(zoneId, context);
    if (isInternal && createResult != SUCCESS) {
        ReleaseAudioZone(zoneId, true);
        return createResult;
    }
    AUDIO_INFO_LOG("create zone id %{public}d, name %{public}s, supportType: %{public}d, userId: %{public}d", zoneId,
        name.c_str(), context.supportType_, context.userId_);

#ifdef MULTI_USER_ZONE
    auto reporters = AudioZoneInterruptReporter::CreateReporter(tmp,
        zoneClientManager_, AudioZoneInterruptReason::BIND_APP_TO_ZONE);
    tmp->MigrateAudioInterruptZone(ZONEID_DEFAULT,
        [this](int32_t uid, const std::string &deviceTag, uint32_t streamId,
            const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
            return this->FindAudioZoneByKey(uid, deviceTag, streamId, stream, deviceRole);
    }, isInternal);
    for (auto &report : reporters) {
        report->ReportInterrupt();
    }
#endif

    return zoneId;
}

int32_t AudioZoneService::GetAudioZoneForApp(const std::vector<int32_t> &userIds, std::vector<int32_t> &retUserIds)
{
    retUserIds.clear();
    retUserIds.reserve(userIds.size());

    std::lock_guard<std::mutex> lock(zoneMutex_);

    std::string userIdsStr = "";
    std::string retUserIdsStr = "";
    for (const auto &userId : userIds) {
        userIdsStr += std::to_string(userId) + ",";
        auto findZone = [userId] (const std::pair<int32_t, std::shared_ptr<AudioZone>> &item) {
            return item.second != nullptr && item.second->GetUserId() == userId;
        };
        auto itZone = std::find_if(zoneMaps_.begin(), zoneMaps_.end(), findZone);
        retUserIds.emplace_back(itZone != zoneMaps_.end() ? userId : zoneMaps_[DEFAULT_ZONEID]->GetUserId());
        retUserIdsStr += std::to_string(retUserIds.back()) + ",";
    }
    AUDIO_INFO_LOG("userIds: %{public}s, retUserIds: %{public}s", userIdsStr.c_str(), retUserIdsStr.c_str());
    return SUCCESS;
}

void AudioZoneService::ReleaseAudioZone(int32_t zoneId, bool isInternal)
{
    if (interruptService_ != nullptr) {
        std::vector<int32_t> sessionUidList = interruptService_->GetAudioSessionUidList(zoneId);
        for (auto uid : sessionUidList) {
            RemoveUidFromAudioZone(zoneId, uid, isInternal);
        }
    }
    AudioVolumeManager &volumeManager = AudioVolumeManager::GetInstance();
    volumeManager.SetAdjustVolumeForZone(0);
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_RETURN_LOG(zoneMaps_.find(zoneId) != zoneMaps_.end(),
            "zone id %{public}d is not found", zoneId);

        zoneMaps_.erase(zoneId);
        tmp = interruptService_;
    }

    CHECK_AND_RETURN_LOG(tmp != nullptr, "interruptService tmp is nullptr");

    auto reporters = AudioZoneInterruptReporter::CreateReporter(tmp,
        zoneClientManager_, AudioZoneInterruptReason::RELEASE_AUDIO_ZONE);
    tmp->ReleaseAudioInterruptZone(zoneId,
        [this](int32_t uid, const std::string &deviceTag, uint32_t streamId,
            const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
            return this->FindAudioZoneByKey(uid, deviceTag, streamId, stream, deviceRole);
    }, isInternal);
    for (auto &report : reporters) {
        report->ReportInterrupt();
    }

    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_RETURN_LOG(zoneClientManager_ != nullptr, "zoneClientManager_ is nullptr");
        for (auto &pid : zoneReportClientList_) {
            zoneClientManager_->SendZoneRemoveEvent(pid, zoneId);
        }
        AUDIO_INFO_LOG("release zone id %{public}d", zoneId);
    }
}

const std::vector<std::shared_ptr<AudioZoneDescriptor>> AudioZoneService::GetAllAudioZone()
{
    std::vector<std::shared_ptr<AudioZoneDescriptor>> zoneDescriptor;
    std::lock_guard<std::mutex> lock(zoneMutex_);
    for (const auto &it : zoneMaps_) {
        CHECK_AND_CONTINUE_LOG(it.second != nullptr, "zone is nullptr");
        zoneDescriptor.emplace_back(it.second->GetDescriptor());
    }
    return zoneDescriptor;
}

const std::shared_ptr<AudioZoneDescriptor> AudioZoneService::GetAudioZone(int32_t zoneId)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, nullptr, "zone id %{public}d is not found", zoneId);
    return zone->GetDescriptor();
}

int32_t AudioZoneService::GetAudioZoneByName(std::string name)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    for (const auto &it : zoneMaps_) {
        CHECK_AND_CONTINUE_LOG(it.second != nullptr, "zone is nullptr");
        CHECK_AND_CONTINUE(it.second->GetName() == name);
        AUDIO_INFO_LOG("find zone %{public}d by name: %{public}s", it.first, name.c_str());
        return it.first;
    }
    return ERROR;
}

std::string AudioZoneService::GetZoneNameById(int32_t zoneId)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, "", "zone id %{public}d is not found", zoneId);
    return zone->GetName();
}

int32_t AudioZoneService::BindDeviceToAudioZone(int32_t zoneId,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> devices)
{
    return BindDeviceToAudioZone(zoneId, devices, true);
}

int32_t AudioZoneService::BindDeviceToAudioZone(int32_t zoneId,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> devices, bool isNeedFetch)
{
    std::shared_ptr<AudioZone> zonePtr;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        auto zone = FindZone(zoneId);
        CHECK_AND_RETURN_RET_LOG(zone != nullptr, ERROR, "zone id %{public}d is not found", zoneId);

        int ret = zone->AddDeviceDescriptor(devices);
        CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "bind device to zone failed");
        zonePtr = zone;
    }

    CHECK_AND_RETURN_RET_LOG(zonePtr != nullptr, ERROR, "zonePtr is nullptr");
    zonePtr->UpdatePreferDevice(AudioZoneChangeReason::BIND_NEW_DEVICE);

    for (auto device : devices) {
#ifdef FEATURE_AUDIO_ZONE_VOLUME
        if (device && IsSystemVolumeProxyEnable(zoneId, device->deviceType_)) {
            AUDIO_INFO_LOG("init volume for proxy, deviceType %{public}d", device->deviceType_);
            audioVolumeManager_.InitAudioZoneVolume(zoneId, device);
        } else {
            AUDIO_WARNING_LOG("no available volume proxy, skip");
        }
#endif
        CHECK_AND_CONTINUE_LOG(device != nullptr && !device->isSupportMultiZone_,
            "support multi zone, no need move from global");

#ifdef MULTI_USER_ZONE
        if (device->deviceType_ == DEVICE_TYPE_BLUETOOTH_A2DP) {
            audioVolumeManager_.InitAudioZoneVolume(zoneId, device);
        }
        auto visibleDesc = std::make_shared<AudioDeviceDescriptor>(*device);
        visibleDesc->visibleMode_ = ZONE_VISIBLE;
        AudioDeviceManager::GetAudioDeviceManager().UpdateDeviceVisibleMode(visibleDesc);
#endif
        RemoveDeviceFromGlobal(device, zoneId, isNeedFetch);
    }
    WriteZoneDeviceChange(zonePtr->GetName(), true, devices);
    return SUCCESS;
}

void AudioZoneService::RemoveDeviceFromGlobal(std::shared_ptr<AudioDeviceDescriptor> device, const int32_t zoneId)
{
    RemoveDeviceFromGlobal(device, zoneId, true);
}

void AudioZoneService::RemoveDeviceFromGlobal(std::shared_ptr<AudioDeviceDescriptor> device, const int32_t zoneId,
    bool isNeedFetch)
{
    CHECK_AND_RETURN_LOG(device != nullptr, "device is nullptr");
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> connectDevices;
    AudioConnectedDevice::GetInstance().GetAllConnectedDeviceByType(device->networkId_,
        device->deviceType_, device->macAddress_, device->deviceRole_, connectDevices);
    CHECK_AND_RETURN_LOG(connectDevices.size() != 0, "connectDevices is empty.");
    AudioDeviceStatus::GetInstance().RemoveDeviceFromGlobalOnly(device, zoneId, isNeedFetch);
}

int32_t AudioZoneService::UnBindDeviceToAudioZone(int32_t zoneId,
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> devices, bool isNeedFetch)
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> toGlobalDevices;
    std::shared_ptr<AudioZone> zonePtr;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        auto zone = FindZone(zoneId);
        CHECK_AND_RETURN_RET_LOG(zone != nullptr, ERROR, "zone id %{public}d is not found", zoneId);
        zonePtr = zone;

        for (auto it : devices) {
            CHECK_AND_CONTINUE_LOG(it != nullptr, "device is nullptr");
            CHECK_AND_CONTINUE(zone->IsDeviceConnect(it));
            auto temp = zone->GetDeviceDescriptor(it->deviceType_, it->networkId_);
            CHECK_AND_CONTINUE_LOG(temp != nullptr, "temp is not found");
#ifdef MULTI_USER_ZONE
            temp->visibleMode_ = SYSTEM_SERVICE_VISIBLE;
#endif
            toGlobalDevices.push_back(it);
        }
        zone->RemoveDeviceDescriptor(devices);
    }

    CHECK_AND_RETURN_RET_LOG(zonePtr != nullptr, ERROR, "zonePtr is nullptr");
    zonePtr->UpdatePreferDevice(AudioZoneChangeReason::UNBIND_OLD_DEVICE);

    // maybe whether or not add unbind devices to global is specified by caller
    for (auto it : toGlobalDevices) {
        CHECK_AND_CONTINUE_LOG(it != nullptr && !it->isSupportMultiZone_,
            "support multi zone, no need move to global");
        AudioDeviceStatus::GetInstance().AddDeviceBackToGlobalOnly(it, isNeedFetch);
    }
    WriteZoneDeviceChange(zonePtr->GetName(), false, devices);
    return SUCCESS;
}

void AudioZoneService::MoveDeviceToGlobalFromZones(std::shared_ptr<AudioDeviceDescriptor> device)
{
    bool findDeviceInZone = false;
    std::list<std::shared_ptr<AudioZone>> zones;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        for (auto &zoneMap : zoneMaps_) {
            CHECK_AND_CONTINUE_LOG(zoneMap.second != nullptr, "zone is nullptr");
            CHECK_AND_CONTINUE(zoneMap.second->IsDeviceConnect(device));
            zones.push_back(zoneMap.second);

            vector<std::shared_ptr<AudioDeviceDescriptor>> devices = {device};
            zoneMap.second->RemoveDeviceDescriptor(devices);
            findDeviceInZone = true;
        }
    }

    for (auto it : zones) {
        CHECK_AND_CONTINUE(it != nullptr);
        it->UpdatePreferDevice(AudioZoneChangeReason::OLD_DEVICE_UNAVAILABLE);
    }

    CHECK_AND_RETURN(findDeviceInZone);
    AudioDeviceManager::GetAudioDeviceManager().AddNewDevice(device);
    AudioConnectedDevice::GetInstance().AddConnectedDevice(device);
}

int32_t AudioZoneService::SetAudioZoneDevicesAvailable(int32_t zoneId,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices, bool available)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET(zone != nullptr, ERR_INVALID_PARAM);
    for (auto &device : devices) {
        int32_t ret = available ? zone->EnableDeviceDescriptor(device) : zone->DisableDeviceDescriptor(device);
        CHECK_AND_RETURN_RET(ret == SUCCESS, ret);
    }
    return SUCCESS;
}

int32_t AudioZoneService::RegisterAudioZoneClient(pid_t clientPid, sptr<IStandardAudioZoneClient> client)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    CHECK_AND_RETURN_RET_LOG(client != nullptr && zoneClientManager_ != nullptr, ERROR,
        "client or zoneClientManager is nullptr");
    zoneClientManager_->RegisterAudioZoneClient(clientPid, client);
    return SUCCESS;
}

void AudioZoneService::UnRegisterAudioZoneClient(pid_t clientPid)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    zoneReportClientList_.erase(clientPid);
    AudioZoneInterruptReporter::DisableInterruptReport(clientPid);
    for (const auto &it : zoneMaps_) {
        it.second->EnableChangeReport(clientPid, false);
    }
    CHECK_AND_RETURN_LOG(zoneClientManager_ != nullptr, "zoneClientManager is nullptr");
    zoneClientManager_->UnRegisterAudioZoneClient(clientPid);
}

int32_t AudioZoneService::EnableAudioZoneReport(pid_t clientPid, bool enable)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    CHECK_AND_RETURN_RET_LOG(zoneClientManager_ != nullptr, ERROR, "zoneClientManager is nullptr");
    if (enable) {
        zoneReportClientList_.insert(clientPid);
    } else {
        zoneReportClientList_.erase(clientPid);
    }
    AUDIO_INFO_LOG("%{public}s zone event report to client %{public}d",
        enable ? "enable" : "disable", clientPid);
    return SUCCESS;
}

int32_t AudioZoneService::EnableAudioZoneChangeReport(pid_t clientPid,
    int32_t zoneId, bool enable)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, ERROR, "zone id %{public}d is not found", zoneId);

    return zone->EnableChangeReport(clientPid, enable);
}

int32_t AudioZoneService::AddStreamToAudioZone(int32_t zoneId, AudioZoneStream stream)
{
    return AddKeyToAudioZone(zoneId, INVALID_UID, "", INVALID_STREAM_ID, stream);
}

int32_t AudioZoneService::AddStreamsToAudioZone(int32_t zoneId, std::vector<AudioZoneStream> streams)
{
    for (auto stream : streams) {
        AddStreamToAudioZone(zoneId, stream);
    }
    return SUCCESS;
}

int32_t AudioZoneService::RemoveStreamFromAudioZone(int32_t zoneId, AudioZoneStream stream)
{
    return RemoveKeysFromAudioZone(zoneId,
        {AudioZoneBindKey(INVALID_UID, "", INVALID_STREAM_ID, stream)});
}

int32_t AudioZoneService::RemoveStreamsFromAudioZone(int32_t zoneId, std::vector<AudioZoneStream> streams)
{
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        auto zone = FindZone(zoneId);
        CHECK_AND_RETURN_RET_LOG(zone != nullptr, ERROR, "zone id %{public}d is not found", zoneId);
        for (auto stream : streams) {
            zone->RemoveKey(AudioZoneBindKey(INVALID_UID, "", INVALID_STREAM_ID, stream));
            WriteZoneKeyChange(zone->GetName(), false,
                AudioZoneBindKey(INVALID_UID, "", INVALID_STREAM_ID, stream));
        }
        tmp = interruptService_;
    }

    CHECK_AND_CALL_FUNC_RETURN_RET(tmp != nullptr, ERROR,
        HILOG_COMM_ERROR("[RemoveStreamsFromAudioZone]interruptService_ tmp is nullptr"));

    auto reporter = AudioZoneInterruptReporter::CreateReporter(tmp,
        zoneClientManager_, AudioZoneInterruptReason::UNBIND_APP_FROM_ZONE);
    tmp->MigrateAudioInterruptZone(zoneId,
        [this](int32_t uid, const std::string &deviceTag, uint32_t streamId,
            const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
            return this->FindAudioZoneByKey(uid, deviceTag, streamId, stream, deviceRole);
    });
    for (auto &report : reporter) {
        report->ReportInterrupt();
    }
    return SUCCESS;
}

int32_t AudioZoneService::AddUidToAudioZone(int32_t zoneId, int32_t uid)
{
    return AddKeyToAudioZone(zoneId, uid, "", INVALID_STREAM_ID,
        AudioZoneStream(StreamUsage::STREAM_USAGE_INVALID));
}

int32_t AudioZoneService::GetActiveAudioInterruptZone(int32_t &zoneId, AudioStreamType &streamType)
{
    CHECK_AND_RETURN_RET_LOG(interruptService_ != nullptr, ERROR, "interruptService_ is nullptr");
    return interruptService_->GetActiveAudioInterruptZone(zoneId, streamType);
}

void AudioZoneService::SetZoneDeviceVisible(bool visible)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    zoneDeviceVisible_ = visible;
}

bool AudioZoneService::IsZoneDeviceVisible()
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    return zoneDeviceVisible_;
}

int32_t AudioZoneService::AddKeyToAudioZone(int32_t zoneId, int32_t uid, const std::string &deviceTag,
    uint32_t streamId, const AudioZoneStream &stream, bool isInternal)
{
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    int32_t srcZoneId;
    {
        AUDIO_DEBUG_LOG("add key %{public}d,%{public}s,%{public}u,%{public}d,%{public}d to zone %{public}d",
            uid, deviceTag.c_str(), streamId, stream.streamUsage, stream.sourceType, zoneId);
        std::lock_guard<std::mutex> lock(zoneMutex_);
        srcZoneId = FindAudioZoneByKey(uid, deviceTag, streamId, stream, DEVICE_ROLE_NONE);
        auto zone = FindZone(zoneId);
        CHECK_AND_RETURN_RET_LOG(zone != nullptr, ERROR, "zone id %{public}d is not found", zoneId);

        for (const auto &it : zoneMaps_) {
            CHECK_AND_CONTINUE_LOG(it.first != zoneId && it.second != nullptr,
                "zoneId is duplicate or zone is nullptr");
            it.second->RemoveKey(AudioZoneBindKey(uid, deviceTag, streamId, stream));
        }
        zone->BindByKey(AudioZoneBindKey(uid, deviceTag, streamId, stream));
        WriteZoneKeyChange(zone->GetName(), true,
            AudioZoneBindKey(uid, deviceTag, streamId, stream));
        tmp = interruptService_;
    }

    CHECK_AND_CALL_FUNC_RETURN_RET(tmp != nullptr, ERROR,
        HILOG_COMM_ERROR("[AddKeyToAudioZone]interruptService_ tmp is nullptr"));

    auto reporter = AudioZoneInterruptReporter::CreateReporter(tmp,
        zoneClientManager_, AudioZoneInterruptReason::BIND_APP_TO_ZONE);
    int32_t result = tmp->MigrateAudioInterruptZone(srcZoneId,
        [this](int32_t uid, const std::string &deviceTag, uint32_t streamId,
            const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
            return this->FindAudioZoneByKey(uid, deviceTag, streamId, stream, deviceRole);
    }, isInternal);
    for (auto &report : reporter) {
        report->ReportInterrupt();
    }
    return isInternal ? result : SUCCESS;
}

int32_t AudioZoneService::FindAudioZoneByUid(int32_t uid, DeviceRole deviceRole)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    return FindAudioZoneByKey(uid, "", INVALID_STREAM_ID,
        AudioZoneStream(StreamUsage::STREAM_USAGE_INVALID, SOURCE_TYPE_INVALID), deviceRole);
}

std::string AudioZoneService::FindAudioZoneNameByUid(int32_t uid, DeviceRole deviceRole, uint32_t streamId)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    int32_t zoneId = FindAudioZoneByKey(uid, "", streamId,
        AudioZoneStream(StreamUsage::STREAM_USAGE_INVALID, SOURCE_TYPE_INVALID), deviceRole);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, "", "zone id %{public}d is not found for uid %{public}d", zoneId, uid);
    return zone->GetName();
}

#ifdef MULTI_USER_ZONE
std::vector<int32_t> AudioZoneService::FindAudioZoneByDeviceForExtZone(
    const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    std::vector<int32_t> zoneIds;
    std::lock_guard<std::mutex> lock(zoneMutex_);
    CHECK_AND_RETURN_RET_LOG(device != nullptr, zoneIds, "device is nullptr");
    for (const auto &it : zoneMaps_) {
        CHECK_AND_CONTINUE(it.second != nullptr);
        CHECK_AND_CONTINUE(it.second->CheckDeviceInZone(*device));
        CHECK_AND_CONTINUE(it.first != 0);
        zoneIds.push_back(it.first);
    }
    return zoneIds;
}

std::vector<int32_t> AudioZoneService::FindAudioZoneByMacAddress(const std::string &macAddress)
{
    std::vector<int32_t> zoneIds;
    std::lock_guard<std::mutex> lock(zoneMutex_);
    for (const auto &it : zoneMaps_) {
        CHECK_AND_CONTINUE(it.second != nullptr);
        CHECK_AND_CONTINUE(it.second->CheckDeviceInZone(macAddress));
        CHECK_AND_CONTINUE(it.first != 0);
        zoneIds.push_back(it.first);
    }
    return zoneIds;
}

void AudioZoneService::RemoveDeviceToGlobalFromZones(const std::shared_ptr<AudioDeviceDescriptor> &device)
{
    auto zoneIds = FindAudioZoneByDeviceForExtZone(device);
    for (auto zoneId : zoneIds) {
        UnBindDeviceToAudioZone(zoneId, { device }, false);
        CHECK_AND_CONTINUE(GetAllOutputDevices(zoneId).empty());
        std::thread([this, zoneId]() {
            AUDIO_INFO_LOG("empty output device, async release zone %{public}d", zoneId);
            ReleaseAudioZone(zoneId);
        }).detach();
    }
}

bool AudioZoneService::HasConnectedA2dpInExtZone()
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    for (const auto &it : zoneMaps_) {
        CHECK_AND_CONTINUE(it.first != 0 && it.second != nullptr);
        auto devices = it.second->GetAvailableDevices();
        for (const auto &device : devices) {
            CHECK_AND_CONTINUE(device != nullptr);
            CHECK_AND_CONTINUE(device->deviceType_ == DEVICE_TYPE_BLUETOOTH_A2DP &&
                device->connectState_ != VIRTUAL_CONNECTED);
            return true;
        }
    }
    return false;
}

int32_t AudioZoneService::FindAudioZoneByUserId(int32_t userId)
{
    auto findZone = [userId](const std::pair<int32_t, std::shared_ptr<AudioZone>> &item) {
        return item.second != nullptr && item.second->GetUserId() == userId;
    };
    auto itZone = std::find_if(zoneMaps_.begin(), zoneMaps_.end(), findZone);
    return itZone != zoneMaps_.end() ? itZone->first : 0;
}
#endif

int32_t AudioZoneService::FindAudioZone(int32_t uid, StreamUsage usage, DeviceRole deviceRole,
    uint32_t streamId, SourceType sourceType)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    return FindAudioZoneByKey(uid, "", streamId,
        AudioZoneStream(usage, sourceType, sourceType == SOURCE_TYPE_INVALID), deviceRole);
}

int32_t AudioZoneService::FindAudioZoneByKey(int32_t uid, const std::string &deviceTag,
    uint32_t streamId, const AudioZoneStream &stream, DeviceRole deviceRole)
{
    auto keyList = AudioZoneBindKey::GetSupportKeys(uid, deviceTag, streamId, stream);
    for (const auto &key : keyList) {
        for (const auto &it : zoneMaps_) {
            CHECK_AND_CONTINUE(it.second != nullptr && it.second->IsContainKey(key));
            CHECK_AND_CONTINUE(it.second->IsSupportDeviceRole(deviceRole));
            return it.first;
        }
    }
#ifdef MULTI_USER_ZONE
    CHECK_AND_RETURN_RET(uid >= 0, 0);
    int32_t userId = -1;
    ErrCode errCode = AccountSA::OsAccountManager::GetOsAccountLocalIdFromUid(uid, userId);
    AUDIO_INFO_LOG("uid: %{public}d, userId: %{public}d", uid, userId);
    CHECK_AND_RETURN_RET_LOG(errCode == ERR_OK, 0, "get userId failed for uid %{public}d", uid);
    return FindAudioZoneByUserId(userId);
#endif
    return 0;
}

int32_t AudioZoneService::FindAudioZoneByExactInfo(int32_t uid, const std::string &deviceTag,
    uint32_t streamId, const StreamUsage &usage, DeviceRole deviceRole)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    AudioZoneBindKey key(uid, deviceTag, streamId, usage);
    for (const auto &it : zoneMaps_) {
        CHECK_AND_CONTINUE(it.second != nullptr && it.second->IsContainKey(key));
        CHECK_AND_CONTINUE(it.second->IsSupportDeviceRole(deviceRole));
        return it.first;
    }
    return 0;
}

int32_t AudioZoneService::RemoveUidFromAudioZone(int32_t zoneId, int32_t uid, bool isInternal)
{
    return RemoveKeysFromAudioZone(zoneId,
        {AudioZoneBindKey(uid, "", INVALID_STREAM_ID, StreamUsage::STREAM_USAGE_INVALID)}, isInternal);
}

int32_t AudioZoneService::AddUidStreamsToAudioZone(int32_t zoneId, int32_t uid,
    const std::set<AudioZoneStream> &streams, bool isInternal)
{
    int32_t ret = SUCCESS;
    for (const auto &stream : streams) {
        const int32_t r = AddKeyToAudioZone(zoneId, uid, "", INVALID_STREAM_ID, stream, isInternal);
        if (r != SUCCESS) {
            AUDIO_WARNING_LOG("AddKeyToAudioZone failed, uid %{public}d: %{public}d", uid, r);
            ret = r;
        }
    }
    return ret;
}

int32_t AudioZoneService::RemoveUidStreamsFromAudioZone(int32_t zoneId, int32_t uid,
    const std::set<AudioZoneStream> &streams)
{
    std::vector<AudioZoneBindKey> bindKeys;
    for (const auto &stream : streams) {
        bindKeys.push_back(AudioZoneBindKey(uid, "", INVALID_STREAM_ID, stream));
    }
    return RemoveKeysFromAudioZone(zoneId, bindKeys);
}

int32_t AudioZoneService::RemoveKeysFromAudioZone(int32_t zoneId, const std::vector<AudioZoneBindKey> &bindKeys,
    bool isInternal)
{
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        auto zone = FindZone(zoneId);
        CHECK_AND_RETURN_RET_LOG(zone != nullptr, ERROR, "zone id %{public}d is not found", zoneId);
        for (const auto &bindKey : bindKeys) {
            AUDIO_DEBUG_LOG("remove key '%{public}s' from zone %{public}d", bindKey.GetString().c_str(), zoneId);
            zone->RemoveKey(bindKey);
            WriteZoneKeyChange(zone->GetName(), false, bindKey);
            tmp = interruptService_;
        }
    }

    CHECK_AND_CALL_FUNC_RETURN_RET(tmp != nullptr, ERROR,
        HILOG_COMM_ERROR("[RemoveKeysFromAudioZone]interruptService_ tmp is nullptr"));

    auto reporter = AudioZoneInterruptReporter::CreateReporter(tmp,
        zoneClientManager_, AudioZoneInterruptReason::UNBIND_APP_FROM_ZONE);
    tmp->MigrateAudioInterruptZone(zoneId,
        [this](int32_t uid, const std::string &deviceTag, uint32_t streamId,
            const AudioZoneStream &stream, DeviceRole deviceRole)->int32_t {
            return this->FindAudioZoneByKey(uid, deviceTag, streamId, stream, deviceRole);
    }, isInternal);
    for (auto &report : reporter) {
        report->ReportInterrupt();
    }
    return SUCCESS;
}

int32_t AudioZoneService::AddStreamIdToAudioZone(int32_t zoneId, uint32_t streamId)
{
    return AddKeyToAudioZone(zoneId, INVALID_UID, "", streamId, AudioZoneStream(StreamUsage::STREAM_USAGE_INVALID));
}

int32_t AudioZoneService::AddDeviceTagToAudioZone(int32_t zoneId, const std::string &deviceTag)
{
    return AddKeyToAudioZone(zoneId, INVALID_UID, deviceTag, INVALID_STREAM_ID,
        AudioZoneStream(StreamUsage::STREAM_USAGE_INVALID));
}

int32_t AudioZoneService::RemoveStreamIdFromAudioZone(int32_t zoneId, uint32_t streamId)
{
    return RemoveKeysFromAudioZone(zoneId, {AudioZoneBindKey(streamId)});
}

void AudioZoneService::RemoveStreamKeyFromZone(int32_t uid, uint32_t streamId, StreamUsage usage,
    SourceType sourceType)
{
    int32_t zoneId = FindAudioZone(INVALID_UID, STREAM_USAGE_INVALID, DEVICE_ROLE_NONE, streamId);
    if (zoneId != 0) {
        AudioZoneBindKey streamIdKey(streamId);
        RemoveKeysFromAudioZone(zoneId, { streamIdKey });
        AUDIO_INFO_LOG("remove streamId %{public}u from zone %{public}d", streamId, zoneId);
    }

    AudioRemoteCallZoneService::GetInstance().RemoveStreamKeyFromZone(uid, usage, sourceType);
}

bool AudioZoneService::HasActiveStreamsInZone(int32_t zoneId)
{
    auto descriptor = GetAudioZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(descriptor != nullptr, false, "zone %{public}d is not found", zoneId);
    return !descriptor->uids_.empty() || !descriptor->streamIds_.empty();
}

void AudioZoneService::ClearAllKeysFromAudioZone(int32_t zoneId)
{
    std::vector<AudioZoneBindKey> keys;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        auto zone = FindZone(zoneId);
        CHECK_AND_RETURN_LOG(zone != nullptr, "zone %{public}d is not found", zoneId);
        keys = zone->GetAllKeys();
    }
    AUDIO_INFO_LOG("zone %{public}d, key count: %{public}zu", zoneId, keys.size());
    CHECK_AND_RETURN(!keys.empty());
    RemoveKeysFromAudioZone(zoneId, keys);
}

int32_t AudioZoneService::EnableSystemVolumeProxy(pid_t clientPid, int32_t zoneId, DeviceType deviceType, bool enable)
{
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_RETURN_RET_LOG(zoneClientManager_ != nullptr, ERROR, "zoneClientManager is nullptr");
        CHECK_AND_RETURN_RET_LOG(zoneClientManager_->IsRegisterAudioZoneClient(clientPid), ERROR,
            "client %{public}d for zone id %{public}d is not found", clientPid, zoneId);
        auto zone = FindZone(zoneId);
        CHECK_AND_RETURN_RET_LOG(zone != nullptr, ERROR, "zone id %{public}d is not found", zoneId);
        zone->EnableSystemVolumeProxy(clientPid, deviceType, enable);
    }
    
    if (enable) {
        if (deviceType == DeviceType::DEVICE_TYPE_NONE || deviceType == DeviceType::DEVICE_TYPE_INVALID) {
            auto outputDevices = audioConnectedDevice_.GetAllOutputDevices();
            for (const auto &desc : outputDevices) {
                audioVolumeManager_.InitAudioZoneVolume(zoneId, desc);
            }
        } else {
            auto desc = GetDeviceDescriptor(zoneId, deviceType);
            CHECK_AND_RETURN_RET_LOG(desc != nullptr, SUCCESS, "desc is not null");
            audioVolumeManager_.InitAudioZoneVolume(zoneId, desc);
        }
    }
    return SUCCESS;
}

bool AudioZoneService::IsSystemVolumeProxyEnable(int32_t zoneId, DeviceType deviceType)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, false, "zone id %{public}d is not found", zoneId);
    return zone->IsVolumeProxyEnable(deviceType);
}

int32_t AudioZoneService::SetSystemVolumeLevel(int32_t zoneId, DeviceType deviceType, AudioVolumeType volumeType,
    const VolumeScale &volume, int32_t volumeFlag)
{
    AUDIO_INFO_LOG("zoneId: %{public}d, deviceType: %{public}d, volumeType: %{public}d, volumeLevel: %{public}d,"
        "volumeDegree: %{public}d, volumeFlag: %{public}d", zoneId, deviceType, volumeType, volume.VolumeLevel(),
        volume.VolumeDegree(), volumeFlag);
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, ERROR, "zone id %{public}d is not found", zoneId);
    CHECK_AND_RETURN_RET_LOG(zone->IsVolumeProxyEnable(deviceType), ERROR,
        "zone id %{public}d IsVolumeProxyEnable is false", zoneId);
    return zone->SetSystemVolumeLevel(deviceType, volumeType, volume, volumeFlag);
}

int32_t AudioZoneService::GetSystemVolumeLevel(int32_t zoneId, DeviceType deviceType, AudioVolumeType volumeType)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, ERROR, "zone id %{public}d is not found", zoneId);
    CHECK_AND_RETURN_RET_LOG(zone->IsVolumeProxyEnable(deviceType), ERROR,
        "zone id %{public}d IsVolumeProxyEnable is false", zoneId);
    return zone->GetSystemVolumeLevel(deviceType, volumeType);
}

int32_t AudioZoneService::GetSystemVolumeDegree(int32_t zoneId, DeviceType deviceType, AudioVolumeType volumeType)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, ERROR, "zone id %{public}d is not found", zoneId);
    CHECK_AND_RETURN_RET_LOG(zone->IsVolumeProxyEnable(deviceType), ERROR,
        "zone id %{public}d IsVolumeProxyEnable is false", zoneId);
    return zone->GetSystemVolumeDegree(deviceType, volumeType);
}

AudioZoneFocusList AudioZoneService::GetAudioInterruptForZone(int32_t zoneId, bool filterRemote)
{
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    AudioZoneFocusList interrupts;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_CALL_FUNC_RETURN_RET(CheckIsZoneValid(zoneId), interrupts,
            HILOG_COMM_ERROR("[GetAudioInterruptForZone]zone id %{public}d is not valid", zoneId));
        tmp = interruptService_;
    }
    CHECK_AND_CALL_FUNC_RETURN_RET(tmp != nullptr, interrupts,
        HILOG_COMM_ERROR("[GetAudioInterruptForZone]interruptService_ tmp is nullptr"));
    tmp->GetAudioFocusInfoList(zoneId, interrupts);
    CHECK_AND_RETURN_RET(filterRemote == true, interrupts);
    AudioZoneFocusFilter::GetInstance().FilterAudioInterrupt(AudioFocusFilterType::FILTER_REMOTE_FOCUS,
        interrupts, tmp);
    AUDIO_INFO_LOG("[RemoteFocus]remote focus size %{public}zu", interrupts.size());
    return interrupts;
}

bool AudioZoneService::CheckIsZoneValid(int32_t zoneId)
{
    if (zoneId < 0) {
        return false;
    }
    if (zoneId == 0) {
        return true;
    }
    return FindZone(zoneId) != nullptr;
}

bool AudioZoneService::CheckZoneExist(int32_t zoneId)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    return CheckIsZoneValid(zoneId);
}

AudioZoneFocusList AudioZoneService::GetAudioInterruptForZone(int32_t zoneId, const std::string &deviceTag)
{
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    AudioZoneFocusList interrupts;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_CALL_FUNC_RETURN_RET(CheckIsZoneValid(zoneId), interrupts,
            HILOG_COMM_ERROR("[GetAudioInterruptForZone]zone id %{public}d is not valid", zoneId));
        tmp = interruptService_;
    }
    CHECK_AND_CALL_FUNC_RETURN_RET(tmp != nullptr, interrupts,
        HILOG_COMM_ERROR("[GetAudioInterruptForZone]interruptService_ tmp is nullptr"));
    tmp->GetAudioFocusInfoList(zoneId, deviceTag, interrupts);
    return interrupts;
}

int32_t AudioZoneService::EnableAudioZoneInterruptReport(pid_t clientPid, int32_t zoneId,
    const std::string &deviceTag, bool enable)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    CHECK_AND_RETURN_RET_LOG(zoneClientManager_ != nullptr, ERROR,
        "zoneClientManager is nullptr");
    CHECK_AND_RETURN_RET_LOG(zoneClientManager_->IsRegisterAudioZoneClient(clientPid), ERROR,
        "no register client %{public}d", clientPid);

    return AudioZoneInterruptReporter::EnableInterruptReport(clientPid, zoneId, deviceTag, enable);
}

AudioInterruptResult AudioZoneService::ActivateAudioInterrupt(int32_t zoneId,
    const AudioInterrupt &audioInterrupt, bool isUpdatedAudioStrategy, bool isMediaPrivacyDevice)
    
{
    AudioInterruptResult result;
    result.retCode = ERROR;
    bool isRecord = audioInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID;
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        JUDGE_AND_INFO_LOG(zoneId != 0, "active interrupt of zone %{public}d", zoneId);
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(zoneClientManager_ != nullptr && interruptService_ != nullptr, result,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
                isRecord ? RECORD_INTERRUPT_START_NULL_POINTER : INTERRUPT_START_NULL_POINTER,
                "zoneClientManager or interruptService is nullptr", false),
            HILOG_COMM_ERROR("[ActivateAudioInterrupt]zoneClientManager or interruptService is nullptr"));
        CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(CheckIsZoneValid(zoneId), result,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
                isRecord ? RECORD_INTERRUPT_START_INVALID_PARAM : INTERRUPT_START_INVALID_PARAM,
                "zone id is not valid", false),
            HILOG_COMM_ERROR("[ActivateAudioInterrupt]zone id %{public}d is not valid", zoneId));
        tmp = interruptService_;
    }

    CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(tmp != nullptr, result,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
            isRecord ? RECORD_INTERRUPT_START_NULL_POINTER : INTERRUPT_START_NULL_POINTER,
            "interruptService_ tmp is nullptr", false),
        HILOG_COMM_ERROR("[ActivateAudioInterrupt]interruptService_ tmp is nullptr"));
    
    auto reporters = AudioZoneInterruptReporter::CreateReporter(zoneId,
        tmp, zoneClientManager_,
        AudioZoneInterruptReason::REMOTE_INJECT);
    result = tmp->ActivateAudioInterrupt(zoneId, audioInterrupt, isUpdatedAudioStrategy, isMediaPrivacyDevice);
    for (auto &report : reporters) {
        report->ReportInterrupt();
    }
    return result;
}

AudioInterruptResult AudioZoneService::DeactivateAudioInterrupt(int32_t zoneId,
    const AudioInterrupt &audioInterrupt, bool isRemoveFocusHis, bool isMediaPrivacyDevice)
{
    AudioInterruptResult result;
    result.retCode = ERROR;
    bool isRecord = audioInterrupt.audioFocusType.sourceType != SOURCE_TYPE_INVALID;
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        JUDGE_AND_INFO_LOG(zoneId != 0, "deactive interrupt of zone %{public}d", zoneId);
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(zoneClientManager_ != nullptr && interruptService_ != nullptr, result,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
                isRecord ? RECORD_INTERRUPT_STOP_NULL_POINTER : INTERRUPT_STOP_NULL_POINTER,
                "zoneClientManager or interruptService is nullptr", false),
            HILOG_COMM_ERROR("[DeactivateAudioInterrupt]zoneClientManager or interruptService is nullptr"));
        CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(CheckIsZoneValid(zoneId), result,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
                isRecord ? RECORD_INTERRUPT_STOP_INVALID_PARAM : INTERRUPT_STOP_INVALID_PARAM,
                "zone id is not valid", false),
            HILOG_COMM_ERROR("[DeactivateAudioInterrupt]zone id %{public}d is not valid", zoneId));
        tmp = interruptService_;
    }

    CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(tmp != nullptr, result,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(audioInterrupt.uid,
            isRecord ? RECORD_INTERRUPT_STOP_NULL_POINTER : INTERRUPT_STOP_NULL_POINTER,
            "interruptService_ tmp is nullptr", false),
        HILOG_COMM_ERROR("[DeactivateAudioInterrupt]interruptService_ tmp is nullptr"));
    auto reporters = AudioZoneInterruptReporter::CreateReporter(zoneId,
        tmp, zoneClientManager_,
        AudioZoneInterruptReason::REMOTE_INJECT);
    result = tmp->DeactivateAudioInterrupt(zoneId, audioInterrupt, isRemoveFocusHis, isMediaPrivacyDevice);
    for (auto &report : reporters) {
        report->ReportInterrupt();
    }
    return result;
}

std::vector<uint32_t> AudioZoneService::GetLocalFocusSessionIds(int32_t zoneId,
    const std::shared_ptr<AudioInterruptService> &interruptService)
{
    std::vector<uint32_t> localSessionIds = {};
    CHECK_AND_RETURN_RET(interruptService != nullptr, localSessionIds);
    AudioZoneFocusList focusList;
    interruptService->GetAudioFocusInfoList(zoneId, focusList);
    AudioZoneFocusFilter::GetInstance().FilterAudioInterrupt(AudioFocusFilterType::FILTER_LOCAL_FOCUS,
        focusList, interruptService);
    for (const auto &focus : focusList) {
        localSessionIds.emplace_back(focus.first.streamId);
    }
    return localSessionIds;
}

int32_t AudioZoneService::InjectInterruptToAudioZone(int32_t zoneId,
    const AudioZoneFocusList &interrupts)
{
    return InjectInterruptToAudioZone(zoneId, "", interrupts);
}

int32_t AudioZoneService::InjectInterruptToAudioZone(int32_t zoneId, const std::string &deviceTag,
    const AudioZoneFocusList &interrupts)
{
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        AUDIO_INFO_LOG("inject interrupt to zone %{public}d, device tag %{public}s",
            zoneId, deviceTag.c_str());
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_CALL_FUNC_RETURN_RET(zoneClientManager_ != nullptr && interruptService_ != nullptr, ERROR,
            HILOG_COMM_ERROR("[InjectInterruptToAudioZone]zoneClientManager or interruptService is nullptr"));
        CHECK_AND_CALL_FUNC_RETURN_RET(CheckIsZoneValid(zoneId), ERROR,
            HILOG_COMM_ERROR("[InjectInterruptToAudioZone]zone id %{public}d is not valid", zoneId));
        tmp = interruptService_;
    }
    
    CHECK_AND_CALL_FUNC_RETURN_RET(tmp != nullptr, ERROR,
        HILOG_COMM_ERROR("[InjectInterruptToAudioZone]interruptService_ tmp is nullptr"));
    auto reporters = AudioZoneInterruptReporter::CreateReporter(zoneId, tmp, zoneClientManager_,
        AudioZoneInterruptReason::REMOTE_INJECT, interrupts);
    int32_t ret;
    if (deviceTag.empty()) {
        std::vector<uint32_t> localSessionIds = {};
        if (zoneId == 0) {
            localSessionIds = GetLocalFocusSessionIds(zoneId, tmp);
        }
        ret = tmp->InjectInterruptToAudioZone(zoneId, interrupts, localSessionIds);
    } else {
        ret = tmp->InjectInterruptToAudioZone(zoneId, deviceTag, interrupts);
    }
    for (auto &report : reporters) {
        report->ReportInterrupt(deviceTag);
    }
    return ret;
}

int32_t AudioZoneService::PauseAudioFocusForExtAudioZone(const std::vector<int32_t> &zoneIds)
{
    CHECK_AND_RETURN_RET_LOG(interruptService_ != nullptr, ERROR, "interruptService_ is nullptr");
    return interruptService_->PauseAudioFocusForExtAudioZone(zoneIds);
}

int32_t AudioZoneService::ResumeAudioFocusForExtAudioZone(const std::vector<int32_t> &zoneIds)
{
    CHECK_AND_RETURN_RET_LOG(interruptService_ != nullptr, ERROR, "interruptService_ is nullptr");
    return interruptService_->ResumeAudioFocusForExtAudioZone(zoneIds);
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioZoneService::FetchOutputDevices(int32_t zoneId,
    StreamUsage streamUsage, int32_t clientUid, RouterType bypassType)
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> devices;
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, devices, "zone id %{public}d is not found", zoneId);
    auto res = zone->FetchOutputDevices(streamUsage, clientUid, bypassType);
    JUDGE_AND_INFO_LOG(!res.empty() && res.front() != nullptr, "fetch from zone %{public}d," \
        "usage:%{public}d, client:%{public}d router:%{public}d desc:%{public}s",
        zoneId, streamUsage, clientUid, bypassType, res.front()->GetName().c_str());
    return res;
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioZoneService::GetAllOutputDevices(int32_t zoneId)
{
    if (zoneId == 0) {
        return audioConnectedDevice_.GetAllOutputDevices();
    }
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, {}, "zone id %{public}d is not found", zoneId);

    return zone->GetAllOutputDevices();
}

#ifdef MULTI_USER_ZONE
std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioZoneService::FilterDevicesByVisibleMode(
    const std::vector<std::pair<int32_t, std::shared_ptr<AudioDeviceDescriptor>>> &zoneDevices,
    int32_t currentZoneId, bool isSystemService)
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result = {};
    for (const auto &[zoneId, device] : zoneDevices) {
        CHECK_AND_CONTINUE(device != nullptr);
        VisibleMode mode = device->visibleMode_;
        if (isSystemService) {
            result.emplace_back(device);
        } else {
            CHECK_AND_CONTINUE((zoneId == currentZoneId && mode == ZONE_VISIBLE) || mode == GLOBAL_VISIBLE);
            result.emplace_back(device);
        }
    }
    return result;
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioZoneService::FilterDevicesByUsage(
    AudioDeviceUsage usage, const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &descs)
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> devices;
    if (((usage & MEDIA_OUTPUT_DEVICES) != 0) || ((usage & CALL_OUTPUT_DEVICES) != 0)) {
        for (const auto &dev : descs) {
            CHECK_AND_CONTINUE_LOG(dev != nullptr, "dev is nullptr");
            CHECK_AND_CONTINUE(dev->deviceType_ == DEVICE_TYPE_SPEAKER);
            devices.push_back(std::make_shared<AudioDeviceDescriptor>(*dev));
        }
    }
    AudioDeviceManager::GetAudioDeviceManager().AddAvailableDevicesByUsageAndPrivacy(usage, descs, devices);
    return devices;
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioZoneService::GetAvailableDevices(
    AudioDeviceUsage usage, int32_t clientUid)
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> devices = {};
    auto globalDevices = AudioDeviceManager::GetAudioDeviceManager().GetAvailableDevicesByUsage(usage);

    int32_t zoneId = FindAudioZoneByUid(clientUid);
    bool isSystemService = PermissionUtil::VerifySystemPermission() && !PermissionUtil::VerifyIsSystemAppWithoutRoot();
    if (!isSystemService && zoneId == DEFAULT_ZONEID) {
        // Non-system service in the default zone returns global devices, excluding zone devices.
        return globalDevices;
    }

    // System service returns all devices (including zone devices);
    // Non-system service in the external zone is filtered by zone visibility.
    std::vector<std::pair<int32_t, std::shared_ptr<AudioDeviceDescriptor>>> tempDevices = {};
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> zoneDevices = {};
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        for (const auto &it : zoneMaps_) {
            CHECK_AND_CONTINUE(it.first > 0);
            auto devices = it.second->GetAvailableDevices();
            for (const auto &device : devices) {
                tempDevices.emplace_back(it.first, device);
            }
        }
    }
    zoneDevices = FilterDevicesByVisibleMode(tempDevices, zoneId, isSystemService);
    zoneDevices = FilterDevicesByUsage(usage, zoneDevices);

    if (isSystemService) {
        devices = globalDevices;
        for (const auto &zoneDevice : zoneDevices) {
            bool hasSameDevice = std::any_of(devices.begin(), devices.end(),
                [&zoneDevice](const std::shared_ptr<AudioDeviceDescriptor> &device) {
                    return device != nullptr && device->IsSameDeviceDescPtr(zoneDevice);
                });
            CHECK_AND_CONTINUE(!hasSameDevice);
            devices.push_back(zoneDevice);
        }
    } else {
        JUDGE_AND_WARNING_LOG(zoneDevices.empty(), "zoneDevices for usage %{public}d is empty", usage);
        devices = zoneDevices;
    }
    return devices;
}
#endif

std::shared_ptr<AudioDeviceDescriptor> AudioZoneService::FetchInputDevice(int32_t zoneId,
    SourceType sourceType, int32_t clientUid)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, nullptr, "zone id %{public}d is not found", zoneId);

    return zone->FetchInputDevice(sourceType, clientUid);
}

std::shared_ptr<AudioZone> AudioZoneService::FindZone(int32_t zoneId)
{
    auto it = zoneMaps_.find(zoneId);
    CHECK_AND_RETURN_RET_LOG(it != zoneMaps_.end(), nullptr, "zone id %{public}d is not found", zoneId);

    return zoneMaps_[zoneId];
}

const std::string AudioZoneService::GetZoneStringDescriptor(int32_t zoneId)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, "", "zone id %{public}d is not found", zoneId);

    return zone->GetStringDescriptor();
}

int32_t AudioZoneService::UpdateDeviceFromGlobalForAllZone(std::shared_ptr<AudioDeviceDescriptor> device)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    CHECK_AND_RETURN_RET_LOG(device != nullptr, ERROR, "device is nullptr!");
    for (const auto &it : zoneMaps_) {
        CHECK_AND_CONTINUE_LOG(it.second != nullptr, "zone id %{public}d is nullptr", it.first);
        int32_t res = it.second->UpdateDeviceDescriptor(device);
        if (res == SUCCESS) {
            AUDIO_INFO_LOG("zone id %{public}d enable device %{public}d success", it.first, device->deviceType_);
            return res;
        }
    }
    return ERROR;
}

bool AudioZoneService::UpdateDevicesListInfo(const std::shared_ptr<AudioDeviceDescriptor> &devDesc,
    DeviceInfoUpdateCommand updateCommand, AudioStreamDeviceChangeReasonExt &reason)
{
#ifdef MULTI_USER_ZONE
    AUDIO_INFO_LOG("update devices info for zone");
    auto zoneIds = FindAudioZoneByDeviceForExtZone(devDesc);
    CHECK_AND_RETURN_RET_LOG(!zoneIds.empty(), false, "zoneIds is empty");
    bool isStatusUpdated = false;
    for (auto zoneId : zoneIds) {
        isStatusUpdated = isStatusUpdated || UpdateDevicesListInfoForZone(zoneId, devDesc, updateCommand, reason);
    }
    return isStatusUpdated;
#else
    // Stream splitting also uses zones when multi-user zones are disabled.
    auto split = AudioStreamSplitManager::GetSplitStatus();
    CHECK_AND_RETURN_RET(split.splitDevice != nullptr, false);
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(split.zoneId);
    CHECK_AND_RETURN_RET(zone != nullptr, false);
    auto devices = zone->GetAllOutputDevices();
    bool isStatusUpdated = AudioPolicyUtils::GetInstance().UpdateDevicesListInfo(devices, devDesc,
        updateCommand, reason);
    CHECK_AND_RETURN_RET(updateCommand == ENABLE_UPDATE, isStatusUpdated);
    bool isDeviceInZone = std::any_of(devices.begin(), devices.end(), [&devDesc](const auto &device) {
        return device != nullptr && device->IsSameDeviceDesc(*devDesc);
    });
    CHECK_AND_RETURN_RET(isDeviceInZone, isStatusUpdated);
    int32_t ret = devDesc->isEnable_ ? zone->EnableDeviceDescriptor(devDesc) :
        zone->DisableDeviceDescriptor(devDesc);
    AUDIO_INFO_LOG("split zone %{public}d, deviceType %{public}d, enable %{public}d, ret %{public}d",
        split.zoneId, devDesc->deviceType_, devDesc->isEnable_, ret);
    return isStatusUpdated;
#endif
}

#ifdef MULTI_USER_ZONE
bool AudioZoneService::UpdateDevicesListInfoForZone(int32_t zoneId,
    const std::shared_ptr<AudioDeviceDescriptor> &devDesc,
    DeviceInfoUpdateCommand updateCommand, AudioStreamDeviceChangeReasonExt &reason)
{
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        auto zone = FindZone(zoneId);
        CHECK_AND_RETURN_RET_LOG(zone != nullptr, false, "zone %{public}d is nullptr", zoneId);
        bool isStatusUpdated = zone->UpdateDevicesListInfo(devDesc, updateCommand, reason);
        CHECK_AND_RETURN_RET(isStatusUpdated, false);
    }

    CHECK_AND_RETURN_RET(updateCommand == ENABLE_UPDATE && !devDesc->isEnable_, true);

    UnBindDeviceToAudioZone(zoneId, { devDesc }, false);
    CHECK_AND_RETURN_RET(GetAllOutputDevices(zoneId).empty(), true);
    std::thread([this, zoneId]() {
        AUDIO_INFO_LOG("empty output device, async release zone %{public}d", zoneId);
        ReleaseAudioZone(zoneId);
    }).detach();
    return true;
}
#endif

int32_t AudioZoneService::ClearAudioFocusBySessionID(const int32_t &sessionID)
{
    CHECK_AND_RETURN_RET_LOG(interruptService_ != nullptr, ERROR, "interruptService_ is nullptr");
    return interruptService_->ClearAudioFocusBySessionID(sessionID);
}

void AudioZoneService::ReleaseAudioZoneByClientPid(pid_t clientPid)
{
    int32_t zoneId;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        auto findZone = [&clientPid] (const std::pair<int32_t, std::shared_ptr<AudioZone>> &item) {
            CHECK_AND_RETURN_RET(item.second != nullptr, false);
            return item.second->GetClientPid() == clientPid;
        };

        auto itZone = std::find_if(zoneMaps_.begin(), zoneMaps_.end(), findZone);
        CHECK_AND_RETURN(itZone != zoneMaps_.end());
        zoneId = itZone->first;
    }

    AUDIO_INFO_LOG("client %{public}d died, release zone %{public}d", clientPid, zoneId);
    ReleaseAudioZone(zoneId);
}

bool AudioZoneService::CheckDeviceInAudioZone(AudioDeviceDescriptor device)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    for (auto &it : zoneMaps_) {
        if (it.second->CheckDeviceInZone(device)) {
            return true;
        }
    }
    return false;
}

bool AudioZoneService::HasVolumeControllableDeviceInAudioZone()
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    for (auto &it : zoneMaps_) {
        if (it.second->HasVolumeControllableDeviceInZone()) {
            return true;
        }
    }
    return false;
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioZoneService::GetZoneDevices()
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    for (auto &it : zoneMaps_) {
        CHECK_AND_CONTINUE(it.second != nullptr);
        auto descs = it.second->GetDevices();
        CHECK_AND_CONTINUE(!descs.empty());
        return descs;
    }
    return {};
}

std::vector<std::shared_ptr<AudioDeviceDescriptor>> AudioZoneService::GetDevicesFromZone(int32_t zoneId)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, {}, "zone id %{public}d is not found", zoneId);
    return zone->GetDevices();
}

std::shared_ptr<AudioDeviceDescriptor> AudioZoneService::GetDeviceDescriptor(DeviceType type, std::string networkId)
{
    std::lock_guard<std::mutex> lock(zoneMutex_);
    for (auto &it : zoneMaps_) {
        auto desc = it.second->GetDeviceDescriptor(type, networkId);
        CHECK_AND_CONTINUE(desc != nullptr);
        return desc;
    }
    return nullptr;
}

std::shared_ptr<AudioDeviceDescriptor> AudioZoneService::GetDeviceDescriptor(int32_t zoneId, DeviceType type)
{
    if (zoneId == 0) {
        return audioConnectedDevice_.GetConnectedDeviceByType(type);
    }
    std::lock_guard<std::mutex> lock(zoneMutex_);
    auto zone = FindZone(zoneId);
    CHECK_AND_RETURN_RET_LOG(zone != nullptr, nullptr, "zone id %{public}d is not found", zoneId);

    return zone->GetDeviceDescriptor(type);
}

AudioScene AudioZoneService::GetAudioSceneFromAllZones()
{
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        tmp = interruptService_;
    }
    CHECK_AND_RETURN_RET_LOG(tmp != nullptr, AUDIO_SCENE_DEFAULT, "interruptService_ tmp is nullptr");
    return tmp->GetHighestPriorityAudioSceneFromAllZones();
}

void AudioZoneService::UpdateContextForAudioZone(int32_t zoneId, const AudioZoneContext &context)
{
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);

        auto zone = FindZone(zoneId);
        if (zone != nullptr) {
            zone->UpdateContext(context);
            AUDIO_INFO_LOG("zoneId: %{public}d, supportType: %{public}d, userId: %{public}d", zoneId,
                context.supportType_, context.userId_);
        } else {
            AUDIO_ERR_LOG("zone id %{public}d is not found", zoneId);
        }
        tmp = interruptService_;
    }
    CHECK_AND_RETURN_LOG(tmp != nullptr, "interruptService_ tmp is nullptr");
    CHECK_AND_RETURN(zoneId != DEFAULT_ZONEID);
    tmp->UpdateContextForAudioZone(zoneId, context);
}

void AudioZoneService::NotifyStreamSilentChange(int32_t callerPid, uint32_t streamId)
{
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_RETURN_LOG(zoneClientManager_ != nullptr && interruptService_ != nullptr,
            "zoneClientManager or interruptService is nullptr");
        tmp = interruptService_;
    }
    CHECK_AND_RETURN_LOG(tmp != nullptr, "interruptService_ tmp is nullptr");

    int32_t zoneId = tmp->FindAudioZoneByStreamId(streamId);
    JUDGE_AND_INFO_LOG(zoneId != 0, "NotifyStreamSilentChange of zone %{public}d", zoneId);
    CHECK_AND_CALL_FUNC_RETURN(CheckIsZoneValid(zoneId),
        AUDIO_INFO_LOG("zone id %{public}d is not valid", zoneId));

    auto reporters = AudioZoneInterruptReporter::CreateReporter(zoneId,
        tmp, zoneClientManager_, AudioZoneInterruptReason::REMOTE_INJECT);
    if (tmp->NotifyStreamSilentChange(callerPid, streamId)) {
        for (auto &report : reporters) {
            report->ReportInterrupt();
        }
    }
}

AudioInterruptResult AudioZoneService::ActivateAudioSession(const int32_t zoneId, const int32_t callerPid,
    const AudioSessionStrategy &strategy, const bool isStandalone, const bool stateChangeCallbackFlag,
    int32_t callerUid, bool isMediaPrivacyDevice)
{
    AudioInterruptResult result;
    result.retCode = ERROR;
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        JUDGE_AND_INFO_LOG(zoneId != 0, "active audio session of zone %{public}d", zoneId);
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(zoneClientManager_ != nullptr && interruptService_ != nullptr, result,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(callerUid,
                SESSION_START_NULL_POINTER, "zoneClientManager or interruptService is nullptr", false),
            HILOG_COMM_ERROR("[ActivateAudioSession]zoneClientManager or interruptService is nullptr"));
        CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(CheckIsZoneValid(zoneId), result,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(callerUid,
                SESSION_START_INVALID_PARAM, "zone id is not valid", false),
            HILOG_COMM_ERROR("[ActivateAudioSession]zone id %{public}d is not valid", zoneId));
        tmp = interruptService_;
    }

    CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(tmp != nullptr, result,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(callerUid,
            SESSION_START_NULL_POINTER, "interruptService_ tmp is nullptr", false),
        HILOG_COMM_ERROR("[ActivateAudioSession]interruptService_ tmp is nullptr"));
    
    auto reporters = AudioZoneInterruptReporter::CreateReporter(zoneId,
        tmp, zoneClientManager_,
        AudioZoneInterruptReason::REMOTE_INJECT);
    result = tmp->ActivateAudioSession(zoneId, callerPid, strategy, isStandalone, stateChangeCallbackFlag, callerUid,
        isMediaPrivacyDevice);
    for (auto &report : reporters) {
        report->ReportInterrupt();
    }
    return result;
}

int32_t AudioZoneService::DeactivateAudioSession(int32_t zoneId, const int32_t callerPid,
    bool isMediaPrivacyDevice)
{
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        JUDGE_AND_INFO_LOG(zoneId != 0, "deactive audio session of zone %{public}d", zoneId);
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(zoneClientManager_ != nullptr && interruptService_ != nullptr, ERROR,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
                SESSION_STOP_NULL_POINTER, "zoneClientManager or interruptService is nullptr", false),
            HILOG_COMM_ERROR("[DeactivateAudioSession]zoneClientManager or interruptService is nullptr"));
        CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(CheckIsZoneValid(zoneId), ERROR,
            StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
                SESSION_STOP_INVALID_PARAM, "zone id is not valid", false),
            HILOG_COMM_ERROR("[DeactivateAudioSession]zone id %{public}d is not valid", zoneId));
        tmp = interruptService_;
    }

    CHECK_AND_CALL_FUNC_RETURN_RET_REPORT(tmp != nullptr, ERROR,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(IPCSkeleton::GetCallingAppUid(),
            SESSION_STOP_NULL_POINTER, "interruptService_ tmp is nullptr", false),
        HILOG_COMM_ERROR("[DeactivateAudioSession]interruptService_ tmp is nullptr"));
    
    auto reporters = AudioZoneInterruptReporter::CreateReporter(zoneId,
        tmp, zoneClientManager_,
        AudioZoneInterruptReason::REMOTE_INJECT);
    auto onFakeInterruptDeactivate = [reporters]() {
        for (auto &report : reporters) {
            report->ReportInterrupt();
        }
    };
    int32_t result = tmp->DeactivateAudioSession(zoneId, callerPid, onFakeInterruptDeactivate,
        isMediaPrivacyDevice);
    for (auto &report : reporters) {
        report->ReportInterrupt();
    }
    return result;
}

void AudioZoneService::OnSessionTimeout(const int32_t pid)
{
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_RETURN_LOG(zoneClientManager_ != nullptr && interruptService_ != nullptr,
            "zoneClientManager or interruptService is nullptr");
        tmp = interruptService_;
    }

    CHECK_AND_RETURN_LOG(tmp != nullptr, "interruptService_ tmp is nullptr");

    auto zoneIds = tmp->FindAudioZonesByPid(pid);
    AudioZoneInterruptReporter::ReporterVector reporters;
    for (auto zoneId : zoneIds) {
        CHECK_AND_CONTINUE(CheckIsZoneValid(zoneId));
        auto tempReporters = AudioZoneInterruptReporter::CreateReporter(zoneId,
            tmp, zoneClientManager_, AudioZoneInterruptReason::REMOTE_INJECT);
        reporters.insert(reporters.end(), tempReporters.begin(), tempReporters.end());
    }
    tmp->OnSessionTimeout(pid);
    for (auto &report : reporters) {
        report->ReportInterrupt();
    }
}

void AudioZoneService::UpdateZonePreferDeviceWhenDeviceConnect()
{
    std::shared_ptr<AudioZone> zonePtr = nullptr;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        CHECK_AND_RETURN_LOG(zoneMaps_.find(DEFAULT_ZONEID) != zoneMaps_.end() && zoneMaps_[DEFAULT_ZONEID] != nullptr,
            "default zone is nullptr");
        zonePtr = zoneMaps_[DEFAULT_ZONEID];
    }
    CHECK_AND_RETURN_LOG(zonePtr != nullptr, "default zone is nullptr");
    zonePtr->UpdatePreferDevice(AudioZoneChangeReason::NEW_DEVICE_AVAILABLE);
}

void AudioZoneService::StopAudioFocusBySessionIds(const int32_t zoneId,
    const std::vector<std::pair<uint32_t, int32_t>> &sessions)
{
    std::shared_ptr<AudioInterruptService> tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(zoneMutex_);
        tmp = interruptService_;
    }
    CHECK_AND_RETURN_LOG(tmp != nullptr, "interruptService_ tmp is nullptr");
    tmp->StopAudioFocusBySessionIds(zoneId, sessions);
}

void AudioZoneService::WriteZoneDeviceChange(const std::string &zoneName, bool isBind,
    const std::vector<std::shared_ptr<AudioDeviceDescriptor>> &devices)
{
    for (const auto &device : devices) {
        CHECK_AND_CONTINUE_LOG(device != nullptr, "device is nullptr");
        std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
            Media::MediaMonitor::AUDIO, Media::MediaMonitor::DEVICE_CHANGE,
            Media::MediaMonitor::BEHAVIOR_EVENT);
        bean->Add("DEVICETYPE", static_cast<int32_t>(device->deviceType_));
        bean->Add("NETWORKID", ConvertNetworkId(device->networkId_));
        bean->Add("ADDRESS", AudioPolicyUtils::GetInstance().GetEncryptAddr(device->macAddress_));
        bean->Add("ZONE_INFO", (isBind ? "bind device to zone " : "unbind device to zone ") + zoneName);
        Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
    }
}

void AudioZoneService::WriteZoneKeyChange(const std::string &zoneName, bool isBind, const AudioZoneBindKey &key)
{
    AudioStreamType streamType = AudioStreamCollector::GetAudioStreamCollector()
        .GetStreamTypeFromUsageContent(key.GetStream().streamUsage);
    std::shared_ptr<Media::MediaMonitor::EventBean> bean = std::make_shared<Media::MediaMonitor::EventBean>(
        Media::MediaMonitor::AUDIO, Media::MediaMonitor::STREAM_CHANGE,
        Media::MediaMonitor::BEHAVIOR_EVENT);
    bean->Add("UID", key.GetUid());
    bean->Add("STREAMTYPE", static_cast<int32_t>(streamType));
    bean->Add("STREAMID", static_cast<int32_t>(key.GetStreamId()));
    bean->Add("ZONE_INFO", (isBind ? "bind key to zone " : "unbind key to zone ") + zoneName);
    Media::MediaMonitor::MediaMonitorManager::GetInstance().WriteLogMsg(bean);
}
} // namespace AudioStandard
} // namespace OHOS
