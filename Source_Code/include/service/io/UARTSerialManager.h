#ifndef UART_SERIAL_MANAGER_H
#define UART_SERIAL_MANAGER_H

#include "../../core/Types.h"
#include "../../core/Constants.h"
#include "../../core/IHardwareService.h"
#include "../../core/ISystemIO.h"

#include <string>
#include <mutex>
#include <atomic>
#include <thread>
#include <functional>
#include <vector>
#include <queue>
#include <memory>

/**
 * @file UARTSerialManager.h
 * @brief IHardwareService implementation — UART communication with the S32K144 board.
 *
 * Responsibilities:
 * - [HI-01] Receive control signals from the board (buttons, ADC)
 * - [HI-02] Send display data to the board's LCD
 * - [NFR-01] Latency < 200 ms
 *
 * Uses the Linux termios API for serial-port configuration.
 * A dedicated thread continuously reads incoming data [UC 6.1].
 */

namespace Service {

/**
 * @brief Packet parser state machine (kept for protocol reference).
 */
enum class PacketParseState {
    WAIT_START,     ///< Wait for the start byte (0xAA).
    READ_COMMAND,   ///< Read the command code.
    READ_LENGTH,    ///< Read the payload length.
    READ_DATA,      ///< Read the payload bytes.
    READ_CHECKSUM,  ///< Read and verify the checksum.
    WAIT_END        ///< Wait for the end byte (0x55).
};

/**
 * @brief IHardwareService implementation using UART/termios.
 */
class UARTSerialManager : public Core::IHardwareService {
public:
    UARTSerialManager(std::shared_ptr<Core::ISystemIO> systemIO = nullptr);
    ~UARTSerialManager() override;

    // Non-copyable
    UARTSerialManager(const UARTSerialManager&) = delete;
    UARTSerialManager& operator=(const UARTSerialManager&) = delete;

    // ========================================================================
    // CONNECTION MANAGEMENT
    // ========================================================================

    bool connect(const std::string& portPath, int baudRate = 115200) override;
    void disconnect() override;
    bool isConnected() const override;

    // ========================================================================
    // RECEIVING (INPUT) [HI-01]
    // ========================================================================

    void startListening() override;
    void stopListening() override;
    void registerCommandCallback(Core::HardwareCommandCallback callback) override;

    // ========================================================================
    // SENDING (OUTPUT) [HI-02]
    // ========================================================================

    bool sendSongInfo(const std::string& title, 
                      const std::string& artist,
                      const std::string& durationFormatted) override;

    bool sendPlaybackState(Core::PlayerState state,
                           const std::string& currentTimeFormatted) override;

    bool sendVolumeLevel(int volumePercent) override;

    // ========================================================================
    // ERROR HANDLING
    // ========================================================================

    std::string getLastError() const override;

private:
    // ========================================================================
    // MEMBER VARIABLES
    // ========================================================================

    int serialFd_;                   ///< File descriptor of the serial port.
    std::string portPath_;           ///< Serial port path (e.g., "/dev/ttyUSB0").
    int baudRate_;                   ///< Configured baud rate.

    // Thread-safe flags
    std::atomic<bool> connected_;    ///< Connection status.
    std::atomic<bool> listening_;    ///< Whether the listener is active.
    std::atomic<bool> stopThread_;   ///< Flag to stop the listener thread.

    // Listener thread
    std::thread listenThread_;       ///< Background thread for reading data.

    // Text protocol line buffer (replaces binary packet parsing)
    std::string rxLineBuffer_;       ///< Buffer for accumulating lines from UART.

    // Command callback
    Core::HardwareCommandCallback commandCallback_;

    // Mutexes
    mutable std::mutex mutex_;       ///< General-purpose mutex.
    mutable std::mutex writeMutex_;  ///< Mutex for write operations.

    // Error handling
    std::string lastError_;
    
    // Dependencies
    std::shared_ptr<Core::ISystemIO> systemIO_;

    // ========================================================================
    // PRIVATE METHODS
    // ========================================================================

    /**
     * @brief Configure the serial port using termios.
     * @param baudRate The baud rate to set.
     * @return true if configuration succeeded.
     */
    bool configurePort(int baudRate);

    /**
     * @brief Convert a numeric baud rate to a termios constant.
     */
    int baudRateToTermios(int baudRate);

    /**
     * @brief Listener thread loop — continuously reads text lines.
     */
    void listenLoop();

    /**
     * @brief Parse and execute a text command from the board.
     * @param line The command line (e.g., "CMD:NEXT", "VOL:50").
     */
    void processTextCommand(const std::string& line);

    /**
     * @brief Send a text string over the serial port.
     * @param str The string to send (including newline).
     * @return true if the send succeeded.
     */
    bool writeString(const std::string& str);

    /**
     * @brief Send raw bytes over the serial port (kept for compatibility).
     */
    bool writeBytes(const std::vector<uint8_t>& data);

    /**
     * @brief Truncate a string to fit the LCD display.
     * @param text   The original string.
     * @param maxLen Maximum character length (default: 16).
     * @return The truncated string.
     */
    std::string truncateForLCD(const std::string& text, int maxLen = 16);

    /**
     * @brief Set the last error message and log it.
     */
    void setError(const std::string& error);
};

} // namespace Service

#endif // UART_SERIAL_MANAGER_H
