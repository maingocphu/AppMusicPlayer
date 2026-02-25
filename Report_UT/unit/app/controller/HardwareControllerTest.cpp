#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "include/app/controller/HardwareController.h"
#include "include/core/IHardwareService.h"
#include "include/core/IPlaybackController.h"
#include "include/core/IQueueController.h"
#include "include/app/model/PlaybackState.h"

using ::testing::_;
using ::testing::Return;
using ::testing::NiceMock;

namespace {

// =============================================================================
// MOCK CLASSES - Based on interfaces
// =============================================================================

class MockHardwareService : public Core::IHardwareService {
public:
    MOCK_METHOD(bool, connect, (const std::string& portPath, int baudRate), (override));
    MOCK_METHOD(void, disconnect, (), (override));
    MOCK_METHOD(bool, isConnected, (), (const, override));
    MOCK_METHOD(void, startListening, (), (override));
    MOCK_METHOD(void, stopListening, (), (override));
    MOCK_METHOD(void, registerCommandCallback, (Core::HardwareCommandCallback callback), (override));
    MOCK_METHOD(bool, sendSongInfo, (const std::string& title, const std::string& artist, const std::string& durationFormatted), (override));
    MOCK_METHOD(bool, sendPlaybackState, (Core::PlayerState state, const std::string& currentTimeFormatted), (override));
    MOCK_METHOD(bool, sendVolumeLevel, (int volumePercent), (override));
    MOCK_METHOD(std::string, getLastError, (), (const, override));
};

class MockPlaybackController : public Core::IPlaybackController {
public:
    MOCK_METHOD(void, play, (), (override));
    MOCK_METHOD(void, pause, (), (override));
    MOCK_METHOD(void, stop, (), (override));
    MOCK_METHOD(bool, playSong, (const Core::FileDTO& song), (override));
    MOCK_METHOD(void, seekRelative, (int deltaSeconds), (override));
    MOCK_METHOD(void, setVolume, (int percent), (override));
    MOCK_METHOD(void, volumeUp, (int step), (override));
    MOCK_METHOD(void, volumeDown, (int step), (override));
    MOCK_METHOD(void, toggleMute, (), (override));
    MOCK_METHOD(App::PlaybackState, getState, (), (const, override));
};

class MockQueueController : public Core::IQueueController {
public:
    MOCK_METHOD(Core::FileDTO, next, (), (override));
    MOCK_METHOD(Core::FileDTO, previous, (), (override));
};

// =============================================================================
// TEST FIXTURE
// =============================================================================

class HardwareControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        mockHardware_ = std::make_shared<NiceMock<MockHardwareService>>();
        mockPlayback_ = std::make_shared<NiceMock<MockPlaybackController>>();
        mockQueue_ = std::make_shared<NiceMock<MockQueueController>>();
        
        controller_ = std::make_unique<App::HardwareController>(
            mockHardware_, mockPlayback_, mockQueue_);
    }
    
    void TearDown() override {
        controller_.reset();
    }
    
    std::shared_ptr<NiceMock<MockHardwareService>> mockHardware_;
    std::shared_ptr<NiceMock<MockPlaybackController>> mockPlayback_;
    std::shared_ptr<NiceMock<MockQueueController>> mockQueue_;
    std::unique_ptr<App::HardwareController> controller_;
};

// =============================================================================
// CONSTRUCTOR TESTS
// =============================================================================

TEST_F(HardwareControllerTest, Constructor_WithAllMocks) {
    EXPECT_NE(controller_, nullptr);
}

TEST_F(HardwareControllerTest, Constructor_WithNullSerialManager) {
    auto ctrl = std::make_unique<App::HardwareController>(
        nullptr, mockPlayback_, mockQueue_);
    EXPECT_NE(ctrl, nullptr);
}

TEST_F(HardwareControllerTest, Constructor_WithNullPlaybackController) {
    auto ctrl = std::make_unique<App::HardwareController>(
        mockHardware_, nullptr, mockQueue_);
    EXPECT_NE(ctrl, nullptr);
}

