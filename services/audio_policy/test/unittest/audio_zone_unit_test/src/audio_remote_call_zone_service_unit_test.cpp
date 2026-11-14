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

#include "audio_remote_call_zone_service_unit_test.h"
#include "audio_errors.h"
#include "audio_policy_log.h"
#include "audio_zone.h"
#include "audio_device_info.h"
#include "audio_connected_device.h"
#include "audio_pipe_manager.h"
#include "audio_stream_types.h"
#include "audio_stream_descriptor.h"

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

void AudioRemoteCallZoneServiceUnitTest::SetUpTestCase(void) {}
void AudioRemoteCallZoneServiceUnitTest::TearDownTestCase(void) {}
void AudioRemoteCallZoneServiceUnitTest::SetUp(void)
{
    AudioZoneService::GetInstance().Init(DelayedSingleton<AudioPolicyServerHandler>::GetInstance(),
        std::make_shared<AudioInterruptService>());
}
void AudioRemoteCallZoneServiceUnitTest::TearDown(void) {}

static void ClearZone()
{
    auto zoneList = AudioZoneService::GetInstance().GetAllAudioZone();
    for (auto &zone : zoneList) {
        AudioZoneService::GetInstance().ReleaseAudioZone(zone->zoneId_);
    }
}

static int32_t CreateRemoteCallZone()
{
    AudioZoneContext context;
    return AudioZoneService::GetInstance().CreateAudioZone(REMOTE_CALL_ZONE_NAME, context, 0);
}

static std::shared_ptr<AudioDeviceDescriptor> AddRemoteCallConnectedDevice(const std::string &networkId,
    DeviceType deviceType, DeviceRole deviceRole, bool supportSharing)
{
    auto device = std::make_shared<AudioDeviceDescriptor>(deviceType, deviceRole);
    device->networkId_ = networkId;
    device->isSupportCommunicationSharing_ = supportSharing;
    device->isSupportMultiZone_ = true;
    AudioConnectedDevice::GetInstance().AddConnectedDevice(device);
    return device;
}

static sptr<AudioRendererFilter> MakeRendererFilter(int32_t uid, StreamUsage usage, int32_t streamId)
{
    sptr<AudioRendererFilter> filter = new AudioRendererFilter();
    filter->uid = uid;
    filter->rendererInfo.streamUsage = usage;
    filter->streamId = streamId;
    return filter;
}

static void BindUidUsageToZone(int32_t zoneId, int32_t uid, StreamUsage usage)
{
    std::set<AudioZoneStream> streams = { AudioZoneStream(usage) };
    AudioZoneService::GetInstance().AddUidStreamsToAudioZone(zoneId, uid, streams);
}

static constexpr int32_t TEST_UID = 2001;
static constexpr uint32_t TEST_STREAM_ID = 3001;
static constexpr uint32_t MODEM_SESSION_ID = 4001;

/**
 * @tc.name  : Test BindSelectedDevicesToZone.
 * @tc.number: BindSelectedDevicesToZone_001
 * @tc.desc  : Test if-branch (usage == STREAM_USAGE_VOICE_MODEM_COMMUNICATION) true,
 *             streamId is added to zone via AddStreamIdToAudioZone.
 */
HWTEST_F(AudioRemoteCallZoneServiceUnitTest, BindSelectedDevicesToZone_001, TestSize.Level1)
{
    ClearZone();
    int32_t zoneId = CreateRemoteCallZone();
    ASSERT_GT(zoneId, 0);
    auto device = AddRemoteCallConnectedDevice("NET_BIND_001", DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE, true);
    AddRemoteCallConnectedDevice("NET_BIND_001", DEVICE_TYPE_MIC, INPUT_DEVICE, true);
    uint32_t streamId = 1001;
    int32_t ret = AudioRemoteCallZoneService::GetInstance().BindSelectedDevicesToZone(
        zoneId, device, TEST_UID, STREAM_USAGE_VOICE_MODEM_COMMUNICATION, streamId);
    EXPECT_EQ(ret, SUCCESS);
    auto zone = AudioZoneService::GetInstance().FindZone(zoneId);
    ASSERT_NE(zone, nullptr);
    AudioZoneBindKey streamKey(INVALID_UID, "", streamId, AudioZoneStream(STREAM_USAGE_INVALID));
    EXPECT_TRUE(zone->IsContainKey(streamKey));
    AudioConnectedDevice::GetInstance().DelConnectedDevice("NET_BIND_001", DEVICE_TYPE_SPEAKER);
    AudioConnectedDevice::GetInstance().DelConnectedDevice("NET_BIND_001", DEVICE_TYPE_MIC);
}

