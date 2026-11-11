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

#include "audio_device_status_extended_test.h"
#include "securec.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {
void AudioDeviceStatusExtendedTest::SetUpTestCase(void) {}
void AudioDeviceStatusExtendedTest::TearDownTestCase(void) {}
void AudioDeviceStatusExtendedTest::SetUp(void)
{
    audioDeviceStatus_ = std::make_shared<AudioDeviceStatus>();
}

void AudioDeviceStatusExtendedTest::TearDown(void)
{
    audioDeviceStatus_ = nullptr;
}

constexpr int32_t TEST_DEVICE_ID = 1001;
static AudioDeviceDescriptor& CurrentActiveDevice()
{
    auto descs = AudioRouterSelectStrategy::GetInstance().GetCurrentOutputDevice(SYSTEM_UID);
    auto desc = descs.empty() || !descs.back() ? make_shared<AudioDeviceDescriptor>() : descs.back();
    if (desc->deviceId_ == 0) {
        desc->deviceId_ = TEST_DEVICE_ID;
        AudioDeviceManager::GetAudioDeviceManager().AddConnectedDevices(desc);
        AudioRouterSelectStrategy::GetInstance().UpdateCurrentOutputDevice(SYSTEM_UID, {desc});
    }
    desc = AudioDeviceManager::GetAudioDeviceManager().FindConnectedDeviceById(desc->deviceId_);
    return *desc;
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_001
 * @tc.desc  : Test WriteAllDeviceSysEvents deviceDescriptor == nullptr.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_001, TestSize.Level4)
{
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> desc = {};
    std::shared_ptr<AudioDeviceDescriptor> deviceDescriptor = nullptr;
    desc.push_back(deviceDescriptor);
    bool isConnected = true;
    EXPECT_NO_THROW(audioDeviceStatus_->WriteAllDeviceSysEvents(desc, isConnected));
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_002
 * @tc.desc  : Test RehandlePnpDevice deviceType == DEVICE_TYPE_USB_HEADSET.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_002, TestSize.Level4)
{
    DeviceType deviceType = DEVICE_TYPE_USB_HEADSET;
    DeviceRole deviceRole = INPUT_DEVICE;
    const std::string &address = "usb:1";
    EXPECT_EQ(audioDeviceStatus_->RehandlePnpDevice(deviceType, deviceRole, address), SUCCESS);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_003
 * @tc.desc  : Test HandleDpDevice deviceType != DEVICE_TYPE_DP.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_003, TestSize.Level4)
{
    DeviceType deviceType = DEVICE_TYPE_INVALID;
    std::string address = "00:11:22:33:44:55";
    CurrentActiveDevice().deviceType_ = DEVICE_TYPE_DP;
    EXPECT_EQ(audioDeviceStatus_->HandleDpDevice(deviceType, address), SUCCESS);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_004
 * @tc.desc  : Test HandleAccessoryDevice LoadAccessoryModule(defaulyAccessoryInfo) != SUCCESS.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_004, TestSize.Level4)
{
    DeviceType deviceType = DEVICE_TYPE_INVALID;
    std::string address = "00:11:22:33:44:55";
    audioDeviceStatus_->audioConfigManager_.deviceClassInfo_.clear();
    EXPECT_EQ(audioDeviceStatus_->HandleAccessoryDevice(deviceType, address), ERR_OPERATION_FAILED);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_005
 * @tc.desc  : Test HandleLocalDeviceConnected updatedDesc.deviceType_ == DEVICE_TYPE_ACCESSORY.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_005, TestSize.Level4)
{
    AudioDeviceDescriptor updatedDesc;
    updatedDesc.deviceType_ = DEVICE_TYPE_ACCESSORY;
    EXPECT_EQ(audioDeviceStatus_->HandleLocalDeviceConnected(updatedDesc), ERR_OPERATION_FAILED);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_006
 * @tc.desc  : Test HandleLocalDeviceDisconnected updatedDesc.deviceType_ == DEVICE_TYPE_ACCESSORY.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_006, TestSize.Level4)
{
    AudioDeviceDescriptor updatedDesc;
    updatedDesc.deviceType_ = DEVICE_TYPE_ACCESSORY;
    EXPECT_EQ(audioDeviceStatus_->HandleLocalDeviceDisconnected(updatedDesc), SUCCESS);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_007
 * @tc.desc  : Test HandleLocalDeviceDisconnected audioA2dpDevice_.DelHearingAidDevice(updatedDesc.macAddress_) != 0.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_007, TestSize.Level4)
{
    AudioDeviceDescriptor updatedDesc;
    updatedDesc.deviceType_ = DEVICE_TYPE_HEARING_AID;
    updatedDesc.macAddress_ = "00:11:22:33:44:55";
    std::string testMacAddress = "11:11:11:11:11:11";
    audioDeviceStatus_->audioA2dpDevice_.connectedHearingAidDeviceMap_[testMacAddress] = A2dpDeviceConfigInfo();
    audioDeviceStatus_->HandleLocalDeviceDisconnected(updatedDesc);
    EXPECT_EQ(audioDeviceStatus_->audioA2dpDevice_.connectedHearingAidDeviceMap_.size(), 1);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_008
 * @tc.desc  : Test LoadDpModule audioIOHandleMap_.CheckIOHandleExist(moduleInfo.name) == true.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_008, TestSize.Level4)
{
    AudioModuleInfo moduleInfo;
    moduleInfo.role = ROLE_SOURCE;
    moduleInfo.name = "testDpModule";
    audioDeviceStatus_->audioConfigManager_.deviceClassInfo_[ClassType::TYPE_DP] = { moduleInfo };
    AudioIOHandle ioHandle = 1;
    audioDeviceStatus_->audioIOHandleMap_.IOHandles_[moduleInfo.name] = ioHandle;
    std::string deviceInfo = "testDeviceInfo";
    EXPECT_EQ(audioDeviceStatus_->LoadDpModule(deviceInfo), SUCCESS);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_009
 * @tc.desc  : Test LoadAccessoryModule audioIOHandleMap_.CheckIOHandleExist(moduleInfo.name).
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_009, TestSize.Level4)
{
    AudioModuleInfo moduleInfo;
    moduleInfo.role = ROLE_SOURCE;
    moduleInfo.name = "testAccessoryModule";
    audioDeviceStatus_->audioConfigManager_.deviceClassInfo_[ClassType::TYPE_ACCESSORY] = { moduleInfo };
    std::string deviceInfo = "rate=480000";
    audioDeviceStatus_->audioIOHandleMap_.IOHandles_[moduleInfo.name] = 1;
    EXPECT_EQ(audioDeviceStatus_->LoadAccessoryModule(deviceInfo), SUCCESS);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_010
 * @tc.desc  : Test HandleSpecialDeviceType connectedHeadsetType != DEVICE_TYPE_NONE.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_010, TestSize.Level4)
{
    DeviceType devType = DEVICE_TYPE_EXTERN_CABLE;
    bool isConnected = true;
    std::string address = "00:11:22:33:44:55";
    DeviceRole role = INPUT_DEVICE;
    auto audioDeviceDescriptor = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_WIRED_HEADSET, role);
    audioDeviceStatus_->audioConnectedDevice_.connectedDevices_.emplace_back(audioDeviceDescriptor);
    audioDeviceStatus_->HandleSpecialDeviceType(devType, isConnected, address, role);
    EXPECT_FALSE(isConnected);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_011
 * @tc.desc  : Test OnBlockedStatusUpdated (*it)->capturerState == CAPTURER_RUNNING.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_011, TestSize.Level4)
{
    auto changeInfo = std::make_shared<AudioCapturerChangeInfo>();
    changeInfo->clientUID = 1;
    changeInfo->capturerState = CAPTURER_RUNNING;
    audioDeviceStatus_->streamCollector_.audioCapturerChangeInfos_.push_back(changeInfo);
    audioDeviceStatus_->audioPolicyServerHandler_.reset();

    DeviceType devType = DEVICE_TYPE_INVALID;
    DeviceBlockStatus status = DEVICE_BLOCKED;
    audioDeviceStatus_->OnBlockedStatusUpdated(devType, status);

    changeInfo->capturerState = CAPTURER_NEW;
    audioDeviceStatus_->OnBlockedStatusUpdated(devType, status);
    EXPECT_EQ(audioDeviceStatus_->streamCollector_.audioCapturerChangeInfos_.size(), 1);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_012
 * @tc.desc  : Test OnDeviceConfigurationChanged audioA2dpOffloadManager_ == nullptr.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_012, TestSize.Level4)
{
    DeviceType deviceType = DEVICE_TYPE_BLUETOOTH_A2DP;
    std::string macAddress = "00:11:22:33:44:55";
    std::string deviceName = "testDevice";
    AudioStreamInfo streamInfo = AudioStreamInfo();
    audioDeviceStatus_->audioActiveDevice_.AddActiveBtDevice(macAddress);
    audioDeviceStatus_->audioA2dpOffloadManager_ = nullptr;
    audioDeviceStatus_->OnDeviceConfigurationChanged(deviceType, macAddress, deviceName, streamInfo);
    EXPECT_EQ(audioDeviceStatus_->audioA2dpDevice_.connectedA2dpDeviceMap_.size(), 0);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_013
 * @tc.desc  : Test IsConfigurationUpdated audioStreamInfo.samplingRate != streamInfo.samplingRate.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_013, TestSize.Level4)
{
    DeviceType deviceType = DEVICE_TYPE_BLUETOOTH_A2DP;
    AudioStreamInfo streamInfo = AudioStreamInfo();
    streamInfo.samplingRate = SAMPLE_RATE_48000;
    streamInfo.format = AudioSampleFormat::SAMPLE_U8;
    streamInfo.channels = AudioChannel::CHANNEL_16;
    audioDeviceStatus_->audioActiveDevice_.AddActiveBtDevice("testBTDevice");
    A2dpDeviceConfigInfo config;
    config.streamInfo.samplingRate.insert(AudioSamplingRate::SAMPLE_RATE_44100);
    config.streamInfo.format = AudioSampleFormat::SAMPLE_S16LE;
    config.streamInfo.channelLayout.insert(AudioChannelLayout::CH_LAYOUT_MONO);
    audioDeviceStatus_->audioActiveDevice_.audioA2dpDevice_.connectedA2dpDeviceMap_["testBTDevice"] = config;
    EXPECT_TRUE(audioDeviceStatus_->IsConfigurationUpdated(deviceType, "testBTDevice", streamInfo));
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_014
 * @tc.desc  : Test GetDeviceTypeFromPin hdiPin == AUDIO_PIN_IN_UWB.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_014, TestSize.Level4)
{
    AudioPin hdiPin = AudioPin::AUDIO_PIN_IN_UWB;
    DeviceType deviceType = audioDeviceStatus_->GetDeviceTypeFromPin(hdiPin);
    EXPECT_EQ(deviceType, DEVICE_TYPE_ACCESSORY);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_015
 * @tc.desc  : Test OnDeviceStatusUpdated deviceRole != DeviceRole::INPUT_DEVICE.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_015, TestSize.Level4)
{
    DStatusInfo statusInfo;
    statusInfo.isConnected = false;
    std::string testNetworkId = "testNetworkId";
    strncpy_s(statusInfo.networkId, NETWORK_ID_SIZE, testNetworkId.c_str(), NETWORK_ID_SIZE - 1);
    statusInfo.hdiPin = AudioPin::AUDIO_PIN_OUT_SPEAKER;
    bool isStop = false;
    audioDeviceStatus_->audioA2dpOffloadManager_.reset();
    audioDeviceStatus_->OnDeviceStatusUpdated(statusInfo, isStop);
    EXPECT_FALSE(audioDeviceStatus_->remoteCapturerSwitch_);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_016
 * @tc.desc  : Test HandleDistributedDeviceUpdate
               audioConnectedDevice_.GetConnectedDeviceByType(networkId, devType) != nullptr.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_016, TestSize.Level4)
{
    DStatusInfo statusInfo;
    statusInfo.isConnected = true;
    std::string testNetworkId = "testNetworkId";
    strncpy_s(statusInfo.networkId, NETWORK_ID_SIZE, testNetworkId.c_str(), NETWORK_ID_SIZE - 1);
    statusInfo.hdiPin = AudioPin::AUDIO_PIN_OUT_SPEAKER;
    std::vector<std::shared_ptr<AudioDeviceDescriptor>> descForCb;
    AudioStreamDeviceChangeReasonExt reason;
    auto deviceDesc = std::make_shared<AudioDeviceDescriptor>();
    deviceDesc->deviceType_ = DEVICE_TYPE_SPEAKER;
    deviceDesc->networkId_ = "testNetworkId";
    audioDeviceStatus_->audioConnectedDevice_.connectedDevices_.push_back(deviceDesc);
    EXPECT_NE(audioDeviceStatus_->HandleDistributedDeviceUpdate(statusInfo, descForCb, reason), ERROR);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_017
 * @tc.desc  : Test AddEarpiece audioConfigManager_.GetHasEarpiece() == false
               and audioConnectedDevice_.GetConnectedDeviceByType(DEVICE_TYPE_SPEAKER) == nullptr.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_017, TestSize.Level4)
{
    audioDeviceStatus_->audioConfigManager_.hasEarpiece_ = false;
    audioDeviceStatus_->AddEarpiece();

    audioDeviceStatus_->audioConfigManager_.hasEarpiece_ = true;
    audioDeviceStatus_->audioConnectedDevice_.connectedDevices_.clear();
    audioDeviceStatus_->AddEarpiece();
    EXPECT_FALSE(audioDeviceStatus_->audioDeviceManager_.connectedDevices_.empty());
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_018
 * @tc.desc  : Test OnServiceConnected device.first != ClassType::TYPE_PRIMARY and result != SUCCESS.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_018, TestSize.Level4)
{
    std::list<AudioModuleInfo> deviceClassInfo = {};
    audioDeviceStatus_->audioConfigManager_.deviceClassInfo_[ClassType::TYPE_FILE_IO] = deviceClassInfo;
    AudioServiceIndex serviceIndex = AUDIO_SERVICE_INDEX;
    EXPECT_EQ(audioDeviceStatus_->OnServiceConnected(serviceIndex), ERROR);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_019
 * @tc.desc  : Test OnForcedDeviceSelected dec->deviceRole_ != DeviceRole::OUTPUT_DEVICE.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_019, TestSize.Level4)
{
    DeviceType devType = DEVICE_TYPE_SPEAKER;
    std::string macAddress = "00:11:22:33:44:55";
    auto dec1 = std::make_shared<AudioDeviceDescriptor>(devType, DeviceRole::OUTPUT_DEVICE);
    dec1->macAddress_ = macAddress;
    dec1->isEnable_ = false;
    auto dec2 = std::make_shared<AudioDeviceDescriptor>(devType, DeviceRole::OUTPUT_DEVICE);
    dec2->macAddress_ = macAddress;
    dec2->isEnable_ = false;
    audioDeviceStatus_->audioDeviceManager_.connectedDevices_ = { dec1, dec2 };
    audioDeviceStatus_->OnForcedDeviceSelected(devType, macAddress);
    auto audioDeviceDescriptors = audioDeviceStatus_->audioDeviceManager_.connectedDevices_;
    EXPECT_NE(audioDeviceStatus_->audioDeviceCommon_.DeviceParamsCheck(DeviceRole::OUTPUT_DEVICE,
        audioDeviceDescriptors), SUCCESS);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_020
 * @tc.desc  : Test OnDeviceStatusUpdated !isActualConnection
               && audioDeviceManager_.IsConnectedDevices(devDesc) == true.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_020, TestSize.Level4)
{
    AudioDeviceDescriptor updatedDesc;
    updatedDesc.deviceType_ = DEVICE_TYPE_SPEAKER;
    updatedDesc.networkId_ = "testNetworkId";
    updatedDesc.macAddress_ = "00:11:22:33:44:55";
    updatedDesc.connectState_ = CONNECTED;
    auto devDesc = make_shared<AudioDeviceDescriptor>(updatedDesc);
    audioDeviceStatus_->audioDeviceManager_.connectedDevices_.push_back(devDesc);
    DeviceType devType = DEVICE_TYPE_SPEAKER;
    std::string macAddress = "00:11:22:33:44:55";
    std::string deviceName = "testDeviceName";
    bool isActualConnection = false;
    AudioStreamInfo streamInfo;
    bool isConnected = true;
    audioDeviceStatus_->audioDeviceManager_.virtualDevices_.clear();
    audioDeviceStatus_->OnDeviceStatusUpdated(updatedDesc, devType, macAddress,
        deviceName, isActualConnection, streamInfo, isConnected);
    EXPECT_EQ(audioDeviceStatus_->audioDeviceManager_.virtualDevices_.size(), 1);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_022
 * @tc.desc  : Test OnDeviceInfoUpdated command == ENABLE_UPDATE && !desc.isEnable_
 *             && desc.deviceType_ == DEVICE_TYPE_BLUETOOTH_A2DP
 *             && audioActiveDevice_.GetCurrentOutputDeviceMacAddr() == desc.macAddress_.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_022, TestSize.Level4)
{
    AudioDeviceDescriptor desc;
    desc.macAddress_ = "00:11:22:33:44:55";
    desc.isEnable_ = false;
    desc.deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    DeviceInfoUpdateCommand command = ENABLE_UPDATE;
    audioDeviceStatus_->audioA2dpOffloadManager_.reset();
    CurrentActiveDevice().macAddress_ = desc.macAddress_;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    CurrentActiveDevice().macAddress_ = "";
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    desc.deviceType_ = DEVICE_TYPE_EARPIECE;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    desc.isEnable_ = true;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    CurrentActiveDevice().macAddress_ = desc.macAddress_;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    desc.deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    desc.isEnable_ = false;
    desc.deviceType_ = DEVICE_TYPE_EARPIECE;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    desc.isEnable_ = true;
    desc.deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    CurrentActiveDevice().macAddress_ = "";
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));

    command = USAGE_UPDATE;
    audioDeviceStatus_->audioA2dpOffloadManager_ = std::make_shared<AudioA2dpOffloadManager>();
    desc.deviceType_ = DEVICE_TYPE_EARPIECE;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    CurrentActiveDevice().macAddress_ = desc.macAddress_;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    desc.deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    desc.isEnable_ = false;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    desc.deviceType_ = DEVICE_TYPE_EARPIECE;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    CurrentActiveDevice().macAddress_ = "";
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    desc.deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
    desc.isEnable_ = true;
    EXPECT_NO_THROW(audioDeviceStatus_->OnDeviceInfoUpdated(desc, command));
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_024
 * @tc.desc  : Test OnPreferredStateUpdated updateCommand != ENABLE_UPDATE.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_024, TestSize.Level4)
{
    AudioDeviceDescriptor desc;
    desc.isEnable_ = true;
    DeviceInfoUpdateCommand updateCommand = EXCEPTION_FLAG_UPDATE;
    AudioStreamDeviceChangeReasonExt reason;
    audioDeviceStatus_->OnPreferredStateUpdated(desc, updateCommand, reason);

    updateCommand = USAGE_UPDATE;
    audioDeviceStatus_->OnPreferredStateUpdated(desc, updateCommand, reason);
    EXPECT_EQ(reason, AudioStreamDeviceChangeReason::UNKNOWN);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_026
 * @tc.desc  : Test HandleOfflineDistributedDevice AudioPolicyUtils::GetInstance()
 *             .GetDeviceRole(deviceDesc->deviceType_) == DeviceRole::INPUT_DEVICE.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_026, TestSize.Level4)
{
    auto desc = std::make_shared<AudioDeviceDescriptor>();
    desc->networkId_ = "testNetworkId";
    desc->deviceType_ = DEVICE_TYPE_MIC;
    audioDeviceStatus_->audioConnectedDevice_.connectedDevices_ = { desc };
    audioDeviceStatus_->HandleOfflineDistributedDevice();
    EXPECT_TRUE(audioDeviceStatus_->remoteCapturerSwitch_);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_027
 * @tc.desc  : Test RestoreNewA2dpPort ioHandle == HDI_INVALID_ID.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_027, TestSize.Level4)
{
    std::vector<std::shared_ptr<AudioStreamDescriptor>> streamDescs;
    AudioModuleInfo moduleInfo;
    std::string currentActivePort = "";
    AudioPolicyManagerFactory::GetAudioPolicyManager().ConnectServiceAdapter();
    EXPECT_EQ(audioDeviceStatus_->RestoreNewA2dpPort(streamDescs, moduleInfo, currentActivePort), ERROR);
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_028
 * @tc.desc  : Test OnPreferredStateUpdated.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_028, TestSize.Level4)
{
    AudioDeviceDescriptor desc;
    desc.isEnable_ = true;
    desc.deviceCategory_ = BT_HEADPHONE;
    desc.deviceType_ = DEVICE_TYPE_NEARLINK;
    DeviceInfoUpdateCommand updateCommand = CATEGORY_UPDATE;
    AudioStreamDeviceChangeReasonExt::ExtEnum newDevice =
        AudioStreamDeviceChangeReasonExt::ExtEnum::NEW_DEVICE_AVAILABLE;
    AudioStreamDeviceChangeReasonExt reason(newDevice);
    audioDeviceStatus_->OnPreferredStateUpdated(desc, updateCommand, reason);
    EXPECT_EQ(reason, AudioStreamDeviceChangeReason::NEW_DEVICE_AVAILABLE);

    desc.deviceCategory_ = BT_HEADPHONE;
    desc.deviceType_ = DEVICE_TYPE_DP;
    audioDeviceStatus_->OnPreferredStateUpdated(desc, updateCommand, reason);
    EXPECT_EQ(reason, AudioStreamDeviceChangeReason::NEW_DEVICE_AVAILABLE);

    desc.deviceCategory_ = CATEGORY_DEFAULT;
    desc.deviceType_ = DEVICE_TYPE_NEARLINK;
    audioDeviceStatus_->OnPreferredStateUpdated(desc, updateCommand, reason);
    EXPECT_EQ(reason, AudioStreamDeviceChangeReason::NEW_DEVICE_AVAILABLE);

    desc.deviceCategory_ = CATEGORY_DEFAULT;
    desc.deviceType_ = DEVICE_TYPE_DP;
    audioDeviceStatus_->OnPreferredStateUpdated(desc, updateCommand, reason);
    EXPECT_EQ(reason, AudioStreamDeviceChangeReason::NEW_DEVICE_AVAILABLE);
}

