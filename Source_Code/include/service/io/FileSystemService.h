#ifndef FILE_SYSTEM_SERVICE_H
#define FILE_SYSTEM_SERVICE_H

#include "../../core/Types.h"
#include "../../core/Constants.h"
#include "../../core/USBSourceType.h"
#include "../../core/IFileSystemService.h"
#include "FileScanner.h"
#include "USBMonitor.h"
#include <string>
#include <vector>
#include <memory>

/**
 * @file FileSystemService.h
 * @brief Facade service for file system and USB operations
 * 
 * This class now acts as a Facade pattern, delegating to:
 * - FileScanner: for directory scanning and file operations
 * - USBMonitor: for USB device monitoring
 * 
 * Implements Core::IFileSystemService for testability.
 */

namespace Service {

/**
 * @brief Facade for file system and USB operations
 */
class FileSystemService : public Core::IFileSystemService {
public:
    FileSystemService();
    ~FileSystemService() override;

    // Non-copyable
    FileSystemService(const FileSystemService&) = delete;
    FileSystemService& operator=(const FileSystemService&) = delete;

    // ========================================================================
    // SCANNING (delegates to FileScanner)
    // ========================================================================

    Core::ScanResult scanDirectory(const std::string& directoryPath, 
                                   bool recursive = true) override;

    Core::ScanResult scanDirectoryWithProgress(
        const std::string& directoryPath,
        bool recursive,
        Core::ScanProgressCallback progressCallback) override;

    // ========================================================================
    // FILE OPERATIONS (delegates to FileScanner)
    // ========================================================================

    bool isSupportedFormat(const std::string& filePath) const override;
    Core::MediaType getMediaType(const std::string& filePath) const override;
    bool fileExists(const std::string& filePath) const override;
    bool directoryExists(const std::string& directoryPath) const override;
    bool createDirectory(const std::string& directoryPath) override;
    std::string getFileName(const std::string& filePath) const override;
    std::string getFileExtension(const std::string& filePath) const override;
    long long getFileSize(const std::string& filePath) const override;
    std::vector<std::string> listFiles(const std::string& directoryPath) const override;
    std::vector<std::string> listDirectories(const std::string& directoryPath) const override;

    // ========================================================================
    // USB MONITORING (delegates to USBMonitor)
    // ========================================================================

    bool startUSBMonitoring(const std::string& mountBasePath = "/media", 
                            int pollIntervalMs = 3000) override;
    void stopUSBMonitoring() override;
    bool isUSBMonitoring() const override;
    std::vector<Core::USBStorageSource> getConnectedUSBDevices() const override;
    Core::USBStorageSource getUSBDeviceById(const std::string& usbId) const override;
    bool hasConnectedUSBDevices() const override;
    void updateUSBPlaybackState(const std::string& usbId, 
                                const std::string& songPath, 
                                int position) override;
    void setOnUSBConnected(Core::USBConnectedCallback callback) override;
    void setOnUSBDisconnected(Core::USBDisconnectedCallback callback) override;
    void scanUSBNow() override;
    void markUSBAsKnown(const std::string& usbId) override;

private:
    std::unique_ptr<FileScanner> fileScanner_;
    std::unique_ptr<USBMonitor> usbMonitor_;
};

} // namespace Service

#endif // FILE_SYSTEM_SERVICE_H
