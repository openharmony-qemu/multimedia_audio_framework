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
#define LOG_TAG "background_download"
#endif

#include "background_download.h"
#include "audio_errors.h"
#include "audio_suite_log.h"
#include "audio_utils.h"
#include "audio_xml_parser.h"
#include "common_event_support.h"
#include <libxml/tree.h>
#include <unistd.h>
#include <cinttypes>
#include <fcntl.h>
#include <cstdlib>
#include <cstdio>
#include <sys/stat.h>
#include <sstream>

#if !defined(AUDIOSUITE_SA_UT) && defined(AUDIO_SUITE_ROM_DOWNLOAD_NET_MANAGER)
#include "net_conn_client.h"
#endif

#if !defined(AUDIOSUITE_SA_UT) && defined(AUDIO_SUITE_ROM_DOWNLOAD_BATTERY_MANAGER)
#include "battery_info.h"
#include "battery_srv_client.h"
#endif

#if !defined(AUDIOSUITE_SA_UT) && defined(AUDIO_SUITE_ROM_DOWNLOAD_SCREENLOCK_MANAGER)
#include "screenlock_manager.h"
#endif

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

#if !defined(AUDIOSUITE_SA_UT) && defined(AUDIO_SUITE_ROM_DOWNLOAD_BATTERY_MANAGER)
static constexpr uint32_t BACKGROUND_DOWNLOAD_BATTERY_LEVEL = 50;
#endif

static constexpr int32_t MAX_XML_CONTENT_SIZE = 2048;
static constexpr int32_t MAX_RETRY_COUNT = 3;

static const std::string DOWNLOAD_STATUS_PARA_KEY = "persist.multimedia.audiosuite.download";
static const std::string DOWNLOAD_STATUS_PARA_KEY_WIFI = "persist.multimedia.audiosuite.download.wifi";
static const std::string XML_KEY_PENDING_TASKS = "audiosuite.pending_tasks";
static const std::string PERSISTENT_FILE_PATH =
    "/data/service/el2/public/audio_suite/download_pending_tasks.xml";

BackgroundDownload::EventSubscriber::EventSubscriber(BackgroundDownload& monitor,
    const EventFwk::CommonEventSubscribeInfo& subscribeInfo)
    : EventFwk::CommonEventSubscriber(subscribeInfo), monitor_(monitor)
{
}

void BackgroundDownload::EventSubscriber::OnReceiveEvent(const EventFwk::CommonEventData& data)
{
    AUDIO_INFO_LOG("Condition event received: action=%{public}s, code=%{public}d, data=%{public}s",
        data.GetWant().GetAction().c_str(), data.GetCode(), data.GetData().c_str());
    monitor_.ProcessDownloadTasks();
}

BackgroundDownload::~BackgroundDownload()
{
    std::lock_guard<std::mutex> lock(mutex_);
    downloadTaskMap_.clear();
    UnsubscribeDownloadConditionEvent();
}

void BackgroundDownload::SetDownloadCallback(std::function<int32_t(const std::string&)> downloadFunction)
{
    std::lock_guard<std::mutex> lock(mutex_);
    downloadCallback_ = downloadFunction;
}

void BackgroundDownload::SubscribeDownloadConditionEvent()
{
    CHECK_AND_RETURN_LOG(subscriber_ == nullptr && !downloadTaskMap_.empty(),
        "Skip subscribe: already subscribed or no download tasks");

    EventFwk::MatchingSkills matchingSkills;
    matchingSkills.AddEvent(EventFwk::CommonEventSupport::COMMON_EVENT_WIFI_CONN_STATE);
    matchingSkills.AddEvent(EventFwk::CommonEventSupport::COMMON_EVENT_BATTERY_CHANGED);
    matchingSkills.AddEvent(EventFwk::CommonEventSupport::COMMON_EVENT_CHARGING);
    matchingSkills.AddEvent(EventFwk::CommonEventSupport::COMMON_EVENT_SCREEN_LOCKED);

    EventFwk::CommonEventSubscribeInfo subscribeInfo(matchingSkills);

    subscriber_ = std::make_shared<EventSubscriber>(*this, subscribeInfo);
    if (!EventFwk::CommonEventManager::SubscribeCommonEvent(subscriber_)) {
        subscriber_ = nullptr;
        AUDIO_ERR_LOG("Failed to subscribe condition events: wifi/battery/charging/screenlock");
        return;
    }

    AUDIO_INFO_LOG("Condition events subscribed");
}