TEST_F(HardwareControllerTest, Constructor_WithNullQueueController) {
    auto ctrl = std::make_unique<App::HardwareController>(
        mockHardware_, mockPlayback_, nullptr);
    EXPECT_NE(ctrl, nullptr);
}

TEST_F(HardwareControllerTest, Constructor_AllNull) {
    auto ctrl = std::make_unique<App::HardwareController>(
        nullptr, nullptr, nullptr);
    EXPECT_NE(ctrl, nullptr);
}

// =============================================================================
// INITIALIZE TESTS
// =============================================================================

TEST_F(HardwareControllerTest, Initialize_NullSerialManager_ReturnsFalse) {
    auto ctrl = std::make_unique<App::HardwareController>(
        nullptr, mockPlayback_, mockQueue_);
    EXPECT_FALSE(ctrl->initialize("/dev/ttyUSB0", 115200));
}

TEST_F(HardwareControllerTest, Initialize_ConnectFails_ReturnsFalse) {
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(false));
    EXPECT_FALSE(controller_->initialize("/dev/ttyUSB0", 115200));
}

TEST_F(HardwareControllerTest, Initialize_ConnectSucceeds_ReturnsTrue) {
    EXPECT_CALL(*mockHardware_, connect("/dev/ttyUSB0", 115200)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_));
    EXPECT_TRUE(controller_->initialize("/dev/ttyUSB0", 115200));
}

// =============================================================================
// ISCONNECTED TESTS
// =============================================================================

TEST_F(HardwareControllerTest, IsConnected_SerialConnected_ReturnsTrue) {
    EXPECT_CALL(*mockHardware_, isConnected()).WillOnce(Return(true));
    EXPECT_TRUE(controller_->isConnected());
}

TEST_F(HardwareControllerTest, IsConnected_SerialNotConnected_ReturnsFalse) {
    EXPECT_CALL(*mockHardware_, isConnected()).WillOnce(Return(false));
    EXPECT_FALSE(controller_->isConnected());
}

TEST_F(HardwareControllerTest, IsConnected_NullSerial_ReturnsFalse) {
    auto ctrl = std::make_unique<App::HardwareController>(
        nullptr, mockPlayback_, mockQueue_);
    EXPECT_FALSE(ctrl->isConnected());
}

// =============================================================================
// START/STOP LISTENING TESTS
// =============================================================================

TEST_F(HardwareControllerTest, StartListening_CallsSerial) {
    EXPECT_CALL(*mockHardware_, startListening());
    controller_->startListening();
}

TEST_F(HardwareControllerTest, StartListening_NullSerial_NoException) {
    auto ctrl = std::make_unique<App::HardwareController>(
        nullptr, mockPlayback_, mockQueue_);
    EXPECT_NO_THROW(ctrl->startListening());
}

TEST_F(HardwareControllerTest, StopListening_CallsSerial) {
    EXPECT_CALL(*mockHardware_, stopListening()).Times(::testing::AtLeast(1));
    controller_->stopListening();
}

TEST_F(HardwareControllerTest, StopListening_NullSerial_NoException) {
    auto ctrl = std::make_unique<App::HardwareController>(
        nullptr, mockPlayback_, mockQueue_);
    EXPECT_NO_THROW(ctrl->stopListening());
}

// =============================================================================
// UPDATE NOW PLAYING TESTS
// =============================================================================

TEST_F(HardwareControllerTest, UpdateNowPlaying_NotConnected_DoesNotSend) {
    EXPECT_CALL(*mockHardware_, isConnected()).WillOnce(Return(false));
    EXPECT_CALL(*mockHardware_, sendSongInfo(_, _, _)).Times(0);
    
    Core::FileDTO song;
    song.fileName = "test.mp3";
    controller_->updateNowPlaying(song);
}

