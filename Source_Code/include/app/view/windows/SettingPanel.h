#ifndef SETTING_PANEL_H
#define SETTING_PANEL_H

#include <string>
#include <functional>

namespace App {

/**
 * @brief Settings panel for application preferences (theme, etc.).
 */
class SettingPanel {
public:
    SettingPanel() = default;
    ~SettingPanel() = default;

    /**
     * @brief Set the panel position.
     * @param x X coordinate.
     * @param y Y coordinate.
     */
    void setPosition(float x, float y);

    /**
     * @brief Set the panel dimensions.
     * @param w Width in pixels.
     * @param h Height in pixels.
     */
    void setSize(float w, float h);

    /**
     * @brief Render the settings panel.
     */
    void render();

    /**
     * @brief Register a callback for theme changes.
     * @param callback Function invoked when theme toggles.
     */
    void setOnThemeChange(std::function<void(bool)> callback);

    /**
     * @brief Set the current theme mode (for UI state).
     * @param isDark true for dark mode, false for light mode.
     */
    void setDarkMode(bool isDark);

private:
    std::function<void(bool)> onThemeChange_;
    bool isDarkMode_ = true;
    float posX_ = 0.0f;
    float posY_ = 0.0f;
    float width_ = 800.0f;
    float height_ = 600.0f;
};

} // namespace App

#endif // SETTING_PANEL_H
