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
#define LOG_TAG "download_manager"
#endif

#include "download_manager.h"
#include "audio_errors.h"
#include "parameter.h"
#include "audio_suite_log.h"
#include <unistd.h>
#include <sys/stat.h>
#include <cinttypes>
#include "audio_utils.h"
#include "audio_suite_common.h"

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

#ifndef AUDIOSUITE_SA_UT
static constexpr int32_t DOWNLOAD_REGISTER_TIMEOUT_MS = 1000;  // 回调注册超时时间 1 秒
#endif

static constexpr int32_t FEATURE_INSTALL_SUCCESS = 36;
static constexpr size_t DOWNLOAD_FEATURE_NAMES_MAX_SIZE = 128;
static const std::string CLOUD_ROM_BASE_PATH = "/data/service/el1/public/update/cloudRom/";
static const std::string PRODUCT_BASE_VERSION_KEY = "const.comp.hl.product_base_version.real";
// CloudRomStatus state values for background download decision
static constexpr int32_t CLOUD_ROM_CHECK_VERSION_SUCCESS = 12;
static constexpr int32_t CLOUD_ROM_DOWNLOAD_SUCCESS = 23;
static constexpr int32_t CLOUD_ROM_DOWNLOADING = 20;
static constexpr int32_t CLOUD_ROM_INSTALLING = 30;
static constexpr int32_t CLOUD_ROM_WAIT_REBOOT_THEN_INSTALL = 31;
static constexpr int32_t CLOUD_ROM_WAIT_UPGRADE_THEN_INSTALL = 32;

const std::unordered_set<std::string> DownloadManager::ALLOWED_FEATURE_NAMES_ = {
    "AudioSourceSeparationAlgoRes",
    "RecordDefinition",
    "RecordDialogAlgoRes",
    "RecordPicAlgoRes",
    "MusicMasterAlgoRes",
};

static bool IsCloudRomInProgress(int32_t state)
{
    return state == CLOUD_ROM_DOWNLOADING || state == CLOUD_ROM_INSTALLING || state == CLOUD_ROM_DOWNLOAD_SUCCESS ||
           state == CLOUD_ROM_WAIT_REBOOT_THEN_INSTALL || state == CLOUD_ROM_WAIT_UPGRADE_THEN_INSTALL;
}

static constexpr int32_t WAIT_REBOOT_THEN_INSTALL = 31;
static constexpr int32_t WAIT_UPGRADE_THEN_INSTALL = 32;
static constexpr int32_t RESTARTED_WAIT_FOR_INSTALL = 33;
static constexpr int32_t UPGRADED_WAIT_FOR_INSTALL = 34;

static int32_t ConvertToApiErrCode(int32_t errCode)
{
    if (errCode == SUCCESS) {
        return 0;
    }
    if (errCode == DOWNLOAD_ERROR_NETWORK) {
        return ERROR_NETWORK;
    }
    if (errCode == DOWNLOAD_ERROR_STORAGE_NOT_ENOUGH) {
        return ERROR_STORAGE_NOT_ENOUGH;
    }
    AUDIO_WARNING_LOG("Error codes:%{public}d not intended for external use", errCode);
    return RESULT_ERROR_SERVICE_DIED;
}

static int32_t ConvertToApiState(int32_t state)
{
    if (state == WAIT_UPGRADE_THEN_INSTALL ||
        state == RESTARTED_WAIT_FOR_INSTALL ||
        state == UPGRADED_WAIT_FOR_INSTALL) {
        AUDIO_WARNING_LOG("state:%{public}d not intended for external use", state);
        return WAIT_REBOOT_THEN_INSTALL;
    }
    return state;
}

DownloadManager::DownloadManager()
{
    backgroundDownload_.SetDownloadCallback(
        std::bind(&DownloadManager::StartBackgroundDownloadTask, this, std::placeholders::_1));
    AUDIO_INFO_LOG("DownloadManager constructor");
}

