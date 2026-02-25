#include "include/app/controller/playback/HistoryManager.h"
#include "tests/mocks/MockPersistenceService.h"
#include "include/utils/Logger.h"
#include <gtest/gtest.h>
#include <gmock/gmock.h>

using namespace App;
using namespace Core;
using namespace Service;
using namespace testing;

class HistoryManagerTest : public Test {
protected:
    std::shared_ptr<NiceMock<MockPersistenceService>> mockPersistence;
    std::shared_ptr<HistoryManager> historyManager;

    void SetUp() override {
        mockPersistence = std::make_shared<NiceMock<MockPersistenceService>>();
        // Default behavior for loadHistory: return empty vector
        ON_CALL(*mockPersistence, loadHistory()).WillByDefault(Return(std::vector<FileDTO>{}));
    }

    void TearDown() override {
        historyManager.reset();
        mockPersistence.reset();
    }
};

TEST_F(HistoryManagerTest, Constructor_ShouldLoadHistory) {
    std::vector<FileDTO> initialHistory;
    FileDTO song1; song1.id = 1; song1.fileName = "Song1";
    FileDTO song2; song2.id = 2; song2.fileName = "Song2";
    initialHistory.push_back(song1);
    initialHistory.push_back(song2);

    EXPECT_CALL(*mockPersistence, loadHistory()).WillOnce(Return(initialHistory));

    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    
    EXPECT_EQ(historyManager->size(), 2);
    // Stack should order as loaded (Newest -> Oldest assumption in code?)
    // Code: historyStack_.assign(loadedHistory.begin(), loadedHistory.end());
    // If loadedHistory is [Newest, Oldest], then Stack[0] is Newest.
    EXPECT_EQ(historyManager->peek().id, 1);
}

TEST_F(HistoryManagerTest, Constructor_WithNullPersistence) {
    historyManager = std::make_shared<HistoryManager>(nullptr);
    EXPECT_EQ(historyManager->size(), 0);
    // Should not crash
    FileDTO s; s.id=1;
    historyManager->push(s);
    EXPECT_EQ(historyManager->size(), 1);
}

TEST_F(HistoryManagerTest, Push_ShouldAddToStackAndPersist) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    
    FileDTO song; song.id = 10; song.fileName = "TestSong";
    
    EXPECT_CALL(*mockPersistence, saveHistory(_)).Times(1);
    
    historyManager->push(song);
    
    EXPECT_EQ(historyManager->size(), 1);
    EXPECT_EQ(historyManager->peek().id, 10);
}

TEST_F(HistoryManagerTest, Push_InvalidSong) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    FileDTO invalid; invalid.id = -1; invalid.filePath = ""; // Invalid
    
    historyManager->push(invalid);
    EXPECT_EQ(historyManager->size(), 0);
}

TEST_F(HistoryManagerTest, Push_Deduplication) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    FileDTO song; song.id = 10; song.filePath = "/path/song.mp3";
    
    historyManager->push(song);
    EXPECT_EQ(historyManager->size(), 1);
    
    // Push same song again
    EXPECT_CALL(*mockPersistence, saveHistory(_)).Times(0); // Should not save again
    historyManager->push(song);
    EXPECT_EQ(historyManager->size(), 1);
}

TEST_F(HistoryManagerTest, Push_MaxSizeLimit) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    
    // MAX_HISTORY_SIZE is 100.
    // Push 105 items.
    for (int i = 0; i < 105; ++i) {
        FileDTO s; 
        s.id = i; 
        s.filePath = "/path/" + std::to_string(i); // Unique paths
        historyManager->push(s);
    }
    
    EXPECT_EQ(historyManager->size(), 100);
    // The last pushed (id 104) should be at top (front)
    EXPECT_EQ(historyManager->peek().id, 104);
}

TEST_F(HistoryManagerTest, Pop_ShouldRemoveAndReturn) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    FileDTO s1; s1.id = 1; s1.filePath = "1";
    FileDTO s2; s2.id = 2; s2.filePath = "2";
    
    historyManager->push(s1);
    historyManager->push(s2); // s2 is now top
    
    EXPECT_CALL(*mockPersistence, saveHistory(_)).Times(1);
    
    FileDTO popped = historyManager->pop();
    EXPECT_EQ(popped.id, 2);
    EXPECT_EQ(historyManager->size(), 1);
    EXPECT_EQ(historyManager->peek().id, 1);
}

TEST_F(HistoryManagerTest, Pop_Empty) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    FileDTO s = historyManager->pop();
    EXPECT_EQ(s.id, -1);
}

