#include "include/app/controller/SystemController.h"
#include "include/app/controller/LibraryController.h"
#include "include/utils/Logger.h"
#include "include/core/Constants.h"

#include <fstream>
#include <sstream>

namespace App {

SystemController::SystemController(std::shared_ptr<LibraryController> libraryController,
                                   std::shared_ptr<Core::IFileSystemService> fileSystemService)
    : libraryController_(std::move(libraryController))
    , fileSystemService_(std::move(fileSystemService))
{
    loadPlaybackStatesFromFile();
    Logger::getInstance().log(Logger::Level::INFO, "SystemController created");
}

SystemController::~SystemController() {
    savePlaybackStatesToFile();
    Logger::getInstance().log(Logger::Level::INFO, "SystemController destroyed");
}

// ============================================================================
// FOLDER BROWSING (from BrowserController)
// ============================================================================

// ============================================================================
// FOLDER BROWSING (from BrowserController)
// ============================================================================

/**
 * @brief Set the current root folder for browsing.
 * 
 * Updates the current root path and triggers a recursive scan of the directory
 * via the LibraryController to populate the media library.
 * 
 * @param path The absolute path to the folder.
 * @return List of subdirectories within the folder.
 */
std::vector<std::string> SystemController::setRootFolder(const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    currentRootPath_ = path;
    currentSelectedFolderPath_ = path;
    
    if (libraryController_) {
        currentSubDirectories_ = libraryController_->getSubDirectories(path);
        Logger::getInstance().log(Logger::Level::DEBUG, 
            "Subdirectories found: " + std::to_string(currentSubDirectories_.size()));
    
        Logger::getInstance().log(Logger::Level::DEBUG, "Triggering Recursive Scan for: " + path);
        libraryController_->scanDirectoryAsync(path, true); 
    } else {
        currentSubDirectories_.clear();
    }
    
    return currentSubDirectories_;
}

void SystemController::selectSubFolder(const std::string& path) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        currentSelectedFolderPath_ = path;
    }

    if (libraryController_) {
        libraryController_->scanDirectoryAsync(path, true);
    }
}

std::string SystemController::getCurrentRootPath() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return currentRootPath_;
}

std::string SystemController::getSelectedFolderPath() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return currentSelectedFolderPath_;
}

std::vector<std::string> SystemController::getCurrentSubDirectories() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return currentSubDirectories_;
}

void SystemController::refreshCurrentFolder() {
    std::string path = getSelectedFolderPath();
    if (!path.empty() && libraryController_) {
        libraryController_->scanDirectoryAsync(path, true);
    }
}

// ============================================================================
// SOURCE MANAGEMENT (from SourceManager)
// ============================================================================

void SystemController::addSource(const Core::MediaSource& source) {
    std::lock_guard<std::mutex> lock(mutex_);
    sources_[source.id] = source;
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Source added: " + source.displayName + " (" + source.id + ")");
}

void SystemController::removeSource(const std::string& sourceId) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = sources_.find(sourceId);
    if (it != sources_.end()) {
        Logger::getInstance().log(Logger::Level::DEBUG, 
            "Source removed: " + it->second.displayName);
        sources_.erase(it);
    }
}

std::vector<Core::MediaSource> SystemController::getAllSources() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Core::MediaSource> result;
    for (const auto& [id, source] : sources_) {
        result.push_back(source);
    }
    return result;
}

Core::MediaSource SystemController::getSourceById(const std::string& sourceId) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = sources_.find(sourceId);
    if (it != sources_.end()) {
        return it->second;
    }
    return Core::MediaSource{};
}

bool SystemController::hasSource(const std::string& sourceId) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return sources_.find(sourceId) != sources_.end();
}

Core::MediaSource SystemController::getCurrentSource() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return currentSource_;
}

/**
 * @brief Switch the active media source.
 * 
 * Updates the current source and notifies listeners via callback.
 * 
 * @param sourceId The ID of the source to switch to.
 * @return true if switch was successful, false if source not found.
 */
bool SystemController::switchToSource(const std::string& sourceId) {
    Core::MediaSource newSource;
    SourceChangedCallback callback;
    
    {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto it = sources_.find(sourceId);
        if (it == sources_.end()) {
            Logger::getInstance().log(Logger::Level::WARNING, 
                "Cannot switch to unknown source: " + sourceId);
            return false;
        }
        
        if (!currentSource_.id.empty()) {
            previousSource_ = currentSource_;
        }
        
        newSource = it->second;
        currentSource_ = newSource;
        callback = onSourceChanged_;
    }
    
    Logger::getInstance().log(Logger::Level::INFO, 
        "Switched to source: " + newSource.displayName);
    
    if (callback) {
        callback(newSource);
    }
    
    return true;
}

