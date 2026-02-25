#ifndef APP_VIEW_WINDOWS_HISTORY_WINDOW_H
#define APP_VIEW_WINDOWS_HISTORY_WINDOW_H

#include "include/app/controller/AppCentralController.h"
#include <memory>
#include <vector>
#include <functional>

namespace App {

class HistoryWindow {
public:
    explicit HistoryWindow(std::shared_ptr<AppCentralController> controller);
    ~HistoryWindow();

    /**
     * @brief Render the history window.
     */
    void render();

    /**
     * @brief Set the window dimensions.
     * @param width Width in pixels.
     * @param height Height in pixels.
     */
    void setSize(float width, float height);

    /**
     * @brief Set the window position.
     * @param x X coordinate.
     * @param y Y coordinate.
     */
    void setPosition(float x, float y);

    /**
     * @brief Refresh the history list from the controller.
     */
    void refresh();

private:
    void renderHeader();
    void renderTable();

    std::shared_ptr<AppCentralController> controller_;
    
    // Layout
    float width_ = 800.0f;
    float height_ = 600.0f;
    float posX_ = 0.0f;
    float posY_ = 0.0f;

    // Data
    std::vector<Core::FileDTO> historySongs_;
    int selectedIndex_ = -1;
};

} // namespace App

#endif // APP_VIEW_WINDOWS_HISTORY_WINDOW_H
