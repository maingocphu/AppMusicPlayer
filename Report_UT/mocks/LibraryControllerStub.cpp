#include "include/app/controller/LibraryController.h"
#include "tests/mocks/MockLibraryControllerInterface.h"
#include <iostream>

// Global pointer to the mock, to be set by the test
ILibraryControllerMock* g_libraryControllerMock = nullptr;

namespace App {

// Stub Constructor
LibraryController::LibraryController(
    std::shared_ptr<MediaLibraryModel> model,
    std::shared_ptr<Core::IFileSystemService> fileService,
    std::shared_ptr<Core::IMetadataService> metadataService) 
    : model_(model), fileService_(fileService), metadataService_(metadataService)
{
    // No-op
}

LibraryController::~LibraryController() {
    // No-op
}

// Stub Methods used by SystemController
std::vector<std::string> LibraryController::getSubDirectories(const std::string& path) const {
    if (g_libraryControllerMock) {
        return g_libraryControllerMock->getSubDirectories(path);
    }
    return {};
}

void LibraryController::scanDirectoryAsync(const std::string& path, bool recursive) {
    if (g_libraryControllerMock) {
        g_libraryControllerMock->scanDirectoryAsync(path, recursive);
    }
}

// Stub other methods required for linking, but not necessarily used by SystemController in these tests yet.
// We can add them as needed or leave them empty/default.

Core::ScanResult LibraryController::scanDirectory(const std::string& directoryPath, bool recursive) { (void)directoryPath; (void)recursive; return {}; }
void LibraryController::cancelScan() {}
bool LibraryController::isScanning() const { return false; }
float LibraryController::getScanProgress() const { return 0.0f; }
std::vector<MediaFileMetadata> LibraryController::scanDirectoryForPreview(const std::string& directoryPath, bool useCache) { (void)directoryPath; (void)useCache; return {}; }
void LibraryController::extractAllMetadata() {}
Core::MediaMetadata LibraryController::extractMetadata(const std::string& filePath) { (void)filePath; return {}; }

const std::vector<MediaFileMetadata>& LibraryController::getAllSongs() const {
    static std::vector<MediaFileMetadata> cached;
    if (g_libraryControllerMock) {
        cached = g_libraryControllerMock->getAllSongs();
    } else {
        cached.clear();
    }
    return cached;
}

size_t LibraryController::getSongCount() const { return 0; }

std::vector<MediaFileMetadata> LibraryController::search(const std::string& keyword) const { (void)keyword; return {}; }
std::vector<std::string> LibraryController::getAllArtists() const { return {}; }
std::vector<std::string> LibraryController::getAllAlbums() const { return {}; }
std::vector<std::string> LibraryController::getAllGenres() const { return {}; }
std::vector<MediaFileMetadata> LibraryController::getSongsByArtist(const std::string& artist) const { (void)artist; return {}; }
std::vector<MediaFileMetadata> LibraryController::getSongsByAlbum(const std::string& album) const { (void)album; return {}; }
std::vector<MediaFileMetadata> LibraryController::getSongsByFolder(const std::string& folderPath) const { (void)folderPath; return {}; }
std::vector<MediaFileMetadata> LibraryController::getSongsByType(Core::MediaType type) const { (void)type; return {}; }
void LibraryController::clearLibrary() {}
void LibraryController::refreshLibrary() {}
std::string LibraryController::getLastScannedDirectory() const { return ""; }
void LibraryController::setOnScanProgress(ScanProgressCallback callback) { (void)callback; }
void LibraryController::setOnScanComplete(ScanCompleteCallback callback) { (void)callback; }

} // namespace App