void SystemController::setCurrentSource(const Core::MediaSource& source) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (!currentSource_.id.empty()) {
        previousSource_ = currentSource_;
    }
    
    currentSource_ = source;
    
    if (sources_.find(source.id) == sources_.end()) {
        sources_[source.id] = source;
    }
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Current source set to: " + source.displayName);
}

Core::MediaSource SystemController::getPreviousSource() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return previousSource_;
}

// ============================================================================
// PLAYBACK STATE PERSISTENCE (from SourceManager)
// ============================================================================

void SystemController::savePlaybackState(const std::string& songPath, int positionSeconds) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (currentSource_.id.empty()) {
        return;
    }
    
    Core::FolderPlaybackState state;
    state.folderPath = currentSource_.id;
    state.songFilePath = songPath;
    state.positionSeconds = positionSeconds;
    state.savedAt = std::chrono::system_clock::now();
    
    playbackStates_[currentSource_.id] = state;
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Saved playback state for " + currentSource_.displayName + 
        ": " + songPath + " @ " + std::to_string(positionSeconds) + "s");
}

Core::FolderPlaybackState SystemController::getPlaybackState(const std::string& sourceId) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = playbackStates_.find(sourceId);
    if (it != playbackStates_.end()) {
        if (!it->second.isExpired()) {
            return it->second;
        }
    }
    
    return Core::FolderPlaybackState{};
}

void SystemController::clearPlaybackState(const std::string& sourceId) {
    std::lock_guard<std::mutex> lock(mutex_);
    playbackStates_.erase(sourceId);
}

// ============================================================================
// USB HANDLING
// ============================================================================

/**
 * @brief Load a USB storage device as a media source.
 * 
 * Creates a MediaSource entry, sets it as current, and scans the mount path.
 * 
 * @param usb The USB storage device information.
 */
void SystemController::loadUSBSource(const Core::USBStorageSource& usb) {
    if (!fileSystemService_) return;

    Logger::getInstance().log(Logger::Level::INFO, "Loading USB Source: " + usb.name);

    // Set source
    Core::MediaSource source;
    source.id = usb.mountPath;
    source.path = usb.mountPath;
    source.displayName = usb.name;
    source.type = Core::SourceType::USB_DEVICE;
    
    setCurrentSource(source);
    
    // Set Root Folder & Scan
    setRootFolder(usb.mountPath);
}

std::vector<Core::USBStorageSource> SystemController::getConnectedUSBDevices() const {
    if (fileSystemService_) {
        return fileSystemService_->getConnectedUSBDevices();
    }
    return {};
}

// ============================================================================
// CALLBACKS
// ============================================================================

void SystemController::setOnSourceChanged(SourceChangedCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onSourceChanged_ = std::move(callback);
}

// ============================================================================
// PRIVATE
// ============================================================================

void SystemController::savePlaybackStatesToFile() {
    try {
        std::string filePath = Config::DATA_DIRECTORY + "playback_states.txt";
        std::ofstream file(filePath);
        
        if (file.is_open()) {
            for (const auto& [id, state] : playbackStates_) {
                if (!state.isExpired()) {
                    file << id << "|" << state.songFilePath << "|" 
                         << state.positionSeconds << "\n";
                }
            }
            Logger::getInstance().log(Logger::Level::DEBUG, 
                "Saved playback states: " + std::to_string(playbackStates_.size()));
        }
    } catch (const std::exception& e) {
        Logger::getInstance().log(Logger::Level::WARNING, 
            "Failed to save playback states: " + std::string(e.what()));
    }
}

void SystemController::loadPlaybackStatesFromFile() {
    try {
        std::string filePath = Config::DATA_DIRECTORY + "playback_states.txt";
        std::ifstream file(filePath);
        
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                if (line.empty()) continue;
                
                std::istringstream ss(line);
                std::string id, songPath;
                int position;
                
                std::getline(ss, id, '|');
                std::getline(ss, songPath, '|');
                ss >> position;
                
                if (!id.empty() && !songPath.empty()) {
                    Core::FolderPlaybackState state;
                    state.folderPath = id;
                    state.songFilePath = songPath;
                    state.positionSeconds = position;
                    state.savedAt = std::chrono::system_clock::now();
                    
                    playbackStates_[id] = state;
                }
            }
            Logger::getInstance().log(Logger::Level::DEBUG, 
                "Loaded playback states: " + std::to_string(playbackStates_.size()));
        }
    } catch (const std::exception& e) {
        Logger::getInstance().log(Logger::Level::WARNING, 
            "Failed to load playback states: " + std::string(e.what()));
    }
}

} // namespace App
