#ifndef AUDIO_ENGINE_H
#define AUDIO_ENGINE_H

#include "../../core/Types.h"
#include "../../core/IMediaPlayerService.h"
#include <string>
#include <mutex>
#include <atomic>
#include <thread>
#include <functional>

/**
 * @file AudioEngine.h
 * @brief IMediaPlayerService implementation using SDL2/SDL_mixer.
 *
 * Responsibilities:
 * - [PC-01] Play/Pause/Stop — basic playback control
 * - [PC-03] Seek to any position
 * - [PC-04] Volume control and mute toggle
 * - [PC-05] Runs on a dedicated audio thread
 *
 * Thread-safety: All methods are thread-safe [NFR-05].
 *
 * @note Requires linking with SDL2 and SDL_mixer (-lSDL2 -lSDL2_mixer).
 */

namespace Service {

/**
 * @brief Concrete IMediaPlayerService implementation using SDL2.
 */
class AudioEngine : public Core::IMediaPlayerService {
public:
    AudioEngine();
    ~AudioEngine() override;

    // Non-copyable, non-movable
    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    /**
     * @brief Initialize the SDL2 audio subsystem.
     * @return true if initialization succeeded.
     */
    bool initialize() override;

    /**
     * @brief Release all SDL2 resources.
     */
    void shutdown() override;

    // ========================================================================
    // PLAYBACK CONTROL [PC-01]
    // ========================================================================

    bool load(const std::string& filePath) override;
    bool play() override;
    void pause() override;
    void resume() override;
    void stop() override;
    void togglePlayPause() override;

    // ========================================================================
    // SEEK [PC-03]
    // ========================================================================

    bool seek(int positionSeconds) override;
    bool seekRelative(int deltaSeconds) override;

    // ========================================================================
    // VOLUME [PC-04]
    // ========================================================================

    void setVolume(int volumePercent) override;
    int getVolume() const override;
    void volumeUp(int step = 5) override;
    void volumeDown(int step = 5) override;
    void toggleMute() override;
    bool isMuted() const override;

    // ========================================================================
    // STATE & INFO
    // ========================================================================

    Core::PlayerState getState() const override;
    int getCurrentPosition() const override;
    int getDuration() const override;
    bool isLoaded() const override;

    // ========================================================================
    // CALLBACKS
    // ========================================================================

    void setStateCallback(Core::PlaybackStateCallback callback) override;
    void setSongEndedCallback(Core::SongEndedCallback callback) override;
    void setPositionCallback(Core::PositionUpdateCallback callback, 
                             int intervalMs = 1000) override;

    // ========================================================================
    // ERROR HANDLING
    // ========================================================================

    std::string getLastError() const override;

    /**
     * @brief Invoked by the static SDL callback when music finishes.
     */
    void onMusicFinished();

private:
    // ========================================================================
    // MEMBER VARIABLES
    // ========================================================================

    void* music_;                    ///< Mix_Music* handle (void* avoids SDL header include).

    // Thread-safe state
    mutable std::mutex mutex_;       ///< Mutex protecting shared state.
    std::atomic<Core::PlayerState> state_;  ///< Current player state.
    std::atomic<bool> initialized_;  ///< Whether SDL has been initialized.
    std::atomic<bool> loaded_;       ///< Whether a file is currently loaded.

    // Audio properties
    std::string currentFilePath_;    ///< Path to the currently loaded file.
    std::atomic<int> volume_;        ///< Current volume (0–100).
    std::atomic<int> savedVolume_;   ///< Volume before mute.
    std::atomic<bool> muted_;        ///< Mute state.
    std::atomic<int> duration_;      ///< File duration in seconds.

    // Position tracking thread
    std::thread positionThread_;     ///< Thread for position updates.
    std::atomic<bool> stopPositionThread_; ///< Flag to stop the position thread.

    // Callbacks
    Core::PlaybackStateCallback stateCallback_;
    Core::SongEndedCallback songEndedCallback_;
    Core::PositionUpdateCallback positionCallback_;
    int positionCallbackIntervalMs_;

    // Error handling
    std::string lastError_;

    // Time tracking (fix for Seek/Position accuracy)
    std::atomic<uint32_t> startTimestamp_{0};    ///< SDL_GetTicks() at play/resume.
    std::atomic<uint32_t> accumulatedTimeMs_{0}; ///< Time played before the current session.

    // Race-condition fix (stop during start)
    std::atomic<bool> suppressFinishCallback_{false}; ///< Prevent callback on manual stop.

    // ========================================================================
    // PRIVATE METHODS
    // ========================================================================

    /**
     * @brief Convert volume from 0–100 to the SDL scale (0–128).
     */
    int volumeToSDL(int volumePercent) const;

    /**
     * @brief Thread function for periodic position updates.
     */
    void positionUpdateLoop();

    /**
     * @brief Notify subscribers of a state change via the callback.
     */
    void notifyStateChanged(Core::PlayerState newState);

    /**
     * @brief Set the last error message and log it.
     */
    void setError(const std::string& error);
};

} // namespace Service

#endif // AUDIO_ENGINE_H
