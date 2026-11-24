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
#ifndef AUDIO_CAPTURER_TYPES_H
#define AUDIO_CAPTURER_TYPES_H

#ifdef __MUSL__
#include <stdint.h>
#endif // __MUSL__

#include <cmath>
#include <limits>
#include <string>
#include <vector>
#include <array>
#include <unistd.h>
#include <unordered_map>
#include <parcel.h>
#include <audio_source_type.h>
#include <audio_device_info.h>
#include "audio_pipe_types.h"
#include <audio_interrupt_info.h>
#include <audio_session_info.h>
#include <audio_stream_info.h>
#include <audio_asr.h>
#include "audio_shared_memory.h"

namespace OHOS {
namespace AudioStandard {
enum AudioWakeupStageCode {
    STAGE_FWK_CREATE_ENTER  = 0x0100,    /* fwk stage start */
    STAGE_FWK_CREATE_EXIT   = 0x015F,
    STAGE_FWK_START_ENTER   = 0x0160,
    STAGE_FWK_START_EXIT    = 0x01AF,
    STAGE_FWK_STOP_EXIT     = 0x01B0,
    STAGE_SERVER_CREATE_EXIT = 0x01B1,
    STAGE_SERVER_START_EXIT = 0x01B2,
    STAGE_SERVER_READ_OVERFLOW = 0x01B3,
    STAGE_SERVER_STOP_EXIT  = 0x01B4,
    STAGE_FWK_END           = 0x01FF,    /* framework/server stage range end */
};

enum AudioWakeupErrorCode {
    WAKEUP_TRACK_FWK_NO_ERROR = 0x1000,
    WAKEUP_TRACK_FWK_CREATE_ERROR = 0x1001,
    WAKEUP_TRACK_FWK_START_ERROR = 0x1002,
    WAKEUP_TRACK_FWK_STOP_ERROR = 0x1003,
    WAKEUP_TRACK_SERVER_CREATE_STREAM_ERROR = 0x1004,
    WAKEUP_TRACK_SERVER_BUFFER_ERROR = 0x1005,
    WAKEUP_TRACK_SERVER_START_ERROR = 0x1006,
    WAKEUP_TRACK_SERVER_OVERFLOW = 0x1007,
    WAKEUP_TRACK_SERVER_STOP_ERROR = 0x1008
};

enum AudioWakeupResult {
    WAKEUP_RESULT_DEFAULT,
    WAKEUP_RESULT_SUCC,
    WAKEUP_RESULT_FAIL
};

struct AudioWakeupTrackInfo : public Parcelable  {
    enum AudioWakeupStageCode stage;
    enum AudioWakeupResult result;
    enum AudioWakeupErrorCode errCode;

    bool Marshalling(Parcel &parcel) const override
    {
        return parcel.WriteInt32(stage) &&
               parcel.WriteInt32(result) &&
               parcel.WriteInt32(errCode);
    }

    static AudioWakeupTrackInfo *Unmarshalling(Parcel &parcel)
    {
        auto audioWakeupTrackInfo = new(std::nothrow) AudioWakeupTrackInfo();
        if (audioWakeupTrackInfo == nullptr) {
            return nullptr;
        }

        audioWakeupTrackInfo->stage = static_cast<AudioWakeupStageCode>(parcel.ReadInt32());
        audioWakeupTrackInfo->result = static_cast<AudioWakeupResult>(parcel.ReadInt32());
        audioWakeupTrackInfo->errCode = static_cast<AudioWakeupErrorCode>(parcel.ReadInt32());
        return audioWakeupTrackInfo;
    }
};

class AncoCapturerInfo : public Parcelable {
public:
    AncoCapturerInfo() = default;
    ~AncoCapturerInfo() = default;

    bool Marshalling(Parcel &parcel) const override
    {
        return parcel.WriteInt32(uid_) &&
            parcel.WriteString(packageName_) &&
            parcel.WriteBool(isTrust_);
    }

    static AncoCapturerInfo *Unmarshalling(Parcel &parcel)
    {
        auto info = new(std::nothrow) AncoCapturerInfo();
        if (info == nullptr) {
            return nullptr;
        }
        info->uid_ = parcel.ReadInt32();
        info->packageName_ = parcel.ReadString();
        info->isTrust_ = parcel.ReadBool();
        return info;
    }

    void SetUid(int32_t uid)
    {
        uid_ = uid;
    }

    int32_t GetUid() const
    {
        return uid_;
    }

    void SetPackageName(const std::string &packageName)
    {
        packageName_ = packageName;
    }

    std::string GetPackageName() const
    {
        return packageName_;
    }

    void SetIsTrust(bool isTrust)
    {
        isTrust_ = isTrust;
    }

    bool GetIsTrust() const
    {
        return isTrust_;
    }

private:
    int32_t uid_ = 0;
    std::string packageName_ = "";
    bool isTrust_ = false;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // AUDIO_CAPTURER_TYPES_H