#ifdef MULTI_BUS_ENABLE
/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: AudioDeviceStatus_029
 * @tc.desc  : Test AddDevice sets isSupportMultiZone.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceStatus_029, TestSize.Level4)
{
    PolicyAdapterInfo adapterInfo;
    AdapterDeviceInfo speakerInfo;
    speakerInfo.name_ = "Speaker";
    speakerInfo.type_ = DEVICE_TYPE_SPEAKER;
    speakerInfo.role_ = OUTPUT_DEVICE;
    audioDeviceStatus_->AddDevice(adapterInfo, speakerInfo);

    AdapterDeviceInfo micInfo;
    micInfo.name_ = "Built_in_mic";
    micInfo.type_ = DEVICE_TYPE_MIC;
    micInfo.role_ = INPUT_DEVICE;
    audioDeviceStatus_->AddDevice(adapterInfo, micInfo);

    auto &devices = audioDeviceStatus_->audioConnectedDevice_.connectedDevices_;
    for (auto &desc : devices) {
        if (desc->deviceType_ == DEVICE_TYPE_SPEAKER) {
            EXPECT_TRUE(desc->isSupportMultiZone_);
        } else if (desc->deviceType_ == DEVICE_TYPE_MIC) {
            EXPECT_FALSE(desc->isSupportMultiZone_);
        }
    }
}
#endif

