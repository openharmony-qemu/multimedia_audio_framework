/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#include <iostream>
#include <cstddef>
#include <cstdint>
#include "audio_policy_server.h"
#include "audio_policy_service.h"
#include "audio_safe_volume_event_subscriber.h"
#include "message_parcel.h"
#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"
#include "access_token.h"
#include <fuzzer/FuzzedDataProvider.h>
using namespace std;

namespace OHOS {
namespace AudioStandard {
bool g_hasPermission = false;
const int32_t MOD_NUM_TWO = 2;
const int32_t CONNECTING_NUMBER = 10;
const std::u16string FORMMGR_INTERFACE_TOKEN = u"IAudioPolicy";
const int32_t SYSTEM_ABILITY_ID = 3009;
const bool RUN_ON_CREATE = false;
const uint32_t LIMIT_ONE = 0;
const uint32_t LIMIT_TWO = 30;
static constexpr int32_t NUM_2 = 2;
constexpr size_t MAX_STRING_LEN = 128;
const uint32_t LIMIT_THREE = 60;
const uint32_t LIMIT_FOUR = static_cast<uint32_t>(AudioPolicyInterfaceCode::AUDIO_POLICY_MANAGER_CODE_MAX);
bool g_hasServerInit = false;
typedef void (*TestPtr)(FuzzedDataProvider&);

class RemoteObjectTestStub : public IRemoteObject {
public:
    RemoteObjectTestStub() : IRemoteObject(u"IRemoteObject") {}
    int32_t GetObjectRefCount() { return 0; };
    int SendRequest(uint32_t code, MessageParcel &data, MessageParcel &reply, MessageOption &option) { return 0; };
    bool AddDeathRecipient(const sptr<DeathRecipient> &recipient) { return true; };
    bool RemoveDeathRecipient(const sptr<DeathRecipient> &recipient) { return true; };
    int Dump(int fd, const std::vector<std::u16string> &args) { return 0; };

