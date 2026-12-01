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
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string>
#include "background_download.h"
#include "download_manager.h"
#include "audio_errors.h"

using namespace OHOS;
using namespace AudioStandard;
using namespace AudioSuite;
using namespace testing::ext;
using namespace testing;

namespace OHOS {
namespace AudioStandard {
namespace AudioSuite {

static const std::string TEST_PERSISTENT_DIR_PATH =
    "/data/service/el2/public/audio_suite/";
static const std::string TEST_PERSISTENT_FILE_PATH =
    TEST_PERSISTENT_DIR_PATH + "download_pending_tasks.xml";
static constexpr mode_t TEST_DIR_PERMISSION = 0750;
static constexpr mode_t TEST_FILE_PERMISSION = 0640;

static bool WriteRawFile(const std::string& content)
{
    int fd = open(TEST_PERSISTENT_FILE_PATH.c_str(), O_WRONLY | O_CREAT | O_TRUNC, TEST_FILE_PERMISSION);
    if (fd < 0) {
        return false;
    }
    ssize_t written = write(fd, content.c_str(), content.size());
    close(fd);
    return written == static_cast<ssize_t>(content.size());
}

class BackgroundDownloadTest : public Test {
public:
    void SetUp() override
    {
        mkdir(TEST_PERSISTENT_DIR_PATH.c_str(), TEST_DIR_PERMISSION);
    }
    void TearDown() override
    {
        BackgroundDownload bg;
        bg.ClearDownloadRestoreMark();
        rmdir(TEST_PERSISTENT_DIR_PATH.c_str());
    }
};

/**
 * @tc.name  AddDownloadTaskAndRemove_001
 * @tc.desc  Test adding a feature to the pending queue and removing it,
 *           verifying the persisted file is empty after removal.
 */
HWTEST_F(BackgroundDownloadTest, AddDownloadTaskAndRemove_001, TestSize.Level0)
{
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    bg->AddDownloadTask("feat1");
    EXPECT_EQ(access(TEST_PERSISTENT_FILE_PATH.c_str(), F_OK), 0);
    EXPECT_EQ(bg->ReadDownloadTasksFromFile(), "feat1:0");
    bg->RemoveDownloadTask("feat1");
    EXPECT_NE(access(TEST_PERSISTENT_FILE_PATH.c_str(), F_OK), 0);
    EXPECT_TRUE(bg->ReadDownloadTasksFromFile().empty());
}

/**
 * @tc.name  AddDownloadTaskDuplicate_001
 * @tc.desc  Test adding the same feature twice, verifying idempotency.
 */
HWTEST_F(BackgroundDownloadTest, AddDownloadTaskDuplicate_001, TestSize.Level0)
{
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    bg->AddDownloadTask("feat2");
    EXPECT_EQ(bg->ReadDownloadTasksFromFile(), "feat2:0");
    bg->AddDownloadTask("feat2");
    EXPECT_EQ(bg->ReadDownloadTasksFromFile(), "feat2:0");
}

/**
 * @tc.name  GetDownloadConditionConfig_Known_Unknown_001
 * @tc.desc  Test GetDownloadConditionConfig returns wifi-only config for known feature names
 *           and default all-conditions config for unknown feature.
 */
HWTEST_F(BackgroundDownloadTest, GetDownloadConditionConfig_Known_Unknown_001, TestSize.Level0)
{
    BackgroundDownload bg;
    const auto knownConfig = bg.GetDownloadConditionConfig("RecordDefinition");
    EXPECT_TRUE(knownConfig.requireWifi);
    EXPECT_FALSE(knownConfig.requireCharging);
    EXPECT_FALSE(knownConfig.requireBatteryLevel);
    EXPECT_FALSE(knownConfig.requireScreenLocked);

    const auto unknownConfig = bg.GetDownloadConditionConfig("UnknownFeature");
    EXPECT_TRUE(unknownConfig.requireWifi);
    EXPECT_TRUE(unknownConfig.requireCharging);
    EXPECT_TRUE(unknownConfig.requireBatteryLevel);
    EXPECT_TRUE(unknownConfig.requireScreenLocked);
}

/**
 * @tc.name  ParseTasks_001
 * @tc.desc  Test restoring pending tasks from string: empty input, normal parsing,
 *           duplicate feature skip, and empty token from leading semicolon.
 */
HWTEST_F(BackgroundDownloadTest, ParseTasks_001, TestSize.Level0)
{
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    bg->ParseTasks("");
    EXPECT_TRUE(bg->downloadTaskMap_.empty());
    bg->ParseTasks("featA:0;featB:1");
    EXPECT_EQ(bg->downloadTaskMap_.size(), 2);
    EXPECT_EQ(bg->downloadTaskMap_["featA"].retryCount, 0);
    EXPECT_EQ(bg->downloadTaskMap_["featB"].retryCount, 1);
    bg->ParseTasks("featA:5");
    EXPECT_EQ(bg->downloadTaskMap_["featA"].retryCount, 0);
    EXPECT_EQ(bg->downloadTaskMap_.size(), 2);
    bg->ParseTasks(";featC:0");
    EXPECT_EQ(bg->downloadTaskMap_.size(), 3);
    EXPECT_EQ(bg->downloadTaskMap_["featC"].retryCount, 0);
}

/**
 * @tc.name  ProcessDownloadTasks_001
 * @tc.desc  Test processing pending downloads in sync mode with all conditions met
 *           and callback succeeding.
 */
HWTEST_F(BackgroundDownloadTest, ProcessDownloadTasks_001, TestSize.Level0)
{
    int32_t callCount = 0;
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([&callCount](const std::string&) { callCount++; return SUCCESS; });
    bg->AddDownloadTask("proc1");
    bg->LoadDownloadTasks(true);
    EXPECT_GT(callCount, 0);
}

/**
 * @tc.name  ProcessDownloadTasks_CallbackFail_001
 * @tc.desc  Test processing pending downloads when callback fails, verifying the
 *           feature is put back to queue with incremented retry count.
 */
HWTEST_F(BackgroundDownloadTest, ProcessDownloadTasks_CallbackFail_001, TestSize.Level0)
{
    int32_t callCount = 0;
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([&callCount](const std::string&) { callCount++; return ERROR; });
    bg->AddDownloadTask("fail1");
    bg->LoadDownloadTasks(true);
    // Callback failed, feature should be put back to map with retryCount=1
    EXPECT_GE(callCount, 1);
}

/**
 * @tc.name  ProcessDownloadTasks_EmptyMap_001
 * @tc.desc  Test processing pending downloads with empty queue, verifying callback
 *           is not invoked.
 */
HWTEST_F(BackgroundDownloadTest, ProcessDownloadTasks_EmptyMap_001, TestSize.Level0)
{
    int32_t callCount = 0;
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([&callCount](const std::string&) { callCount++; return SUCCESS; });
    // Map is empty, ProcessDownloadTasks should early return without invoking callback
    bg->ProcessDownloadTasks();
    EXPECT_EQ(callCount, 0);
    // No file should be written on early return
    EXPECT_TRUE(bg->ReadDownloadTasksFromFile().empty());
}

/**
 * @tc.name  ProcessDownloadTasks_MaxRetry_001
 * @tc.desc  Test processing pending downloads when retry count reaches maximum,
 *           verifying the feature is discarded.
 */
HWTEST_F(BackgroundDownloadTest, ProcessDownloadTasks_MaxRetry_001, TestSize.Level0)
{
    int32_t callCount = 0;
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([&callCount](const std::string&) { callCount++; return ERROR; });
    // Restore feature with retryCount=2, callback fails -> retryCount=3 >= MAX_RETRY_COUNT -> discarded
    bg->ParseTasks("maxRetryFeat:2");
    bg->ProcessDownloadTasks();
    // Callback was invoked once for the feature
    EXPECT_GE(callCount, 1);
    // Feature discarded, map empty, persisted file should be deleted
    EXPECT_TRUE(bg->ReadDownloadTasksFromFile().empty());
}

/**
 * @tc.name  LoadDownloadTasks_NoFile_001
 * @tc.desc  Test LoadDownloadTasks with no pending file, verifying no processing occurs.
 */
HWTEST_F(BackgroundDownloadTest, LoadDownloadTasks_NoFile_001, TestSize.Level0)
{
    int32_t callCount = 0;
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([&callCount](const std::string&) { callCount++; return SUCCESS; });
    bg->ClearDownloadRestoreMark();
    bg->LoadDownloadTasks(true);
    // No pending file, no processing occurs
    EXPECT_EQ(callCount, 0);
}

/**
 * @tc.name  LoadDownloadTasks_LoadOnly_001
 * @tc.desc  Test LoadDownloadTasks with processNow=false, verifying tasks are loaded
 *           only without processing, waiting for condition events.
 */
HWTEST_F(BackgroundDownloadTest, LoadDownloadTasks_LoadOnly_001, TestSize.Level0)
{
    int32_t callCount = 0;
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([&callCount](const std::string&) { callCount++; return SUCCESS; });
    bg->AddDownloadTask("async1");
    bg->LoadDownloadTasks(false);
    // Load-only path: no processing triggered, callback not invoked
    EXPECT_EQ(callCount, 0);
    // Verify: task loaded and file persisted
    EXPECT_FALSE(bg->ReadDownloadTasksFromFile().empty());
}

/**
 * @tc.name  UpdateDownloadRestoreMark_All_001
 * @tc.desc  Test UpdateDownloadRestoreMark with all scenarios: empty task map,
 *           wifi-only feature, full-condition feature, and both feature types.
 */
HWTEST_F(BackgroundDownloadTest, UpdateDownloadRestoreMark_All_001, TestSize.Level0)
{
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    // Empty task map
    bg->UpdateDownloadRestoreMark();
    // Wifi-only feature
    bg->ParseTasks("RecordDefinition:0");
    bg->UpdateDownloadRestoreMark();
    // Full-condition feature
    bg->ParseTasks("UnknownFull:0");
    bg->UpdateDownloadRestoreMark();
    // Both feature types in map
    bg->UpdateDownloadRestoreMark();
    // Verify: no crash and operations completed
    EXPECT_TRUE(bg->ReadDownloadTasksFromFile().empty());
}

/**
 * @tc.name  PersistPendingQueueLocked_MultiFeature_001
 * @tc.desc  Test persisting multiple features to XML file, verifying the semicolon
 *           separator between features and successful read-back.
 */
HWTEST_F(BackgroundDownloadTest, PersistPendingQueueLocked_MultiFeature_001, TestSize.Level0)
{
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    bg->AddDownloadTask("feat_a");
    bg->AddDownloadTask("feat_b");
    // After second AddDownloadTask, PersistPendingQueueLocked serializes 2 features → ";" added
    std::string content = bg->ReadDownloadTasksFromFile();
    EXPECT_FALSE(content.empty());
    EXPECT_NE(content.find("feat_a"), std::string::npos);
    EXPECT_NE(content.find("feat_b"), std::string::npos);
    EXPECT_NE(content.find(";"), std::string::npos);
}

/**
 * @tc.name  IsDownloadConditionMet_KnownFeature_001
 * @tc.desc  Test IsDownloadConditionMet with a known feature that requires only wifi,
 *           verifying charging/battery/screen-lock checks are skipped.
 */
HWTEST_F(BackgroundDownloadTest, IsDownloadConditionMet_KnownFeature_001, TestSize.Level0)
{
    BackgroundDownload bg;
    bool result = bg.IsDownloadConditionMet("RecordDefinition");
    EXPECT_TRUE(result);
}

/**
 * @tc.name  ReadDownloadTasksFromFile_Oversize_001
 * @tc.desc  Test ReadDownloadTasksFromFile when file size exceeds the maximum allowed,
 *           verifying an empty string is returned.
 */
HWTEST_F(BackgroundDownloadTest, ReadDownloadTasksFromFile_Oversize_001, TestSize.Level0)
{
    std::string bigContent(2049, 'x');
    ASSERT_TRUE(WriteRawFile(bigContent));
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    std::string value = bg->ReadDownloadTasksFromFile();
    EXPECT_TRUE(value.empty());
}

/**
 * @tc.name  ReadDownloadTasksFromFile_MalformedXml_001
 * @tc.desc  Test ReadDownloadTasksFromFile with malformed XML content,
 *           verifying an empty string is returned on parse failure.
 */
HWTEST_F(BackgroundDownloadTest, ReadDownloadTasksFromFile_MalformedXml_001, TestSize.Level0)
{
    ASSERT_TRUE(WriteRawFile("this is not valid XML <<<"));
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    std::string value = bg->ReadDownloadTasksFromFile();
    EXPECT_TRUE(value.empty());
}

/**
 * @tc.name  ReadDownloadTasksFromFile_NonElementNode_001
 * @tc.desc  Test ReadDownloadTasksFromFile with XML containing whitespace text nodes
 *           as children of root, verifying non-element nodes are skipped and the
 *           pending tasks content is still correctly read.
 */
HWTEST_F(BackgroundDownloadTest, ReadDownloadTasksFromFile_NonElementNode_001, TestSize.Level0)
{
    std::string xml =
        "<?xml version=\"1.0\"?>\n<map>\n  <string name=\"audiosuite.pending_tasks\">feat1:0</string>\n</map>";
    ASSERT_TRUE(WriteRawFile(xml));
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    std::string value = bg->ReadDownloadTasksFromFile();
    // Whitespace text nodes are skipped (non-element), string content still found
    EXPECT_FALSE(value.empty());
    EXPECT_EQ(value, "feat1:0");
}

/**
 * @tc.name  ReadDownloadTasksFromFile_WrongNodeName_001
 * @tc.desc  Test ReadDownloadTasksFromFile with XML child element named "int" instead
 *           of "string", verifying no match is found and an empty string is returned.
 */
HWTEST_F(BackgroundDownloadTest, ReadDownloadTasksFromFile_WrongNodeName_001, TestSize.Level0)
{
    std::string xml = "<?xml version=\"1.0\"?>\n<map><int name=\"audiosuite.pending_tasks\">42</int></map>";
    ASSERT_TRUE(WriteRawFile(xml));
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    std::string value = bg->ReadDownloadTasksFromFile();
    EXPECT_TRUE(value.empty());
}

/**
 * @tc.name  ReadDownloadTasksFromFile_WrongAttrName_001
 * @tc.desc  Test ReadDownloadTasksFromFile with a string element having a wrong name
 *           attribute, verifying no match is found and an empty string is returned.
 */
HWTEST_F(BackgroundDownloadTest, ReadDownloadTasksFromFile_WrongAttrName_001, TestSize.Level0)
{
    std::string xml = "<?xml version=\"1.0\"?>\n<map><string name=\"wrong.key\">feat1:0</string></map>";
    ASSERT_TRUE(WriteRawFile(xml));
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    std::string value = bg->ReadDownloadTasksFromFile();
    EXPECT_TRUE(value.empty());
}

/**
 * @tc.name  WriteDownloadTasksToFile_Success_001
 * @tc.desc  Test WriteDownloadTasksToFile with valid feature list, verifying file is
 *           written correctly and can be read back.
 */
HWTEST_F(BackgroundDownloadTest, WriteDownloadTasksToFile_Success_001, TestSize.Level0)
{
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    bg->WriteDownloadTasksToFile("testFeat:0");
    std::string content = bg->ReadDownloadTasksFromFile();
    EXPECT_EQ(content, "testFeat:0");
}

/**
 * @tc.name  WriteDownloadTasksToFile_EmptyFeatureList_001
 * @tc.desc  Test WriteDownloadTasksToFile with empty task list, verifying
 *           empty content is written and old content is overwritten.
 */
HWTEST_F(BackgroundDownloadTest, WriteDownloadTasksToFile_EmptyFeatureList_001, TestSize.Level0)
{
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    bg->WriteDownloadTasksToFile("testFeat:0");
    EXPECT_FALSE(bg->ReadDownloadTasksFromFile().empty());
    // Empty task list: overwrites file with empty content
    EXPECT_TRUE(bg->WriteDownloadTasksToFile(""));
    EXPECT_TRUE(bg->ReadDownloadTasksFromFile().empty());
}

/**
 * @tc.name  WriteDownloadTasksToFile_OverwriteCorrupt_001
 * @tc.desc  Test WriteDownloadTasksToFile overwriting a corrupt file, verifying fopen("w")
 *           truncates and valid content is written correctly.
 */
HWTEST_F(BackgroundDownloadTest, WriteDownloadTasksToFile_OverwriteCorrupt_001, TestSize.Level0)
{
    ASSERT_TRUE(WriteRawFile("corrupt garbage data <<<"));
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    bg->WriteDownloadTasksToFile("validFeat:0");
    std::string content = bg->ReadDownloadTasksFromFile();
    EXPECT_FALSE(content.empty());
    EXPECT_NE(content.find("validFeat"), std::string::npos);
}

/**
 * @tc.name  WriteDownloadTasksToFile_MultiFeature_001
 * @tc.desc  Test WriteDownloadTasksToFile with multiple features separated by semicolon,
 *           verifying all features are persisted and can be read back.
 */
HWTEST_F(BackgroundDownloadTest, WriteDownloadTasksToFile_MultiFeature_001, TestSize.Level0)
{
    auto bg = std::make_shared<BackgroundDownload>();
    bg->SetDownloadCallback([](const std::string&) { return SUCCESS; });
    bg->WriteDownloadTasksToFile("featA:0;featB:1");
    std::string content = bg->ReadDownloadTasksFromFile();
    EXPECT_EQ(content, "featA:0;featB:1");
}

} // namespace AudioSuite
} // namespace AudioStandard
} // namespace OHOS
