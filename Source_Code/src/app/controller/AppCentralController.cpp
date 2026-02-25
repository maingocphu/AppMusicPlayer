#include "include/app/controller/AppCentralController.h"

// Include concrete Service implementations (DI - moved from header)
#include "include/service/io/FileSystemService.h"
#include "include/service/io/TaglibMetadata.h"
#include "include/service/io/UARTSerialManager.h"
#include "include/service/multimedia/AudioEngine.h"
#include "include/service/multimedia/TextureService.h"
#include "include/service/multimedia/OpenGLVideoRenderer.h"
#include "include/service/core/PlaylistManager.h"
#include "include/service/core/PersistenceService.h"

#include "include/core/Constants.h"
#include "include/utils/Logger.h"

#include <iostream>

namespace App {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

// Static factory method - creates controller with all real dependencies
std::shared_ptr<AppCentralController> AppCentralController::create() {
    auto controller = std::make_shared<AppCentralController>();
    return controller;
}

// Default constructor — for production use
AppCentralController::AppCentralController() 
    : currentViewMode_(Core::ViewMode::LIBRARY)
    , selectedPlaylistId_(-1)
    , autoPlayAfterScan_(false) {
    Logger::getInstance().log(Logger::Level::INFO, "AppCentralController created (default)");
}

// DI constructor — for testing with mock services
AppCentralController::AppCentralController(
    std::shared_ptr<Core::IFileSystemService> fileSystemService,
    std::shared_ptr<Core::IMetadataService> metadataService,
    std::shared_ptr<Core::IMediaPlayerService> audioEngine)
    : currentViewMode_(Core::ViewMode::LIBRARY)
    , selectedPlaylistId_(-1)
    , autoPlayAfterScan_(false) {
    
    // Store as interface types (no cast needed)
    fileSystemService_ = fileSystemService;
    metadataService_ = metadataService;
    audioEngine_ = audioEngine;
    
    Logger::getInstance().log(Logger::Level::INFO, "AppCentralController created (with DI)");
}

AppCentralController::~AppCentralController() {
    shutdown();
    Logger::getInstance().log(Logger::Level::INFO, "AppCentralController destroyed");
}

// ============================================================================
// USB & SOURCE
// ============================================================================

/**
 * @brief Initialize a USB source.
 * @param usb The USB storage device to load.
 */
void AppCentralController::loadUSBSource(const Core::USBStorageSource& usb) {
    if (systemController_) {
        systemController_->loadUSBSource(usb);
    }
}

/**
 * @brief Get a list of currently connected USB devices.
 * @return Vector of USBStorageSource objects.
 */
std::vector<Core::USBStorageSource> AppCentralController::getConnectedUSBDevices() const {
    if (fileSystemService_) {
        return fileSystemService_->getConnectedUSBDevices();
    }
    return {};
}

/**
 * @brief Register a callback for UI notifications.
 * @param callback Function to call for notifications (message, action, callback).
 */
void AppCentralController::setNotificationCallback(NotificationCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onNotification_ = std::move(callback);
}

// ============================================================================
// PRIVATE - HELPERS
// ============================================================================

/**
 * @brief Handle USB connection event.
 * 
 * Shows a notification to the user prompting to switch to the USB view.
 * 
 * @param usb The connected USB device.
 */
void AppCentralController::onUSBConnected(const Core::USBStorageSource& usb) {
    Logger::getInstance().log(Logger::Level::INFO, "Controller received USB Connect: " + usb.name);
    
    if (onNotification_) {
        // Show notification with action to switch to USB browser
        std::string msg = "USB device detected: " + usb.name + ".";
        
        auto onAction = [this]() {
            // Switch to USB_BROWSER view mode
            this->setViewMode(Core::ViewMode::USB_BROWSER);
        };
        
        onNotification_(msg, "Switch to USB", onAction);
    }
    
    if (onViewUpdate_) {
        onViewUpdate_();
    }
}

/**
 * @brief Handle USB disconnection event.
 * 
 * Stops playback if the song was on the removed USB.
 * Reverts to the default music directory if necessary.
 * 
 * @param usbId ID (mount path) of the disconnected USB.
 */
void AppCentralController::onUSBDisconnected(const std::string& usbId) {
    Logger::getInstance().log(Logger::Level::INFO, "Controller received USB Disconnect: " + usbId);
    
    if (systemController_) {
        auto currentSource = systemController_->getCurrentSource();
        if (currentSource.id == usbId) {
            if (playbackController_) {
                auto state = playbackController_->getState();
                if (state.hasSong() && !state.getCurrentSong().filePath.empty()) {
                     systemController_->savePlaybackState(state.getCurrentSong().filePath, state.getCurrentPositionSeconds());
                }
                playbackController_->stop();
            }
            
            auto prev = systemController_->getPreviousSource();
            if (!prev.id.empty() && prev.id != usbId) {
                systemController_->switchToSource(prev.id);
                systemController_->setRootFolder(prev.path.empty() ? Config::DEFAULT_MUSIC_DIR : prev.path);
                systemController_->refreshCurrentFolder();
            } else {
                systemController_->setRootFolder(Config::DEFAULT_MUSIC_DIR);
            }
            
            if (onNotification_) {
                onNotification_("USB device disconnected.", "", nullptr);
            }
        } else {
            systemController_->removeSource(usbId);
        }
        
        // Clear the preview cache for this USB device to ensure a fresh scan on reconnect
        if (libraryController_) {
            libraryController_->clearPreviewCache(usbId); // usbId is the mount path for USB
        }
    }
    
    if (onViewUpdate_) {
        onViewUpdate_();
    }
}

/**
 * @brief Handle scan completion event.
 * 
 * Auto-plays the first song if this was an auto-scan.
 * 
 * @param result The result of the file scan.
 */
void AppCentralController::onScanComplete(const Core::ScanResult& result) {
    Logger::getInstance().log(Logger::Level::INFO, 
                              "Scan complete. Songs: " + std::to_string(result.songs.size()));
    
    if (autoPlayAfterScan_) {
        autoPlayAfterScan_ = false;
        if (!result.songs.empty()) {
             Logger::getInstance().log(Logger::Level::INFO, "Auto-playing first song from USB");
             if (playbackController_) {
                 playbackController_->playSong(result.songs[0]);
             }
        }
    }

    if (onViewUpdate_) {
        onViewUpdate_();
    }
}

/**
 * @brief Handle generic hardware event (debug/logging).
 * @param event Description of the event.
 */
void AppCentralController::onHardwareEvent(const std::string& event) {
    Logger::getInstance().log(Logger::Level::DEBUG, "HW Event: " + event);
}

// ============================================================================
// APPLICATION LIFECYCLE
// ============================================================================

/**
 * @brief Initialize the application.
 * 
 * Initializes all services, models, and controllers in the correct order.
 * Restores previous application state (settings, playback, etc.).
 * 
 * @return true if initialization was successful.
 */
bool AppCentralController::initialize() {
    Logger::getInstance().log(Logger::Level::INFO, 
        "=== Initializing Application ===");

    if (!initializeServices()) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Failed to initialize services");
        return false;
    }