    DECLARE_INTERFACE_DESCRIPTOR(u"RemoteObjectTestStub");
};

sptr<AudioPolicyServer> GetServerPtr()
{
    static sptr<AudioPolicyServer> server = sptr<AudioPolicyServer>::MakeSptr(SYSTEM_ABILITY_ID, RUN_ON_CREATE);
    if (!g_hasServerInit && server != nullptr) {
        server->OnStart();
        server->OnAddSystemAbility(AUDIO_DISTRIBUTED_SERVICE_ID, "");
#ifdef FEATURE_MULTIMODALINPUT_INPUT
        server->OnAddSystemAbility(MULTIMODAL_INPUT_SERVICE_ID, "");
#endif
        server->OnAddSystemAbility(BLUETOOTH_HOST_SYS_ABILITY_ID, "");
        server->OnAddSystemAbility(POWER_MANAGER_SERVICE_ID, "");
        server->OnAddSystemAbility(SUBSYS_ACCOUNT_SYS_ABILITY_ID_BEGIN, "");
        server->audioPolicyService_.SetDefaultDeviceLoadFlag(true);
        g_hasServerInit = true;
    }
    return server;
}

void AudioFuzzTestGetPermission()
{
    if (!g_hasPermission) {
        uint64_t tokenId;
        constexpr int perNum = 10;
        const char *perms[perNum] = {
            "ohos.permission.MICROPHONE",
            "ohos.permission.MANAGE_INTELLIGENT_VOICE",
            "ohos.permission.MANAGE_AUDIO_CONFIG",
            "ohos.permission.MICROPHONE_CONTROL",
            "ohos.permission.MODIFY_AUDIO_SETTINGS",
            "ohos.permission.ACCESS_NOTIFICATION_POLICY",
            "ohos.permission.USE_BLUETOOTH",
            "ohos.permission.CAPTURE_VOICE_DOWNLINK_AUDIO",
            "ohos.permission.RECORD_VOICE_CALL",
            "ohos.permission.MANAGE_SYSTEM_AUDIO_EFFECTS",
        };

        NativeTokenInfoParams infoInstance = {
            .dcapsNum = 0,
            .permsNum = 10,
            .aclsNum = 0,
            .dcaps = nullptr,
            .perms = perms,
            .acls = nullptr,
            .processName = "audiofuzztest",
            .aplStr = "system_basic",
        };
        tokenId = GetAccessTokenId(&infoInstance);
        SetSelfTokenID(tokenId);
        OHOS::Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
        g_hasPermission = true;
    }
}

void AudioPolicyServiceDumpTest(FuzzedDataProvider &fdp)
{
    std::string dumpStr = "";
    GetServerPtr()->audioPolicyDump_.DevicesInfoDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.AudioModeDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.AudioPolicyParserDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.XmlParsedDataMapDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.StreamVolumesDump(dumpStr);
    std::map<DeviceVolumeType, std::shared_ptr<DeviceVolumeInfo>> deviceVolumeInfoMap;
    GetServerPtr()->audioPolicyDump_.DeviceVolumeInfosDump(dumpStr, deviceVolumeInfoMap);
    GetServerPtr()->audioPolicyDump_.AudioStreamDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.GetVolumeConfigDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.GetGroupInfoDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.GetCallStatusDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.GetRingerModeDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.GetMicrophoneDescriptorsDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.GetCapturerStreamDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.GetOffloadStatusDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.EffectManagerInfoDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.MicrophoneMuteInfoDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.GetVolumeConfigDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.GetVolumeConfigDump(dumpStr);
    GetServerPtr()->audioPolicyDump_.GetVolumeConfigDump(dumpStr);

    GetServerPtr()->interruptService_->AudioInterruptZoneDump(dumpStr);
}

void AudioPolicyServiceDeviceTest(FuzzedDataProvider &fdp)
{
    uint8_t num = fdp.ConsumeIntegral<uint8_t>();
    DeviceType deviceType = static_cast<DeviceType>(num % DEVICE_TYPE_FILE_SOURCE);
    bool isConnected = static_cast<bool>(num % MOD_NUM_TWO);
    AudioDeviceDescriptor audioDeviceDescriptor;
    GetServerPtr()->audioPolicyService_.OnPnpDeviceStatusUpdated(audioDeviceDescriptor, isConnected);

    int32_t state = (num % MOD_NUM_TWO) + CONNECTING_NUMBER; // DATA_LINK_CONNECTING = 10, DATA_LINK_CONNECTED = 11;

    GetServerPtr()->audioPolicyService_.audioA2dpOffloadManager_->UpdateA2dpOffloadFlagForA2dpDeviceOut();
    GetServerPtr()->audioPolicyService_.audioA2dpOffloadManager_->GetA2dpOffloadCodecAndSendToDsp();
    GetServerPtr()->audioPolicyService_.audioMicrophoneDescriptor_.UpdateAudioCapturerMicrophoneDescriptor(deviceType);
}

void AudioPolicyServiceAccountTest(FuzzedDataProvider &fdp)
{
    uint8_t num = fdp.ConsumeIntegral<uint8_t>();
    GetServerPtr()->audioPolicyService_.NotifyAccountsChanged(num);
}

void AudioPolicyServiceSafeVolumeTest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.audioVolumeManager_.SetDeviceSafeVolumeStatus();
}

void AudioPolicyServiceInterfaceTest(FuzzedDataProvider &fdp)
{
    bool fuzzBool = fdp.ConsumeBool();
    int32_t fuzzInt32One = fdp.ConsumeIntegral<int8_t>();
    DeviceRole fuzzDeviceRole = static_cast<DeviceRole>(fdp.ConsumeIntegral<int32_t>());

    AudioDeviceDescriptor fuzzAudioDeviceDescriptor;
    std::shared_ptr<AudioDeviceDescriptor> fuzzAudioDeviceDescriptorSptr = std::make_shared<AudioDeviceDescriptor>();
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> fuzzAudioDeviceDescriptorSptrVector;
    fuzzAudioDeviceDescriptorSptrVector.push_back(fuzzAudioDeviceDescriptorSptr);
    sptr<AudioRendererFilter> fuzzAudioRendererFilter = new AudioRendererFilter();

    // set offload support on for covery
    GetServerPtr()->audioPolicyService_.SetSourceOutputStreamMute(fuzzInt32One, fuzzBool);
    GetServerPtr()->audioPolicyService_.audioDeviceCommon_.IsDeviceConnected(fuzzAudioDeviceDescriptorSptr);
    GetServerPtr()->audioPolicyService_.audioDeviceCommon_.DeviceParamsCheck(fuzzDeviceRole,
        fuzzAudioDeviceDescriptorSptrVector);
    GetServerPtr()->audioPolicyService_.audioActiveDevice_.NotifyUserSelectionEventToBt(fuzzAudioDeviceDescriptorSptr);
    GetServerPtr()->audioPolicyService_.audioDeviceCommon_.FilterSourceOutputs(fuzzInt32One);
    GetServerPtr()->audioPolicyService_.OnPnpDeviceStatusUpdated(fuzzAudioDeviceDescriptor, fuzzBool);
}

void AudioDeviceConnectTest(FuzzedDataProvider &fdp)
{
    // Coverage first
    AudioStreamInfo streamInfo;
    streamInfo.samplingRate = AudioSamplingRate::SAMPLE_RATE_48000;
    streamInfo.channels = AudioChannel::STEREO;
    streamInfo.format = AudioSampleFormat::SAMPLE_S16LE;
    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(DeviceType::DEVICE_TYPE_WIRED_HEADSET, true,
        "", "fuzzDevice", streamInfo);
    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(DeviceType::DEVICE_TYPE_WIRED_HEADSET, false,
        "", "fuzzDevice", streamInfo);

    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(DeviceType::DEVICE_TYPE_USB_HEADSET, true,
        "", "fuzzDevice", streamInfo);
    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(DeviceType::DEVICE_TYPE_USB_HEADSET, false,
        "", "fuzzDevice", streamInfo);

    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(DeviceType::DEVICE_TYPE_DP, true,
        "", "fuzzDevice", streamInfo);
    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(DeviceType::DEVICE_TYPE_DP, false,
        "", "fuzzDevice", streamInfo);

    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, true,
        "08:00:20:0A:8C:6D", "fuzzBtDevice", streamInfo);
    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP, false,
        "08:00:20:0A:8C:6D", "fuzzBtDevice", streamInfo);

    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(DeviceType::DEVICE_TYPE_BLUETOOTH_SCO, true,
        "08:00:20:0A:8C:6D", "fuzzBtDevice", streamInfo);
    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(DeviceType::DEVICE_TYPE_BLUETOOTH_SCO, false,
        "08:00:20:0A:8C:6D", "fuzzBtDevice", streamInfo);
    GetServerPtr()->audioPolicyService_.OnDeviceConfigurationChanged(DeviceType::DEVICE_TYPE_BLUETOOTH_SCO,
        "08:00:20:0A:8C:6D", "fuzzBtDevice", streamInfo);
    GetServerPtr()->audioPolicyService_.OnDeviceConfigurationChanged(DeviceType::DEVICE_TYPE_BLUETOOTH_A2DP,
        "08:00:20:0A:8C:6D", "fuzzBtDevice", streamInfo);

    bool fuzzBool = fdp.ConsumeBool();
    std::string fuzzString = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    DeviceType fuzzDeviceType = static_cast<DeviceType>(fdp.ConsumeIntegral<int32_t>());
    AudioSamplingRate fuzzAudioSamplingRate = static_cast<AudioSamplingRate>(fdp.ConsumeIntegral<int32_t>());
    AudioChannel fuzzAudioChannel = static_cast<AudioChannel>(fdp.ConsumeIntegral<int32_t>());
    AudioSampleFormat fuzzAudioSampleFormat = static_cast<AudioSampleFormat>(fdp.ConsumeIntegral<int32_t>());
    streamInfo.samplingRate = fuzzAudioSamplingRate;
    streamInfo.channels = fuzzAudioChannel;
    streamInfo.format = fuzzAudioSampleFormat;

    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(fuzzDeviceType, fuzzBool, fuzzString,
        "fuzzDevice", streamInfo);
}

