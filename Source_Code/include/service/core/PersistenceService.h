#ifndef PERSISTENCE_SERVICE_IMPL_H
#define PERSISTENCE_SERVICE_IMPL_H

#include "../../core/Types.h"
#include "../../core/IPersistenceService.h"
#include <string>
#include <vector>
#include <map>
#include <mutex>

/**
 * @file PersistenceService.h
 * @brief Concrete implementation of IPersistenceService — persistent data storage.
 *
 * Responsibilities:
 * - [PM-03] Save/Load playlists from JSON files
 * - Save/Load application settings (AppSettings)
 * - [PM-04] Save/Load playback history
 *
 * Uses a simple JSON format for human-readability and easy debugging.
 * No external JSON library dependency — uses a built-in parser.
 */

namespace Service {

/**
 * @brief Concrete implementation of Core::IPersistenceService.
 */
class PersistenceService : public Core::IPersistenceService {
public:
    PersistenceService();
    ~PersistenceService() override;

    // Non-copyable
    PersistenceService(const PersistenceService&) = delete;
    PersistenceService& operator=(const PersistenceService&) = delete;

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    bool initialize(const std::string& dataDirectory = "data") override;

    // ========================================================================
    // PLAYLIST PERSISTENCE [PM-03]
    // ========================================================================

    bool savePlaylist(const Core::Playlist& playlist) override;
    std::optional<Core::Playlist> loadPlaylist(int playlistId) override;
    std::vector<Core::Playlist> loadAllPlaylists() override;
    bool deletePlaylistFile(int playlistId) override;
    int getNextPlaylistId() override;

    // ========================================================================
    // APP SETTINGS
    // ========================================================================

    bool saveSettings(const Core::AppSettings& settings) override;
    Core::AppSettings loadSettings() override;

    // ========================================================================
    // HISTORY [PM-04]
    // ========================================================================

    bool saveHistory(const std::vector<Core::FileDTO>& history) override;
    std::vector<Core::FileDTO> loadHistory() override;
    bool appendToHistory(const Core::FileDTO& song) override;
    bool clearHistory() override;

    // ========================================================================
    // FAVORITES
    // ========================================================================

    bool saveFavorites(const std::vector<std::string>& favoritePaths) override;
    std::vector<std::string> loadFavorites() override;

    // ========================================================================
    // UTILITY
    // ========================================================================

    bool exists(const std::string& path) const override;
    bool createDirectory(const std::string& path) override;
    std::string getLastError() const override;

private:
    // ========================================================================
    // MEMBER VARIABLES
    // ========================================================================

    std::string dataDirectory_;      ///< Root directory for persistent data.
    std::string playlistDir_;        ///< Directory for playlist files.
    std::string configFile_;         ///< Path to the config file.
    std::string historyFile_;        ///< Path to the history file.
    std::string favoritesFile_;      ///< Path to the favorites file.
    
    mutable std::mutex mutex_;       ///< Mutex protecting file access.
    std::string lastError_;          ///< Last error message.

    int nextPlaylistId_;             ///< Next auto-increment ID for playlists.

    // ========================================================================
    // JSON HELPERS (built-in — no external library)
    // ========================================================================

    /**
     * @brief Write content to a file.
     */
    bool writeFile(const std::string& path, const std::string& content);

    /**
     * @brief Read content from a file.
     */
    std::string readFile(const std::string& path);

    /**
     * @brief Serialize a Playlist to a JSON string.
     */
    std::string playlistToJson(const Core::Playlist& playlist);

    /**
     * @brief Parse a JSON string into a Playlist.
     */
    Core::Playlist jsonToPlaylist(const std::string& json);

    /**
     * @brief Serialize a FileDTO to a single-line JSON string.
     */
    std::string songToJson(const Core::FileDTO& song);

    /**
     * @brief Parse a JSON string into a FileDTO.
     */
    Core::FileDTO jsonToSong(const std::string& json);

    /**
     * @brief Serialize AppSettings to a JSON string.
     */
    std::string settingsToJson(const Core::AppSettings& settings);

    /**
     * @brief Parse a JSON string into AppSettings.
     */
    Core::AppSettings jsonToSettings(const std::string& json);

    /**
     * @brief Escape a string for JSON output.
     */
    std::string escapeJson(const std::string& str);

    /**
     * @brief Unescape a JSON string.
     */
    std::string unescapeJson(const std::string& str);

    /**
     * @brief Get the value of a key in a JSON object (simple parser).
     */
    std::string getJsonValue(const std::string& json, const std::string& key);

    /**
     * @brief Get an integer value from a JSON object.
     */
    int getJsonInt(const std::string& json, const std::string& key, int defaultVal = 0);

    /**
     * @brief Get a boolean value from a JSON object.
     */
    bool getJsonBool(const std::string& json, const std::string& key, bool defaultVal = false);

    /**
     * @brief Set the last error message and log it.
     */
    void setError(const std::string& error);
};

} // namespace Service

#endif // PERSISTENCE_SERVICE_IMPL_H