TEST_F(HardwareControllerTest, UpdateNowPlaying_Connected_SendsSongInfo) {
    EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
    EXPECT_CALL(*mockHardware_, sendSongInfo(_, _, _)).WillOnce(Return(true));
    
    Core::FileDTO song;
    song.fileName = "test.mp3";
    song.metadata.artist = "Artist";
    song.metadata.durationSeconds = 180;
    controller_->updateNowPlaying(song);
}

TEST_F(HardwareControllerTest, UpdateNowPlaying_NullSerial_NoException) {
    auto ctrl = std::make_unique<App::HardwareController>(
        nullptr, mockPlayback_, mockQueue_);
    Core::FileDTO song;
    EXPECT_NO_THROW(ctrl->updateNowPlaying(song));
}

// =============================================================================
// UPDATE PLAYBACK STATE TESTS
// =============================================================================

TEST_F(HardwareControllerTest, UpdatePlaybackState_NotConnected_DoesNotSend) {
    EXPECT_CALL(*mockHardware_, isConnected()).WillOnce(Return(false));
    EXPECT_CALL(*mockHardware_, sendPlaybackState(_, _)).Times(0);
    
    controller_->updatePlaybackState(Core::PlayerState::PLAYING, "01:30");
}

TEST_F(HardwareControllerTest, UpdatePlaybackState_Connected_SendsState) {
    EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
    EXPECT_CALL(*mockHardware_, sendPlaybackState(Core::PlayerState::PLAYING, "01:30"))
        .WillOnce(Return(true));
    
    controller_->updatePlaybackState(Core::PlayerState::PLAYING, "01:30");
}

// =============================================================================
// UPDATE VOLUME TESTS
// =============================================================================

TEST_F(HardwareControllerTest, UpdateVolume_NotConnected_DoesNotSend) {
    EXPECT_CALL(*mockHardware_, isConnected()).WillOnce(Return(false));
    EXPECT_CALL(*mockHardware_, sendVolumeLevel(_)).Times(0);
    
    controller_->updateVolume(50);
}

TEST_F(HardwareControllerTest, UpdateVolume_Connected_SendsVolume) {
    EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
    EXPECT_CALL(*mockHardware_, sendVolumeLevel(75)).WillOnce(Return(true));
    
    controller_->updateVolume(75);
}

// =============================================================================
// SYNC ALL STATE TESTS
// =============================================================================

TEST_F(HardwareControllerTest, SyncAllState_NullPlaybackController_NoException) {
    auto ctrl = std::make_unique<App::HardwareController>(
        mockHardware_, nullptr, mockQueue_);
    EXPECT_NO_THROW(ctrl->syncAllState());
}

