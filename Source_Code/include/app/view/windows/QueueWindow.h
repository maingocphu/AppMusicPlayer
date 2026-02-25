#ifndef QUEUE_WINDOW_H
#define QUEUE_WINDOW_H

#include "../../../core/Types.h"
#include "../../controller/AppCentralController.h"

#include <atomic>
#include <memory>
#include <vector>
#include <functional>

/**
 * @file QueueWindow.h
 * @brief Window for the playback queue — right sidebar (MVC View Layer).
 *
 * Responsibilities:
 * - [QM-01] Display songs in the queue
 * - [QM-02] Add/Remove songs, clear queue
 * - [QM-03] Shuffle/Repeat toggles
 * - Highlight the currently playing song
 * - Click to jump to a song
 */

namespace App {

/**
 * @brief Queue window widget.
 */
class QueueWindow {
public:
    /**
     * @brief Constructor.
     * @param controller The central application controller.
     */
    explicit QueueWindow(std::shared_ptr<AppCentralController> controller);
    ~QueueWindow();

    // Non-copyable
    QueueWindow(const QueueWindow&) = delete;
    QueueWindow& operator=(const QueueWindow&) = delete;

    // ========================================================================
    // RENDERING
    // ========================================================================

    /**
     * @brief Render the panel (called every frame).
     */
    void render();

    /**
     * @brief Render content only (for embedding in a tab).
     */
    void renderContent();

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

    // ========================================================================
    // STATE
    // ========================================================================

    /**
     * @brief Refresh the queue from the controller.
     */
    void refresh();

private:
    std::shared_ptr<AppCentralController> controller_;

    // Display state
    std::vector<Core::FileDTO> queueSongs_;  ///< Songs in the queue.
    int currentPlayingIndex_ = -1;           ///< Index of the currently playing song.

    // Panel dimensions
    float width_ = 250.0f;
    float height_ = 400.0f;
    float posX_ = 0.0f;
    float posY_ = 0.0f;

    // Drag-and-drop state for reordering [UC 3.4]
    int dragSourceIndex_ = -1;      ///< Index of the song being dragged.
    bool isDragging_ = false;       ///< Whether a drag operation is in progress.
    int dropTargetIndex_ = -1;      ///< Index where the song will be dropped.

    // ========================================================================
    // PRIVATE METHODS
    // ========================================================================

    /**
     * @brief Render the header (title + clear button).
     */
    void renderHeader();

    /**
     * @brief Render the list of songs in the queue.
     */
    void renderQueueList();

    /**
     * @brief Render controls (Shuffle/Repeat).
     */
    void renderControls();

    std::atomic<bool> isDirty_{true};

    /**
     * @brief Update state from the controller.
     */
    void updateState();
};

} // namespace App

#endif // QUEUE_WINDOW_H
