#ifndef SYSTEM_CONTROLLER_H
#define SYSTEM_CONTROLLER_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <mutex>
#include <functional>
#include "../../core/Types.h"
#include "../../core/USBSourceType.h"
#include "../../core/IFileSystemService.h"

/**
 * @file SystemController.h
 * @brief Unified controller for file browsing and media source management.
 *
 * Consolidates functionality from:
 * - BrowserController: Folder navigation and browsing
 * - SourceManager: Media source tracking and playback state persistence
 */

namespace App {

class LibraryController;

/**
 * @brief Callback invoked when the active media source changes.
 * @param newSource The newly selected source.
 */
using SourceChangedCallback = std::function<void(const Core::MediaSource& newSource)>;

/**
 * @brief Unified controller for system-level source management.
 */
class SystemController {
public:
    SystemController(std::shared_ptr<LibraryController> libraryController,
                     std::shared_ptr<Core::IFileSystemService> fileSystemService);
    ~SystemController();

    // Non-copyable
    SystemController(const SystemController&) = delete;
    SystemController& operator=(const SystemController&) = delete;

    // ========================================================================
    // FOLDER BROWSING
    // ========================================================================

    /**
     * @brief Set the root folder for browser navigation.
     * @param path Absolute path to the folder.
     * @return A list of subdirectories in the new root.
     */
    std::vector<std::string> setRootFolder(const std::string& path);

    /**
     * @brief Select a subfolder for viewing or scanning.
     * @param path Path to the subfolder.
     */
    void selectSubFolder(const std::string& path);

    /**
     * @brief Get the current root folder path.
     */
    std::string getCurrentRootPath() const;

    /**
     * @brief Get the currently selected subfolder path.
     */
    std::string getSelectedFolderPath() const;

    /**
     * @brief Get subdirectories of the current root.
     */
    std::vector<std::string> getCurrentSubDirectories() const;

    /**
     * @brief Refresh the current folder listing.
     */
    void refreshCurrentFolder();

    // ========================================================================
    // SOURCE MANAGEMENT
    // ========================================================================

    /**
     * @brief Add a new media source.
     * @param source The source to add.
     */
    void addSource(const Core::MediaSource& source);

    /**
     * @brief Remove a media source by ID.
     * @param sourceId Unique identifier of the source.
     */
    void removeSource(const std::string& sourceId);

    /**
     * @brief Get all registered media sources.
     */
    std::vector<Core::MediaSource> getAllSources() const;

    /**
     * @brief Get a media source by its ID.
     */
    Core::MediaSource getSourceById(const std::string& sourceId) const;

    /**
     * @brief Check whether a source with the given ID exists.
     */
    bool hasSource(const std::string& sourceId) const;

    /**
     * @brief Get the currently active media source.
     */
    Core::MediaSource getCurrentSource() const;

    /**
     * @brief Switch to a different media source.
     * @param sourceId ID of the source to switch to.
     * @return true if the switch succeeded.
     */
    bool switchToSource(const std::string& sourceId);

    /**
     * @brief Set the current media source directly.
     */
    void setCurrentSource(const Core::MediaSource& source);

    /**
     * @brief Get the previously active media source.
     */
    Core::MediaSource getPreviousSource() const;

    // ========================================================================
    // PLAYBACK STATE PERSISTENCE
    // ========================================================================

    /**
     * @brief Save the playback state for the current source.
     * @param songPath        Path of the song being played.
     * @param positionSeconds Current playback position in seconds.
     */
    void savePlaybackState(const std::string& songPath, int positionSeconds);

    /**
     * @brief Retrieve the saved playback state for a source.
     * @param sourceId ID of the source.
     */
    Core::FolderPlaybackState getPlaybackState(const std::string& sourceId) const;

    /**
     * @brief Clear the saved playback state for a source.
     * @param sourceId ID of the source.
     */
    void clearPlaybackState(const std::string& sourceId);

    // ========================================================================
    // USB HANDLING
    // ========================================================================

    /**
     * @brief Load a USB storage device as a media source.
     * @param usb The USB device descriptor.
     */
    void loadUSBSource(const Core::USBStorageSource& usb);

    /**
     * @brief Get all currently connected USB devices.
     */
    std::vector<Core::USBStorageSource> getConnectedUSBDevices() const;

    // ========================================================================
    // CALLBACKS
    // ========================================================================

    /**
     * @brief Register a callback for source changes.
     * @param callback Function invoked when the active source changes.
     */
    void setOnSourceChanged(SourceChangedCallback callback);

private:
    std::shared_ptr<LibraryController> libraryController_;
    std::shared_ptr<Core::IFileSystemService> fileSystemService_;
    
    // Browser state
    std::string currentRootPath_;
    std::string currentSelectedFolderPath_;
    std::vector<std::string> currentSubDirectories_;
    
    // Source state
    std::map<std::string, Core::MediaSource> sources_;
    std::map<std::string, Core::FolderPlaybackState> playbackStates_;
    Core::MediaSource currentSource_;
    Core::MediaSource previousSource_;
    
    mutable std::mutex mutex_;
    SourceChangedCallback onSourceChanged_;

    // Persistence helpers
    void savePlaybackStatesToFile();
    void loadPlaybackStatesFromFile();
};

} // namespace App

#endif // SYSTEM_CONTROLLER_H
