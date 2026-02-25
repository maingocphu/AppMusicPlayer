#ifndef I_PLAYBACK_CONTROLLER_H
#define I_PLAYBACK_CONTROLLER_H

#include "Types.h"
#include "../app/model/PlaybackState.h"

/**
 * @file IPlaybackController.h
 * @brief Interface for PlaybackController to support testing and mocking.
 *
 * Defines the methods required to control playback.
 * Used by HardwareController to reduce coupling and enable unit testing.
 */

namespace Core {

/**
 * @brief Interface for playback control operations.
 */
class IPlaybackController {
public:
    virtual ~IPlaybackController() = default;

    // Playback control
    /**
     * @brief Start playback.
     */
    virtual void play() = 0;

    /**
     * @brief Pause playback.
     */
    virtual void pause() = 0;

    /**
     * @brief Stop playback.
     */
    virtual void stop() = 0;

    /**
     * @brief Play a specific song.
     * @param song The song to play.
     * @return true if successful.
     */
    virtual bool playSong(const FileDTO& song) = 0;

    // Seek
    /**
     * @brief Seek relative to the current position.
     * @param deltaSeconds Seconds to calculate new position.
     */
    virtual void seekRelative(int deltaSeconds) = 0;

    // Volume
    /**
     * @brief Set volume level.
     * @param percent Volume (0-100).
     */
    virtual void setVolume(int percent) = 0;

    /**
     * @brief Increase volume.
     * @param step Amount to increase.
     */
    virtual void volumeUp(int step = 5) = 0;

    /**
     * @brief Decrease volume.
     * @param step Amount to decrease.
     */
    virtual void volumeDown(int step = 5) = 0;

    /**
     * @brief Toggle mute state.
     */
    virtual void toggleMute() = 0;

    // State
    /**
     * @brief Get the current playback state.
     * @return Current PlaybackState object.
     */
    virtual App::PlaybackState getState() const = 0;
};

} // namespace Core

#endif // I_PLAYBACK_CONTROLLER_H
