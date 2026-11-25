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

#include "source/i_audio_capture_source.h"

#include <unordered_map>
#include "audio_hdi_log.h"
#include "audio_errors.h"
#include "audio_bundle_manager.h"

namespace OHOS {
namespace AudioStandard {

static const std::unordered_map<uint32_t, AudioChannelLayout> DEFAULT_CAPTURE_CHANNEL_LAYOUT_MAP = {
    {AudioChannel::MONO, AudioChannelLayout::CH_LAYOUT_MONO},
    {AudioChannel::STEREO, AudioChannelLayout::CH_LAYOUT_STEREO},
    {AudioChannel::CHANNEL_4, AudioChannelLayout::CH_LAYOUT_QUAD},
    {AudioChannel::CHANNEL_6, AudioChannelLayout::CH_LAYOUT_5POINT1},
    {AudioChannel::CHANNEL_8, AudioChannelLayout::CH_LAYOUT_7POINT1},
    {AudioChannel::CHANNEL_10, AudioChannelLayout::CH_LAYOUT_7POINT1POINT2},
    {AudioChannel::CHANNEL_12, AudioChannelLayout::CH_LAYOUT_7POINT1POINT4},
    {AudioChannel::CHANNEL_16, AudioChannelLayout::CH_LAYOUT_9POINT1POINT6},
};

AudioChannelLayout GetDefaultCaptureChannelLayout(uint32_t channelCount)
{
    auto iter = DEFAULT_CAPTURE_CHANNEL_LAYOUT_MAP.find(channelCount);
    if (iter != DEFAULT_CAPTURE_CHANNEL_LAYOUT_MAP.end()) {
        return iter->second;
    }
    return AudioChannelLayout::CH_LAYOUT_STEREO;
}

void IAudioCaptureSource::RegistCallback(uint32_t type, IAudioSourceCallback *callback)
{
    callback_.RegistCallback(type, callback);
}

void IAudioCaptureSource::RegistCallback(uint32_t type, std::shared_ptr<IAudioSourceCallback> callback)
{
    callback_.RegistCallback(type, callback);
}

void IAudioCaptureSource::NotifyStreamChangeToSource(StreamChangeType change,
    uint32_t streamId, SourceType source, CapturerState state, uint32_t appUid, bool mute, bool mixWithWakeUp)
{
    ChangePipeStream(change, streamId, source, state, mute, appUid, mixWithWakeUp);
}

std::shared_ptr<AudioInputPipeInfo> IAudioCaptureSource::GetInputPipeInfo()
{
    std::lock_guard<std::mutex> lock(pipeLock_);
    CHECK_AND_RETURN_RET(pipeInfo_ != nullptr, nullptr);
    auto copyPipe = std::make_shared<AudioInputPipeInfo>(*pipeInfo_);
    return copyPipe;
}

void IAudioCaptureSource::InitPipeInfo(uint32_t id, HdiAdapterType adapter, uint32_t routeFlag,
    std::vector<DeviceType> devices)
{
    std::lock_guard<std::mutex> lock(pipeLock_);
    pipeInfo_ = std::make_shared<AudioInputPipeInfo>(id, adapter, routeFlag);
    pipeInfo_->SetStatus(PIPE_STATUS_OPEN);
    pipeInfo_->SetDevices(devices);

    auto copyPipe = std::make_shared<AudioInputPipeInfo>(*pipeInfo_);
    callback_.OnInputPipeChange(PIPE_CHANGE_TYPE_PIPE_STATUS, copyPipe);
}

void IAudioCaptureSource::ChangePipeStatus(AudioPipeStatus state)
{
    std::lock_guard<std::mutex> lock(pipeLock_);
    CHECK_AND_RETURN_LOG(pipeInfo_ != nullptr, "pipe info not inited");
    pipeInfo_->SetStatus(state);

    auto copyPipe = std::make_shared<AudioInputPipeInfo>(*pipeInfo_);
    callback_.OnInputPipeChange(PIPE_CHANGE_TYPE_PIPE_STATUS, copyPipe);
}

void IAudioCaptureSource::ChangePipeDevice(const std::vector<DeviceType> &devices)
{
    std::lock_guard<std::mutex> lock(pipeLock_);
    CHECK_AND_RETURN_LOG(pipeInfo_ != nullptr, "pipe info not inited");
    pipeInfo_->SetDevices(devices);

    auto copyPipe = std::make_shared<AudioInputPipeInfo>(*pipeInfo_);
    callback_.OnInputPipeChange(PIPE_CHANGE_TYPE_PIPE_DEVICE, copyPipe);
}

void IAudioCaptureSource::ChangePipeStream(StreamChangeType change,
    uint32_t streamId, SourceType source, CapturerState state, bool mute, uint32_t appUid, bool mixWithWakeUp)
{
    std::lock_guard<std::mutex> lock(pipeLock_);
    CHECK_AND_RETURN_LOG(pipeInfo_ != nullptr, "pipe info not inited");

    std::string bundleName = "";
    switch (change) {
        case STREAM_CHANGE_TYPE_ADD:
            bundleName = AudioBundleManager::GetBundleNameFromUid(appUid);
            pipeInfo_->AddStream(streamId, source, state, appUid, bundleName, mute, mixWithWakeUp);
            break;
        case STREAM_CHANGE_TYPE_REMOVE:
            pipeInfo_->RemoveStream(streamId);
            break;
        case STREAM_CHANGE_TYPE_REMOVE_ALL:
            pipeInfo_->RemoveAllStreams();
            break;
        case STREAM_CHANGE_TYPE_STATE_CHANGE:
            pipeInfo_->UpdateStream(streamId, state, mute);
            break;
        default:
            return;
    }

    auto copyPipe = std::make_shared<AudioInputPipeInfo>(*pipeInfo_);
    callback_.OnInputPipeChange(PIPE_CHANGE_TYPE_PIPE_STREAM, copyPipe);
}

void IAudioCaptureSource::DeinitPipeInfo()
{
    std::lock_guard<std::mutex> lock(pipeLock_);
    CHECK_AND_RETURN_LOG(pipeInfo_ != nullptr, "pipe info not inited");
    pipeInfo_->RemoveAllStreams();
    pipeInfo_->SetStatus(PIPE_STATUS_CLOSE);

    auto copyPipe = std::make_shared<AudioInputPipeInfo>(*pipeInfo_);
    callback_.OnInputPipeChange(PIPE_CHANGE_TYPE_PIPE_STATUS, copyPipe);

    // clear pipe for get func
    pipeInfo_ = nullptr;
}
} // namespace AudioStandard
} // namespace OHOS