DownloadManager::~DownloadManager()
{
    AUDIO_INFO_LOG("DownloadManager destructor");
    {
        std::unique_lock<std::mutex> statusCallbacksLock(statusCallbacksMutex_);
        statusCallbacks_.clear();
        deathRecipients_.clear();
        registerStatusCallback_ = false;
    }
    std::unique_lock<std::mutex> downloadProxyLock(downloadProxyMutex_);
    downloadProxy_ = nullptr;
    isDownloadProxyRegistered_ = false;
}

bool DownloadManager::ValidateFeatureNames(const std::vector<std::string>& featureNames)
{
    CHECK_AND_RETURN_RET_LOG(!featureNames.empty(), false, "ValidateFeatureNames failed: featureNames is empty");
    CHECK_AND_RETURN_RET_LOG(featureNames.size() <= DOWNLOAD_FEATURE_NAMES_MAX_SIZE, false,
        "ValidateFeatureNames failed: featureNames size %{public}zu exceeds max %{public}zu",
        featureNames.size(), DOWNLOAD_FEATURE_NAMES_MAX_SIZE);
    for (const auto& featureName : featureNames) {
        CHECK_AND_RETURN_RET_LOG(!featureName.empty() && featureName.length() < DOWNLOAD_FEATURE_NAME_MAX_LEN, false,
            "ValidateFeatureNames failed: featureName length %{public}zu is invalid", featureName.length());
        CHECK_AND_RETURN_RET_LOG(ALLOWED_FEATURE_NAMES_.find(featureName) != ALLOWED_FEATURE_NAMES_.end(), false,
            "ValidateFeatureNames failed: featureName %{public}s is not in whitelist", featureName.c_str());
    }
    std::string logMsg = "ValidateFeatureNames: ";
    for (size_t i = 0; i < featureNames.size(); i++) {
        if (i > 0) {
            logMsg += ", ";
        }
        logMsg += featureNames[i];
    }
    AUDIO_INFO_LOG("%{public}s", logMsg.c_str());
    return true;
}

int32_t DownloadManager::GetInstallStatus(
    const std::vector<std::string>& featureNames, std::vector<bool>& installStatus)
{
    AUDIO_INFO_LOG("GetInstallStatus: featureNames size=%{public}zu", featureNames.size());

    CHECK_AND_RETURN_RET_LOG(ValidateFeatureNames(featureNames), ERR_INVALID_PARAM,
        "GetInstallStatus featureNames validation failed");
    installStatus.clear();

    char versionBuf[DOWNLOAD_FEATURE_NAME_MAX_LEN] = {0};
    int32_t ret = GetParameter(PRODUCT_BASE_VERSION_KEY.c_str(), "", versionBuf, sizeof(versionBuf));
    if (ret <= 0) {
        installStatus.assign(featureNames.size(), false);
        return SUCCESS;
    }

    std::string version(versionBuf);
    for (const auto& featureName : featureNames) {
        std::string path = CLOUD_ROM_BASE_PATH + version + "/" + featureName;
        bool installed = access(path.c_str(), F_OK) == 0;
        AUDIO_INFO_LOG("featureName:%{public}s, installed:%{public}d", featureName.c_str(), installed);
        installStatus.push_back(installed);
    }
    return SUCCESS;
}

int32_t DownloadManager::StartDownload(const std::vector<std::string>& featureNames, bool allowedCellularNet)
{
    AUDIO_INFO_LOG("StartDownload: featureNames size=%{public}zu", featureNames.size());

    CHECK_AND_RETURN_RET_LOG(ValidateFeatureNames(featureNames), ERR_INVALID_PARAM,
        "StartDownload featureNames validation failed");

    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_CALLBACK_NOT_REGISTERED, "download proxy not reg");

    int32_t funcResult = SUCCESS;
    AUDIO_INFO_LOG("DownloadAndInstall: featureNames size=%{public}zu", featureNames.size());
    int32_t ret = proxy->DownloadAndInstall(allowedCellularNet, featureNames, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "DownloadAndInstall IPC failed, ret=%{public}d", ret);
    CHECK_AND_RETURN_RET_LOG(
        funcResult == SUCCESS, funcResult, "DownloadAndInstall failed, funcResult=%{public}d", funcResult);

    for (const auto &featureName : featureNames) {
        backgroundDownload_.RemoveDownloadTask(featureName);
    }
    AUDIO_INFO_LOG("StartDownload success");
    return SUCCESS;
}

