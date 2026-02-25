#ifndef MEDIA_LIBRARY_MODEL_H
#define MEDIA_LIBRARY_MODEL_H

#include "../../core/Types.h"
#include "MediaFileMetadata.h"
#include <vector>
#include <map>
#include <string>
#include <mutex>
#include <functional>
#include <memory>

/**
 * @file MediaLibraryModel.h
 * @brief Global media library model — Single Source of Truth (MVC Model Layer).
 *
 * MediaLibraryModel is the authoritative data store for:
 * - All scanned media files [FBS-01, FBS-02]
 * - Cached extracted metadata [MM-01]
 * - Artist/Album indices for smart playlists [PM-01]
 *
 * Thread-safety: All methods are thread-safe [NFR-05].
 */

namespace App {

/**
 * @brief Callback invoked when the library contents change.
 */
using LibraryChangedCallback = std::function<void()>;

/**
 * @brief Model class containing the media library.
 */
class MediaLibraryModel {
public:
    MediaLibraryModel();
    ~MediaLibraryModel();

    // Non-copyable
    MediaLibraryModel(const MediaLibraryModel&) = delete;
    MediaLibraryModel& operator=(const MediaLibraryModel&) = delete;

    // ========================================================================
    // DATA ACCESS
    // ========================================================================

    /**
     * @brief Get all songs as a const reference (no copy).
     * @return Const reference to the internal songs vector.
     * @note For read-only iteration. Create an explicit copy if you need to store data.
     */
    const std::vector<MediaFileMetadata>& getAllSongs() const;
    
    /**
     * @brief Get all songs with an externally-held lock for safe iteration.
     * @param outLock Output lock guard — MUST be kept alive while using the returned reference.
     * @return Const reference to the internal songs vector.
     */
    const std::vector<MediaFileMetadata>& getAllSongsRef(
        std::unique_lock<std::mutex>& outLock) const;

    /**
     * @brief Get the total number of songs in the library.
     * @return Song count.
     */
    size_t getSongCount() const;

    /**
     * @brief Get a song by its index in the list.
     * @param index Zero-based position in the songs vector.
     * @return The song at that index, or a default song (id = -1) if not found.
     */
    MediaFileMetadata getSongByIndex(size_t index) const;

    /**
     * @brief Find a song by its absolute file path.
     * @param filePath Absolute path to the media file.
     * @return The matching song, or a default song (id = -1) if not found.
     */
    MediaFileMetadata getSongByPath(const std::string& filePath) const;

    /**
     * @brief Get all unique artist names in the library.
     * @return A vector of unique artist names.
     */
    std::vector<std::string> getAllArtists() const;

    /**
     * @brief Get all unique album names in the library.
     * @return A vector of unique album names.
     */
    std::vector<std::string> getAllAlbums() const;

    /**
     * @brief Get all unique genre names in the library.
     * @return A vector of unique genre names.
     */
    std::vector<std::string> getAllGenres() const;

    /**
     * @brief Get all songs by a specific artist.
     * @param artist The artist name to filter by.
     * @return A vector of matching songs.
     */
    std::vector<MediaFileMetadata> getSongsByArtist(const std::string& artist) const;

    /**
     * @brief Get all songs in a specific album.
     * @param album The album name to filter by.
     * @return A vector of matching songs.
     */
    std::vector<MediaFileMetadata> getSongsByAlbum(const std::string& album) const;

    // Folder tree support
    class FolderNode {
    public:
        explicit FolderNode(std::string n = "", std::string p = "") 
            : name_(std::move(n)), fullPath_(std::move(p)) {}
        
        const std::string& getName() const { return name_; }
        void setName(const std::string& n) { name_ = n; }
        
        const std::string& getFullPath() const { return fullPath_; }
        void setFullPath(const std::string& p) { fullPath_ = p; }
        
        const std::vector<std::shared_ptr<FolderNode>>& getChildren() const { return children_; }
        void addChild(std::shared_ptr<FolderNode> child) { children_.push_back(std::move(child)); }
        void clearChildren() { children_.clear(); }
        