    if (!initializeModels()) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Failed to initialize models");
        return false;
    }

    if (!initializeControllers()) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Failed to initialize controllers");
        return false;
    }

    connectCallbacks();
    restoreState();

    Logger::getInstance().log(Logger::Level::INFO, 
        "=== Application Initialized Successfully ===");

    return true;
}

void AppCentralController::shutdown() {
    Logger::getInstance().log(Logger::Level::INFO, 
        "=== Shutting Down Application ===");

    saveState();

    if (fileSystemService_) {
        fileSystemService_->stopUSBMonitoring();
    }

    if (hardwareController_) {
        hardwareController_->shutdown();
    }

    if (playbackController_) {
        playbackController_->shutdown();
    }

    Logger::getInstance().log(Logger::Level::INFO, 
        "=== Application Shutdown Complete ===");
}

void AppCentralController::saveState() {
    if (!persistenceService_) return;

    std::lock_guard<std::mutex> lock(mutex_);

    if (playbackController_) {
        auto state = playbackController_->getState();
        currentSettings_.lastVolume = state.getVolumePercent();
        currentSettings_.lastRepeatMode = state.getRepeatMode();
        currentSettings_.lastShuffleMode = state.getShuffleMode();
        
        if (state.hasSong()) {
            currentSettings_.lastPlayedSongPath = state.getCurrentSong().filePath;
            currentSettings_.lastPlayedPosition = state.getCurrentPositionSeconds();
        }
    }

    if (systemController_) {
        currentSettings_.lastDirectory = systemController_->getCurrentRootPath();
    }

    persistenceService_->saveSettings(currentSettings_);

    Logger::getInstance().log(Logger::Level::INFO, "Application state saved.");
}