int32_t DownloadManager::PauseDownload(const std::vector<std::string>& featureNames)
{
    AUDIO_INFO_LOG("PauseDownload: featureNames size=%{public}zu", featureNames.size());

    CHECK_AND_RETURN_RET_LOG(ValidateFeatureNames(featureNames), ERR_INVALID_PARAM,
        "PauseDownload featureNames validation failed");

    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_CALLBACK_NOT_REGISTERED, "download proxy not reg");

    int32_t funcResult = SUCCESS;
    int32_t ret = proxy->PauseCloudRom(featureNames, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "PauseCloudRom IPC failed, ret=%{public}d", ret);
    CHECK_AND_RETURN_RET_LOG(funcResult == SUCCESS, funcResult,
        "PauseCloudRom failed, funcResult=%{public}d", funcResult);
    AUDIO_INFO_LOG("PauseDownload success");
    return SUCCESS;
}

int32_t DownloadManager::CancelDownload(const std::vector<std::string>& featureNames)
{
    AUDIO_INFO_LOG("CancelDownload: featureNames size=%{public}zu", featureNames.size());

    CHECK_AND_RETURN_RET_LOG(ValidateFeatureNames(featureNames), ERR_INVALID_PARAM,
        "CancelDownload featureNames validation failed");

    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_CALLBACK_NOT_REGISTERED, "download proxy not reg");

    int32_t funcResult = SUCCESS;
    int32_t ret = proxy->CancelCloudRom(featureNames, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "CancelCloudRom IPC failed, ret=%{public}d", ret);
    CHECK_AND_RETURN_RET_LOG(
        funcResult == SUCCESS, funcResult, "CancelCloudRom failed, funcResult=%{public}d", funcResult);
    AUDIO_INFO_LOG("CancelDownload success");

    for (const auto& featureName : featureNames) {
        backgroundDownload_.RemoveDownloadTask(featureName);
    }
    return SUCCESS;
}

int32_t DownloadManager::StartBackgroundDownload(const std::vector<std::string>& featureNames)
{
    AUDIO_INFO_LOG("StartBackgroundDownload: featureNames size=%{public}zu", featureNames.size());
    CHECK_AND_RETURN_RET_LOG(ValidateFeatureNames(featureNames), ERR_INVALID_PARAM,
        "StartBackgroundDownload featureNames validation failed");

    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_CALLBACK_NOT_REGISTERED, "download proxy not reg");

    std::vector<std::string> readyFeatures;
    std::vector<std::string> pendingFeatures;
    for (const auto& featureName : featureNames) {
        if (IsFeatureReady(featureName)) {
            continue;
        }
        if (backgroundDownload_.IsDownloadConditionMet(featureName)) {
            readyFeatures.push_back(featureName);
        } else {
            pendingFeatures.push_back(featureName);
        }
    }

    for (const auto& featureName : pendingFeatures) {
        backgroundDownload_.AddDownloadTask(featureName);
    }

    if (readyFeatures.empty()) {
        AUDIO_INFO_LOG("No features ready for immediate download");
        return SUCCESS;
    }

    AUDIO_INFO_LOG("Download conditions met, start download, count=%{public}zu", readyFeatures.size());
    int32_t ret = SearchAndDownload(readyFeatures);
    if (ret == SUCCESS) {
        for (const auto& featureName : readyFeatures) {
            backgroundDownload_.RemoveDownloadTask(featureName);
        }
    }
    return ret;
}

