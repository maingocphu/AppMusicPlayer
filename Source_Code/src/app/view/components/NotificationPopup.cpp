#include "include/app/view/components/NotificationPopup.h"
#include "include/utils/Logger.h"

#include <imgui.h>

namespace App {

NotificationPopup::NotificationPopup()
    : hasCurrentNotification_(false)
    , posX_(0)
    , posY_(0)
    , width_(350)
    , height_(80)
{
    Logger::getInstance().log(Logger::Level::DEBUG, "NotificationPopup created");
}

// ============================================================================
// DISPLAY
// ============================================================================

// ============================================================================
// DISPLAY
// ============================================================================

/**
 * @brief Queue a notification message for display.
 * 
 * @param message The main text content of the notification.
 * @param actionText Optional text for an action button (e.g., "Undo").
 * @param onAction Callback to execute when the action button is clicked.
 * @param durationSeconds How long the notification stays visible (default: 3.0s).
 */
void NotificationPopup::show(const std::string& message,
                             const std::string& actionText,
                             std::function<void()> onAction,
                             float durationSeconds) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    NotificationItem item;
    item.message = message;
    item.actionText = actionText;
    item.onAction = std::move(onAction);
    item.durationSeconds = durationSeconds;
    item.showTime = std::chrono::steady_clock::now();
    
    notificationQueue_.push(std::move(item));
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Notification queued: " + message);
}

void NotificationPopup::dismiss() {
    std::lock_guard<std::mutex> lock(mutex_);
    hasCurrentNotification_ = false;
}

void NotificationPopup::dismissAll() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Clear queue
    while (!notificationQueue_.empty()) {
        notificationQueue_.pop();
    }
    
    hasCurrentNotification_ = false;
}

bool NotificationPopup::isVisible() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return hasCurrentNotification_ || !notificationQueue_.empty();
}

// ============================================================================
// RENDERING
// ============================================================================

// ============================================================================
// RENDERING
// ============================================================================

/**
 * @brief Render the notification popup if active.
 * 
 * Handles update logic (timeout) and triggers the ImGui rendering
 * for the current notification.
 */
void NotificationPopup::render() {
    update();
    
    if (!hasCurrentNotification_) {
        return;
    }
    
    renderCurrentNotification();
}

void NotificationPopup::setPosition(float x, float y) {
    posX_ = x;
    posY_ = y;
}

void NotificationPopup::setSize(float width, float height) {
    width_ = width;
    height_ = height;
}

// ============================================================================
// PRIVATE
// ============================================================================

void NotificationPopup::update() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Check whether the current notification has timed out
    if (hasCurrentNotification_) {
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - currentNotification_.showTime).count() / 1000.0f;
        
        if (elapsed >= currentNotification_.durationSeconds) {
            hasCurrentNotification_ = false;
        }
    }
    
    // Dequeue the next notification if none is currently active
    if (!hasCurrentNotification_ && !notificationQueue_.empty()) {
        currentNotification_ = std::move(notificationQueue_.front());
        notificationQueue_.pop();
        currentNotification_.showTime = std::chrono::steady_clock::now();
        hasCurrentNotification_ = true;
        
        Logger::getInstance().log(Logger::Level::DEBUG, 
            "Showing notification: " + currentNotification_.message);
    }
}

void NotificationPopup::renderCurrentNotification() {
    // Get the screen dimensions
    ImGuiIO& io = ImGui::GetIO();
    float screenWidth = io.DisplaySize.x;
    float screenHeight = io.DisplaySize.y;
    
    // Position: bottom-right corner, 20px from the edge
    float padding = 20.0f;
    float x = screenWidth - width_ - padding;
    float y = screenHeight - height_ - padding - 100.0f; // Above the bottom bar
    
    if (posX_ > 0) x = posX_;
    if (posY_ > 0) y = posY_;
    
    // Setup window
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(width_, height_), ImGuiCond_Always);
    
    // Style
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.15f, 0.15f, 0.20f, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.4f, 0.7f, 1.0f, 0.8f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 2.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
    
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                             ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoScrollbar |
                             ImGuiWindowFlags_NoCollapse |
                             ImGuiWindowFlags_NoNav |
                             ImGuiWindowFlags_AlwaysAutoResize;
    
    if (ImGui::Begin("##NotificationPopup", nullptr, flags)) {
        // Close button
        ImGui::SameLine(width_ - 30);
        if (ImGui::SmallButton("X")) {
            dismiss();
        }
        
        // Message
        ImGui::SetCursorPos(ImVec2(10, 10));
        ImGui::TextWrapped("%s", currentNotification_.message.c_str());
        
        // Progress bar (time remaining)
        auto now = std::chrono::steady_clock::now();
        float elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - currentNotification_.showTime).count() / 1000.0f;
        float progress = 1.0f - (elapsed / currentNotification_.durationSeconds);
        
        ImGui::SetCursorPos(ImVec2(10, height_ - 25));
        
        // Action button (if any)
        if (currentNotification_.hasAction()) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.3f, 0.6f, 0.9f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.4f, 0.7f, 1.0f, 1.0f));
            
            if (ImGui::Button(currentNotification_.actionText.c_str())) {
                // Execute action
                auto action = currentNotification_.onAction;
                dismiss();
                
                // Call action after dismiss to avoid issues
                if (action) {
                    action();
                }
            }
            
            ImGui::PopStyleColor(2);
            
            ImGui::SameLine();
        }
        
        // Progress indicator
        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.4f, 0.7f, 1.0f, 0.6f));
        ImGui::ProgressBar(progress, ImVec2(width_ - 140, 5), "");
        ImGui::PopStyleColor();
    }
    
    ImGui::End();
    
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

} // namespace App
