#ifndef I_MEDIA_PLAYER_SERVICE_H
#define I_MEDIA_PLAYER_SERVICE_H

#include "Types.h"
#include <string>
#include <functional>

/**
 * @file IMediaPlayerService.h
 * @brief Interface for the audio/video playback engine.
 *
 * Defines the contract for media playback operations:
 * - [PC-01] Play/Pause/Stop/Resume/Toggle basic controls
 * - [PC-03] Seek to absolute or relative position
 * - [PC-04] Volume control and mute toggle
 * - [PC-05] State queries and callback notifications
 *
 * Implemented by AudioEngine (SDL2) in service/multimedia.
 * Thread-safety: All methods must be thread-safe [NFR-05].
 */

namespace Core {

// ============================================================================
// CALLBACK TYPE DEFINITIONS
// ============================================================================

/**
 * @brief Callback invoked when the player state changes.
 * @param newState The new playback state.
 */
using PlaybackStateCallback = std::function<void(PlayerState newState)>;

/**
 * @brief Callback invoked when the current song finishes playing.
 */
using SongEndedCallback = std::function<void()>;

/**
 * @brief Callback for periodic playback position updates.
 * @param currentSeconds Current playback position in seconds.
 * @param totalSeconds   Total track duration in seconds.
 */
using PositionUpdateCallback = std::function<void(int currentSeconds, int totalSeconds)>;

// ============================================================================
// INTERFACE
// ============================================================================

/**
 * @brief Abstract interface for media playback services.
 *
 * Follows the Dependency Inversion Principle (SOLID):
 * - PlaybackController depends on this interface
 * - AudioEngine provides the concrete SDL2-based implementation
 */
class IMediaPlayerService {
public:
    virtual ~IMediaPlayerService() = default;

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    /**
     * @brief Initialize the audio subsystem.
     * @return true if initialization succeeded.
     */
    virtual bool initialize() = 0;

    /**
     * @brief Shut down the audio subsystem and release all resources.
     */
    virtual void shutdown() = 0;

    // ========================================================================
    // PLAYBACK CONTROL [PC-01]
    // ========================================================================

    /**
     * @brief Load a media file for playback.
     * @param filePath Absolute path to the media file.
     * @return true if the file was loaded successfully.
     */
    virtual bool load(const std::string& filePath) = 0;

    /**
     * @brief Start playback of the loaded media.
     * @return true if playback started successfully.
     */
    virtual bool play() = 0;

    /**
     * @brief Pause the current playback.
     */
    virtual void pause() = 0;

    /**
     * @brief Resume playback from the paused position.
     */
    virtual void resume() = 0;

    /**
     * @brief Stop playback completely and reset position.
     */
    virtual void stop() = 0;

    /**
     * @brief Toggle between play and pause states.
     */
    virtual void togglePlayPause() = 0;

    // ========================================================================
    // SEEK [PC-03]
    // ========================================================================

    /**
     * @brief Seek to an absolute position in the current track.
     * @param positionSeconds Target position in seconds.
     * @return true if the seek operation succeeded.
     */
    virtual bool seek(int positionSeconds) = 0;

    /**
     * @brief Seek relative to the current position.
     * @param deltaSeconds Number of seconds to seek (positive: forward, negative: backward).
     * @return true if the seek operation succeeded.
     */
    virtual bool seekRelative(int deltaSeconds) = 0;

    // ========================================================================
    // VOLUME CONTROL [PC-04]
    // ========================================================================

    /**
     * @brief Set the volume level.
     * @param volumePercent Volume level (0–100).
     */
    virtual void setVolume(int volumePercent) = 0;

    /**
     * @brief Get the current volume level.
     * @return Volume level (0–100).
     */
    virtual int getVolume() const = 0;

    /**
     * @brief Increase the volume by a step.
     * @param step Volume increment (default: 5).
     */
    virtual void volumeUp(int step = 5) = 0;

    /**
     * @brief Decrease the volume by a step.
     * @param step Volume decrement (default: 5).
     */
    virtual void volumeDown(int step = 5) = 0;

    /**
     * @brief Toggle the mute state.
     */
    virtual void toggleMute() = 0;

    /**
     * @brief Check whether the player is currently muted.
     * @return true if muted.
     */
    virtual bool isMuted() const = 0;

    // ========================================================================
    // STATE & INFO
    // ========================================================================

    /**
     * @brief Get the current playback state.
     * @return The current PlayerState enum value.
     */
    virtual PlayerState getState() const = 0;

    /**
     * @brief Get the current playback position.
     * @return Current position in seconds.
     */
    virtual int getCurrentPosition() const = 0;

    /**
     * @brief Get the total duration of the loaded track.
     * @return Duration in seconds, or 0 if no track is loaded.
     */
    virtual int getDuration() const = 0;

    /**
     * @brief Check whether a media file is currently loaded.
     * @return true if a file is loaded and ready for playback.
     */
    virtual bool isLoaded() const = 0;

    // ========================================================================
    // CALLBACKS
    // ========================================================================

    /**
     * @brief Register a callback for playback state changes.
     * @param callback Function invoked whenever the state changes.
     */
    virtual void setStateCallback(PlaybackStateCallback callback) = 0;

    /**
     * @brief Register a callback for the song-ended event.
     * @param callback Function invoked when the current track finishes.
     */
    virtual void setSongEndedCallback(SongEndedCallback callback) = 0;

    /**
     * @brief Register a callback for periodic position updates.
     * @param callback   Function invoked with (current, total) position data.
     * @param intervalMs Update interval in milliseconds (default: 1000).
     */
    virtual void setPositionCallback(PositionUpdateCallback callback, 
                                     int intervalMs = 1000) = 0;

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

#endif // I_MEDIA_PLAYER_SERVICE_H
