#ifndef VIDEO_PANEL_H
#define VIDEO_PANEL_H

#include <imgui.h>
#include <string>
#include <memory>
#include <functional>
#include <GL/gl.h>
#include "app/controller/VideoRenderController.h"
#include "include/core/IVideoRenderService.h"

/**
 * @file VideoPanel.h
 * @brief Panel for video playback display (MVC View Layer).
 *
 * Renders the decoded video frames via OpenGL and provides
 * a back button to return to the library view.
 */

namespace App {

/**
 * @brief Callback for the back button.
 */
using BackCallback = std::function<void()>;

/**
 * @brief Video Panel for displaying video playback
 */
class VideoPanel {
public:
    VideoPanel();
    ~VideoPanel();

    /**
     * @brief Inject the video render controller.
     * @param controller Shared pointer to VideoRenderController.
     */
    void setVideoController(std::shared_ptr<VideoRenderController> controller);

    /**
     * @brief Inject the video render service (for texture updates).
     * @param service Shared pointer to IVideoRenderService.
     */
    void setVideoRenderService(std::shared_ptr<Core::IVideoRenderService> service);

    /**
     * @brief Set callback for the "Back" button.
     * @param callback Function invoked when back is pressed.
     */
    void setOnBack(BackCallback callback);

    /**
     * @brief Render the video panel.
     */
    void render();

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

private:
    std::shared_ptr<VideoRenderController> videoController_;
    std::shared_ptr<Core::IVideoRenderService> renderService_;
    BackCallback onBack_;

    float width_ = 800.0f;
    float height_ = 600.0f;
    float posX_ = 0.0f;
    float posY_ = 0.0f;

    // Local texture management removed
};

} // namespace App

#endif // VIDEO_PANEL_H
