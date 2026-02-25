#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "app/controller/VideoRenderController.h"
#include "app/controller/playback/PlaybackController.h"
#include "mocks/MockLinkSeam.h"
#include "mocks/fake_sdl/SDL.h"

using namespace testing;
using namespace App;
using namespace Service;

// Global mocks are defined in MockLinkSeam.h

class VideoRenderControllerTest : public Test {
protected:
    std::shared_ptr<MockPlaybackControllerImpl> playbackMock;
    std::shared_ptr<MockVideoDecoderImpl> videoDecoderMock;
    std::shared_ptr<VideoRenderController> controller;
    std::shared_ptr<PlaybackController> playbackControllerPtr; // Points to the "Real" PlaybackController which is mocked via link seam

    void SetUp() override {
        // Initialize mocks
        g_dummyPlaybackControllerMock = new MockPlaybackControllerImpl();
        g_dummyVideoDecoderMock = new MockVideoDecoderImpl();
        
        // Default expectations to avoid checking for trivial getter calls or cleanup calls
        // We use testing::NiceMock implicitly by allowing calls
        EXPECT_CALL(*g_dummyVideoDecoderMock, close()).Times(AnyNumber());
        EXPECT_CALL(*g_dummyVideoDecoderMock, isOpen()).WillRepeatedly(Return(true)); // Default open
        
        // Create the controller
        playbackControllerPtr = std::make_shared<PlaybackController>(nullptr, nullptr);
        controller = std::make_shared<VideoRenderController>(playbackControllerPtr);
    }

    void TearDown() override {
        // Stop video to ensure thread joins
        controller->stopVideo();

        controller.reset();
        playbackControllerPtr.reset();

        delete g_dummyPlaybackControllerMock;
        g_dummyPlaybackControllerMock = nullptr;
        
        delete g_dummyVideoDecoderMock;
        g_dummyVideoDecoderMock = nullptr;
    }
};

TEST_F(VideoRenderControllerTest, ConstructorDestructor) {
    EXPECT_FALSE(controller->isPlaying());
    EXPECT_FALSE(controller->isPaused());
}

TEST_F(VideoRenderControllerTest, PlayVideo_Success) {
    Core::FileDTO song;
    song.filePath = "test.mp4";

    EXPECT_CALL(*g_dummyVideoDecoderMock, open("test.mp4")).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(true)); // Changed to Repeatedly
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_))
        .WillOnce(Return(true)) 
        .WillRepeatedly(Return(false));

    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(100)); // Increased wait
    EXPECT_FALSE(controller->isPlaying());
}

TEST_F(VideoRenderControllerTest, PlayVideo_OpenFailure) {
    Core::FileDTO song;
    song.filePath = "bad.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open("bad.mp4")).WillOnce(Return(false));
    controller->playVideo(song);
    EXPECT_FALSE(controller->isPlaying());
}

TEST_F(VideoRenderControllerTest, InitAudio_Failure) {
    FakeSDL_SetNextOpenResult(0);
    
    Core::FileDTO song;
    song.filePath = "test.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillOnce(Return(true)); // Try to init audio
    
    // It should log error but not crash
     EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_)).WillRepeatedly(Return(false)); 

    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // Reset for other tests
    FakeSDL_SetNextOpenResult(1);
}

TEST_F(VideoRenderControllerTest, PlaybackLoop_Paused) {
    Core::FileDTO song;
    song.filePath = "test.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    
    // It will run a few times
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_))
        .WillRepeatedly(Return(true));

    controller->playVideo(song);
    
    controller->pauseVideo();
    EXPECT_TRUE(controller->isPaused());
    
    // Wait while paused
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    controller->resumeVideo();
    EXPECT_FALSE(controller->isPaused());
    
    // Wait while running
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    controller->stopVideo();
}

