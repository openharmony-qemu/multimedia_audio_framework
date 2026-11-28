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

#ifndef LOG_TAG
#define LOG_TAG "AudioSuiteVoiceMorphingAlgoInterfaceImpl"
#endif

#include <dlfcn.h>
#include <cstring>
#include "securec.h"
#include "audio_errors.h"
#include "audio_suite_log.h"
#include "audio_suite_voice_morphing_algo_interface_impl.h"
#include "stream_dfx_manager.h"

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

namespace {
const std::string voiceMorphingMode = "VoiceBeautifierType";
const std::string generalVoiceChangeMode = "AudioGeneralVoiceChangeType";

static const std::unordered_map<std::string, AudioVoiceMorphingType> voiceBeautifierTypeMap = {
    {"1", AUDIO_VOICE_MORPH_CLEAR},
    {"2", AUDIO_VOICE_MORPH_THEATRE},
    {"3", AUDIO_VOICE_MORPH_CD},
    {"4", AUDIO_VOICE_MORPH_RECORDING_STUDIO}
};

static const std::unordered_map<std::string, AudioVoiceMorphingType> generalVoiceChangeTypeMap = {
    {"1", AUDIO_VOICE_MPH_CUTE},
    {"2", AUDIO_VOICE_MPH_CYBERPUNK},
    {"3", AUDIO_VOICE_MPH_FEMALE},
    {"4", AUDIO_VOICE_MPH_MALE},
    {"5", AUDIO_VOICE_MPH_MIX},
    {"6", AUDIO_VOICE_MPH_MONSTER},
    {"7", AUDIO_VOICE_MPH_SEASONED},
    {"8", AUDIO_VOICE_MPH_SYNTH},
    {"9", AUDIO_VOICE_MPH_TRILL},
    {"10", AUDIO_VOICE_MPH_WAR}
};
}  // namespace

AudioSuiteVoiceMorphingAlgoInterfaceImpl::AudioSuiteVoiceMorphingAlgoInterfaceImpl(NodeParameter &nc)
{
    nodeParameter_ = nc;
}

AudioSuiteVoiceMorphingAlgoInterfaceImpl::~AudioSuiteVoiceMorphingAlgoInterfaceImpl()
{
    Deinit();
}

int32_t AudioSuiteVoiceMorphingAlgoInterfaceImpl::LoadAlgorithmFunction(void)
{
    vmAlgoApi_.getSize = reinterpret_cast<FunAudioVoiceMorphingGetsize>(dlsym(libHandle_, "AudioVoiceMorphingGetsize"));
    vmAlgoApi_.init = reinterpret_cast<FunAudioVoiceMorphingInit>(dlsym(libHandle_, "AudioVoiceMorphingInit"));
    vmAlgoApi_.setParam =
        reinterpret_cast<FunAudioVoiceMorphingSetParam>(dlsym(libHandle_, "AudioVoiceMorphingSetParam"));
    vmAlgoApi_.apply = reinterpret_cast<FunAudioVoiceMorphingApply>(dlsym(libHandle_, "AudioVoiceMorphingApply"));

    bool loadAlgoApiFail = vmAlgoApi_.getSize == nullptr || vmAlgoApi_.init == nullptr ||
                           vmAlgoApi_.setParam == nullptr || vmAlgoApi_.apply == nullptr;

    return loadAlgoApiFail ? ERROR : SUCCESS;
}

int32_t AudioSuiteVoiceMorphingAlgoInterfaceImpl::ApplyAndWaitReady(void)
{
    AUDIO_INFO_LOG("start load vm algo so");

    std::string soPath = nodeParameter_.soPath + nodeParameter_.soName;
    libHandle_ = algoLibrary_.LoadLibrary(soPath);
    CHECK_AND_RETURN_RET_LOG(libHandle_ != nullptr, ERROR, "LoadLibrary failed with path: %{private}s", soPath.c_str());

    if (LoadAlgorithmFunction() != SUCCESS) {
        AUDIO_ERR_LOG("LoadAlgorithmFunction fail, dlerror: %{public}s", dlerror());
        UnApply();
        return ERROR;
    }

    AUDIO_INFO_LOG("end load vm algo so");
    return SUCCESS;
}

void AudioSuiteVoiceMorphingAlgoInterfaceImpl::UnApply(void)
{
    AUDIO_INFO_LOG("start unload vm algo so");

    if (libHandle_ != nullptr) {
        static_cast<void>(dlclose(libHandle_));
    }
    libHandle_ = nullptr;
    static_cast<void>(memset_s(&vmAlgoApi_, sizeof(vmAlgoApi_), 0, sizeof(vmAlgoApi_)));

    AUDIO_INFO_LOG("end unload vm algo so");
}