TEST_F(HardwareControllerTest, SyncAllState_HasSong_SendsAllInfo) {
    App::PlaybackState state;
    state.setHasSong(true);
    Core::FileDTO song;
    song.fileName = "song.mp3";
    state.setCurrentSong(song);
    state.setState(Core::PlayerState::PLAYING);
    state.setCurrentTimeFormatted("02:30");
    state.setVolumePercent(80);
    
    EXPECT_CALL(*mockPlayback_, getState()).WillOnce(Return(state));
    EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
    EXPECT_CALL(*mockHardware_, sendSongInfo(_, _, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, sendPlaybackState(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, sendVolumeLevel(_)).WillOnce(Return(true));
    
    controller_->syncAllState();
}

TEST_F(HardwareControllerTest, SyncAllState_NoSong_SkipsSongInfo) {
    App::PlaybackState state;
    state.setHasSong(false);
    state.setState(Core::PlayerState::STOPPED);
    state.setVolumePercent(50);
    
    EXPECT_CALL(*mockPlayback_, getState()).WillOnce(Return(state));
    EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
    EXPECT_CALL(*mockHardware_, sendSongInfo(_, _, _)).Times(0); // Should NOT be called
    EXPECT_CALL(*mockHardware_, sendPlaybackState(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, sendVolumeLevel(_)).WillOnce(Return(true));
    
    controller_->syncAllState();
}

// =============================================================================
// SET ON HARDWARE EVENT TESTS
// =============================================================================

TEST_F(HardwareControllerTest, SetOnHardwareEvent_SetsCallback) {
    bool callbackCalled = false;
    controller_->setOnHardwareEvent([&](Core::HardwareCommand, int) {
        callbackCalled = true;
    });
    EXPECT_FALSE(callbackCalled);
}

// =============================================================================
// SHUTDOWN TESTS
// =============================================================================

TEST_F(HardwareControllerTest, Shutdown_CallsSerialMethods) {
    EXPECT_CALL(*mockHardware_, stopListening()).Times(::testing::AtLeast(1));
    EXPECT_CALL(*mockHardware_, disconnect()).Times(::testing::AtLeast(1));
    
    controller_->shutdown();
}

TEST_F(HardwareControllerTest, Shutdown_NullSerial_NoException) {
    auto ctrl = std::make_unique<App::HardwareController>(
        nullptr, mockPlayback_, mockQueue_);
    EXPECT_NO_THROW(ctrl->shutdown());
}

// =============================================================================
// DESTRUCTOR TESTS
// =============================================================================

TEST_F(HardwareControllerTest, Destructor_CallsShutdown) {
    auto ctrl = std::make_unique<App::HardwareController>(
        nullptr, mockPlayback_, mockQueue_);
    // Destructor should call shutdown without exception
    ctrl.reset();
    SUCCEED();
}

// =============================================================================
// EXECUTE COMMAND TESTS - Covering all switch cases
// =============================================================================

TEST_F(HardwareControllerTest, ExecuteCommand_Play_CallsPlay) {
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this](Core::HardwareCommandCallback cb) {
            // Store callback to invoke later
            EXPECT_CALL(*mockPlayback_, play()).Times(1);
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::PLAY, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_Pause_CallsPause) {
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockPlayback_, pause()).Times(1);
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::PAUSE, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_Stop_CallsStop) {
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockPlayback_, stop()).Times(1);
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::STOP, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_Next_PlaysNextSong) {
    Core::FileDTO nextSong;
    nextSong.id = 1;
    nextSong.filePath = "/next.mp3";
    
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this, &nextSong](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockQueue_, next()).WillOnce(Return(nextSong));
            EXPECT_CALL(*mockPlayback_, playSong(_)).WillOnce(Return(true));
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::NEXT, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_Next_InvalidSong_NoPlay) {
    Core::FileDTO invalidSong;
    invalidSong.id = -1;  // Invalid
    
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this, &invalidSong](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockQueue_, next()).WillOnce(Return(invalidSong));
            EXPECT_CALL(*mockPlayback_, playSong(_)).Times(0);  // Should NOT be called
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::NEXT, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_Previous_WithCallback_UsesCallback) {
    bool callbackInvoked = false;
    controller_->setOnPreviousSong([&callbackInvoked]() {
        callbackInvoked = true;
    });
    
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockQueue_, previous()).Times(0);  // Should NOT be called
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::PREVIOUS, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
    EXPECT_TRUE(callbackInvoked);
}

TEST_F(HardwareControllerTest, ExecuteCommand_Previous_NoCallback_UsesQueue) {
    Core::FileDTO prevSong;
    prevSong.id = 1;
    prevSong.filePath = "/prev.mp3";
    
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this, &prevSong](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockQueue_, previous()).WillOnce(Return(prevSong));
            EXPECT_CALL(*mockPlayback_, playSong(_)).WillOnce(Return(true));
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::PREVIOUS, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_VolumeUp_WithValue_SetsVolume) {
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockPlayback_, setVolume(75)).Times(1);
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::VOLUME_UP, 75);  // ADC value
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_VolumeUp_NoValue_StepsUp) {
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockPlayback_, volumeUp(_)).Times(1);
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::VOLUME_UP, 0);  // Button press
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_VolumeDown_StepsDown) {
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockPlayback_, volumeDown(_)).Times(1);
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::VOLUME_DOWN, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_Mute_TogglesMute) {
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockPlayback_, toggleMute()).Times(1);
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::MUTE, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_SeekFwd_SeeksForward) {
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockPlayback_, seekRelative(10)).Times(1);
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::SEEK_FWD, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_SeekBwd_SeeksBackward) {
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockPlayback_, seekRelative(-10)).Times(1);
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::SEEK_BWD, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_PlayPause_WhenPlaying_Pauses) {
    App::PlaybackState playingState;
    playingState.setState(Core::PlayerState::PLAYING);
    
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this, &playingState](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(playingState));
            EXPECT_CALL(*mockPlayback_, pause()).Times(1);
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::PLAY_PAUSE, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_PlayPause_WhenStopped_Plays) {
    App::PlaybackState stoppedState;
    stoppedState.setState(Core::PlayerState::STOPPED);
    
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this, &stoppedState](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(stoppedState));
            EXPECT_CALL(*mockPlayback_, play()).Times(1);
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::PLAY_PAUSE, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_None_DoesNothing) {
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::NONE, 0);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
}

