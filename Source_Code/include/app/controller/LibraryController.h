#ifndef LIBRARY_CONTROLLER_H
#define LIBRARY_CONTROLLER_H

#include "../../core/Types.h"
#include "../../core/IFileSystemService.h"
#include "../../core/IMetadataService.h"
#include "../model/MediaLibraryModel.h"
#include "../model/MediaFileMetadata.h"

#include <memory>
#include <mutex>
#include <functional>
#include <atomic>
#include <thread>

/**
 * @file LibraryController.h
 * @brief Controller for media library management (MVC Controller Layer).
 *
 * Responsibilities:
 * - [FBS-01] Auto-detect USB/mount points and trigger scanning
 * - [FBS-02] Recursively scan directories for media files
 * - [MM-01]  Extract metadata from discovered files
 * - Populate and update the MediaLibraryModel
 */

namespace App {

/**
 * @brief Callback for scan progress reporting.
 * @param current  Number of files processed so far.
 * @param total    Estimated total file count.
 * @param fileName Name of the file currently being processed.
 */
using ScanProgressCallback = std::function<void(int current, int total, const std::string& fileName)>;

/**
 * @brief Callback invoked when a directory scan completes.
 * @param result The scan result from the file system service.
 */
using ScanCompleteCallback = std::function<void(const Core::ScanResult& result)>;

/**
 * @brief Callback invoked when a preview scan completes.
 * @param result The list of songs as model entities.
 */
using PreviewScanCompleteCallback = std::function<void(const std::vector<MediaFileMetadata>&)>;

/**
 * @brief Controller for library operations.
 */
class LibraryController {
public:
    /**
     * @brief Constructor with dependency injection.
     * @param model           The media library model (data store).
     * @param fileService     File system service interface.
     * @param metadataService Metadata extraction service interface.
     */
    LibraryController(
        std::shared_ptr<MediaLibraryModel> model,
        std::shared_ptr<Core::IFileSystemService> fileService,
        std::shared_ptr<Core::IMetadataService> metadataService);
    ~LibraryController();

    // Non-copyable
    LibraryController(const LibraryController&) = delete;
    LibraryController& operator=(const LibraryController&) = delete;

    std::shared_ptr<MediaLibraryModel> getModel() const { return model_; }

    // ========================================================================
    // SCANNING [FBS-01, FBS-02]
    // ========================================================================

    /**
     * @brief Scan a directory and populate the model.
     * @param directoryPath Path to the directory.
     * @param recursive     If true, scan subdirectories recursively.
     * @return The scan result (service-layer DTO).
     */
    Core::ScanResult scanDirectory(const std::string& directoryPath, 
                                   bool recursive = true);

    /**
     * @brief Scan a directory asynchronously on a background thread.
     * @param directoryPath Path to the directory.
     * @param recursive     If true, scan subdirectories recursively.
     */
    void scanDirectoryAsync(const std::string& directoryPath, 
                            bool recursive = true);

    /**
     * @brief Cancel an in-progress scan.
     */
    void cancelScan();

    /**
     * @brief Check whether a scan is currently in progress.
     * @return true if scanning.
     */
    bool isScanning() const;

    /**
     * @brief Get the current scan progress.
     * @return Progress value between 0.0 and 1.0.
     */
    float getScanProgress() const;

    /**
     * @brief Scan a directory without saving results to the model (for preview/USB browsing).
     * @param directoryPath Path to the directory.
     * @param useCache      If true, return cached results when available.
     * @return A vector of MediaFileMetadata entities.
     */
    std::vector<MediaFileMetadata> scanDirectoryForPreview(const std::string& directoryPath, bool useCache = false);

    /**
     * @brief Scan a directory for preview asynchronously.
     * @param directoryPath Path to the directory.
     * @param callback      Callback invoked with the scan results.
     * @param useCache      If true, return cached results when available.
     */
    void scanDirectoryForPreviewAsync(const std::string& directoryPath, 
                                      PreviewScanCompleteCallback callback,
                                      bool useCache = false);

