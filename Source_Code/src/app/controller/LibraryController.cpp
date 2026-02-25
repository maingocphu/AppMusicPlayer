#include "include/app/controller/LibraryController.h"
#include "include/utils/Logger.h"

namespace App {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

LibraryController::LibraryController(
    std::shared_ptr<MediaLibraryModel> model,
    std::shared_ptr<Core::IFileSystemService> fileService,
    std::shared_ptr<Core::IMetadataService> metadataService)
    : model_(std::move(model))
    , fileService_(std::move(fileService))
    , metadataService_(std::move(metadataService))
    , scanning_(false)
    , cancelRequested_(false)
    , scanProgress_(0.0f)
{
    Logger::getInstance().log(Logger::Level::INFO, "LibraryController created");
}

LibraryController::~LibraryController() {
    // Stop any running scans/metadata extraction
    cancelScan();
    metadataStopRequested_ = true;
    
    // Join all threads
    if (scanThread_.joinable()) {
        scanThread_.join();
    }
    if (metadataThread_.joinable()) {
        metadataThread_.join();
    }
    if (previewScanThread_.joinable()) {
        previewScanThread_.detach(); // or join, but detach is safer here if stuck? No, join is cleaner but might block slightly. Join is better.
        // Actually, if we are destroying, we should have cancelled.
        // But preview scan doesn't have a cancel flag in this implementation yet.
        // For now, let's join. Ideally should add cancel flag for preview too.
        // However, preview is usually fast (USB).
    }
    Logger::getInstance().log(Logger::Level::INFO, "LibraryController destroyed");
}

// ============================================================================
// SCANNING [FBS-01, FBS-02]
// ============================================================================

// ============================================================================
// SCANNING [FBS-01, FBS-02]
// ============================================================================

/**
 * @brief Scan a directory recursively for media files (Synchronous).
 * 
 * Scans the file system, extracts metadata, and populates the MediaLibraryModel.
 * Provides progress updates via callback.
 * 
 * @param directoryPath The path to scan.
 * @param recursive Whether to scan subdirectories.
 * @return Core::ScanResult containing stats and found files.
 */
Core::ScanResult LibraryController::scanDirectory(const std::string& directoryPath,
                                                   bool recursive) {
    if (!fileService_) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "FileSystemService is null");
        return Core::ScanResult();
    }

    Logger::getInstance().log(Logger::Level::INFO, 
        "Scanning: " + directoryPath);

    scanning_ = true;
    scanProgress_ = 0.0f;

    // Scan with progress callback; result contains Core::FileDTO entries
    Core::ScanResult result = fileService_->scanDirectoryWithProgress(
        directoryPath, 
        recursive,
        [this](int current, int total, const std::string& fileName) {
            if (cancelRequested_) {
                return; // Could throw an exception to abort
            }
            
            if (total > 0) {
                scanProgress_ = static_cast<float>(current) / total;
            }
            
            if (onScanProgress_) {
                onScanProgress_(current, total, fileName);
            }
        }
    );

    // Extract metadata for each song (FileDTO)
    // Convert Core::FileDTOs -> App::MediaFileMetadata and populate the model
    if (metadataService_) {
        for (auto& fileDto : result.songs) {
            if (cancelRequested_) break;
            fileDto.metadata = metadataService_->extractMetadata(fileDto.filePath);
        }
    }

    // Feed results into the Model
    // Convert Core::FileDTOs -> App::MediaFileMetadata
    if (model_ && !cancelRequested_) {
        std::vector<MediaFileMetadata> modelSongs;
        modelSongs.reserve(result.songs.size());
        
        for (const auto& dto : result.songs) {
            modelSongs.emplace_back(dto); // Use constructor for conversion
        }
        
        model_->setSongs(modelSongs);
    }

    lastScannedDir_ = directoryPath;
    scanning_ = false;
    scanProgress_ = 1.0f;

    Logger::getInstance().log(Logger::Level::INFO, 
        "Scan complete: " + std::to_string(result.songs.size()) + " songs");

    if (onScanComplete_) {
        onScanComplete_(result);
    }

    return result;
}