int32_t DownloadManager::SearchAndDownload(const std::vector<std::string>& featureNames)
{
    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_CALLBACK_NOT_REGISTERED, "download proxy not reg");

    int32_t funcResult = SUCCESS;
    std::vector<AudioSuiteCloudRomVersionInfo> newVersionInfos;
    int32_t ret = proxy->GetFeatureNewVersion(featureNames, newVersionInfos, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "GetFeatureNewVersion IPC failed, ret=%{public}d", ret);
    CHECK_AND_RETURN_RET_LOG(funcResult == SUCCESS, funcResult,
        "GetFeatureNewVersion failed, funcResult=%{public}d", funcResult);
    for (const auto& info : newVersionInfos) {
        CHECK_AND_RETURN_RET_LOG(info.errorCode == 0, info.errorCode,
            "GetFeatureNewVersion failed, errorCode=%{public}d", info.errorCode);
    }

    ret = proxy->DownloadAndInstall(false, featureNames, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "DownloadAndInstall IPC failed, ret=%{public}d", ret);
    CHECK_AND_RETURN_RET_LOG(funcResult == SUCCESS, funcResult,
        "DownloadAndInstall failed, funcResult=%{public}d", funcResult);
    AUDIO_INFO_LOG("SearchAndDownload success");
    return SUCCESS;
}

int32_t DownloadManager::GetDownloadStatus(
    const std::vector<std::string>& featureNames, std::vector<AudioSuiteDownloadStatusInfo>& status)
{
    AUDIO_INFO_LOG("GetDownloadStatus: featureNames size=%{public}zu", featureNames.size());

    CHECK_AND_RETURN_RET_LOG(ValidateFeatureNames(featureNames), ERR_INVALID_PARAM,
        "GetDownloadStatus featureNames validation failed");

    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_CALLBACK_NOT_REGISTERED, "download proxy not reg");

    int32_t funcResult = SUCCESS;
    int32_t ret = proxy->GetFeatureStatus(featureNames, status, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "GetFeatureStatus IPC failed, ret=%{public}d", ret);
    CHECK_AND_RETURN_RET_LOG(funcResult == SUCCESS, funcResult,
        "GetFeatureStatus failed, funcResult=%{public}d", funcResult);

    std::vector<std::string> needSizeFeatures;
    for (auto& s : status) {
        s.size = 0;
        AUDIO_INFO_LOG("%{public}s GetDownloadStatus status:%{public}d, errorCode:%{public}d",
            s.featureName.c_str(), s.state, s.errorCode);
        if (s.state != FEATURE_INSTALL_SUCCESS) {
            needSizeFeatures.push_back(s.featureName);
        }
    }

    CHECK_AND_RETURN_RET_LOG(!needSizeFeatures.empty(), SUCCESS,
        "GetDownloadStatus success, status count=%{public}zu", status.size());
    std::vector<AudioSuiteCloudRomVersionInfo> newVersionInfos;
    ret = proxy->GetFeatureNewVersion(needSizeFeatures, newVersionInfos, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS && funcResult == SUCCESS, SUCCESS,
        "Failed to search for versions, ret=%{public}d, funcResult=%{public}d", ret, funcResult);

    for (const auto& versionInfo : newVersionInfos) {
        AUDIO_INFO_LOG("%{public}s GetFeatureNewVersion, size:%{public}" PRId64 ", errorCode:%{public}d",
            versionInfo.featureName.c_str(), versionInfo.size, versionInfo.errorCode);
        CHECK_AND_CONTINUE(versionInfo.errorCode == SUCCESS);

        for (auto& s : status) {
            if (s.featureName == versionInfo.featureName) {
                s.size = versionInfo.size;
                break;
            }
        }
    }
    return SUCCESS;
}

