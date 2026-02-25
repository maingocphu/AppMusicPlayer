#include "include/app/controller/playback/QueueController.h"
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <vector>

using namespace App;
using namespace Core;

class QueueControllerTest : public ::testing::Test {
protected:
    QueueController controller;
    std::vector<FileDTO> testSongs;

    void SetUp() override {
        // Prepare some test data
        for (int i = 0; i < 5; ++i) {
            FileDTO song;
            song.id = i;
            song.fileName = "Song " + std::to_string(i);
            song.filePath = "/music/song" + std::to_string(i) + ".mp3";
            testSongs.push_back(song);
        }
    }

    void TearDown() override {
        // params cleanup if needed
    }
};

TEST_F(QueueControllerTest, SetQueue_ShouldInitializeCorrectly) {
    controller.setQueue(testSongs);
    EXPECT_EQ(controller.getQueueSize(), 5);
    EXPECT_EQ(controller.getCurrentIndex(), 0);
    EXPECT_EQ(controller.getSongAt(0).id, 0);
}

TEST_F(QueueControllerTest, SetQueue_WithStartIndex) {
    controller.setQueue(testSongs, 2);
    EXPECT_EQ(controller.getCurrentIndex(), 2);
    EXPECT_EQ(controller.getSongAt(2).id, 2);
}

TEST_F(QueueControllerTest, AddToQueue_ShouldAppend) {
    controller.setQueue(testSongs);
    FileDTO newSong; newSong.id = 99; newSong.fileName = "New";
    
    controller.addToQueue(newSong);
    EXPECT_EQ(controller.getQueueSize(), 6);
    // When added, it puts it after current song in shuffle map if playing
    // Current index is 0. So it should be at index 1 in shuffle view.
    EXPECT_EQ(controller.getSongAt(1).id, 99);
}

TEST_F(QueueControllerTest, PlayNext_ShouldInsertAfterCurrent) {
    controller.setQueue(testSongs); // Index 0 is current
    FileDTO nextSong; nextSong.id = 88;
    
    controller.playNext(nextSong);
    EXPECT_EQ(controller.getQueueSize(), 6);
    EXPECT_EQ(controller.getSongAt(1).id, 88); 
}

TEST_F(QueueControllerTest, PlayAndMoveToTop) {
    controller.setQueue(testSongs);
    FileDTO topSong; topSong.id = 77;
    
    bool called = false;
    controller.setOnPlaySong([&](const FileDTO& s) {
        EXPECT_EQ(s.id, 77);
        called = true;
    });

    controller.playAndMoveToTop(topSong);
    
    EXPECT_EQ(controller.getQueueSize(), 6);
    EXPECT_EQ(controller.getCurrentIndex(), 0);
    EXPECT_EQ(controller.getSongAt(0).id, 77);
    EXPECT_TRUE(called);
}

TEST_F(QueueControllerTest, Navigation_Next_Previous) {
    controller.setQueue(testSongs); // 0, 1, 2, 3, 4
    
    // Default consumption mode logic: next() REMOVES the top song
    // Assuming the controller logic:
    // next() -> removes current (0), new top is (1). Returns (1).
    
    auto nextSong = controller.next();
    EXPECT_EQ(nextSong.id, 1);
    EXPECT_EQ(controller.getQueueSize(), 4);
    EXPECT_EQ(controller.getCurrentIndex(), 0); // New top
    
    // Use jumpTo to change index without consuming
    // Oops, jumpTo moves to top too in consumption mode?
    // Let's check source code logic.
    // Yes: jumpTo(index) -> move selected to TOP (index 0).
    
    // Let's test previous().
    // previous() -> currentIndex--.
    // If we are at 0, and NO repeat, it stays at 0 or returns empty/loops?
    // Source: if index < 0 ... if no repeat -> index=0 return empty.
    
    auto prev = controller.previous();
    EXPECT_EQ(prev.id, -1); // Can't go back from 0 if no repeat
}

TEST_F(QueueControllerTest, RemoveFromQueue) {
    controller.setQueue(testSongs);
    // Remove index 1
    bool res = controller.removeFromQueue(1);
    EXPECT_TRUE(res);
    EXPECT_EQ(controller.getQueueSize(), 4);
    EXPECT_EQ(controller.getSongAt(1).id, 2); // Was 1, now 2 shifted down
}

TEST_F(QueueControllerTest, ClearQueue) {
    controller.setQueue(testSongs);
    controller.clearQueue();
    EXPECT_EQ(controller.getQueueSize(), 0);
    EXPECT_EQ(controller.getCurrentIndex(), -1);
}

