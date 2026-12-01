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
#define LOG_TAG "AudioRemoteCallZoneService"

#include <set>
#include "audio_remote_call_zone_service.h"
#include "audio_log.h"
#include "audio_errors.h"
#include "audio_zone_service.h"
#include "audio_zone.h"
#include "audio_pipe_manager.h"
#include "audio_connected_device.h"

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B87
namespace OHOS {
namespace AudioStandard {

AudioRemoteCallZoneService &AudioRemoteCallZoneService::GetInstance()
{
    static AudioRemoteCallZoneService service;
    return service;
}

int32_t AudioRemoteCallZoneService::BindSelectedDevicesToZone(int32_t zoneId,
    std::shared_ptr<AudioDeviceDescriptor> device, int32_t uid, StreamUsage usage, uint32_t streamId)
{
    CHECK_AND_RETURN_RET_LOG(device != nullptr, ERR_NULL_POINTER, "device is nullptr");
    auto inputDevice = AudioConnectedDevice::GetInstance().GetConnectedDeviceByType(
        device->networkId_, DEVICE_TYPE_MIC);
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> devices = { device, inputDevice };
    for (const auto &dev : devices) {
        CHECK_AND_CONTINUE_LOG(dev != nullptr, "device is nullptr");
        CHECK_AND_RETURN_RET_LOG(dev->isSupportCommunicationSharing_, ERR_INVALID_PARAM, "not support remote call");
    }
    AUDIO_INFO_LOG("remote call zone %{public}d, device count: %{public}zu", zoneId, devices.size());
    auto &zoneService = AudioZoneService::GetInstance();
    int32_t ret = zoneService.BindDeviceToAudioZone(zoneId, devices);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "bind device failed");

    if (usage == STREAM_USAGE_VOICE_MODEM_COMMUNICATION) {
        ret = zoneService.AddStreamIdToAudioZone(zoneId, streamId);
    } else {
        std::set<AudioZoneStream> streams;
        streams.insert(AudioZoneStream(usage));
        AudioZoneStream recordStream(StreamUsage::STREAM_USAGE_INVALID, SOURCE_TYPE_VOICE_COMMUNICATION, false);
        streams.insert(recordStream);
        ret = zoneService.AddUidStreamsToAudioZone(zoneId, uid, streams);
    }
    AUDIO_INFO_LOG("bind streams ret: %{public}d, streamId: %{public}d, usage: %{public}d", ret, streamId, usage);
    return ret;
}

void AudioRemoteCallZoneService::UnBindSelectedDevicesFromZone(int32_t zoneId)
{
    auto &zoneService = AudioZoneService::GetInstance();
    zoneService.ClearAllKeysFromAudioZone(zoneId);
    auto devices = zoneService.GetDevicesFromZone(zoneId);
    CHECK_AND_RETURN(!devices.empty());
    zoneService.UnBindDeviceToAudioZone(zoneId, devices);
}


int32_t AudioRemoteCallZoneService::HandleDeviceSelection(const sptr<AudioRendererFilter> &audioRendererFilter,
    std::shared_ptr<AudioDeviceDescriptor> targetOutputDevice)
{
    std::lock_guard<std::mutex> lock(mutex_);
    CHECK_AND_RETURN_RET_LOG(audioRendererFilter != nullptr, ERR_NULL_POINTER, "audioRendererFilter is nullptr");
    StreamUsage usage = audioRendererFilter->rendererInfo.streamUsage;
    CHECK_AND_RETURN_RET(usage == STREAM_USAGE_VOICE_COMMUNICATION || usage == STREAM_USAGE_VIDEO_COMMUNICATION ||
        usage == STREAM_USAGE_VOICE_MODEM_COMMUNICATION, SUCCESS);
    auto &zoneService = AudioZoneService::GetInstance();
    int32_t remoteCallZoneId = zoneService.GetAudioZoneByName(REMOTE_CALL_ZONE_NAME);
    CHECK_AND_RETURN_RET(remoteCallZoneId > 0, SUCCESS);

    CHECK_AND_RETURN_RET_LOG(targetOutputDevice != nullptr, ERR_NULL_POINTER, "targetOutputDevice is nullptr");
    auto connectedDevice = AudioConnectedDevice::GetInstance().GetConnectedDeviceByType(
        targetOutputDevice->networkId_, targetOutputDevice->deviceType_, targetOutputDevice->macAddress_);
    CHECK_AND_RETURN_RET_LOG(connectedDevice != nullptr, ERR_NULL_POINTER, "connectedDevice is nullptr");

    uint32_t streamId = audioRendererFilter->streamId > 0 ?
        static_cast<uint32_t>(audioRendererFilter->streamId) : INVALID_STREAM_ID;
    RemoteCallZoneAction action = CheckNeedBind(remoteCallZoneId, audioRendererFilter->uid, usage, streamId,
        connectedDevice);
    CHECK_AND_RETURN_RET_LOG(action != REMOTE_CALL_ZONE_NOT_SUPPORT, ERR_NOT_SUPPORTED,
        "remote_call_zone has binding, switch not support");
    if (action == REMOTE_CALL_ZONE_NEED_BIND) {
        int32_t ret = BindSelectedDevicesToZone(remoteCallZoneId, connectedDevice, audioRendererFilter->uid,
            usage, streamId);
        CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "BindSelectedDevicesToZone failed");
        return SUCCESS_BUT_NOT_CONTINUE;
    } else if (action == REMOTE_CALL_ZONE_NEED_UNBIND) {
        UnBindSelectedDevicesFromZone(remoteCallZoneId);
    }
    return SUCCESS;
}