int32_t DownloadManager::GetFeatureStatus(
    const std::vector<std::string>& featureNames, std::vector<AudioSuiteDownloadStatusInfo>& status)
{
    AUDIO_INFO_LOG("GetFeatureStatus: featureNames size=%{public}zu", featureNames.size());

    CHECK_AND_RETURN_RET_LOG(ValidateFeatureNames(featureNames), ERR_INVALID_PARAM,
        "GetFeatureStatus featureNames validation failed");

    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_CALLBACK_NOT_REGISTERED, "download proxy not reg");

    int32_t funcResult = SUCCESS;
    int32_t ret = proxy->GetFeatureStatus(featureNames, status, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "GetFeatureStatus IPC failed, ret=%{public}d", ret);
    CHECK_AND_RETURN_RET_LOG(funcResult == SUCCESS, funcResult,
        "GetFeatureStatus failed, funcResult=%{public}d", funcResult);

    for (auto& s : status) {
        s.size = 0;
        s.errorCode = ConvertToApiErrCode(s.errorCode);
        s.state = ConvertToApiState(s.state);
        AUDIO_INFO_LOG("%{public}s GetFeatureStatus status:%{public}d, errorCode:%{public}d",
            s.featureName.c_str(), s.state, s.errorCode);
    }
    return SUCCESS;
}

int32_t DownloadManager::GetFeatureNewVersion(
    const std::vector<std::string>& featureNames, std::vector<AudioSuiteCloudRomVersionInfo>& versionInfos)
{
    AUDIO_INFO_LOG("GetFeatureNewVersion: featureNames size=%{public}zu", featureNames.size());

    CHECK_AND_RETURN_RET_LOG(ValidateFeatureNames(featureNames), ERR_INVALID_PARAM,
        "GetFeatureNewVersion featureNames validation failed");

    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_CALLBACK_NOT_REGISTERED,
        "GetFeatureNewVersion proxy not reg");

    int32_t funcResult = SUCCESS;
    int32_t ret = proxy->GetFeatureNewVersion(featureNames, versionInfos, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "GetFeatureNewVersion IPC failed, ret=%{public}d", ret);
    CHECK_AND_RETURN_RET_LOG(funcResult == SUCCESS, funcResult,
        "GetFeatureNewVersion failed, funcResult=%{public}d", funcResult);
    for (auto& versionInfo : versionInfos) {
        versionInfo.errorCode = ConvertToApiErrCode(versionInfo.errorCode);
        versionInfo.status = ConvertToApiState(versionInfo.status);
    }
    AUDIO_INFO_LOG("GetFeatureNewVersion success, versionInfos count=%{public}zu", versionInfos.size());
    return SUCCESS;
}

int32_t DownloadManager::UninstallCloudRom(const std::vector<std::string>& featureNames)
{
    AUDIO_INFO_LOG("UninstallCloudRom: featureNames size=%{public}zu", featureNames.size());

    CHECK_AND_RETURN_RET_LOG(ValidateFeatureNames(featureNames), ERR_INVALID_PARAM,
        "UninstallCloudRom featureNames validation failed");

    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_CALLBACK_NOT_REGISTERED, "download proxy not reg");

    int32_t funcResult = SUCCESS;
    int32_t ret = proxy->UninstallCloudRom(featureNames, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "UninstallCloudRom IPC failed, ret=%{public}d", ret);
    CHECK_AND_RETURN_RET_LOG(funcResult == SUCCESS, funcResult,
        "UninstallCloudRom failed, funcResult=%{public}d", funcResult);
    AUDIO_INFO_LOG("UninstallCloudRom success");
    return SUCCESS;
}

int32_t DownloadManager::RegisterDownloadStatusCallback(const int32_t callerPid, const sptr<IRemoteObject>& object)
{
    AUDIO_INFO_LOG("RegisterDownloadStatusCallback start");

    sptr<IAudioSuiteStatusCallback> statusCallback = iface_cast<IAudioSuiteStatusCallback>(object);
    CHECK_AND_RETURN_RET_LOG(statusCallback != nullptr, ERR_INVALID_PARAM, "statusCallback is nullptr");

    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_CALLBACK_NOT_REGISTERED, "download proxy not reg");

    std::unique_lock<std::mutex> statusCallbacksLock(statusCallbacksMutex_);
    if (!registerStatusCallback_) {
        int32_t funcResult = 0;
        int32_t ret = proxy->RegisterDownloadStatusCallback(funcResult);
        CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "RegisterDownloadStatusCallback IPC failed, ret=%{public}d", ret);
        CHECK_AND_RETURN_RET_LOG(funcResult == SUCCESS, funcResult,
                                 "RegisterDownloadStatusCallback failed, funcResult=%{public}d", funcResult);
        registerStatusCallback_ = true;
    }

    if (object != nullptr) {
        sptr<AudioSuiteClientDeathRecipient> deathRecipient =
            new(std::nothrow) AudioSuiteClientDeathRecipient(callerPid);
        if (deathRecipient != nullptr && object->AddDeathRecipient(deathRecipient)) {
            deathRecipients_[callerPid] = deathRecipient;
            AUDIO_INFO_LOG("RegisterDownloadStatusCallback AddDeathRecipient success");
        }
    }
    statusCallbacks_[callerPid] = statusCallback;
    AUDIO_INFO_LOG("RegisterDownloadStatusCallback success, "
        "statusCallbacks Size:%{public}zu", statusCallbacks_.size());
    return SUCCESS;
}

