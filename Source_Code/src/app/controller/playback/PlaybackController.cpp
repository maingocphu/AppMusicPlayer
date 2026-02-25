#include "include/app/controller/playback/PlaybackController.h"
#include "include/utils/Logger.h"
#include "include/utils/StringUtils.h"

namespace App {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

PlaybackController::PlaybackController(
    std::shared_ptr<Core::IMediaPlayerService> mediaEngine,
    std::shared_ptr<HistoryManager> historyManager)
    : mediaEngine_(std::move(mediaEngine))
    , historyManager_(std::move(historyManager))
{
    Logger::getInstance().log(Logger::Level::INFO, "PlaybackController created");
}

PlaybackController::~PlaybackController() {
    shutdown();
    Logger::getInstance().log(Logger::Level::INFO, "PlaybackController destroyed");
}



// ============================================================================
// INITIALIZATION
// ============================================================================

/**
 * @brief Initialize the PlaybackController.
 * 
 * Initializes the underlying media engine and registers callbacks for 
 * state changes, song completion, and position updates.
 * 
 * @return true if initialization was successful.
 */
bool PlaybackController::initialize() {
    if (!mediaEngine_) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "MediaEngine is null in PlaybackController");
        return false;
    }

    // Initialize the media engine (SDL_mixer)
    if (!mediaEngine_->initialize()) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Failed to initialize MediaEngine");
        return false;
    }

    // Register callbacks from the media engine
    mediaEngine_->setStateCallback([this](Core::PlayerState newState) {
        std::lock_guard<std::mutex> lock(mutex_);
        state_.setState(newState);
        notifyStateChanged();
    });

    mediaEngine_->setSongEndedCallback([this]() {
        Logger::getInstance().log(Logger::Level::DEBUG, "Song ended callback");
        if (onSongEnded_) {
            onSongEnded_();
        }
    });

    mediaEngine_->setPositionCallback(
        [this](int current, int total) {
            onPositionUpdate(current, total);
        }, 
        500  // Update every 500ms
    );

    Logger::getInstance().log(Logger::Level::INFO, "PlaybackController initialized");
    return true;
}

void PlaybackController::shutdown() {
    if (mediaEngine_) {
        mediaEngine_->shutdown();
    }
}

// ============================================================================
// PLAYBACK CONTROL [PC-01]
// ============================================================================

// ============================================================================
// PLAYBACK CONTROL [PC-01]
// ============================================================================

/**
 * @brief Play a specific song.
 * 
 * Updates the playback state immediately for UI responsiveness, then attempts
 * to load and play the file via the media engine.
 * 
 * @param song The song to play.
 * @return true if playback started successfully.
 */
bool PlaybackController::playSong(const Core::FileDTO& song) {
    if (!mediaEngine_) {
        return false;
    }

    // [FIX] Update state and notify FIRST for immediate UI feedback
    // This makes the app feel responsive while audio loads in background
    {
        std::lock_guard<std::mutex> lock(mutex_);
        state_.setCurrentSong(song);
        state_.setHasSong(true);
        state_.setTotalDurationSeconds(song.metadata.durationSeconds);
        state_.setTotalTimeFormatted(Utils::formatDuration(song.metadata.durationSeconds));
        state_.setCurrentPositionSeconds(0);
        state_.setCurrentTimeFormatted("00:00");
        state_.setProgressPercent(0.0f);
        state_.setState(Core::PlayerState::PLAYING);  // Set playing state immediately
    }
    
    // Notify UI immediately so it updates NOW
    notifyStateChanged();
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "UI updated, now loading audio: " + song.filePath);

    // Load file (this may block briefly)
    if (!mediaEngine_->load(song.filePath)) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Failed to load: " + song.filePath);
        // Revert state on failure
        {
            std::lock_guard<std::mutex> lock(mutex_);
            state_.setHasSong(false);
            state_.setState(Core::PlayerState::STOPPED);
        }
        notifyStateChanged();
        return false;
    }

    // Start playback
    if (!mediaEngine_->play()) {
        Logger::getInstance().log(Logger::Level::ERROR, "Failed to play");
        {
            std::lock_guard<std::mutex> lock(mutex_);
            state_.setState(Core::PlayerState::STOPPED);
        }
        notifyStateChanged();
        return false;
    }

    Logger::getInstance().log(Logger::Level::INFO, 
        "Playing: " + song.getDisplayName());
    
    return true;
}

void PlaybackController::play() {
    if (mediaEngine_) {
        mediaEngine_->play();
    }
}

void PlaybackController::pause() {
    if (mediaEngine_) {
        mediaEngine_->pause();
    }
}

void PlaybackController::stop() {
    if (mediaEngine_) {
        mediaEngine_->stop();
    }

    std::lock_guard<std::mutex> lock(mutex_);
    state_.setCurrentPositionSeconds(0);
    state_.setCurrentTimeFormatted("00:00");
    state_.setProgressPercent(0.0f);
    notifyStateChanged();
}

void PlaybackController::togglePlayPause() {
    if (mediaEngine_) {
        mediaEngine_->togglePlayPause();
    }
}