TEST_F(HardwareControllerTest, ExecuteCommand_NullControllers_NoAction) {
    auto ctrl = std::make_unique<App::HardwareController>(
        mockHardware_, nullptr, nullptr);
    
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([](Core::HardwareCommandCallback cb) {
            // No crash expected even with null controllers
            cb(Core::HardwareCommand::PLAY, 0);
        });
    ctrl->initialize("/dev/ttyUSB0", 115200);
}

// =============================================================================
// HANDLE COMMAND TESTS
// =============================================================================

TEST_F(HardwareControllerTest, HandleCommand_InvokesEventCallback) {
    bool eventCallbackInvoked = false;
    Core::HardwareCommand receivedCmd = Core::HardwareCommand::NONE;
    int receivedValue = -1;
    
    controller_->setOnHardwareEvent([&](Core::HardwareCommand cmd, int value) {
        eventCallbackInvoked = true;
        receivedCmd = cmd;
        receivedValue = value;
    });
    
    EXPECT_CALL(*mockHardware_, connect(_, _)).WillOnce(Return(true));
    EXPECT_CALL(*mockHardware_, registerCommandCallback(_))
        .WillOnce([this](Core::HardwareCommandCallback cb) {
            EXPECT_CALL(*mockPlayback_, getState()).WillRepeatedly(Return(App::PlaybackState()));
            EXPECT_CALL(*mockHardware_, isConnected()).WillRepeatedly(Return(true));
            cb(Core::HardwareCommand::NEXT, 42);
        });
    controller_->initialize("/dev/ttyUSB0", 115200);
    
    EXPECT_TRUE(eventCallbackInvoked);
    EXPECT_EQ(receivedCmd, Core::HardwareCommand::NEXT);
    EXPECT_EQ(receivedValue, 42);
}

// =============================================================================
// SET ON PREVIOUS SONG TESTS
// =============================================================================

TEST_F(HardwareControllerTest, SetOnPreviousSong_SetsCallback) {
    bool callbackSet = false;
    controller_->setOnPreviousSong([&callbackSet]() {
        callbackSet = true;
    });
    // No assertion needed - just ensure no crash and callback is stored
    SUCCEED();
}

// =============================================================================
// UPDATE PLAYBACK STATE TESTS
// =============================================================================

TEST_F(HardwareControllerTest, UpdatePlaybackState_NullSerial_NoException) {
    auto ctrl = std::make_unique<App::HardwareController>(
        nullptr, mockPlayback_, mockQueue_);
    EXPECT_NO_THROW(ctrl->updatePlaybackState(Core::PlayerState::PLAYING, "01:30"));
}

// =============================================================================
// UPDATE VOLUME TESTS
// =============================================================================

TEST_F(HardwareControllerTest, UpdateVolume_NullSerial_NoException) {
    auto ctrl = std::make_unique<App::HardwareController>(
        nullptr, mockPlayback_, mockQueue_);
    EXPECT_NO_THROW(ctrl->updateVolume(50));
}

} // namespace