void BackgroundDownload::UnsubscribeDownloadConditionEvent()
{
    CHECK_AND_RETURN_LOG(subscriber_ != nullptr && downloadTaskMap_.empty(),
        "Skip unsubscribe: no subscriber or download tasks exist");
    auto subscriber = std::move(subscriber_);
    subscriber_ = nullptr;
    EventFwk::CommonEventManager::UnSubscribeCommonEvent(subscriber);
    AUDIO_INFO_LOG("Condition events unsubscribed, all tasks done");
}

void BackgroundDownload::ProcessDownloadTasks()
{
    std::function<int32_t(const std::string&)> callback;
    auto readyTasks = CollectReadyTasks(callback);
    if (readyTasks.empty()) {
        return;
    }

    ExecuteTaskDownloads(readyTasks, callback);

    std::lock_guard<std::mutex> lock(mutex_);
    SaveTasks();
}

std::vector<std::pair<std::string, int32_t>> BackgroundDownload::CollectReadyTasks(
    std::function<int32_t(const std::string&)>& outCallback)
{
    std::vector<std::pair<std::string, int32_t>> ready;
    std::lock_guard<std::mutex> lock(mutex_);
    CHECK_AND_RETURN_RET_LOG(!downloadTaskMap_.empty() && downloadCallback_ != nullptr, ready,
                             "No download tasks or callback null");
    AUDIO_INFO_LOG("Collecting ready tasks");
    outCallback = downloadCallback_;
    for (auto& [name, task] : downloadTaskMap_) {
        if (task.downloading) {
            continue;
        }
        if (!IsDownloadConditionMet(name)) {
            continue;
        }
        ready.emplace_back(name, task.retryCount);
        task.downloading = true;
    }
    return ready;
}

void BackgroundDownload::ExecuteTaskDownloads(const std::vector<std::pair<std::string, int32_t>>& tasks,
    const std::function<int32_t(const std::string&)>& callback)
{
    for (const auto& [featureName, retryCount] : tasks) {
        int32_t ret = callback(featureName);
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = downloadTaskMap_.find(featureName);
        if (it == downloadTaskMap_.end()) {
            AUDIO_INFO_LOG("Task %{public}s cancelled, discard result", featureName.c_str());
            continue;
        }
        if (ret == SUCCESS) {
            downloadTaskMap_.erase(it);
            AUDIO_INFO_LOG("Task %{public}s download submitted", featureName.c_str());
            continue;
        }
        AUDIO_ERR_LOG("Task %{public}s download failed, ret=%{public}d", featureName.c_str(), ret);
        int32_t newRetry = retryCount + 1;
        if (newRetry >= MAX_RETRY_COUNT) {
            downloadTaskMap_.erase(it);
            AUDIO_ERR_LOG("Task %{public}s exceeded max retry %{public}d, discard",
                featureName.c_str(), MAX_RETRY_COUNT);
        } else {
            it->second.retryCount = newRetry;
            it->second.downloading = false;
        }
    }
}

bool BackgroundDownload::IsDownloadConditionMet(const std::string& featureName)
{
    const auto& config = GetDownloadConditionConfig(featureName);
    bool met = true;
    if (config.requireWifi) {
        met = met && IsWifiConnected();
    }
    if (config.requireCharging) {
        met = met && IsCharging();
    }
    if (config.requireBatteryLevel) {
        met = met && IsBatteryLevelMet();
    }
    if (config.requireScreenLocked) {
        met = met && IsScreenLocked();
    }
    return met;
}

DownloadConditionConfig BackgroundDownload::GetDownloadConditionConfig(const std::string& featureName)
{
    static const DownloadConditionConfig defaultConfig;
    static const std::unordered_map<std::string, DownloadConditionConfig> featureConfigs = {
        {"AudioSourceSeparationAlgoRes", DownloadConditionConfig {true, false, false, false}},
        {"RecordDefinition", DownloadConditionConfig {true, false, false, false}},
    };
    auto it = featureConfigs.find(featureName);
    if (it != featureConfigs.end()) {
        return it->second;
    }
    return defaultConfig;
}

bool BackgroundDownload::IsWifiConnected()
{
#if !defined(AUDIOSUITE_SA_UT) && defined(AUDIO_SUITE_ROM_DOWNLOAD_NET_MANAGER)
    NetManagerStandard::NetHandle handle;
    int32_t ret = NetManagerStandard::NetConnClient::GetInstance().GetDefaultNet(handle);
    CHECK_AND_RETURN_RET_LOG(ret == 0, false, "GetDefaultNet failed, ret:%{public}d", ret);
    NetManagerStandard::NetAllCapabilities netAllCap;
    int32_t capRet = NetManagerStandard::NetConnClient::GetInstance().GetNetCapabilities(handle, netAllCap);
    CHECK_AND_RETURN_RET_LOG(capRet == 0, false, "GetNetCapabilities failed, ret:%{public}d", capRet);
    const std::set<NetManagerStandard::NetBearType> &types = netAllCap.bearerTypes_;
    return types.count(NetManagerStandard::BEARER_WIFI);
#else
    return true;
#endif
}

