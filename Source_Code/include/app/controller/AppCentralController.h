#ifndef APP_CENTRAL_CONTROLLER_H
#define APP_CENTRAL_CONTROLLER_H

#include "../../core/Types.h"
#include "../../core/IVideoRenderService.h"
#include "../model/MediaLibraryModel.h"
#include "../model/PlaybackState.h"
#include "playback/PlaybackController.h"
#include "playback/QueueController.h"
#include "playback/HistoryManager.h"
#include "LibraryController.h"
#include "SystemController.h"
#include "HardwareController.h"
#include "VideoRenderController.h"
#include "PlaylistController.h"

// Core interfaces (Dependency Inversion Principle)
#include "../../core/IFileSystemService.h"
#include "../../core/IMetadataService.h"
#include "../../core/IMediaPlayerService.h"
#include "../../core/IVideoRenderService.h"
#include "../../core/ITextureService.h"
#include "../../core/IPersistenceService.h"

// Forward declarations for concrete service implementations (used in .cpp)
namespace Service {
    class FileSystemService;
    class TaglibMetadata;
    class AudioEngine;
    class TextureService;
    class PlaylistManager;
    class UARTSerialManager;
    class PersistenceService;
}

#include <memory>
#include <mutex>
#include <functional>
#include <atomic>

/**
 * @file AppCentralController.h
 * @brief Central coordinator for the application layer.
 *
 * Owns and wires all sub-controllers, models, and services using
 * Dependency Injection. Provides convenience (Facade) methods for
 * common operations such as playback, scanning, and navigation.
 *
 * Supports two construction patterns:
 * 1. Default constructor + initialize() — for production
 * 2. DI constructor (services injected) — for unit testing
 */

namespace App {

/**
 * @brief Callback invoked when the View layer needs to re-render.
 */
using ViewUpdateCallback = std::function<void()>;

/**
 * @brief Callback for displaying toast-style notifications in the UI.
 * @param message   The notification message text.
 * @param actionText Label for an optional action button (empty if none).
 * @param onAction  Function invoked when the action button is pressed.
 */
using NotificationCallback = std::function<void(const std::string& message, 
                                                const std::string& actionText, 
                                                std::function<void()> onAction)>;

/**
 * @brief Central application controller — coordinates all sub-controllers.
 */
class AppCentralController {
public:
    /**
     * @brief Factory method for production use.
     * @return A fully-configured shared_ptr to AppCentralController.
     */
    static std::shared_ptr<AppCentralController> create();

    /**
     * @brief Default constructor (production). Call initialize() after.
     */
    AppCentralController();

    /**
     * @brief DI constructor (testing). Accepts mock services.
     * @param fileSystemService File system service interface.
     * @param metadataService   Metadata service interface.
     * @param audioEngine       Media player service interface.
     */
    AppCentralController(
        std::shared_ptr<Core::IFileSystemService> fileSystemService,
        std::shared_ptr<Core::IMetadataService> metadataService,
        std::shared_ptr<Core::IMediaPlayerService> audioEngine);

    ~AppCentralController();

    // Non-copyable
    AppCentralController(const AppCentralController&) = delete;
    AppCentralController& operator=(const AppCentralController&) = delete;

    // ========================================================================
    // APPLICATION LIFECYCLE
    // ========================================================================

    bool initialize();
    void shutdown();
    void saveState();
    void restoreState();

    // ========================================================================
    // CONTROLLER ACCESS
    // ========================================================================

    /**
     * @brief Get the PlaybackController instance.
     * @return Shared pointer to PlaybackController.
     */
    std::shared_ptr<PlaybackController> getPlaybackController();

    /**
     * @brief Get the QueueController instance.
     * @return Shared pointer to QueueController.
     */
    std::shared_ptr<QueueController> getQueueController();

    /**
     * @brief Get the HistoryManager instance.
     * @return Shared pointer to HistoryManager.
     */
    std::shared_ptr<HistoryManager> getHistoryManager();

