#ifndef HARDWARE_CONTROLLER_H
#define HARDWARE_CONTROLLER_H

#include "../../core/Types.h"
#include "../../core/IHardwareService.h"
#include "../../core/IPlaybackController.h"
#include "../../core/IQueueController.h"

#include <memory>
#include <mutex>
#include <functional>

/**
 * @file HardwareController.h
 * @brief Controller for hardware communication with the S32K144 board (MVC Controller Layer).
 *
 * Responsibilities:
 * - [HI-01] Receive commands from the board (buttons, ADC potentiometer)
 * - [HI-02] Send display information to the board's LCD
 * - Map HardwareCommand enums to player actions
 */

namespace App {

/**
 * @brief Callback invoked when a hardware command is received.
 * @param cmd   The command received from hardware.
 * @param value Associated value (e.g., ADC reading for volume).
 */
using HardwareEventCallback = std::function<void(Core::HardwareCommand cmd, int value)>;

/**
 * @brief Controller for hardware I/O operations.
 */
class HardwareController {
public:
    /**
     * @brief Constructor with dependency injection.
     * @param serialManager     UART service for serial communication.
     * @param playbackController Playback controller for executing play commands.
     * @param queueController    Queue controller for next/previous navigation.
     */
    HardwareController(
        std::shared_ptr<Core::IHardwareService> serialManager,
        std::shared_ptr<Core::IPlaybackController> playbackController,
        std::shared_ptr<Core::IQueueController> queueController);
    ~HardwareController();

    // Non-copyable
    HardwareController(const HardwareController&) = delete;
    HardwareController& operator=(const HardwareController&) = delete;

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    /**
     * @brief Initialize and connect to the serial port.
     * @param portPath Path to the serial device (e.g., "/dev/ttyUSB0").
     * @param baudRate Communication speed.
     * @return true if the connection was established successfully.
     */
    bool initialize(const std::string& portPath = "/dev/ttyUSB0", 
                    int baudRate = 115200);

    /**
     * @brief Shut down and disconnect from the serial port.
     */
    void shutdown();

    /**
     * @brief Check whether the serial port is currently connected.
     * @return true if connected.
     */
    bool isConnected() const;

    // ========================================================================
    // COMMAND HANDLING [HI-01]
    // ========================================================================

    /**
     * @brief Start listening for hardware commands on a background thread.
     */
    void startListening();

    /**
     * @brief Stop listening for hardware commands.
     */
    void stopListening();

    // ========================================================================
    // OUTPUT TO HARDWARE [HI-02]
    // ========================================================================

    /**
     * @brief Send the currently playing song's info to the LCD.
     * @param song The current song.
     */
    void updateNowPlaying(const Core::FileDTO& song);

    /**
     * @brief Send the current playback state to the board.
     * @param state               Current player state.
     * @param currentTimeFormatted Formatted current time ("mm:ss").
     */
    void updatePlaybackState(Core::PlayerState state, 
                             const std::string& currentTimeFormatted);

    /**
     * @brief Send the current volume level to the board.
     * @param volumePercent Volume level (0–100).
     */
    void updateVolume(int volumePercent);

    /**
     * @brief Synchronize all current state to the hardware at once.
     */
    void syncAllState();

    // ========================================================================
    // CALLBACKS
    // ========================================================================

    /**
     * @brief Register a callback for hardware events (useful for debug/logging).
     * @param callback Function invoked with (command, value) pairs.
     */
    void setOnHardwareEvent(HardwareEventCallback callback);

    /**
     * @brief Register a callback for the "Previous Song" hardware button.
     * @param callback Function invoked to navigate to the previous song via history.
     */
    void setOnPreviousSong(std::function<void()> callback);

private:
    std::shared_ptr<Core::IHardwareService> serialManager_;
    std::shared_ptr<Core::IPlaybackController> playbackController_;
    std::shared_ptr<Core::IQueueController> queueController_;

    mutable std::mutex mutex_;
    HardwareEventCallback onHardwareEvent_;
    std::function<void()> onPreviousSong_;

    /**
     * @brief Process a received hardware command.
     * @param command The command code.
     * @param value   Associated value (if any).
     */
    void handleCommand(Core::HardwareCommand command, int value);

    /**
     * @brief Map a command to a player action and execute it.
     * @param command The command to execute.
     * @param value   Associated value.
     */
    void executeCommand(Core::HardwareCommand command, int value);
};

} // namespace App

#endif // HARDWARE_CONTROLLER_H