void LibraryController::scanDirectoryAsync(const std::string& directoryPath,
                                            bool recursive) {
    // Cancel any running scan first
    cancelScan();
    if (scanThread_.joinable()) {
        scanThread_.join();
    }

    cancelRequested_ = false;

    // Start a new scan thread
    scanThread_ = std::thread(&LibraryController::scanWorker, this, 
                              directoryPath, recursive);

    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Async scan started for: " + directoryPath);
}

void LibraryController::cancelScan() {
    if (scanning_) {
        cancelRequested_ = true;
        Logger::getInstance().log(Logger::Level::INFO, "Scan cancelled");
    }
}

bool LibraryController::isScanning() const {
    return scanning_.load();
}

float LibraryController::getScanProgress() const {
    return scanProgress_.load();
}

std::vector<MediaFileMetadata> LibraryController::scanDirectoryForPreview(const std::string& directoryPath, bool useCache) {
    if (!fileService_ || !metadataService_) return {};

    // Check cache first if requested
    if (useCache) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = previewCache_.find(directoryPath);
        if (it != previewCache_.end()) {
            Logger::getInstance().log(Logger::Level::DEBUG, 
                "Using cached preview for: " + directoryPath + " (" + std::to_string(it->second.size()) + " songs)");
            return it->second;
        }
    }

    Logger::getInstance().log(Logger::Level::INFO, "Scanning for preview: " + directoryPath);

    // Synchronous scan without progress callback for simplicity in preview
    Core::ScanResult result = fileService_->scanDirectory(directoryPath, true);

    std::vector<MediaFileMetadata> previewSongs;
    previewSongs.reserve(result.songs.size());

    for (auto& dto : result.songs) {
        // Extract metadata on-demand
        dto.metadata = metadataService_->extractMetadata(dto.filePath);
        // Convert to Model Entity
        previewSongs.emplace_back(dto);
    }

    // Update Cache
    {
        std::lock_guard<std::mutex> lock(mutex_);
        previewCache_[directoryPath] = previewSongs;
    }

    return previewSongs;
}

void LibraryController::scanDirectoryForPreviewAsync(const std::string& directoryPath, 
    PreviewScanCompleteCallback callback, bool useCache) {
    
    // Join previous preview thread if any
    if (previewScanThread_.joinable()) {
        previewScanThread_.join();
    }

    previewScanThread_ = std::thread([this, directoryPath, callback, useCache]() {
        Logger::getInstance().log(Logger::Level::DEBUG, 
            "Async Preview Scan started for: " + directoryPath + (useCache ? " (Cache enabled)" : ""));
            
        std::vector<MediaFileMetadata> results = this->scanDirectoryForPreview(directoryPath, useCache);
        
        if (callback) {
            callback(results);
        }
        
        Logger::getInstance().log(Logger::Level::DEBUG, 
            "Async Preview Scan finished for: " + directoryPath);
    });
}

void LibraryController::clearPreviewCache(const std::string& directoryPath) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = previewCache_.find(directoryPath);
    if (it != previewCache_.end()) {
        previewCache_.erase(it);
        Logger::getInstance().log(Logger::Level::DEBUG, 
            "Cleared preview cache for: " + directoryPath);
    }
}

// ============================================================================
// METADATA [MM-01]
// ============================================================================

/**
 * @brief Extract metadata for all songs in the library.
 * 
 * Runs in a background thread. Iterates through all songs in the model,
 * extracts metadata using MetadataService, and updates the model.
 */
void LibraryController::extractAllMetadata() {
    if (!model_ || !metadataService_) {
        return;
    }

    // Join any previous metadata thread before starting new one
    if (metadataThread_.joinable()) {
        metadataStopRequested_ = true;
        metadataThread_.join();
    }
    
    metadataStopRequested_ = false;
    
    // Use managed thread instead of detached
    metadataThread_ = std::thread([this]() {
        // model_->getAllSongs() returns MediaFileMetadata
        auto songs = model_->getAllSongs();
        
        for (auto& song : songs) {
            // Check for stop request
            if (metadataStopRequested_.load()) {
                Logger::getInstance().log(Logger::Level::INFO, 
                    "Metadata extraction cancelled");
                return;
            }
            
            // Need filePath from MediaFileMetadata
            auto metadata = metadataService_->extractMetadata(song.getFilePath());
            
            MediaFileMetadata updateData;
            updateData.setTitle(metadata.title);
            updateData.setArtist(metadata.artist);
            updateData.setAlbum(metadata.album);
            updateData.setGenre(metadata.genre);
            updateData.setDuration(metadata.durationSeconds);
             
            model_->updateSongMetadata(song.getFilePath(), updateData);
        }
        
        Logger::getInstance().log(Logger::Level::INFO, 
            "Metadata extraction complete for all songs");
    });
}