void AudioPolicyServiceSubscribeSafeVolumeEventFuzztest(FuzzedDataProvider &fdp)
{
    OHOS::Singleton<SafeVolumeEventSubscriber>::GetInstance().SubscribeSafeVolumeEvent();
}

void AudioPolicyServiceSetAppVolumeLevelFuzztest(FuzzedDataProvider &fdp)
{
    int32_t appUid = fdp.ConsumeIntegral<int32_t>() % NUM_2;
    int32_t volumeLevel = fdp.ConsumeIntegral<int32_t>() % NUM_2;
    GetServerPtr()->audioPolicyService_.SetAppVolumeLevel(appUid, volumeLevel);
}

void AudioPolicyServiceSetSourceOutputStreamMuteFuzztest(FuzzedDataProvider &fdp)
{
    int32_t uid = fdp.ConsumeIntegral<int32_t>() % NUM_2;
    bool setMute = true;
    GetServerPtr()->audioPolicyService_.SetSourceOutputStreamMute(uid, setMute);
}

void AudioPolicyServiceGetDistributedRoutingRoleInfoFuzztest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.GetDistributedRoutingRoleInfo();
}

void AudioPolicyServiceNotifyCapturerAddedFuzztest(FuzzedDataProvider &fdp)
{
    uint32_t sessionId = fdp.ConsumeIntegral<uint32_t>() % NUM_2;
    AudioStreamInfo streamInfo;
    AudioCapturerInfo capturerInfo;
    GetServerPtr()->audioPolicyService_.NotifyCapturerAdded(capturerInfo, streamInfo, sessionId);
}

