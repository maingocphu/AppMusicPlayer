#ifndef APP_PLAYLIST_CONTROLLER_H
#define APP_PLAYLIST_CONTROLLER_H

#include "../model/Playlist.h"
#include "../../service/core/PlaylistManager.h"
#include "LibraryController.h"
#include <memory>
#include <vector>
#include <string>

namespace App {

/**
 * @file PlaylistController.h
 * @brief Controller for playlist management (MVC Controller Layer).
 *
 * Handles conversion between Core::Playlist (service layer) and
 * App::Playlist (model layer). Provides CRUD operations and favorites.
 */
class PlaylistController {
public:
    /**
     * @brief Constructor with dependency injection.
     * @param manager           PlaylistManager service.
     * @param libraryController Library controller for resolving songs.
     */
    PlaylistController(std::shared_ptr<Service::PlaylistManager> manager,
                       std::shared_ptr<LibraryController> libraryController);
    ~PlaylistController() = default;

    static constexpr int FAVORITES_PLAYLIST_ID = 0; ///< Reserved ID for the Favorites playlist.

    // ========================================================================
    // READ
    // ========================================================================

    /**
     * @brief Get all playlists.
     * @return A vector of App::Playlist entities.
     */
    std::vector<Playlist> getAllPlaylists();

    /**
     * @brief Get a playlist by its ID.
     * @param id The playlist identifier.
     * @return The matching playlist.
     */
    Playlist getPlaylistById(int id);

    /**
     * @brief Get the Favorites playlist with songs resolved from the library.
     * @return The Favorites playlist populated with current library songs.
     */
    Playlist getFavoritesPlaylist();

    /**
     * @brief Get the playback history.
     * @return A vector of recently played songs.
     */
    std::vector<MediaFileMetadata> getHistory();

    // ========================================================================
    // WRITE
    // ========================================================================

    /**
     * @brief Create a new empty playlist.
     * @param name The playlist name (must be unique).
     */
    void createPlaylist(const std::string& name);

    /**
     * @brief Create a smart playlist filtered by artist or album.
     * @param name  The playlist name.
     * @param type  Filter type ("artist" or "album").
     * @param value The filter value (artist/album name).
     */
    void createSmartPlaylist(const std::string& name, const std::string& type, const std::string& value);

    /**
     * @brief Delete a playlist by ID.
     * @param id The playlist identifier.
     */
    void deletePlaylist(int id);

    /**
     * @brief Rename a playlist.
     * @param id      The playlist identifier.
     * @param newName The new name for the playlist.
     */
    void renamePlaylist(int id, const std::string& newName);

    /**
     * @brief Add a song to a playlist.
     * @param playlistId Target playlist ID.
     * @param song       The song to add.
     */
    void addSongToPlaylist(int playlistId, const MediaFileMetadata& song);

    /**
     * @brief Remove a song from a playlist by index.
     * @param playlistId Target playlist ID.
     * @param index      Zero-based song index.
     */
    void removeSongFromPlaylist(int playlistId, int index);

    /**
     * @brief Toggle the favorite status of a song.
     * @param song The song to toggle.
     */
    void toggleFavorite(const MediaFileMetadata& song);

    /**
     * @brief Check whether a song is in the Favorites list.
     * @param filePath Absolute path of the song file.
     * @return true if the song is a favorite.
     */
    bool isFavorite(const std::string& filePath);

    /**
     * @brief Clear the entire playback history.
     */
    void clearHistory();

    // ========================================================================
    // UTILITY
    // ========================================================================

    /**
     * @brief Check whether a playlist name already exists.
     * @param name The name to check.
     * @return true if a playlist with this name exists.
     */
    bool playlistNameExists(const std::string& name);

private:
    std::shared_ptr<Service::PlaylistManager> manager_;
    std::shared_ptr<LibraryController> libraryController_;
};

} // namespace App

#endif // APP_PLAYLIST_CONTROLLER_H
