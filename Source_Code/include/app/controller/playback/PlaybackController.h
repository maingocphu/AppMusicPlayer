#ifndef PLAYBACK_CONTROLLER_H
#define PLAYBACK_CONTROLLER_H

#include "../../../core/Types.h"
#include "../../../core/IMediaPlayerService.h"
#include "../../../core/IPlaybackController.h"
#include "../../model/PlaybackState.h"
#include "HistoryManager.h"
#include <memory>
#include <mutex>
#include <functional>

/**
 * @file PlaybackController.h
 * @brief Controller for media playback (MVC Controller Layer).
 *
 * Acts as the intermediary between the View and AudioEngine:
 * - [PC-01] Play/Pause/Stop/Toggle
 * - [PC-03] Seek (absolute, relative, percentage)
 * - [PC-04] Volume control and mute toggle
 * - Updates PlaybackState model for the View
 *
 * Thread-safety: All methods are thread-safe [NFR-05].
 */

namespace App {

/**
 * @brief Callback invoked when the PlaybackState changes.
 * @param state Const reference to the updated state.
 */
using PlaybackStateChangedCallback = std::function<void(const PlaybackState&)>;

/**
 * @brief Controller for playback operations.
 */
class PlaybackController : public Core::IPlaybackController {
public:
    /**
     * @brief Constructor with dependency injection.
     * @param mediaEngine    Audio playback service interface.
     * @param historyManager Playback history manager.
     */
    PlaybackController(
        std::shared_ptr<Core::IMediaPlayerService> mediaEngine,
        std::shared_ptr<HistoryManager> historyManager);
    ~PlaybackController() override;

    // Non-copyable
    PlaybackController(const PlaybackController&) = delete;
    PlaybackController& operator=(const PlaybackController&) = delete;

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    /**
     * @brief Initialize the controller and the underlying media engine.
     * @return true if initialization succeeded.
     */
    bool initialize();

    /**
     * @brief Shut down and release all resources.
     */
    void shutdown();

    // ========================================================================
    // PLAYBACK CONTROL [PC-01]
    // ========================================================================

    /**
     * @brief Load and play a song.
     * @param song The song to play.
     * @return true if the file was loaded successfully.
     */
    bool playSong(const Core::FileDTO& song) override;

    /**
     * @brief Start playback (if a song is loaded).
     */
    void play() override;

    /**
     * @brief Pause the current playback.
     */
    void pause() override;

    /**
     * @brief Stop playback completely and reset position.
     */
    void stop() override;

    /**
     * @brief Toggle between play and pause states.
     */
    void togglePlayPause();

    // ========================================================================
    // SEEK [PC-03]
    // ========================================================================

    /**
     * @brief Seek to an absolute position.
     * @param positionSeconds Target position in seconds.
     */
    void seek(int positionSeconds);

    /**
     * @brief Seek relative to the current position.
     * @param deltaSeconds Offset in seconds (positive: forward, negative: backward).
     */
    void seekRelative(int deltaSeconds) override;

    /**
     * @brief Seek to a percentage of the total duration.
     * @param percent Target position as a fraction (0.0 – 1.0).
     */
    void seekPercent(float percent);

    // ========================================================================
    // VOLUME [PC-04]
    // ========================================================================

    /**
     * @brief Set the volume level.
     * @param percent Volume level (0–100).
     */
    void setVolume(int percent) override;

    /**
     * @brief Increase the volume by a step.
     * @param step Volume increment (default: 5).
     */
    void volumeUp(int step = 5) override;

    /**
     * @brief Decrease the volume by a step.
     * @param step Volume decrement (default: 5).
     */
    void volumeDown(int step = 5) override;

    /**
     * @brief Toggle the mute state.
     */
    void toggleMute() override;

    // ========================================================================
    // STATE ACCESS
    // ========================================================================

    /**
     * @brief Get the current playback state.
     * @return A copy of the PlaybackState model.
     */
    PlaybackState getState() const override;

    /**
     * @brief Get the currently playing song.
     * @return The current FileDTO.
     */
    Core::FileDTO getCurrentSong() const;

    /**
     * @brief Check whether a song is currently playing.
     * @return true if the state is PLAYING.
     */
    bool isPlaying() const;

    /**
     * @brief Set the state for video playback (called by VideoRenderController).
     * @param song            The video being played.
     * @param durationSeconds Total duration of the video.
     * @param isPlaying       Whether the video is currently playing.
     */
    void setVideoState(const Core::FileDTO& song, int durationSeconds, bool isPlaying);

    // ========================================================================
    // CALLBACKS
    // ========================================================================

    /**
     * @brief Register a callback for playback state changes.
     * @param callback Function invoked when the state changes.
     */
    void setOnStateChanged(PlaybackStateChangedCallback callback);

    /**
     * @brief Register a callback for the song-ended event.
     * @param callback Function invoked when the current song finishes.
     */
    void setOnSongEnded(std::function<void()> callback);

private:
    std::shared_ptr<Core::IMediaPlayerService> mediaEngine_;
    std::shared_ptr<HistoryManager> historyManager_;
    PlaybackState state_;
    mutable std::mutex mutex_;
    
    PlaybackStateChangedCallback onStateChanged_;
    std::function<void()> onSongEnded_;

    /**
     * @brief Synchronize the internal state with the media engine.
     */
    void updateState();

    /**
     * @brief Notify subscribers that the state has changed.
     */
    void notifyStateChanged();

    /**
     * @brief Callback from the media engine on position updates.
     * @param current Current position in seconds.
     * @param total   Total duration in seconds.
     */
    void onPositionUpdate(int current, int total);
};

} // namespace App

#endif // PLAYBACK_CONTROLLER_H