void AudioPolicyServiceNotifyWakeUpCapturerRemovedFuzztest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.NotifyWakeUpCapturerRemoved();
}

void AudioPolicyServiceIsAbsVolumeSupportedFuzztest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.IsAbsVolumeSupported();
}

void AudioPolicyServiceGetDevicesFuzztest(FuzzedDataProvider &fdp)
{
    DeviceFlag deviceFlag = DeviceFlag::ALL_DEVICES_FLAG;
    GetServerPtr()->audioPolicyService_.GetDevices(deviceFlag);
}

void AudioPolicyServiceGetOutputDeviceFuzztest(FuzzedDataProvider &fdp)
{
    sptr<AudioRendererFilter> fuzzAudioRendererFilter = new AudioRendererFilter();
    GetServerPtr()->audioPolicyService_.GetOutputDevice(fuzzAudioRendererFilter);
}

void AudioPolicyServiceGetInputDeviceFuzztest(FuzzedDataProvider &fdp)
{
    sptr<AudioCapturerFilter> audioCapturerFilter(new AudioCapturerFilter());
    GetServerPtr()->audioPolicyService_.GetInputDevice(audioCapturerFilter);
}

void AudioPolicyServiceOnUpdateAnahsSupportFuzztest(FuzzedDataProvider &fdp)
{
    std::string anahsShowType = "anahsShowType";
    GetServerPtr()->audioPolicyService_.OnUpdateAnahsSupport(anahsShowType);
}

void AudioPolicyServiceOnPnpDeviceStatusUpdatedFuzztest(FuzzedDataProvider &fdp)
{
    bool isConnected = true;
    AudioDeviceDescriptor audioDeviceDescriptor;
    GetServerPtr()->audioPolicyService_.OnPnpDeviceStatusUpdated(audioDeviceDescriptor, isConnected);
}

void AudioPolicyServiceOnDeviceStatusUpdatedFuzztest(FuzzedDataProvider &fdp)
{
    bool isConnected = true;
    AudioDeviceDescriptor audioDeviceDescriptor;
    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(audioDeviceDescriptor, isConnected);
    DStatusInfo dStatusInfo;
    GetServerPtr()->audioPolicyService_.OnDeviceStatusUpdated(dStatusInfo, isConnected);
}

void AudioPolicyServiceUpdateA2dpOffloadFlagBySpatialServiceFuzztest(FuzzedDataProvider &fdp)
{
    std::string macAddress = "11-22-33-44-55-66";
    GetServerPtr()->audioPolicyService_.UpdateA2dpOffloadFlagBySpatialService(macAddress);
}

void AudioPolicyServiceRegisterRemoteDevStatusCallbackFuzztest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.RegisterRemoteDevStatusCallback();
}

void AudioPolicyServiceGetAllSinkInputsFuzztest(FuzzedDataProvider &fdp)
{
    std::vector<SinkInput> sinkInputs;
    GetServerPtr()->audioPolicyService_.GetAllSinkInputs(sinkInputs);
}

void AudioPolicyServiceRegisterAccessibilityMonitorHelperFuzztest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.RegisterAccessibilityMonitorHelper();
}

void AudioPolicyServiceOnServiceConnectedFuzztest(FuzzedDataProvider &fdp)
{
    AudioServiceIndex serviceIndex = AudioServiceIndex::HDI_SERVICE_INDEX;
    GetServerPtr()->audioPolicyService_.OnServiceConnected(serviceIndex);
}

void AudioPolicyServiceOnServiceDisconnectedFuzztest(FuzzedDataProvider &fdp)
{
    AudioServiceIndex serviceIndex = AudioServiceIndex::HDI_SERVICE_INDEX;
    GetServerPtr()->audioPolicyService_.OnServiceDisconnected(serviceIndex);
}