/**
 * @tc.name  : Test AudioDeviceDescriptor split capability.
 * @tc.number: AudioDeviceDescriptor_SplitSupport_001
 * @tc.desc  : Test IsSplitSupported for local output devices.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, AudioDeviceDescriptor_SplitSupport_001, TestSize.Level4)
{
    AudioDeviceDescriptor a2dp(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    EXPECT_TRUE(a2dp.IsSplitSupported());

    AudioDeviceDescriptor input(DEVICE_TYPE_BLUETOOTH_A2DP, INPUT_DEVICE);
    EXPECT_FALSE(input.IsSplitSupported());

    AudioDeviceDescriptor remote(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    remote.networkId_ = "remote";
    EXPECT_FALSE(remote.IsSplitSupported());

    AudioDeviceDescriptor fileSink(DEVICE_TYPE_FILE_SINK, OUTPUT_DEVICE);
    EXPECT_FALSE(fileSink.IsSplitSupported());

    AudioDeviceDescriptor car(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    car.deviceCategory_ = BT_CAR;
    EXPECT_FALSE(car.IsSplitSupported());
}

/**
 * @tc.name  : Test AudioDeviceStatus.
 * @tc.number: CheckNeedExclude_001
 * @tc.desc  : Test OnDeviceStatusUpdated bluetooth disconnect, isNeedExclude==false.
 *             Cover branch: if(isNeedExclude) false. Verify visibleMode_ == GLOBAL_VISIBLE.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, CheckNeedExclude_001, TestSize.Level4)
{
    AudioDeviceDescriptor updatedDesc;
    updatedDesc.deviceType_ = DEVICE_TYPE_BLUETOOTH_A2DP;
    updatedDesc.networkId_ = LOCAL_NETWORK_ID;
    updatedDesc.macAddress_ = "00:11:22:33:44:55";
    bool isActualConnection = true;
    AudioStreamInfo streamInfo;
    bool isConnected = false;
    audioDeviceStatus_->OnDeviceStatusUpdated(updatedDesc, updatedDesc.deviceType_,
        updatedDesc.macAddress_, "", isActualConnection, streamInfo, isConnected);
    EXPECT_EQ(updatedDesc.visibleMode_, GLOBAL_VISIBLE);
}

/**
 * @tc.name  : Test AudioDeviceManager::IsScoConnected.
 * @tc.number: IsScoConnected_001
 * @tc.desc  : IsScoConnected returns true only for an enabled, connected SCO OUTPUT device with
 *             a matching MAC address; returns false for mismatched mac, input role, disabled,
 *             non-connected, or non-SCO device types, and for an empty device list.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, IsScoConnected_001, TestSize.Level4)
{
    auto &deviceManager = audioDeviceStatus_->audioDeviceManager_;
    auto saved = deviceManager.connectedDevices_;
    auto makeSco = [](DeviceRole role, bool enable, ConnectState state, const std::string &mac) {
        auto desc = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_SCO, role);
        desc->macAddress_ = mac;
        desc->isEnable_ = enable;
        desc->connectState_ = state;
        return desc;
    };

    deviceManager.connectedDevices_.clear();
    EXPECT_FALSE(deviceManager.IsScoConnected("00:11:22:33:44:00"));

    auto scoOut = makeSco(OUTPUT_DEVICE, true, CONNECTED, "00:11:22:33:44:01");
    deviceManager.connectedDevices_.push_back(scoOut);
    EXPECT_TRUE(deviceManager.IsScoConnected("00:11:22:33:44:01"));
    EXPECT_FALSE(deviceManager.IsScoConnected("00:11:22:33:44:99"));

    deviceManager.connectedDevices_.push_back(makeSco(INPUT_DEVICE, true, CONNECTED, "00:11:22:33:44:02"));
    EXPECT_FALSE(deviceManager.IsScoConnected("00:11:22:33:44:02"));

    deviceManager.connectedDevices_.push_back(makeSco(OUTPUT_DEVICE, false, CONNECTED, "00:11:22:33:44:03"));
    EXPECT_FALSE(deviceManager.IsScoConnected("00:11:22:33:44:03"));

    deviceManager.connectedDevices_.push_back(
        makeSco(OUTPUT_DEVICE, true, VIRTUAL_CONNECTED, "00:11:22:33:44:04"));
    EXPECT_FALSE(deviceManager.IsScoConnected("00:11:22:33:44:04"));

    auto a2dp = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_BLUETOOTH_A2DP, OUTPUT_DEVICE);
    a2dp->macAddress_ = "00:11:22:33:44:05";
    a2dp->isEnable_ = true;
    a2dp->connectState_ = CONNECTED;
    deviceManager.connectedDevices_.push_back(a2dp);
    EXPECT_FALSE(deviceManager.IsScoConnected("00:11:22:33:44:05"));

    deviceManager.connectedDevices_.push_back(nullptr);
    EXPECT_FALSE(deviceManager.IsScoConnected("00:11:22:33:44:06"));

    deviceManager.connectedDevices_ = saved;
}

/**
 * @tc.name  : Test AudioDeviceManager::GetDefaultAvailableDevicesByUsage.
 * @tc.number: GetDefaultAvailableDevicesByUsage_001
 * @tc.desc  : Test MEDIA_INPUT_DEVICES with a local mic present in connectedDevices_.
 *             Under MULTI_BUS_ENABLE the local mic is taken from connectedDevices_;
 *             otherwise the default mic (defalutMic_) is used.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, GetDefaultAvailableDevicesByUsage_001, TestSize.Level4)
{
    auto &deviceManager = audioDeviceStatus_->audioDeviceManager_;
    auto savedDevices = deviceManager.connectedDevices_;
    auto savedMic = deviceManager.defalutMic_;
    deviceManager.connectedDevices_.clear();

    auto localMic = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_MIC, INPUT_DEVICE);
    localMic->networkId_ = LOCAL_NETWORK_ID;
    localMic->deviceId_ = 2001;
    deviceManager.connectedDevices_.push_back(localMic);
    deviceManager.defalutMic_ = localMic;

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result;
    deviceManager.GetDefaultAvailableDevicesByUsage(MEDIA_INPUT_DEVICES, result);
    EXPECT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_MIC);
    EXPECT_EQ(result[0]->networkId_, LOCAL_NETWORK_ID);

    deviceManager.connectedDevices_ = savedDevices;
    deviceManager.defalutMic_ = savedMic;
}

/**
 * @tc.name  : Test AudioDeviceManager::GetDefaultAvailableDevicesByUsage.
 * @tc.number: GetDefaultAvailableDevicesByUsage_002
 * @tc.desc  : Test MEDIA_INPUT_DEVICES with only a remote mic in connectedDevices_.
 *             The remote mic is added by the remote loop; no local mic is added.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, GetDefaultAvailableDevicesByUsage_002, TestSize.Level4)
{
    auto &deviceManager = audioDeviceStatus_->audioDeviceManager_;
    auto savedDevices = deviceManager.connectedDevices_;
    auto savedMic = deviceManager.defalutMic_;
    deviceManager.connectedDevices_.clear();
    deviceManager.defalutMic_ = nullptr;

    auto remoteMic = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_MIC, INPUT_DEVICE);
    remoteMic->networkId_ = "remoteNetworkId";
    remoteMic->deviceId_ = 2002;
    deviceManager.connectedDevices_.push_back(remoteMic);

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result;
    deviceManager.GetDefaultAvailableDevicesByUsage(MEDIA_INPUT_DEVICES, result);
    EXPECT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_MIC);
    EXPECT_EQ(result[0]->networkId_, "remoteNetworkId");

    deviceManager.connectedDevices_ = savedDevices;
    deviceManager.defalutMic_ = savedMic;
}

/**
 * @tc.name  : Test AudioDeviceManager::GetDefaultAvailableDevicesByUsage.
 * @tc.number: GetDefaultAvailableDevicesByUsage_003
 * @tc.desc  : Test MEDIA_INPUT_DEVICES with empty connectedDevices_ and null defalutMic_.
 *             Result should be empty.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, GetDefaultAvailableDevicesByUsage_003, TestSize.Level4)
{
    auto &deviceManager = audioDeviceStatus_->audioDeviceManager_;
    auto savedDevices = deviceManager.connectedDevices_;
    auto savedMic = deviceManager.defalutMic_;
    deviceManager.connectedDevices_.clear();
    deviceManager.defalutMic_ = nullptr;

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result;
    deviceManager.GetDefaultAvailableDevicesByUsage(MEDIA_INPUT_DEVICES, result);
    EXPECT_TRUE(result.empty());

    deviceManager.connectedDevices_ = savedDevices;
    deviceManager.defalutMic_ = savedMic;
}

/**
 * @tc.name  : Test AudioDeviceManager::GetDefaultAvailableDevicesByUsage.
 * @tc.number: GetDefaultAvailableDevicesByUsage_004
 * @tc.desc  : Test CALL_INPUT_DEVICES with a local mic present. The local mic is added.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, GetDefaultAvailableDevicesByUsage_004, TestSize.Level4)
{
    auto &deviceManager = audioDeviceStatus_->audioDeviceManager_;
    auto savedDevices = deviceManager.connectedDevices_;
    auto savedMic = deviceManager.defalutMic_;
    deviceManager.connectedDevices_.clear();

    auto localMic = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_MIC, INPUT_DEVICE);
    localMic->networkId_ = LOCAL_NETWORK_ID;
    localMic->deviceId_ = 2004;
    deviceManager.connectedDevices_.push_back(localMic);
    deviceManager.defalutMic_ = localMic;

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result;
    deviceManager.GetDefaultAvailableDevicesByUsage(CALL_INPUT_DEVICES, result);
    EXPECT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_MIC);
    EXPECT_EQ(result[0]->networkId_, LOCAL_NETWORK_ID);

    deviceManager.connectedDevices_ = savedDevices;
    deviceManager.defalutMic_ = savedMic;
}

/**
 * @tc.name  : Test AudioDeviceManager::GetDefaultAvailableDevicesByUsage.
 * @tc.number: GetDefaultAvailableDevicesByUsage_005
 * @tc.desc  : Test MEDIA_OUTPUT_DEVICES with a speaker present. The speaker is added.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, GetDefaultAvailableDevicesByUsage_005, TestSize.Level4)
{
    auto &deviceManager = audioDeviceStatus_->audioDeviceManager_;
    auto savedDevices = deviceManager.connectedDevices_;
    auto savedSpeaker = deviceManager.speaker_;
    deviceManager.connectedDevices_.clear();

    auto localSpeaker = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    localSpeaker->networkId_ = LOCAL_NETWORK_ID;
    localSpeaker->deviceId_ = 2005;
    deviceManager.speaker_ = localSpeaker;

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result;
    deviceManager.GetDefaultAvailableDevicesByUsage(MEDIA_OUTPUT_DEVICES, result);
    EXPECT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_SPEAKER);

    deviceManager.connectedDevices_ = savedDevices;
    deviceManager.speaker_ = savedSpeaker;
}

/**
 * @tc.name  : Test AudioDeviceManager::GetDefaultAvailableDevicesByUsage.
 * @tc.number: GetDefaultAvailableDevicesByUsage_006
 * @tc.desc  : Test MEDIA_INPUT_DEVICES with a non-mic local device and a remote mic.
 *             The non-mic local device is skipped; only the remote mic is added.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, GetDefaultAvailableDevicesByUsage_006, TestSize.Level4)
{
    auto &deviceManager = audioDeviceStatus_->audioDeviceManager_;
    auto savedDevices = deviceManager.connectedDevices_;
    auto savedMic = deviceManager.defalutMic_;
    deviceManager.connectedDevices_.clear();
    deviceManager.defalutMic_ = nullptr;

    auto localSpeaker = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    localSpeaker->networkId_ = LOCAL_NETWORK_ID;
    localSpeaker->deviceId_ = 2006;
    deviceManager.connectedDevices_.push_back(localSpeaker);

    auto remoteMic = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_MIC, INPUT_DEVICE);
    remoteMic->networkId_ = "remoteNetworkId";
    remoteMic->deviceId_ = 2007;
    deviceManager.connectedDevices_.push_back(remoteMic);

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result;
    deviceManager.GetDefaultAvailableDevicesByUsage(MEDIA_INPUT_DEVICES, result);
    EXPECT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0]->deviceType_, DEVICE_TYPE_MIC);
    EXPECT_EQ(result[0]->networkId_, "remoteNetworkId");

    deviceManager.connectedDevices_ = savedDevices;
    deviceManager.defalutMic_ = savedMic;
}

#ifdef MULTI_BUS_ENABLE
/**
 * @tc.name  : Test AudioDeviceManager::GetDefaultAvailableDevicesByUsage under MULTI_BUS_ENABLE.
 * @tc.number: GetDefaultAvailableDevicesByUsage_MultiBus_001
 * @tc.desc  : Test MEDIA_INPUT_DEVICES when defalutMic_ is nullptr but local mics exist in
 *             connectedDevices_. All local mics must be added from connectedDevices_ (bug fix).
 */
