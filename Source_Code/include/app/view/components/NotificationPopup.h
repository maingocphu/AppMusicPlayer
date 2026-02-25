#ifndef NOTIFICATION_POPUP_H
#define NOTIFICATION_POPUP_H

#include <string>
#include <functional>
#include <chrono>
#include <queue>
#include <mutex>

/**
 * @file NotificationPopup.h
 * @brief Toast-style notification popup component.
 *
 * Displays overlay notifications at the bottom-right corner of the screen.
 * Automatically dismisses after a configurable timeout or on user click.
 */

namespace App {

/**
 * @brief A single queued notification item.
 */
struct NotificationItem {
    std::string message;        ///< Notification message text.
    std::string actionText;     ///< Label for the optional action button.
    std::function<void()> onAction; ///< Callback when the action button is clicked.
    float durationSeconds;      ///< Display duration in seconds.
    std::chrono::steady_clock::time_point showTime; ///< Timestamp when the notification was shown.
    
    bool hasAction() const { return !actionText.empty() && onAction; }
};

/**
 * @brief Toast notification popup component.
 */
class NotificationPopup {
public:
    NotificationPopup();
    ~NotificationPopup() = default;

    // ========================================================================
    // DISPLAY
    // ========================================================================

    /**
     * @brief Show a new notification.
     * @param message         Notification message.
     * @param actionText      Label for the action button (empty = no button).
     * @param onAction        Callback invoked when the action button is clicked.
     * @param durationSeconds Display duration (default: 5 s).
     */
    void show(const std::string& message,
              const std::string& actionText = "",
              std::function<void()> onAction = nullptr,
              float durationSeconds = 5.0f);

    /**
     * @brief Dismiss the current notification.
     */
    void dismiss();

    /**
     * @brief Dismiss all queued notifications.
     */
    void dismissAll();

    /**
     * @brief Check whether a notification is currently visible.
     */
    bool isVisible() const;

    // ========================================================================
    // RENDERING
    // ========================================================================

    /**
     * @brief Render the popup (called every frame).
     *
     * Draws at the bottom-right corner, overlaying all other windows.
     */
    void render();

    // ========================================================================
    // CONFIGURATION
    // ========================================================================

    /**
     * @brief Set the popup position.
     * @param x X coordinate.
     * @param y Y coordinate.
     */
    void setPosition(float x, float y);

    /**
     * @brief Set the popup dimensions.
     * @param width Width in pixels.
     * @param height Height in pixels.
     */
    void setSize(float width, float height);

private:
    std::queue<NotificationItem> notificationQueue_;
    NotificationItem currentNotification_;
    bool hasCurrentNotification_;
    
    float posX_, posY_;
    float width_, height_;
    
    mutable std::mutex mutex_;

    /**
     * @brief Update state (check timeout, advance to next notification).
     */
    void update();

    /**
     * @brief Render the current notification content.
     */
    void renderCurrentNotification();
};

} // namespace App

#endif // NOTIFICATION_POPUP_H