void AudioPolicyServiceOnForcedDeviceSelectedFuzztest(FuzzedDataProvider &fdp)
{
    DeviceType devType = DeviceType::DEVICE_TYPE_SPEAKER;
    const std::string macAddress = "11-22-33-44-55-66";
    GetServerPtr()->audioPolicyService_.OnForcedDeviceSelected(devType, macAddress);
}

void AudioPolicyServiceSetAvailableDeviceChangeCallbackFuzztest(FuzzedDataProvider &fdp)
{
    int32_t clientId = fdp.ConsumeIntegral<uint32_t>() % NUM_2;
    AudioDeviceUsage usage = AudioDeviceUsage::MEDIA_OUTPUT_DEVICES;
    sptr<IRemoteObject> object = nullptr;
    bool hasBTPermission = true;
    GetServerPtr()->audioPolicyService_.SetAvailableDeviceChangeCallback(clientId, usage, object, hasBTPermission);
}

void AudioPolicyServiceSetQueryClientTypeCallbackFuzztest(FuzzedDataProvider &fdp)
{
    sptr<IRemoteObject> object = nullptr;
    GetServerPtr()->audioPolicyService_.SetQueryClientTypeCallback(object);
}

void AudioPolicyServiceSetQueryDeviceVolumeBehaviorCallbackFuzztest(FuzzedDataProvider &fdp)
{
    sptr<IRemoteObject> object = nullptr;
    GetServerPtr()->audioPolicyService_.SetQueryDeviceVolumeBehaviorCallback(object);
}

void AudioPolicyServiceUpdateCapturerInfoWhenNoPermissionFuzztest(FuzzedDataProvider &fdp)
{
    auto audioCapturerChangeInfos = std::shared_ptr<AudioCapturerChangeInfo>();
    bool hasSystemPermission = true;
    AudioCoreService::UpdateCapturerInfoWhenNoPermission(audioCapturerChangeInfos, hasSystemPermission);
}

void AudioPolicyServiceGetCurrentCapturerChangeInfosFuzztest(FuzzedDataProvider &fdp)
{
    vector<shared_ptr<AudioCapturerChangeInfo>> audioCapturerChangeInfos;
    bool hasSystemPermission = true;
    bool hasBTPermission = true;
    GetServerPtr()->audioPolicyService_.GetCurrentCapturerChangeInfos(audioCapturerChangeInfos,
        hasBTPermission, hasSystemPermission);
}

void AudioPolicyServiceUpdateDescWhenNoBTPermissionFuzztest(FuzzedDataProvider &fdp)
{
    std::shared_ptr<AudioDeviceDescriptor> fuzzAudioDeviceDescriptorSptr = std::make_shared<AudioDeviceDescriptor>();
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> fuzzAudioDeviceDescriptorSptrVector;
    fuzzAudioDeviceDescriptorSptrVector.push_back(fuzzAudioDeviceDescriptorSptr);
    GetServerPtr()->audioPolicyService_.UpdateDescWhenNoBTPermission(fuzzAudioDeviceDescriptorSptrVector);
}

void AudioPolicyServiceGetProcessDeviceInfoFuzztest(FuzzedDataProvider &fdp)
{
    AudioProcessConfig config;
    bool lockFlag = true;
    AudioDeviceDescriptor deviceInfo;
    GetServerPtr()->audioPolicyService_.GetProcessDeviceInfo(config, lockFlag, deviceInfo);
}

void AudioPolicyServiceGetVoipDeviceInfoFuzztest(FuzzedDataProvider &fdp)
{
    AudioProcessConfig config;
    bool lockFlag = true;
    AudioDeviceDescriptor deviceInfo;
    int32_t type = fdp.ConsumeIntegral<uint32_t>() % NUM_2;
    std::shared_ptr<AudioDeviceDescriptor> fuzzAudioDeviceDescriptorSptr = std::make_shared<AudioDeviceDescriptor>();
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> preferredDeviceList;
    preferredDeviceList.push_back(fuzzAudioDeviceDescriptorSptr);
    GetServerPtr()->audioPolicyService_.GetVoipDeviceInfo(config, deviceInfo, type, preferredDeviceList);
}

void AudioPolicyServiceInitSharedVolumeFuzztest(FuzzedDataProvider &fdp)
{
    std::shared_ptr<AudioSharedMemory> buffer;
    GetServerPtr()->audioPolicyService_.InitSharedVolume(buffer);
}

void AudioPolicyServiceGetMaxRendererInstancesFuzztest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.GetMaxRendererInstances();
}

