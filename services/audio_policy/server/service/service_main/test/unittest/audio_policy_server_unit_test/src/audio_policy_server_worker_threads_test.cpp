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

#include "audio_policy_server_worker_threads_test.h"
#include "accesstoken_kit.h"
#include "nativetoken_kit.h"
#include "token_setproc.h"
#include <atomic>
#include <chrono>

// Note: this target is built with -fno-access-control, so private members and
// methods of AudioPolicyServer can be accessed directly from tests, consistent
// with the existing audio_policy_server_unit_test style.

using namespace testing::ext;

namespace OHOS {
namespace AudioStandard {

namespace {
// DATASHARE_SERVICE_TIMEOUT_SECONDS in audio_policy_server.cpp is 10s.
constexpr int64_t DATASHARE_TIMEOUT_SECONDS = 10;
// cv wait interruption should complete far below the full timeout.
constexpr auto MAX_INTERRUPT_DURATION = std::chrono::milliseconds(3000);
} // namespace

namespace {
constexpr int PERM_NUM = 10;
const char *g_perms[PERM_NUM] = {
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

// Internal linkage: audio_policy_server_methods_test.cpp defines a free function with the
// same name (declared in a shared test header), which caused a duplicate symbol at link time.
void GetPermission()
{
    NativeTokenInfoParams infoInstance = {
        .dcapsNum = 0,
        .permsNum = PERM_NUM,
        .aclsNum = 0,
        .dcaps = nullptr,
        .perms = g_perms,
        .acls = nullptr,
        .processName = "audio_unit_test",
        .aplStr = "system_basic",
    };
    uint64_t tokenId = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId);
    OHOS::Security::AccessToken::AccessTokenKit::ReloadNativeTokenInfo();
}
} // namespace

void AudioPolicyServerWorkerThreadsTest::SetUpTestCase(void)
{
    GetPermission();
}

void AudioPolicyServerWorkerThreadsTest::TearDownTestCase(void) {}

void AudioPolicyServerWorkerThreadsTest::SetUp(void)
{
    audioPolicyServer_ = std::make_shared<AudioPolicyServer>(systemAbilityId_, runOnCreate_);
}

void AudioPolicyServerWorkerThreadsTest::TearDown(void)
{
    audioPolicyServer_ = nullptr;
}

/**
* @tc.name  : Test AudioPolicyServer worker threads.
* @tc.number: AudioPolicyServer_WorkerThreads_001
* @tc.desc  : Test HandleSimStateChange starts the member thread (joinable) and
*             marks isSimStateChangeProcessing_ while the worker is waiting.
*/
HWTEST_F(AudioPolicyServerWorkerThreadsTest, AudioPolicyServer_WorkerThreads_001, TestSize.Level1)
{
    ASSERT_NE(audioPolicyServer_, nullptr);
    EXPECT_FALSE(audioPolicyServer_->simStateChangeThread_.joinable());
    audioPolicyServer_->HandleSimStateChange();
    // Worker thread is now waiting on workerThreadsCv_ for the 10s timeout.
    EXPECT_TRUE(audioPolicyServer_->simStateChangeThread_.joinable());
    EXPECT_TRUE(audioPolicyServer_->isSimStateChangeProcessing_);
}

/**
* @tc.name  : Test AudioPolicyServer worker threads.
* @tc.number: AudioPolicyServer_WorkerThreads_002
* @tc.desc  : Test concurrent/duplicate HandleSimStateChange is deduplicated by
*             isSimStateChangeProcessing_: the already running member thread is
*             reused (same thread id), no second thread is spawned.
*/
HWTEST_F(AudioPolicyServerWorkerThreadsTest, AudioPolicyServer_WorkerThreads_002, TestSize.Level1)
{
    ASSERT_NE(audioPolicyServer_, nullptr);
    audioPolicyServer_->HandleSimStateChange();
    ASSERT_TRUE(audioPolicyServer_->simStateChangeThread_.joinable());
    auto firstThreadId = audioPolicyServer_->simStateChangeThread_.get_id();

    // Duplicate calls while the worker is processing must be ignored.
    for (int i = 0; i < 3; i++) {
        audioPolicyServer_->HandleSimStateChange();
    }
    EXPECT_TRUE(audioPolicyServer_->simStateChangeThread_.joinable());
    EXPECT_EQ(audioPolicyServer_->simStateChangeThread_.get_id(), firstThreadId);
}

/**
* @tc.name  : Test AudioPolicyServer worker threads.
* @tc.number: AudioPolicyServer_WorkerThreads_003
* @tc.desc  : Test StopWorkerThreads interrupts the cv-waiting sim state worker:
*             it joins within a duration far below DATASHARE_SERVICE_TIMEOUT_SECONDS,
*             skips CallRingtoneLibrary (observable via early thread exit), resets
*             isSimStateChangeProcessing_, and leaves the member not joinable.
*/
HWTEST_F(AudioPolicyServerWorkerThreadsTest, AudioPolicyServer_WorkerThreads_003, TestSize.Level1)
{
    ASSERT_NE(audioPolicyServer_, nullptr);
    audioPolicyServer_->HandleSimStateChange();
    ASSERT_TRUE(audioPolicyServer_->simStateChangeThread_.joinable());

    auto startTime = std::chrono::steady_clock::now();
    audioPolicyServer_->StopWorkerThreads();
    auto elapsed = std::chrono::steady_clock::now() - startTime;

    // If the shutdown flag were not honored, join would block for the full
    // DATASHARE_SERVICE_TIMEOUT_SECONDS wait. Finishing well below that proves the
    // interruption path ran and CallRingtoneLibrary was skipped.
    EXPECT_LT(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count(),
        std::chrono::duration_cast<std::chrono::milliseconds>(MAX_INTERRUPT_DURATION).count());
    EXPECT_FALSE(audioPolicyServer_->simStateChangeThread_.joinable());
    EXPECT_TRUE(audioPolicyServer_->isWorkerThreadsShuttingDown_.load());
    // Worker resets the processing flag on the interrupted exit path.
    EXPECT_FALSE(audioPolicyServer_->isSimStateChangeProcessing_);
}

/**
* @tc.name  : Test AudioPolicyServer worker threads.
* @tc.number: AudioPolicyServer_WorkerThreads_004
* @tc.desc  : Test StopWorkerThreads is idempotent: calling it twice in a row
*             does not crash or block (second call returns early on the
*             shutdown-flag exchange).
*/
HWTEST_F(AudioPolicyServerWorkerThreadsTest, AudioPolicyServer_WorkerThreads_004, TestSize.Level1)
{
    ASSERT_NE(audioPolicyServer_, nullptr);
    audioPolicyServer_->StopWorkerThreads();
    audioPolicyServer_->StopWorkerThreads();
    EXPECT_TRUE(audioPolicyServer_->isWorkerThreadsShuttingDown_.load());
    EXPECT_FALSE(audioPolicyServer_->simStateChangeThread_.joinable());
    EXPECT_FALSE(audioPolicyServer_->ringtoneInitThread_.joinable());
}

/**
* @tc.name  : Test AudioPolicyServer worker threads.
* @tc.number: AudioPolicyServer_WorkerThreads_005
* @tc.desc  : Test HandleSimStateChange after shutdown does not start a new
*             worker thread (member thread stays not joinable) and the
*             processing flag is not left set.
*/
HWTEST_F(AudioPolicyServerWorkerThreadsTest, AudioPolicyServer_WorkerThreads_005, TestSize.Level1)
{
    ASSERT_NE(audioPolicyServer_, nullptr);
    audioPolicyServer_->StopWorkerThreads();
    audioPolicyServer_->HandleSimStateChange();
    EXPECT_FALSE(audioPolicyServer_->simStateChangeThread_.joinable());
    EXPECT_FALSE(audioPolicyServer_->isSimStateChangeProcessing_);
}

/**
* @tc.name  : Test AudioPolicyServer worker threads.
* @tc.number: AudioPolicyServer_WorkerThreads_006
* @tc.desc  : Test HandleDataShareReadyEvent after shutdown sets
*             isInitRingtoneReady_ but does not start ringtoneInitThread_.
*/
HWTEST_F(AudioPolicyServerWorkerThreadsTest, AudioPolicyServer_WorkerThreads_006, TestSize.Level1)
{
    ASSERT_NE(audioPolicyServer_, nullptr);
    audioPolicyServer_->StopWorkerThreads();
    audioPolicyServer_->HandleDataShareReadyEvent();
    // Event consumed: one-shot latch is set even on shutdown...
    EXPECT_TRUE(audioPolicyServer_->isInitRingtoneReady_.load());
    // ...but no init worker may be launched after shutdown began.
    EXPECT_FALSE(audioPolicyServer_->ringtoneInitThread_.joinable());
}

/**
* @tc.name  : Test AudioPolicyServer worker threads.
* @tc.number: AudioPolicyServer_WorkerThreads_007
* @tc.desc  : Test HandleDataShareReadyEvent starts ringtoneInitThread_ when not
*             shutting down, and one-shot latch prevents a second launch.
*/
HWTEST_F(AudioPolicyServerWorkerThreadsTest, AudioPolicyServer_WorkerThreads_007, TestSize.Level1)
{
    ASSERT_NE(audioPolicyServer_, nullptr);
    audioPolicyServer_->HandleDataShareReadyEvent();
    EXPECT_TRUE(audioPolicyServer_->isInitRingtoneReady_.load());
    // The init worker may finish quickly (CallRingtoneLibrary is exercised for
    // real in the UT environment); either way the latch must now block relaunch.
    audioPolicyServer_->HandleDataShareReadyEvent();
    EXPECT_TRUE(audioPolicyServer_->isInitRingtoneReady_.load());
    // Ensure no worker survives past this test (joined via StopWorkerThreads).
    audioPolicyServer_->StopWorkerThreads();
    EXPECT_FALSE(audioPolicyServer_->ringtoneInitThread_.joinable());
}

/**
* @tc.name  : Test AudioPolicyServer worker threads.
* @tc.number: AudioPolicyServer_WorkerThreads_008
* @tc.desc  : Test OnStop path: with both workers running, OnStop joins the sim
*             state worker without waiting the full timeout and no thread remains.
* @note     : OnStop calls AudioCoreService Deinit members afterwards; in the UT
*             environment those calls are exercised with the same
*             coreService_/eventEntry_ setup used by existing tests.
*/
HWTEST_F(AudioPolicyServerWorkerThreadsTest, AudioPolicyServer_WorkerThreads_008, TestSize.Level2)
{
    ASSERT_NE(audioPolicyServer_, nullptr);
    audioPolicyServer_->coreService_ = AudioCoreService::GetCoreService();
    audioPolicyServer_->coreService_->Init();
    audioPolicyServer_->eventEntry_ = audioPolicyServer_->coreService_->GetEventEntry();

    audioPolicyServer_->HandleSimStateChange();
    ASSERT_TRUE(audioPolicyServer_->simStateChangeThread_.joinable());

    auto startTime = std::chrono::steady_clock::now();
    audioPolicyServer_->OnStop();
    auto elapsed = std::chrono::steady_clock::now() - startTime;

    EXPECT_LT(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count(),
        std::chrono::duration_cast<std::chrono::milliseconds>(MAX_INTERRUPT_DURATION).count());
    EXPECT_FALSE(audioPolicyServer_->simStateChangeThread_.joinable());
    EXPECT_TRUE(audioPolicyServer_->isWorkerThreadsShuttingDown_.load());
}

/**
* @tc.name  : Test AudioPolicyServer worker threads.
* @tc.number: AudioPolicyServer_WorkerThreads_009
* @tc.desc  : Test destructor path: with a cv-waiting sim state worker running,
*             destroying the server joins the worker and does not crash (the
*             fuzz UAF scenario previously caused by detached threads).
*/
HWTEST_F(AudioPolicyServerWorkerThreadsTest, AudioPolicyServer_WorkerThreads_009, TestSize.Level1)
{
    ASSERT_NE(audioPolicyServer_, nullptr);
    audioPolicyServer_->HandleSimStateChange();
    ASSERT_TRUE(audioPolicyServer_->simStateChangeThread_.joinable());
    // ~AudioPolicyServer must join the worker quickly (shutdown interrupts cv).
    auto startTime = std::chrono::steady_clock::now();
    audioPolicyServer_ = nullptr;
    auto elapsed = std::chrono::steady_clock::now() - startTime;
    EXPECT_LT(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count(),
        std::chrono::duration_cast<std::chrono::milliseconds>(MAX_INTERRUPT_DURATION).count());
    EXPECT_EQ(audioPolicyServer_, nullptr);
}
} // namespace AudioStandard
} // namespace OHOS
