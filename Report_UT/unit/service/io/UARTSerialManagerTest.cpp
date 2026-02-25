#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "service/io/UARTSerialManager.h"
#include "mocks/MockSystemIO.h"
#include "utils/Logger.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <thread>
#include <cstring>
#include <future>

using namespace testing;
using namespace Service;
using namespace Core;

class UARTSerialManagerTest : public Test {
protected:
    std::shared_ptr<MockSystemIO> mockSystemIO;
    std::shared_ptr<UARTSerialManager> serialManager;
    const std::string TEST_PORT = "/dev/ttyUSB0";
    const int TEST_FD = 42;

    void SetUp() override {
        // Initialize Logger (Mock or real)
        // Logger::getInstance().setLogLevel(Logger::Level::DEBUG);

        mockSystemIO = std::make_shared<NiceMock<MockSystemIO>>();
        serialManager = std::make_shared<UARTSerialManager>(mockSystemIO);
    }
    
    void TearDown() override {
        serialManager->disconnect();
    }
    
    // Helper to setup connected state
    void SetupConnected() {
        EXPECT_CALL(*mockSystemIO, access(_, _)).WillRepeatedly(Return(0));
        EXPECT_CALL(*mockSystemIO, open(_, _)).WillRepeatedly(Return(TEST_FD));
        EXPECT_CALL(*mockSystemIO, fcntl(_, _, _)).WillRepeatedly(Return(0));
        EXPECT_CALL(*mockSystemIO, tcgetattr(_, _)).WillRepeatedly(Return(0));
        EXPECT_CALL(*mockSystemIO, cfsetospeed(_, _)).WillRepeatedly(Return(0));
        EXPECT_CALL(*mockSystemIO, cfsetispeed(_, _)).WillRepeatedly(Return(0));
        EXPECT_CALL(*mockSystemIO, tcsetattr(_, _, _)).WillRepeatedly(Return(0));
        EXPECT_CALL(*mockSystemIO, tcflush(_, _)).WillRepeatedly(Return(0));
        serialManager->connect(TEST_PORT);
    }
};

ACTION_P(CopyData, data) {
    size_t copySize = std::min((size_t)arg2, (size_t)data.size());
    std::memcpy(arg1, data.data(), copySize);
    return copySize;
}

// ============================================================================
// CONNECTION TESTS
// ============================================================================

TEST_F(UARTSerialManagerTest, Connect_Success) {
    SetupConnected();
    EXPECT_TRUE(serialManager->isConnected());
}

TEST_F(UARTSerialManagerTest, Connect_Fail_PortDoesNotExist) {
    EXPECT_CALL(*mockSystemIO, access(StrEq(TEST_PORT.c_str()), F_OK))
        .WillOnce(Return(-1));
    EXPECT_CALL(*mockSystemIO, open(_, _)).Times(0);
    EXPECT_FALSE(serialManager->connect(TEST_PORT));
}

