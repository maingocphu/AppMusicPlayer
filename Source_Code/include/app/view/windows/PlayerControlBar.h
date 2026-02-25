#ifndef PLAYER_CONTROL_BAR_H
#define PLAYER_CONTROL_BAR_H

#include "../../../core/Types.h"
#include "../../model/PlaybackState.h"
#include "../../controller/AppCentralController.h"

#include <memory>
#include <string>

/**
 * @file PlayerControlBar.h
 * @brief Playback control bar (MVC View Layer).
 *
 * Responsibilities:
 * - [PC-01] Play/Pause/Stop/Next/Previous buttons
 * - [PC-03] Seek bar
 * - [PC-04] Volume slider + Mute button
 * - [QM-03] Shuffle and Repeat toggles
 */

namespace App {

/**
 * @brief The player control bar widget.
 */
class PlayerControlBar {
public:
    /**
     * @brief Constructor.
     * @param controller The central application controller.
     */
    explicit PlayerControlBar(std::shared_ptr<AppCentralController> controller);
    ~PlayerControlBar();

    // Non-copyable
    PlayerControlBar(const PlayerControlBar&) = delete;
    PlayerControlBar& operator=(const PlayerControlBar&) = delete;

    // ========================================================================
    // RENDERING
    // ========================================================================

    /**
     * @brief Render the full-size panel (called every frame).
     */
    void render();

    /**
     * @brief Render in compact mode (for the bottom bar layout).
     */
    void renderCompact();

    /**
     * @brief Set the panel dimensions.
     * @param width Width in pixels.
     * @param height Height in pixels.
     */
    void setSize(float width, float height);

    /**
     * @brief Set the panel position.
     * @param x X coordinate.
     * @param y Y coordinate.
     */
    void setPosition(float x, float y);

    // Helper methods for the layout
    void renderShuffleButton();
    void renderPreviousButton();
    void renderPlayPauseButton();
    void renderNextButton();
    void renderRepeatButton();

private:
    std::shared_ptr<AppCentralController> controller_;

    // Panel dimensions
    float width_ = 800.0f;
    float height_ = 100.0f;
    float posX_ = 0.0f;
    float posY_ = 0.0f;

    // Cached state
    PlaybackState cachedState_;

    // ========================================================================
    // PRIVATE METHODS
    // ========================================================================

    /**
     * @brief Render the "Now Playing" info (title, artist).
     */
    void renderNowPlaying();

    /**
     * @brief Render playback buttons (Prev, Play/Pause, Next).
     */
    void renderPlaybackButtons();

    /**
     * @brief Render the seek bar.
     */
    void renderSeekBar();

    /**
     * @brief Render the volume control.
     */
    void renderVolumeControl();

    /**
     * @brief Render Shuffle/Repeat toggles.
     */
    void renderModeToggles();

    /**
     * @brief Update the cached state from the controller.
     */
    void updateState();
};

} // namespace App

#endif // PLAYER_CONTROL_BAR_H