void AppCentralController::restoreState() {
    if (!persistenceService_) return;

    std::lock_guard<std::mutex> lock(mutex_);

    currentSettings_ = persistenceService_->loadSettings();
    
    Logger::getInstance().log(Logger::Level::INFO, "Restoring state from: " + currentSettings_.lastDirectory);

    if (playbackController_) {
        playbackController_->setVolume(currentSettings_.lastVolume);
    }

    if (queueController_) {
        queueController_->setRepeatMode(currentSettings_.lastRepeatMode);
        queueController_->setShuffle(currentSettings_.lastShuffleMode == Core::ShuffleMode::ON);
    }

    if (!currentSettings_.lastDirectory.empty() && systemController_) {
        systemController_->setRootFolder(currentSettings_.lastDirectory);
        currentViewMode_ = Core::ViewMode::FOLDER;
    }

    Logger::getInstance().log(Logger::Level::INFO, "Application state restored");
}

// ============================================================================
// CONTROLLER ACCESS
// ============================================================================

std::shared_ptr<PlaybackController> AppCentralController::getPlaybackController() {
    return playbackController_;
}

std::shared_ptr<QueueController> AppCentralController::getQueueController() {
    return queueController_;
}

std::shared_ptr<HistoryManager> AppCentralController::getHistoryManager() {
    return historyManager_;
}

std::shared_ptr<LibraryController> AppCentralController::getLibraryController() {
    return libraryController_;
}

std::shared_ptr<SystemController> AppCentralController::getSystemController() {
    return systemController_;
}

std::shared_ptr<HardwareController> AppCentralController::getHardwareController() {
    return hardwareController_;
}

std::shared_ptr<VideoRenderController> AppCentralController::getVideoController() {
    return videoController_;
}

// ============================================================================
// MODEL ACCESS
// ============================================================================

std::shared_ptr<MediaLibraryModel> AppCentralController::getMediaLibraryModel() {
    return libraryModel_;
}



std::shared_ptr<PlaylistController> AppCentralController::getPlaylistController() const {
    return playlistController_;
}

// ============================================================================
// CONVENIENCE METHODS
// ============================================================================

PlaybackState AppCentralController::getPlaybackState() {
    if (playbackController_) {
        return playbackController_->getState();
    }
    return PlaybackState();
}

void AppCentralController::playSong(const Core::FileDTO& song) {
    if (playbackController_) {
        playbackController_->playSong(song);
    }
    
    bool shouldUpdate = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (currentViewMode_ == Core::ViewMode::HISTORY) {
            shouldUpdate = true;
        }
    }
    
    if (shouldUpdate) {
        notifyViewUpdate();
    }
}