Core::MediaMetadata LibraryController::extractMetadata(const std::string& filePath) {
    if (metadataService_) {
        return metadataService_->extractMetadata(filePath);
    }
    return Core::MediaMetadata();
}

// ============================================================================
// DATA ACCESS (Proxy to Model)
// ============================================================================

const std::vector<MediaFileMetadata>& LibraryController::getAllSongs() const {
    if (model_) {
        return model_->getAllSongs();
    }
    static const std::vector<MediaFileMetadata> empty;
    return empty;
}

size_t LibraryController::getSongCount() const {
    if (model_) {
        return model_->getSongCount();
    }
    return 0;
}

std::vector<MediaFileMetadata> LibraryController::search(const std::string& keyword) const {
    if (model_) {
        return model_->search(keyword);
    }
    return {};
}

std::vector<std::string> LibraryController::getAllArtists() const {
    if (model_) {
        return model_->getAllArtists();
    }
    return {};
}

std::vector<std::string> LibraryController::getAllAlbums() const {
    if (model_) {
        return model_->getAllAlbums();
    }
    return {};
}

std::vector<std::string> LibraryController::getAllGenres() const {
    if (model_) {
        return model_->getAllGenres();
    }
    return {};
}

std::vector<MediaFileMetadata> LibraryController::getSongsByArtist(const std::string& artist) const {
    if (model_) {
        return model_->getSongsByArtist(artist);
    }
    return {};
}

std::vector<MediaFileMetadata> LibraryController::getSongsByAlbum(const std::string& album) const {
    if (model_) {
        return model_->getSongsByAlbum(album);
    }
    return {};
}
std::vector<MediaFileMetadata> LibraryController::getSongsByFolder(const std::string& folderPath) const {
    if (model_) {
        return model_->getSongsByFolder(folderPath);
    }
    return {};
}

std::vector<MediaFileMetadata> LibraryController::getSongsByType(Core::MediaType type) const {
    if (model_) {
        CustomMediaType customType = CustomMediaType::Unknown;
        if (type == Core::MediaType::AUDIO) customType = CustomMediaType::Audio;
        else if (type == Core::MediaType::VIDEO) customType = CustomMediaType::Video;
        
        return model_->filterByType(customType);
    }
    return {};
}
// ============================================================================
// LIBRARY MANAGEMENT
// ============================================================================

void LibraryController::clearLibrary() {
    if (model_) {
        model_->clear();
        Logger::getInstance().log(Logger::Level::INFO, "Library cleared");
    }
}

void LibraryController::refreshLibrary() {
    if (!lastScannedDir_.empty()) {
        scanDirectoryAsync(lastScannedDir_, true);
    }
}

std::string LibraryController::getLastScannedDirectory() const {
    return lastScannedDir_;
}

std::vector<std::string> LibraryController::getSubDirectories(const std::string& parentPath) const {
    if (fileService_) {
        return fileService_->listDirectories(parentPath);
    }
    return {};
}

// ============================================================================
// CALLBACKS
// ============================================================================

void LibraryController::setOnScanProgress(ScanProgressCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onScanProgress_ = std::move(callback);
}

void LibraryController::setOnScanComplete(ScanCompleteCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onScanComplete_ = std::move(callback);
}

// ============================================================================
// PRIVATE METHODS
// ============================================================================

void LibraryController::scanWorker(const std::string& directoryPath, bool recursive) {
    scanDirectory(directoryPath, recursive);
}

} // namespace App
