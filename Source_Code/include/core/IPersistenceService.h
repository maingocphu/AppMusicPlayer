#ifndef I_PERSISTENCE_SERVICE_H
#define I_PERSISTENCE_SERVICE_H

#include "Types.h"
#include <string>
#include <vector>
#include <optional>

/**
 * @file IPersistenceService.h
 * @brief Interface for persistent data storage.
 *
 * Responsibilities:
 * - Save/load playlists as JSON files [PM-03]
 * - Save/load application configuration
 * - Save/load playback history [PM-04]
 *
 * Implemented by PersistenceService in service/core.
 *
 * Design principles:
 * - Uses JSON format for human-readable, debuggable storage
 * - Automatically creates directories and files if they do not exist
 * - Gracefully handles corrupt files [UC 2 E1]
 */

namespace Core {

/**
 * @brief Application settings to be persisted between sessions.
 */
struct AppSettings {
    int lastVolume = 50;                 ///< Volume level at last shutdown.
    RepeatMode lastRepeatMode = RepeatMode::OFF;
    ShuffleMode lastShuffleMode = ShuffleMode::OFF;
    std::string lastPlayedSongPath = ""; ///< Path of the last played song.
    int lastPlayedPosition = 0;          ///< Last playback position in seconds.
    std::string lastDirectory = "";      ///< Last browsed directory.
    
    // UI settings
    int windowWidth = 1280;
    int windowHeight = 720;
    bool darkMode = true;
};

/**
 * @brief Interface for persistent storage operations.
 */
class IPersistenceService {
public:
    virtual ~IPersistenceService() = default;

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    /**
     * @brief Initialize the service and ensure data directories exist.
     * @param dataDirectory Root directory for data storage.
     * @return true if initialization succeeded.
     *
     * Creates subdirectories if they do not exist:
     * - data/playlists/
     * - data/config.json
     * - data/history.json
     */
    virtual bool initialize(const std::string& dataDirectory = "data") = 0;

    // ========================================================================
    // PLAYLIST PERSISTENCE [PM-03]
    // ========================================================================

    /**
     * @brief Save a playlist to a JSON file.
     * @param playlist The playlist to save.
     * @return true if the save succeeded.
     *
     * File is named: playlists/{playlist.id}.json
     */
    virtual bool savePlaylist(const Playlist& playlist) = 0;

    /**
     * @brief Load a playlist from its JSON file.
     * @param playlistId ID of the playlist to load.
     * @return The playlist if found and parsed successfully; std::nullopt otherwise.
     *
     * @note [UC 2 E1] Returns nullopt and logs an error if the file is corrupt.
     */
    virtual std::optional<Playlist> loadPlaylist(int playlistId) = 0;

    /**
     * @brief Load all playlists from the playlists directory.
     * @return A vector of all successfully parsed playlists.
     *
     * Iterates over all .json files in the playlists/ directory.
     */
    virtual std::vector<Playlist> loadAllPlaylists() = 0;

    /**
     * @brief Delete a playlist's JSON file.
     * @param playlistId ID of the playlist to delete.
     * @return true if the file was deleted successfully.
     */
    virtual bool deletePlaylistFile(int playlistId) = 0;

    /**
     * @brief Get the next available playlist ID for a new playlist.
     * @return An auto-incremented ID based on the highest existing ID + 1.
     */
    virtual int getNextPlaylistId() = 0;

    // ========================================================================
    // APP SETTINGS
    // ========================================================================

    /**
     * @brief Save application settings to config.json.
     * @param settings The settings to persist.
     * @return true if the save succeeded.
     */
    virtual bool saveSettings(const AppSettings& settings) = 0;

    /**
     * @brief Load application settings from config.json.
     * @return The loaded settings, or defaults if the file is missing or corrupt.
     */
    virtual AppSettings loadSettings() = 0;

    // ========================================================================
    // HISTORY [PM-04]
    // ========================================================================

    /**
     * @brief Save the playback history to file.
     * @param history The list of previously played songs.
     * @return true if the save succeeded.
     *
     * The list is capped at MAX_HISTORY_ITEMS.
     */
    virtual bool saveHistory(const std::vector<FileDTO>& history) = 0;

    /**
     * @brief Load the playback history from file.
     * @return A vector of previously played songs (most recent first).
     */
    virtual std::vector<FileDTO> loadHistory() = 0;

    /**
     * @brief Prepend a song to the history.
     * @param song The song that was just played.
     * @return true if the operation succeeded.
     *
     * Automatically saves to file and trims entries beyond MAX_HISTORY_ITEMS.
     */
    virtual bool appendToHistory(const FileDTO& song) = 0;

    /**
     * @brief Clear the entire playback history.
     * @return true if the history was cleared successfully.
     */
    virtual bool clearHistory() = 0;

    // ========================================================================
    // FAVORITES
    // ========================================================================

    virtual bool saveFavorites(const std::vector<std::string>& favoritePaths) = 0;
    virtual std::vector<std::string> loadFavorites() = 0;

    // ========================================================================
    // UTILITY
    // ========================================================================

    /**
     * @brief Check whether a file or directory exists.
     * @param path The path to check.
     * @return true if the path exists.
     */
    virtual bool exists(const std::string& path) const = 0;

    /**
     * @brief Create a directory, including any necessary parent directories.
     * @param path The directory path to create.
     * @return true if creation succeeded or the directory already exists.
     */
    virtual bool createDirectory(const std::string& path) = 0;

    /**
     * @brief Get the last error message.
     * @return A description of the last error, or an empty string if none.
     */
    virtual std::string getLastError() const = 0;
};

} // namespace Core

#endif // I_PERSISTENCE_SERVICE_H