int32_t DownloadManager::UnregisterDownloadStatusCallback(int32_t callerPid)
{
    AUDIO_INFO_LOG("UnregisterDownloadStatusCallback start");

    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_CALLBACK_NOT_REGISTERED, "download proxy not reg");

    std::unique_lock<std::mutex> statusCallbacksLock(statusCallbacksMutex_);
    if (deathRecipients_.find(callerPid) != deathRecipients_.end()) {
        deathRecipients_.erase(callerPid);
    }
    if (statusCallbacks_.find(callerPid) != statusCallbacks_.end()) {
        statusCallbacks_.erase(callerPid);
    }

    if (statusCallbacks_.empty()) {
        int32_t funcResult = 0;
        int32_t ret = proxy->UnregisterDownloadStatusCallback(funcResult);
        if (ret != 0 || funcResult != 0) {
            AUDIO_ERR_LOG("UnRegisterCloudRomDownloadCallback failed, ret=%{public}d, funcResult=%{public}d",
                ret, funcResult);
            return ERROR;
        }
        registerStatusCallback_ = false;
        AUDIO_INFO_LOG("UnRegisterCloudRomDownloadCallback success");
    }

    return SUCCESS;
}

int32_t DownloadManager::SetUpdateEngineCallback(const sptr<IRemoteObject> object)
{
    std::unique_lock<std::mutex> downloadProxyLock(downloadProxyMutex_);

    // Remove old death recipient from old remote object before overwriting proxy
    if (audioServerdeathRecipient_ != nullptr && downloadProxy_ != nullptr) {
        downloadProxy_->AsObject()->RemoveDeathRecipient(audioServerdeathRecipient_);
    }
    audioServerdeathRecipient_ = nullptr;

    downloadProxy_ = iface_cast<IAudioSuiteDownloadCallback>(object);
    isDownloadProxyRegistered_ = downloadProxy_ != nullptr;

    if (object != nullptr) {
        sptr<AudioServerDeathRecipient> audioServerdeathRecipient = new(std::nothrow) AudioServerDeathRecipient();
        if (audioServerdeathRecipient != nullptr && object->AddDeathRecipient(audioServerdeathRecipient)) {
            audioServerdeathRecipient_ = audioServerdeathRecipient;
            AUDIO_INFO_LOG("SetUpdateEngineCallback AddDeathRecipient");
        }
    }
    callbackRegisteredCond_.notify_all();
    AUDIO_INFO_LOG("SetUpdateEngineCallback: %{public}s", downloadProxy_ != nullptr ? "set" : "cleared");
    return SUCCESS;
}

int32_t DownloadManager::OnDownloadStatusChanged(const std::vector<AudioSuiteDownloadStatusInfo>& status)
{
    std::vector<AudioSuiteDownloadStatusInfo> convertedStatus(status);
    for (auto& statu : convertedStatus) {
        statu.errorCode = ConvertToApiErrCode(statu.errorCode);
        statu.state = ConvertToApiState(statu.state);
    }

    std::unique_lock<std::mutex> statusCallbacksLock(statusCallbacksMutex_);
    for (const auto& pair : statusCallbacks_) {
        if (pair.second) {
            pair.second->OnDownloadStatusChanged(convertedStatus);
        }
    }
    return SUCCESS;
}

