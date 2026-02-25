#ifndef MOCK_PERSISTENCE_SERVICE_H
#define MOCK_PERSISTENCE_SERVICE_H

#include "gmock/gmock.h"
#include "service/core/PersistenceService.h"

namespace Service {

class MockPersistenceService : public PersistenceService {
public:
    MOCK_METHOD(bool, initialize, (const std::string&), (override));
    MOCK_METHOD(bool, savePlaylist, (const Core::Playlist&), (override));
    MOCK_METHOD(std::optional<Core::Playlist>, loadPlaylist, (int), (override));
    MOCK_METHOD(std::vector<Core::Playlist>, loadAllPlaylists, (), (override));
    MOCK_METHOD(bool, deletePlaylistFile, (int), (override));
    MOCK_METHOD(int, getNextPlaylistId, (), (override));
    MOCK_METHOD(bool, saveSettings, (const Core::AppSettings&), (override));
    MOCK_METHOD(Core::AppSettings, loadSettings, (), (override));
    MOCK_METHOD(bool, saveHistory, (const std::vector<Core::FileDTO>&), (override));
    MOCK_METHOD(std::vector<Core::FileDTO>, loadHistory, (), (override));
    MOCK_METHOD(bool, appendToHistory, (const Core::FileDTO&), (override));
    MOCK_METHOD(bool, clearHistory, (), (override));
    MOCK_METHOD(bool, saveFavorites, (const std::vector<std::string>&), (override));
    MOCK_METHOD(std::vector<std::string>, loadFavorites, (), (override));
    MOCK_METHOD(bool, exists, (const std::string&), (const, override));
    MOCK_METHOD(bool, createDirectory, (const std::string&), (override));
    MOCK_METHOD(std::string, getLastError, (), (const, override));
};

} // namespace Service

#endif // MOCK_PERSISTENCE_SERVICE_H
