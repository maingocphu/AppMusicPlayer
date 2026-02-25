#include <gtest/gtest.h>
#include "app/model/PlaybackState.h"

using namespace App;

class PlaybackStateTest : public ::testing::Test {
protected:
    PlaybackState state;
};

TEST_F(PlaybackStateTest, DefaultConstructor) {
    EXPECT_EQ(state.getState(), Core::PlayerState::STOPPED);
    EXPECT_EQ(state.getCurrentPositionSeconds(), 0);
    EXPECT_EQ(state.getTotalDurationSeconds(), 0);
    EXPECT_EQ(state.getVolumePercent(), 50);
    EXPECT_FALSE(state.isMuted());
    EXPECT_EQ(state.getShuffleMode(), Core::ShuffleMode::OFF);
    EXPECT_EQ(state.getRepeatMode(), Core::RepeatMode::OFF);
    EXPECT_FALSE(state.hasSong());
    EXPECT_EQ(state.getCurrentTimeFormatted(), "00:00");
    EXPECT_EQ(state.getTotalTimeFormatted(), "00:00");
    EXPECT_FLOAT_EQ(state.getProgressPercent(), 0.0f);
    EXPECT_EQ(state.getCurrentQueueIndex(), -1);
    EXPECT_EQ(state.getTotalQueueSize(), 0);
    
    // Derived checks
    EXPECT_TRUE(state.isStopped());
    EXPECT_FALSE(state.isPlaying());
    EXPECT_FALSE(state.isPaused());
    EXPECT_EQ(state.getStateText(), "Stopped");
}

TEST_F(PlaybackStateTest, StateChecks) {
    state.setState(Core::PlayerState::PLAYING);
    EXPECT_TRUE(state.isPlaying());
    EXPECT_FALSE(state.isPaused());
    EXPECT_FALSE(state.isStopped());
    EXPECT_EQ(state.getStateText(), "Playing");
    
    state.setState(Core::PlayerState::PAUSED);
    EXPECT_FALSE(state.isPlaying());
    EXPECT_TRUE(state.isPaused());
    EXPECT_FALSE(state.isStopped());
    EXPECT_EQ(state.getStateText(), "Paused");
    
    // Unknown state
    state.setState(static_cast<Core::PlayerState>(999));
    EXPECT_EQ(state.getStateText(), "Unknown");
}

TEST_F(PlaybackStateTest, RepeatModeText) {
    state.setRepeatMode(Core::RepeatMode::OFF);
    EXPECT_EQ(state.getRepeatModeText(), "Off");
    
    state.setRepeatMode(Core::RepeatMode::REPEAT_ONE);
    EXPECT_EQ(state.getRepeatModeText(), "Repeat One");
    
    state.setRepeatMode(Core::RepeatMode::REPEAT_ALL);
    EXPECT_EQ(state.getRepeatModeText(), "Repeat All");
    
    state.setRepeatMode(static_cast<Core::RepeatMode>(999));
    EXPECT_EQ(state.getRepeatModeText(), "Unknown");
}

TEST_F(PlaybackStateTest, ShuffleModeText) {
    state.setShuffleMode(Core::ShuffleMode::OFF);
    EXPECT_EQ(state.getShuffleModeText(), "Off");
    
    state.setShuffleMode(Core::ShuffleMode::ON);
    EXPECT_EQ(state.getShuffleModeText(), "On");
}