bool BackgroundDownload::IsCharging()
{
#if !defined(AUDIOSUITE_SA_UT) && defined(AUDIO_SUITE_ROM_DOWNLOAD_BATTERY_MANAGER)
    auto &batteryService = OHOS::PowerMgr::BatterySrvClient::GetInstance();
    PowerMgr::BatteryChargeState chargeState = batteryService.GetChargingStatus();
    return chargeState == PowerMgr::BatteryChargeState::CHARGE_STATE_ENABLE ||
           chargeState == PowerMgr::BatteryChargeState::CHARGE_STATE_FULL;
#else
    return true;
#endif
}

bool BackgroundDownload::IsBatteryLevelMet()
{
#if !defined(AUDIOSUITE_SA_UT) && defined(AUDIO_SUITE_ROM_DOWNLOAD_BATTERY_MANAGER)
    auto &batteryService = OHOS::PowerMgr::BatterySrvClient::GetInstance();
    int32_t capacity = batteryService.GetCapacity();
    CHECK_AND_RETURN_RET_LOG(capacity >= 0, false,
        "GetCapacity failed, capacity:%{public}d", capacity);
    return static_cast<uint32_t>(capacity) > BACKGROUND_DOWNLOAD_BATTERY_LEVEL;
#else
    return true;
#endif
}

bool BackgroundDownload::IsScreenLocked()
{
#if !defined(AUDIOSUITE_SA_UT) && defined(AUDIO_SUITE_ROM_DOWNLOAD_SCREENLOCK_MANAGER)
    auto screenLockMgr = OHOS::ScreenLock::ScreenLockManager::GetInstance();
    return screenLockMgr->IsScreenLocked();
#else
    return true;
#endif
}

void BackgroundDownload::AddDownloadTask(const std::string& featureName)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = downloadTaskMap_.find(featureName);
    if (it != downloadTaskMap_.end()) {
        it->second.retryCount = 0;
        AUDIO_INFO_LOG("Task exists, reset retryCount: %{public}s, total:%{public}zu",
            featureName.c_str(), downloadTaskMap_.size());
        return;
    }
    downloadTaskMap_[featureName] = {0, false};
    AUDIO_INFO_LOG("Task added: %{public}s, total:%{public}zu",
        featureName.c_str(), downloadTaskMap_.size());
    SubscribeDownloadConditionEvent();
    SaveTasks();
}

void BackgroundDownload::RemoveDownloadTask(const std::string& featureName)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = downloadTaskMap_.find(featureName);
    CHECK_AND_RETURN_LOG(it != downloadTaskMap_.end(), "Task not found, skip remove: %{public}s",
        featureName.c_str());
    downloadTaskMap_.erase(it);
    AUDIO_INFO_LOG("Task removed: %{public}s, total:%{public}zu",
        featureName.c_str(), downloadTaskMap_.size());
    SaveTasks();
    UnsubscribeDownloadConditionEvent();
}

std::string BackgroundDownload::SerializeTasks()
{
    std::string result;
    for (const auto& [name, task] : downloadTaskMap_) {
        if (!result.empty()) {
            result += ";";
        }
        result += name + ":" + std::to_string(task.retryCount);
    }
    return result;
}

void BackgroundDownload::SaveTasks()
{
    std::string taskList = SerializeTasks();
    AUDIO_INFO_LOG("Persisting tasks: %{public}s", taskList.c_str());
    if (taskList.empty()) {
        AUDIO_INFO_LOG("Task queue empty, clear restore mark");
        ClearDownloadRestoreMark();
        return;
    }
    if (!WriteDownloadTasksToFile(taskList)) {
        AUDIO_ERR_LOG("Persist failed, clear restore mark");
        ClearDownloadRestoreMark();
        return;
    }
    UpdateDownloadRestoreMark();
}