// ============================================================================
// SEEK [PC-03]
// ============================================================================

// ============================================================================
// SEEK [PC-03]
// ============================================================================

/**
 * @brief Seek to a specific position in the song.
 * 
 * @param positionSeconds Target position in seconds.
 */
void PlaybackController::seek(int positionSeconds) {
    if (mediaEngine_) {
        mediaEngine_->seek(positionSeconds);
        
        std::lock_guard<std::mutex> lock(mutex_);
        state_.setCurrentPositionSeconds(positionSeconds);
        state_.setCurrentTimeFormatted(Utils::formatDuration(positionSeconds));
        if (state_.getTotalDurationSeconds() > 0) {
            state_.setProgressPercent(static_cast<float>(positionSeconds) / state_.getTotalDurationSeconds());
        }
        notifyStateChanged();
    }
}

void PlaybackController::seekRelative(int deltaSeconds) {
    int newPos = state_.getCurrentPositionSeconds() + deltaSeconds;
    newPos = std::max(0, std::min(newPos, state_.getTotalDurationSeconds()));
    seek(newPos);
}

void PlaybackController::seekPercent(float percent) {
    if (state_.getTotalDurationSeconds() > 0) {
        int position = static_cast<int>(percent * state_.getTotalDurationSeconds());
        seek(position);
    }
}

// ============================================================================
// VOLUME [PC-04]
// ============================================================================

void PlaybackController::setVolume(int percent) {
    if (mediaEngine_) {
        mediaEngine_->setVolume(percent);
        
        std::lock_guard<std::mutex> lock(mutex_);
        state_.setVolumePercent(percent);
        notifyStateChanged();
    }
}

void PlaybackController::volumeUp(int step) {
    if (mediaEngine_) {
        mediaEngine_->volumeUp(step);
        
        std::lock_guard<std::mutex> lock(mutex_);
        state_.setVolumePercent(mediaEngine_->getVolume());
        notifyStateChanged();
    }
}

void PlaybackController::volumeDown(int step) {
    if (mediaEngine_) {
        mediaEngine_->volumeDown(step);
        
        std::lock_guard<std::mutex> lock(mutex_);
        state_.setVolumePercent(mediaEngine_->getVolume());
        notifyStateChanged();
    }
}

void PlaybackController::toggleMute() {
    if (mediaEngine_) {
        mediaEngine_->toggleMute();
        
        std::lock_guard<std::mutex> lock(mutex_);
        state_.setIsMuted(mediaEngine_->isMuted());
        notifyStateChanged();
    }
}

// ============================================================================
// STATE ACCESS
// ============================================================================

PlaybackState PlaybackController::getState() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return state_;
}

Core::FileDTO PlaybackController::getCurrentSong() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return state_.getCurrentSong();
}

bool PlaybackController::isPlaying() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return state_.isPlaying();
}

void PlaybackController::setVideoState(const Core::FileDTO& song, int durationSeconds, bool isPlaying) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    state_.setCurrentSong(song);
    state_.setHasSong(true);
    state_.setIsVideo(true);
    state_.setTotalDurationSeconds(durationSeconds);
    state_.setTotalTimeFormatted(Utils::formatDuration(durationSeconds));
    state_.setCurrentPositionSeconds(0);
    state_.setCurrentTimeFormatted("00:00");
    state_.setProgressPercent(0.0f);
    state_.setState(isPlaying ? Core::PlayerState::PLAYING : Core::PlayerState::STOPPED);
    
    notifyStateChanged();
}

// ============================================================================
// CALLBACKS
// ============================================================================

void PlaybackController::setOnStateChanged(PlaybackStateChangedCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onStateChanged_ = std::move(callback);
}

void PlaybackController::setOnSongEnded(std::function<void()> callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onSongEnded_ = std::move(callback);
}

// ============================================================================
// PRIVATE METHODS
// ============================================================================

void PlaybackController::updateState() {
    if (!mediaEngine_) return;
    
    std::lock_guard<std::mutex> lock(mutex_);
    state_.setState(mediaEngine_->getState());
    state_.setVolumePercent(mediaEngine_->getVolume());
    state_.setIsMuted(mediaEngine_->isMuted());
}

void PlaybackController::notifyStateChanged() {
    if (onStateChanged_) {
        onStateChanged_(state_);
    }
}

void PlaybackController::onPositionUpdate(int current, int total) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    state_.setCurrentPositionSeconds(current);
    state_.setCurrentTimeFormatted(Utils::formatDuration(current));
    
    // Use duration from song metadata if AudioEngine doesn't provide it
    int effectiveDuration = (total > 0) ? total : state_.getTotalDurationSeconds();
    
    if (effectiveDuration > 0) {
        state_.setProgressPercent(static_cast<float>(current) / effectiveDuration);
        // Only update total if AudioEngine provides valid value
        if (total > 0) {
            state_.setTotalDurationSeconds(total);
            state_.setTotalTimeFormatted(Utils::formatDuration(total));
        }
    }
    
    notifyStateChanged();
}

} // namespace App
