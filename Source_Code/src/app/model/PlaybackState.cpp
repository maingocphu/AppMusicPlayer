#include "app/model/PlaybackState.h"

namespace App {

// ============================================================================
// CONSTRUCTOR
// ============================================================================

/**
 * @brief Construct a new Playback State object.
 * 
 * Initializes all state variables to their default values (STOPPED, empty song, etc.).
 */
PlaybackState::PlaybackState()
    : state_(Core::PlayerState::STOPPED)
    , hasSong_(false)
    , isVideo_(false)
    , currentPositionSeconds_(0)
    , totalDurationSeconds_(0)
    , currentTimeFormatted_("00:00")
    , totalTimeFormatted_("00:00")
    , progressPercent_(0.0f)
    , volumePercent_(50)
    , isMuted_(false)
    , repeatMode_(Core::RepeatMode::OFF)
    , shuffleMode_(Core::ShuffleMode::OFF)
    , currentQueueIndex_(-1)
    , totalQueueSize_(0)
{
}

/**
 * @brief Thread-safe copy constructor.
 */
PlaybackState::PlaybackState(const PlaybackState& other) {
    if (this != &other) {
        std::lock_guard<std::mutex> lock(other.mutex_);
        state_ = other.state_;
        currentSong_ = other.currentSong_;
        hasSong_ = other.hasSong_;
        isVideo_ = other.isVideo_;
        currentPositionSeconds_ = other.currentPositionSeconds_;
        totalDurationSeconds_ = other.totalDurationSeconds_;
        durationSeconds_ = other.durationSeconds_;
        currentTimeFormatted_ = other.currentTimeFormatted_;
        totalTimeFormatted_ = other.totalTimeFormatted_;
        progressPercent_ = other.progressPercent_;
        volumePercent_ = other.volumePercent_;
        isMuted_ = other.isMuted_;
        repeatMode_ = other.repeatMode_;
        shuffleMode_ = other.shuffleMode_;
        currentQueueIndex_ = other.currentQueueIndex_;
        totalQueueSize_ = other.totalQueueSize_;
    }
}

/**
 * @brief Thread-safe assignment operator.
 */
PlaybackState& PlaybackState::operator=(const PlaybackState& other) {
    if (this != &other) {
        // Lock both mutexes to ensure consistency (order by address to avoid deadlock)
        std::unique_lock<std::mutex> lock1(mutex_, std::defer_lock);
        std::unique_lock<std::mutex> lock2(other.mutex_, std::defer_lock);
        std::lock(lock1, lock2);

        state_ = other.state_;
        currentSong_ = other.currentSong_;
        hasSong_ = other.hasSong_;
        isVideo_ = other.isVideo_;
        currentPositionSeconds_ = other.currentPositionSeconds_;
        totalDurationSeconds_ = other.totalDurationSeconds_;
        durationSeconds_ = other.durationSeconds_;
        currentTimeFormatted_ = other.currentTimeFormatted_;
        totalTimeFormatted_ = other.totalTimeFormatted_;
        progressPercent_ = other.progressPercent_;
        volumePercent_ = other.volumePercent_;
        isMuted_ = other.isMuted_;
        repeatMode_ = other.repeatMode_;
        shuffleMode_ = other.shuffleMode_;
        currentQueueIndex_ = other.currentQueueIndex_;
        totalQueueSize_ = other.totalQueueSize_;
    }
    return *this;
}

// ============================================================================
// STATE GETTERS
// ============================================================================

Core::PlayerState PlaybackState::getState() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return state_;
}

Core::FileDTO PlaybackState::getCurrentSong() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return currentSong_;
}

int PlaybackState::getCurrentPositionSeconds() const {
    return currentPositionSeconds_; // Atomic read usually safe, but mutex for consistency
}

int PlaybackState::getDurationSeconds() const {
    return totalDurationSeconds_;
}

int PlaybackState::getVolumePercent() const {
    return volumePercent_;
}

Core::RepeatMode PlaybackState::getRepeatMode() const {
    return repeatMode_;
}

Core::ShuffleMode PlaybackState::getShuffleMode() const {
    return shuffleMode_;
}

// ============================================================================
// STATE SETTERS
// ============================================================================

void PlaybackState::setState(Core::PlayerState state) {
    std::lock_guard<std::mutex> lock(mutex_);
    state_ = state;
}

void PlaybackState::setCurrentSong(const Core::FileDTO& song) {
    std::lock_guard<std::mutex> lock(mutex_);
    currentSong_ = song;
    hasSong_ = (song.id >= 0);
}

void PlaybackState::setCurrentPositionSeconds(int pos) {
    currentPositionSeconds_ = pos;
}

void PlaybackState::setDurationSeconds(int dur) {
    totalDurationSeconds_ = dur;
    durationSeconds_ = dur; // Sync compatibility member
}

void PlaybackState::setVolumePercent(int vol) {
    volumePercent_ = vol;
}

void PlaybackState::setRepeatMode(Core::RepeatMode mode) {
    repeatMode_ = mode;
}

void PlaybackState::setShuffleMode(Core::ShuffleMode mode) {
    shuffleMode_ = mode;
}

// ============================================================================
// UTILITY METHODS
// ============================================================================

/**
 * @brief Check if player is playing.
 * @return true if PLAYING.
 */
bool PlaybackState::isPlaying() const {
    return state_ == Core::PlayerState::PLAYING;
}

/**
 * @brief Check if player is paused.
 * @return true if PAUSED.
 */
bool PlaybackState::isPaused() const {
    return state_ == Core::PlayerState::PAUSED;
}

/**
 * @brief Check if player is stopped.
 * @return true if STOPPED.
 */
bool PlaybackState::isStopped() const {
    return state_ == Core::PlayerState::STOPPED;
}

/**
 * @brief Get human-readable state text.
 * @return State string.
 */
std::string PlaybackState::getStateText() const {
    switch (state_) {
        case Core::PlayerState::PLAYING: return "Playing";
        case Core::PlayerState::PAUSED:  return "Paused";
        case Core::PlayerState::STOPPED: return "Stopped";
        default: return "Unknown";
    }
}

/**
 * @brief Get human-readable repeat mode text.
 * @return Repeat mode string.
 */
std::string PlaybackState::getRepeatModeText() const {
    switch (repeatMode_) {
        case Core::RepeatMode::OFF:        return "Off";
        case Core::RepeatMode::REPEAT_ONE: return "Repeat One";
        case Core::RepeatMode::REPEAT_ALL: return "Repeat All";
        default: return "Unknown";
    }
}

/**
 * @brief Get human-readable shuffle mode text.
 * @return Shuffle mode string.
 */
std::string PlaybackState::getShuffleModeText() const {
    return shuffleMode_ == Core::ShuffleMode::ON ? "On" : "Off";
}

} // namespace App