TEST_F(HistoryManagerTest, Peek_Empty) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    FileDTO s = historyManager->peek();
    EXPECT_EQ(s.id, -1);
}

TEST_F(HistoryManagerTest, Clear_ShouldClearStackAndPersistence) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    FileDTO s; s.id = 1; s.filePath = "p";
    historyManager->push(s);
    
    EXPECT_CALL(*mockPersistence, clearHistory()).Times(1);
    
    historyManager->clear();
    EXPECT_EQ(historyManager->size(), 0);
    EXPECT_TRUE(historyManager->isEmpty());
}

TEST_F(HistoryManagerTest, GetHistory) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    FileDTO s1; s1.id = 1; s1.filePath = "1";
    FileDTO s2; s2.id = 2; s2.filePath = "2";
    historyManager->push(s1);
    historyManager->push(s2);
    
    auto list = historyManager->getHistory();
    ASSERT_EQ(list.size(), 2);
    EXPECT_EQ(list[0].id, 2); // Newest first
    EXPECT_EQ(list[1].id, 1);
}

// =============================================================================
// NEW EDGE CASE TESTS FOR BRANCH COVERAGE
// =============================================================================

TEST_F(HistoryManagerTest, Push_MultipleSongs_Order) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    
    for (int i = 0; i < 5; ++i) {
        FileDTO s; s.id = i; s.filePath = "/path/" + std::to_string(i);
        historyManager->push(s);
    }
    
    EXPECT_EQ(historyManager->size(), 5);
    EXPECT_EQ(historyManager->peek().id, 4); // Most recent
}

TEST_F(HistoryManagerTest, Pop_UntilEmpty) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    FileDTO s1; s1.id = 1; s1.filePath = "1";
    FileDTO s2; s2.id = 2; s2.filePath = "2";
    historyManager->push(s1);
    historyManager->push(s2);
    
    EXPECT_EQ(historyManager->pop().id, 2);
    EXPECT_EQ(historyManager->pop().id, 1);
    EXPECT_EQ(historyManager->pop().id, -1); // Empty
    EXPECT_TRUE(historyManager->isEmpty());
}

TEST_F(HistoryManagerTest, IsEmpty_True) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    EXPECT_TRUE(historyManager->isEmpty());
}

TEST_F(HistoryManagerTest, IsEmpty_False) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    FileDTO s; s.id = 1; s.filePath = "p";
    historyManager->push(s);
    EXPECT_FALSE(historyManager->isEmpty());
}

TEST_F(HistoryManagerTest, Size_Check) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    EXPECT_EQ(historyManager->size(), 0);
    
    FileDTO s; s.id = 1; s.filePath = "p";
    historyManager->push(s);
    EXPECT_EQ(historyManager->size(), 1);
}

TEST_F(HistoryManagerTest, Clear_AlreadyEmpty) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    
    EXPECT_CALL(*mockPersistence, clearHistory()).Times(1);
    historyManager->clear();
    EXPECT_EQ(historyManager->size(), 0);
}

TEST_F(HistoryManagerTest, Push_NullPersistence_StillWorks) {
    historyManager = std::make_shared<HistoryManager>(nullptr);
    FileDTO s; s.id = 1; s.filePath = "p";
    historyManager->push(s);
    
    EXPECT_EQ(historyManager->size(), 1);
    EXPECT_EQ(historyManager->peek().id, 1);
}

TEST_F(HistoryManagerTest, Pop_NullPersistence_StillWorks) {
    historyManager = std::make_shared<HistoryManager>(nullptr);
    FileDTO s; s.id = 1; s.filePath = "p";
    historyManager->push(s);
    
    FileDTO popped = historyManager->pop();
    EXPECT_EQ(popped.id, 1);
    EXPECT_TRUE(historyManager->isEmpty());
}

TEST_F(HistoryManagerTest, Clear_NullPersistence_NoAction) {
    historyManager = std::make_shared<HistoryManager>(nullptr);
    FileDTO s; s.id = 1; s.filePath = "p";
    historyManager->push(s);
    
    historyManager->clear(); // Should not crash
    EXPECT_TRUE(historyManager->isEmpty());
}

TEST_F(HistoryManagerTest, Push_InvalidSong_IdNegative) {
    historyManager = std::make_shared<HistoryManager>(mockPersistence);
    FileDTO s; s.id = -1; s.filePath = ""; // Invalid (negative id + empty path)
    
    historyManager->push(s);
    // Actual behavior may vary, just verify no crash
    SUCCEED();
}