HWTEST_F(AudioDeviceStatusExtendedTest, GetDefaultAvailableDevicesByUsage_MultiBus_001, TestSize.Level4)
{
    auto &deviceManager = audioDeviceStatus_->audioDeviceManager_;
    auto savedDevices = deviceManager.connectedDevices_;
    auto savedMic = deviceManager.defalutMic_;
    deviceManager.connectedDevices_.clear();
    deviceManager.defalutMic_ = nullptr;

    auto localMic1 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_MIC, INPUT_DEVICE);
    localMic1->networkId_ = LOCAL_NETWORK_ID;
    localMic1->deviceId_ = 2101;
    deviceManager.connectedDevices_.push_back(localMic1);

    auto localMic2 = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_MIC, INPUT_DEVICE);
    localMic2->networkId_ = LOCAL_NETWORK_ID;
    localMic2->deviceId_ = 2102;
    deviceManager.connectedDevices_.push_back(localMic2);

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result;
    deviceManager.GetDefaultAvailableDevicesByUsage(MEDIA_INPUT_DEVICES, result);
    EXPECT_EQ(result.size(), 2u);
    for (const auto &desc : result) {
        EXPECT_EQ(desc->deviceType_, DEVICE_TYPE_MIC);
        EXPECT_EQ(desc->networkId_, LOCAL_NETWORK_ID);
    }

    deviceManager.connectedDevices_ = savedDevices;
    deviceManager.defalutMic_ = savedMic;
}