    /**
     * @brief Get the LibraryController instance.
     * @return Shared pointer to LibraryController.
     */
    std::shared_ptr<LibraryController> getLibraryController();

    /**
     * @brief Get the HardwareController instance.
     * @return Shared pointer to HardwareController.
     */
    std::shared_ptr<HardwareController> getHardwareController();

    /**
     * @brief Get the VideoRenderController instance.
     * @return Shared pointer to VideoRenderController.
     */
    std::shared_ptr<VideoRenderController> getVideoController();
    
    /**
     * @brief Get the SystemController (replaces BrowserController + SourceManager).
     * @return Shared pointer to SystemController.
     */
    std::shared_ptr<SystemController> getSystemController();

    /**
     * @brief Get the TextureService instance.
     * @return Shared pointer to ITextureService.
     */
    std::shared_ptr<Core::ITextureService> getTextureService();

    /**
     * @brief Get the MetadataService instance.
     * @return Shared pointer to IMetadataService.
     */
    std::shared_ptr<Core::IMetadataService> getMetadataService();

    /**
     * @brief Get the VideoRenderService instance.
     * @return Shared pointer to IVideoRenderService.
     */
    std::shared_ptr<Core::IVideoRenderService> getVideoRenderService();

    // ========================================================================
    // MODEL ACCESS
    // ========================================================================

    /**
     * @brief Get the MediaLibraryModel instance.
     * @return Shared pointer to MediaLibraryModel.
     */
    std::shared_ptr<MediaLibraryModel> getMediaLibraryModel();

    /**
     * @brief Get the PlaylistController instance.
     * @return Shared pointer to PlaylistController.
     */
    std::shared_ptr<PlaylistController> getPlaylistController() const;

    // ========================================================================
    // CONVENIENCE METHODS (Facade Pattern)
    // ========================================================================

    /**
     * @brief Get the current playback state snapshot.
     * @return PlaybackState object.
     */
    PlaybackState getPlaybackState();

    /**
     * @brief Play a specific song immediately.
     * @param song The song to play.
     */
    void playSong(const Core::FileDTO& song);

    /**
     * @brief Play a video file.
     * @param song The video file DTO.
     */
    void playVideo(const Core::FileDTO& song);

    /**
     * @brief Play a song and move it to the top of the queue/history.
     * @param song The song to play.
     */
    void playAndMoveToTop(const Core::FileDTO& song);

    /**
     * @brief Play a target song with a randomized context queue.
     * @param target The song to start playing.
     * @param contextSongs List of songs to form the random queue.
     */
    void playWithRandomizedQueue(const Core::FileDTO& target, const std::vector<Core::FileDTO>& contextSongs);

    /**
     * @brief Play a song from the library context.
     * @param song The song to play.
     */
    void playSongFromLibrary(const Core::FileDTO& song);

    /**
     * @brief Play a song from a specific playlist.
     * @param song The song to play.
     * @param playlistId The source playlist ID.
     */
    void playSongFromPlaylist(const Core::FileDTO& song, int playlistId);

    /**
     * @brief Replace the queue with a playlist and start playing.
     * @param songs List of songs in the playlist.
     * @param startIndex Index of the song to start with.
     */
    void playPlaylist(const std::vector<Core::FileDTO>& songs, int startIndex = 0);

    /**
     * @brief Trigger a directory scan.
     * @param directoryPath Path to scan.
     */
    void scanDirectory(const std::string& directoryPath);

    /**
     * @brief Toggle play/pause.
     */
    void togglePlayPause();

    /**
     * @brief Skip to next song.
     */
    void nextSong();

    /**
     * @brief Skip to previous song.
     */
    void previousSong();

    /**
     * @brief Set playback volume.
     * @param percent Volume level (0-100).
     */
    void setVolume(int percent);

    // ========================================================================
    // NAVIGATION & VIEW STATE
    // ========================================================================