void BackgroundDownload::ParseTasks(const std::string& taskList)
{
    if (taskList.empty()) {
        AUDIO_INFO_LOG("Empty task list, skip parse");
        return;
    }
    std::istringstream stream(taskList);
    std::string token;
    while (std::getline(stream, token, ';')) {
        if (token.empty()) {
            continue;
        }
        size_t pos = token.find(':');
        std::string featureName = token.substr(0, pos);
        int32_t retryCount = atoi(token.substr(pos + 1).c_str());
        if (downloadTaskMap_.find(featureName) == downloadTaskMap_.end()) {
            downloadTaskMap_[featureName] = {retryCount, false};
            AUDIO_INFO_LOG("Task restored: %{public}s, retryCount=%{public}d",
                featureName.c_str(), retryCount);
        }
    }
    AUDIO_INFO_LOG("Parse done, total:%{public}zu", downloadTaskMap_.size());
}

std::string BackgroundDownload::BuildXmlContent(const std::string& value)
{
    xmlDocPtr doc = xmlNewDoc(BAD_CAST "1.0");
    CHECK_AND_RETURN_RET_LOG(doc != nullptr, "", "xmlNewDoc failed");

    xmlNodePtr root = xmlNewDocNode(doc, nullptr, BAD_CAST "map", nullptr);
    if (root == nullptr) {
        AUDIO_ERR_LOG("xmlNewDocNode failed");
        xmlFreeDoc(doc);
        return "";
    }
    xmlDocSetRootElement(doc, root);

    xmlNodePtr strNode = xmlNewChild(root, nullptr, BAD_CAST "string", BAD_CAST value.c_str());
    if (strNode == nullptr) {
        AUDIO_ERR_LOG("xmlNewChild failed");
        xmlFreeDoc(doc);
        return "";
    }
    xmlSetProp(strNode, BAD_CAST "name", BAD_CAST XML_KEY_PENDING_TASKS.c_str());

    xmlChar* buffer = nullptr;
    int size = 0;
    xmlDocDumpMemory(doc, &buffer, &size);
    std::string result;
    if (buffer == nullptr) {
        AUDIO_ERR_LOG("xmlDocDumpMemory failed, buffer is null");
        xmlFreeDoc(doc);
        return "";
    }
    if (size > MAX_XML_CONTENT_SIZE) {
        AUDIO_ERR_LOG("XML size %{public}d exceeds max %{public}d", size, MAX_XML_CONTENT_SIZE);
        xmlFree(buffer);
        xmlFreeDoc(doc);
        return "";
    }
    if (size > 0) {
        result.assign(reinterpret_cast<char*>(buffer), static_cast<size_t>(size));
    }
    xmlFree(buffer);
    xmlFreeDoc(doc);
    return result;
}

std::string BackgroundDownload::ReadDownloadTasksFromFile()
{
    struct stat st;
    CHECK_AND_RETURN_RET_LOG(
        stat(PERSISTENT_FILE_PATH.c_str(), &st) == 0, "", "No download tasks file");
    CHECK_AND_RETURN_RET_LOG(st.st_size <= MAX_XML_CONTENT_SIZE,
                             "", "File size %{public}" PRId64 " exceeds max %{public}d, possible tampering",
                             st.st_size, MAX_XML_CONTENT_SIZE);

    std::shared_ptr<AudioXmlNode> rootNode = AudioXmlNode::Create();
    CHECK_AND_RETURN_RET_LOG(rootNode != nullptr, "", "Failed to create AudioXmlNode");
    CHECK_AND_RETURN_RET_LOG(rootNode->Config(PERSISTENT_FILE_PATH.c_str(), nullptr, 0) == SUCCESS,
                             "", "Failed to parse tasks file");

    std::string value;
    std::shared_ptr<AudioXmlNode> childNode = rootNode->GetChildrenNode();
    for (; childNode && childNode->IsNodeValid(); childNode->MoveToNext()) {
        if (!childNode->IsElementNode()) {
            continue;
        }
        if (!childNode->CompareName("string")) {
            continue;
        }
        std::string name;
        if (childNode->GetProp("name", name) == SUCCESS && name == XML_KEY_PENDING_TASKS) {
            childNode->GetContent(value);
            break;
        }
    }
    rootNode->FreeDoc();
    return value;
}

void BackgroundDownload::UpdateDownloadRestoreMark()
{
    bool hasFullConditionFeature = false;
    bool hasWifiOnlyFeature = false;
    for (const auto& [name, task] : downloadTaskMap_) {
        const auto& config = GetDownloadConditionConfig(name);
        if (config.requireWifi && !config.requireCharging &&
            !config.requireBatteryLevel && !config.requireScreenLocked) {
            hasWifiOnlyFeature = true;
        } else {
            hasFullConditionFeature = true;
        }
        if (hasWifiOnlyFeature && hasFullConditionFeature) {
            break;
        }
    }
    SetSysPara(DOWNLOAD_STATUS_PARA_KEY, hasFullConditionFeature ? 1 : 0);
    SetSysPara(DOWNLOAD_STATUS_PARA_KEY_WIFI, hasWifiOnlyFeature ? 1 : 0);
    AUDIO_INFO_LOG("Task status flags: fullCondition=%{public}d, wifiOnly=%{public}d",
        hasFullConditionFeature ? 1 : 0, hasWifiOnlyFeature ? 1 : 0);
}

