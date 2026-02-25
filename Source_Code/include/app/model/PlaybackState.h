#ifndef PLAYBACK_STATE_H
#define PLAYBACK_STATE_H

#include "../../core/Types.h"
#include <string>
#include <mutex>

/**
 * @file PlaybackState.h
 * @brief Encapsulates the complete state of the media player (MVC Model Layer).
 *
 * PlaybackState holds all information needed to render the player UI:
 * - Current player state (playing, paused, stopped)
 * - Currently loaded song and position
 * - Volume and mute state
 * - Repeat and shuffle modes [FR-PB-06]
 *
 * Thread-safety: All methods are thread-safe [NFR-05].
 */

namespace App {

/**
 * @brief Model class representing the current playback state.
 */
class PlaybackState {
public:
    PlaybackState();
    ~PlaybackState() = default;

    /**
     * @brief Copy constructor.
     * Thread-safe copy of the state.
     */
    PlaybackState(const PlaybackState& other);

    /**
     * @brief Assignment operator.
     * Thread-safe assignment of the state.
     */
    PlaybackState& operator=(const PlaybackState& other);

    // ========================================================================
    // STATE GETTERS
    // ========================================================================

    /**
     * @brief Get the current player state.
     * @return The PlayerState enum value.
     */
    Core::PlayerState getState() const;

    /**
     * @brief Get the currently loaded song.
     * @return A copy of the current FileDTO.
     */
    Core::FileDTO getCurrentSong() const;

    /**
     * @brief Get the current playback position.
     * @return Position in seconds.
     */
    int getCurrentPositionSeconds() const;

    /**
     * @brief Get the total duration of the current song.
     * @return Duration in seconds.
     */
    int getDurationSeconds() const;
    
    // Alias for compatibility
    int getTotalDurationSeconds() const { return getDurationSeconds(); }

    /**
     * @brief Get the current volume level.
     * @return Volume as a percentage (0–100).
     */
    int getVolumePercent() const;

    /**
     * @brief Get the current repeat mode.
     * @return The RepeatMode enum value.
     */
    Core::RepeatMode getRepeatMode() const;

    /**
     * @brief Get the current shuffle mode.
     * @return The ShuffleMode enum value.
     */
    Core::ShuffleMode getShuffleMode() const;

    // ========================================================================
    // STATE SETTERS
    // ========================================================================

    /**
     * @brief Set the current player state.
     * @param state The new state (PLAYING, PAUSED, STOPPED).
     */
    void setState(Core::PlayerState state);

    /**
     * @brief Set the currently playing song.
     * @param song The file DTO of the song.
     */
    void setCurrentSong(const Core::FileDTO& song);

    /**
     * @brief Set the current playback position.
     * @param pos Position in seconds.
     */
    void setCurrentPositionSeconds(int pos);

    /**
     * @brief Set the total duration of the current song.
     * @param dur Duration in seconds.
     */
    void setDurationSeconds(int dur);

    // Alias for compatibility
    void setTotalDurationSeconds(int dur) { setDurationSeconds(dur); }

    /**
     * @brief Set the volume level.
     * @param vol Volume percentage (0–100).
     */
    void setVolumePercent(int vol);

    /**
     * @brief Set the repeat mode.
     * @param mode The new repeat mode.
     */
    void setRepeatMode(Core::RepeatMode mode);

    /**
     * @brief Set the shuffle mode.
     * @param mode The new shuffle mode.
     */
    void setShuffleMode(Core::ShuffleMode mode);

    // ========================================================================
    // UTILITY
    // ========================================================================

    /**
     * @brief Check whether the player is currently playing.
     * @return true if the state is PLAYING.
     */
    bool isPlaying() const;

    /**
     * @brief Check whether the player is currently paused.
     * @return true if the state is PAUSED.
     */
    bool isPaused() const;

    /**
     * @brief Check whether the player is fully stopped.
     * @return true if the state is STOPPED.
     */
    bool isStopped() const;

    /**
     * @brief Get a human-readable text representation of the current state.
     * @return A string such as "Playing", "Paused", or "Stopped".
     */
    std::string getStateText() const;

    /**
     * @brief Get a human-readable text representation of the repeat mode.
     * @return "Off", "Repeat One", or "Repeat All".
     */
    std::string getRepeatModeText() const;

    /**
     * @brief Get a human-readable text representation of the shuffle mode.
     * @return "On" or "Off".
     */
    std::string getShuffleModeText() const;

    // ========================================================================
    // FORMATTED GETTERS (View Helpers)
    // ========================================================================

    std::string getCurrentTimeFormatted() const { return currentTimeFormatted_; }
    std::string getTotalTimeFormatted() const { return totalTimeFormatted_; }
    float getProgressPercent() const { return progressPercent_; }
    bool isMuted() const { return isMuted_; }
    bool hasSong() const { return hasSong_; }
    int getCurrentQueueIndex() const { return currentQueueIndex_; }
    int getTotalQueueSize() const { return totalQueueSize_; }

    // ========================================================================
    // EXTENDED SETTERS
    // ========================================================================
    
    void setCurrentTimeFormatted(const std::string& t) { currentTimeFormatted_ = t; }
    void setTotalTimeFormatted(const std::string& t) { totalTimeFormatted_ = t; }
    void setProgressPercent(float p) { progressPercent_ = p; }
    void setMuted(bool m) { isMuted_ = m; }
    void setIsMuted(bool m) { setMuted(m); } // Alias for compatibility
    
    void setHasSong(bool h) { hasSong_ = h; }
    
    void setIsVideo(bool v) { isVideo_ = v; }
    bool isVideo() const { return isVideo_; }

    void setCurrentQueueIndex(int i) { currentQueueIndex_ = i; }
    void setTotalQueueSize(int s) { totalQueueSize_ = s; }

private:
    Core::PlayerState state_;
    Core::FileDTO currentSong_;
    bool hasSong_;
    bool isVideo_;
    int currentPositionSeconds_;
    int totalDurationSeconds_; // Renamed from durationSeconds_ to match .cpp init
    int durationSeconds_;      // Kept for compatibility if used by getters
    std::string currentTimeFormatted_;
    std::string totalTimeFormatted_;
    float progressPercent_;
    int volumePercent_;
    bool isMuted_;
    Core::RepeatMode repeatMode_;
    Core::ShuffleMode shuffleMode_;
    int currentQueueIndex_;
    int totalQueueSize_;
    mutable std::mutex mutex_;
};

} // namespace App

#endif // PLAYBACK_STATE_H
