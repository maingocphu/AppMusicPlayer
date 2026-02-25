#include "include/service/io/FileScanner.h"
#include "include/utils/StringUtils.h"
#include "include/utils/Logger.h"

#include <algorithm>

namespace fs = std::filesystem;

namespace Service {

FileScanner::FileScanner() {
    Logger::getInstance().log(Logger::Level::INFO, "FileScanner initialized");
}

// ============================================================================
// SCANNING
// ============================================================================

/**
 * @brief Scan a directory for media files.
 * @param directoryPath Path to the directory.
 * @param recursive true to scan subdirectories.
 * @return ScanResult structure containing found files and errors.
 */
Core::ScanResult FileScanner::scanDirectory(const std::string& directoryPath, 
                                             bool recursive) {
    return scanDirectoryWithProgress(directoryPath, recursive, nullptr);
}

/**
 * @brief Scan a directory with progress reporting.
 * @param directoryPath Path to the directory.
 * @param recursive true to scan subdirectories.
 * @param progressCallback Function called with scan progress.
 * @return ScanResult structure.
 */
Core::ScanResult FileScanner::scanDirectoryWithProgress(
    const std::string& directoryPath,
    bool recursive,
    ScanProgressCallback progressCallback) {
    // OPTIMIZED: Single pass scanning
    
    Core::ScanResult result;
    
    if (!directoryExists(directoryPath)) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Directory not found: " + directoryPath);
        return result;
    }

    Logger::getInstance().log(Logger::Level::INFO, 
        "Scanning directory: " + directoryPath + " (recursive: " + 
        (recursive ? "true" : "false") + ")");

    try {
        // OPTIMIZATION: Removed initial counting pass to speed up scanning.
        // Total will be -1 or we can estimate if needed, but for now we skip exact total.
        int estimatedTotal = -1; 
        
        // If we really need a progress bar with total, we might use std::distance for non-recursive,
        // but for recursive it is expensive. User asked to fix "FileScanner scanning twice".
        // So we remove the first pass.

        int processed = 0;

        auto processEntry = [&](const fs::directory_entry& entry) {
            if (!entry.is_regular_file()) return;

            result.totalFiles++;
            std::string filePath = entry.path().string();
            std::string fileName = entry.path().filename().string();

            if (progressCallback) {
                processed++;
                progressCallback(processed, estimatedTotal, fileName);
            }

            if (!isSupportedFormat(filePath)) {
                result.skippedFiles++;
                return;
            }

            Core::FileDTO song;
            song.filePath = filePath;
            song.fileName = fileName;
            song.type = getMediaType(filePath);

            if (song.type == Core::MediaType::AUDIO) {
                result.audioFiles++;
            } else if (song.type == Core::MediaType::VIDEO) {
                result.videoFiles++;
            }

            result.songs.push_back(song);
        };

        if (recursive) {
            for (const auto& entry : fs::recursive_directory_iterator(directoryPath)) {
                processEntry(entry);
            }
        } else {
            for (const auto& entry : fs::directory_iterator(directoryPath)) {
                processEntry(entry);
            }
        }

        Logger::getInstance().log(Logger::Level::INFO, 
            "Scan complete: " + std::to_string(result.songs.size()) + " media files found");

    } catch (const fs::filesystem_error& e) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Filesystem error during scan: " + std::string(e.what()));
    } catch (const std::exception& e) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Error during scan: " + std::string(e.what()));
    }

    return result;
}

// ============================================================================
// FILE OPERATIONS
// ============================================================================

bool FileScanner::isSupportedFormat(const std::string& filePath) const {
    std::string ext = getFileExtension(filePath);
    return isAudioExtension(ext) || isVideoExtension(ext);
}

Core::MediaType FileScanner::getMediaType(const std::string& filePath) const {
    std::string ext = getFileExtension(filePath);
    if (isAudioExtension(ext)) return Core::MediaType::AUDIO;
    if (isVideoExtension(ext)) return Core::MediaType::VIDEO;
    return Core::MediaType::UNKNOWN;
}

bool FileScanner::fileExists(const std::string& filePath) const {
    try {
        return fs::exists(filePath) && fs::is_regular_file(filePath);
    } catch (const fs::filesystem_error&) {
        return false;
    }
}

bool FileScanner::directoryExists(const std::string& directoryPath) const {
    try {
        return fs::exists(directoryPath) && fs::is_directory(directoryPath);
    } catch (const fs::filesystem_error&) {
        return false;
    }
}

bool FileScanner::createDirectory(const std::string& directoryPath) {
    try {
        if (directoryExists(directoryPath)) return true;
        return fs::create_directories(directoryPath);
    } catch (const fs::filesystem_error& e) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "Failed to create directory: " + std::string(e.what()));
        return false;
    }
}

std::string FileScanner::getFileName(const std::string& filePath) const {
    return fs::path(filePath).filename().string();
}

std::string FileScanner::getFileExtension(const std::string& filePath) const {
    std::string ext = fs::path(filePath).extension().string();
    return Utils::toLower(ext);
}

long long FileScanner::getFileSize(const std::string& filePath) const {
    try {
        if (fileExists(filePath)) {
            return static_cast<long long>(fs::file_size(filePath));
        }
    } catch (const fs::filesystem_error&) {}
    return -1;
}

std::vector<std::string> FileScanner::listFiles(const std::string& directoryPath) const {
    std::vector<std::string> files;
    if (!directoryExists(directoryPath)) return files;

    try {
        for (const auto& entry : fs::directory_iterator(directoryPath)) {
            if (entry.is_regular_file()) {
                files.push_back(entry.path().string());
            }
        }
    } catch (const fs::filesystem_error&) {}

    return files;
}

std::vector<std::string> FileScanner::listDirectories(const std::string& directoryPath) const {
    std::vector<std::string> dirs;
    if (!directoryExists(directoryPath)) return dirs;

    try {
        for (const auto& entry : fs::directory_iterator(directoryPath)) {
            if (entry.is_directory()) {
                dirs.push_back(entry.path().string());
            }
        }
    } catch (const fs::filesystem_error&) {}

    return dirs;
}

bool FileScanner::isAudioExtension(const std::string& ext) const {
    for (const auto& supported : Config::SUPPORTED_AUDIO_EXTENSIONS) {
        if (ext == supported) return true;
    }
    return false;
}

bool FileScanner::isVideoExtension(const std::string& ext) const {
    for (const auto& supported : Config::SUPPORTED_VIDEO_EXTENSIONS) {
        if (ext == supported) return true;
    }
    return false;
}

} // namespace Service