/**
 * @tc.name  : Test BindSelectedDevicesToZone.
 * @tc.number: BindSelectedDevicesToZone_002
 * @tc.desc  : Test else-branch (usage != STREAM_USAGE_VOICE_MODEM_COMMUNICATION),
 *             uid streams are added to zone via AddUidStreamsToAudioZone.
 */
HWTEST_F(AudioRemoteCallZoneServiceUnitTest, BindSelectedDevicesToZone_002, TestSize.Level1)
{
    ClearZone();
    int32_t zoneId = CreateRemoteCallZone();
    ASSERT_GT(zoneId, 0);
    auto device = AddRemoteCallConnectedDevice("NET_BIND_002", DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE, true);
    AddRemoteCallConnectedDevice("NET_BIND_002", DEVICE_TYPE_MIC, INPUT_DEVICE, true);
    int32_t ret = AudioRemoteCallZoneService::GetInstance().BindSelectedDevicesToZone(
        zoneId, device, TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION, TEST_STREAM_ID);
    EXPECT_EQ(ret, SUCCESS);
    auto zone = AudioZoneService::GetInstance().FindZone(zoneId);
    ASSERT_NE(zone, nullptr);
    AudioZoneBindKey uidKey(TEST_UID, "", INVALID_STREAM_ID, AudioZoneStream(STREAM_USAGE_VOICE_COMMUNICATION));
    EXPECT_TRUE(zone->IsContainKey(uidKey));
    AudioConnectedDevice::GetInstance().DelConnectedDevice("NET_BIND_002", DEVICE_TYPE_SPEAKER);
    AudioConnectedDevice::GetInstance().DelConnectedDevice("NET_BIND_002", DEVICE_TYPE_MIC);
}

/**
 * @tc.name  : Test HandleDeviceSelection.
 * @tc.number: HandleDeviceSelection_001
 * @tc.desc  : Test if-branch (action == REMOTE_CALL_ZONE_NEED_BIND) true,
 *             returns SUCCESS_BUT_NOT_CONTINUE.
 */
HWTEST_F(AudioRemoteCallZoneServiceUnitTest, HandleDeviceSelection_001, TestSize.Level1)
{
    ClearZone();
    int32_t zoneId = CreateRemoteCallZone();
    ASSERT_GT(zoneId, 0);
    auto device = AddRemoteCallConnectedDevice("NET_HANDLE_001", DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE, true);
    AddRemoteCallConnectedDevice("NET_HANDLE_001", DEVICE_TYPE_MIC, INPUT_DEVICE, true);
    auto filter = MakeRendererFilter(TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION, 5001);
    int32_t ret = AudioRemoteCallZoneService::GetInstance().HandleDeviceSelection(filter, device);
    EXPECT_EQ(ret, SUCCESS_BUT_NOT_CONTINUE);
    AudioConnectedDevice::GetInstance().DelConnectedDevice("NET_HANDLE_001", DEVICE_TYPE_SPEAKER);
    AudioConnectedDevice::GetInstance().DelConnectedDevice("NET_HANDLE_001", DEVICE_TYPE_MIC);
}

/**
 * @tc.name  : Test HandleDeviceSelection.
 * @tc.number: HandleDeviceSelection_002
 * @tc.desc  : Test else-if-branch (action == REMOTE_CALL_ZONE_NEED_UNBIND) true,
 *             returns SUCCESS.
 */
