#include "include/app/controller/HardwareController.h"
#include "include/core/Constants.h"
#include "include/utils/Logger.h"
#include "include/utils/StringUtils.h"

namespace App {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

HardwareController::HardwareController(
    std::shared_ptr<Core::IHardwareService> serialManager,
    std::shared_ptr<Core::IPlaybackController> playbackController,
    std::shared_ptr<Core::IQueueController> queueController)
    : serialManager_(std::move(serialManager))
    , playbackController_(std::move(playbackController))
    , queueController_(std::move(queueController))
{
    Logger::getInstance().log(Logger::Level::INFO, "HardwareController created");
}

HardwareController::~HardwareController() {
    shutdown();
    Logger::getInstance().log(Logger::Level::INFO, "HardwareController destroyed");
}

// ============================================================================
// INITIALIZATION
// ============================================================================

/**
 * @brief Initialize the hardware controller.
 * 
 * Connects to the serial port and registers callbacks for incoming commands.
 * 
 * @param portPath Path to the serial port (e.g., "/dev/ttyUSB0").
 * @param baudRate Baud rate for serial communication.
 * @return true if initialized and connected successfully.
 */
bool HardwareController::initialize(const std::string& portPath, int baudRate) {
    if (!serialManager_) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "UARTSerialManager is null");
        return false;
    }

    // Connect to the serial port
    if (!serialManager_->connect(portPath, baudRate)) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Failed to connect to serial port: " + portPath);
        return false;
    }

    // Register callback to receive commands from hardware
    serialManager_->registerCommandCallback(
        [this](Core::HardwareCommand cmd, int value) {
            handleCommand(cmd, value);
        }
    );

    Logger::getInstance().log(Logger::Level::INFO, 
        "HardwareController initialized on " + portPath);

    return true;
}

void HardwareController::shutdown() {
    if (serialManager_) {
        serialManager_->stopListening();
        serialManager_->disconnect();
    }
}

bool HardwareController::isConnected() const {
    if (serialManager_) {
        return serialManager_->isConnected();
    }
    return false;
}

// ============================================================================
// COMMAND HANDLING [HI-01]
// ============================================================================

void HardwareController::startListening() {
    if (serialManager_) {
        serialManager_->startListening();
        Logger::getInstance().log(Logger::Level::INFO, 
            "Started listening for hardware commands");
    }
}

void HardwareController::stopListening() {
    if (serialManager_) {
        serialManager_->stopListening();
        Logger::getInstance().log(Logger::Level::INFO, 
            "Stopped listening for hardware commands");
    }
}

// ============================================================================
// OUTPUT TO HARDWARE [HI-02]
// ============================================================================

/**
 * @brief Send "Now Playing" information to the hardware display.
 * @param song The currently playing song.
 */
void HardwareController::updateNowPlaying(const Core::FileDTO& song) {
    if (!serialManager_ || !serialManager_->isConnected()) {
        return;
    }

    std::string title = song.getDisplayName();
    std::string artist = song.metadata.artist;
    std::string duration = Utils::formatDuration(song.metadata.durationSeconds);

    serialManager_->sendSongInfo(title, artist, duration);

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Sent now playing to hardware: " + title);
}

/**
 * @brief Send playback state and time to hardware.
 * @param state Current playback state (PLAYING, PAUSED, etc.).
 * @param currentTimeFormatted Current playback time (MM:SS).
 */
void HardwareController::updatePlaybackState(Core::PlayerState state,
                                              const std::string& currentTimeFormatted) {
    if (!serialManager_ || !serialManager_->isConnected()) {
        return;
    }

    serialManager_->sendPlaybackState(state, currentTimeFormatted);
}

void HardwareController::updateVolume(int volumePercent) {
    if (!serialManager_ || !serialManager_->isConnected()) {
        return;
    }

    serialManager_->sendVolumeLevel(volumePercent);
}

void HardwareController::syncAllState() {
    if (!playbackController_) {
        return;
    }

    auto state = playbackController_->getState();

    // Send current song information
    if (state.hasSong()) {
        updateNowPlaying(state.getCurrentSong());
    }

    // Send current playback state
    updatePlaybackState(state.getState(), state.getCurrentTimeFormatted());

    // Send current volume level
    updateVolume(state.getVolumePercent());

    Logger::getInstance().log(Logger::Level::DEBUG, "Synced all state to hardware");
}

// ============================================================================
// CALLBACKS
// ============================================================================

void HardwareController::setOnHardwareEvent(HardwareEventCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onHardwareEvent_ = std::move(callback);
}

void HardwareController::setOnPreviousSong(std::function<void()> callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onPreviousSong_ = std::move(callback);
}

// ============================================================================
// PRIVATE METHODS
// ============================================================================

void HardwareController::handleCommand(Core::HardwareCommand command, int value) {
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Hardware command received: " + std::to_string(static_cast<int>(command)) +
        ", value: " + std::to_string(value));

    // Invoke debug callback if registered
    if (onHardwareEvent_) {
        onHardwareEvent_(command, value);
    }

    // Execute the command
    executeCommand(command, value);
}

void HardwareController::executeCommand(Core::HardwareCommand command, int value) {
    if (!playbackController_ || !queueController_) {
        return;
    }

    switch (command) {
        case Core::HardwareCommand::PLAY:
            playbackController_->play();
            break;

        case Core::HardwareCommand::PAUSE:
            playbackController_->pause();
            break;

        case Core::HardwareCommand::STOP:
            playbackController_->stop();
            break;

        case Core::HardwareCommand::NEXT: {
            Core::FileDTO nextSong = queueController_->next();
            if (nextSong.id >= 0) {
                playbackController_->playSong(nextSong);
            }
            break;
        }

        case Core::HardwareCommand::PREVIOUS: {
            // Use callback if available (to leverage history like the app UI)
            if (onPreviousSong_) {
                onPreviousSong_();
            } else {
                // Fallback: use queueController directly
                Core::FileDTO prevSong = queueController_->previous();
                if (prevSong.id >= 0) {
                    playbackController_->playSong(prevSong);
                }
            }
            break;
        }

        case Core::HardwareCommand::VOLUME_UP:
            if (value > 0) {
                // ADC value — set volume directly
                playbackController_->setVolume(value);
            } else {
                // Button press — increment by step
                playbackController_->volumeUp(Config::VOLUME_STEP);
            }
            break;

        case Core::HardwareCommand::VOLUME_DOWN:
            playbackController_->volumeDown(Config::VOLUME_STEP);
            break;

        case Core::HardwareCommand::MUTE:
            playbackController_->toggleMute();
            break;

        case Core::HardwareCommand::SEEK_FWD:
            playbackController_->seekRelative(10); // +10s
            break;

        case Core::HardwareCommand::SEEK_BWD:
            playbackController_->seekRelative(-10); // -10s
            break;

        case Core::HardwareCommand::PLAY_PAUSE: {
            auto state = playbackController_->getState();
            if (state.getState() == Core::PlayerState::PLAYING) {
                playbackController_->pause();
            } else {
                playbackController_->play();
            }
            break;
        }

        case Core::HardwareCommand::NONE:
        default:
            // Ignore
            break;
    }

    // Sync updated state back to hardware
    syncAllState();
}

} // namespace App