void AppCentralController::playVideo(const Core::FileDTO& song) {
    // Pause audio playback when switching to video
    if (playbackController_) {
        auto state = playbackController_->getState();
        if (state.getState() == Core::PlayerState::PLAYING) {
            playbackController_->pause();
            Logger::getInstance().log(Logger::Level::DEBUG, "Audio paused for video playback");
        }
    }

    if (videoController_) {
        videoController_->playVideo(song);
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        currentViewMode_ = Core::ViewMode::VIDEO_PLAYER;
    }

    notifyViewUpdate();
}

void AppCentralController::playAndMoveToTop(const Core::FileDTO& song) {
    if (queueController_) {
        queueController_->playAndMoveToTop(song);
    }
}

void AppCentralController::playWithRandomizedQueue(const Core::FileDTO& target, const std::vector<Core::FileDTO>& contextSongs) {
    if (!queueController_ || !playbackController_ || contextSongs.empty()) return;

    const size_t MAX_QUEUE_SIZE = 50;  // Total queue size limit
    
    // Build list of songs excluding target
    std::vector<Core::FileDTO> otherSongs;
    otherSongs.reserve(contextSongs.size());
    for (const auto& song : contextSongs) {
        if (song.filePath != target.filePath) {
            otherSongs.push_back(song);
        }
    }

    // Shuffle the other songs
    if (!otherSongs.empty()) {
        unsigned int seed = static_cast<unsigned int>(
            std::chrono::system_clock::now().time_since_epoch().count());
        std::mt19937 g(seed);
        std::shuffle(otherSongs.begin(), otherSongs.end(), g);
    }

    // Build final queue: target first, then up to (MAX_QUEUE_SIZE - 1) random songs
    std::vector<Core::FileDTO> finalQueue;
    finalQueue.reserve(MAX_QUEUE_SIZE);
    finalQueue.push_back(target);  // Target song is always first
    
    size_t songsToAdd = std::min(otherSongs.size(), MAX_QUEUE_SIZE - 1);
    for (size_t i = 0; i < songsToAdd; ++i) {
        finalQueue.push_back(otherSongs[i]);
    }

    playbackController_->stop();
    
    queueController_->setQueue(finalQueue, 0);
    playbackController_->playSong(finalQueue[0]);
    
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "Randomized queue set with " + std::to_string(finalQueue.size()) + " songs (max " + std::to_string(MAX_QUEUE_SIZE) + ")");
}

void AppCentralController::playSongFromLibrary(const Core::FileDTO& song) {
    if (libraryController_) {
        const auto& mediaSongs = libraryController_->getAllSongs();
        std::vector<Core::FileDTO> dtoSongs;
        dtoSongs.reserve(mediaSongs.size());
        for (const auto& s : mediaSongs) {
             dtoSongs.push_back(s.toFileDTO());
        }
        playWithRandomizedQueue(song, dtoSongs);
    } else {
        playAndMoveToTop(song);
    }
}

void AppCentralController::playSongFromPlaylist(const Core::FileDTO& song, int playlistId) {
    if (playlistController_) {
         auto currentPlaylist = playlistController_->getPlaylistById(playlistId);
         if (currentPlaylist.getId() >= 0) {
             // Convert Model Entity -> DTO
             std::vector<Core::FileDTO> dtoSongs;
             auto songs = currentPlaylist.getSongs();
             dtoSongs.reserve(songs.size());
             for (const auto& s : songs) {
                 dtoSongs.push_back(s.toFileDTO());
             }
             playWithRandomizedQueue(song, dtoSongs);
             return;
         }
    }
    // Fallback
    playAndMoveToTop(song);
}

void AppCentralController::playPlaylist(const std::vector<Core::FileDTO>& songs, 
                                         int startIndex) {
    if (queueController_ && playbackController_ && !songs.empty()) {
        queueController_->setQueue(songs, startIndex);
        
        Core::FileDTO firstSong = queueController_->getSongAt(
            queueController_->getCurrentIndex());
        
        if (firstSong.id >= 0 || !firstSong.filePath.empty()) {
            playbackController_->playSong(firstSong);
        }
    }
}