/**
 * @tc.name  : Test AudioDeviceManager::GetDefaultAvailableDevicesByUsage under MULTI_BUS_ENABLE.
 * @tc.number: GetDefaultAvailableDevicesByUsage_MultiBus_002
 * @tc.desc  : Test MEDIA_INPUT_DEVICES with local mics, a remote mic and a local non-mic device.
 *             Only local mics are added by the local loop; the remote mic by the remote loop.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, GetDefaultAvailableDevicesByUsage_MultiBus_002, TestSize.Level4)
{
    auto &deviceManager = audioDeviceStatus_->audioDeviceManager_;
    auto savedDevices = deviceManager.connectedDevices_;
    auto savedMic = deviceManager.defalutMic_;
    deviceManager.connectedDevices_.clear();
    deviceManager.defalutMic_ = nullptr;

    auto localMic = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_MIC, INPUT_DEVICE);
    localMic->networkId_ = LOCAL_NETWORK_ID;
    localMic->deviceId_ = 2111;
    deviceManager.connectedDevices_.push_back(localMic);

    auto remoteMic = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_MIC, INPUT_DEVICE);
    remoteMic->networkId_ = "remoteNetworkId";
    remoteMic->deviceId_ = 2112;
    deviceManager.connectedDevices_.push_back(remoteMic);

    auto localSpeaker = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE);
    localSpeaker->networkId_ = LOCAL_NETWORK_ID;
    localSpeaker->deviceId_ = 2113;
    deviceManager.connectedDevices_.push_back(localSpeaker);

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result;
    deviceManager.GetDefaultAvailableDevicesByUsage(MEDIA_INPUT_DEVICES, result);
    EXPECT_EQ(result.size(), 2u);
    int32_t localMicCount = 0;
    int32_t remoteMicCount = 0;
    for (const auto &desc : result) {
        if (desc->networkId_ == LOCAL_NETWORK_ID) {
            EXPECT_EQ(desc->deviceType_, DEVICE_TYPE_MIC);
            localMicCount++;
        } else if (desc->networkId_ == "remoteNetworkId") {
            EXPECT_EQ(desc->deviceType_, DEVICE_TYPE_MIC);
            remoteMicCount++;
        }
    }
    EXPECT_EQ(localMicCount, 1);
    EXPECT_EQ(remoteMicCount, 1);

    deviceManager.connectedDevices_ = savedDevices;
    deviceManager.defalutMic_ = savedMic;
}
#endif

#ifndef MULTI_BUS_ENABLE
/**
 * @tc.name  : Test AudioDeviceManager::GetDefaultAvailableDevicesByUsage without MULTI_BUS_ENABLE.
 * @tc.number: GetDefaultAvailableDevicesByUsage_NonMultiBus_001
 * @tc.desc  : Test MEDIA_INPUT_DEVICES uses defalutMic_ and ignores other local mics in
 *             connectedDevices_ that are not the default mic.
 */