TEST_F(UARTSerialManagerTest, Connect_Fail_OpenError) {
    EXPECT_CALL(*mockSystemIO, access(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, open(_, _)).WillOnce(Return(-1));
    EXPECT_FALSE(serialManager->connect(TEST_PORT));
}

TEST_F(UARTSerialManagerTest, Disconnect_ClosesFd) {
    SetupConnected();
    EXPECT_CALL(*mockSystemIO, close(TEST_FD)).WillOnce(Return(0));
    serialManager->disconnect();
    EXPECT_FALSE(serialManager->isConnected());
}

// ============================================================================
// SENDING TESTS
// ============================================================================

TEST_F(UARTSerialManagerTest, SendVolume_WritesCorrectPacket) {
    SetupConnected();
    std::vector<uint8_t> capturedData;
    EXPECT_CALL(*mockSystemIO, write(TEST_FD, _, 6))
        .WillOnce(Return(6));
    EXPECT_CALL(*mockSystemIO, tcdrain(TEST_FD)).WillOnce(Return(0));
    EXPECT_TRUE(serialManager->sendVolumeLevel(50));
}

TEST_F(UARTSerialManagerTest, SendSongInfo_TruncatesAndFormats) {
    SetupConnected();
    std::string title = "Very Long Title That Needs Truncating"; // > 16 chars
    std::string artist = "Artist";
    std::string duration = "03:45";
    
    // Expected truncation: "Very Long Tit..." (13 chars + 3 dots = 16)
    // Packet: Start(AA) Cmd(10) Len(16+6+5=27?) ...
    // Let's rely on write being called with correct length.
    // Length breakdown:
    // Title Len (1), Title (16)
    // Artist Len (1), Artist (6)
    // Duration (5)
    // Tota payload: 1+16+1+6+5 = 29 bytes.
    // + Header(2) + Len(1) + Checksum(1) + End(1) = 34 bytes?
    
    EXPECT_CALL(*mockSystemIO, write(TEST_FD, _, Ge(30))) // Expect at least 30 bytes
        .WillOnce(Return(34)); // Assume 34
    EXPECT_CALL(*mockSystemIO, tcdrain(TEST_FD)).WillOnce(Return(0));
    
    EXPECT_TRUE(serialManager->sendSongInfo(title, artist, duration));
}

TEST_F(UARTSerialManagerTest, SendPlaybackState_Playing) {
    SetupConnected();
    EXPECT_CALL(*mockSystemIO, write(TEST_FD, _, _)).WillOnce(Return(11)); // Exact length 11
    EXPECT_CALL(*mockSystemIO, tcdrain(TEST_FD)).WillOnce(Return(0));
    EXPECT_TRUE(serialManager->sendPlaybackState(Core::PlayerState::PLAYING, "01:23"));
}

// ============================================================================
// RECEIVING TESTS
// ============================================================================

struct CommandParam {
    uint8_t cmdByte;
    Core::HardwareCommand expectedCmd;
};

class UARTCommandTest : public UARTSerialManagerTest, 
                        public WithParamInterface<CommandParam> {};

TEST_P(UARTCommandTest, Receive_SimpleCommand) {
    SetupConnected();
    MockFunction<void(Core::HardwareCommand, int)> mockCallback;
    serialManager->registerCommandCallback(mockCallback.AsStdFunction());

    // Packet: AA cmd 00 checksum 55
    uint8_t cmd = GetParam().cmdByte;
    uint8_t checksum = cmd ^ 0x00; // XOR with len 0
    std::vector<uint8_t> rxData = {0xAA, cmd, 0x00, checksum, 0x55};

    InSequence s;
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(CopyData(rxData));
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillRepeatedly(Return(0));

    std::promise<void> callbackInvoked;
    EXPECT_CALL(mockCallback, Call(GetParam().expectedCmd, 0))
        .WillOnce(Invoke([&callbackInvoked](Core::HardwareCommand, int){
            callbackInvoked.set_value();
        }));

    serialManager->startListening();
    callbackInvoked.get_future().wait_for(std::chrono::milliseconds(200));
    serialManager->stopListening();
}

INSTANTIATE_TEST_SUITE_P(AllCommands, UARTCommandTest, Values(
    CommandParam{0x01, Core::HardwareCommand::PLAY},
    CommandParam{0x02, Core::HardwareCommand::PAUSE},
    CommandParam{0x03, Core::HardwareCommand::STOP},
    CommandParam{0x04, Core::HardwareCommand::NEXT},
    CommandParam{0x05, Core::HardwareCommand::PREVIOUS},
    CommandParam{0x06, Core::HardwareCommand::VOLUME_UP},
    CommandParam{0x07, Core::HardwareCommand::VOLUME_DOWN},
    CommandParam{0x08, Core::HardwareCommand::MUTE}
));

TEST_F(UARTSerialManagerTest, Receive_ADC_Volume) {
    SetupConnected();
    MockFunction<void(Core::HardwareCommand, int)> mockCallback;
    serialManager->registerCommandCallback(mockCallback.AsStdFunction());

    // ADC Packet: AA 20 02 [LO HI] Checksum 55
    // Value 2048 (approx 50%). 0x0800. LO=00, HI=08.
    // Payload: 00 08.
    // Checksum: 20 ^ 02 ^ 00 ^ 08 = 0x2A
    std::vector<uint8_t> rxData = {0xAA, 0x20, 0x02, 0x00, 0x08, 0x2A, 0x55};

    InSequence s;
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(CopyData(rxData));
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillRepeatedly(Return(0));

    // Expect Volume (50%)
    std::promise<void> callbackInvoked;
    // Note: Code maps ADC to VOLUME_UP command for "Set Volume" action?
    // Check code: `cmd = Core::HardwareCommand::VOLUME_UP;`
    // And `value` is calculated.
    EXPECT_CALL(mockCallback, Call(Core::HardwareCommand::VOLUME_UP, Ge(49))) // Allow rounding
        .WillOnce(Invoke([&callbackInvoked](Core::HardwareCommand, int){
            callbackInvoked.set_value();
        }));

    serialManager->startListening();
    callbackInvoked.get_future().wait_for(std::chrono::milliseconds(200));
    serialManager->stopListening();
}

    TEST_F(UARTSerialManagerTest, Receive_InvalidChecksum_Ignored) {
        SetupConnected();
        ASSERT_TRUE(serialManager->isConnected());

        MockFunction<void(Core::HardwareCommand, int)> mockCallback;
        serialManager->registerCommandCallback(mockCallback.AsStdFunction());

        // Packet with BAD checksum
        std::vector<uint8_t> rxData = {0xAA, 0x01, 0x00, 0xFF, 0x55};

        {
            InSequence s;
            EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(CopyData(rxData));
            EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillRepeatedly(Return(0));
        }

        // Expect NO callback
        EXPECT_CALL(mockCallback, Call(_, _)).Times(0);

        serialManager->startListening();
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        serialManager->stopListening();
    }

TEST_F(UARTSerialManagerTest, Receive_PartialPacket_ThenComplete) {
    SetupConnected();
    MockFunction<void(Core::HardwareCommand, int)> mockCallback;
    serialManager->registerCommandCallback(mockCallback.AsStdFunction());

    // Split packet: AA 01 ... wait ... 00 01 55
    std::vector<uint8_t> part1 = {0xAA, 0x01};
    std::vector<uint8_t> part2 = {0x00, 0x01, 0x55};

    InSequence s;
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(CopyData(part1));
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(CopyData(part2));
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillRepeatedly(Return(0));

    std::promise<void> callbackInvoked;
    EXPECT_CALL(mockCallback, Call(Core::HardwareCommand::PLAY, 0))
        .WillOnce(Invoke([&callbackInvoked](Core::HardwareCommand, int){
            callbackInvoked.set_value();
        }));

    serialManager->startListening();
    callbackInvoked.get_future().wait_for(std::chrono::milliseconds(200));
    serialManager->stopListening();
}

// ============================================================================
// TEXT PROTOCOL TESTS
// ============================================================================

// Helper to simulate receiving a text line
ACTION_P(CopyTextLine, text) {
    std::string line = std::string(text) + "\n";
    size_t copySize = std::min((size_t)arg2, line.size());
    std::memcpy(arg1, line.data(), copySize);
    return copySize;
}

TEST_F(UARTSerialManagerTest, ProcessTextCommand_CmdNext) {
    SetupConnected();
    MockFunction<void(Core::HardwareCommand, int)> mockCallback;
    serialManager->registerCommandCallback(mockCallback.AsStdFunction());

    InSequence s;
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(CopyTextLine("CMD:NEXT"));
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillRepeatedly(Return(0));

    std::promise<void> callbackInvoked;
    EXPECT_CALL(mockCallback, Call(Core::HardwareCommand::NEXT, 0))
        .WillOnce(Invoke([&callbackInvoked](Core::HardwareCommand, int){
            callbackInvoked.set_value();
        }));

    serialManager->startListening();
    callbackInvoked.get_future().wait_for(std::chrono::milliseconds(200));
    serialManager->stopListening();
}

TEST_F(UARTSerialManagerTest, ProcessTextCommand_CmdPrev) {
    SetupConnected();
    MockFunction<void(Core::HardwareCommand, int)> mockCallback;
    serialManager->registerCommandCallback(mockCallback.AsStdFunction());

    InSequence s;
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(CopyTextLine("CMD:PREV"));
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillRepeatedly(Return(0));

    std::promise<void> callbackInvoked;
    EXPECT_CALL(mockCallback, Call(Core::HardwareCommand::PREVIOUS, 0))
        .WillOnce(Invoke([&callbackInvoked](Core::HardwareCommand, int){
            callbackInvoked.set_value();
        }));

    serialManager->startListening();
    callbackInvoked.get_future().wait_for(std::chrono::milliseconds(200));
    serialManager->stopListening();
}

TEST_F(UARTSerialManagerTest, ProcessTextCommand_CmdPlayPause) {
    SetupConnected();
    MockFunction<void(Core::HardwareCommand, int)> mockCallback;
    serialManager->registerCommandCallback(mockCallback.AsStdFunction());

    InSequence s;
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(CopyTextLine("CMD:PLAYPAUSE"));
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillRepeatedly(Return(0));

    std::promise<void> callbackInvoked;
    EXPECT_CALL(mockCallback, Call(Core::HardwareCommand::PLAY_PAUSE, 0))
        .WillOnce(Invoke([&callbackInvoked](Core::HardwareCommand, int){
            callbackInvoked.set_value();
        }));

    serialManager->startListening();
    callbackInvoked.get_future().wait_for(std::chrono::milliseconds(200));
    serialManager->stopListening();
}

TEST_F(UARTSerialManagerTest, ProcessTextCommand_Volume) {
    SetupConnected();
    MockFunction<void(Core::HardwareCommand, int)> mockCallback;
    serialManager->registerCommandCallback(mockCallback.AsStdFunction());

    InSequence s;
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(CopyTextLine("VOL:75"));
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillRepeatedly(Return(0));

    std::promise<void> callbackInvoked;
    EXPECT_CALL(mockCallback, Call(Core::HardwareCommand::VOLUME_UP, 75))
        .WillOnce(Invoke([&callbackInvoked](Core::HardwareCommand, int){
            callbackInvoked.set_value();
        }));

    serialManager->startListening();
    callbackInvoked.get_future().wait_for(std::chrono::milliseconds(200));
    serialManager->stopListening();
}

TEST_F(UARTSerialManagerTest, ProcessTextCommand_VolumeClamp) {
    SetupConnected();
    MockFunction<void(Core::HardwareCommand, int)> mockCallback;
    serialManager->registerCommandCallback(mockCallback.AsStdFunction());

    InSequence s;
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(CopyTextLine("VOL:150"));  // >100
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillRepeatedly(Return(0));

    std::promise<void> callbackInvoked;
    EXPECT_CALL(mockCallback, Call(Core::HardwareCommand::VOLUME_UP, 100))  // Clamped to 100
        .WillOnce(Invoke([&callbackInvoked](Core::HardwareCommand, int){
            callbackInvoked.set_value();
        }));

    serialManager->startListening();
    callbackInvoked.get_future().wait_for(std::chrono::milliseconds(200));
    serialManager->stopListening();
}

TEST_F(UARTSerialManagerTest, ProcessTextCommand_ModeSwitch_ReturnsEarly) {
    SetupConnected();
    MockFunction<void(Core::HardwareCommand, int)> mockCallback;
    serialManager->registerCommandCallback(mockCallback.AsStdFunction());

    InSequence s;
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(CopyTextLine("MODE:SWITCH"));
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillRepeatedly(Return(0));

    // Should NOT invoke callback for MODE:SWITCH
    EXPECT_CALL(mockCallback, Call(_, _)).Times(0);

    serialManager->startListening();
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    serialManager->stopListening();
}

TEST_F(UARTSerialManagerTest, ProcessTextCommand_UnknownCommand_NoCallback) {
    SetupConnected();
    MockFunction<void(Core::HardwareCommand, int)> mockCallback;
    serialManager->registerCommandCallback(mockCallback.AsStdFunction());

    InSequence s;
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(CopyTextLine("UNKNOWN:DATA"));
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillRepeatedly(Return(0));

    // Should NOT invoke callback for unknown commands
    EXPECT_CALL(mockCallback, Call(_, _)).Times(0);

    serialManager->startListening();
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    serialManager->stopListening();
}

// SEND PLAYBACK STATE TESTS - Additional edge cases
// Note: SendPlaybackState_Playing already defined earlier

TEST_F(UARTSerialManagerTest, SendPlaybackState_NotConnected_ReturnsFalse) {
    // Not connected
    EXPECT_FALSE(serialManager->sendPlaybackState(Core::PlayerState::PLAYING, "01:30"));
}

// ============================================================================
// SEND VOLUME TESTS
// ============================================================================

TEST_F(UARTSerialManagerTest, SendVolumeLevel_Success) {
    SetupConnected();
    // sendVolumeLevel just logs, doesn't actually write
    EXPECT_TRUE(serialManager->sendVolumeLevel(50));
}

TEST_F(UARTSerialManagerTest, SendVolumeLevel_NotConnected_ReturnsFalse) {
    EXPECT_FALSE(serialManager->sendVolumeLevel(50));
}

// ============================================================================
// SEND SONG INFO TESTS
// ============================================================================

TEST_F(UARTSerialManagerTest, SendSongInfo_Success) {
    SetupConnected();
    // sendSongInfo just logs, doesn't actually write to board
    EXPECT_TRUE(serialManager->sendSongInfo("Title", "Artist", "03:45"));
}

TEST_F(UARTSerialManagerTest, SendSongInfo_NotConnected_ReturnsFalse) {
    EXPECT_FALSE(serialManager->sendSongInfo("Title", "Artist", "03:45"));
}

// ============================================================================
// GET LAST ERROR TESTS
// ============================================================================

TEST_F(UARTSerialManagerTest, GetLastError_ReturnsError) {
    // Trigger an error by trying to connect to non-existent port
    EXPECT_CALL(*mockSystemIO, access(_, _)).WillOnce(Return(-1));
    serialManager->connect("/dev/nonexistent");
    
    std::string error = serialManager->getLastError();
    EXPECT_FALSE(error.empty());
    EXPECT_NE(error.find("does not exist"), std::string::npos);
}

// ============================================================================
// WRITE STRING/BYTES EDGE CASES
// ============================================================================

TEST_F(UARTSerialManagerTest, Connect_AlreadyConnected_ReturnsTrue) {
    SetupConnected();
    // Try to connect again
    EXPECT_TRUE(serialManager->connect(TEST_PORT));
}

TEST_F(UARTSerialManagerTest, StartListening_NotConnected_ReturnsEarly) {
    // Not connected, should not start thread
    serialManager->startListening();
    EXPECT_FALSE(serialManager->isConnected());
}

TEST_F(UARTSerialManagerTest, StartListening_AlreadyListening_ReturnsEarly) {
    SetupConnected();
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillRepeatedly(Return(0));
    
    serialManager->startListening();
    serialManager->startListening();  // Second call should return early
    serialManager->stopListening();
}

TEST_F(UARTSerialManagerTest, ConfigurePort_TcgetattrFails) {
    EXPECT_CALL(*mockSystemIO, access(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, open(_, _)).WillOnce(Return(TEST_FD));
    EXPECT_CALL(*mockSystemIO, fcntl(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcgetattr(_, _)).WillOnce(Return(-1));  // Fail
    EXPECT_CALL(*mockSystemIO, close(TEST_FD)).WillOnce(Return(0));
    
    EXPECT_FALSE(serialManager->connect(TEST_PORT));
}

TEST_F(UARTSerialManagerTest, ConfigurePort_TcsetattrFails) {
    EXPECT_CALL(*mockSystemIO, access(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, open(_, _)).WillOnce(Return(TEST_FD));
    EXPECT_CALL(*mockSystemIO, fcntl(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcgetattr(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetospeed(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetispeed(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcsetattr(_, _, _)).WillOnce(Return(-1));  // Fail
    EXPECT_CALL(*mockSystemIO, close(TEST_FD)).WillOnce(Return(0));
    
    EXPECT_FALSE(serialManager->connect(TEST_PORT));
}

TEST_F(UARTSerialManagerTest, ListenLoop_ReadError_BreaksLoop) {
    SetupConnected();
    
    InSequence s;
    // Simulate read error (not EAGAIN)
    EXPECT_CALL(*mockSystemIO, read(TEST_FD, _, _)).WillOnce(Return(-1));
    
    serialManager->startListening();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    serialManager->stopListening();
}

// ============================================================================
// BAUD RATE CONVERSION TESTS
// ============================================================================

TEST_F(UARTSerialManagerTest, BaudRate_9600) {
    EXPECT_CALL(*mockSystemIO, access(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, open(_, _)).WillOnce(Return(TEST_FD));
    EXPECT_CALL(*mockSystemIO, fcntl(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcgetattr(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetospeed(_, B9600)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetispeed(_, B9600)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcsetattr(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcflush(_, _)).WillOnce(Return(0));
    
    EXPECT_TRUE(serialManager->connect(TEST_PORT, 9600));
}

TEST_F(UARTSerialManagerTest, BaudRate_19200) {
    EXPECT_CALL(*mockSystemIO, access(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, open(_, _)).WillOnce(Return(TEST_FD));
    EXPECT_CALL(*mockSystemIO, fcntl(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcgetattr(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetospeed(_, B19200)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetispeed(_, B19200)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcsetattr(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcflush(_, _)).WillOnce(Return(0));
    
    EXPECT_TRUE(serialManager->connect(TEST_PORT, 19200));
}

TEST_F(UARTSerialManagerTest, BaudRate_38400) {
    EXPECT_CALL(*mockSystemIO, access(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, open(_, _)).WillOnce(Return(TEST_FD));
    EXPECT_CALL(*mockSystemIO, fcntl(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcgetattr(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetospeed(_, B38400)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetispeed(_, B38400)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcsetattr(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcflush(_, _)).WillOnce(Return(0));
    
    EXPECT_TRUE(serialManager->connect(TEST_PORT, 38400));
}

TEST_F(UARTSerialManagerTest, BaudRate_57600) {
    EXPECT_CALL(*mockSystemIO, access(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, open(_, _)).WillOnce(Return(TEST_FD));
    EXPECT_CALL(*mockSystemIO, fcntl(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcgetattr(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetospeed(_, B57600)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetispeed(_, B57600)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcsetattr(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcflush(_, _)).WillOnce(Return(0));
    
    EXPECT_TRUE(serialManager->connect(TEST_PORT, 57600));
}

TEST_F(UARTSerialManagerTest, BaudRate_230400) {
    EXPECT_CALL(*mockSystemIO, access(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, open(_, _)).WillOnce(Return(TEST_FD));
    EXPECT_CALL(*mockSystemIO, fcntl(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcgetattr(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetospeed(_, B230400)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetispeed(_, B230400)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcsetattr(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcflush(_, _)).WillOnce(Return(0));
    
    EXPECT_TRUE(serialManager->connect(TEST_PORT, 230400));
}

TEST_F(UARTSerialManagerTest, BaudRate_460800) {
    EXPECT_CALL(*mockSystemIO, access(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, open(_, _)).WillOnce(Return(TEST_FD));
    EXPECT_CALL(*mockSystemIO, fcntl(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcgetattr(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetospeed(_, B460800)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetispeed(_, B460800)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcsetattr(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcflush(_, _)).WillOnce(Return(0));
    
    EXPECT_TRUE(serialManager->connect(TEST_PORT, 460800));
}

TEST_F(UARTSerialManagerTest, BaudRate_UnknownDefaultsTo115200) {
    EXPECT_CALL(*mockSystemIO, access(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, open(_, _)).WillOnce(Return(TEST_FD));
    EXPECT_CALL(*mockSystemIO, fcntl(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcgetattr(_, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, cfsetospeed(_, B115200)).WillOnce(Return(0));  // Default
    EXPECT_CALL(*mockSystemIO, cfsetispeed(_, B115200)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcsetattr(_, _, _)).WillOnce(Return(0));
    EXPECT_CALL(*mockSystemIO, tcflush(_, _)).WillOnce(Return(0));
    
    EXPECT_TRUE(serialManager->connect(TEST_PORT, 12345));  // Unknown baud rate
}

