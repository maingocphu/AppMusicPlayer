#include "include/service/io/FileSystemService.h"
#include "include/utils/Logger.h"

namespace Service {

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

FileSystemService::FileSystemService()
    : fileScanner_(std::make_unique<FileScanner>())
    , usbMonitor_(std::make_unique<USBMonitor>())
{
    Logger::getInstance().log(Logger::Level::INFO, 
        "FileSystemService initialized (Facade pattern)");
}

FileSystemService::~FileSystemService() {
    stopUSBMonitoring();
    Logger::getInstance().log(Logger::Level::INFO, "FileSystemService destroyed");
}

// ============================================================================
// SCANNING (delegates to FileScanner)
// ============================================================================

/**
 * @brief Scan a directory for media files.
 * @param directoryPath Path to the directory.
 * @param recursive true to scan subdirectories.
 * @return ScanResult structure containing found files and errors.
 */
Core::ScanResult FileSystemService::scanDirectory(const std::string& directoryPath, 
                                                   bool recursive) {
    return fileScanner_->scanDirectory(directoryPath, recursive);
}

Core::ScanResult FileSystemService::scanDirectoryWithProgress(
    const std::string& directoryPath,
    bool recursive,
    Core::ScanProgressCallback progressCallback) {
    
    // Convert Core::ScanProgressCallback to Service::ScanProgressCallback
    ScanProgressCallback callback = nullptr;
    if (progressCallback) {
        callback = [progressCallback](int current, int total, const std::string& file) {
            progressCallback(current, total, file);
        };
    }
    return fileScanner_->scanDirectoryWithProgress(directoryPath, recursive, callback);
}

// ============================================================================
// FILE OPERATIONS (delegates to FileScanner)
// ============================================================================

bool FileSystemService::isSupportedFormat(const std::string& filePath) const {
    return fileScanner_->isSupportedFormat(filePath);
}

Core::MediaType FileSystemService::getMediaType(const std::string& filePath) const {
    return fileScanner_->getMediaType(filePath);
}

bool FileSystemService::fileExists(const std::string& filePath) const {
    return fileScanner_->fileExists(filePath);
}

bool FileSystemService::directoryExists(const std::string& directoryPath) const {
    return fileScanner_->directoryExists(directoryPath);
}

bool FileSystemService::createDirectory(const std::string& directoryPath) {
    return fileScanner_->createDirectory(directoryPath);
}

std::string FileSystemService::getFileName(const std::string& filePath) const {
    return fileScanner_->getFileName(filePath);
}

std::string FileSystemService::getFileExtension(const std::string& filePath) const {
    return fileScanner_->getFileExtension(filePath);
}

long long FileSystemService::getFileSize(const std::string& filePath) const {
    return fileScanner_->getFileSize(filePath);
}

std::vector<std::string> FileSystemService::listFiles(const std::string& directoryPath) const {
    return fileScanner_->listFiles(directoryPath);
}

std::vector<std::string> FileSystemService::listDirectories(const std::string& directoryPath) const {
    return fileScanner_->listDirectories(directoryPath);
}

// ============================================================================
// USB MONITORING (delegates to USBMonitor)
// ============================================================================

bool FileSystemService::startUSBMonitoring(const std::string& mountBasePath, int pollIntervalMs) {
    return usbMonitor_->startMonitoring(mountBasePath, pollIntervalMs);
}

void FileSystemService::stopUSBMonitoring() {
    usbMonitor_->stopMonitoring();
}

bool FileSystemService::isUSBMonitoring() const {
    return usbMonitor_->isMonitoring();
}

std::vector<Core::USBStorageSource> FileSystemService::getConnectedUSBDevices() const {
    return usbMonitor_->getConnectedDevices();
}

Core::USBStorageSource FileSystemService::getUSBDeviceById(const std::string& usbId) const {
    return usbMonitor_->getDeviceById(usbId);
}

bool FileSystemService::hasConnectedUSBDevices() const {
    return usbMonitor_->hasConnectedDevices();
}

void FileSystemService::updateUSBPlaybackState(const std::string& usbId, 
                                               const std::string& songPath, 
                                               int position) {
    usbMonitor_->updatePlaybackState(usbId, songPath, position);
}

void FileSystemService::setOnUSBConnected(Core::USBConnectedCallback callback) {
    // Convert Core:: callback to Service:: callback
    if (callback) {
        usbMonitor_->setOnConnected([callback](const Core::USBStorageSource& usb) {
            callback(usb);
        });
    } else {
        usbMonitor_->setOnConnected(nullptr);
    }
}

void FileSystemService::setOnUSBDisconnected(Core::USBDisconnectedCallback callback) {
    // Convert Core:: callback to Service:: callback
    if (callback) {
        usbMonitor_->setOnDisconnected([callback](const std::string& usbId) {
            callback(usbId);
        });
    } else {
        usbMonitor_->setOnDisconnected(nullptr);
    }
}

void FileSystemService::scanUSBNow() {
    usbMonitor_->scanNow();
}

void FileSystemService::markUSBAsKnown(const std::string& usbId) {
    usbMonitor_->markAsKnown(usbId);
}

} // namespace Service