sptr<IAudioSuiteDownloadCallback> DownloadManager::AcquireDownloadProxy()
{
    std::unique_lock<std::mutex> downloadProxyLock(downloadProxyMutex_);
#ifndef AUDIOSUITE_SA_UT
    if (!isDownloadProxyRegistered_.load()) {
        AUDIO_INFO_LOG("Waiting for download proxy registration.");
        auto status = callbackRegisteredCond_.wait_for(
            downloadProxyLock, std::chrono::milliseconds(DOWNLOAD_REGISTER_TIMEOUT_MS),
            [this] { return isDownloadProxyRegistered_.load(); });
        if (!status) {
            AUDIO_ERR_LOG("AcquireDownloadProxy timeout after %{public}d ms", DOWNLOAD_REGISTER_TIMEOUT_MS);
            return nullptr;
        }
    }
#endif
    return downloadProxy_;
}

int32_t DownloadManager::HasDownloadingTask()
{
    std::unique_lock<std::mutex> statusCallbacksLock(statusCallbacksMutex_);
    bool hasRegTask = !statusCallbacks_.empty();
    AUDIO_INFO_LOG("hasRegTask:%{public}d", hasRegTask);
    return hasRegTask;
}

DownloadManager::AudioSuiteClientDeathRecipient::AudioSuiteClientDeathRecipient(int32_t callerPid)
    : callerPid_(callerPid)
{
}

void DownloadManager::AudioSuiteClientDeathRecipient::OnRemoteDied(const wptr<IRemoteObject> &remote)
{
    OHOS::Singleton<DownloadManager>::GetInstance().UnregisterDownloadStatusCallback(callerPid_);
    AUDIO_INFO_LOG("AudioSuiteClientDeathRecipient::OnRemoteDied, pid:%{public}d.", callerPid_);
}

void DownloadManager::AudioServerDeathRecipient::OnRemoteDied(const wptr<IRemoteObject> &remote)
{
    OHOS::Singleton<DownloadManager>::GetInstance().SetUpdateEngineCallback(nullptr);
    AUDIO_INFO_LOG("AudioServerDeathRecipient::OnRemoteDied.");
}

void DownloadManager::InitDownloadManager(bool processNow)
{
    backgroundDownload_.LoadDownloadTasks(processNow);
    AUDIO_INFO_LOG("InitDownloadManager done, processNow=%{public}d", processNow);
}

bool DownloadManager::IsFeatureReady(const std::string& featureName)
{
    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, false, "download proxy not reg");

    std::vector<AudioSuiteDownloadStatusInfo> status;
    int32_t funcResult = SUCCESS;
    int32_t ret = proxy->GetFeatureStatus(std::vector<std::string>{featureName}, status, funcResult);
    if (ret == SUCCESS && funcResult == SUCCESS && !status.empty() && status.at(0).errorCode == 0) {
        if (status.at(0).state == FEATURE_INSTALL_SUCCESS || IsCloudRomInProgress(status.at(0).state)) {
            AUDIO_INFO_LOG(
                "Feature %{public}s state=%{public}d, already ready", featureName.c_str(), status.at(0).state);
            return true;
        }
    }
    return false;
}

