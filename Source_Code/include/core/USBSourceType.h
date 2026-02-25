#ifndef USB_SOURCE_TYPE_H
#define USB_SOURCE_TYPE_H

#include <string>
#include <chrono>

/**
 * @file USBSourceType.h
 * @brief Type definitions related to USB devices and media source management.
 *
 * Contains:
 * - USBStorageSource: Represents a connected USB storage device
 * - FolderPlaybackState: Stores per-folder playback resume state
 * - SourceType / MediaSource: Generic media source classification
 */

namespace Core {

/**
 * @brief Represents a connected USB storage device.
 */
struct USBStorageSource {
    std::string id;              ///< Unique identifier (typically the mount path).
    std::string name;            ///< Display name (e.g., "Kingston 8GB").
    std::string mountPath;       ///< Filesystem mount path (e.g., /media/usb0).
    bool isNew = true;           ///< True if this is the first time the device is connected.
    std::string lastSongPath;    ///< Path of the last song played from this device.
    int lastPositionSeconds = 0; ///< Last playback position in seconds.
    
    bool isValid() const { return !mountPath.empty(); }
    
    bool operator==(const USBStorageSource& other) const {
        return mountPath == other.mountPath;
    }
};

/**
 * @brief Stores the playback state of a folder/source for resume functionality.
 *
 * Used to resume playback when the user returns to a previously used source.
 */
struct FolderPlaybackState {
    std::string folderPath;      ///< Path of the folder.
    std::string songFilePath;    ///< Path of the song that was playing.
    int positionSeconds = 0;     ///< Playback position within the song (seconds).
    std::chrono::system_clock::time_point savedAt; ///< Timestamp when the state was saved.
    
    bool isValid() const { return !folderPath.empty() && !songFilePath.empty(); }
    
    /**
     * @brief Check whether this saved state has expired (older than 24 hours).
     * @return true if the state is more than 24 hours old.
     */
    bool isExpired() const {
        auto now = std::chrono::system_clock::now();
        auto age = std::chrono::duration_cast<std::chrono::hours>(now - savedAt);
        return age.count() > 24;
    }
};

/**
 * @brief Enum representing the type of a media source.
 */
enum class SourceType {
    LOCAL_FOLDER,   ///< A local filesystem folder.
    USB_DEVICE,     ///< A USB storage device.
    UNKNOWN
};

/**
 * @brief Represents a generic media source (local folder or USB device).
 */
struct MediaSource {
    std::string id;           ///< Unique identifier.
    std::string displayName;  ///< Human-readable display name.
    std::string path;         ///< Filesystem path.
    SourceType type = SourceType::UNKNOWN;
    
    bool isUSB() const { return type == SourceType::USB_DEVICE; }
    bool isLocalFolder() const { return type == SourceType::LOCAL_FOLDER; }
};

} // namespace Core

#endif // USB_SOURCE_TYPE_H