void AudioPolicyServiceRegisterBluetoothListenerFuzztest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.RegisterBluetoothListener();
}

void AudioPolicyServiceUnregisterBluetoothListenerFuzztest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.UnregisterBluetoothListener();
}

void AudioPolicyServiceSubscribeAccessibilityConfigObserverFuzztest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.SubscribeAccessibilityConfigObserver();
}

void AudioPolicyServiceQueryEffectManagerSceneModeFuzztest(FuzzedDataProvider &fdp)
{
    SupportedEffectConfig supportedEffectConfig;
    GetServerPtr()->audioPolicyService_.QueryEffectManagerSceneMode(supportedEffectConfig);
}

void AudioPolicyServiceRegisterDataObserverFuzztest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.RegisterDataObserver();
}

void AudioPolicyServiceGetHardwareOutputSamplingRateFuzztest(FuzzedDataProvider &fdp)
{
    std::shared_ptr<AudioDeviceDescriptor> fuzzAudioDeviceDescriptorSptr = std::make_shared<AudioDeviceDescriptor>();
    GetServerPtr()->audioPolicyService_.GetHardwareOutputSamplingRate(fuzzAudioDeviceDescriptorSptr);
}

void AudioPolicyServiceDeviceFilterByUsageInnerFuzztest(FuzzedDataProvider &fdp)
{
    AudioDeviceUsage usage = AudioDeviceUsage::MEDIA_OUTPUT_DEVICES;
    std::shared_ptr<AudioDeviceDescriptor> fuzzAudioDeviceDescriptorSptr = std::make_shared<AudioDeviceDescriptor>();
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> descs;
    descs.push_back(fuzzAudioDeviceDescriptorSptr);
    GetServerPtr()->audioPolicyService_.DeviceFilterByUsageInner(usage, descs);
}

void AudioPolicyServiceOffloadGetRenderPositionFuzztest(FuzzedDataProvider &fdp)
{
    uint32_t delayValue = fdp.ConsumeIntegral<uint32_t>() % NUM_2;
    uint64_t sendDataSize = fdp.ConsumeIntegral<uint64_t>() % NUM_2;
    uint32_t timeStamp = fdp.ConsumeIntegral<uint32_t>() % NUM_2;
    GetServerPtr()->audioPolicyService_.OffloadGetRenderPosition(delayValue, sendDataSize, timeStamp);
}

void AudioPolicyServiceNearlinkGetRenderPositionFuzztest(FuzzedDataProvider &fdp)
{
    uint32_t delayValue = fdp.ConsumeIntegral<uint32_t>() % NUM_2;
    GetServerPtr()->audioPolicyService_.NearlinkGetRenderPosition(delayValue);
}

void AudioPolicyServiceGetAndSaveClientTypeFuzztest(FuzzedDataProvider &fdp)
{
    uint32_t uid = fdp.ConsumeIntegral<uint32_t>() % NUM_2;
    std::string bundleName = "bundleName";
    GetServerPtr()->audioPolicyService_.GetAndSaveClientType(uid, bundleName);
}

void AudioPolicyServiceOnDeviceInfoUpdatedFuzztest(FuzzedDataProvider &fdp)
{
    AudioDeviceDescriptor desc;
    DeviceInfoUpdateCommand command = ENABLE_UPDATE;
    GetServerPtr()->audioPolicyService_.OnDeviceInfoUpdated(desc, command);
}

void AudioPolicyServiceNotifyAccountsChangedFuzztest(FuzzedDataProvider &fdp)
{
    int32_t id = fdp.ConsumeIntegral<int32_t>() % NUM_2;
    GetServerPtr()->audioPolicyService_.NotifyAccountsChanged(id);
}

void AudioPolicyServiceLoadHdiEffectModelFuzztest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.LoadHdiEffectModel();
}

void AudioPolicyServiceGetSupportedAudioEffectPropertyFuzztest(FuzzedDataProvider &fdp)
{
    AudioEffectPropertyArray propertyArray;
    GetServerPtr()->audioPolicyService_.GetSupportedAudioEffectProperty(propertyArray);
}

void AudioPolicyServiceGetSupportedEffectPropertyFuzztest(FuzzedDataProvider &fdp)
{
    AudioEffectPropertyArray propertyArray;
    GetServerPtr()->audioPolicyService_.GetSupportedEffectProperty(propertyArray);
}