int32_t DownloadManager::StartBackgroundDownloadTask(const std::string& featureName)
{
    CHECK_AND_RETURN_RET_LOG(ValidateFeatureNames(std::vector<std::string>{featureName}), ERR_INVALID_PARAM,
        "StartBackgroundDownloadTask: featureName %{public}s validation failed", featureName.c_str());

    sptr<IAudioSuiteDownloadCallback> proxy = AcquireDownloadProxy();
    CHECK_AND_RETURN_RET_LOG(proxy != nullptr, ERR_CALLBACK_NOT_REGISTERED, "download proxy not reg");

    std::vector<AudioSuiteDownloadStatusInfo> status;
    int32_t funcResult = SUCCESS;
    int32_t ret = proxy->GetFeatureStatus(std::vector<std::string>{featureName}, status, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "GetFeatureStatus IPC failed for %{public}s, ret=%{public}d",
        featureName.c_str(), ret);
    CHECK_AND_RETURN_RET_LOG(funcResult == SUCCESS, funcResult,
        "GetFeatureStatus failed for %{public}s, funcResult=%{public}d", featureName.c_str(), funcResult);
    CHECK_AND_RETURN_RET_LOG(!status.empty(), ERROR,
        "GetFeatureStatus returned empty status for %{public}s", featureName.c_str());
    CHECK_AND_RETURN_RET_LOG(status.at(0).errorCode == 0, status.at(0).errorCode,
        "GetFeatureStatus failed for %{public}s, errorCode=%{public}d", featureName.c_str(), status.at(0).errorCode);

    // Feature already installed or download/install in progress — skip.
    if (status.at(0).state == FEATURE_INSTALL_SUCCESS || IsCloudRomInProgress(status.at(0).state)) {
        AUDIO_INFO_LOG("Feature %{public}s state=%{public}d, skip download",
            featureName.c_str(), status.at(0).state);
        return SUCCESS;
    }
    // Version check completed previously — skip version query, download directly.
    if (status.at(0).state == CLOUD_ROM_CHECK_VERSION_SUCCESS) {
        AUDIO_INFO_LOG("Feature %{public}s state=%{public}d, skip search.", featureName.c_str(), status.at(0).state);
        ret = proxy->DownloadAndInstall(false, std::vector<std::string>{featureName}, funcResult);
        CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "DownloadAndInstall failed, ret=%{public}d", ret);
        CHECK_AND_RETURN_RET_LOG(funcResult == SUCCESS, funcResult,
            "DownloadAndInstall failed, funcResult=%{public}d", funcResult);
        return SUCCESS;
    }
    // Feature not ready — query cloud version and download.
    AUDIO_INFO_LOG("Feature %{public}s state=%{public}d, proceed with full download flow",
        featureName.c_str(), status.at(0).state);

    std::vector<AudioSuiteCloudRomVersionInfo> newVersionInfo;
    ret = proxy->GetFeatureNewVersion(std::vector<std::string>{featureName}, newVersionInfo, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "GetFeatureNewVersion failed, ret=%{public}d", ret);
    CHECK_AND_RETURN_RET_LOG(funcResult == SUCCESS, funcResult,
        "GetFeatureNewVersion failed, funcResult=%{public}d", funcResult);
    CHECK_AND_RETURN_RET_LOG(!newVersionInfo.empty(), ERROR,
        "GetFeatureNewVersion returned empty result for %{public}s", featureName.c_str());
    CHECK_AND_RETURN_RET_LOG(newVersionInfo.at(0).errorCode == 0, newVersionInfo.at(0).errorCode,
        "GetFeatureNewVersion failed, errorCode=%{public}d", newVersionInfo.at(0).errorCode);
    CHECK_AND_RETURN_RET_LOG(newVersionInfo.at(0).featureName == featureName,
                             ERR_INVALID_PARAM, "GetFeatureNewVersion: failed, newVersionInfo.featureName:%{public}s",
                             newVersionInfo.at(0).featureName.c_str());

    AUDIO_INFO_LOG("StartBackgroundDownloadTask: featureName=%{public}s", featureName.c_str());
    ret = proxy->DownloadAndInstall(false, std::vector<std::string>{featureName}, funcResult);
    CHECK_AND_RETURN_RET_LOG(ret == SUCCESS, ret, "DownloadAndInstall failed, ret=%{public}d", ret);
    CHECK_AND_RETURN_RET_LOG(funcResult == SUCCESS, funcResult,
        "DownloadAndInstall failed, funcResult=%{public}d", funcResult);
    return SUCCESS;
}

void DownloadManager::DeInitDownloadManager()
{
    backgroundDownload_.SaveDownloadTasks();
}

} // namespace AudioSuite
} // namespace AudioStandard
} // namespace OHOS