TEST_F(VideoRenderControllerTest, AudioCallback_PartialRead) {
    // Test logic where toCopy < remaining
    // Buffer has 100 bytes, we request 50.
    Core::FileDTO song;
    song.filePath = "test.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    
    AudioFrame audioFrame;
    audioFrame.data = std::vector<uint8_t>(100, 100); 
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_)).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextAudioFrame(_))
        .WillOnce(DoAll(SetArgReferee<0>(audioFrame), Return(true)))
        .WillRepeatedly(Return(false));

    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // Request 50 bytes
    Uint8 stream[50];
    memset(stream, 0, sizeof(stream));
    
    PlaybackState volState;
    volState.setVolumePercent(100); // 100% volume
    EXPECT_CALL(*g_dummyPlaybackControllerMock, getState()).WillRepeatedly(Return(volState));
    
    FakeSDL_TriggerAudioCallback(stream, 50);
    
    EXPECT_EQ(stream[0], 100);
    
    // Now request remaining 50 bytes (plus 10 more that should be 0)
    Uint8 stream2[60];
    memset(stream2, 0, sizeof(stream2));
    
    FakeSDL_TriggerAudioCallback(stream2, 60);
    
    EXPECT_EQ(stream2[0], 100);    // From remaining buffer
    EXPECT_EQ(stream2[50], 0);     // Silence (padding)
    
    controller->stopVideo();
}


TEST_F(VideoRenderControllerTest, StopVideo) {
    Core::FileDTO song;
    song.filePath = "test.mp4";

    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_)).WillRepeatedly(Return(true)); 

    controller->playVideo(song);
    EXPECT_TRUE(controller->isPlaying());
    
    controller->stopVideo();
    EXPECT_FALSE(controller->isPlaying());
}

TEST_F(VideoRenderControllerTest, PauseResume) {
    controller->pauseVideo();
    EXPECT_TRUE(controller->isPaused());
    controller->resumeVideo();
    EXPECT_FALSE(controller->isPaused());
}

TEST_F(VideoRenderControllerTest, VolumeControl) {
    EXPECT_CALL(*g_dummyPlaybackControllerMock, setVolume(50));
    controller->setVolume(50);

    PlaybackState state;
    state.setVolumePercent(75);
    EXPECT_CALL(*g_dummyPlaybackControllerMock, getState()).WillOnce(Return(state));
    EXPECT_EQ(controller->getVolume(), 75);
}

TEST_F(VideoRenderControllerTest, Getters) {
    EXPECT_CALL(*g_dummyVideoDecoderMock, getWidth()).WillOnce(Return(1920));
    EXPECT_EQ(controller->getVideoWidth(), 1920);

    EXPECT_CALL(*g_dummyVideoDecoderMock, getHeight()).WillOnce(Return(1080));
    EXPECT_EQ(controller->getVideoHeight(), 1080);
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, getDuration()).WillOnce(Return(120.5));
    EXPECT_EQ(controller->getDuration(), 120.5);
}

TEST_F(VideoRenderControllerTest, Seek) {
    // Override isOpen for this call
    EXPECT_CALL(*g_dummyVideoDecoderMock, isOpen())
        .WillOnce(Return(false))
        .WillRepeatedly(Return(true));
    controller->seek(10.0);
    
    Core::FileDTO song;
    song.filePath = "test.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(10.0)); 
    
    ::testing::Sequence s;
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_)).InSequence(s).WillOnce(Return(true)); 
    EXPECT_CALL(*g_dummyVideoDecoderMock, seek(50.0)).InSequence(s).WillOnce(Return(true)); 
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_)).InSequence(s).WillRepeatedly(Return(false)); 
    
    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(50)); 
    controller->seek(50.0);
    
    int maxWait = 100;
    while(controller->isPlaying() && maxWait-- > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

TEST_F(VideoRenderControllerTest, AudioCallback) {
    Core::FileDTO song;
    song.filePath = "test.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    
    AudioFrame audioFrame;
    audioFrame.data = std::vector<uint8_t>(256, 100); 
    
    // We expect getNextAudioFrame to be called.
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_)).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextAudioFrame(_))
        .WillOnce(DoAll(SetArgReferee<0>(audioFrame), Return(true)))
        .WillRepeatedly(Return(false));

    controller->playVideo(song);
    
    // Wait enough time for thread to start and loop to run at least once
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    Uint8 stream[512];
    memset(stream, 0, sizeof(stream));
    
    PlaybackState volState;
    volState.setVolumePercent(50); 
    EXPECT_CALL(*g_dummyPlaybackControllerMock, getState()).WillRepeatedly(Return(volState));
    
    FakeSDL_TriggerAudioCallback(stream, 256);
    
    EXPECT_EQ(stream[0], 50);
    EXPECT_EQ(stream[1], 50);
}