HWTEST_F(AudioRemoteCallZoneServiceUnitTest, HandleDeviceSelection_002, TestSize.Level1)
{
    ClearZone();
    int32_t zoneId = CreateRemoteCallZone();
    ASSERT_GT(zoneId, 0);
    BindUidUsageToZone(zoneId, TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION);
    auto device = AddRemoteCallConnectedDevice("NET_HANDLE_002", DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE, false);
    auto filter = MakeRendererFilter(TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION, -1);
    int32_t ret = AudioRemoteCallZoneService::GetInstance().HandleDeviceSelection(filter, device);
    EXPECT_EQ(ret, SUCCESS);
    AudioConnectedDevice::GetInstance().DelConnectedDevice("NET_HANDLE_002", DEVICE_TYPE_SPEAKER);
}

/**
 * @tc.name  : Test RemoveStreamKeyFromZone.
 * @tc.number: RemoveStreamKeyFromZone_001
 * @tc.desc  : Test if-branch (zoneId == remoteCallZoneId) true, key is removed from zone.
 */
HWTEST_F(AudioRemoteCallZoneServiceUnitTest, RemoveStreamKeyFromZone_001, TestSize.Level1)
{
    ClearZone();
    int32_t zoneId = CreateRemoteCallZone();
    ASSERT_GT(zoneId, 0);
    BindUidUsageToZone(zoneId, TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION);
    auto zone = AudioZoneService::GetInstance().FindZone(zoneId);
    ASSERT_NE(zone, nullptr);
    AudioZoneBindKey key(TEST_UID, "", INVALID_STREAM_ID, AudioZoneStream(STREAM_USAGE_VOICE_COMMUNICATION));
    EXPECT_TRUE(zone->IsContainKey(key));
    AudioRemoteCallZoneService::GetInstance().RemoveStreamKeyFromZone(
        TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION, SOURCE_TYPE_INVALID);
    EXPECT_FALSE(zone->IsContainKey(key));
}

/**
 * @tc.name  : Test RemoveStreamKeyFromZone.
 * @tc.number: RemoveStreamKeyFromZone_002
 * @tc.desc  : Test if-branch (zoneId == remoteCallZoneId) false, no key removed
 *             when stream is not in remote call zone.
 */
HWTEST_F(AudioRemoteCallZoneServiceUnitTest, RemoveStreamKeyFromZone_002, TestSize.Level1)
{
    ClearZone();
    int32_t zoneId = CreateRemoteCallZone();
    ASSERT_GT(zoneId, 0);
    auto zone = AudioZoneService::GetInstance().FindZone(zoneId);
    ASSERT_NE(zone, nullptr);
    AudioZoneBindKey key(TEST_UID, "", INVALID_STREAM_ID, AudioZoneStream(STREAM_USAGE_VOICE_COMMUNICATION));
    EXPECT_FALSE(zone->IsContainKey(key));
    AudioRemoteCallZoneService::GetInstance().RemoveStreamKeyFromZone(
        TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION, SOURCE_TYPE_INVALID);
    EXPECT_FALSE(zone->IsContainKey(key));
}

/**
 * @tc.name  : Test CheckNeedBind.
 * @tc.number: CheckNeedBind_001
 * @tc.desc  : Test if-branch (streamId==INVALID && usage==MODEM_COMMUNICATION) true and
 *             if-branch (isDeviceSupport) true, returns REMOTE_CALL_ZONE_NEED_BIND.
 *             Modem map provides streamId/usage override.
 */
HWTEST_F(AudioRemoteCallZoneServiceUnitTest, CheckNeedBind_001, TestSize.Level1)
{
    ClearZone();
    int32_t zoneId = CreateRemoteCallZone();
    ASSERT_GT(zoneId, 0);
    std::shared_ptr<AudioStreamDescriptor> streamDesc = std::make_shared<AudioStreamDescriptor>();
    AudioPipeManager::GetPipeManager()->AddModemCommunicationId(MODEM_SESSION_ID, streamDesc);
    auto device = AddRemoteCallConnectedDevice("NET_CHECK_001", DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE, true);
    StreamUsage usage = STREAM_USAGE_VOICE_MODEM_COMMUNICATION;
    uint32_t streamId = INVALID_STREAM_ID;
    auto action = AudioRemoteCallZoneService::GetInstance().CheckNeedBind(zoneId, TEST_UID, usage, streamId, device);
    EXPECT_EQ(action, REMOTE_CALL_ZONE_NEED_BIND);
    EXPECT_EQ(usage, STREAM_USAGE_VOICE_MODEM_COMMUNICATION);
    EXPECT_EQ(streamId, MODEM_SESSION_ID);
    AudioPipeManager::GetPipeManager()->RemoveModemCommunicationId(MODEM_SESSION_ID);
    AudioConnectedDevice::GetInstance().DelConnectedDevice("NET_CHECK_001", DEVICE_TYPE_SPEAKER);
}

