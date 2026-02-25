#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <string>
#include <mutex>
#include <iostream>

namespace App {

/**
 * @brief Singleton class managing user preferences and application configuration.
 *
 * Stores and manages user-facing settings:
 * - Volume level
 * - Last opened directory path
 * - UI theme selection
 * - Supports loading/saving from a JSON configuration file
 */
class AppConfig {
public:
    /**
     * @brief Get the singleton instance of AppConfig.
     * @return Reference to the singleton instance.
     */
    static AppConfig& getInstance();

    // Non-copyable
    AppConfig(const AppConfig&) = delete;
    AppConfig& operator=(const AppConfig&) = delete;

    // ===========================================
    // GETTER / SETTER
    // ===========================================

    /**
     * @brief Set the last saved volume level.
     * @param volume Volume level (0-100).
     */
    void setLastVolume(int volume);

    /**
     * @brief Get the last saved volume level.
     * @return Volume level (0-100).
     */
    int getLastVolume() const;

    /**
     * @brief Set the last opened directory path.
     * @param path Absolute path to the directory.
     */
    void setLastOpenedPath(const std::string& path);

    /**
     * @brief Get the last opened directory path.
     * @return Absolute path string.
     */
    std::string getLastOpenedPath() const;

    /**
     * @brief Set the UI theme index.
     * @param theme Theme identifier.
     */
    void setTheme(int theme);

    /**
     * @brief Get the current UI theme index.
     * @return Theme identifier.
     */
    int getTheme() const;

    // ===========================================
    // PERSISTENCE
    // ===========================================

    /**
     * @brief Load configuration from the JSON file.
     */
    void load();

    /**
     * @brief Save the current configuration to the JSON file.
     */
    void save();

private:
    AppConfig();  // Private constructor for singleton
    ~AppConfig() = default;

    int lastVolume_;
    std::string lastOpenedPath_;
    int theme_;

    mutable std::mutex mutex_;
    std::string configFilePath_;
};

} // namespace App

#endif // APP_CONFIG_H