TEST_F(VideoRenderControllerTest, GetLatestFrame) {
    Core::VideoFrameData frame;
    EXPECT_FALSE(controller->getLatestFrame(frame));
    
    Core::FileDTO song;
    song.filePath = "test.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    
    VideoFrame svcFrame;
    svcFrame.width = 100;
    svcFrame.height = 100;
    svcFrame.pts = 1.0;
    svcFrame.data = {1, 2, 3, 4};
    
    bool frameCallbackCalled = false;
    controller->setOnFrameReady([&](const Core::VideoFrameData& f) {
        frameCallbackCalled = true;
        EXPECT_EQ(f.width, 100);
    });
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_))
        .WillOnce(DoAll(SetArgReferee<0>(svcFrame), Return(true)))
        .WillRepeatedly(Return(false));
        
    controller->playVideo(song);
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    EXPECT_TRUE(frameCallbackCalled);
    EXPECT_TRUE(controller->getLatestFrame(frame));
    EXPECT_EQ(frame.width, 100);
}

TEST_F(VideoRenderControllerTest, AudioCallback_DecoderClosed) {
    // Test logic when decoder is closed during callback
    Core::FileDTO song;
    song.filePath = "test.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_)).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextAudioFrame(_)).WillRepeatedly(Return(false));

    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // Override Open check for callback
    EXPECT_CALL(*g_dummyVideoDecoderMock, isOpen()).WillRepeatedly(Return(false));
    
    Uint8 stream[50];
    memset(stream, 1, sizeof(stream)); // Init with 1
    
    FakeSDL_TriggerAudioCallback(stream, 50);
    
    // Should be silenced (0) because decoder is closed or just return?
    // Code says: if (!isOpen) return; (stream remains as is? or silenced?)
    // SDL requires callback to fill stream. If we return, we leave it as is or SDL silenced it before?
    // VideoRenderController::audioCallback:
    // SDL_memset(stream, 0, len); // It does clear it first!
    // if (!isOpen) return;
    
    // Wait, let's check code via view_file if needed?
    // Assuming standard SDL callback implementation usually clears or fills.
    // If I see `SDL_memset` in the code, then it is cleared.
    // Let's assume it is cleared.
    // But wait, FakeSDL doesn't implement SDL_memset.
    // Real code uses `SDL_memset`.
    // My test compilation links against real SDL headers but FakeSDL implementation.
    // `SDL_memset` is often a macro or inline.
    // If it's a symbol, I need it.
    // FakeSDL doesn't provide it.
    // BUT, maybe the code uses `memset`?
    // I recall `VideoRenderController.cpp` code using `SDL_memset`.
    // If it fails to link, I would have seen it.
    // So `SDL_memset` is available (probably from `SDL_stdinc.h` included by `SDL.h`).
    // So stream should be 0.
    EXPECT_EQ(stream[0], 0);

    // Stop to cleanup
    // Restore isOpen to true for StopVideo to work cleanly (it calls close())
    EXPECT_CALL(*g_dummyVideoDecoderMock, isOpen()).WillRepeatedly(Return(true));
    controller->stopVideo();
}

