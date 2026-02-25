#ifndef I_HARDWARE_SERVICE_H
#define I_HARDWARE_SERVICE_H

#include "Types.h"
#include <functional>
#include <string>

/**
 * @file IHardwareService.h
 * @brief Interface for hardware communication with the S32K144 board via UART.
 *
 * Responsibilities:
 * - Receive control signals from the board (buttons, potentiometer) [HI-01]
 * - Send display data to the board's LCD [HI-02]
 * - Maintain latency < 200ms per [NFR-01]
 *
 * Implemented by UARTSerialManager in service/io.
 */

namespace Core {

/**
 * @brief Callback invoked when a hardware command is received.
 * @param command The command enum value received (see HardwareCommand).
 * @param value   Associated value (e.g., ADC value for volume; 0 for buttons).
 */
using HardwareCommandCallback = std::function<void(HardwareCommand command, int value)>;

/**
 * @brief Interface for the Hardware Service.
 *
 * Designed following the Dependency Inversion Principle (SOLID):
 * - Controllers depend on this abstraction
 * - UARTSerialManager provides the concrete implementation
 */
class IHardwareService {
public:
    /**
     * @brief Virtual destructor for proper cleanup through base pointer.
     */
    virtual ~IHardwareService() = default;

    // ========================================================================
    // CONNECTION MANAGEMENT
    // ========================================================================

    /**
     * @brief Open a connection to the serial port.
     * @param portPath Path to the serial device (e.g., "/dev/ttyUSB0").
     * @param baudRate Communication speed (default: 115200).
     * @return true if the connection was established successfully.
     *
     * @pre The serial port must exist and not be in use by another process.
     */
    virtual bool connect(const std::string& portPath, int baudRate = 115200) = 0;

    /**
     * @brief Close the serial port connection.
     *
     * @post All resources are released and the file descriptor is closed.
     */
    virtual void disconnect() = 0;

    /**
     * @brief Check whether the serial port is currently connected.
     * @return true if connected and the port is operational.
     */
    virtual bool isConnected() const = 0;

    // ========================================================================
    // RECEIVING (INPUT) [HI-01]
    // ========================================================================

    /**
     * @brief Start listening for data on a dedicated background thread.
     *
     * The thread continuously reads the serial buffer, parses packets,
     * and invokes the registered callback when a valid command is received.
     *
     * @pre connect() must have been called successfully.
     */
    virtual void startListening() = 0;

    /**
     * @brief Stop the listening thread.
     *
     * @post The thread is joined and all related resources are released.
     */
    virtual void stopListening() = 0;

    /**
     * @brief Register a callback to receive hardware commands.
     * @param callback Function invoked with (command, value) pairs.
     *
     * @note The callback is invoked from the serial listening thread.
     *       Ensure thread-safety when accessing shared resources.
     *
     * @code
     * hardwareService->registerCommandCallback([this](HardwareCommand cmd, int val) {
     *     if (cmd == HardwareCommand::PLAY) {
     *         playbackController->play();
     *     }
     * });
     * @endcode
     */
    virtual void registerCommandCallback(HardwareCommandCallback callback) = 0;

    // ========================================================================
    // SENDING (OUTPUT) [HI-02]
    // ========================================================================

    /**
     * @brief Send current song information to the board for LCD display.
     * @param title Song title (truncated if longer than LCD_MAX_CHARS).
     * @param artist Artist name.
     * @param durationFormatted Pre-formatted duration string ("mm:ss").
     * @return true if the data was sent successfully.
     *
     * @note [HI-02] Sends information for the board's 16x2 LCD display.
     */
    virtual bool sendSongInfo(const std::string& title, 
                              const std::string& artist,
                              const std::string& durationFormatted) = 0;

    /**
     * @brief Send the current playback state to the board.
     * @param state Current player state (PLAYING, PAUSED, STOPPED).
     * @param currentTimeFormatted Pre-formatted current time ("mm:ss").
     * @return true if sent successfully.
     */
    virtual bool sendPlaybackState(PlayerState state,
                                   const std::string& currentTimeFormatted) = 0;

    /**
     * @brief Send the current volume level to the board.
     * @param volumePercent Volume level (0–100).
     * @return true if sent successfully.
     */
    virtual bool sendVolumeLevel(int volumePercent) = 0;

    // ========================================================================
    // ERROR HANDLING
    // ========================================================================

    /**
     * @brief Get the last error message.
     * @return A description of the last error, or an empty string if none.
     */
    virtual std::string getLastError() const = 0;
};

} // namespace Core

#endif // I_HARDWARE_SERVICE_H
