#include "app/view/windows/SettingPanel.h"
#include <imgui.h>

namespace App {

/**
 * @brief Set the position of the settings panel.
 * @param x X coordinate.
 * @param y Y coordinate.
 */
void SettingPanel::setPosition(float x, float y) {
    posX_ = x;
    posY_ = y;
}

/**
 * @brief Set the size of the settings panel.
 * @param w Width.
 * @param h Height.
 */
void SettingPanel::setSize(float w, float h) {
    width_ = w;
    height_ = h;
}

/**
 * @brief Render the settings panel.
 * 
 * Displays application information, update preferences, and appearance settings
 * (including Dark Mode toggle).
 */
void SettingPanel::render() {
    ImGui::SetNextWindowPos(ImVec2(posX_, posY_));
    ImGui::SetNextWindowSize(ImVec2(width_, height_));
    
    ImGui::Begin("SettingsPanel", nullptr, 
        ImGuiWindowFlags_NoTitleBar | 
        ImGuiWindowFlags_NoResize | 
        ImGuiWindowFlags_NoMove | 
        ImGuiWindowFlags_NoCollapse);

    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "SETTINGS");
    ImGui::Separator();
    ImGui::Dummy(ImVec2(0, 20));

    ImGui::Text("Application Information");
    ImGui::TextDisabled("Version: 1.0.0");
    ImGui::TextDisabled("Build Date: Feb 2026");

    ImGui::Dummy(ImVec2(0, 20));
    ImGui::Separator();
    
    // Placeholder for future settings
    ImGui::Text("Preferences");
    static bool showNotifications = true;
    ImGui::Checkbox("Show Notifications", &showNotifications);
    
    static bool autoUpdate = false;
    ImGui::Checkbox("Auto Check for Updates", &autoUpdate);

    ImGui::Dummy(ImVec2(0, 20));
    ImGui::Separator();

    // Appearance
    ImGui::Text("Appearance");
    
    if (ImGui::RadioButton("Dark Mode", isDarkMode_)) {
        if (!isDarkMode_) {
            isDarkMode_ = true;
            if (onThemeChange_) onThemeChange_(true);
        }
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Light Mode", !isDarkMode_)) {
        if (isDarkMode_) {
            isDarkMode_ = false;
            if (onThemeChange_) onThemeChange_(false);
        }
    }

    ImGui::End();
}

void SettingPanel::setOnThemeChange(std::function<void(bool)> callback) {
    onThemeChange_ = std::move(callback);
}

void SettingPanel::setDarkMode(bool isDark) {
    isDarkMode_ = isDark;
}

} // namespace App
