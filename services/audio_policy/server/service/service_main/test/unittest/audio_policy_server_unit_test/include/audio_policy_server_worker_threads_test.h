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

#ifndef AUDIO_POLICY_SERVER_WORKER_THREADS_TEST_H
#define AUDIO_POLICY_SERVER_WORKER_THREADS_TEST_H

#include "gtest/gtest.h"
#include "audio_policy_server.h"

namespace OHOS {
namespace AudioStandard {

class AudioPolicyServerWorkerThreadsTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp(void);
    void TearDown(void);

private:
    int32_t systemAbilityId_ = 3009;
    bool runOnCreate_ = false;
    std::shared_ptr<AudioPolicyServer> audioPolicyServer_ = nullptr;
};
} // namespace AudioStandard
} // namespace OHOS
#endif // AUDIO_POLICY_SERVER_WORKER_THREADS_TEST_H
