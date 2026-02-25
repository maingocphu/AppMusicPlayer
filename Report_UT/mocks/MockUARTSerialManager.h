#ifndef MOCK_UART_SERIAL_MANAGER_H
#define MOCK_UART_SERIAL_MANAGER_H

#include <gmock/gmock.h>
#include "include/service/io/UARTSerialManager.h"

namespace Service {

class MockUARTSerialManager : public UARTSerialManager {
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
};

} // namespace Service

#endif // MOCK_UART_SERIAL_MANAGER_H