    private:
        std::string name_;
        std::string fullPath_;
        std::vector<std::shared_ptr<FolderNode>> children_;
    };

    std::shared_ptr<FolderNode> getFolderTree() const;
    std::shared_ptr<FolderNode> findNodeByPath(const std::string& fullPath) const;
    std::vector<MediaFileMetadata> getSongsByFolder(const std::string& folderPath) const;

    // ========================================================================
    // DATA MODIFICATION
    // ========================================================================

    /**
     * @brief Clear the entire library.
     */
    void clear();

    /**
     * @brief Replace all songs with a new list.
     * @param songs The new song list.
     */
    void setSongs(const std::vector<MediaFileMetadata>& songs);

    /**
     * @brief Add a single song to the library.
     * @param song The song to add.
     */
    void addSong(const MediaFileMetadata& song);

    /**
     * @brief Add multiple songs to the library.
     * @param songs A vector of songs to add.
     */
    void addSongs(const std::vector<MediaFileMetadata>& songs);

    /**
     * @brief Remove a song from the library by its file path.
     * @param filePath Absolute path of the file to remove.
     * @return true if the song was found and removed.
     */
    bool removeSong(const std::string& filePath);

    /**
     * @brief Update a song's metadata in the library.
     * @param filePath Absolute path of the file to update.
     * @param metadata The new metadata to apply.
     * @return true if the song was found and updated.
     */
    bool updateSongMetadata(const std::string& filePath, 
                            const MediaFileMetadata& metadata);

    // ========================================================================
    // PAGINATION [FBS-03]
    // ========================================================================

    /**
     * @brief Get a page of songs.
     * @param pageNumber Page number (1-indexed).
     * @param itemsPerPage Number of items per page.
     * @return A vector of songs for the requested page.
     */
    std::vector<MediaFileMetadata> getPage(int pageNumber, int itemsPerPage = 25) const;

    /**
     * @brief Get the total number of pages.
     * @param itemsPerPage Number of items per page.
     * @return Total page count.
     */
    int getTotalPages(int itemsPerPage = 25) const;

    // ========================================================================
    // SEARCH & FILTER
    // ========================================================================

    /**
     * @brief Search for songs by keyword.
     * @param keyword Search term matched against title, artist, and album.
     * @return A vector of matching songs.
     */
    std::vector<MediaFileMetadata> search(const std::string& keyword) const;

    /**
     * @brief Filter songs by media type.
     * @param type The media type to filter (Audio or Video).
     * @return A vector of matching songs.
     */
    std::vector<MediaFileMetadata> filterByType(CustomMediaType type) const;

    // ========================================================================
    // CALLBACKS
    // ========================================================================

    /**
     * @brief Register a callback to be invoked when the library changes.
     * @param callback The function to call on library modification.
     */
    void setOnLibraryChanged(LibraryChangedCallback callback);

private:
    std::vector<MediaFileMetadata> songs_;              ///< Primary song list.
    std::map<std::string, std::vector<size_t>> artistIndex_;  ///< Artist index (lowercase key -> song indices).
    std::map<std::string, std::vector<size_t>> albumIndex_;   ///< Album index (lowercase key -> song indices).
    std::map<std::string, std::vector<size_t>> genreIndex_;   ///< Genre index (lowercase key -> song indices).
    std::map<std::string, std::string> artistDisplayNames_;   ///< Original display names for artists.
    
    std::shared_ptr<FolderNode> folderTreeRoot_;              ///< Folder tree root node.

    mutable std::mutex mutex_;                   ///< Mutex for thread-safe access.
    LibraryChangedCallback onLibraryChanged_;    ///< Library change callback.

    /**
     * @brief Rebuild all lookup indices after a data modification.
     */
    void rebuildIndices();
    void buildFolderTree();

    /**
     * @brief Notify subscribers that the library has changed.
     */
    void notifyChanged();
};

} // namespace App

#endif // MEDIA_LIBRARY_MODEL_H