/**
 * @tc.name  : Test CheckNeedBind.
 * @tc.number: CheckNeedBind_002
 * @tc.desc  : Test if-branch (modem lookup) false and if-branch (isDeviceSupport) true,
 *             returns REMOTE_CALL_ZONE_NEED_BIND.
 */
HWTEST_F(AudioRemoteCallZoneServiceUnitTest, CheckNeedBind_002, TestSize.Level1)
{
    ClearZone();
    int32_t zoneId = CreateRemoteCallZone();
    ASSERT_GT(zoneId, 0);
    auto device = AddRemoteCallConnectedDevice("NET_CHECK_002", DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE, true);
    StreamUsage usage = STREAM_USAGE_VOICE_COMMUNICATION;
    uint32_t streamId = TEST_STREAM_ID;
    auto action = AudioRemoteCallZoneService::GetInstance().CheckNeedBind(
        zoneId, TEST_UID, usage, streamId, device);
    EXPECT_EQ(action, REMOTE_CALL_ZONE_NEED_BIND);
    EXPECT_EQ(streamId, TEST_STREAM_ID);
    AudioConnectedDevice::GetInstance().DelConnectedDevice("NET_CHECK_002", DEVICE_TYPE_SPEAKER);
}

/**
 * @tc.name  : Test CheckNeedBind.
 * @tc.number: CheckNeedBind_003
 * @tc.desc  : Test else-branch (isDeviceSupport false) with stream bound in remote zone,
 *             returns REMOTE_CALL_ZONE_NEED_UNBIND.
 */
HWTEST_F(AudioRemoteCallZoneServiceUnitTest, CheckNeedBind_003, TestSize.Level1)
{
    ClearZone();
    int32_t zoneId = CreateRemoteCallZone();
    ASSERT_GT(zoneId, 0);
    BindUidUsageToZone(zoneId, TEST_UID, STREAM_USAGE_VOICE_COMMUNICATION);
    auto device = AddRemoteCallConnectedDevice("NET_CHECK_003", DEVICE_TYPE_SPEAKER, OUTPUT_DEVICE, false);
    StreamUsage usage = STREAM_USAGE_VOICE_COMMUNICATION;
    uint32_t streamId = INVALID_STREAM_ID;
    auto action = AudioRemoteCallZoneService::GetInstance().CheckNeedBind(
        zoneId, TEST_UID, usage, streamId, device);
    EXPECT_EQ(action, REMOTE_CALL_ZONE_NEED_UNBIND);
    AudioConnectedDevice::GetInstance().DelConnectedDevice("NET_CHECK_003", DEVICE_TYPE_SPEAKER);
}

/**
 * @tc.name  : Test CheckNeedBind.
 * @tc.number: CheckNeedBind_004
 * @tc.desc  : Test else-branch (isDeviceSupport false) with stream not in remote zone,
 *             returns REMOTE_CALL_ZONE_NO_ACTION.
 */
HWTEST_F(AudioRemoteCallZoneServiceUnitTest, CheckNeedBind_004, TestSize.Level1)
{
    ClearZone();
    int32_t zoneId = CreateRemoteCallZone();
    ASSERT_GT(zoneId, 0);
    StreamUsage usage = STREAM_USAGE_VOICE_COMMUNICATION;
    uint32_t streamId = INVALID_STREAM_ID;
    auto action = AudioRemoteCallZoneService::GetInstance().CheckNeedBind(
        zoneId, TEST_UID, usage, streamId, nullptr);
    EXPECT_EQ(action, REMOTE_CALL_ZONE_NO_ACTION);
}

} // namespace AudioStandard
} // namespace OHOS
