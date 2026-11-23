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
#ifndef LOG_TAG
#define LOG_TAG "AudioPipeManager"
#endif

#include "audio_pipe_manager.h"

#include "audio_stream_split_manager.h"
#include "audio_utils.h"

#undef LOG_DOMAIN
#define LOG_DOMAIN 0xD002B84

namespace OHOS {
namespace AudioStandard {
bool AudioPipeManager::HasRunningSplitCallOfUid(int32_t uid)
{
    CHECK_AND_RETURN_RET(AudioStreamSplitManager::IsStreamSplitEnabled(), false);
    std::shared_lock<std::shared_mutex> pLock(pipeListLock_);
    for (auto &pipe : curPipeList_) {
        CHECK_AND_CONTINUE(pipe != nullptr);
        for (auto &streamDesc : pipe->streamDescriptors_) {
            CHECK_AND_CONTINUE(streamDesc != nullptr);
            if (!streamDesc->IsRunning()) {
                continue;
            }
            if (AudioStreamSplitManager::GetSplitType(streamDesc->rendererInfo_.streamUsage) != SplitType::CALL) {
                continue;
            }
            if (streamDesc->GetRealUid() != uid) {
                continue;
            }
            // The split marker lives on the device that the split route produced. It is the
            // only reliable evidence that this particular call actually runs on the split
            // path instead of the default route.
            auto device = streamDesc->GetMainNewDeviceDesc();
            CHECK_AND_CONTINUE(device != nullptr);
            CHECK_AND_RETURN_RET(device->isSplitDevice_, true);
        }
    }
    return false;
}

bool AudioPipeManager::HasRunningCallOfUid(int32_t uid)
{
    std::shared_lock<std::shared_mutex> pLock(pipeListLock_);
    for (auto &pipe : curPipeList_) {
        CHECK_AND_CONTINUE(pipe != nullptr);
        for (auto &streamDesc : pipe->streamDescriptors_) {
            CHECK_AND_CONTINUE(streamDesc != nullptr);
            if (!streamDesc->IsRunning()) {
                continue;
            }
            if (AudioStreamSplitManager::GetSplitType(streamDesc->rendererInfo_.streamUsage) != SplitType::CALL) {
                continue;
            }
            if (streamDesc->GetRealUid() == uid) {
                return true;
            }
        }
    }
    return false;
}

AudioPipeManager::OutputStreamDeviceMap AudioPipeManager::GetOutputStreamDeviceBySession()
{
    OutputStreamDeviceMap devices;
    std::shared_lock<std::shared_mutex> pLock(pipeListLock_);
    for (auto &pipe : curPipeList_) {
        CHECK_AND_CONTINUE(pipe != nullptr);
        CHECK_AND_CONTINUE(pipe->pipeRole_ == PIPE_ROLE_OUTPUT);
        for (auto &streamDesc : pipe->streamDescriptors_) {
            CHECK_AND_CONTINUE(streamDesc != nullptr);
            auto device = streamDesc->GetMainNewDeviceDesc();
            CHECK_AND_CONTINUE(device != nullptr && device->deviceType_ != DEVICE_TYPE_NONE);
            devices[streamDesc->sessionId_] = device;
        }
    }
    return devices;
}
} // namespace AudioStandard
} // namespace OHOS