int32_t AudioSuiteVoiceMorphingAlgoInterfaceImpl::Init()
{
    AUDIO_INFO_LOG("start init voice Morphing algorithm");

    int32_t ret = ApplyAndWaitReady();
    CHECK_AND_RETURN_RET(ret == SUCCESS, ret);

    AudioVoiceMorphingMemSize memSize;
    ret = vmAlgoApi_.getSize(&memSize);
    if (ret != AUDIO_VMP_EOK) {
        AUDIO_ERR_LOG("AudioVoiceMorphingGetsize fail, ret = %{public}d", ret);
        return ERROR;
    }
    handle_.resize(memSize.stateSize);
    scratchBuf_.resize(memSize.scratchSize);

    CHECK_AND_RETURN_RET_LOG(
        nodeParameter_.frameLen < MAX_SAMPLE_POINT && nodeParameter_.inChannels <= MAX_CHANNEL_COUNT,
        ERROR,
        "The algorithm returned more than the maximum number of sample points.");
    inBuf_.resize(nodeParameter_.frameLen * nodeParameter_.inChannels * sizeof(uint32_t));
    outBuf_.resize(nodeParameter_.frameLen * nodeParameter_.outChannels * sizeof(uint32_t));

    ret = vmAlgoApi_.init(handle_.data(), scratchBuf_.data());
    if (ret != AUDIO_VMP_EOK) {
        AUDIO_ERR_LOG("Init vmalgo fail");
        return ERROR;
    }

    AUDIO_INFO_LOG("init vm algoso success");
    return SUCCESS;
}

int32_t AudioSuiteVoiceMorphingAlgoInterfaceImpl::Deinit()
{
    AUDIO_INFO_LOG("start deinit vm algorithm");
    UnApply();
    AUDIO_INFO_LOG("end deinit vm algorithm");
    return SUCCESS;
}

int32_t AudioSuiteVoiceMorphingAlgoInterfaceImpl::SetParameter(
    const std::string &paramType_, const std::string &paramValue)
{
    using typeIterator = std::unordered_map<std::string, AudioVoiceMorphingType>::const_iterator;
    typeIterator typeIt;
    const std::unordered_map<std::string, AudioVoiceMorphingType>* typeMap = nullptr;

    if (paramType_ == voiceMorphingMode) {
        typeMap = &voiceBeautifierTypeMap;
        typeIt = voiceBeautifierTypeMap.find(paramValue);
    } else if (paramType_ == generalVoiceChangeMode) {
        typeMap = &generalVoiceChangeTypeMap;
        typeIt = generalVoiceChangeTypeMap.find(paramValue);
    } else {
        AUDIO_ERR_LOG("SetOptions UNKNOWN TYPE, paramType: %{public}s", paramType_.c_str());
        return ERROR;
    }

    CHECK_AND_CALL_FUNC_RETURN_RET_LOG(typeIt != typeMap->end(), ERROR,
        StreamDfxManager::GetInstance().SendAudioErrorEvent(
            static_cast<int32_t>(getappuid()), EDIT_NODE_PARAMETERS_INVALID,
            "SetVoiceBeautifierType/SetGeneralVoiceChangeType not match the parameters.", true),
        "SetOptions UNKNOWN TYPE, paramType: %{public}s, paramValue: %{public}s",
        paramType_.c_str(), paramValue.c_str());

    int32_t ret = vmAlgoApi_.setParam(handle_.data(), typeIt->second);
    CHECK_AND_RETURN_RET_LOG(ret == AUDIO_VMP_EOK, ERROR, "Algo setParam failed with %{public}d", ret);
    return SUCCESS;
}

int32_t AudioSuiteVoiceMorphingAlgoInterfaceImpl::Apply(
    std::vector<uint8_t *> &audioInputs, std::vector<uint8_t *> &audioOutputs)
{
    AUDIO_DEBUG_LOG("start apply vm algorithm");

    if (audioInputs.empty() || audioOutputs.empty()) {
        AUDIO_ERR_LOG("Apply para check fail, input or output list is empty");
        return ERROR;
    }

    if (audioInputs[0] == nullptr || audioOutputs[0] == nullptr) {
        AUDIO_ERR_LOG("Apply para check fail, input or output is nullptr");
        return ERROR;
    }

    AudioVoiceMorphingData data = {
        .dataIn = reinterpret_cast<int *>(inBuf_.data()),
        .dataOut = reinterpret_cast<int *>(outBuf_.data()),
        .dataSize = nodeParameter_.frameLen,
        .enableFlag = 1,
        .dataFormat = 1,
        .inCh = 2,
        .outCh = 2,
    };

    int16_t *inPcm = reinterpret_cast<int16_t *>(audioInputs[0]);
    int16_t *outPcm = reinterpret_cast<int16_t *>(audioOutputs[0]);
    int32_t offset = 16;
    uint32_t  requiredSize = nodeParameter_.frameLen * nodeParameter_.outChannels;
    for (uint32_t  i = 0; i < requiredSize; i++) {
        inBuf_[i] = inPcm[i];
        inBuf_[i] <<= offset;
    }
    int32_t ret = vmAlgoApi_.apply(&data, handle_.data(), scratchBuf_.data());
    if (ret != AUDIO_VMP_EOK) {
        HILOG_COMM_ERROR("[Apply]VoiceMorphing algo apply failed, return error is %{public}d", ret);
        return ERROR;
    }

    for (uint32_t i = 0; i < nodeParameter_.frameLen * nodeParameter_.outChannels; i++) {
        outPcm[i] = outBuf_[i] >> offset;
    }

    return SUCCESS;
}

}  // namespace AudioSuite
}  // namespace AudioStandard
}  // namespace OHOS