TEST_F(QueueControllerTest, MoveInQueue) {
    controller.setQueue(testSongs); // 0, 1, 2, 3, 4
    // Move 4 to 1
    controller.moveInQueue(4, 1);
    // Expected: 0, 4, 1, 2, 3
    EXPECT_EQ(controller.getSongAt(1).id, 4);
    EXPECT_EQ(controller.getSongAt(2).id, 1);
}

TEST_F(QueueControllerTest, ShuffleMode) {
    controller.setQueue(testSongs);
    controller.setShuffle(true);
    EXPECT_EQ(controller.getShuffleMode(), ShuffleMode::ON);
    
    // Original queue size same
    EXPECT_EQ(controller.getQueueSize(), 5);
    
    // Source: "Ensure the selected song (startIndex) is placed at the front" / "Put the playing song at the head"
    // Since we were at 0 (id 0), id 0 should still be at 0.
    EXPECT_EQ(controller.getSongAt(0).id, 0); 
    
    controller.reshuffleQueue();
    EXPECT_EQ(controller.getSongAt(0).id, 0); // Still keeps current playing at top
    
    controller.setShuffle(false);
    EXPECT_EQ(controller.getShuffleMode(), ShuffleMode::OFF);
    // Order restored: 0, 1, 2, 3, 4
    EXPECT_EQ(controller.getSongAt(1).id, 1);
}

TEST_F(QueueControllerTest, RepeatMode) {
    controller.setRepeatMode(RepeatMode::REPEAT_ONE);
    EXPECT_EQ(controller.getRepeatMode(), RepeatMode::REPEAT_ONE);
    
    controller.cycleRepeatMode(); // OFF
    EXPECT_EQ(controller.getRepeatMode(), RepeatMode::OFF);
    
    controller.cycleRepeatMode(); // ALL
    EXPECT_EQ(controller.getRepeatMode(), RepeatMode::REPEAT_ALL);
}

TEST_F(QueueControllerTest, OnSongEnded_RepeatOne) {
    controller.setQueue(testSongs);
    controller.setRepeatMode(RepeatMode::REPEAT_ONE);
    
    bool called = false;
    controller.setOnPlaySong([&](const FileDTO& s) {
        EXPECT_EQ(s.id, 0); // Should replay current
        called = true;
    });
    
    controller.onSongEnded();
    EXPECT_TRUE(called);
}

TEST_F(QueueControllerTest, OnSongEnded_Next) {
    controller.setQueue(testSongs);
    controller.setRepeatMode(RepeatMode::OFF);
    
    bool called = false;
    controller.setOnPlaySong([&](const FileDTO& s) {
        EXPECT_EQ(s.id, 1); // Should play next (and consume 0)
        called = true;
    });
    
    controller.onSongEnded();
    EXPECT_TRUE(called);
    EXPECT_EQ(controller.getQueueSize(), 4); // 0 occupied
}


TEST_F(QueueControllerTest, SetQueue_WithShuffle) {
    controller.setShuffle(true);
    // Use more songs to increase chance of shuffle being different
    std::vector<FileDTO> songs;
    for(int i=0; i<10; ++i) {
        FileDTO s; s.id = i; songs.push_back(s);
    }
    
    // Start index 5
    controller.setQueue(songs, 5);
    
    EXPECT_EQ(controller.getQueueSize(), 10);
    // Should still start with requested song
    EXPECT_EQ(controller.getCurrentIndex(), 0);
    EXPECT_EQ(controller.getSongAt(0).id, 5);
}

TEST_F(QueueControllerTest, AddToQueue_Empty) {
    controller.setQueue({});
    FileDTO s; s.id = 1;
    controller.addToQueue(s);
    EXPECT_EQ(controller.getQueueSize(), 1);
    EXPECT_EQ(controller.getSongAt(0).id, 1);
    // Should be ready to play? Current index might still be -1 or 0?
    // Logic: if currentIndex < 0 && !empty -> insert at begin.
    // But originalQueue push_back -> size 1.
    // shuffleMap insert.
}