void AudioPolicyServiceGetSupportedEnhancePropertyFuzztest(FuzzedDataProvider &fdp)
{
    AudioEffectPropertyArray propertyArray;
    GetServerPtr()->audioPolicyService_.GetSupportedEnhanceProperty(propertyArray);
}

void AudioPolicyServiceCheckSupportedAudioEffectPropertyFuzztest(FuzzedDataProvider &fdp)
{
    AudioEffectPropertyArray propertyArray;
    EffectFlag flag = CAPTURE_EFFECT_FLAG;
    GetServerPtr()->audioPolicyService_.CheckSupportedAudioEffectProperty(propertyArray, flag);
}

void AudioPolicyServiceSetAudioEffectPropertyFuzztest(FuzzedDataProvider &fdp)
{
    AudioEffectPropertyArray propertyArray;
    GetServerPtr()->audioPolicyService_.SetAudioEffectProperty(propertyArray);
}

void AudioPolicyServiceGetAudioEnhancePropertyFuzztest(FuzzedDataProvider &fdp)
{
    AudioEffectPropertyArray propertyArray;
    GetServerPtr()->audioPolicyService_.GetAudioEnhanceProperty(propertyArray);
}

void AudioPolicyServiceGetAudioEffectPropertyFuzztest(FuzzedDataProvider &fdp)
{
    AudioEffectPropertyArray propertyArray;
    GetServerPtr()->audioPolicyService_.GetAudioEffectProperty(propertyArray);
}

void AudioPolicyServiceGetA2dpOffloadFlagFuzztest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.GetA2dpOffloadFlag();
}

void AudioPolicyServiceSetSleAudioOperationCallbackFuzztest(FuzzedDataProvider &fdp)
{
    sptr<IRemoteObject> object = nullptr;
    GetServerPtr()->audioPolicyService_.SetSleAudioOperationCallback(object);
}

void AudioPolicyServiceNotifyCapturerRemovedFuzztest(FuzzedDataProvider &fdp)
{
    uint64_t sessionId = fdp.ConsumeIntegral<uint64_t>() % NUM_2;
    GetServerPtr()->audioPolicyService_.NotifyCapturerRemoved(sessionId);
}

void AudioPolicyServiceUpdateSpatializationSupportedFuzztest(FuzzedDataProvider &fdp)
{
    std::string macAddress = "11-22-33-44-55-66";
    bool support = true;
    GetServerPtr()->audioPolicyService_.UpdateSpatializationSupported(macAddress, support);
}

void AudioPolicyServiceIsDevicePlaybackSupportedFuzztest(FuzzedDataProvider &fdp)
{
    AudioProcessConfig config;
    AudioDeviceDescriptor deviceInfo;
    GetServerPtr()->audioPolicyService_.IsDevicePlaybackSupported(config, deviceInfo);
}

void AudioPolicyServiceOnPrivacyDeviceSelectedFuzztest(FuzzedDataProvider &fdp)
{
    DeviceType devType = DeviceType::DEVICE_TYPE_SPEAKER;
    const std::string macAddress = "11-22-33-44-55-66";
    GetServerPtr()->audioPolicyService_.OnPrivacyDeviceSelected(devType, macAddress);
}

void IsSupportInnerCaptureOffloadFuzzTest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.IsSupportInnerCaptureOffload();
}

void LoadModernInnerCapSinkFuzzTest(FuzzedDataProvider &fdp)
{
    int32_t innerCapId = fdp.ConsumeIntegral<int32_t>();
    GetServerPtr()->audioPolicyService_.LoadModernInnerCapSink(innerCapId);
}

void LoadModernOffloadCapSourceFuzzTest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.LoadModernOffloadCapSource();
}

void UnloadModernInnerCapSinkFuzzTest(FuzzedDataProvider &fdp)
{
    int32_t innerCapId = fdp.ConsumeIntegral<int32_t>();
    GetServerPtr()->audioPolicyService_.UnloadModernInnerCapSink(innerCapId);
}

void UnloadModernOffloadCapSourceFuzzTest(FuzzedDataProvider &fdp)
{
    GetServerPtr()->audioPolicyService_.UnloadModernOffloadCapSource();
}

void ClearAudioFocusBySessionIDFuzzTest(FuzzedDataProvider &fdp)
{
    int32_t sessionID = fdp.ConsumeIntegral<int32_t>();
    GetServerPtr()->audioPolicyService_.ClearAudioFocusBySessionID(sessionID);
}

