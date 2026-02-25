#include "include/service/core/PlaylistManager.h"
#include "tests/mocks/MockPlaylistManagerInterface.h"
#include <iostream>

// Global pointer to the mock
Service::MockPlaylistManagerInterface* g_playlistManagerMock = nullptr;

namespace Service {

PlaylistManager::PlaylistManager(std::shared_ptr<PersistenceService> persistenceService) 
    : persistenceService_(persistenceService) {
    // No-op
}

PlaylistManager::~PlaylistManager() {
    // No-op
}

// Stub implementations delegating to Mock

std::vector<Core::Playlist> PlaylistManager::getAllPlaylists() {
    if (g_playlistManagerMock) return g_playlistManagerMock->getAllPlaylists();
    return {};
}

Core::Playlist PlaylistManager::getPlaylistById(int playlistId) {
    if (g_playlistManagerMock) return g_playlistManagerMock->getPlaylistById(playlistId);
    return {};
}

Core::Playlist PlaylistManager::getFavoritesPlaylist(const std::vector<Core::FileDTO>& allSongs) {
    if (g_playlistManagerMock) return g_playlistManagerMock->getFavoritesPlaylist(allSongs);
    return {};
}

std::vector<Core::FileDTO> PlaylistManager::getHistory(int limit) {
    if (g_playlistManagerMock) return g_playlistManagerMock->getHistory(limit);
    return {};
}

Core::Playlist PlaylistManager::createPlaylist(const std::string& name) {
    if (g_playlistManagerMock) return g_playlistManagerMock->createPlaylist(name);
    return {};
}

Core::Playlist PlaylistManager::createSmartPlaylist(const std::string& name,
                                                    const std::string& filterType,
                                                    const std::string& filterValue,
                                                    const std::vector<Core::FileDTO>& allSongs) {
    if (g_playlistManagerMock) return g_playlistManagerMock->createSmartPlaylist(name, filterType, filterValue, allSongs);
    return {};
}

bool PlaylistManager::deletePlaylist(int playlistId) {
    if (g_playlistManagerMock) return g_playlistManagerMock->deletePlaylist(playlistId);
    return false;
}

bool PlaylistManager::renamePlaylist(int playlistId, const std::string& newName) {
    if (g_playlistManagerMock) return g_playlistManagerMock->renamePlaylist(playlistId, newName);
    return false;
}

bool PlaylistManager::addSongToPlaylist(int playlistId, const Core::FileDTO& song) {
    if (g_playlistManagerMock) return g_playlistManagerMock->addSongToPlaylist(playlistId, song);
    return false;
}

bool PlaylistManager::removeSongFromPlaylist(int playlistId, int songIndex) {
    if (g_playlistManagerMock) return g_playlistManagerMock->removeSongFromPlaylist(playlistId, songIndex);
    return false;
}

bool PlaylistManager::toggleFavorite(const std::string& filePath) {
    if (g_playlistManagerMock) return g_playlistManagerMock->toggleFavorite(filePath);
    return false;
}

bool PlaylistManager::isFavorite(const std::string& filePath) {
    if (g_playlistManagerMock) return g_playlistManagerMock->isFavorite(filePath);
    return false;
}

void PlaylistManager::clearHistory() {
    if (g_playlistManagerMock) g_playlistManagerMock->clearHistory();
}

bool PlaylistManager::playlistNameExists(const std::string& name) {
    if (g_playlistManagerMock) return g_playlistManagerMock->playlistNameExists(name);
    return false;
}

// Unused methods in Controller can have empty stubs or delegate if needed
bool PlaylistManager::initialize() { return true; }
bool PlaylistManager::moveSongInPlaylist(int, int, int) { return false; }
std::vector<Core::FileDTO> PlaylistManager::search(const std::vector<Core::FileDTO>&, const std::string&) { return {}; }
void PlaylistManager::sort(std::vector<Core::FileDTO>&, Core::SortCriteria) {}
void PlaylistManager::addToHistory(const Core::FileDTO&) {}
std::vector<std::string> PlaylistManager::getFavorites() { return {}; }
std::string PlaylistManager::getLastError() const { return ""; }
// Private but reachable if called by public? No, stub replaces class.

} // namespace Service