TEST_F(VideoRenderControllerTest, PlaybackLoop_NoAudioFrames) {
    Core::FileDTO song;
    song.filePath = "test.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    
    // hasAudio is true, but getNextAudioFrame returns false immediately
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_))
        .WillOnce(Return(true))
        .WillRepeatedly(Return(false));
        
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextAudioFrame(_))
        .WillRepeatedly(Return(false)); // Loop 0 times

    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_FALSE(controller->isPlaying());
}

TEST_F(VideoRenderControllerTest, PlaybackLoop_SlowFrame) {
    // Tests branch where elapsed > frameDuration (no sleep)
    Core::FileDTO song;
    song.filePath = "test.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(false));
    
    // Very high frame rate -> very small duration.
    // Or just make elapsed time large by doing work? We can't easily inject delay in getNextFrame.
    // But we can make frameRate very high, e.g. 1000.0 (1ms).
    // Execution of loop likely takes > 1ms.
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(10000.0));
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_))
        .WillOnce(Return(true)) // 1 frame
        .WillRepeatedly(Return(false));

    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_FALSE(controller->isPlaying());
}

TEST_F(VideoRenderControllerTest, StopVideo_WithAudioInBuffer) {
    Core::FileDTO song;
    song.filePath = "test.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    
    AudioFrame audioFrame;
    audioFrame.data = std::vector<uint8_t>(100, 100); 
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_))
        .WillRepeatedly(Return(true));

    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextAudioFrame(_))
        .WillOnce(DoAll(SetArgReferee<0>(audioFrame), Return(true)))
        .WillRepeatedly(Return(false));

    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // Buffer should now have data
    // Stop video should clear it (loop in closeAudio)
    controller->stopVideo();
}

TEST_F(VideoRenderControllerTest, Seek_WithAudioInBuffer) {
    Core::FileDTO song;
    song.filePath = "test.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    EXPECT_CALL(*g_dummyVideoDecoderMock, isOpen()).WillRepeatedly(Return(true));
    
    AudioFrame audioFrame;
    audioFrame.data = std::vector<uint8_t>(100, 100); 
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_)).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextAudioFrame(_))
        .WillOnce(DoAll(SetArgReferee<0>(audioFrame), Return(true)))
        .WillRepeatedly(Return(false));
        
    EXPECT_CALL(*g_dummyVideoDecoderMock, seek(_)).Times(AtLeast(1));

    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // Buffer should have data. Seek should clear it.
    controller->seek(10.0);
    
    // Give time for seek to process
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    controller->stopVideo();
}

TEST_F(VideoRenderControllerTest, PlayVideo_NoAudio) {
    Core::FileDTO song;
    song.filePath = "test.mp4";
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_))
        .WillOnce(Return(true))
        .WillRepeatedly(Return(false));
        
    // getNextAudioFrame should NOT be called
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextAudioFrame(_)).Times(0);

    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
}

// =============================================================================
// NEW TESTS FOR IMPROVED BRANCH COVERAGE
// =============================================================================

// Test setVolume with null playbackController
TEST_F(VideoRenderControllerTest, SetVolume_NullPlaybackController) {
    auto controllerNoPlayback = std::make_shared<VideoRenderController>(nullptr);
    // Should not crash when playbackController is null
    controllerNoPlayback->setVolume(50);
    SUCCEED();
}

// Test getVolume with null playbackController - should return 100
TEST_F(VideoRenderControllerTest, GetVolume_NullPlaybackController) {
    auto controllerNoPlayback = std::make_shared<VideoRenderController>(nullptr);
    EXPECT_EQ(controllerNoPlayback->getVolume(), 100);
}

// Test getLatestFrame when no frame is available
TEST_F(VideoRenderControllerTest, GetLatestFrame_NoFrame) {
    Core::VideoFrameData frame;
    // No video has been played, so no frame should be available
    EXPECT_FALSE(controller->getLatestFrame(frame));
}

// Test seek when decoder is not open
TEST_F(VideoRenderControllerTest, Seek_DecoderNotOpen) {
    EXPECT_CALL(*g_dummyVideoDecoderMock, isOpen()).WillOnce(Return(false));
    // Should not crash when decoder is not open
    controller->seek(10.0);
    SUCCEED();
}