    /**
     * @brief Get the current view mode.
     * @return ViewMode enum.
     */
    Core::ViewMode getViewMode() const;

    /**
     * @brief Set the current view mode.
     * @param mode ViewMode enum.
     */
    void setViewMode(Core::ViewMode mode);

    /**
     * @brief Switch UI to Library View.
     */
    void switchToLibraryView();

    /**
     * @brief Switch UI to History View.
     */
    void switchToHistoryView();

    /**
     * @brief Switch UI to Playlist View.
     * @param playlistId ID of the playlist to show.
     */
    void switchToPlaylistView(int playlistId);

    /**
     * @brief Switch UI to Video Player View.
     */
    void switchToVideoView();

    /**
     * @brief Switch UI to Settings View.
     */
    void switchToSettingsView();

    /**
     * @brief Get the currently selected playlist ID.
     * @return Playlist ID or -1 if none.
     */
    int getSelectedPlaylistId() const;

    // ========================================================================
    // USB & NOTIFICATIONS
    // ========================================================================

    void loadUSBSource(const Core::USBStorageSource& usb);
    std::vector<Core::USBStorageSource> getConnectedUSBDevices() const;
    void setNotificationCallback(NotificationCallback callback);

    // ========================================================================
    // SETTINGS
    // ========================================================================

    Core::AppSettings getSettings();
    void saveSettings(const Core::AppSettings& settings);

    // ========================================================================
    // CALLBACKS
    // ========================================================================

    void notifyViewUpdate();
    void setOnViewUpdate(ViewUpdateCallback callback);

    // ========================================================================
    // MAIN THREAD UPDATE
    // ========================================================================

    /**
     * @brief Called every frame from the main thread to process async events.
     *
     * Ensures callbacks like "Next Song" are dispatched on the main thread.
     */
    void update();

private:
    // Services — using Core interfaces where possible (Dependency Inversion)
    std::shared_ptr<Core::IFileSystemService> fileSystemService_;
    std::shared_ptr<Core::IMetadataService> metadataService_;
    std::shared_ptr<Core::IVideoRenderService> videoRenderService_;
    std::shared_ptr<Core::IMediaPlayerService> audioEngine_;
    std::shared_ptr<Core::ITextureService> textureService_;
    
    // Services still using concrete types (to be refactored)
    std::shared_ptr<Service::UARTSerialManager> serialManager_;
    std::shared_ptr<Core::IPersistenceService> persistenceService_;
    std::shared_ptr<Service::PlaylistManager> playlistManager_;

    // Models
    std::shared_ptr<App::MediaLibraryModel> libraryModel_;

    // Sub-controllers
    std::shared_ptr<PlaybackController> playbackController_;
    std::shared_ptr<QueueController> queueController_;
    std::shared_ptr<HistoryManager> historyManager_;
    std::shared_ptr<LibraryController> libraryController_;
    std::shared_ptr<SystemController> systemController_;
    std::shared_ptr<HardwareController> hardwareController_;
    std::shared_ptr<VideoRenderController> videoController_;
    std::shared_ptr<PlaylistController> playlistController_;

    // View state
    Core::ViewMode currentViewMode_;
    Core::AppSettings currentSettings_;
    int selectedPlaylistId_ = -1;

    mutable std::mutex mutex_;

    // Callbacks
    ViewUpdateCallback onViewUpdate_;
    NotificationCallback onNotification_;

    // Flags
    bool autoPlayAfterScan_ = false;
    std::atomic<bool> songEndedPending_{false}; ///< Flag for async song-end transition.
    
    // Internal helpers
    void onScanComplete(const Core::ScanResult& result);
    void onHardwareEvent(const std::string& event);
    
    // USB event handlers
    void onUSBConnected(const Core::USBStorageSource& usb);
    void onUSBDisconnected(const std::string& usbId);

    bool initializeServices();
    bool initializeModels();
    bool initializeControllers();
    void connectCallbacks();

};

} // namespace App

#endif // APP_CENTRAL_CONTROLLER_H