void AppCentralController::scanDirectory(const std::string& directoryPath) {
    if (libraryController_) {
        libraryController_->scanDirectoryAsync(directoryPath, true);
    }
}

void AppCentralController::togglePlayPause() {
    if (playbackController_) {
        playbackController_->togglePlayPause();
    }
}

void AppCentralController::nextSong() {
    if (queueController_ && playbackController_) {
        // [FIX] Retry logic if file fails to load (e.g. unsupported format or corruption)
        const int MAX_RETRIES = 5;
        for (int i = 0; i < MAX_RETRIES; ++i) {
            Core::FileDTO next = queueController_->next();
            // [FIX] Valid song if ID >= 0 OR ID < 0 but has valid path (USB)
            if (next.id < 0 && next.filePath.empty()) {
                 Logger::getInstance().log(Logger::Level::INFO, "End of queue reached");
                 break;
            }

            if (playbackController_->playSong(next)) {
                return; // Success
            }
            
            Logger::getInstance().log(Logger::Level::WARNING, 
                "Failed to play song: " + next.filePath + ", skipping to next... (Attempt " + std::to_string(i+1) + ")");
        }
        
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Failed to play next song after " + std::to_string(MAX_RETRIES) + " retries");
    }
}

void AppCentralController::previousSong() {
    if (playbackController_ && historyManager_ && queueController_) {
        if (!historyManager_->isEmpty()) {
            Core::FileDTO prevSong = historyManager_->pop();
            
            if (prevSong.id >= 0 || !prevSong.filePath.empty()) {
                queueController_->playAndMoveToTop(prevSong);
                return;
            }
        }
        
        playbackController_->seek(0);
    }
}

void AppCentralController::setVolume(int percent) {
    if (playbackController_) {
        playbackController_->setVolume(percent);
    }
}

// ========================================================================
// NAVIGATION & VIEW STATE
// ========================================================================

Core::ViewMode AppCentralController::getViewMode() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return currentViewMode_;
}

void AppCentralController::setViewMode(Core::ViewMode mode) {
    // Stop video if switching away from VIDEO_PLAYER
    if (videoController_ && videoController_->isPlaying() && mode != Core::ViewMode::VIDEO_PLAYER) {
        videoController_->stopVideo();
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        currentViewMode_ = mode;
    }
    notifyViewUpdate();
}

void AppCentralController::switchToLibraryView() {
    if (videoController_ && videoController_->isPlaying()) {
        videoController_->stopVideo();
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        currentViewMode_ = Core::ViewMode::LIBRARY;
    }
    notifyViewUpdate();
}

void AppCentralController::switchToHistoryView() {
    if (videoController_ && videoController_->isPlaying()) {
        videoController_->stopVideo();
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        currentViewMode_ = Core::ViewMode::HISTORY;
    }
    notifyViewUpdate();
}

void AppCentralController::switchToPlaylistView(int playlistId) {
    if (videoController_ && videoController_->isPlaying()) {
        videoController_->stopVideo();
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        currentViewMode_ = Core::ViewMode::PLAYLIST;
        selectedPlaylistId_ = playlistId;
    }
    notifyViewUpdate();
}

void AppCentralController::switchToVideoView() {
    if (videoController_ && videoController_->isPlaying()) {
        videoController_->stopVideo();
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        currentViewMode_ = Core::ViewMode::VIDEO;
    }
    notifyViewUpdate();
}

void AppCentralController::switchToSettingsView() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        currentViewMode_ = Core::ViewMode::SETTINGS;
    }
    notifyViewUpdate();
}

int AppCentralController::getSelectedPlaylistId() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return selectedPlaylistId_;
}

// ========================================================================
// SETTINGS
// ============================================================================

Core::AppSettings AppCentralController::getSettings() {
    std::lock_guard<std::mutex> lock(mutex_);
    return currentSettings_;
}

void AppCentralController::saveSettings(const Core::AppSettings& settings) {
    std::lock_guard<std::mutex> lock(mutex_);
    currentSettings_ = settings;
    
    if (persistenceService_) {
        persistenceService_->saveSettings(settings);
    }
}