void AudioRemoteCallZoneService::RemoveStreamKeyFromZone(int32_t uid, StreamUsage usage, SourceType sourceType)
{
    auto &zoneService = AudioZoneService::GetInstance();
    int32_t remoteCallZoneId = zoneService.GetAudioZoneByName(REMOTE_CALL_ZONE_NAME);
    CHECK_AND_RETURN_LOG(remoteCallZoneId > 0, "remote_call_zone not found, no need remove");

    int32_t zoneId = zoneService.FindAudioZone(uid, usage, DEVICE_ROLE_NONE, INVALID_STREAM_ID, sourceType);
    if (zoneId == remoteCallZoneId) {
        std::set<AudioZoneStream> streams;
        streams.insert(AudioZoneStream(usage, sourceType, sourceType == SOURCE_TYPE_INVALID));
        zoneService.RemoveUidStreamsFromAudioZone(zoneId, uid, streams);
    }

    CHECK_AND_RETURN_LOG(!zoneService.HasActiveStreamsInZone(remoteCallZoneId),
        "zone %{public}d still has active stream, skip", remoteCallZoneId);
    auto devices = zoneService.GetDevicesFromZone(remoteCallZoneId);
    CHECK_AND_RETURN(!devices.empty());
    zoneService.UnBindDeviceToAudioZone(remoteCallZoneId, devices);
}

RemoteCallZoneAction AudioRemoteCallZoneService::CheckNeedBind(int32_t remoteCallZoneId, int32_t uid,
    StreamUsage &usage, uint32_t &streamId, std::shared_ptr<AudioDeviceDescriptor> currentDevice)
{
    auto &zoneService = AudioZoneService::GetInstance();
    auto pipeManager = AudioPipeManager::GetPipeManager();
    CHECK_AND_RETURN_RET_LOG(pipeManager != nullptr, REMOTE_CALL_ZONE_NO_ACTION, "pipeManager is nullptr");
    if (streamId == INVALID_STREAM_ID &&
        (usage == STREAM_USAGE_UNKNOWN || usage == STREAM_USAGE_VOICE_MODEM_COMMUNICATION)) {
        auto modemMap = pipeManager->GetModemCommunicationMap();
        for (const auto &modem : modemMap) {
            CHECK_AND_CONTINUE_LOG(modem.second != nullptr, "modem stream is nullptr");
            streamId = modem.first;
            usage = STREAM_USAGE_VOICE_MODEM_COMMUNICATION;
            break;
        }
    }

    bool isDeviceSupport = currentDevice != nullptr && currentDevice->isSupportCommunicationSharing_;
    bool zoneHasBinding = zoneService.HasActiveStreamsInZone(remoteCallZoneId);
    if (isDeviceSupport) {
        return zoneHasBinding ? REMOTE_CALL_ZONE_NOT_SUPPORT : REMOTE_CALL_ZONE_NEED_BIND;
    } else {
        int32_t zoneId = zoneService.FindAudioZone(uid, usage, DEVICE_ROLE_NONE, streamId);
        return zoneId == remoteCallZoneId ? REMOTE_CALL_ZONE_NEED_UNBIND : REMOTE_CALL_ZONE_NO_ACTION;
    }
}
} // namespace AudioStandard
} // namespace OHOS