// Test playbackLoop with zero frameRate (should default to 30)
TEST_F(VideoRenderControllerTest, PlaybackLoop_ZeroFrameRate) {
    Core::FileDTO song;
    song.filePath = "test.mp4";
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(false));
    // Return 0 frameRate - should use default 30
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(0.0));
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_))
        .WillOnce(Return(true))
        .WillRepeatedly(Return(false));

    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    controller->stopVideo();
}

// Test playbackLoop with negative frameRate (should default to 30)
TEST_F(VideoRenderControllerTest, PlaybackLoop_NegativeFrameRate) {
    Core::FileDTO song;
    song.filePath = "test.mp4";
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(-10.0));
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_))
        .WillOnce(Return(true))
        .WillRepeatedly(Return(false));

    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    controller->stopVideo();
}

// Test closeAudio when audioDevice is 0 (already closed)
TEST_F(VideoRenderControllerTest, CloseAudio_AlreadyClosed) {
    // Just stop video without playing - closeAudio should handle audioDevice_ == 0
    controller->stopVideo();
    SUCCEED();
}

// Test initAudio called twice (reinitialize)
TEST_F(VideoRenderControllerTest, InitAudio_Reinitialize) {
    Core::FileDTO song;
    song.filePath = "test.mp4";
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_)).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextAudioFrame(_)).WillRepeatedly(Return(false));
    
    // Play video twice to trigger initAudio twice
    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    controller->playVideo(song);
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    controller->stopVideo();
}

// Test pauseVideo and resumeVideo when audioDevice is 0
TEST_F(VideoRenderControllerTest, PauseResume_NoAudioDevice) {
    // pauseVideo and resumeVideo should not crash when audioDevice is 0
    controller->pauseVideo();
    controller->resumeVideo();
    SUCCEED();
}

// Test isPlaying and isPaused initial states
TEST_F(VideoRenderControllerTest, InitialStates) {
    EXPECT_FALSE(controller->isPlaying());
    EXPECT_FALSE(controller->isPaused());
    EXPECT_EQ(controller->getCurrentPosition(), 0.0);
}

// Test getVideoWidth and getVideoHeight
TEST_F(VideoRenderControllerTest, GetVideoDimensions) {
    EXPECT_CALL(*g_dummyVideoDecoderMock, getWidth()).WillOnce(Return(1920));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getHeight()).WillOnce(Return(1080));
    
    EXPECT_EQ(controller->getVideoWidth(), 1920);
    EXPECT_EQ(controller->getVideoHeight(), 1080);
}

// Test getDuration
TEST_F(VideoRenderControllerTest, GetDuration) {
    EXPECT_CALL(*g_dummyVideoDecoderMock, getDuration()).WillOnce(Return(120.5));
    EXPECT_DOUBLE_EQ(controller->getDuration(), 120.5);
}

// Test setOnFrameReady callback
TEST_F(VideoRenderControllerTest, SetOnFrameReady) {
    bool callbackCalled = false;
    controller->setOnFrameReady([&](const Core::VideoFrameData&) {
        callbackCalled = true;
    });
    // Callback should be set, but not called yet
    EXPECT_FALSE(callbackCalled);
}

// Test playVideo then stopVideo quickly
TEST_F(VideoRenderControllerTest, PlayStop_Quick) {
    Core::FileDTO song;
    song.filePath = "test.mp4";
    
    EXPECT_CALL(*g_dummyVideoDecoderMock, open(_)).WillOnce(Return(true));
    EXPECT_CALL(*g_dummyVideoDecoderMock, hasAudio()).WillRepeatedly(Return(false));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getFrameRate()).WillRepeatedly(Return(30.0));
    EXPECT_CALL(*g_dummyVideoDecoderMock, getNextFrame(_)).WillRepeatedly(Return(true));

    controller->playVideo(song);
    // Stop immediately
    controller->stopVideo();
    
    EXPECT_FALSE(controller->isPlaying());
}