TEST_F(QueueControllerTest, RemoveFromQueue_EdgeCases) {
    controller.setQueue(testSongs); // 0, 1, 2, 3, 4. Current at 0 (id 0).
    
    // Move current to index 2 (id 2)
    controller.jumpTo(2); // Now current is 0 (id 2). Map: 2, 0, 1, 3, 4 (Consumption move top)
    // Wait, jumpTo moves to top. So Index is always 0.
    
    // Let's reset without jumpTo to test index updates
    controller.setQueue(testSongs); // 0, 1, 2, 3, 4
    // Manually hack index? No, use previous/next?
    // next() consumes...
    
    // Test: Remove song BEFORE current (conceptually)
    // But in this controller, playing song is usually at 0?
    // Not necessarily. Only `jumpTo` and `playAndMoveToTop` force it to 0.
    // `setQueue` sets it to `startIndex`.
    
    controller.setQueue(testSongs, 2); // Start at index 2 (id 2). Map: 0, 1, 2(cur), 3, 4
    EXPECT_EQ(controller.getCurrentIndex(), 2);
    
    // Remove index 1 (before current)
    controller.removeFromQueue(1);
    // Map was: 0, 1, 2, 3, 4. Removed 1. Map: 0, 2, 3, 4.
    // Current was 2. Should become 1 (pointing to id 2).
    EXPECT_EQ(controller.getCurrentIndex(), 1);
    EXPECT_EQ(controller.getSongAt(1).id, 2);
    
    // Remove current (index 1)
    controller.removeFromQueue(1);
    // Map: 0, 3, 4.
    // Current was 1. Should stay 1 (pointing to 3) or if last...
    // Logic: if index == current -> max(0, size-1).
    // Here size 3. index 1 is valid.
    EXPECT_EQ(controller.getCurrentIndex(), 1);
    EXPECT_EQ(controller.getSongAt(1).id, 3);
}

TEST_F(QueueControllerTest, MoveInQueue_Coverage) {
    controller.setQueue(testSongs); // 0, 1, 2, 3, 4. Current 0.
    
    // 1. Move current (0) to 2
    controller.moveInQueue(0, 2);
    // Map: 1, 2, 0(cur), 3, 4
    EXPECT_EQ(controller.getCurrentIndex(), 2);
    EXPECT_EQ(controller.getSongAt(2).id, 0);
    
    // 2. Move 1 (before cur) to 3 (after cur)
    // Map: 1, 2, 0(cur), 3, 4
    // Move index 0 (id 1) to 3
    controller.moveInQueue(0, 3);
    // Map: 2, 0(cur), 3, 1, 4
    // Current was 2. Moved item BEFORE it (0) to AFTER it (3).
    // Logic: from < current && to >= current -> current--
    // So current should be 1.
    EXPECT_EQ(controller.getCurrentIndex(), 1);
    EXPECT_EQ(controller.getSongAt(1).id, 0);
    
    // 3. Move 3 (after cur) to 0 (before cur)
    // Map: 2, 0(cur), 3, 1, 4
    // Move index 3 (id 1) to 0.
    controller.moveInQueue(3, 0);
    // Map: 1, 2, 0(cur), 3, 4
    // Logic: from > current && to <= current -> current++
    // Current was 1. Should be 2.
    EXPECT_EQ(controller.getCurrentIndex(), 2);
    EXPECT_EQ(controller.getSongAt(2).id, 0);
}

TEST_F(QueueControllerTest, Next_History_And_Empty) {
    bool historyAdded = false;
    controller.setOnAddToHistory([&](const FileDTO&){ historyAdded = true; });
    
    std::vector<FileDTO> songs;
    FileDTO s; s.id=1; songs.push_back(s);
    controller.setQueue(songs);
    
    // Next -> consumes last song -> empty
    auto res = controller.next();
    // Return empty song
    EXPECT_EQ(res.id, -1);
    EXPECT_EQ(controller.getQueueSize(), 0);
    EXPECT_TRUE(historyAdded);
}

TEST_F(QueueControllerTest, Previous_RepeatAll) {
    controller.setRepeatMode(RepeatMode::REPEAT_ALL);
    controller.setQueue(testSongs, 0); // At 0
    
    auto prev = controller.previous();
    // Should loop to last
    EXPECT_EQ(controller.getCurrentIndex(), 4);
    EXPECT_EQ(prev.id, 4);
}

TEST_F(QueueControllerTest, EmptyQueue_Edges) {
    controller.clearQueue();
    EXPECT_EQ(controller.next().id, -1);
    EXPECT_EQ(controller.previous().id, -1);
    EXPECT_EQ(controller.jumpTo(0).id, -1);
}

TEST_F(QueueControllerTest, OnSongEnded_RepeatAll) {
    controller.setQueue(testSongs); // 0, 1, ...
    controller.setRepeatMode(RepeatMode::REPEAT_ALL);
    
    bool called = false;
    controller.setOnPlaySong([&](const FileDTO& s){
        EXPECT_EQ(s.id, 1);
        called = true;
    });
    
    // OnSongEnded calls next(). next() consumes 0. New top is 1.
    controller.onSongEnded();
    EXPECT_TRUE(called);
    EXPECT_EQ(controller.getQueueSize(), 4);
}