HWTEST_F(AudioDeviceStatusExtendedTest, GetDefaultAvailableDevicesByUsage_NonMultiBus_001, TestSize.Level4)
{
    auto &deviceManager = audioDeviceStatus_->audioDeviceManager_;
    auto savedDevices = deviceManager.connectedDevices_;
    auto savedMic = deviceManager.defalutMic_;
    deviceManager.connectedDevices_.clear();

    auto defaultMic = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_MIC, INPUT_DEVICE);
    defaultMic->networkId_ = LOCAL_NETWORK_ID;
    defaultMic->deviceId_ = 2201;
    deviceManager.defalutMic_ = defaultMic;

    auto otherLocalMic = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_MIC, INPUT_DEVICE);
    otherLocalMic->networkId_ = LOCAL_NETWORK_ID;
    otherLocalMic->deviceId_ = 2202;
    deviceManager.connectedDevices_.push_back(otherLocalMic);

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result;
    deviceManager.GetDefaultAvailableDevicesByUsage(MEDIA_INPUT_DEVICES, result);
    EXPECT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0]->deviceId_, 2201);

    deviceManager.connectedDevices_ = savedDevices;
    deviceManager.defalutMic_ = savedMic;
}

/**
 * @tc.name  : Test AudioDeviceManager::GetDefaultAvailableDevicesByUsage without MULTI_BUS_ENABLE.
 * @tc.number: GetDefaultAvailableDevicesByUsage_NonMultiBus_002
 * @tc.desc  : Test MEDIA_INPUT_DEVICES when defalutMic_ is nullptr. No local mic is added even
 *             if one exists in connectedDevices_ (default path relies on defalutMic_ only).
 */
HWTEST_F(AudioDeviceStatusExtendedTest, GetDefaultAvailableDevicesByUsage_NonMultiBus_002, TestSize.Level4)
{
    auto &deviceManager = audioDeviceStatus_->audioDeviceManager_;
    auto savedDevices = deviceManager.connectedDevices_;
    auto savedMic = deviceManager.defalutMic_;
    deviceManager.connectedDevices_.clear();
    deviceManager.defalutMic_ = nullptr;

    auto localMic = std::make_shared<AudioDeviceDescriptor>(DEVICE_TYPE_MIC, INPUT_DEVICE);
    localMic->networkId_ = LOCAL_NETWORK_ID;
    localMic->deviceId_ = 2211;
    deviceManager.connectedDevices_.push_back(localMic);

    std::vector<std::shared_ptr<AudioDeviceDescriptor>> result;
    deviceManager.GetDefaultAvailableDevicesByUsage(MEDIA_INPUT_DEVICES, result);
    EXPECT_TRUE(result.empty());

    deviceManager.connectedDevices_ = savedDevices;
    deviceManager.defalutMic_ = savedMic;
}
#endif

} // namespace AudioStandard
} // namespace OHOS