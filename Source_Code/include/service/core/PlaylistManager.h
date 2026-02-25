#ifndef PLAYLIST_MANAGER_H
#define PLAYLIST_MANAGER_H

#include "../../core/Types.h"
#include "../../core/ILibraryService.h"
#include "PersistenceService.h"

#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <mutex>

/**
 * @file PlaylistManager.h
 * @brief Service for playlist CRUD operations and Smart Playlists.
 *
 * Responsibilities:
 * - [PM-01] View, create, delete playlists
 * - [PM-02] Add/Remove songs within playlists
 * - Create Smart Playlists filtered by Artist/Album
 * - Search and sort song lists [FBS-05]
 *
 * Uses PersistenceService for data persistence.
 * Partially implements the ILibraryService interface.
 */

namespace Service {

/**
 * @brief Service for managing playlists.
 */
class PlaylistManager {
public:
    /// Reserved ID for the Favorites playlist.
    static constexpr int FAVORITES_PLAYLIST_ID = 0;

    /**
     * @brief Constructor with dependency injection.
     * @param persistenceService Service for data persistence.
     */
    explicit PlaylistManager(std::shared_ptr<PersistenceService> persistenceService);
    ~PlaylistManager();

    // Non-copyable
    PlaylistManager(const PlaylistManager&) = delete;
    PlaylistManager& operator=(const PlaylistManager&) = delete;

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    /**
     * @brief Initialize and load all playlists from storage.
     * @return true if initialization succeeded.
     */
    bool initialize();

    // ========================================================================
    // PLAYLIST CRUD [PM-01]
    // ========================================================================

    /**
     * @brief Get all playlists.
     * @return A vector of Playlist objects.
     */
    std::vector<Core::Playlist> getAllPlaylists();

    /**
     * @brief Get a playlist by ID.
     * @param playlistId The playlist identifier.
     * @return The matching playlist (id = -1 if not found).
     */
    Core::Playlist getPlaylistById(int playlistId);

    /**
     * @brief Create a new empty playlist.
     * @param name The playlist name.
     * @return The newly created playlist.
     */
    Core::Playlist createPlaylist(const std::string& name);

    /**
     * @brief Create a Smart Playlist filtered by artist or album.
     * @param name        The playlist name.
     * @param filterType  Filter type ("artist" or "album").
     * @param filterValue The filter value.
     * @param allSongs    Full song list to filter from.
     * @return The populated playlist.
     */
    Core::Playlist createSmartPlaylist(const std::string& name,
                                        const std::string& filterType,
                                        const std::string& filterValue,
                                        const std::vector<Core::FileDTO>& allSongs);

    /**
     * @brief Delete a playlist by ID.
     * @param playlistId The playlist identifier.
     * @return true if deletion succeeded.
     */
    bool deletePlaylist(int playlistId);

    /**
     * @brief Rename a playlist.
     * @param playlistId The playlist identifier.
     * @param newName    The new name.
     * @return true if the rename succeeded.
     */
    bool renamePlaylist(int playlistId, const std::string& newName);

    // ========================================================================
    // SONG MANAGEMENT [PM-02]
    // ========================================================================

    /**
     * @brief Add a song to a playlist.
     * @param playlistId The target playlist ID.
     * @param song       The song to add.
     * @return true if the song was added.
     */
    bool addSongToPlaylist(int playlistId, const Core::FileDTO& song);

    /**
     * @brief Remove a song from a playlist by index.
     * @param playlistId The target playlist ID.
     * @param songIndex  Zero-based song index.
     * @return true if the song was removed.
     */
    bool removeSongFromPlaylist(int playlistId, int songIndex);

    /**
     * @brief Move a song within a playlist [UC 3.4].
     * @param playlistId The target playlist ID.
     * @param fromIndex  Current position.
     * @param toIndex    New position.
     * @return true if the move succeeded.
     */
    bool moveSongInPlaylist(int playlistId, int fromIndex, int toIndex);

    // ========================================================================
    // SEARCH & SORT [FBS-05]
    // ========================================================================

    /**
     * @brief Search songs by keyword (case-insensitive, substring match).
     * @param songs   The song list to search.
     * @param keyword The search keyword.
     * @return A vector of matching songs.
     */
    std::vector<Core::FileDTO> search(const std::vector<Core::FileDTO>& songs,
                                    const std::string& keyword);

    /**
     * @brief Sort a list of songs in-place.
     * @param songs    The song list to sort.
     * @param criteria The sort criteria.
     */
    void sort(std::vector<Core::FileDTO>& songs, Core::SortCriteria criteria);

    // ========================================================================
    // HISTORY [PM-04]
    // ========================================================================

    /**
     * @brief Get the playback history.
     * @param limit Maximum number of entries to return.
     * @return A vector of recently played songs.
     */
    std::vector<Core::FileDTO> getHistory(int limit = 50);

    /**
     * @brief Add a song to the playback history.
     * @param song The song that was just played.
     */
    void addToHistory(const Core::FileDTO& song);

    /**
     * @brief Clear the entire history.
     */
    void clearHistory();

    // ========================================================================
    // FAVORITES [PM-05] [Feature 3]
    // ========================================================================

    /**
     * @brief Toggle the favorite status of a song.
     * @param filePath File path of the song.
     * @return true if the song is now a favorite; false if it was removed.
     */
    bool toggleFavorite(const std::string& filePath);

    /**
     * @brief Check whether a song is a favorite.
     * @param filePath File path of the song.
     * @return true if the song is in favorites.
     */
    bool isFavorite(const std::string& filePath);

    /**
     * @brief Get the list of favorite file paths.
     */
    std::vector<std::string> getFavorites();

    /**
     * @brief Get the Favorites playlist populated with full FileDTO objects.
     * @param allSongs Complete song list for lookup.
     * @return A Playlist with id = FAVORITES_PLAYLIST_ID.
     */
    Core::Playlist getFavoritesPlaylist(const std::vector<Core::FileDTO>& allSongs);

    // ========================================================================
    // UTILITY
    // ========================================================================

    /**
     * @brief Check whether a playlist name already exists.
     * @param name The name to check.
     * @return true if a playlist with this name exists.
     */
    bool playlistNameExists(const std::string& name);

    /**
     * @brief Get the last error message.
     */
    std::string getLastError() const;

private:
    // ========================================================================
    // MEMBER VARIABLES
    // ========================================================================

    std::shared_ptr<PersistenceService> persistenceService_;
    std::map<int, Core::Playlist> playlists_;   ///< In-memory playlist cache.
    std::vector<Core::FileDTO> history_;           ///< History cache.
    std::set<std::string> favorites_;           ///< Favorites cache.
    mutable std::mutex mutex_;
    std::string lastError_;

    // ========================================================================
    // PRIVATE METHODS
    // ========================================================================

    /**
     * @brief Generate a current ISO-format timestamp.
     */
    std::string getCurrentTimestamp();

    /**
     * @brief Persist a playlist to storage.
     */
    bool savePlaylist(const Core::Playlist& playlist);

    /**
     * @brief Set the last error and log it.
     */
    void setError(const std::string& error);
};

} // namespace Service

#endif // PLAYLIST_MANAGER_H
