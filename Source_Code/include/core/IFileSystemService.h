#ifndef I_FILE_SYSTEM_SERVICE_H
#define I_FILE_SYSTEM_SERVICE_H

#include "Types.h"
#include "USBSourceType.h"
#include <string>
#include <vector>
#include <functional>

/**
 * @file IFileSystemService.h
 * @brief Interface for the File System Service.
 *
 * Provides an abstraction over file system operations:
 * - Directory scanning for media files [FBS-01]
 * - File type and format detection [FBS-04]
 * - USB device monitoring and hot-plug handling
 *
 * Follows the Dependency Inversion Principle (SOLID):
 * - Enables mocking in unit tests
 * - Allows swapping implementations without affecting consumers
 */

namespace Core {

/**
 * @brief Callback for reporting directory scan progress.
 * @param current Number of files processed so far.
 * @param total Estimated total file count (may change during scan).
 * @param currentFile Name of the file currently being processed.
 */
using ScanProgressCallback = std::function<void(int current, int total, const std::string& currentFile)>;

/**
 * @brief Callback invoked when a USB device is connected.
 * @param usb The detected USB storage source.
 */
using USBConnectedCallback = std::function<void(const USBStorageSource& usb)>;

/**
 * @brief Callback invoked when a USB device is disconnected.
 * @param usbId The unique identifier of the disconnected device.
 */
using USBDisconnectedCallback = std::function<void(const std::string& usbId)>;

/**
 * @brief Interface for file system operations and USB monitoring.
 */
class IFileSystemService {
public:
    virtual ~IFileSystemService() = default;

    // ========================================================================
    // SCANNING
    // ========================================================================

    /**
     * @brief Scan a directory for supported media files.
     * @param directoryPath Path to the directory to scan.
     * @param recursive If true, scan subdirectories recursively.
     * @return A ScanResult containing all discovered media files.
     */
    virtual ScanResult scanDirectory(const std::string& directoryPath, 
                                     bool recursive = true) = 0;

    /**
     * @brief Scan a directory with progress reporting.
     * @param directoryPath Path to the directory to scan.
     * @param recursive If true, scan subdirectories recursively.
     * @param progressCallback Callback invoked with progress updates.
     * @return A ScanResult containing all discovered media files.
     */
    virtual ScanResult scanDirectoryWithProgress(
        const std::string& directoryPath,
        bool recursive,
        ScanProgressCallback progressCallback) = 0;

    // ========================================================================
    // FILE OPERATIONS
    // ========================================================================

    // ========================================================================
    // FILE OPERATIONS
    // ========================================================================

    /**
     * @brief Check if a file format is supported.
     * @param filePath Path to the file.
     * @return true if supported.
     */
    virtual bool isSupportedFormat(const std::string& filePath) const = 0;

    /**
     * @brief Get the media type of a file.
     * @param filePath Path to the file.
     * @return MediaType enum (AUDIO/VIDEO/UNKNOWN).
     */
    virtual MediaType getMediaType(const std::string& filePath) const = 0;

    /**
     * @brief Check if a file exists.
     * @param filePath Path to the file.
     * @return true if exists.
     */
    virtual bool fileExists(const std::string& filePath) const = 0;

    /**
     * @brief Check if a directory exists.
     * @param directoryPath Path to the directory.
     * @return true if exists.
     */
    virtual bool directoryExists(const std::string& directoryPath) const = 0;

    /**
     * @brief Create a new directory.
     * @param directoryPath Path to the directory.
     * @return true if created successfully.
     */
    virtual bool createDirectory(const std::string& directoryPath) = 0;

    /**
     * @brief Get the file name from a path.
     * @param filePath Full path.
     * @return File name with extension.
     */
    virtual std::string getFileName(const std::string& filePath) const = 0;

    /**
     * @brief Get the file extension from a path.
     * @param filePath Full path.
     * @return Extension (e.g., ".mp3").
     */
    virtual std::string getFileExtension(const std::string& filePath) const = 0;

    /**
     * @brief Get the size of a file.
     * @param filePath Path to the file.
     * @return Size in bytes.
     */
    virtual long long getFileSize(const std::string& filePath) const = 0;

    /**
     * @brief List files in a directory.
     * @param directoryPath Path to the directory.
     * @return List of file paths.
     */
    virtual std::vector<std::string> listFiles(const std::string& directoryPath) const = 0;

    /**
     * @brief List subdirectories in a directory.
     * @param directoryPath Path to the directory.
     * @return List of directory paths.
     */
    virtual std::vector<std::string> listDirectories(const std::string& directoryPath) const = 0;

    // ========================================================================
    // USB MONITORING
    // ========================================================================

    /**
     * @brief Start monitoring for USB devices.
     * @param mountBasePath Base path for mounting (default: /media).
     * @param pollIntervalMs Polling interval in milliseconds.
     * @return true if started successfully.
     */
    virtual bool startUSBMonitoring(const std::string& mountBasePath = "/media", 
                                    int pollIntervalMs = 3000) = 0;

    /**
     * @brief Stop USB monitoring.
     */
    virtual void stopUSBMonitoring() = 0;

    /**
     * @brief Check if USB monitoring is active.
     * @return true if monitoring.
     */
    virtual bool isUSBMonitoring() const = 0;

    /**
     * @brief Get list of connected USB devices.
     * @return Vector of USBStorageSource.
     */
    virtual std::vector<USBStorageSource> getConnectedUSBDevices() const = 0;

    /**
     * @brief Get a USB device by its ID.
     * @param usbId Unique USB identifier.
     * @return USBStorageSource object.
     */
    virtual USBStorageSource getUSBDeviceById(const std::string& usbId) const = 0;

    /**
     * @brief Check if any USB devices are connected.
     * @return true if at least one device is connected.
     */
    virtual bool hasConnectedUSBDevices() const = 0;

    /**
     * @brief Update playback state for a USB device.
     * @param usbId USB identifier.
     * @param songPath Path of the song being played.
     * @param position Current playback position.
     */
    virtual void updateUSBPlaybackState(const std::string& usbId, 
                                        const std::string& songPath, 
                                        int position) = 0;

    /**
     * @brief Set callback for USB connection events.
     * @param callback Function to call when USB is connected.
     */
    virtual void setOnUSBConnected(USBConnectedCallback callback) = 0;

    /**
     * @brief Set callback for USB disconnection events.
     * @param callback Function to call when USB is disconnected.
     */
    virtual void setOnUSBDisconnected(USBDisconnectedCallback callback) = 0;

    /**
     * @brief Trigger an immediate USB scan.
     */
    virtual void scanUSBNow() = 0;

    /**
     * @brief Mark a USB device as "known" (previously seen).
     * @param usbId Unique USB identifier.
     */
    virtual void markUSBAsKnown(const std::string& usbId) = 0;
};

} // namespace Core

#endif // I_FILE_SYSTEM_SERVICE_H
