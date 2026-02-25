#ifndef FILE_SCANNER_H
#define FILE_SCANNER_H

#include "../../core/Types.h"
#include "../../core/Constants.h"
#include <string>
#include <vector>
#include <functional>
#include <filesystem>

/**
 * @file FileScanner.h
 * @brief Service for scanning directories and file operations
 * 
 * Single Responsibility: Only handles file system scanning and basic operations
 * Separated from USB monitoring for better SRP compliance.
 */

namespace Service {

/**
 * @brief Callback for scan progress
 */
using ScanProgressCallback = std::function<void(int current, int total, const std::string& currentFile)>;

/**
 * @brief Service for file scanning and operations
 */
class FileScanner {
public:
    FileScanner();
    ~FileScanner() = default;

    // Non-copyable
    FileScanner(const FileScanner&) = delete;
    FileScanner& operator=(const FileScanner&) = delete;

    // ========================================================================
    // SCANNING
    // ========================================================================

    /**
     * @brief Scan directory for media files
     */
    Core::ScanResult scanDirectory(const std::string& directoryPath, 
                                   bool recursive = true);

    /**
     * @brief Scan with progress callback
     */
    Core::ScanResult scanDirectoryWithProgress(
        const std::string& directoryPath,
        bool recursive,
        ScanProgressCallback progressCallback);

    // ========================================================================
    // FILE OPERATIONS
    // ========================================================================

    bool isSupportedFormat(const std::string& filePath) const;
    Core::MediaType getMediaType(const std::string& filePath) const;
    bool fileExists(const std::string& filePath) const;
    bool directoryExists(const std::string& directoryPath) const;
    bool createDirectory(const std::string& directoryPath);
    std::string getFileName(const std::string& filePath) const;
    std::string getFileExtension(const std::string& filePath) const;
    long long getFileSize(const std::string& filePath) const;
    std::vector<std::string> listFiles(const std::string& directoryPath) const;
    std::vector<std::string> listDirectories(const std::string& directoryPath) const;

private:
    bool isAudioExtension(const std::string& ext) const;
    bool isVideoExtension(const std::string& ext) const;
};

} // namespace Service

#endif // FILE_SCANNER_H
