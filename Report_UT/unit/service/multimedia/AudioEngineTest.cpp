#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include "service/multimedia/AudioEngine.h"
#include <thread>
#include <chrono>

using namespace Service;
using namespace testing;

class AudioEngineTest : public Test {
protected:
    AudioEngine* engine;

    void SetUp() override {
        engine = new AudioEngine();
    }

    void TearDown() override {
        delete engine;
    }
};

TEST_F(AudioEngineTest, Initialization_Success) {
    EXPECT_TRUE(engine->initialize());
    // Repeated initialization should also succeed
    EXPECT_TRUE(engine->initialize());
}

TEST_F(AudioEngineTest, InitialState_Correct) {
    EXPECT_EQ(engine->getState(), Core::PlayerState::STOPPED);
    EXPECT_FALSE(engine->isLoaded());
    EXPECT_EQ(engine->getVolume(), 50); // Default volume
    EXPECT_FALSE(engine->isMuted());
}

TEST_F(AudioEngineTest, Load_Success) {
    engine->initialize();
    EXPECT_TRUE(engine->load("test_song.mp3"));
    EXPECT_TRUE(engine->isLoaded());
    EXPECT_EQ(engine->getDuration(), 180); // Mock duration
}

TEST_F(AudioEngineTest, Play_FailsIfNotLoaded) {
    engine->initialize();
    EXPECT_FALSE(engine->play());
}

TEST_F(AudioEngineTest, Play_Success) {
    engine->initialize();
    engine->load("test_song.mp3");
    EXPECT_TRUE(engine->play());
    EXPECT_EQ(engine->getState(), Core::PlayerState::PLAYING);
}

TEST_F(AudioEngineTest, Pause_Resume_Stop) {
    engine->initialize();
    engine->load("test_song.mp3");
    
    // Play
    engine->play();
    EXPECT_EQ(engine->getState(), Core::PlayerState::PLAYING);
    
    // Pause
    engine->pause();
    EXPECT_EQ(engine->getState(), Core::PlayerState::PAUSED);
    
    // Resume
    engine->resume();
    EXPECT_EQ(engine->getState(), Core::PlayerState::PLAYING);
    
    // Stop
    engine->stop();
    EXPECT_EQ(engine->getState(), Core::PlayerState::STOPPED);
}

TEST_F(AudioEngineTest, TogglePlayPause) {
    engine->initialize();
    engine->load("test_song.mp3");
    
    // Initial toggle (STOPPED -> PLAYING)
    engine->togglePlayPause();
    EXPECT_EQ(engine->getState(), Core::PlayerState::PLAYING);
    
    // Toggle (PLAYING -> PAUSED)
    engine->togglePlayPause();
    EXPECT_EQ(engine->getState(), Core::PlayerState::PAUSED);
    
    // Toggle (PAUSED -> PLAYING)
    engine->togglePlayPause();
    EXPECT_EQ(engine->getState(), Core::PlayerState::PLAYING);
}

TEST_F(AudioEngineTest, VolumeControl) {
    engine->initialize();
    
    engine->setVolume(80);
    EXPECT_EQ(engine->getVolume(), 80);
    
    engine->volumeUp(); // Default step 5 -> 85
    EXPECT_EQ(engine->getVolume(), 85);
    
    engine->volumeDown(); // Default step 5 -> 80
    EXPECT_EQ(engine->getVolume(), 80);
    
    // Clamping
    engine->setVolume(150);
    EXPECT_EQ(engine->getVolume(), 100);
    
    engine->setVolume(-10);
    EXPECT_EQ(engine->getVolume(), 0);
}

TEST_F(AudioEngineTest, MuteControl) {
    engine->initialize();
    engine->setVolume(50);
    
    // Mute
    engine->toggleMute();
    EXPECT_TRUE(engine->isMuted());
    
    // Unmute (restores volume)
    engine->toggleMute();
    EXPECT_FALSE(engine->isMuted());
    EXPECT_EQ(engine->getVolume(), 50);
}

TEST_F(AudioEngineTest, Seek_Success) {
    engine->initialize();
    engine->load("test_song.mp3");
    
    EXPECT_TRUE(engine->seek(30));
    // In mock mode, unfortunately seek just sets a log, internal position calculation
    // depends on real time or SDL ticks. We can't easily verify exact position without SDL2
    // but we can verify it doesn't crash and returns true.
}

TEST_F(AudioEngineTest, StateCallback_Triggered) {
    engine->initialize();
    engine->load("test_song.mp3");
    
    bool callbackCalled = false;
    Core::PlayerState reportedState = Core::PlayerState::STOPPED;
    
    engine->setStateCallback([&](Core::PlayerState s) {
        callbackCalled = true;
        reportedState = s;
    });
    
    engine->play();
    EXPECT_TRUE(callbackCalled);
    EXPECT_EQ(reportedState, Core::PlayerState::PLAYING);
}

TEST_F(AudioEngineTest, SongEndedCallback_Triggered) {
    engine->initialize();
    engine->load("test_song.mp3");
    engine->play();
    
    bool ended = false;
    engine->setSongEndedCallback([&]() {
        ended = true;
    });
    
    // Manually trigger onMusicFinished because in Mock mode it won't trigger automatically
    engine->onMusicFinished();
    
    EXPECT_TRUE(ended);
    EXPECT_EQ(engine->getState(), Core::PlayerState::STOPPED);
}

TEST_F(AudioEngineTest, PositionCallback_Triggered) {
    engine->initialize();
    engine->load("test_song.mp3");
    
    bool positionUpdated = false;
    engine->setPositionCallback([&](int pos, int duration) {
        positionUpdated = true;
    }, 10); // 10ms interval
    
    engine->play();
    
    // Wait for thread to run
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    EXPECT_TRUE(positionUpdated);
    
    engine->stop();
}

TEST_F(AudioEngineTest, GetLastError) {
    engine->initialize();
    // Try play without load -> error
    engine->play();
    EXPECT_FALSE(engine->getLastError().empty());
}