void BackgroundDownload::ClearDownloadRestoreMark()
{
    if (access(PERSISTENT_FILE_PATH.c_str(), F_OK) == 0) {
        if (unlink(PERSISTENT_FILE_PATH.c_str()) != 0) {
            AUDIO_ERR_LOG("Failed to delete tasks file: errno=%{public}d", errno);
        }
    }
    SetSysPara(DOWNLOAD_STATUS_PARA_KEY, 0);
    SetSysPara(DOWNLOAD_STATUS_PARA_KEY_WIFI, 0);
    AUDIO_INFO_LOG("Restore mark cleared");
}

bool BackgroundDownload::WriteDownloadTasksToFile(const std::string& taskList)
{
    std::string xmlContent = BuildXmlContent(taskList);
    CHECK_AND_RETURN_RET_LOG(!xmlContent.empty(), false, "Build XML content failed, skip write");
    FILE* fp = fopen(PERSISTENT_FILE_PATH.c_str(), "w");
    CHECK_AND_RETURN_RET_LOG(fp != nullptr, false, "Failed to open file: errno=%{public}d", errno);
    size_t written = fwrite(xmlContent.c_str(), 1, xmlContent.size(), fp);
    if (written != xmlContent.size()) {
        AUDIO_ERR_LOG("Write incomplete: written=%{public}zu, expected=%{public}zu, errno=%{public}d",
            written, xmlContent.size(), errno);
        fclose(fp);
        return false;
    }

    if (fflush(fp) != 0) {
        AUDIO_ERR_LOG("fflush failed: errno=%{public}d", errno);
        fclose(fp);
        return false;
    }

    if (fsync(fileno(fp)) != 0) {
        AUDIO_ERR_LOG("fsync failed: errno=%{public}d", errno);
        fclose(fp);
        return false;
    }

    if (fclose(fp) != 0) {
        AUDIO_ERR_LOG("fclose failed: errno=%{public}d, data already fsynced, keep file", errno);
        return true;
    }
    AUDIO_INFO_LOG("Tasks persisted: %{public}s", taskList.c_str());
    return true;
}

void BackgroundDownload::LoadDownloadTasks(bool processNow)
{
    std::unique_lock<std::mutex> lock(mutex_);
    int32_t paraFull = 0;
    int32_t paraWifi = 0;
    bool retFull = GetSysPara(DOWNLOAD_STATUS_PARA_KEY.c_str(), paraFull);
    bool retWifi = GetSysPara(DOWNLOAD_STATUS_PARA_KEY_WIFI.c_str(), paraWifi);
    if (!retFull || !retWifi) {
        AUDIO_ERR_LOG("GetSysPara failed, clearing persisted data");
        ClearDownloadRestoreMark();
        return;
    }
    AUDIO_INFO_LOG("Syspara: full=%{public}d, wifi=%{public}d", paraFull, paraWifi);
    CHECK_AND_RETURN_LOG(paraFull == 1 || paraWifi == 1,
                         "No download tasks (syspara=0), skip load");

    std::string value = ReadDownloadTasksFromFile();
    if (value.empty()) {
        AUDIO_INFO_LOG("No tasks file, clearing persisted data");
        ClearDownloadRestoreMark();
        return;
    }
    ParseTasks(value);
    AUDIO_INFO_LOG("Tasks loaded: %{public}s, processNow=%{public}d", value.c_str(), processNow);
    SubscribeDownloadConditionEvent();
    lock.unlock();

    if (processNow) {
        AUDIO_INFO_LOG("Sync mode, process tasks directly");
        ProcessDownloadTasks();
        return;
    }
    // Load-only mode: keep tasks and wait for condition events, no immediate processing.
    AUDIO_INFO_LOG("Load done, processNow=%{public}d, wait for condition events", processNow);
}

void BackgroundDownload::SaveDownloadTasks()
{
    std::lock_guard<std::mutex> lock(mutex_);
    UnsubscribeDownloadConditionEvent();
    SaveTasks();
    AUDIO_INFO_LOG("Save done, total:%{public}zu", downloadTaskMap_.size());
}

} // namespace AudioSuite
} // namespace AudioStandard
} // namespace OHOS
