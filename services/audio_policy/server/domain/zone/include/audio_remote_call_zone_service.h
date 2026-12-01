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

#ifndef ST_AUDIO_REMOTE_CALL_ZONE_SERVICE_H
#define ST_AUDIO_REMOTE_CALL_ZONE_SERVICE_H

#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include "audio_device_descriptor.h"
#include "audio_info.h"
#include "audio_stream_types.h"

namespace OHOS {
namespace AudioStandard {

const std::string REMOTE_CALL_ZONE_NAME = "remote_call_zone";

enum RemoteCallZoneAction {
    REMOTE_CALL_ZONE_NO_ACTION,
    REMOTE_CALL_ZONE_NEED_BIND,
    REMOTE_CALL_ZONE_NEED_UNBIND,
    REMOTE_CALL_ZONE_NOT_SUPPORT,
};

class AudioRemoteCallZoneService {
public:
    static AudioRemoteCallZoneService &GetInstance();

    int32_t BindSelectedDevicesToZone(int32_t zoneId, std::shared_ptr<AudioDeviceDescriptor> device, int32_t uid,
        StreamUsage usage, uint32_t streamId);
    void UnBindSelectedDevicesFromZone(int32_t zoneId);
    int32_t HandleDeviceSelection(const sptr<AudioRendererFilter> &audioRendererFilter,
        std::shared_ptr<AudioDeviceDescriptor> targetOutputDevice);
    void RemoveStreamKeyFromZone(int32_t uid, StreamUsage usage, SourceType sourceType);

private:
    RemoteCallZoneAction CheckNeedBind(int32_t remoteCallZoneId, int32_t uid, StreamUsage &usage, uint32_t &streamId,
        std::shared_ptr<AudioDeviceDescriptor> currentDevice);
    AudioRemoteCallZoneService() = default;
    ~AudioRemoteCallZoneService() = default;

    std::mutex mutex_;
};

} // namespace AudioStandard
} // namespace OHOS

#endif // ST_AUDIO_REMOTE_CALL_ZONE_SERVICE_H