void IsIntelligentNoiseReductionEnabledForCurrentDeviceFuzzTest(FuzzedDataProvider &fdp)
{
    SourceType sourceType = static_cast<SourceType>(fdp.ConsumeIntegral<int32_t>());
    GetServerPtr()->audioPolicyService_.IsIntelligentNoiseReductionEnabledForCurrentDevice(sourceType);
}
} // namespace AudioStandard
} // namespace OHOS

OHOS::AudioStandard::TestPtr g_testPtrs[] = {
    OHOS::AudioStandard::AudioPolicyServiceDumpTest,
    OHOS::AudioStandard::AudioPolicyServiceDeviceTest,
    OHOS::AudioStandard::AudioPolicyServiceAccountTest,
    OHOS::AudioStandard::AudioPolicyServiceSafeVolumeTest,
    OHOS::AudioStandard::AudioPolicyServiceInterfaceTest,
    OHOS::AudioStandard::AudioDeviceConnectTest,
    OHOS::AudioStandard::AudioPolicyServiceSubscribeSafeVolumeEventFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceSetAppVolumeLevelFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceSetSourceOutputStreamMuteFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetDistributedRoutingRoleInfoFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceNotifyCapturerAddedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceNotifyWakeUpCapturerRemovedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceIsAbsVolumeSupportedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetDevicesFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetOutputDeviceFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetInputDeviceFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceOnUpdateAnahsSupportFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceOnPnpDeviceStatusUpdatedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceOnDeviceStatusUpdatedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceUpdateA2dpOffloadFlagBySpatialServiceFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceRegisterRemoteDevStatusCallbackFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetAllSinkInputsFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceRegisterAccessibilityMonitorHelperFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceOnServiceConnectedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceOnServiceDisconnectedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceOnForcedDeviceSelectedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceSetAvailableDeviceChangeCallbackFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceSetQueryClientTypeCallbackFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceSetQueryDeviceVolumeBehaviorCallbackFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceUpdateCapturerInfoWhenNoPermissionFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetCurrentCapturerChangeInfosFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceUpdateDescWhenNoBTPermissionFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetProcessDeviceInfoFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetVoipDeviceInfoFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceInitSharedVolumeFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetMaxRendererInstancesFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceRegisterBluetoothListenerFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceUnregisterBluetoothListenerFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceSubscribeAccessibilityConfigObserverFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceQueryEffectManagerSceneModeFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceRegisterDataObserverFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetHardwareOutputSamplingRateFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceDeviceFilterByUsageInnerFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceOffloadGetRenderPositionFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceNearlinkGetRenderPositionFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetAndSaveClientTypeFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceOnDeviceInfoUpdatedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceNotifyAccountsChangedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceLoadHdiEffectModelFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetSupportedAudioEffectPropertyFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetSupportedEffectPropertyFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetSupportedEnhancePropertyFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceCheckSupportedAudioEffectPropertyFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceSetAudioEffectPropertyFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetAudioEnhancePropertyFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetAudioEffectPropertyFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceGetA2dpOffloadFlagFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceSetSleAudioOperationCallbackFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceNotifyCapturerRemovedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceUpdateSpatializationSupportedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceIsDevicePlaybackSupportedFuzztest,
    OHOS::AudioStandard::AudioPolicyServiceOnPrivacyDeviceSelectedFuzztest,
    OHOS::AudioStandard::IsSupportInnerCaptureOffloadFuzzTest,
    OHOS::AudioStandard::LoadModernInnerCapSinkFuzzTest,
    OHOS::AudioStandard::LoadModernOffloadCapSourceFuzzTest,
    OHOS::AudioStandard::UnloadModernInnerCapSinkFuzzTest,
    OHOS::AudioStandard::UnloadModernOffloadCapSourceFuzzTest,
    OHOS::AudioStandard::ClearAudioFocusBySessionIDFuzzTest,
    OHOS::AudioStandard::IsIntelligentNoiseReductionEnabledForCurrentDeviceFuzzTest,
};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (data == nullptr || size <= 1) {
        return 0;
    }
    FuzzedDataProvider fdp(data, size);
    uint32_t funcSize = sizeof(g_testPtrs) / sizeof(g_testPtrs[0]);
    g_testPtrs[fdp.ConsumeIntegralInRange<uint32_t>(0, funcSize - 1)](fdp);
    return 0;
}