// ============================================================================
// CALLBACKS
// ============================================================================

void AppCentralController::setOnViewUpdate(ViewUpdateCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    onViewUpdate_ = std::move(callback);
}

// ============================================================================
// PRIVATE - INITIALIZATION
// ============================================================================

bool AppCentralController::initializeServices() {
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeServices: Starting...");

    // FileSystemService - store concrete for USB methods, expose as interface
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeServices: Creating FileSystemService...");
    auto fileSystemImpl = std::make_shared<Service::FileSystemService>();
    
    // Setup USB callbacks (requires concrete type)
    fileSystemImpl->setOnUSBConnected([this](const Core::USBStorageSource& usb) {
        this->onUSBConnected(usb);
    });
    fileSystemImpl->setOnUSBDisconnected([this](const std::string& usbId) {
        this->onUSBDisconnected(usbId);
    });
    fileSystemImpl->startUSBMonitoring();

    fileSystemService_ = fileSystemImpl;  // Store as interface

    // TaglibMetadata
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeServices: Creating TaglibMetadata...");
    metadataService_ = std::make_shared<Service::TaglibMetadata>();

    // AudioEngine  
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeServices: Creating AudioEngine...");
    audioEngine_ = std::make_shared<Service::AudioEngine>();

    // UARTSerialManager
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeServices: Creating UARTSerialManager...");
    serialManager_ = std::make_shared<Service::UARTSerialManager>();

    // PersistenceService (kept as concrete for PlaylistManager/HistoryManager)
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeServices: Creating PersistenceService...");
    persistenceService_ = std::make_shared<Service::PersistenceService>();
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeServices: Initializing PersistenceService...");
    if (!persistenceService_->initialize(Config::DATA_DIRECTORY)) {
        Logger::getInstance().log(Logger::Level::ERROR, "Failed to initialize PersistenceService");
        return false;
    }

    // PlaylistManager
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeServices: Creating PlaylistManager...");
    playlistManager_ = std::make_shared<Service::PlaylistManager>(std::dynamic_pointer_cast<Service::PersistenceService>(persistenceService_));
    playlistManager_->initialize();

    // TextureService - keep concrete for initialize(), store as interface
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeServices: Creating TextureService...");
    auto textureImpl = std::make_shared<Service::TextureService>();
    if (!textureImpl->initialize()) {
        Logger::getInstance().log(Logger::Level::ERROR, "Failed to initialize TextureService");
        return false;
    }
    textureService_ = textureImpl;  // Store as interface
    
    videoRenderService_ = std::make_shared<Service::OpenGLVideoRenderer>();

    Logger::getInstance().log(Logger::Level::DEBUG, "initializeServices: Done!");
    return true;
}


bool AppCentralController::initializeModels() {
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeModels: Starting...");

    libraryModel_ = std::make_shared<MediaLibraryModel>();

    Logger::getInstance().log(Logger::Level::DEBUG, "initializeModels: Done!");
    return true;
}