    /**
     * @brief Clear the preview cache for a specific directory.
     * @param directoryPath The directory path whose cache to clear.
     */
    void clearPreviewCache(const std::string& directoryPath);

    // ========================================================================
    // METADATA [MM-01]
    // ========================================================================

    /**
     * @brief Extract and update metadata for all songs in the model (background).
     */
    void extractAllMetadata();

    /**
     * @brief Extract metadata for a single file.
     * @param filePath Absolute path to the media file.
     * @return The extracted metadata.
     */
    Core::MediaMetadata extractMetadata(const std::string& filePath);

    // ========================================================================
    // DATA ACCESS (Proxy to Model — returns model entities)
    // ========================================================================

    /**
     * @brief Get all songs from the model (const reference, no copy).
     */
    const std::vector<MediaFileMetadata>& getAllSongs() const;

    /**
     * @brief Get the number of songs in the library.
     */
    size_t getSongCount() const;

    /**
     * @brief Search for songs matching a keyword.
     * @param keyword Search term (matched against title, artist, album).
     */
    std::vector<MediaFileMetadata> search(const std::string& keyword) const;

    /**
     * @brief Get all unique artist names.
     */
    std::vector<std::string> getAllArtists() const;

    /**
     * @brief Get all unique album names.
     */
    std::vector<std::string> getAllAlbums() const;

    /**
     * @brief Get all unique genre names.
     */
    std::vector<std::string> getAllGenres() const;

    /**
     * @brief Get songs by a specific artist.
     */
    std::vector<MediaFileMetadata> getSongsByArtist(const std::string& artist) const;

    /**
     * @brief Get songs in a specific album.
     */
    std::vector<MediaFileMetadata> getSongsByAlbum(const std::string& album) const;

    /**
     * @brief Get songs within a specific folder.
     */
    std::vector<MediaFileMetadata> getSongsByFolder(const std::string& folderPath) const;

    /**
     * @brief Get songs filtered by media type (Audio/Video).
     */
    std::vector<MediaFileMetadata> getSongsByType(Core::MediaType type) const;

    // ========================================================================
    // LIBRARY MANAGEMENT
    // ========================================================================

    /**
     * @brief Clear the entire library.
     */
    void clearLibrary();

    /**
     * @brief Refresh the library by re-scanning the last scanned directory.
     */
    void refreshLibrary();

    /**
     * @brief Get the path of the last scanned directory.
     */
    std::string getLastScannedDirectory() const;

    /**
     * @brief List subdirectories of a parent directory (without scanning contents).
     * @param parentPath Path to the parent directory.
     * @return A vector of subdirectory paths.
     */
    std::vector<std::string> getSubDirectories(const std::string& parentPath) const;

    // ========================================================================
    // CALLBACKS
    // ========================================================================

    /**
     * @brief Register a callback for scan progress updates.
     */
    void setOnScanProgress(ScanProgressCallback callback);

    /**
     * @brief Register a callback for scan completion.
     */
    void setOnScanComplete(ScanCompleteCallback callback);
private:
    std::shared_ptr<MediaLibraryModel> model_;
    std::shared_ptr<Core::IFileSystemService> fileService_;
    std::shared_ptr<Core::IMetadataService> metadataService_;

    std::string lastScannedDir_;
    std::atomic<bool> scanning_;
    std::atomic<bool> cancelRequested_;
    std::atomic<float> scanProgress_;

    std::thread scanThread_;
    std::thread previewScanThread_;
    std::thread metadataThread_;
    mutable std::mutex mutex_;

    // Cache for preview scans (USB)
    std::map<std::string, std::vector<MediaFileMetadata>> previewCache_;

    ScanProgressCallback onScanProgress_;
    ScanCompleteCallback onScanComplete_;

    /**
     * @brief Worker function for asynchronous directory scanning.
     */
    void scanWorker(const std::string& directoryPath, bool recursive);
    
    /**
     * @brief Flag to request metadata extraction stop.
     */
    std::atomic<bool> metadataStopRequested_{false};
};

} // namespace App

#endif // LIBRARY_CONTROLLER_H