TEST_F(QueueControllerTest, Reshuffle) {
    controller.setQueue(testSongs);
    controller.setShuffle(false);
    controller.reshuffleQueue(); // Should do nothing if off
    EXPECT_EQ(controller.getSongAt(0).id, 0);
    
    controller.setShuffle(true);
    controller.reshuffleQueue(); // Should shuffle
    EXPECT_EQ(controller.getQueueSize(), 5);
}

// =============================================================================
// NEW EDGE CASE TESTS FOR BRANCH COVERAGE
// =============================================================================

TEST_F(QueueControllerTest, GetSongAt_InvalidIndex_ReturnsEmpty) {
    controller.setQueue(testSongs);
    // Negative index
    auto song = controller.getSongAt(-1);
    EXPECT_EQ(song.id, -1);
    
    // Index out of bounds
    song = controller.getSongAt(100);
    EXPECT_EQ(song.id, -1);
}

TEST_F(QueueControllerTest, ToggleShuffle) {
    controller.setQueue(testSongs);
    EXPECT_EQ(controller.getShuffleMode(), ShuffleMode::OFF);
    
    controller.toggleShuffle();
    EXPECT_EQ(controller.getShuffleMode(), ShuffleMode::ON);
    
    controller.toggleShuffle();
    EXPECT_EQ(controller.getShuffleMode(), ShuffleMode::OFF);
}

TEST_F(QueueControllerTest, HasNext_EmptyQueue) {
    controller.clearQueue();
    EXPECT_FALSE(controller.hasNext());
}

TEST_F(QueueControllerTest, HasNext_SingleSong) {
    std::vector<FileDTO> songs;
    FileDTO s; s.id = 1;
    songs.push_back(s);
    controller.setQueue(songs);
    EXPECT_FALSE(controller.hasNext()); // Only one song, no next
}

TEST_F(QueueControllerTest, HasNext_MultipleSongs) {
    controller.setQueue(testSongs);
    EXPECT_TRUE(controller.hasNext());
}

TEST_F(QueueControllerTest, HasPrevious_EmptyQueue) {
    controller.clearQueue();
    EXPECT_FALSE(controller.hasPrevious());
}

TEST_F(QueueControllerTest, HasPrevious_AtStart_NoRepeat) {
    controller.setQueue(testSongs, 0);
    controller.setRepeatMode(RepeatMode::OFF);
    EXPECT_FALSE(controller.hasPrevious());
}

TEST_F(QueueControllerTest, HasPrevious_AtStart_RepeatAll) {
    controller.setQueue(testSongs, 0);
    controller.setRepeatMode(RepeatMode::REPEAT_ALL);
    EXPECT_TRUE(controller.hasPrevious()); // Can loop to end
}

TEST_F(QueueControllerTest, JumpTo_InvalidIndex) {
    controller.setQueue(testSongs);
    auto result = controller.jumpTo(-1);
    EXPECT_EQ(result.id, -1);
    
    result = controller.jumpTo(100);
    EXPECT_EQ(result.id, -1);
}

TEST_F(QueueControllerTest, JumpTo_SameIndex) {
    controller.setQueue(testSongs);
    auto result = controller.jumpTo(0);
    EXPECT_EQ(result.id, 0); // Same song
}

TEST_F(QueueControllerTest, JumpTo_ValidIndex) {
    controller.setQueue(testSongs);
    auto result = controller.jumpTo(3);
    EXPECT_EQ(result.id, 3);
    EXPECT_EQ(controller.getCurrentIndex(), 0); // Moved to top
}

TEST_F(QueueControllerTest, PlayAndMoveToTop_ExistingInQueue) {
    controller.setQueue(testSongs);
    // Play a song that's already in queue
    FileDTO existingSong;
    existingSong.id = 3;
    existingSong.filePath = "/music/song3.mp3";
    
    controller.playAndMoveToTop(existingSong);
    EXPECT_EQ(controller.getSongAt(0).id, 3);
    // Queue size may increase since it adds then moves
    EXPECT_GE(controller.getQueueSize(), 5);
}

TEST_F(QueueControllerTest, PlayNext_EmptyQueue) {
    controller.clearQueue();
    FileDTO song; song.id = 42;
    controller.playNext(song);
    EXPECT_EQ(controller.getQueueSize(), 1);
    EXPECT_EQ(controller.getSongAt(0).id, 42);
}

TEST_F(QueueControllerTest, SetOnQueueChanged_Callback) {
    bool callbackCalled = false;
    controller.addQueueChangedCallback([&]() {
        callbackCalled = true;
    });
    
    controller.setQueue(testSongs);
    EXPECT_TRUE(callbackCalled);
}