bool AppCentralController::initializeControllers() {
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Starting...");

    // HistoryManager
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Creating HistoryManager...");
    historyManager_ = std::make_shared<HistoryManager>(persistenceService_);

    // PlaybackController
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Creating PlaybackController...");
    playbackController_ = std::make_shared<PlaybackController>(audioEngine_, historyManager_);
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Initializing PlaybackController...");
    if (!playbackController_->initialize()) {
        Logger::getInstance().log(Logger::Level::ERROR, "Failed to initialize PlaybackController");
        return false;
    }
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: PlaybackController OK!");

    // QueueController
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Creating QueueController...");
    queueController_ = std::make_shared<QueueController>();

    // LibraryController
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Creating LibraryController...");
    libraryController_ = std::make_shared<LibraryController>(
        libraryModel_, fileSystemService_, metadataService_);

    // SystemController (replaces BrowserController + SourceManager)
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Creating SystemController...");
    systemController_ = std::make_shared<SystemController>(libraryController_, fileSystemService_);

    // PlaylistController [NEW]
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Creating PlaylistController...");
    playlistController_ = std::make_shared<PlaylistController>(playlistManager_, libraryController_);

    // VideoRenderController
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Creating VideoRenderController...");
    videoController_ = std::make_shared<VideoRenderController>(playbackController_);

    // HardwareController
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Creating HardwareController...");
    hardwareController_ = std::make_shared<HardwareController>(
        serialManager_, playbackController_, queueController_);
    
    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Trying to connect hardware...");
    if (hardwareController_->initialize(Config::SERIAL_PORT_PATH, Config::SERIAL_BAUD_RATE)) {
        // Connect Previous callback to use history (same logic as app UI)
        hardwareController_->setOnPreviousSong([this]() {
            previousSong();
        });
        hardwareController_->startListening();
        Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Hardware connected!");
    } else {
        Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Hardware not connected (OK)");
    }

    Logger::getInstance().log(Logger::Level::DEBUG, "initializeControllers: Done!");
    return true;
}


void AppCentralController::connectCallbacks() {
    Logger::getInstance().log(Logger::Level::DEBUG, "Connecting callbacks...");

    if (playbackController_) {
        playbackController_->setOnStateChanged([this](const PlaybackState& state) {
            if (hardwareController_) {
                hardwareController_->updatePlaybackState(
                    state.getState(), state.getCurrentTimeFormatted());
            }
            notifyViewUpdate();
        });

        playbackController_->setOnSongEnded([this]() {
            // [THREAD-SAFETY] Set flag to handle on main thread (via update())
            // Do NOT call queueController_->onSongEnded() directly here as this likely runs on Audio Thread
            songEndedPending_.store(true);
        });
    }

    if (queueController_) {
        queueController_->setOnPlaySong([this](const Core::FileDTO& song) {
            if (playbackController_) {
                playbackController_->playSong(song);
            }
            if (hardwareController_) {
                hardwareController_->updateNowPlaying(song);
            }
        });

        queueController_->addQueueChangedCallback([this]() {
            notifyViewUpdate();
        });

        queueController_->setOnAddToHistory([this](const Core::FileDTO& song) {
            if (historyManager_) {
                historyManager_->push(song);
            }
            
            if (playlistManager_) {
                playlistManager_->addToHistory(song);
                Logger::getInstance().log(Logger::Level::DEBUG, 
                    "Added to history: " + song.getDisplayName());
            }
        });
    }

    if (libraryController_) {
        libraryController_->setOnScanComplete([this](const Core::ScanResult& result) {
            this->onScanComplete(result);
        });
    }

    if (libraryModel_) {
        libraryModel_->setOnLibraryChanged([this]() {
            notifyViewUpdate();
        });
    }

    Logger::getInstance().log(Logger::Level::DEBUG, "Callbacks connected");
}

void AppCentralController::notifyViewUpdate() {
    Logger::getInstance().log(Logger::Level::DEBUG, 
        "notifyViewUpdate called, callback set: " + std::string(onViewUpdate_ ? "YES" : "NO"));
    if (onViewUpdate_) {
        onViewUpdate_();
    }
}

void AppCentralController::update() {
    // Check for pending song end event (from Audio Thread)
    if (songEndedPending_.exchange(false)) {
        Logger::getInstance().log(Logger::Level::DEBUG, "Main Thread: Processing Song Ended Event");
        if (queueController_) {
            queueController_->onSongEnded();
        }
    }
}

std::shared_ptr<Core::ITextureService> AppCentralController::getTextureService() {
    return textureService_;
}

std::shared_ptr<Core::IMetadataService> AppCentralController::getMetadataService() {
    return metadataService_;
}

std::shared_ptr<Core::IVideoRenderService> AppCentralController::getVideoRenderService() {
    return videoRenderService_;
}

} // namespace App

