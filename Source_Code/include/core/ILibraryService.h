#ifndef I_LIBRARY_SERVICE_H
#define I_LIBRARY_SERVICE_H

#include "Types.h"
#include <string>
#include <vector>
#include <functional>

/**
 * @file ILibraryService.h
 * @brief Interface for media library and playlist management.
 *
 * Responsibilities:
 * - Scan and filter media files from USB/local storage [FBS]
 * - CRUD operations on playlists [PM]
 * - Search and sort [FBS-05]
 * - Metadata extraction [MM]
 *
 * Implemented by services in service/core and service/io.
 */

namespace Core {

/**
 * @brief Callback for directory scan progress.
 * @param current Number of files processed so far.
 * @param total   Estimated total file count (may change during scan).
 * @param currentFile Name of the file currently being processed.
 */
using ScanProgressCallback = std::function<void(int current, int total, const std::string& currentFile)>;

/**
 * @brief Interface for library service operations.
 */
class ILibraryService {
public:
    virtual ~ILibraryService() = default;

    // ========================================================================
    // FILE SCANNING [FBS-01, FBS-02]
    // ========================================================================

    /**
     * @brief Scan a directory for supported media files.
     * @param directoryPath Path to the directory to scan.
     * @param recursive If true, scan subdirectories recursively.
     * @return ScanResult containing the list of discovered songs and statistics.
     *
     * @note [FBS-01] Automatically triggered on USB mount.
     * @note [FBS-02] Supports recursive subdirectory scanning.
     * @note [FBS-04] Only files with valid extensions are included.
     */
    virtual ScanResult scanDirectory(const std::string& directoryPath, 
                                     bool recursive = true) = 0;

    /**
     * @brief Scan a directory with progress reporting.
     * @param directoryPath Path to the directory to scan.
     * @param recursive If true, scan subdirectories recursively.
     * @param progressCallback Callback invoked with scan progress updates.
     * @return ScanResult containing the discovered songs.
     *
     * Used by the UI to display a progress bar during large directory scans.
     */
    virtual ScanResult scanDirectoryWithProgress(
        const std::string& directoryPath,
        bool recursive,
        ScanProgressCallback progressCallback) = 0;

    /**
     * @brief Check whether a file has a supported media format.
     * @param filePath Path to the file.
     * @return true if the file is a supported audio or video format.
     *
     * @note [FBS-04] Format filter.
     */
    virtual bool isSupportedFormat(const std::string& filePath) const = 0;

    // ========================================================================
    // METADATA [MM-01]
    // ========================================================================

    /**
     * @brief Extract metadata from a media file.
     * @param filePath Absolute path to the file.
     * @return MediaMetadata populated with tag information.
     *
     * Uses TagLib to read ID3 tags (audio) or container metadata (video).
     */
    virtual MediaMetadata extractMetadata(const std::string& filePath) = 0;

    /**
     * @brief Write updated metadata to a media file.
     * @param filePath Absolute path to the file.
     * @param metadata The new metadata to write.
     * @return true if the write operation succeeded.
     *
     * @note [MM-02] Allows editing and saving tags.
     */
    virtual bool updateMetadata(const std::string& filePath, 
                                const MediaMetadata& metadata) = 0;

    // ========================================================================
    // SEARCH & SORT [FBS-05]
    // ========================================================================

    /**
     * @brief Search for songs matching a keyword.
     * @param songs The list of songs to search within.
     * @param keyword The search term (case-insensitive substring match).
     * @return A vector of songs matching the keyword.
     *
     * @note [UC 1.2] Searches across Title, Artist, and Album fields.
     */
    virtual std::vector<FileDTO> search(const std::vector<FileDTO>& songs,
                                     const std::string& keyword) = 0;

    /**
     * @brief Sort a list of songs in-place by the given criteria.
     * @param songs The list of songs to sort (modified in-place).
     * @param criteria The sorting criteria to apply.
     *
     * @note [UC 1.3] Supports sorting by Title/Artist, ascending or descending.
     */
    virtual void sort(std::vector<FileDTO>& songs, SortCriteria criteria) = 0;

    // ========================================================================
    // PLAYLIST MANAGEMENT [PM]
    // ========================================================================

    /**
     * @brief Get all existing playlists.
     * @return A vector of all playlists.
     *
     * @note [PM-01] View playlist list.
     */
    virtual std::vector<Playlist> getAllPlaylists() = 0;

    /**
     * @brief Get a playlist by its unique ID.
     * @param playlistId The playlist identifier.
     * @return The matching Playlist (id will be -1 if not found).
     */
    virtual Playlist getPlaylistById(int playlistId) = 0;

    /**
     * @brief Create a new empty playlist.
     * @param name Playlist name (must be unique and non-empty).
     * @return The newly created Playlist with an assigned ID.
     *
     * @note [PM-01] Create a new playlist.
     */
    virtual Playlist createPlaylist(const std::string& name) = 0;

    /**
     * @brief Create a smart playlist filtered by artist or album.
     * @param name      Playlist name.
     * @param filterType Filter type: "artist" or "album".
     * @param filterValue The artist name or album name to filter by.
     * @param allSongs  The complete library of songs to filter from.
     * @return A playlist populated with matching songs.
     *
     * @note [PM-01] Create smart playlist from artist/album.
     */
    virtual Playlist createSmartPlaylist(const std::string& name,
                                         const std::string& filterType,
                                         const std::string& filterValue,
                                         const std::vector<FileDTO>& allSongs) = 0;

    /**
     * @brief Delete a playlist.
     * @param playlistId ID of the playlist to delete.
     * @return true if deletion succeeded.
     *
     * @note [PM-01] Delete playlist.
     */
    virtual bool deletePlaylist(int playlistId) = 0;

    /**
     * @brief Rename a playlist.
     * @param playlistId ID of the playlist to rename.
     * @param newName    The new name for the playlist.
     * @return true if renaming succeeded.
     */
    virtual bool renamePlaylist(int playlistId, const std::string& newName) = 0;

    /**
     * @brief Add a song to a playlist.
     * @param playlistId ID of the target playlist.
     * @param song       The song to add.
     * @return true if the song was added successfully.
     *
     * @note [PM-02] Add song to playlist.
     */
    virtual bool addSongToPlaylist(int playlistId, const FileDTO& song) = 0;

    /**
     * @brief Remove a song from a playlist by index.
     * @param playlistId ID of the playlist.
     * @param songIndex  Zero-based index of the song to remove.
     * @return true if the song was removed successfully.
     *
     * @note [PM-02] Remove song from playlist.
     */
    virtual bool removeSongFromPlaylist(int playlistId, int songIndex) = 0;

    // ========================================================================
    // HISTORY [PM-04]
    // ========================================================================

    /**
     * @brief Get the playback history.
     * @param limit Maximum number of entries to return (default: 50).
     * @return A vector of recently played songs, most recent first.
     *
     * @note [PM-04] View playback history.
     */
    virtual std::vector<FileDTO> getHistory(int limit = 50) = 0;

    /**
     * @brief Add a song to the playback history.
     * @param song The song that was just played.
     *
     * Called each time a song begins playing.
     */
    virtual void addToHistory(const FileDTO& song) = 0;

    /**
     * @brief Clear the entire playback history.
     */
    virtual void clearHistory() = 0;
};

} // namespace Core

#endif // I_LIBRARY_SERVICE_H