TEST_F(QueueControllerTest, SetOnAddToHistory_Callback) {
    bool historyAdded = false;
    FileDTO addedSong;
    controller.setOnAddToHistory([&](const FileDTO& song) {
        historyAdded = true;
        addedSong = song;
    });
    
    controller.setQueue(testSongs);
    controller.next(); // Should trigger history callback
    EXPECT_TRUE(historyAdded);
    EXPECT_EQ(addedSong.id, 0);
}

TEST_F(QueueControllerTest, CycleRepeatMode_FullCycle) {
    controller.setRepeatMode(RepeatMode::OFF);
    EXPECT_EQ(controller.getRepeatMode(), RepeatMode::OFF);
    
    controller.cycleRepeatMode(); // OFF -> ALL
    EXPECT_EQ(controller.getRepeatMode(), RepeatMode::REPEAT_ALL);
    
    controller.cycleRepeatMode(); // ALL -> ONE
    EXPECT_EQ(controller.getRepeatMode(), RepeatMode::REPEAT_ONE);
    
    controller.cycleRepeatMode(); // ONE -> OFF
    EXPECT_EQ(controller.getRepeatMode(), RepeatMode::OFF);
}

TEST_F(QueueControllerTest, RemoveFromQueue_InvalidIndex) {
    controller.setQueue(testSongs);
    EXPECT_FALSE(controller.removeFromQueue(-1));
    EXPECT_FALSE(controller.removeFromQueue(100));
    EXPECT_EQ(controller.getQueueSize(), 5); // Unchanged
}

TEST_F(QueueControllerTest, MoveInQueue_InvalidIndices) {
    controller.setQueue(testSongs);
    EXPECT_FALSE(controller.moveInQueue(-1, 2));
    EXPECT_FALSE(controller.moveInQueue(2, -1));
    EXPECT_FALSE(controller.moveInQueue(100, 2));
    EXPECT_FALSE(controller.moveInQueue(2, 100));
}

TEST_F(QueueControllerTest, MoveInQueue_SameIndex) {
    controller.setQueue(testSongs);
    EXPECT_TRUE(controller.moveInQueue(2, 2)); // No-op, but should succeed
}

TEST_F(QueueControllerTest, SetQueue_EmptyList) {
    controller.setQueue({});
    EXPECT_EQ(controller.getQueueSize(), 0);
    // Current index may be 0 or -1 depending on implementation
    EXPECT_LE(controller.getCurrentIndex(), 0);
}

TEST_F(QueueControllerTest, SetQueue_InvalidStartIndex_NoCrash) {
    // Test that setQueue doesn't crash with unusual indices
    // Actual clamping behavior depends on implementation
    controller.setQueue(testSongs, -5);
    EXPECT_EQ(controller.getQueueSize(), 5);
    
    controller.setQueue(testSongs, 100);
    EXPECT_EQ(controller.getQueueSize(), 5);
}

TEST_F(QueueControllerTest, OnSongEnded_EmptyQueue) {
    controller.clearQueue();
    controller.setOnPlaySong([](const FileDTO&) {
        FAIL() << "Should not be called";
    });
    
    controller.onSongEnded(); // Should not crash or call callback
    SUCCEED();
}

TEST_F(QueueControllerTest, OnSongEnded_NoCallback) {
    controller.setQueue(testSongs);
    controller.setOnPlaySong(nullptr);
    controller.onSongEnded(); // Should not crash
    SUCCEED();
}

TEST_F(QueueControllerTest, Previous_WithHistory_NoRepeat) {
    controller.setQueue(testSongs, 2); // Start in middle
    controller.setRepeatMode(RepeatMode::OFF);
    
    auto prev = controller.previous();
    EXPECT_EQ(prev.id, 1);
    EXPECT_EQ(controller.getCurrentIndex(), 1);
}

TEST_F(QueueControllerTest, SetShuffle_WhilePlaying) {
    controller.setQueue(testSongs, 2); // Start at middle
    int currentId = controller.getSongAt(2).id;
    
    controller.setShuffle(true);
    // Current song should still be at top
    EXPECT_EQ(controller.getSongAt(0).id, currentId);
    EXPECT_EQ(controller.getCurrentIndex(), 0);
}

TEST_F(QueueControllerTest, GetQueue_ReturnsCorrectOrder) {
    controller.setQueue(testSongs);
    auto queue = controller.getQueue();
    EXPECT_EQ(queue.size(), 5);
    
    for (int i = 0; i < 5; ++i) {
        EXPECT_EQ(queue[i].id, i);
    }
}

