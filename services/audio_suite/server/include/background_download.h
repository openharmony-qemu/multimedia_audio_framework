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

#ifndef DOWNLOAD_CONDITION_MONITOR_H
#define DOWNLOAD_CONDITION_MONITOR_H

#include <string>
#include <memory>
#include <mutex>
#include <functional>
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "common_event_manager.h"
#include "common_event_subscriber.h"

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

struct DownloadConditionConfig {
    bool requireWifi = true;
    bool requireCharging = true;
    bool requireBatteryLevel = true;
    bool requireScreenLocked = true;
};

struct DownloadTask {
    int32_t retryCount = 0;
    bool downloading = false;
};

class BackgroundDownload {
public:
    BackgroundDownload() = default;
    ~BackgroundDownload();

    void SetDownloadCallback(std::function<int32_t(const std::string&)> downloadFunction);
    void AddDownloadTask(const std::string& featureName);
    void RemoveDownloadTask(const std::string& featureName);
    void LoadDownloadTasks(bool processNow = true);
    void SaveDownloadTasks();
    bool IsDownloadConditionMet(const std::string& featureName);

private:
    class EventSubscriber : public EventFwk::CommonEventSubscriber {
    public:
        EventSubscriber(BackgroundDownload& monitor, const EventFwk::CommonEventSubscribeInfo& subscribeInfo);
        void OnReceiveEvent(const EventFwk::CommonEventData& data) override;

    private:
        BackgroundDownload& monitor_;
    };

    // task processing
    void ProcessDownloadTasks();
    std::vector<std::pair<std::string, int32_t>> CollectReadyTasks(
        std::function<int32_t(const std::string&)>& outCallback);
    void ExecuteTaskDownloads(const std::vector<std::pair<std::string, int32_t>>& tasks,
        const std::function<int32_t(const std::string&)>& callback);

    // event subscription
    void SubscribeDownloadConditionEvent();
    void UnsubscribeDownloadConditionEvent();

    // persistence
    void SaveTasks();
    void ParseTasks(const std::string& taskList);
    std::string SerializeTasks();
    void ClearDownloadRestoreMark();
    std::string BuildXmlContent(const std::string& value);
    std::string ReadDownloadTasksFromFile();
    void UpdateDownloadRestoreMark();
    bool WriteDownloadTasksToFile(const std::string& taskList);

    // condition check
    DownloadConditionConfig GetDownloadConditionConfig(const std::string& featureName);
    bool IsWifiConnected();
    bool IsCharging();
    bool IsBatteryLevelMet();
    bool IsScreenLocked();

    std::mutex mutex_;
    std::unordered_map<std::string, DownloadTask> downloadTaskMap_;
    std::shared_ptr<EventSubscriber> subscriber_ = nullptr;
    std::function<int32_t(const std::string&)> downloadCallback_ = nullptr;
};

} // namespace AudioSuite
} // namespace AudioStandard
} // namespace OHOS

#endif
