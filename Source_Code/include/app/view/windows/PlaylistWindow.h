#ifndef PLAYLIST_WINDOW_H
#define PLAYLIST_WINDOW_H

#include "../../../core/Types.h"
#include "../../model/Playlist.h"
#include "../../controller/AppCentralController.h"

#include <memory>
#include <vector>
#include <string>
#include <functional>

/**
 * @file PlaylistWindow.h
 * @brief Window for managing playlists (MVC View Layer).
 *
 * Responsibilities:
 * - [PM-01] Display the list of playlists
 * - [PM-02] CRUD: Create, view, delete playlists
 * - [PM-03] Add/Remove songs in a playlist
 * - [PM-04] View playback history
 */

namespace App {

/**
 * @brief View modes for the playlist window.
 */
enum class PlaylistViewMode {
    LIST_VIEW,      ///< All playlists list.
    DETAIL_VIEW,    ///< Detail view of a single playlist.
    HISTORY_VIEW    ///< Playback history view.
};

/**
 * @brief Window for managing playlists.
 */
class PlaylistWindow {
public:
    /**
     * @brief Constructor.
     * @param controller The central application controller.
     */
    explicit PlaylistWindow(std::shared_ptr<AppCentralController> controller);
    ~PlaylistWindow();

    // Non-copyable
    PlaylistWindow(const PlaylistWindow&) = delete;
    PlaylistWindow& operator=(const PlaylistWindow&) = delete;

    // ========================================================================
    // RENDERING
    // ========================================================================

    /**
     * @brief Render the panel (called every frame).
     */
    void render();

    /**
     * @brief Render the playlist list for the sidebar.
     */
    void renderSidebarList();

    /**
     * @brief Render the detail content for the center panel.
     */
    void renderDetailContent();

    /**
     * @brief Set the panel dimensions.
     * @param width Width in pixels.
     * @param height Height in pixels.
     */
    void setSize(float width, float height);

    /**
     * @brief Set the panel position.
     * @param x X coordinate.
     * @param y Y coordinate.
     */
    void setPosition(float x, float y);

    // ========================================================================
    // STATE
    // ========================================================================

    /**
     * @brief Refresh the playlist data from the controller.
     */
    void refresh();

    /**
     * @brief Switch to the list view.
     */
    void showListView();

    /**
     * @brief Show the detail view for a playlist.
     * @param playlistId The playlist identifier.
     */
    void showPlaylistDetail(int playlistId);

    /**
     * @brief Show the playback history view.
     */
    void showHistory();

    /**
     * @brief Set callback for song double-click (play).
     */
    void setOnSongDoubleClick(std::function<void(const MediaFileMetadata&)> callback);

    /**
     * @brief Set callback for playlist selection from the sidebar.
     */
    void setOnPlaylistSelected(std::function<void(int)> callback);

private:
    std::shared_ptr<AppCentralController> controller_;

    // View state
    PlaylistViewMode viewMode_ = PlaylistViewMode::LIST_VIEW;
    
    // Playlist data
    std::vector<Playlist> playlists_;
    Playlist currentPlaylist_;
    std::vector<MediaFileMetadata> historySongs_;

    // UI state
    int selectedPlaylistIndex_ = -1;
    int selectedSongIndex_ = -1;
    char newPlaylistNameBuffer_[128] = {0};
    char searchBuffer_[128] = {0};
    bool showCreateDialog_ = false;
    bool showAddSongDialog_ = false;
    bool showDeleteConfirmDialog_ = false;
    std::vector<MediaFileMetadata> selectedSongsToAdd_;
    std::string createPlaylistError_;

    // Panel dimensions
    float width_ = 600.0f;
    float height_ = 400.0f;
    float posX_ = 0.0f;
    float posY_ = 0.0f;

    // Callbacks
    std::function<void(const MediaFileMetadata&)> onSongDoubleClick_;
    std::function<void(int)> onPlaylistSelected_;

    // Smart Playlist dialog state
    bool showSmartPlaylistDialog_ = false;
    int smartPlaylistFilterType_ = 0;  // 0 = Artist, 1 = Album, 2 = Genre
    int selectedArtistIndex_ = -1;
    int selectedAlbumIndex_ = -1;
    int selectedGenreIndex_ = -1;
    std::vector<std::string> artistList_;
    std::vector<std::string> albumList_;
    std::vector<std::string> genreList_;
    char smartPlaylistNameBuffer_[128] = {0};
    char smartPlaylistSearchBuffer_[128] = {0};
    std::string smartPlaylistError_;

    // ========================================================================
    // PRIVATE METHODS
    // ========================================================================

    /**
     * @brief Render the playlist list view.
     */
    void renderListView();

    /**
     * @brief Render the playlist detail view.
     */
    void renderDetailView();

    /**
     * @brief Render the playback history view.
     */
    void renderHistoryView();

    /**
     * @brief Render the "Create Playlist" dialog.
     */
    void renderCreateDialog();

    /**
     * @brief Render the "Add Song to Playlist" dialog.
     */
    void renderAddSongDialog();

    /**
     * @brief Render the "Create Smart Playlist" dialog (filter by Artist/Album).
     */
    void renderSmartPlaylistDialog();

    /**
     * @brief Update data from the controller.
     */
    void updateData();
};

} // namespace App

#endif // PLAYLIST_WINDOW_H
